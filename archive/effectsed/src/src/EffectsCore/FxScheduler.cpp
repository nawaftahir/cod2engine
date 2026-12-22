#include "fx_shared.h"
#include <string.h>
#include <stdio.h>
#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "FxChannel.h"

extern "C" __declspec(dllimport) unsigned long __stdcall GetTickCount( void );

#include "FxArchive.h"
#include "FxScheduler.h"

#include "../cgame/cg_local.h"

// Renderer exports; only the plume slot is used here.
#include "../renderer/tr_public.h"

// retail message text is this form, not the q_shared one
#undef ARRAY_COUNT
#define ARRAY_COUNT(array) (sizeof(array) / (sizeof(array[0]) * (sizeof(array) != 4 || sizeof(array[0]) <= 4)))

extern dvar_t *fx_enable;
extern dvar_t *fx_freeze;
extern const dvar_t *fx_count;

#include "FxTemplate.h"
#include "FxPrimitives.h"
#include "FxUtil.h"
#include "../universal/com_math.h"
#include "../universal/com_memory.h"

FxMemMgr<PrimitiveTemplate> PrimitiveTemplate::gmMemMgr;
static EffectTemplate *effectTemplateArray[256];
static int effectTemplateArrayCount;
FxMemMgr<ScheduledEffect> ScheduledEffect::gmMemMgr;
FxScheduler *theFxSchedulers[2];
// theFxScheduler and defaultEffect are defined in FxScheduler_load_obj.cpp

void FX_FreeTemplates( const EffectTemplate *fxToPreserve );

inline int Vec3IsOrthogonal( const vec3_t v0, const vec3_t v1 )
{
	return I_fabs( DotProduct( v0, v1 ) ) < 0.001f;
}



void MediaHandles::CopyFrom( const MediaHandles *src )
{
	unsigned short count;

	Shutdown();
	count = src->mMediaList.size;
	if ( count )
	{
		mMediaList.maxSize = count;
		mMediaList.size = count;
		mMediaList.elements = (TMediaElement *)Z_MallocInternal( count * sizeof(TMediaElement) );
		memcpy( mMediaList.elements, src->mMediaList.elements, mMediaList.size * sizeof(TMediaElement) );
	}
}

EffectTemplate *MediaHandles::GetEffect() const
{
	return GetHandle().effect;
}

TMediaElement MediaHandles::GetHandle() const
{
	if ( !mMediaList.size )
	{
		TMediaElement none;

		none.data = 0;
		return none;
	}
	return mMediaList.elements[irand( 0, mMediaList.size )];
}

FxScheduler::FxScheduler()
{
	mLimitWarned = false;
	mScheduledHead = 0;
	mScheduledCount = 0;
}

void FxScheduler::Clean( bool bRemoveTemplates, const EffectTemplate *fxToPreserve )
{
	ScheduledEffect *sfx;

#line 106
	assert( Sys_IsMainThread() );
	mLimitWarned = false;
	while ( mScheduledHead )
	{
		sfx = mScheduledHead;
		mScheduledHead = mScheduledHead->mScheduledNext;
		delete sfx;
	}
	mScheduledCount = 0;
	if ( bRemoveTemplates )
		FX_FreeTemplates( fxToPreserve );
}
static void FX_PrintInvalidEffect()
{
	static int hitCount;
	static unsigned long lastHitTime;

	if ( theFxScheduler->mLimitWarned )
		return;
	if ( GetTickCount() - lastHitTime < 50 )
	{
		if ( ++hitCount >= 3 )
		{
			theFxScheduler->mLimitWarned = true;
			hitCount = 0;
			return;
		}
	}
	else
	{
		hitCount = 0;
	}
	FX_Print( "FxScheduler::PlayEffect called with invalid effect\n" );
	lastHitTime = GetTickCount();
}

// Name from the Mac 1.3 symbols.
void FxScheduler::PlayEffect( const EffectTemplate *fx, const vec3_t origin )
{
	vec3_t axis[3];

	VectorSet( axis[0], 0.0f, 0.0f, 1.0f );
	VectorSet( axis[1], 1.0f, 0.0f, 0.0f );
	VectorSet( axis[2], 0.0f, 1.0f, 0.0f );
	PlayEffect( fx, origin, axis, 0 );
}

