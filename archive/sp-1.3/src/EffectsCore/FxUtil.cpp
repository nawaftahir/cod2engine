#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "../universal/com_math.h"
#include "../universal/com_memory.h"
#include "../cgame/cg_local.h"
#include "../xanim/xanim_public.h"

// from a header that came before the effects ones; also in net_chan_mp.cpp
#if defined(EFFECTSED) || defined(DEDICATED)
inline int Net_LocalClientNum()
{
	return 0;
}
#else
#define Net_LocalClientNum() 0
#endif

#ifdef EFFECTSED
#include "EffectPlay.h"
#endif
#include "FxPrimitives.h"
#include "FxArchive.h"
#include "FxScheduler.h"
#include "FxUtil.h"

#ifdef DEDICATED
// The client registers these; on the server they stay null.
dvar_t *fx_enable;
dvar_t *fx_draw;
dvar_t *fx_cull;
dvar_t *fx_sort;
const dvar_t *fx_debug;
const dvar_t *fx_debugBolt;
dvar_t *fx_freeze;
const dvar_t *fx_count;
dvar_t *fx_visMinTraceDist;
#else
extern dvar_t *fx_enable;
extern dvar_t *fx_draw;
extern dvar_t *fx_cull;
extern dvar_t *fx_sort;
extern const dvar_t *fx_debug;
extern const dvar_t *fx_debugBolt;
extern dvar_t *fx_visMinTraceDist;
#endif

#ifdef EFFECTSED
extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount( void );

// The asserts print the original name of these variables; gcc reserves it.
#define or or_

// editor status bar counts (EffectsEd.cpp)
void Editor_SetStatusCounts( int active, int scheduled, int drawn );
#elif !defined(DEDICATED)
extern const dvar_t *com_statmon;

void StatMon_Warning( int type, int duration, const char *materialName );
void CG_GetDObjOrientation( int dobjHandle, float (*axis_out)[3] );
void CG_DObjCalcBoneGeneric( int handle, int localClientNum, int boneIndex );
DObj_s *Com_GetClientDObj( int handle, int localClientNum );
void CL_AddDebugLine( const vec_t *start, const vec_t *end, const vec_t *color, qboolean depthTest, int duration, qboolean fromServer );
#endif

int marker_FxUtil;

struct EffectCluster
{
	vec3_t origin;
	int refCount;
};

struct SortedEffect
{
	Effect *fx;
	float distSq;
};

struct SortedCluster
{
	int clusterId;
	float distSq;
};

extern volatile int fx_camera_valid;

void FX_Print( const char *fmt, ... );

ALIGNED(128) static EffectCluster effectClusterArray[1800];
EffectCluster *effectClusters = effectClusterArray;
int effectClusterCount;
static int effectClusterUnused; // original name unknown
int *clusterSort;
ALIGNED(128) static Effect *effectListArrayBolt[1800];
ALIGNED(128) static Effect *effectListArrayNonBolt[1800];
Effect **effectListBolt = effectListArrayBolt;
Effect **effectListNonBolt = effectListArrayNonBolt;
#ifndef EFFECTSED
int g_effectVisArrayCount;
ALIGNED(128) EffectVisInfo g_effectVisArray[1800];
#endif
int effectActiveCountBolt;
int effectActiveCountNonBolt;
int effectActiveCount;
int privateEffectActiveCountBolt;
int privateEffectActiveCountNonBolt;
int initialEffectActiveCountBolt;
int initialEffectActiveCountNonBolt;
static int effectCountUnused1; // original names unknown
static int effectCountUnused2;
int cullEffectCountBolt;
int cullEffectCountNonBolt;
int effectBlockSightCount;
FxHelper theFxHelpers[1];
FxHelper *theFxHelper = theFxHelpers;
int fxInitialized[1] = { 0 };
static SortedEffect visibleEffectsNonBolt[1800];
int visibleEffectCountNonBolt;
static SortedEffect visibleEffectsBolt[1800];
int visibleEffectCountBolt;

int FX_GetCluster( const vec3_t origin )
{
	int i;
	float distSq;

	for ( i = 0; i < effectClusterCount; i++ )
	{
		distSq = Vec3DistanceSq(origin, effectClusters[i].origin);
		if ( distSq < 131072.0f )
		{
			effectClusters[i].refCount++;
			return i;
		}
	}
#line 131
	assertMsg( (effectClusterCount < 1800), "(effectClusterCount) = %i", effectClusterCount );
	VectorCopy(origin, effectClusters[effectClusterCount].origin);
	effectClusters[effectClusterCount].refCount = 1;
	effectClusterCount++;
	return effectClusterCount - 1;
}

static void FX_FreeEffectInCluster( int clusterId )
{
	int i;

#line 143
	assert( Sys_IsMainThread() );
	assertMsg( (clusterId >= 0 && clusterId < effectClusterCount), "(clusterId) = %i", clusterId );
	effectClusters[clusterId].refCount--;
	if ( effectClusters[clusterId].refCount > 0 )
		return;
	effectClusterCount--;
	if ( clusterId == effectClusterCount )
		return;
	effectClusters[clusterId] = effectClusters[effectClusterCount];
	for ( i = 0; i < effectActiveCountBolt; i++ )
	{
		if ( effectListBolt[i]->mClusterId == effectClusterCount )
			effectListBolt[i]->mClusterId = clusterId;
	}
	for ( i = 0; i < effectActiveCountNonBolt; i++ )
	{
		if ( effectListNonBolt[i]->mClusterId == effectClusterCount )
			effectListNonBolt[i]->mClusterId = clusterId;
	}
}

// Original name unknown.
void FX_UtilUnused()
{
#line 185
	assert( Sys_IsMainThread() );
}

// Original name unknown.
void FX_KillAllEffects()
{
	int i;

#line 219
	assert( Sys_IsMainThread() );
	for ( i = 0; i < effectActiveCountBolt; i++ )
		delete effectListBolt[i];
	for ( i = 0; i < effectActiveCountNonBolt; i++ )
		delete effectListNonBolt[i];
	effectActiveCountBolt = 0;
	effectActiveCountNonBolt = 0;
	effectActiveCount = 0;
	effectBlockSightCount = 0;
	effectClusterCount = 0;
}

void FX_Free( bool bRemoveTemplates )
{
	FX_KillAllEffects();
	if ( !theFxScheduler )
		return;
	theFxScheduler->Clean(bRemoveTemplates, 0);
	if ( !bRemoveTemplates )
		return;
	delete theFxScheduler;
	theFxScheduler = 0;
	fxSchedulers[Net_LocalClientNum()] = 0;
}

// Original name unknown.
void FX_Reset()
{
	FX_KillAllEffects();
	theFxScheduler->Clean(false, 0);
}

