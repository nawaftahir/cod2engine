#include "fx_shared.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../universal/com_math.h"
#include "../universal/assertive.h"
#include "../cgame/cg_local.h"

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount( void );

#include "../universal/memfile.h"

#include "../universal/dvar.h"

extern dvar_t *fx_enable;
extern dvar_t *fx_draw;
extern dvar_t *fx_cull;
extern dvar_t *fx_sort;
extern dvar_t *fx_profile;
extern const dvar_t *fx_debug;
extern dvar_t *fx_visMinTraceDist;

inline int Net_LocalClientNum()
{
	return 0;
}

#include "FxArchive.h"
#include "FxScheduler.h"
#include "EffectPlay.h"

inline int FxArchive::UsedBytes()
{
	return mMemFile->bytesUsed;
}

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
#include "FxPrimitives.h"
extern volatile int fx_camera_valid;
#include "FxTemplate.h"

void OrientationPosToLocal( const orientation_t *orient, const float *pos, float *out );

ALIGNED(128) EffectCluster effectClusterArray[1800];
EffectCluster *effectClusters = effectClusterArray;
int effectClusterCount;
int *clusterSort;
ALIGNED(128) Effect *effectListArrayBolt[1800];
ALIGNED(128) Effect *effectListArrayNonBolt[1800];
Effect **effectListBolt = effectListArrayBolt;
Effect **effectListNonBolt = effectListArrayNonBolt;
int effectActiveCountBolt;
int effectActiveCountNonBolt;
int effectActiveCount;
int privateEffectActiveCountBolt;
int privateEffectActiveCountNonBolt;
int initialEffectActiveCountBolt;
int initialEffectActiveCountNonBolt;
int fxUtilPad3; // unreferenced; its name is not known
int cullEffectCountBolt;
int cullEffectCountNonBolt;
int effectBlockSightCount;
FxHelper theFxHelpers[1];
FxHelper *theFxHelper = theFxHelpers;
bool g_rendererExists = true;
int fxInitialized[1] = {0};
SortedEffect visibleEffectsNonBolt[1800];
int visibleEffectCountNonBolt;
SortedEffect visibleEffectsBolt[1800];
int visibleEffectCountBolt;

#include "../xanim/xanim_public.h"
extern const dvar_t *fx_debugBolt;

DObj_s *Com_GetClientDObj( int handle, int localClientNum );
void CG_DObjCalcBoneGeneric( int handle, int localClientNum, int boneIndex );
void CG_GetDObjOrientation( int dobjHandle, float (*axis)[3] );
void ConvertQuatToMat( const DObjAnimMat *mat, float axis[3][3] );

void CL_AddDebugLine( const float *start, const float *end, const float *color, int depthTest, int duration, int fromServer );

// editor status bar counts (EffectsEd.cpp)
void Editor_SetStatusCounts( int active, int scheduled, int drawn );

static inline void FX_SwapBolt( int i, int j );

static inline void FX_SwapNonBolt( int i, int j );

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
	if ( effectClusters[clusterId].refCount <= 0 )
	{
		effectClusterCount--;
		if ( clusterId != effectClusterCount )
		{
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
	theFxSchedulers[Net_LocalClientNum()] = 0;
}

// Original name unknown.
void FX_Reset()
{
	FX_KillAllEffects();
	theFxScheduler->Clean(false, 0);
}

// the editor has no bones to bolt to
bool FX_GetBoneOrientation( const FxBoltInfo *bolt, orientation_t *orient )
{
	return false;
}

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
	theFxSchedulers[Net_LocalClientNum()] = theFxScheduler;
#line 367
	assert( theFxHelper );
	theFxHelper->Init();
	return 1;
}

static inline void FX_SwapBolt( int i, int j )
{
	Effect *temp;

	temp = effectListBolt[i];
	effectListBolt[i] = effectListBolt[j];
	effectListBolt[j] = temp;
}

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

// Original name unknown.
static void FX_RemoveBolt( int index, bool bDie )
{
	Effect *effect;

	effect = effectListBolt[index];
#line 414
	assert( effect );
	FX_SwapBolt(index, --privateEffectActiveCountBolt);
	FX_RemoveEffect(effect, bDie);
}

// Original name unknown.
static void FX_RemoveNonBolt( int index, bool bDie )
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

// Original name unknown.
bool FX_EffectsActive()
{
	return effectActiveCount > 0 || theFxScheduler->mScheduledCount > 0;
}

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