void FxScheduler::PlayEffect( const EffectTemplate *fx, const vec3_t origin, const vec3_t dir )
{
	vec3_t axis[3];

	if ( dir[0] == 0.0f && dir[1] == 0.0f && dir[2] == 0.0f )
	{
#line 188
		assertFailMsg( 0, "Empty forward vec in PlayEffect" );
		return;
	}
	VectorCopy( dir, axis[0] );
	MakeNormalVectors( axis[0], axis[1], axis[2] );
#line 198
	assertVec3( Vec3IsNormalized( axis[0] ), axis[0] );
	assertVec3( Vec3IsNormalized( axis[1] ), axis[1] );
	assertVec3( Vec3IsNormalized( axis[2] ), axis[2] );
	PlayEffect( fx, origin, axis, 0 );
}

// Name from the retail assert text; probably a com_math.h inline.
void FxScheduler::PlayEffect( const EffectTemplate *fx, const vec3_t origin, const vec3_t forward, const vec3_t up )
{
	vec3_t axis[3];

	if ( forward[0] == 0.0f && forward[1] == 0.0f && forward[2] == 0.0f )
	{
#line 216
		assertFailMsg( 0, "Empty forward vec in PlayEffect" );
		return;
	}
	if ( up[0] == 0.0f && up[1] == 0.0f && up[2] == 0.0f )
	{
#line 225
		assertFailMsg( 0, "Empty up vec in PlayEffect" );
		return;
	}
	VectorCopy( forward, axis[0] );
	VectorCopy( up, axis[2] );
#line 233
	assertVec3( Vec3IsNormalized( axis[0] ), axis[0] );
	assertVec3( Vec3IsNormalized( axis[2] ), axis[2] );
	assertDetail( Vec3IsOrthogonal( axis[0], axis[2] ), va( "v0:%g %g %g, v1:%g %g %g, dot product: %g", axis[0][0], axis[0][1], axis[0][2], axis[2][0], axis[2][1], axis[2][2], DotProduct( axis[0], axis[2] ) ), 0 );
	Vec3Cross( axis[0], axis[2], axis[1] );
#line 238
	assertVec3( Vec3IsNormalized( axis[1] ), axis[1] );
	PlayEffect( fx, origin, axis, 0 );
}

// Distance culling against the primitive's spawn range; original name unknown.
static bool FX_IsInSpawnRange( const PrimitiveTemplate *prim, const vec3_t origin )
{
	float distSq;
	bool haveDist;
	float nearSq;
	float farSq;

#line 251
	assert( prim );
	assert( theFxHelper );
	haveDist = false;
	distSq = 0.0f;
	if ( prim->mSpawnRange.mMin != 0.0f )
	{
		haveDist = true;
		distSq = Vec3DistanceSq( origin, theFxHelper->mCamera.vieworg );
		nearSq = prim->mSpawnRange.mMin * theFxHelper->adsZoomFactor;
		nearSq *= nearSq;
		if ( distSq < nearSq )
			return false;
	}
	if ( prim->mSpawnRange.mMax != 0.0f )
	{
		if ( !haveDist )
			distSq = Vec3DistanceSq( origin, theFxHelper->mCamera.vieworg );
		farSq = prim->mSpawnRange.mMax * theFxHelper->adsZoomFactor;
		farSq *= farSq;
		if ( distSq > farSq )
			return false;
	}
	return true;
}