bool FX_GetBoneOrientation( const FxBoltInfo *bolt, orientation_t *orient )
{
#ifdef EFFECTSED
	// the editor has no bones to bolt to
	return false;
#elif defined(DEDICATED)
	printf("FX_GetBoneOrientation called!\n");
	return false;
#else
	float dobjAxis[4][3];
	float boneAxis[3][3];
	vec3_t end;
	DObj_s *obj;
	DObjAnimMat *boneMtx;
	DObjAnimMat *mats;

	CG_GetDObjOrientation(bolt->dobjHandle, dobjAxis);
	if ( bolt->boneIndex < 0 )
	{
		VectorCopy(dobjAxis[3], orient->origin);
		AxisCopy(dobjAxis, orient->axis);
		return true;
	}

	obj = Com_GetClientDObj(bolt->dobjHandle, 0);
	if ( !obj )
		return false;
	if ( bolt->boneIndex >= DObjNumBones(obj) )
		return false;

	CG_DObjCalcBoneGeneric(bolt->dobjHandle, 0, bolt->boneIndex);
	mats = DObjGetRotTransArray(obj);
	if ( !mats )
		return false;

	boneMtx = mats + bolt->boneIndex;
	ConvertQuatToMat(boneMtx, boneAxis);
	MatrixMultiply(boneAxis, dobjAxis, orient->axis);
	MatrixTransformVector43(boneMtx->trans, dobjAxis, orient->origin);

	if ( fx_debugBolt->current.decimal != 0.0f )
	{
		VectorMA(orient->origin, fx_debugBolt->current.decimal, orient->axis[0], end);
		CL_AddDebugLine(orient->origin, end, colorRed, 1, 0, 0);
		VectorMA(orient->origin, fx_debugBolt->current.decimal, orient->axis[1], end);
		CL_AddDebugLine(orient->origin, end, colorGreen, 1, 0, 0);
		VectorMA(orient->origin, fx_debugBolt->current.decimal, orient->axis[2], end);
		CL_AddDebugLine(orient->origin, end, colorBlue, 1, 0, 0);
	}
	return true;
#endif
}

#ifndef EFFECTSED

void FX_InitServer()
{
	g_effectVisArrayCount = 0;
}

#endif

int FX_Init( bool rendererExists )
{
#line 344
	assert( Sys_IsMainThread() );
	if ( !fxInitialized[Net_LocalClientNum()] )
	{
		fxInitialized[Net_LocalClientNum()] = 1;
		effectActiveCountBolt = 0;
		effectActiveCountNonBolt = 0;
		effectActiveCount = 0;
		effectBlockSightCount = 0;
		effectClusterCount = 0;
	}
	FX_Free(true);
	g_rendererExists = rendererExists;
#line 360
	assert( !theFxScheduler );
	theFxScheduler = new FxScheduler;
	FX_InitTemplates();
	fxSchedulers[Net_LocalClientNum()] = theFxScheduler;
#line 367
	assert( theFxHelper );
	theFxHelper->Init();
	return 1;
}

// Original name unknown.
static inline void FX_SwapBolt( int i, int j )
{
	Effect *temp;

	temp = effectListBolt[i];
	effectListBolt[i] = effectListBolt[j];
	effectListBolt[j] = temp;
}

// Original name unknown.
static inline void FX_SwapNonBolt( int i, int j )
{
	Effect *temp;

	temp = effectListNonBolt[i];
	effectListNonBolt[i] = effectListNonBolt[j];
	effectListNonBolt[j] = temp;
}

// Original name unknown.
static void FX_RemoveEffect( Effect *fx, bool bDie )
{
	if ( bDie )
		fx->Die();
	if ( fx->mFlags & 0x1000 )
		effectBlockSightCount--;
}

static void FX_FreeMemberBolt( int index, bool bDie )
{
	Effect *effect;

	effect = effectListBolt[index];
#line 414
	assert( effect );
	FX_SwapBolt(index, --privateEffectActiveCountBolt);
	FX_RemoveEffect(effect, bDie);
}

static void FX_FreeMemberNonBolt( int index, bool bDie )
{
	Effect *effect;

	effect = effectListNonBolt[index];
#line 427
	assert( effect );
	FX_SwapNonBolt(index, --privateEffectActiveCountNonBolt);
	FX_RemoveEffect(effect, bDie);
}

// Original name unknown.
static void FX_EffectLimitReached()
{
#ifdef EFFECTSED
	static int hitCount;
	static unsigned long lastHitTime;

	if ( theFxScheduler->WasLimitWarned() )
		return;
	if ( GetTickCount() - lastHitTime < 50 )
	{
		if ( ++hitCount >= 3 )
		{
			theFxScheduler->SetLimitWarned();
			hitCount = 0;
			return;
		}
	}
	else
	{
		hitCount = 0;
	}
	lastHitTime = GetTickCount();
#elif !defined(DEDICATED)
	if ( com_statmon->current.boolean )
		StatMon_Warning(3, 3000, "gfx/2d/warning@maxeffects.jpg");
#endif
}

// Original name unknown.
static Effect **FX_AllocBolt()
{
	int count;

#line 473
	assertMsg( (effectActiveCount >= 0 && effectActiveCount <= 1800), "(effectActiveCount) = %i", effectActiveCount );
	count = ++effectActiveCount;
	if ( count <= 1800 )
	{
		++effectActiveCountBolt;
		return &effectListBolt[effectActiveCountBolt - 1];
	}
	--effectActiveCount;
	return 0;
}

// Original name unknown.
static Effect **FX_AllocNonBolt()
{
	int count;

#line 502
	assertMsg( (effectActiveCount >= 0 && effectActiveCount <= 1800), "(effectActiveCount) = %i", effectActiveCount );
	count = ++effectActiveCount;
	if ( count <= 1800 )
	{
		++effectActiveCountNonBolt;
		return &effectListNonBolt[effectActiveCountNonBolt - 1];
	}
	--effectActiveCount;
	return 0;
}

#ifdef EFFECTSED

// Original name unknown.
bool FX_EffectsActive()
{
	return effectActiveCount > 0 || theFxScheduler->mScheduledCount > 0;
}

#endif

#ifndef EFFECTSED

// Original name unknown.
#ifndef COD2SP
float FX_GetEffectVisibility( const vec3_t start, const vec3_t end )
{
	Effect *fx;
	int i;
	vec3_t dir;
	float len;
	float halfLen;
	float visibility;

	if ( !effectBlockSightCount )
		return 1.0f;
	VectorSubtract(end, start, dir);
	len = Vec3Normalize(dir);
	if ( len < fx_visMinTraceDist->current.decimal )
		return 1.0f;
	halfLen = len * 0.5f;
	visibility = 1.0f;
	for ( i = 0; i < effectActiveCountNonBolt; i++ )
	{
		fx = effectListNonBolt[i];
		if ( fx->mFlags & 0x1000 )
			visibility *= fx->GetVisibility(start, dir, halfLen);
	}
	for ( i = 0; i < effectActiveCountBolt; i++ )
	{
		fx = effectListBolt[i];
		if ( fx->mFlags & 0x1000 )
			visibility *= fx->GetVisibility(start, dir, halfLen);
	}
	return visibility;
}

// Original name unknown.
#endif // COD2SP
void FX_AddVisibility()
{
	Effect *fx;
	int i;

	g_effectVisArrayCount = 0;
	if ( !effectBlockSightCount )
		return;
	for ( i = 0; i < effectActiveCountNonBolt; i++ )
	{
		fx = effectListNonBolt[i];
		if ( fx->mFlags & 0x1000 )
			fx->AddVisibility();
	}
	for ( i = 0; i < effectActiveCountBolt; i++ )
	{
		fx = effectListBolt[i];
		if ( fx->mFlags & 0x1000 )
			fx->AddVisibility();
	}
}