// Name from the Mac 1.3 symbols.
static int CompareSortedEffects( const void *e0, const void *e1 )
{
	const SortedEffect *se1 = (const SortedEffect *)e0;
	const SortedEffect *se2 = (const SortedEffect *)e1;
	Effect *fx1 = se1->fx;
	Effect *fx2 = se2->fx;
	int delta;

	delta = fx1->mSortGroup - fx2->mSortGroup;
	if ( delta )
		return delta;
	delta = clusterSort[fx1->mClusterId] - clusterSort[fx2->mClusterId];
	if ( delta )
		return delta;
	delta = (int)fx1->mRefEnt.customMaterial - (int)fx2->mRefEnt.customMaterial;
	if ( delta )
		return delta;
	return se1->distSq < se2->distSq ? 1 : -1;
}

// Name from the Mac 1.3 symbols.
static int CompareSortedClusters( const void *e0, const void *e1 )
{
	const SortedCluster *sc1 = (const SortedCluster *)e0;
	const SortedCluster *sc2 = (const SortedCluster *)e1;

	return sc1->distSq < sc2->distSq ? 1 : -1;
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

// Name from the Mac demo symbols.
static void FX_UpdateAllBeforeDrawBolt( int startEffectIndex )
{
	Effect *effect;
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
			FX_RemoveBolt(effectIndex, true);
		}
		else if ( !effect->Update() )
		{
			FX_RemoveBolt(effectIndex, true);
		}
		else
		{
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
		if ( effect->Cull() )
			continue;
		visibleEffectsBolt[visibleEffectCountBolt].fx = effect;
		visibleEffectsBolt[visibleEffectCountBolt].distSq = Vec3DistanceSq(effect->mRefEnt.origin, theFxHelper->mCamera.vieworg);
		visibleEffectCountBolt++;
	}
	cullEffectCountBolt = privateEffectActiveCountBolt;
}

// Name from the Mac demo symbols.
static void FX_UpdateAllBeforeDrawNonBolt( int startEffectIndex )
{
	Effect *effect;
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
			FX_RemoveNonBolt(effectIndex, true);
		}
		else if ( !effect->Update() )
		{
			FX_RemoveNonBolt(effectIndex, true);
		}
		else
		{
			effectIndex++;
		}
	}
}