void FxScheduler::PlayEffect( const EffectTemplate *fx, const vec3_t origin, const vec3_t axis[3], const FxBoltInfo *bolt )
{
	const PrimitiveTemplate *prim;
	int i;
	int count;
	int delay;
	ScheduledEffect *sfx;
	float factor;
	orientation_t or;
	int t;

	factor = 0.0f;
	if ( !fx )
	{
		FX_PrintInvalidEffect();
		return;
	}
	if ( bolt )
	{
#line 322
		assert( !axis );
		return;
	}
#line 346
	assert( axis );
	if ( origin )
		VectorCopy( origin, or.origin );
	else
		VectorClear( or.origin );
	AxisCopy( axis, or.axis );
#line 355
	assertVec3( Vec3IsNormalized( or.axis[0] ), or.axis[0] );
	assertVec3( Vec3IsNormalized( or.axis[1] ), or.axis[1] );
	assertVec3( Vec3IsNormalized( or.axis[2] ), or.axis[2] );
	for ( i = 0; i < fx->mPrimitiveCount; i++ )
	{
		prim = fx->mPrimitives[i];
		if ( !prim->mEnabled )
			continue;
		if ( !FX_IsInSpawnRange( prim, origin ) )
			continue;
		if ( prim->mSpawnFlags & 0x400 )
		{
#line 376
			assertMsg( (prim->spawnFrustumCullRadius >= 0.0f), "(prim->spawnFrustumCullRadius) = %g", prim->spawnFrustumCullRadius );
			if ( theFxHelper->CullSpherePreviousFrame( origin, prim->spawnFrustumCullRadius ) )
				continue;
		}
		count = (int)( prim->mSpawnCount.GetVal() + 0.5f );
		if ( !count )
			continue;
		if ( prim->mSpawnFlags & 0x200 )
			factor = I_fabs( prim->mSpawnDelay.mMax - prim->mSpawnDelay.mMin ) / count;
		for ( t = 0; t < count; t++ )
		{
			if ( prim->mSpawnFlags & 0x200 )
				delay = (int)( t * factor );
			else
				delay = (int)prim->mSpawnDelay.GetVal();
			if ( delay < 1 )
			{
				CreateEffect( fx, prim, 0, or.origin, or.axis, -delay, t );
			}
			else
			{
				sfx = new ScheduledEffect;
				if ( sfx )
				{
					sfx->mStartTime = theFxHelper->mTime + delay;
					sfx->mFx = fx;
					sfx->mPrimIndex = i;
					sfx->mIndexInBatch = t;
					sfx->mBolt.dobjHandle = -1;
					sfx->mBolt.boneIndex = -1;
					VectorCopy( or.origin, sfx->mOrigin );
					AxisCopy( or.axis, sfx->mAxis );
					sfx->mScheduledNext = mScheduledHead;
					mScheduledHead = sfx;
					mScheduledCount++;
					FX_CountScheduledEffects();
				}
			}
		}
	}
}

float FxScheduler::GetEffectLength( const EffectTemplate *fx )
{
	const PrimitiveTemplate *primTemp;
	int primIndex;
	float delay;
	float life;
	float maxLength;

	maxLength = 0.0f;
	for ( primIndex = 0; primIndex < fx->mPrimitiveCount; primIndex++ )
	{
		primTemp = fx->mPrimitives[primIndex];
		delay = primTemp->mSpawnDelay.mMax;
		life = primTemp->mLife.mMax;
		if ( life + delay > maxLength )
			maxLength = life + delay;
	}
	return maxLength;
}

void FxScheduler::GetDecalColor( const PrimitiveTemplate *primTemp, vec3_t rgba )
{
	float randomWeight;
	FxChannelInstance colorChannelInstance;
	FxChannelInstance colorRandChannelInstance;

#line 488
	assert( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_COLOR], &colorChannelInstance );
	if ( primTemp->mAttributeFlags & 0x2000 )
	{
		randomWeight = flrand( 0.0f, 1.0f );
		FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_COLOR_RAND], &colorRandChannelInstance );
		FxChannelInstance_Blend3d( &colorChannelInstance, &colorRandChannelInstance, randomWeight, rgba, 0.0f );
	}
	else
	{
		FxChannelInstance_GetValue3d( &colorChannelInstance, rgba, 0.0f );
	}
}

float FxScheduler::GetDecalAlpha( const PrimitiveTemplate *primTemp )
{
	float randomWeight;
	FxChannelInstance alphaChannelInstance;
	FxChannelInstance alphaRandChannelInstance;
	float alpha;

#line 512
	assert( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_ALPHA], &alphaChannelInstance );
	if ( primTemp->mAttributeFlags & 0x4000 )
	{
		randomWeight = flrand( 0.0f, 1.0f );
		FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_ALPHA_RAND], &alphaRandChannelInstance );
		alpha = FxChannelInstance_Blend1d( &alphaChannelInstance, &alphaRandChannelInstance, randomWeight, 0.0f );
	}
	else
	{
		alpha = FxChannelInstance_GetValue1d( &alphaChannelInstance, 0.0f );
	}
	return ClampFloat( alpha, 0.0f, 1.0f );
}

float FxScheduler::GetDecalSize( const PrimitiveTemplate *primTemp )
{
	float randomWeight;
	FxChannelInstance sizeChannelInstance;
	FxChannelInstance sizeRandChannelInstance;

#line 537
	assert( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE], &sizeChannelInstance );
	if ( primTemp->mAttributeFlags & 0x8000 )
	{
		randomWeight = flrand( 0.0f, 1.0f );
		FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE_RAND], &sizeRandChannelInstance );
		return FxChannelInstance_Blend1d( &sizeChannelInstance, &sizeRandChannelInstance, randomWeight, 0.0f );
	}
	else
	{
		return FxChannelInstance_GetValue1d( &sizeChannelInstance, 0.0f );
	}
}