float FX_GetServerVisibility( const vec3_t start, const vec3_t end )
{
	int i;
	vec3_t dir;
	float len;
	float halfLen;
	float visibility;
	EffectVisInfo *vis;
	vec3_t delta;
	vec3_t closest;
	float proj;
	float distSq;

	if ( !g_effectVisArrayCount )
		return 1.0f;
	VectorSubtract(end, start, dir);
	len = Vec3Normalize(dir);
	if ( len < fx_visMinTraceDist->current.decimal )
		return 1.0f;
	halfLen = len * 0.5f;
	visibility = 1.0f;
	for ( i = 0; i < g_effectVisArrayCount; i++ )
	{
		vis = &g_effectVisArray[i];
		VectorSubtract(vis->origin, start, delta);
		proj = DotProduct(delta, dir);
		if ( I_fabs(proj - halfLen) > halfLen )
			continue;
		VectorMA(start, proj, dir, closest);
		distSq = Vec3DistanceSq(vis->origin, closest);
		if ( distSq >= vis->radiusSq )
			continue;
		visibility *= vis->visibility;
	}
	return visibility;
}

#endif

// Original name unknown.
static void FX_FreeRemovedBolt()
{
	Effect *fx;
	int i;

#line 711
	assert( Sys_IsMainThread() );
	for ( i = privateEffectActiveCountBolt; i < initialEffectActiveCountBolt; )
	{
		fx = effectListBolt[i];
		FX_FreeEffectInCluster(fx->mClusterId);
		delete fx;
		effectActiveCountBolt--;
		effectListBolt[i] = effectListBolt[effectActiveCountBolt];
		i++;
		effectActiveCount--;
#line 724
		assert( effectActiveCount == effectActiveCountBolt + effectActiveCountNonBolt );
	}
}

// Original name unknown.
static void FX_FreeRemovedNonBolt()
{
	Effect *fx;
	int i;

#line 734
	assert( Sys_IsMainThread() );
	for ( i = privateEffectActiveCountNonBolt; i < initialEffectActiveCountNonBolt; )
	{
		fx = effectListNonBolt[i];
		FX_FreeEffectInCluster(fx->mClusterId);
		delete fx;
		effectActiveCountNonBolt--;
		effectListNonBolt[i] = effectListNonBolt[effectActiveCountNonBolt];
		i++;
		effectActiveCount--;
#line 747
		assert( effectActiveCount == effectActiveCountBolt + effectActiveCountNonBolt );
	}
}

#ifndef EFFECTSED
#ifndef COD2SP

void FX_Rewind( int time )
{
	int i;

	privateEffectActiveCountBolt = effectActiveCountBolt;
	initialEffectActiveCountBolt = effectActiveCountBolt;
	i = 0;
	while ( i < privateEffectActiveCountBolt )
	{
		if ( effectListBolt[i]->GetTimeStart() > time )
			FX_FreeMemberBolt(i, false);
		else
			i++;
	}
	FX_FreeRemovedBolt();
	privateEffectActiveCountNonBolt = effectActiveCountNonBolt;
	initialEffectActiveCountNonBolt = effectActiveCountNonBolt;
	i = 0;
	while ( i < privateEffectActiveCountNonBolt )
	{
		if ( effectListNonBolt[i]->GetTimeStart() > time )
			FX_FreeMemberNonBolt(i, false);
		else
			i++;
	}
	FX_FreeRemovedNonBolt();
	theFxScheduler->Clean(false, 0);
}
#endif // COD2SP

// Original name unknown.
static void FX_ArchiveEffect( Effect *fx, FxArchive *arch )
{
	arch->WriteByte(fx->TypeID());
	arch->WriteInt(fx->mTimeEnd);
	fx->Archive(arch);
}

int FX_Save( MemoryFile *memFile )
{
	FxArchive arch;
	int i;
	Effect *fx;

	arch.BeginWriting(memFile);
	theFxHelper->Archive(&arch);
	theFxScheduler->Archive(&arch);
	for ( i = 0; i < effectActiveCountBolt; i++ )
	{
		fx = effectListBolt[i];
		FX_ArchiveEffect(fx, &arch);
	}
	for ( i = 0; i < effectActiveCountNonBolt; i++ )
	{
		fx = effectListNonBolt[i];
		FX_ArchiveEffect(fx, &arch);
	}
	arch.WriteByte(0);
	return arch.UsedBytes();
}

// Original name unknown.
static const PrimitiveTemplate *FX_GetPrimTemplate( const EffectTemplate *fx, int index )
{
	const PrimitiveTemplate *primTemp;

	if ( index >= fx->mPrimitiveCount )
		return 0;
	primTemp = fx->mPrimitives[index];
	return primTemp;
}

int FX_Restore( MemoryFile *memFile )
{
	int i;
	int type;
	int timeEnd;
	Effect *fx;
	FxArchive arch;
	const PrimitiveTemplate *primTemp;

	FX_Free(false);
	arch.BeginReading(memFile);
	theFxHelper->Archive(&arch);
	theFxScheduler->Archive(&arch);
	for ( i = 0; ; i++ )
	{
		type = arch.ReadByte();
		if ( !type )
			break;
		timeEnd = arch.ReadInt();
		switch ( type )
		{
		case PT_PARTICLE:
			fx = new Particle;
			break;
		case PT_LINE:
			fx = new Line;
			break;
		case PT_TAIL:
			fx = new Tail;
			break;
		case PT_CYLINDER:
			fx = new Cylinder;
			break;
		case PT_EMITTER:
			fx = new Emitter;
			break;
		case PT_ORIENTEDPARTICLE:
			fx = new OrientedParticle;
			break;
		case PT_LIGHT:
			fx = new Light;
			break;
		case PT_SCREENFLASH:
			fx = new Flash;
			break;
		case PT_CLOUD:
			fx = new Cloud;
			break;
		default:
			continue;
		}
		fx->Archive(&arch);
		primTemp = FX_GetPrimTemplate(fx->GetFx(), fx->GetPrimIndex());
		if ( !primTemp )
		{
			delete fx;
			continue;
		}
		fx->FixupArchiveLoad(primTemp);
		if ( fx->mFlags & 0x1000 )
			effectBlockSightCount++;
		if ( fx->mBolt.IsValid() )
		{
			effectListBolt[effectActiveCountBolt] = fx;
			effectActiveCountBolt++;
			effectActiveCount++;
		}
		else
		{
			effectListNonBolt[effectActiveCountNonBolt] = fx;
			effectActiveCountNonBolt++;
			effectActiveCount++;
		}
	}
	return arch.UsedBytes();
}

#endif

static int CompareSortedEffects( const void *e0, const void *e1 )
{
	int unused;
	const SortedEffect *se2;
	const SortedEffect *se1;
	Effect *fx2;
	Effect *fx1;
	int delta;
	int result;
	int order;
	int unused2;

	se1 = (const SortedEffect *)e0;
	se2 = (const SortedEffect *)e1;
	fx1 = se1->fx;
	fx2 = se2->fx;
	delta = fx1->mSortGroup - fx2->mSortGroup;
	if ( delta )
	{
		result = delta;
	}
	else
	{
		delta = clusterSort[fx1->mClusterId] - clusterSort[fx2->mClusterId];
		if ( delta )
		{
			result = delta;
		}
		else
		{
			delta = (int)fx1->mRefEnt.customMaterial - (int)fx2->mRefEnt.customMaterial;
			if ( delta )
			{
				result = delta;
			}
			else
			{
				if ( se1->distSq < se2->distSq )
					order = 1;
				else
					order = -1;
				result = order;
			}
		}
	}
	return result;
}