// Original name unknown.
static void FX_CollectVisibleNonBolt()
{
	Effect *effect;
	int i;

	for ( i = cullEffectCountNonBolt; i < privateEffectActiveCountNonBolt; i++ )
	{
		effect = effectListNonBolt[i];
#line 1221
		assert( effect );
		if ( effect->Cull() )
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
	FX_SortEffects(visibleEffectsNonBolt, visibleEffectCountNonBolt);
	for ( effectIndex = 0; effectIndex < visibleEffectCountNonBolt; effectIndex++ )
		visibleEffectsNonBolt[effectIndex].fx->Draw();
	Editor_SetStatusCounts(effectActiveCount, theFxScheduler->mScheduledCount, visibleEffectCountNonBolt);
}

// Name from the Mac 1.3 symbols.
static void FX_CalcOriginAndAxis( EffectPrimitive *prim, vec3_t orgOut, const vec3_t origin, vec3_t ax[3] )
{
	float yaw;
	float pitch;
	float radius;
	float height;
	float sinYaw;
	float cosYaw;
	float sinPitch;
	float cosPitch;
	float len;
	float width;
	vec3_t temp;
	vec3_t pt;
	vec3_t up = { 0.0f, 0.0f, 1.0f };
	vec3_t org;
	const orientation_t *or;
	const PrimitiveTemplate *primTemp;

#line 1312
	assert( prim );
	primTemp = prim->primTemp;
#line 1316
	assert( primTemp );
	if ( primTemp->mSpawnFlags & 0x40 )
		VectorSet(org, primTemp->mOrigin1X.GetVal(), primTemp->mOrigin1Y.GetVal(), primTemp->mOrigin1Z.GetVal());
	else
		AxisTransformComponents(ax, primTemp->mOrigin1X.GetVal(), primTemp->mOrigin1Y.GetVal(), primTemp->mOrigin1Z.GetVal(), org);
	VectorAdd(org, origin, org);
	if ( primTemp->mSpawnFlags & 1 )
	{
		yaw = flrand(0.0f, 360.0f) * 0.017453292f;
		FastSinCos(yaw, &sinYaw, &cosYaw);
		pitch = flrand(0.0f, 180.0f) * 0.017453292f;
		FastSinCos(pitch, &sinPitch, &cosPitch);
		radius = primTemp->mRadius.GetVal();
		height = primTemp->mHeight.GetVal();
		VectorSet(temp, sinYaw * radius * sinPitch, radius * sinPitch * cosYaw, height * cosPitch);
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
		float hw[2];
		hw[1] = primTemp->mHeight.GetVal();
		hw[0] = flrand(-0.5f, 0.5f) * hw[1];
		radius = primTemp->mRadius.GetVal();
		VectorScale(ax[1], radius, pt);
		VectorMA(pt, hw[0], ax[0], pt);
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
		or = prim->boltFrame.Get()->GetOrientation();
#line 1396
		assert( or );
		OrientationPosToLocal(or, org, orgOut);
	}
	else
	{
		VectorCopy(org, orgOut);
	}
}

// Name from the Mac 1.3 symbols.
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
				AxisTransformComponents(ax, primTemp->mOrigin2X.GetVal(), primTemp->mOrigin2Y.GetVal(), primTemp->mOrigin2Z.GetVal(), delta);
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
			AxisTransformComponents(ax, primTemp->mOrigin2X.GetVal(), primTemp->mOrigin2Y.GetVal(), primTemp->mOrigin2Z.GetVal(), org2);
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

// Name from the Mac 1.3 symbols.
void FX_SetSortGroup( Effect *fx )
{
	fx->mSortGroup = 0;
	if ( fx->mRefEnt.customMaterial && theFxHelper->IsMaterialRefractive(fx->mRefEnt.customMaterial) )
		fx->mSortGroup = -1;
}

// Name from the Mac 1.3 symbols.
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
				playRate = primTemp->mSequenceFixedFpsValue * 0.001f;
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

// Name from the Mac 1.3 symbols.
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

// Name from the Mac 1.3 symbols.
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

// Name from the Mac 1.3 symbols.
void FX_AddLine( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Line *line;
	TMediaElement material;
	vec3_t newOrigin;
	vec3_t org2;
	vec3_t startOut;
	vec3_t end;
	vec3_t localEnd;
	const orientation_t *or;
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
		or = prim->boltFrame.Get()->GetOrientation();
#line 1738
		assert( or );
		OrientationPosToLocal(or, end, localEnd);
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

// Name from the Mac 1.3 symbols.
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

// Name from the Mac 1.3 symbols.
void FX_AddCylinder( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	Cylinder *cylinder;
	vec3_t newOrigin;
	vec3_t originOut;
	vec3_t normal;
	vec3_t localNormal;
	const orientation_t *or;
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
		or = prim->boltFrame.Get()->GetOrientation();
#line 1828
		assert( or );
		OrientationDirToLocal(or, normal, localNormal);
		cylinder->SetNormal(localNormal);
	}
	else
	{
		cylinder->SetNormal(normal);
	}
	cylinder->SetOrigin1(originOut);
}

// Name from the Mac 1.3 symbols.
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
	const orientation_t *or;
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
		or = prim->boltFrame.Get()->GetOrientation();
#line 1895
		assert( or );
		emitter->SetLastBindOrg(or->origin);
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
	const orientation_t *or;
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
		or = prim->boltFrame.Get()->GetOrientation();
#line 2044
		assert( or );
		OrientationDirToLocal(or, norm, localNorm);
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

// Name from the Mac 1.3 symbols.
void FX_AddScheduledEffects()
{
	ScheduledEffect *scheduled;
	ScheduledEffect **prevNext;
	const EffectTemplate *fx;
	const PrimitiveTemplate *primTemp;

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
#line 2177
		assert( primTemp );
		*prevNext = scheduled->mScheduledNext;
		theFxScheduler->mScheduledCount--;
		FX_CountScheduledEffects();
		theFxScheduler->CreateEffect(fx, primTemp, &scheduled->mBolt, scheduled->mOrigin, scheduled->mAxis, theFxHelper->mTime - scheduled->mStartTime, scheduled->mIndexInBatch);
		delete scheduled;
	}
	if ( theFxScheduler->WasLimitWarned() )
		GetEffectPlay()->Stop();
}

// Name from the Mac 1.3 symbols.
void FX_DrawScheduledEffects()
{
	int firstNewEffectIndex;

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