void FxScheduler::CreateDecalEffect( const PrimitiveTemplate *primTemp, const vec3_t org, const vec3_t ax[3] )
{
	float rotation;
	vec4_t rgba;
	float size;

#line 561
	assert( primTemp );
	rotation = primTemp->mRotation.GetVal();
	GetDecalColor( primTemp, rgba );
	rgba[3] = GetDecalAlpha( primTemp );
	size = GetDecalSize( primTemp );
#line 570
	assert( FX_GetPrimMediaType( primTemp->mType ) == MEDIA_MATERIALS );
	CG_ImpactMark( primTemp->mMediaHandles.GetHandle().material, org, ax[0], rotation, rgba, size );
}

bool FX_GetBoltingFrame( const PrimitiveTemplate *primTemp, const FxBoltInfo *bolt, FxBoltFramePtr *boltFrame )
{
#line 582
	assert( primTemp );
	assert( boltFrame );
	if ( !( primTemp->mAttributeFlags & 2 ) || !bolt || bolt->dobjHandle < 0 )
		return true;
	*boltFrame = FxBoltFrame::Acquire( *bolt );
	if ( !boltFrame->IsValid() )
		return false;
	if ( !boltFrame->Get()->GetOrientation() )
		return false;
	return true;
}

// Spins the spawn axis a random amount about the effect's forward axis; original name unknown.
static void FX_RandomizeRoll( const PrimitiveTemplate *primTemp, vec3_t ax[3], const vec3_t axis[3] )
{
#line 603
	assert( primTemp );
	if ( primTemp->mSpawnFlags & 0x100 )
	{
		float *v0 = ax[0];
		RotatePointAroundVector( ax[1], v0, axis[1], flrand( 0.0f, 360.0f ) );
		Vec3Cross( v0, ax[1], ax[2] );
#line 610
		assertVec3( Vec3IsNormalized( ax[0] ), ax[0] );
		assertVec3( Vec3IsNormalized( ax[1] ), ax[1] );
		assertVec3( Vec3IsNormalized( ax[2] ), ax[2] );
	}
}