static int CompareSortedClusters( const void *e0, const void *e1 )
{
	const SortedCluster *sc2;
	const SortedCluster *sc1;
	int result;
	int unused;

	sc1 = (const SortedCluster *)e0;
	sc2 = (const SortedCluster *)e1;
	if ( sc1->distSq < sc2->distSq )
		result = 1;
	else
		result = -1;
	return result;
}

// Original name unknown.
static void FX_SortEffects( SortedEffect *list, int count )
{
	int i;
	SortedCluster sorted[1800];
	int rank[1800];

	for ( i = 0; i < effectClusterCount; i++ )
	{
		sorted[i].clusterId = i;
		sorted[i].distSq = Vec3DistanceSq(effectClusters[i].origin, theFxHelper->mCamera.vieworg);
	}
	qsort(sorted, effectClusterCount, sizeof(SortedCluster), CompareSortedClusters);
	for ( i = 0; i < effectClusterCount; i++ )
		rank[sorted[i].clusterId] = i;
	clusterSort = rank;
	qsort(list, count, sizeof(SortedEffect), CompareSortedEffects);
	clusterSort = 0;
}
#ifndef COD2SP

#ifndef EFFECTSED

void FX_UpdateAllBolt()
{
	int i;
	Effect *fx;

	privateEffectActiveCountBolt = effectActiveCountBolt;
	initialEffectActiveCountBolt = effectActiveCountBolt;
	for ( i = 0; i < privateEffectActiveCountBolt; )
	{
		fx = effectListBolt[i];
		if ( theFxHelper->mTime > fx->mTimeEnd )
		{
			fx->ClearFlags(0x400);
			FX_FreeMemberBolt(i, true);
		}
		else if ( !fx->Update() )
		{
			FX_FreeMemberBolt(i, true);
		}
		else
		{
			i++;
		}
	}
	FX_FreeRemovedBolt();
}

void FX_UpdateAllNonBolt()
{
	int i;
	Effect *fx;

	privateEffectActiveCountNonBolt = effectActiveCountNonBolt;
	initialEffectActiveCountNonBolt = effectActiveCountNonBolt;
	for ( i = 0; i < privateEffectActiveCountNonBolt; )
	{
		fx = effectListNonBolt[i];
		if ( theFxHelper->mTime > fx->mTimeEnd )
		{
			fx->ClearFlags(0x400);
			FX_FreeMemberNonBolt(i, true);
		}
		else if ( !fx->Update() )
		{
			FX_FreeMemberNonBolt(i, true);
		}
		else
		{
			i++;
		}
	}
	FX_FreeRemovedNonBolt();
}

#endif
#endif // COD2SP

static void FX_UpdateAllBeforeDrawBolt( int startEffectIndex )
{
	Effect *effect;
	bool keep;
	int effectIndex;

	initialEffectActiveCountBolt = privateEffectActiveCountBolt;
	for ( effectIndex = startEffectIndex; effectIndex < privateEffectActiveCountBolt; )
	{
		effect = effectListBolt[effectIndex];
#line 1117
		assert( effect );
		if ( theFxHelper->mTime > effect->mTimeEnd )
		{
			effect->ClearFlags(0x400);
			FX_FreeMemberBolt(effectIndex, true);
		}
		else
		{
			keep = effect->Update();
			if ( !keep )
				FX_FreeMemberBolt(effectIndex, true);
			else
				effectIndex++;
		}
	}
}

// Original name unknown.
static void FX_CollectVisibleBolt()
{
	Effect *effect;
	int i;

	for ( i = cullEffectCountBolt; i < privateEffectActiveCountBolt; i++ )
	{
		effect = effectListBolt[i];
#line 1153
		assert( effect );
#ifndef EFFECTSED
		if ( fx_cull->current.boolean && effect->Cull() )
#else
		if ( effect->Cull() )
#endif
			continue;
		visibleEffectsBolt[visibleEffectCountBolt].fx = effect;
		visibleEffectsBolt[visibleEffectCountBolt].distSq = Vec3DistanceSq(effect->mRefEnt.origin, theFxHelper->mCamera.vieworg);
		visibleEffectCountBolt++;
	}
	cullEffectCountBolt = privateEffectActiveCountBolt;
}

static void FX_UpdateAllBeforeDrawNonBolt( int startEffectIndex )
{
	Effect *effect;
	bool keep;
	int effectIndex;

	initialEffectActiveCountNonBolt = privateEffectActiveCountNonBolt;
	for ( effectIndex = startEffectIndex; effectIndex < privateEffectActiveCountNonBolt; )
	{
		effect = effectListNonBolt[effectIndex];
#line 1184
		assert( effect );
		if ( theFxHelper->mTime > effect->mTimeEnd )
		{
			effect->ClearFlags(0x400);
			FX_FreeMemberNonBolt(effectIndex, true);
		}
		else
		{
			keep = effect->Update();
			if ( !keep )
				FX_FreeMemberNonBolt(effectIndex, true);
			else
				effectIndex++;
		}
	}
}

// Original name unknown.
static void FX_CollectVisibleNonBolt()
{
	Effect *effect;
	int i;

#ifndef EFFECTSED
	if ( !fx_camera_valid )
		return;
#endif
	for ( i = cullEffectCountNonBolt; i < privateEffectActiveCountNonBolt; i++ )
	{
		effect = effectListNonBolt[i];
#line 1221
		assert( effect );
#ifndef EFFECTSED
		if ( fx_cull->current.boolean && effect->Cull() )
#else
		if ( effect->Cull() )
#endif
			continue;
		visibleEffectsNonBolt[visibleEffectCountNonBolt].fx = effect;
		visibleEffectsNonBolt[visibleEffectCountNonBolt].distSq = Vec3DistanceSq(effect->mRefEnt.origin, theFxHelper->mCamera.vieworg);
		visibleEffectCountNonBolt++;
	}
	cullEffectCountNonBolt = privateEffectActiveCountNonBolt;
}

void FX_DrawAll()
{
	int effectIndex;

#line 1244
	assert( Sys_IsMainThread() );
	FX_CollectVisibleNonBolt();
	FX_CollectVisibleBolt();
	for ( effectIndex = 0; effectIndex < visibleEffectCountBolt; effectIndex++ )
	{
		visibleEffectsNonBolt[visibleEffectCountNonBolt] = visibleEffectsBolt[effectIndex];
		visibleEffectCountNonBolt++;
	}
#ifdef EFFECTSED
	FX_SortEffects(visibleEffectsNonBolt, visibleEffectCountNonBolt);
	for ( effectIndex = 0; effectIndex < visibleEffectCountNonBolt; effectIndex++ )
		visibleEffectsNonBolt[effectIndex].fx->Draw();
	Editor_SetStatusCounts(effectActiveCount, theFxScheduler->mScheduledCount, visibleEffectCountNonBolt);
#else
	FX_AddVisibility();
	if ( fx_sort->current.boolean )
		FX_SortEffects(visibleEffectsNonBolt, visibleEffectCountNonBolt);
	if ( fx_draw->current.boolean )
	{
		for ( effectIndex = 0; effectIndex < visibleEffectCountNonBolt; effectIndex++ )
			visibleEffectsNonBolt[effectIndex].fx->Draw();
	}
	if ( fx_debug->current.boolean )
	{
		FX_Print("Active    FX: %i\n", effectActiveCount);
		FX_Print("Drawn     FX: %i\n", visibleEffectCountNonBolt);
		FX_Print("Scheduled FX: %i\n", theFxScheduler->mScheduledCount);
	}
#endif
}

static void FX_CalcOriginAndAxis( EffectPrimitive *prim, vec3_t orgOut, const vec3_t origin, vec3_t ax[3] )
{
	float x;
	float y;
	float width;
	float height;
	float sinYaw;
	float cosYaw;
	float sinPitch;
	float cosPitch;
	float len;
	vec3_t temp;
	vec3_t pt;
	vec2_t offset; // along and away from the axis; original name unknown
	vec3_t up = { 0.0f, 0.0f, 1.0f };
	vec3_t org;
	const orientation_t *or_;
	const PrimitiveTemplate *primTemp;

#line 1312
	assert( prim );
	primTemp = prim->primTemp;
#line 1316
	assert( primTemp );
	if ( primTemp->mSpawnFlags & 0x40 )
		VectorSet(org, primTemp->mOrigin1X.GetVal(), primTemp->mOrigin1Y.GetVal(), primTemp->mOrigin1Z.GetVal());
	else
		AxisTransformVector(ax, primTemp->mOrigin1X.GetVal(), primTemp->mOrigin1Y.GetVal(), primTemp->mOrigin1Z.GetVal(), org);
	VectorAdd(org, origin, org);
	if ( primTemp->mSpawnFlags & 1 )
	{
		x = flrand(0.0f, 360.0f) * (M_PI / 180.0f);
		FastSinCos(x, &sinYaw, &cosYaw);
		y = flrand(0.0f, 180.0f) * (M_PI / 180.0f);
		FastSinCos(y, &sinPitch, &cosPitch);
		width = primTemp->mRadius.GetVal();
		height = primTemp->mHeight.GetVal();
		VectorSet(temp, sinYaw * width * sinPitch, cosYaw * width * sinPitch, cosPitch * height);
		VectorAdd(org, temp, org);
		if ( primTemp->mSpawnFlags & 2 )
		{
			len = Vec3Length(temp);
			if ( len != 0.0f )
			{
				VectorScale(temp, 1.0f / len, ax[0]);
				MakeNormalVectors(ax[0], ax[1], ax[2]);
#line 1349
				assertVec3( Vec3IsNormalized( ax[0] ), ax[0] );
				assertVec3( Vec3IsNormalized( ax[1] ), ax[1] );
				assertVec3( Vec3IsNormalized( ax[2] ), ax[2] );
			}
		}
	}
	else if ( primTemp->mSpawnFlags & 4 )
	{
		offset[0] = flrand(-0.5f, 0.5f) * primTemp->mHeight.GetVal();
		offset[1] = primTemp->mRadius.GetVal();
		VectorScale(ax[1], offset[1], pt);
		VectorMA(pt, offset[0], ax[0], pt);
		RotatePointAroundVector(temp, ax[0], pt, flrand(0.0f, 360.0f));
		VectorAdd(org, temp, org);
		if ( primTemp->mSpawnFlags & 2 )
		{
			len = Vec3Length(temp);
			if ( len != 0.0f )
			{
				VectorScale(temp, 1.0f / len, ax[0]);
#line 1375
				assertVec3( Vec3IsNormalized( ax[0] ), ax[0] );
				if ( I_fabs(ax[0][2]) >= 0.999f )
					VectorSet(up, 0.0f, 1.0f, 0.0f);
				Vec3Cross(up, ax[0], ax[1]);
				Vec3Normalize(ax[1]);
#line 1385
				assertVec3( Vec3IsNormalized( ax[1] ), ax[1] );
				Vec3Cross(ax[0], ax[1], ax[2]);
#line 1388
				assertVec3( Vec3IsNormalized( ax[2] ), ax[2] );
			}
		}
	}
	if ( prim->boltFrame.IsValid() )
	{
		or_ = prim->boltFrame.Get()->GetOrientation();
#line 1396
		assert( or );
		OrientationPosFromWorldPos(or_, org, orgOut);
	}
	else
	{
		VectorCopy(org, orgOut);
	}
}

void FX_CalcOrigin2( const PrimitiveTemplate *primTemp, const vec3_t org, vec3_t org2, const vec3_t origin, const vec3_t *ax )
{
	trace_t tr;
	vec3_t temp;
	vec3_t delta;

#line 1411
	assert( primTemp );
	assert( primTemp->mType == PT_LINE );
	if ( primTemp->mSpawnFlags & 8 )
	{
		VectorMA(org, 16384.0f, ax[0], temp);
		if ( primTemp->mSpawnFlags & 0x20 )
		{
			if ( ( primTemp->mSpawnFlags & 0x80 ) != 0 )
			{
				VectorSet(org2, primTemp->mOrigin2X.GetVal(), primTemp->mOrigin2Y.GetVal(), primTemp->mOrigin2Z.GetVal());
				VectorAdd(org2, temp, temp);
			}
			else
			{
				AxisTransformVector(ax, primTemp->mOrigin2X.GetVal(), primTemp->mOrigin2Y.GetVal(), primTemp->mOrigin2Z.GetVal(), delta);
				VectorAdd(temp, delta, temp);
			}
		}
		theFxHelper->Trace(&tr, org, vec3_origin, vec3_origin, temp, -1, 1);
		Vec3Lerp(org, temp, tr.fraction, org2);
		if ( primTemp->mSpawnFlags & 0x10 )
			theFxScheduler->PlayEffect(primTemp->mImpactFxHandles.GetEffect(), org2, tr.normal);
	}
	else
	{
		if ( ( primTemp->mSpawnFlags & 0x80 ) != 0 )
			VectorSet(org2, primTemp->mOrigin2X.GetVal(), primTemp->mOrigin2Y.GetVal(), primTemp->mOrigin2Z.GetVal());
		else
			AxisTransformVector(ax, primTemp->mOrigin2X.GetVal(), primTemp->mOrigin2Y.GetVal(), primTemp->mOrigin2Z.GetVal(), org2);
		VectorAdd(org2, origin, org2);
	}
}

// Original name unknown.
static void FX_ApplyLateStart( const PrimitiveTemplate *primTemp, Particle *particle, vec3_t origin, int lateTime )
{
	vec3_t delta;
	float scale;

#line 1461
	assert( primTemp );
	assertMsg( (primTemp->mType == PT_PARTICLE || primTemp->mType == PT_ORIENTEDPARTICLE || primTemp->mType == PT_TAIL || primTemp->mType == PT_EMITTER|| primTemp->mType == PT_CLOUD), "(primTemp->mType) = %i", primTemp->mType );
	if ( lateTime > 0 )
	{
		scale = lateTime * 0.001f;
		particle->IntegrateTotalVelocity(lateTime, delta);
		VectorMA(origin, scale, delta, origin);
	}
}