// Name from the Mac 1.3 symbols.
static void FX_AddPrimitive( EffectPrimitive *prim, vec3_t ax[3], const vec3_t origin, int lateTime, int indexInBatch )
{
	const PrimitiveTemplate *primTemp;

#line 621
	assert( prim );
#line 623
	assertVec3( Vec3IsNormalized( ax[0] ), ax[0] );
	assertVec3( Vec3IsNormalized( ax[1] ), ax[1] );
	assertVec3( Vec3IsNormalized( ax[2] ), ax[2] );
	primTemp = prim->primTemp;
#line 629
	assert( primTemp );
	switch ( primTemp->mType )
	{
	case PT_PARTICLE:
		FX_AddParticle( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_LINE:
		FX_AddLine( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_TAIL:
		FX_AddTail( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_CYLINDER:
		FX_AddCylinder( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_EMITTER:
		FX_AddEmitter( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_DECAL:
		FX_AddDecal( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_ORIENTEDPARTICLE:
		FX_AddOrientedParticle( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_FXRUNNER:
		FX_AddFxRunner( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_LIGHT:
		FX_AddLight( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_CAMERASHAKE:
		FX_AddCameraShake( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_SCREENFLASH:
		FX_AddFlash( prim, ax, origin, lateTime, indexInBatch );
		return;
	case PT_CLOUD:
		FX_AddCloud( prim, ax, origin, lateTime, indexInBatch );
		return;
	}
#line 682
	assertFailMsg( 0, "Unhandled fx type\n" );
}

void FxScheduler::CreateEffect( const EffectTemplate *fx, const PrimitiveTemplate *primTemp, const FxBoltInfo *bolt, const vec3_t origin, const vec3_t axis[3], int lateTime, int indexInBatch )
{
	vec3_t ax[3];
	EffectPrimitive prim;

#line 693
	assert( axis );
	AxisCopy( axis, ax );
	FX_RandomizeRoll( primTemp, ax, axis );
	if ( !FX_GetBoltingFrame( primTemp, bolt, &prim.boltFrame ) )
		return;
	prim.fx = fx;
	prim.primTemp = primTemp;
	FX_AddPrimitive( &prim, ax, origin, lateTime, indexInBatch );
}

void FX_InitTemplates()
{
	effectTemplateArrayCount = 0;
}

// Original name unknown.
static EffectTemplate *FX_FindRegisteredEffect( const char *strippedFileName )
{
	int effectIndex;
	EffectTemplate *effectTemplate;

#line 796
	assert( strippedFileName );
	assertMsgExpanded( (effectTemplateArrayCount >= 0 && effectTemplateArrayCount <= ARRAY_COUNT(effectTemplateArray)), "(effectTemplateArrayCount) = %i", effectTemplateArrayCount );
	for ( effectIndex = 0; effectIndex < effectTemplateArrayCount; effectIndex++ )
	{
		effectTemplate = effectTemplateArray[effectIndex];
#line 802
		assert( effectTemplate );
		assert( effectTemplate->mEffectName );
		if ( !strcmp( effectTemplate->mEffectName, strippedFileName ) )
			return effectTemplate;
	}
	return 0;
}

// Original name unknown.
static bool FX_AddRegisteredEffect( EffectTemplate *effectTemplate )
{
#line 815
	assert( effectTemplate );
	assertMsgExpanded( (effectTemplateArrayCount >= 0 && effectTemplateArrayCount <= ARRAY_COUNT(effectTemplateArray)), "(effectTemplateArrayCount) = %i", effectTemplateArrayCount );
	if ( effectTemplateArrayCount == 256 )
	{
		FX_Print( "^1Max effect templates of '%i' exceeded\n", 256 );
		return false;
	}
	effectTemplateArray[effectTemplateArrayCount] = effectTemplate;
	effectTemplateArrayCount++;
	return true;
}

EffectTemplate *FX_TryRegisterEffect( const char *name )
{
	EffectTemplate *registeredTemplate;
	EffectTemplate *newEffectTemplate;
	GenericParser2 parser;

#line 836
	assert( name );
	registeredTemplate = FX_FindRegisteredEffect( name );
	if ( registeredTemplate )
		return registeredTemplate;
	newEffectTemplate = FX_ParseEffect( &parser, name );
	if ( !newEffectTemplate )
		return 0;
	if ( !FX_AddRegisteredEffect( newEffectTemplate ) )
		return 0;
	return newEffectTemplate;
}

// Editor: new empty effect; name unknown.

EffectTemplate *FxScheduler::CreateUntitledEffect()
{
	static int untitledCount;
	EffectTemplate *fx;
	char name[32];
	char *nameCopy;

#line 863
	assertMsgExpanded( (effectTemplateArrayCount >= 0 && effectTemplateArrayCount <= ARRAY_COUNT(effectTemplateArray)), "(effectTemplateArrayCount) = %i", effectTemplateArrayCount );
	fx = (EffectTemplate *)FX_AllocMem( sizeof( EffectTemplate ) );
	if ( !FX_AddRegisteredEffect( fx ) )
	{
		FX_FreeMem( fx );
		return NULL;
	}
	sprintf( name, "untitled editor effect %d", untitledCount++ );
	nameCopy = (char *)FX_AllocMem( strlen( name ) + 1 );
	strcpy( nameCopy, name );
	fx->mEffectName = nameCopy;
	return fx;
}

// Original name unknown.
void FX_FreeTemplates( const EffectTemplate *fxToPreserve )
{
	int effectIndex;
	bool foundTemplateToPreserve;
	EffectTemplate *effectTemplate;

#line 892
	assertMsgExpanded( (effectTemplateArrayCount >= 0 && effectTemplateArrayCount <= ARRAY_COUNT(effectTemplateArray)), "(effectTemplateArrayCount) = %i", effectTemplateArrayCount );
	foundTemplateToPreserve = false;
	for ( effectIndex = 0; effectIndex < effectTemplateArrayCount; effectIndex++ )
	{
		effectTemplate = effectTemplateArray[effectIndex];
#line 899
		assert( effectTemplate );
		if ( effectTemplate == fxToPreserve )
		{
#line 903
			assert( !foundTemplateToPreserve );
			foundTemplateToPreserve = true;
		}
		else
		{
			FX_CleanTemplate( effectTemplate );
			effectTemplateArray[effectIndex] = 0;
		}
	}
	effectTemplateArrayCount = 0;
	if ( foundTemplateToPreserve )
		effectTemplateArray[effectTemplateArrayCount++] = (EffectTemplate *)fxToPreserve;
}