static bool FX_AddPrimitive( EffectPrimitive *prim, Effect *pEffect, const vec3_t origin )
{
	Effect **item;
	const PrimitiveTemplate *primTemp;
	int clusterId;

#line 1485
	assert( prim );
	primTemp = prim->primTemp;
#line 1489
	assert( primTemp );
	assert( pEffect );
	assert( prim->fx );
	if ( prim->boltFrame.IsValid() )
		item = FX_AllocBolt();
	else
		item = FX_AllocNonBolt();
	clusterId = FX_GetCluster(origin);
	if ( !item )
	{
		FX_EffectLimitReached();
		return false;
	}
	if ( primTemp->mAttributeFlags & 0x1000 )
		effectBlockSightCount++;
	*item = pEffect;
	pEffect->SetFlags(primTemp->mAttributeFlags);
	pEffect->SetTimeStartEnd(theFxHelper->mTime, theFxHelper->mTime + (int)primTemp->mLife.GetVal());
	pEffect->SetFx(prim->fx);
	pEffect->SetPrimIndex(primTemp->mParentPrimIndex);
	pEffect->SetGroupFlags(primTemp->mGroupFlags);
	pEffect->SetMin(primTemp->mMin);
	pEffect->SetMax(primTemp->mMax);
	pEffect->SetDeathFx(primTemp->mDeathFxHandles.GetEffect());
	pEffect->SetImpactFx(primTemp->mImpactFxHandles.GetEffect());
	pEffect->CreateChannelInstances(primTemp);
	pEffect->SetBoltFrame(&prim->boltFrame);
	pEffect->mClusterId = clusterId;
	return true;
}

void FX_SetSortGroup( Effect *fx )
{
	fx->mSortGroup = 0;
	if ( fx->mRefEnt.customMaterial && theFxHelper->IsMaterialRefractive(fx->mRefEnt.customMaterial) )
		fx->mSortGroup = -1;
}

static void FX_SetMaterialAndSequenceParams( const PrimitiveTemplate *primTemp, Particle *particle, int killTime, int indexInBatch )
{
	TMediaElement material;
	int subimageCount;
	int startFrame;
	float playRate;

#line 1558
	assert( primTemp );
	assert( particle );
	assert( FX_GetPrimMediaType( primTemp->mType ) == MEDIA_MATERIALS );
	material = primTemp->mMediaHandles.GetHandle();
	if ( !material.material )
	{
		startFrame = 0;
		playRate = 0.0f;
	}
	else
	{
		subimageCount = theFxHelper->GetMaterialSubimageCount(material.material);
#line 1572
		assert( subimageCount > 0 );
		if ( subimageCount == 1 )
		{
			startFrame = 0;
			playRate = 0.0f;
		}
		else
		{
#line 1581
			assert( primTemp->mSequenceFixedFrameValue > 0 );
			if ( primTemp->mSequenceStartFrameMode == 0 )
			{
				startFrame = primTemp->mSequenceFixedFrameValue - 1;
			}
			else if ( primTemp->mSequenceStartFrameMode == 1 )
			{
				startFrame = irand(0, subimageCount);
			}
			else if ( primTemp->mSequenceStartFrameMode == 2 )
			{
				startFrame = indexInBatch;
			}
			else
			{
#line 1597
				assertFailMsg(0, "Unhandled case");
				startFrame = 0;
			}
			if ( primTemp->mSequencePlayRateMode == 0 )
			{
				playRate = primTemp->mSequenceFixedFpsValue / 1000.0f;
			}
			else if ( primTemp->mSequencePlayRateMode == 1 )
			{
				playRate = (float)subimageCount / killTime;
			}
			else
			{
#line 1611
				assertFailMsg(0, "Unhandled case");
				playRate = 0.0f;
			}
#line 1615
			vassert( (startFrame >= 0), "(startFrame) = %i", startFrame );
			vassert( (playRate >= 0), "(playRate) = %g", playRate );
		}
	}
	particle->SetStartFrame(startFrame);
	particle->SetPlayRate(playRate);
	particle->SetLoopMode(primTemp->mSequenceLoopMode);
	particle->SetLoopTimes(primTemp->mSequenceLoopTimes);
	particle->SetMaterial(material.material);
	FX_SetSortGroup(particle);
}

static void FX_InitParticle( EffectPrimitive *prim, Particle *particle, vec3_t newOrigin, const vec3_t origin, vec3_t ax[3], int indexInBatch )
{
	const PrimitiveTemplate *primTemp;

#line 1634
	assert( prim );
	primTemp = prim->primTemp;
#line 1638
	assert( primTemp );
	if ( primTemp->mAttributeFlags & 0x2000 )
		particle->SetRandomColorsWeight(flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x4000 )
		particle->SetRandomAlphaWeight(flrand(0.0f, 1.0f));
	if ( ( primTemp->mAttributeFlags & 0x8000 ) != 0 )
		particle->SetRandomSizeWeight(flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x10000 )
		particle->SetRandomSize2Weight(flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x40000 )
		particle->SetRandomRotationDeltaWeight(flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x80000 )
		particle->SetRandomVelocityWeights(flrand(0.0f, 1.0f), flrand(0.0f, 1.0f), flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x100000 )
		particle->SetRandomVelocity2Weights(flrand(0.0f, 1.0f), flrand(0.0f, 1.0f), flrand(0.0f, 1.0f));
	particle->SetGravity(primTemp->mGravity.GetVal());
	particle->SetWindWeight(primTemp->mWindModifier.GetVal());
	FX_CalcOriginAndAxis(prim, newOrigin, origin, ax);
	particle->SetAxis(ax);
	particle->SetNonUniformScale(primTemp->mNonUniformScale);
	particle->SetElasticity(primTemp->mElasticity.GetVal());
	particle->SetRotation(primTemp->mRotation.GetVal());
}

void FX_AddParticle( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Particle *particle;
	vec3_t newOrigin;
	bool success;

#line 1674
	assert( prim );
	particle = new Particle;
	if ( !particle )
		return;
	success = FX_AddPrimitive(prim, particle, origin);
	if ( !success )
	{
		delete particle;
		return;
	}
	FX_InitParticle(prim, particle, newOrigin, origin, ax, indexInBatch);
	FX_SetMaterialAndSequenceParams(prim->primTemp, particle, particle->GetLifeTime(), indexInBatch);
	FX_ApplyLateStart(prim->primTemp, particle, newOrigin, lateTime);
	particle->SetOrigin1(newOrigin);
}

void FX_AddLine( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Line *line;
	TMediaElement material;
	vec3_t newOrigin;
	vec3_t org2;
	vec3_t startOut;
	vec3_t end;
	vec3_t localEnd;
	const orientation_t *or_;
	bool success;
	const PrimitiveTemplate *primTemp;

#line 1706
	assert( prim );
	line = new Line;
	if ( !line )
		return;
	success = FX_AddPrimitive(prim, line, origin);
	if ( !success )
	{
		delete line;
		return;
	}
	FX_CalcOriginAndAxis(prim, newOrigin, origin, ax);
	line->SetAxis(ax);
	primTemp = prim->primTemp;
#line 1724
	assert( primTemp );
	FX_CalcOrigin2(primTemp, newOrigin, org2, origin, ax);
	VectorCopy(newOrigin, startOut);
	VectorCopy(org2, end);
#line 1731
	assert( FX_GetPrimMediaType( primTemp->mType ) == MEDIA_MATERIALS );
	material = primTemp->mMediaHandles.GetHandle();
	if ( prim->boltFrame.IsValid() )
	{
		or_ = prim->boltFrame.Get()->GetOrientation();
#line 1738
		assert( or );
		OrientationPosFromWorldPos(or_, end, localEnd);
		line->SetOrigin2(localEnd);
	}
	else
	{
		line->SetOrigin2(end);
	}
	line->SetOrigin1(startOut);
	line->SetMaterial(material.material);
	if ( primTemp->mAttributeFlags & 0x2000 )
		line->SetRandomColorsWeight(flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x4000 )
		line->SetRandomAlphaWeight(flrand(0.0f, 1.0f));
	if ( ( primTemp->mAttributeFlags & 0x8000 ) != 0 )
		line->SetRandomSizeWeight(flrand(0.0f, 1.0f));
	if ( primTemp->mAttributeFlags & 0x10000 )
		line->SetRandomSize2Weight(flrand(0.0f, 1.0f));
	FX_SetSortGroup(line);
}

void FX_AddTail( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Tail *tail;
	vec3_t newOrigin;
	vec3_t end;
	bool success;

#line 1769
	assert( prim );
	tail = new Tail;
	if ( !tail )
		return;
	success = FX_AddPrimitive(prim, tail, origin);
	if ( !success )
	{
		delete tail;
		return;
	}
	FX_InitParticle(prim, tail, newOrigin, origin, ax, indexInBatch);
	FX_SetMaterialAndSequenceParams(prim->primTemp, tail, tail->GetLifeTime(), indexInBatch);
	FX_ApplyLateStart(prim->primTemp, tail, newOrigin, lateTime);
	VectorMA(newOrigin, -1.0f, ax[0], end);
	tail->SetOrigin1(newOrigin);
	tail->SetOldOrigin(end);
	tail->randomLengthWeight = flrand(0.0f, 1.0f);
	tail->InitEndPoint();
}

void FX_AddCylinder( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Cylinder *cylinder;
	vec3_t newOrigin;
	vec3_t originOut;
	vec3_t normal;
	vec3_t localNormal;
	const orientation_t *or_;
	bool success;

#line 1806
	assert( prim );
	cylinder = new Cylinder;
	if ( !cylinder )
		return;
	success = FX_AddPrimitive(prim, cylinder, origin);
	if ( !success )
	{
		delete cylinder;
		return;
	}
	FX_InitParticle(prim, cylinder, newOrigin, origin, ax, indexInBatch);
	FX_SetMaterialAndSequenceParams(prim->primTemp, cylinder, cylinder->GetLifeTime(), indexInBatch);
	VectorCopy(newOrigin, originOut);
	VectorCopy(ax[0], normal);
	if ( prim->boltFrame.IsValid() )
	{
		or_ = prim->boltFrame.Get()->GetOrientation();
#line 1828
		assert( or );
		OrientationDirFromWorldDir(or_, normal, localNormal);
		cylinder->SetNormal(localNormal);
	}
	else
	{
		cylinder->SetNormal(normal);
	}
	cylinder->SetOrigin1(originOut);
}

void FX_AddEmitter( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Emitter *emitter;
	const EffectTemplate *emitFx;
	float density;
	float variance;
	TMediaElement model;
	vec3_t angles;
	vec3_t angleDelta;
	vec3_t temp;
	vec3_t newOrigin;
	vec3_t vel;
	const orientation_t *or_;
	bool success;
	const PrimitiveTemplate *primTemp;

#line 1857
	assert( prim );
	emitter = new Emitter;
	if ( !emitter )
		return;
	success = FX_AddPrimitive(prim, emitter, origin);
	if ( !success )
	{
		delete emitter;
		return;
	}
	FX_InitParticle(prim, emitter, newOrigin, origin, ax, indexInBatch);
	primTemp = prim->primTemp;
#line 1874
	assert( primTemp );
	FX_ApplyLateStart(primTemp, emitter, newOrigin, lateTime);
	VectorSet(angles, primTemp->mAngle1.GetVal(), primTemp->mAngle2.GetVal(), primTemp->mAngle3.GetVal());
	vectoangles(ax[0], temp);
	VectorAdd(angles, temp, angles);
	VectorSet(angleDelta, primTemp->mAngle1Delta.GetVal(), primTemp->mAngle2Delta.GetVal(), primTemp->mAngle3Delta.GetVal());
#line 1884
	assert( FX_GetPrimMediaType( primTemp->mType ) == MEDIA_MODELS );
	model = primTemp->mMediaHandles.GetHandle();
	emitFx = primTemp->mEmitterFxHandles.GetEffect();
	density = primTemp->mDensity.GetVal();
	variance = primTemp->mVariance.GetVal();
	if ( prim->boltFrame.IsValid() )
	{
		or_ = prim->boltFrame.Get()->GetOrientation();
#line 1895
		assert( or );
		emitter->SetLastBindOrg(or_->origin);
	}
	else
	{
		emitter->SetLastBindOrg(0);
	}
	if ( !model.model )
		emitter->ClearFlags(0x10);
	emitter->GetTotalVelocityAtTime0(vel);
	emitter->SetOrigin1(newOrigin);
	emitter->SetLastOrg(newOrigin);
	emitter->SetLastVel(vel);
	emitter->SetAngles(angles);
	emitter->SetAngleDelta(angleDelta);
	emitter->SetModel(model.model);
	emitter->SetEmitterFx(emitFx);
	emitter->SetDensity(density);
	emitter->SetVariance(variance);
	emitter->SetOldTime(theFxHelper->mTime);
	emitter->PickStep();
}

void FX_AddDecal( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	vec3_t newOrigin;

	FX_CalcOriginAndAxis(prim, newOrigin, origin, ax);
	theFxScheduler->CreateDecalEffect(prim->primTemp, newOrigin, ax);
}

void FX_AddFxRunner( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	vec3_t newOrigin;
	const PrimitiveTemplate *primTemp;

#line 1937
	assert( prim );
	FX_CalcOriginAndAxis(prim, newOrigin, origin, ax);
	primTemp = prim->primTemp;
#line 1943
	assert( primTemp );
	if ( prim->boltFrame.IsValid() )
		theFxScheduler->PlayEffect(primTemp->mPlayFxHandles.GetEffect(), newOrigin, 0, &prim->boltFrame.Get()->mBolt);
	else
		theFxScheduler->PlayEffect(primTemp->mPlayFxHandles.GetEffect(), newOrigin, ax, 0);
}

void FX_AddCameraShake( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	vec3_t newOrigin;
	const PrimitiveTemplate *primTemp;

#line 1957
	assert( prim );
	FX_CalcOriginAndAxis(prim, newOrigin, origin, ax);
	primTemp = prim->primTemp;
#line 1963
	assert( primTemp );
	theFxHelper->CameraShake(newOrigin, primTemp->mElasticity.GetVal(), (int)primTemp->mRadius.GetVal(), (int)primTemp->mLife.GetVal());
}

#ifdef EFFECTSED

// Original name unknown.
void FX_CountScheduledEffects()
{
	ScheduledEffect *sfx;
	int pendingCount;

	pendingCount = 0;
	for ( sfx = theFxScheduler->mScheduledHead; sfx; sfx = sfx->mScheduledNext )
		pendingCount++;
#line 2141
	assert2( pendingCount == theFxScheduler->mScheduledCount, "pendingCount = %i, mScheduledCount = %i", pendingCount, theFxScheduler->mScheduledCount );
}

// Original name unknown.
void FX_PrepareDrawNonBolt()
{
	cullEffectCountNonBolt = 0;
	visibleEffectCountNonBolt = 0;
	FX_UpdateAllBeforeDrawNonBolt(0);
	FX_CollectVisibleNonBolt();
}

// Original name unknown.
void FX_PrepareDrawBolt()
{
	cullEffectCountBolt = 0;
	visibleEffectCountBolt = 0;
	FX_UpdateAllBeforeDrawBolt(0);
	FX_CollectVisibleBolt();
}

#endif

void FX_AddLight( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Light *light;
	vec3_t newOrigin;
	bool success;
	const PrimitiveTemplate *primTemp;

#line 1979
	assert( prim );
	light = new Light;
	if ( !light )
		return;
	success = FX_AddPrimitive(prim, light, origin);
	if ( !success )
	{
		delete light;
		return;
	}
	FX_CalcOriginAndAxis(prim, newOrigin, origin, ax);
	light->SetOrigin1(newOrigin);
	primTemp = prim->primTemp;
#line 1998
	assert( primTemp );
	if ( primTemp->mAttributeFlags & 0x2000 )
		light->SetRandomColorsWeight(flrand(0.0f, 1.0f));
	if ( ( primTemp->mAttributeFlags & 0x8000 ) != 0 )
		light->SetRandomSizeWeight(flrand(0.0f, 1.0f));
}

void FX_AddOrientedParticle( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	OrientedParticle *particle;
	vec3_t newOrigin;
	vec3_t norm;
	vec3_t localNorm;
	const orientation_t *or_;
	bool success;
	const PrimitiveTemplate *primTemp;

#line 2017
	assert( prim );
	particle = new OrientedParticle;
	if ( !particle )
		return;
	success = FX_AddPrimitive(prim, particle, origin);
	if ( !success )
	{
		delete particle;
		return;
	}
	FX_InitParticle(prim, particle, newOrigin, origin, ax, indexInBatch);
	primTemp = prim->primTemp;
#line 2034
	assert( primTemp );
	FX_SetMaterialAndSequenceParams(primTemp, particle, particle->GetLifeTime(), indexInBatch);
	FX_ApplyLateStart(primTemp, particle, newOrigin, lateTime);
	VectorCopy(ax[0], norm);
	if ( prim->boltFrame.IsValid() )
	{
		or_ = prim->boltFrame.Get()->GetOrientation();
#line 2044
		assert( or );
		OrientationDirFromWorldDir(or_, norm, localNorm);
		particle->SetNormal(localNorm);
	}
	else
	{
		particle->SetNormal(norm);
	}
	particle->SetOrigin1(newOrigin);
}

void FX_AddFlash( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Flash *flash;
	TMediaElement material;
	bool success;
	const PrimitiveTemplate *primTemp;

#line 2064
	assert( prim );
	flash = new Flash;
	if ( !flash )
		return;
	success = FX_AddPrimitive(prim, flash, origin);
	if ( !success )
	{
		delete flash;
		return;
	}
	primTemp = prim->primTemp;
#line 2079
	assert( primTemp );
	assert( FX_GetPrimMediaType( primTemp->mType ) == MEDIA_MATERIALS );
	material = primTemp->mMediaHandles.GetHandle();
	flash->SetOrigin1(origin);
	flash->SetMaterial(material.material);
	if ( primTemp->mAttributeFlags & 0x2000 )
		flash->SetRandomColorsWeight(flrand(0.0f, 1.0f));
	FX_SetSortGroup(flash);
	flash->Init();
}

void FX_AddCloud( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Cloud *cloud;
	vec3_t newOrigin;
	bool success;
	const PrimitiveTemplate *primTemp;

#line 2103
	assert( prim );
	cloud = new Cloud;
	if ( !cloud )
		return;
	success = FX_AddPrimitive(prim, cloud, origin);
	if ( !success )
	{
		delete cloud;
		return;
	}
	FX_InitParticle(prim, cloud, newOrigin, origin, ax, indexInBatch);
	primTemp = prim->primTemp;
#line 2120
	assert( primTemp );
	FX_SetMaterialAndSequenceParams(primTemp, cloud, cloud->GetLifeTime(), indexInBatch);
	FX_ApplyLateStart(primTemp, cloud, newOrigin, lateTime);
	cloud->SetOrigin1(newOrigin);
	cloud->randomLengthWeight = flrand(0.0f, 1.0f);
	cloud->useLength = primTemp->useLength;
}

void FX_AddScheduledEffects()
{
#ifndef EFFECTSED
	orientation_t or_;
#endif
	ScheduledEffect *scheduled;
	ScheduledEffect **prevNext;
	const EffectTemplate *fx;
	const PrimitiveTemplate *primTemp;

#ifndef EFFECTSED
	if ( !fx_enable->current.boolean )
		return;
#endif
#line 2157
	assert( theFxScheduler );
	prevNext = &theFxScheduler->mScheduledHead;
	for ( scheduled = *prevNext; scheduled; scheduled = *prevNext )
	{
		if ( scheduled->mStartTime > theFxHelper->mTime )
		{
			prevNext = &scheduled->mScheduledNext;
			continue;
		}
		fx = scheduled->mFx;
		primTemp = fx->mPrimitives[scheduled->mPrimIndex];
#ifndef COD2SP
#ifndef EFFECTSED
		Rand_Init(scheduled->mSeed);
#endif
#endif // COD2SP
#line 2177
		assert( primTemp );
		*prevNext = scheduled->mScheduledNext;
		theFxScheduler->mScheduledCount--;
#ifdef EFFECTSED
		FX_CountScheduledEffects();
#else
		if ( scheduled->mBolt.dobjHandle >= 0 )
		{
			if ( FX_GetBoneOrientation(&scheduled->mBolt, &or_) )
				theFxScheduler->CreateEffect(fx, primTemp, &scheduled->mBolt, or_.origin, or_.axis, theFxHelper->mTime - scheduled->mStartTime, scheduled->mIndexInBatch);
		}
		else
#endif
		{
			theFxScheduler->CreateEffect(fx, primTemp, &scheduled->mBolt, scheduled->mOrigin, scheduled->mAxis, theFxHelper->mTime - scheduled->mStartTime, scheduled->mIndexInBatch);
		}
		delete scheduled;
	}
#ifdef EFFECTSED
	if ( theFxScheduler->WasLimitWarned() )
		GetEffectPlay()->Stop();
#endif
}

#ifndef EFFECTSED

void FX_UpdateScheduledEffectsNonBolt()
{
	if ( !fx_enable->current.boolean )
		return;
	cullEffectCountNonBolt = 0;
	visibleEffectCountNonBolt = 0;
	FX_UpdateAllBeforeDrawNonBolt(0);
	FX_CollectVisibleNonBolt();
}

void FX_UpdateScheduledEffectsBolt()
{
	if ( !fx_enable->current.boolean )
		return;
	cullEffectCountBolt = 0;
	visibleEffectCountBolt = 0;
	FX_UpdateAllBeforeDrawBolt(0);
	FX_CollectVisibleBolt();
}

#endif

void FX_DrawScheduledEffects()
{
	int firstNewEffectIndex;

#ifndef EFFECTSED
	if ( !fx_enable->current.boolean )
		return;
#endif
#line 2273
	assert( Sys_IsMainThread() );
	FX_FreeRemovedNonBolt();
	FX_FreeRemovedBolt();
	FX_AddScheduledEffects();
	firstNewEffectIndex = privateEffectActiveCountNonBolt;
	privateEffectActiveCountNonBolt = effectActiveCountNonBolt;
	FX_UpdateAllBeforeDrawNonBolt(firstNewEffectIndex);
	FX_FreeRemovedNonBolt();
	firstNewEffectIndex = privateEffectActiveCountBolt;
	privateEffectActiveCountBolt = effectActiveCountBolt;
	FX_UpdateAllBeforeDrawBolt(firstNewEffectIndex);
	FX_FreeRemovedBolt();
	FX_DrawAll();
}
