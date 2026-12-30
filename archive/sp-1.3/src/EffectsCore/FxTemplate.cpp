#include "../universal/assertive.h"
#include <math.h>
#include "../qcommon/qcommon.h"
#include "FxPrimitives.h"
#include "../universal/com_memory.h"
#include "FxScheduler.h"
#include "FxUtil.h"

int marker_FxTemplate;

#ifndef EFFECTSED
#define abs fabs // the server's C library has no float abs
#endif

bool g_rendererExists = true;

void FX_Print( const char *fmt, ... );
Material *FX_RegisterMaterial( const char *material );
XModel *FX_ModelRegister( const char *name );
#ifdef EFFECTSED
int Media_Register( const char *name, int type );
void WarningBox( const char *msg );
#else
XModel *FX_XModelPrecache( const char *name );
#endif

const FxFlagEntry fxAttributeFlags[24] =
{
	{ "depthHack", { FX_DEPTH_HACK, 0 } },
	{ "setShaderTime", { FX_SET_SHADER_TIME, 0 } },
	{ "useModel", { FX_USE_MODEL, 0 } },
	{ "useBBox", { FX_USE_BBOX, 0 } },
	{ "usePhysics", { FX_USE_PHYSICS, 0 } },
	{ "impactKills", { FX_IMPACT_KILLS, 0 } },
	{ "impactFx", { FX_IMPACT_FX, 0 } },
	{ "deathFx", { FX_DEATH_FX, 0 } },
	{ "useAlpha", { FX_USE_ALPHA, 0 } },
	{ "useRandomColors", { FX_RAND_COLORS, 0 } },
	{ "useRandomAlpha", { FX_RAND_ALPHA, 0 } },
	{ "useRandomSize", { FX_RAND_SIZE, 0 } },
	{ "useRandomSize2", { FX_RAND_SIZE2, 0 } },
	{ "useRandomLength", { FX_RAND_LENGTH, 0 } },
	{ "useRandomRotationDelta", { FX_RAND_ROTATION_DELTA, 0 } },
	{ "useRandomVelocity", { FX_RAND_VELOCITY, 0 } },
	{ "useRandomVelocity2", { FX_RAND_VELOCITY2, 0 } },
	{ "absoluteVel", { FX_ABSOLUTE_VEL, 0 } },
	{ "absoluteVel2", { FX_ABSOLUTE_VEL2, 0 } },
	{ "affectedByWind", { FX_AFFECTED_BY_WIND, 0 } },
	{ "emitFx", { FX_EMIT_FX, 0 } },
	{ "relative", { FX_RELATIVE, 0 } },
	{ "blocksSight", { FX_BLOCKS_SIGHT, 0 } },
	{ "disableFarPlaneCulling", { FX_DISABLE_FAR_PLANE_CULLING, 0 } }
};

const FxFlagEntry fxSpawnFlags[13] =
{
	{ "org2fromTrace", { 0, FX_ORG2_FROM_TRACE } },
	{ "traceImpactFx", { 0, FX_TRACE_IMPACT_FX } },
	{ "org2isOffset", { 0, FX_ORG2_IS_OFFSET } },
	{ "cheapOrgCalc", { 0, FX_CHEAP_ORG_CALC } },
	{ "cheapOrg2Calc", { 0, FX_CHEAP_ORG2_CALC } },
	{ "orgOnSphere", { 0, FX_ORG_ON_SPHERE } },
	{ "orgOnCylinder", { 0, FX_ORG_ON_CYLINDER } },
	{ "axisFromSphere", { 0, FX_AXIS_FROM_SPHERE } },
	{ "randrotaroundfwd", { 0, FX_RAND_ROT_AROUND_FWD } },
	{ "evenDistribution", { 0, FX_EVEN_DISTRIBUTION } },
	{ "frustumCull", { 0, FX_FRUSTUM_CULL } },
	{ "absoluteVel", { FX_ABSOLUTE_VEL, 0 } },
	{ "absoluteAccel", { FX_ABSOLUTE_VEL2, 0 } }
};

#ifdef EFFECTSED
unsigned int FX_GetAttributeFlagMask()
{
	unsigned int mask;
	int i;

	mask = 0;
	for ( i = 0; i < ARRAY_COUNT(fxAttributeFlags); i++ )
		mask |= fxAttributeFlags[i].masks[0];
	return mask;
}
#endif

// Original name unknown.
template<class T> inline void Swap( T &a, T &b )
{
	T temp;

	temp = a;
	a = b;
	b = temp;
}

void PrimitiveTemplate::Init()
{
#ifdef EFFECTSED
	mEnabled = true;
#endif
	mLife.SetRange( 1.0f, 1.0f );
	mSpawnCount.SetRange( 1.0f, 1.0f );
	mRadius.SetRange( 1.0f, 1.0f );
	mHeight.SetRange( 1.0f, 1.0f );
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_COLOR], 3, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_COLOR_RAND], 3, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_ALPHA], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_ALPHA_RAND], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_SIZE], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_SIZE_RAND], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_SIZE2], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_SIZE2_RAND], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_LENGTH], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_LENGTH_RAND], 1, 1.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_ROTATION_DELTA], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_ROTATION_DELTA_RAND], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY_X], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY_Y], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY_Z], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY_X_RAND], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY_Y_RAND], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY_Z_RAND], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY2_X], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY2_Y], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY2_Z], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY2_X_RAND], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY2_Y_RAND], 1, 0.0f, 0.0f);
	FxChannel_CreateDefault(&mFxChannels[FXCHAN_VELOCITY2_Z_RAND], 1, 0.0f, 0.0f);
	mTexCoordS.SetRange( 1.0f, 1.0f );
	mTexCoordT.SetRange( 1.0f, 1.0f );
	mVariance.SetRange( 1.0f, 1.0f );
	mDensity.SetRange( 10.0f, 10.0f );
	mSequenceStartFrameMode = SFM_FIXED_FRAME;
	mSequenceFixedFrameValue = 1;
	mSequencePlayRateMode = PRM_FIXED_FPS;
	mSequenceFixedFpsValue = 1.0f;
	mSequenceLoopMode = LM_FOREVER;
	mSequenceLoopTimes = 1;
	spawnFrustumCullRadius = 0.0f;
}

void PrimitiveTemplate::Shutdown()
{
	mMediaHandles.Shutdown();
	mImpactFxHandles.Shutdown();
	mDeathFxHandles.Shutdown();
	mEmitterFxHandles.Shutdown();
	mPlayFxHandles.Shutdown();
}

#ifdef EFFECTSED
void PrimitiveTemplate::CopyTo( PrimitiveTemplate *dest )
{
	strcpy( dest->mName, mName );
	dest->mType = mType;
	dest->mEnabled = mEnabled;
	dest->mSpawnDelay = mSpawnDelay;
	dest->mSpawnCount = mSpawnCount;
	dest->mLife = mLife;
	dest->mMediaHandles.CopyFrom( &mMediaHandles );
	dest->mImpactFxHandles.CopyFrom( &mImpactFxHandles );
	dest->mDeathFxHandles.CopyFrom( &mDeathFxHandles );
	dest->mEmitterFxHandles.CopyFrom( &mEmitterFxHandles );
	dest->mPlayFxHandles.CopyFrom( &mPlayFxHandles );
	dest->mAttributeFlags = mAttributeFlags;
	dest->mSpawnFlags = mSpawnFlags;
	dest->mGroupFlags = mGroupFlags;
	VectorCopy( mMin, dest->mMin );
	VectorCopy( mMax, dest->mMax );
	dest->mOrigin1X = mOrigin1X;
	dest->mOrigin1Y = mOrigin1Y;
	dest->mOrigin1Z = mOrigin1Z;
	dest->mOrigin2X = mOrigin2X;
	dest->mOrigin2Y = mOrigin2Y;
	dest->mOrigin2Z = mOrigin2Z;
	dest->mRadius = mRadius;
	dest->mRotation = mRotation;
	dest->mAngle1 = mAngle1;
	dest->mAngle2 = mAngle2;
	dest->mAngle3 = mAngle3;
	dest->mAngle1Delta = mAngle1Delta;
	dest->mAngle2Delta = mAngle2Delta;
	dest->mAngle3Delta = mAngle3Delta;
	dest->mGravity = mGravity;
	dest->mDensity = mDensity;
	dest->mVariance = mVariance;
	FxChannel_Copy( &mFxChannels[FXCHAN_COLOR], &dest->mFxChannels[FXCHAN_COLOR] );
	FxChannel_Copy( &mFxChannels[FXCHAN_COLOR_RAND], &dest->mFxChannels[FXCHAN_COLOR_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_ALPHA], &dest->mFxChannels[FXCHAN_ALPHA] );
	FxChannel_Copy( &mFxChannels[FXCHAN_ALPHA_RAND], &dest->mFxChannels[FXCHAN_ALPHA_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_SIZE], &dest->mFxChannels[FXCHAN_SIZE] );
	FxChannel_Copy( &mFxChannels[FXCHAN_SIZE_RAND], &dest->mFxChannels[FXCHAN_SIZE_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_SIZE2], &dest->mFxChannels[FXCHAN_SIZE2] );
	FxChannel_Copy( &mFxChannels[FXCHAN_SIZE2_RAND], &dest->mFxChannels[FXCHAN_SIZE2_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_LENGTH], &dest->mFxChannels[FXCHAN_LENGTH] );
	FxChannel_Copy( &mFxChannels[FXCHAN_LENGTH_RAND], &dest->mFxChannels[FXCHAN_LENGTH_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_ROTATION_DELTA], &dest->mFxChannels[FXCHAN_ROTATION_DELTA] );
	FxChannel_Copy( &mFxChannels[FXCHAN_ROTATION_DELTA_RAND], &dest->mFxChannels[FXCHAN_ROTATION_DELTA_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY_X], &dest->mFxChannels[FXCHAN_VELOCITY_X] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY_Y], &dest->mFxChannels[FXCHAN_VELOCITY_Y] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY_Z], &dest->mFxChannels[FXCHAN_VELOCITY_Z] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY_X_RAND], &dest->mFxChannels[FXCHAN_VELOCITY_X_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY_Y_RAND], &dest->mFxChannels[FXCHAN_VELOCITY_Y_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY_Z_RAND], &dest->mFxChannels[FXCHAN_VELOCITY_Z_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY2_X], &dest->mFxChannels[FXCHAN_VELOCITY2_X] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY2_Y], &dest->mFxChannels[FXCHAN_VELOCITY2_Y] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY2_Z], &dest->mFxChannels[FXCHAN_VELOCITY2_Z] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY2_X_RAND], &dest->mFxChannels[FXCHAN_VELOCITY2_X_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY2_Y_RAND], &dest->mFxChannels[FXCHAN_VELOCITY2_Y_RAND] );
	FxChannel_Copy( &mFxChannels[FXCHAN_VELOCITY2_Z_RAND], &dest->mFxChannels[FXCHAN_VELOCITY2_Z_RAND] );
	dest->mTexCoordS = mTexCoordS;
	dest->mTexCoordT = mTexCoordT;
	dest->mElasticity = mElasticity;
	dest->mSequenceStartFrameMode = mSequenceStartFrameMode;
	dest->mSequenceFixedFrameValue = mSequenceFixedFrameValue;
	dest->mSequencePlayRateMode = mSequencePlayRateMode;
	dest->mSequenceFixedFpsValue = mSequenceFixedFpsValue;
	dest->mSequenceLoopMode = mSequenceLoopMode;
	dest->mSequenceLoopTimes = mSequenceLoopTimes;
}
#endif

// Original name unknown.
void PrimitiveTemplate::InitBackCompatibleParameters( BackCompatibleParameters *backCompatibleParameters )
{
	int channelId;
	int dim;

	memset(backCompatibleParameters, 0, sizeof(*backCompatibleParameters));
	for ( channelId = 0; channelId != FXCHAN_COUNT; channelId++ )
	{
		for ( dim = 0; dim != 3; dim++ )
		{
			backCompatibleParameters->fxChannels[channelId].start[dim].SetRange( 1.0f, 1.0f );
			backCompatibleParameters->fxChannels[channelId].end[dim].SetRange( 1.0f, 1.0f );
			backCompatibleParameters->fxChannels[channelId].parm.SetRange( 1.0f, 1.0f );
		}
	}
}

// Original name unknown.
void PrimitiveTemplate::MigrateBackCompatibleParameters( BackCompatibleParameters *backCompatibleParameters )
{
	bool forceUnitScale;
	int dimensions;
	int channelId;

#line 281
	assert( backCompatibleParameters );
	for ( channelId = 0; channelId != FXCHAN_COUNT; channelId++ )
	{
		if ( backCompatibleParameters->fxChannels[channelId].containsData )
		{
			forceUnitScale = false;
			dimensions = 1;
			if ( channelId == FXCHAN_ALPHA )
				forceUnitScale = true;
			if ( channelId == FXCHAN_COLOR )
				dimensions = 3;
			FxChannel_CreateViaMigration(&backCompatibleParameters->fxChannels[channelId], dimensions, mLife.GetValPct(0.5f), forceUnitScale, &mFxChannels[channelId]);
		}
	}
}

bool PrimitiveTemplate::ParseFloat( const char *val, float *min, float *max )
{
	int v;

	if ( !min || !max )
		return false;
	v = sscanf(val, "%f %f", min, max);
	if ( !v )
		return false;
	if ( v == 1 )
		*max = *min;
	return true;
}

bool PrimitiveTemplate::ParseVector( const char *val, vec3_t min, vec3_t max )
{
	int v;

	if ( !min || !max )
		return false;
	v = sscanf(val, "%f %f %f   %f %f %f", &min[0], &min[1], &min[2], &max[0], &max[1], &max[2]);
	if ( v < 3 || v == 4 || v == 5 )
		return false;
	if ( v == 3 )
		VectorCopy(min, max);
	return true;
}

bool PrimitiveTemplate::ParseGroupFlags( const char *val, int *groupFlags )
{
	char flag[][32] = { "\0", "\0", "\0", "0" };
	bool ok;
	int v;
	int i;

	ok = true;
#line 356
	assert( groupFlags );
	v = sscanf(val, "%s %s %s %s", flag[0], flag[1], flag[2], flag[3]);
	*groupFlags = 0;
	for ( i = 0; i < 4; i++ )
	{
		if ( i + 1 > v )
			return true;
		if ( !stricmp(flag[i], "linear") )
			*groupFlags |= FX_LINEAR;
		else if ( !stricmp(flag[i], "nonlinear") )
			*groupFlags |= FX_NONLINEAR;
		else if ( !stricmp(flag[i], "wave") )
			*groupFlags |= FX_WAVE;
		else if ( !stricmp(flag[i], "random") )
			*groupFlags |= FX_RAND;
		else if ( !stricmp(flag[i], "clamp") )
			*groupFlags |= FX_CLAMP;
		else
			ok = false;
	}
	return ok;
}

bool PrimitiveTemplate::ParseMin( const char *val )
{
	vec3_t min;

	if ( ParseVector(val, min, min) == true )
	{
		VectorCopy(min, mMin);
		mAttributeFlags |= FX_USE_BBOX | FX_USE_PHYSICS;
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseMax( const char *val )
{
	vec3_t max;

	if ( ParseVector(val, max, max) == true )
	{
		VectorCopy(max, mMax);
		mAttributeFlags |= FX_USE_BBOX | FX_USE_PHYSICS;
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseLife( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mLife.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseSpawnRange( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		if ( min > max )
			return false;
		mSpawnRange.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseDelay( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mSpawnDelay.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseCount( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mSpawnCount.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseElasticity( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		if ( min > max )
			return false;
		if ( min < 0.0f )
			return false;
		if ( min > 1.0f )
			return false;
		if ( max < 0.0f )
			return false;
		if ( max > 1.0f )
			return false;
		mElasticity.SetRange( min, max );
		mAttributeFlags |= FX_USE_PHYSICS;
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseOrigin1( const char *val )
{
	vec3_t min;
	vec3_t max;

	if ( ParseVector(val, min, max) == true )
	{
		mOrigin1X.SetRange( min[0], max[0] );
		mOrigin1Y.SetRange( min[1], max[1] );
		mOrigin1Z.SetRange( min[2], max[2] );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseOrigin2( const char *val )
{
	vec3_t min;
	vec3_t max;

	if ( ParseVector(val, min, max) == true )
	{
		mOrigin2X.SetRange( min[0], max[0] );
		mOrigin2Y.SetRange( min[1], max[1] );
		mOrigin2Z.SetRange( min[2], max[2] );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseRadius( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mRadius.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseHeight( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mHeight.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseWindModifier( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mWindModifier.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseRotation( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mRotation.SetRange( min, max );
		return true;
	}
	return false;
}

// Original name unknown.
float PrimitiveTemplate::GetBackCompatibleRange( float min, float max )
{
	float range;

#line 615
	assert( min <= max );
	if ( max > abs( min ) )
		range = max;
	else
		range = abs( min );
	return range;
}

void PrimitiveTemplate::CreateBackCompatibleRotationDeltaCurve( float initialValue, float keyScale, float lifetime, int channelId, float graphScale )
{
	const int keyCount = 20;
	float keys[keyCount * 2];
	int keyIndex;
	float timeWeight;
	float step;

	step = lifetime / 20.0f;
	for ( keyIndex = 0; keyIndex < keyCount; keyIndex++ )
	{
		keys[keyIndex*2] = (float)keyIndex / 19.0f;
#line 638
		vassert( (keys[keyIndex*2] >= 0), "(keys[keyIndex*2]) = %g", keys[keyIndex*2] );
#line 639
		vassert( (keys[keyIndex*2] <= 1), "(keys[keyIndex*2]) = %g", keys[keyIndex*2] );
		if ( !keyIndex )
		{
			if ( keyScale == 0.0f )
				keys[keyIndex*2+1] = initialValue;
			else
				keys[keyIndex*2+1] = initialValue / keyScale;
		}
		else
		{
			timeWeight = step * 0.00065f;
			timeWeight = I_fclamp(timeWeight, 0.0f, 1.0f);
			keys[keyIndex*2+1] = keys[(keyIndex - 1)*2+1] * (1.0f - timeWeight);
		}
#line 660
		vassert( (keys[keyIndex*2+1] >= -0.5f), "(keys[keyIndex*2+1]) = %g", keys[keyIndex*2+1] );
#line 661
		vassert( (keys[keyIndex*2+1] <= 0.5f), "(keys[keyIndex*2+1]) = %g", keys[keyIndex*2+1] );
	}
#ifdef EFFECTSED
	FxCurve_Release( (FxCurve *)mFxChannels[channelId].curve );
#endif
	mFxChannels[channelId].curve = FxCurve_AllocAndCreateWithKeys(keys, 1, keyCount);
	mFxChannels[channelId].scaleRange.SetRange( graphScale, graphScale );
}

// Original name unknown.
void PrimitiveTemplate::CreateBackCompatibleVelocityCurve( float initialValue, float keyScale, int channelId, float graphScale )
{
	const int keyCount = 2;
	float keys[keyCount][2];

	keys[0][0] = 0.0f;
	if ( keyScale == 0.0f )
		keys[0][1] = 0.0f;
	else
		keys[0][1] = initialValue / keyScale;
	keys[1][0] = 1.0f;
	keys[1][1] = keys[0][1];
#ifdef EFFECTSED
	FxCurve_Release((FxCurve *)mFxChannels[channelId].curve);
#endif
	mFxChannels[channelId].curve = FxCurve_AllocAndCreateWithKeys(keys[0], 1, keyCount);
	mFxChannels[channelId].scaleRange.SetRange( graphScale, graphScale );
}

// Original name unknown.
void PrimitiveTemplate::CreateBackCompatibleAccelerationCurve( float initialValue, float keyScale, float lifetime, int channelId, float graphScale )
{
	const int keyCount = 2;
	float keys[keyCount][2];

	keys[0][0] = 0.0f;
	keys[0][1] = 0.0f;
	keys[1][0] = 1.0f;
	keys[1][1] = initialValue * lifetime * 0.001f;
	if ( keyScale == 0.0f )
		keys[1][1] = 0.0f;
	else
		keys[1][1] = keys[1][1] / keyScale;
#ifdef EFFECTSED
	FxCurve_Release((FxCurve *)mFxChannels[channelId].curve);
#endif
	mFxChannels[channelId].curve = FxCurve_AllocAndCreateWithKeys(keys[0], 1, keyCount);
	mFxChannels[channelId].scaleRange.SetRange( graphScale, graphScale );
}

bool PrimitiveTemplate::ParseRotationDelta( const char *val )
{
	float min;
	float max;
	float range;

	if ( ParseFloat(val, &min, &max) )
	{
		if ( min > max )
			Swap(min, max);
		range = GetBackCompatibleRange(min, max);
		range = range * 2.0f;
		CreateBackCompatibleRotationDeltaCurve(min, range, mLife.mMin, FXCHAN_ROTATION_DELTA, range);
		if ( min != max )
		{
			mAttributeFlags |= FX_RAND_ROTATION_DELTA;
			CreateBackCompatibleRotationDeltaCurve(max, range, mLife.mMax, FXCHAN_ROTATION_DELTA_RAND, 1.0f);
		}
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseAngle( const char *val )
{
	vec3_t min;
	vec3_t max;

	if ( ParseVector(val, min, max) == true )
	{
		mAngle1.SetRange( min[0], max[0] );
		mAngle2.SetRange( min[1], max[1] );
		mAngle3.SetRange( min[2], max[2] );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseAngleDelta( const char *val )
{
	vec3_t min;
	vec3_t max;

	if ( ParseVector(val, min, max) == true )
	{
		mAngle1Delta.SetRange( min[0], max[0] );
		mAngle2Delta.SetRange( min[1], max[1] );
		mAngle3Delta.SetRange( min[2], max[2] );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseVelocity( const char *val )
{
	vec3_t min;
	vec3_t max;
	vec3_t range;
	float maxScale;

	if ( ParseVector(val, min, max) == true )
	{
		if ( min[0] > max[0] )
			Swap(min[0], max[0]);
		if ( min[1] > max[1] )
			Swap(min[1], max[1]);
		if ( min[2] > max[2] )
			Swap(min[2], max[2]);
		range[0] = GetBackCompatibleRange(min[0], max[0]);
		range[1] = GetBackCompatibleRange(min[1], max[1]);
		range[2] = GetBackCompatibleRange(min[2], max[2]);
		range[0] = range[0] * 2.0f;
		range[1] = range[1] * 2.0f;
		range[2] = range[2] * 2.0f;
		maxScale = I_fmax(I_fmax(range[0], range[1]), range[2]);
		CreateBackCompatibleVelocityCurve(min[0], maxScale, FXCHAN_VELOCITY_X, maxScale);
		CreateBackCompatibleVelocityCurve(min[1], maxScale, FXCHAN_VELOCITY_Y, maxScale);
		CreateBackCompatibleVelocityCurve(min[2], maxScale, FXCHAN_VELOCITY_Z, maxScale);
		if ( !VectorCompare(min, max) )
		{
			mAttributeFlags |= FX_RAND_VELOCITY;
			CreateBackCompatibleVelocityCurve(max[0], maxScale, FXCHAN_VELOCITY_X_RAND, 1.0f);
			CreateBackCompatibleVelocityCurve(max[1], maxScale, FXCHAN_VELOCITY_Y_RAND, 1.0f);
			CreateBackCompatibleVelocityCurve(max[2], maxScale, FXCHAN_VELOCITY_Z_RAND, 1.0f);
		}
		return true;
	}
	return false;
}

// Original name unknown.
bool PrimitiveTemplate::ParseFlag( const char *flag, const FxFlagEntry *flagEntries, int flagEntryCount )
{
	int i;
	const FxFlagEntry *entry;

#line 833
	assert( flag );
	for ( i = 0; i < flagEntryCount; i++ )
	{
		entry = &flagEntries[i];
		if ( !stricmp(entry->flag, flag) )
		{
			mAttributeFlags |= entry->masks[0];
			mSpawnFlags |= entry->masks[1];
			return true;
		}
	}
	return false;
}

bool PrimitiveTemplate::ParseFlags( const char *line, const FxFlagEntry *flagEntries, int flagEntryCount )
{
	char *flag;
	const char *linePos;
	int lineLength;
	int parsedLength;
	int flagLength;
	bool ok;

#line 861
	assert( line );
	assert( flagEntries );
	lineLength = strlen(line);
	if ( !lineLength )
		return false;
	flag = (char *)Hunk_AllocateTempMemoryInternal(lineLength);
	linePos = line;
	parsedLength = 0;
	ok = true;
	while ( parsedLength < lineLength )
	{
		if ( sscanf(linePos, "%s", flag) != 1 )
		{
			ok = false;
			break;
		}
		flagLength = strlen(flag);
#line 882
		assertMsg( (flagLength > 0 && flagLength <= lineLength), "(flagLength) = %i", flagLength );
		if ( !ParseFlag(flag, flagEntries, flagEntryCount) )
		{
			ok = false;
			break;
		}
		parsedLength += flagLength + 1;
		linePos = &line[parsedLength];
	}
	Hunk_FreeTempMemory(flag);
	return ok;
}

// Original name unknown.
bool PrimitiveTemplate::ParseAttributeFlags( const char *val )
{
	return ParseFlags(val, fxAttributeFlags, ARRAY_COUNT(fxAttributeFlags));
}

// Original name unknown.
bool PrimitiveTemplate::ParseSpawnFlags( const char *val )
{
	return ParseFlags(val, fxSpawnFlags, ARRAY_COUNT(fxSpawnFlags));
}

bool PrimitiveTemplate::ParseAcceleration( const char *val )
{
	vec3_t min;
	vec3_t max;
	vec3_t range;
	float lifetime;
	float maxRange;

	if ( ParseVector(val, min, max) == true )
	{
		if ( min[0] > max[0] )
			Swap(min[0], max[0]);
		if ( min[1] > max[1] )
			Swap(min[1], max[1]);
		if ( min[2] > max[2] )
			Swap(min[2], max[2]);
		lifetime = mLife.mMax;
		range[0] = GetBackCompatibleRange(min[0], max[0]);
		range[1] = GetBackCompatibleRange(min[1], max[1]);
		range[2] = GetBackCompatibleRange(min[2], max[2]);
		range[0] = range[0] * 2.0f;
		range[1] = range[1] * 2.0f;
		range[2] = range[2] * 2.0f;
		maxRange = I_fmax(I_fmax(range[0], range[1]), range[2]);
		maxRange = lifetime * 0.001f * maxRange;
		CreateBackCompatibleAccelerationCurve(min[0], maxRange, lifetime, FXCHAN_VELOCITY2_X, maxRange);
		CreateBackCompatibleAccelerationCurve(min[1], maxRange, lifetime, FXCHAN_VELOCITY2_Y, maxRange);
		CreateBackCompatibleAccelerationCurve(min[2], maxRange, lifetime, FXCHAN_VELOCITY2_Z, maxRange);
		if ( !VectorCompare(min, max) )
		{
			mAttributeFlags |= FX_RAND_VELOCITY2;
			CreateBackCompatibleAccelerationCurve(max[0], maxRange, lifetime, FXCHAN_VELOCITY2_X_RAND, 1.0f);
			CreateBackCompatibleAccelerationCurve(max[1], maxRange, lifetime, FXCHAN_VELOCITY2_Y_RAND, 1.0f);
			CreateBackCompatibleAccelerationCurve(max[2], maxRange, lifetime, FXCHAN_VELOCITY2_Z_RAND, 1.0f);
		}
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseGravity( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mGravity.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseDensity( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mDensity.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseVariance( const char *val )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
		mVariance.SetRange( min, max );
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseSequenceStartFrameMode( const char *val )
{
	int mode;

	mode = atoi(val);
	if ( mode < SFM_FIXED_FRAME || mode >= SFM_MODE_COUNT )
		return false;
	mSequenceStartFrameMode = (StartFrameMode)mode;
	return true;
}

bool PrimitiveTemplate::ParseSequenceFixedFrameValue( const char *val )
{
	mSequenceFixedFrameValue = atoi(val);
	if ( mSequenceFixedFrameValue < 1 )
		return false;
	return true;
}

bool PrimitiveTemplate::ParseSequencePlayRateMode( const char *val )
{
	int mode;

	mode = atoi(val);
	if ( mode < PRM_FIXED_FPS || mode >= PRM_MODE_COUNT )
		return false;
	mSequencePlayRateMode = (PlayRateMode)mode;
	return true;
}

bool PrimitiveTemplate::ParseSequenceFixedFpsValue( const char *val )
{
	mSequenceFixedFpsValue = atof(val);
	if ( mSequenceFixedFpsValue < 0.0f )
		return false;
	return true;
}

bool PrimitiveTemplate::ParseSequenceLoopMode( const char *val )
{
	int mode;

	mode = atoi(val);
	if ( mode < LM_FOREVER || mode >= LM_MODE_COUNT )
		return false;
	mSequenceLoopMode = (LoopMode)mode;
	return true;
}

bool PrimitiveTemplate::ParseSequenceLoopTimes( const char *val )
{
	mSequenceLoopTimes = atoi(val);
	if ( mSequenceLoopTimes < 0 )
		return false;
	return true;
}

bool PrimitiveTemplate::ParseSpawnFrustumCullRadius( const char *val )
{
	float radius;

#line 1082
	assert( val );
	radius = atof(val);
	if ( radius < 0.0f )
		return false;
	spawnFrustumCullRadius = radius;
	return true;
}

// Original name unknown.
bool PrimitiveTemplate::ParseBackCompatibleStart3( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId )
{
	vec3_t min;
	vec3_t max;
	int dim;

	if ( ParseVector(val, min, max) )
	{
#line 1102
		assert( backCompatibleParameters );
		for ( dim = 0; dim != 3; dim++ )
			backCompatibleParameters->fxChannels[channelId].start[dim].SetRange( min[dim], max[dim] );
		backCompatibleParameters->fxChannels[channelId].containsData = true;
		return true;
	}
	return false;
}

// Original name unknown.
bool PrimitiveTemplate::ParseBackCompatibleEnd3( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId )
{
	vec3_t min;
	vec3_t max;
	int dim;

	if ( ParseVector(val, min, max) )
	{
#line 1120
		assert( backCompatibleParameters );
		for ( dim = 0; dim != 3; dim++ )
			backCompatibleParameters->fxChannels[channelId].end[dim].SetRange( min[dim], max[dim] );
		backCompatibleParameters->fxChannels[channelId].containsData = true;
		return true;
	}
	return false;
}

// Original name unknown.
bool PrimitiveTemplate::ParseBackCompatibleStart( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
#line 1137
		assert( backCompatibleParameters );
		if ( min > max )
			Swap(min, max);
		backCompatibleParameters->fxChannels[channelId].start[0].SetRange( min, max );
		backCompatibleParameters->fxChannels[channelId].containsData = true;
		return true;
	}
	return false;
}

// Original name unknown.
bool PrimitiveTemplate::ParseBackCompatibleEnd( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
#line 1158
		assert( backCompatibleParameters );
		if ( min > max )
			Swap(min, max);
		backCompatibleParameters->fxChannels[channelId].end[0].SetRange( min, max );
		backCompatibleParameters->fxChannels[channelId].containsData = true;
		return true;
	}
	return false;
}

// Original name unknown.
bool PrimitiveTemplate::ParseBackCompatibleParm( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
	{
#line 1179
		assert( backCompatibleParameters );
		backCompatibleParameters->fxChannels[channelId].parm.SetRange( min, max );
		backCompatibleParameters->fxChannels[channelId].containsData = true;
		return true;
	}
	return false;
}

// Original name unknown.
bool PrimitiveTemplate::ParseBackCompatibleFlags( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId )
{
	int flags;

	if ( ParseGroupFlags(val, &flags) )
	{
#line 1196
		assert( backCompatibleParameters );
		backCompatibleParameters->fxChannels[channelId].flags |= flags;
		backCompatibleParameters->fxChannels[channelId].containsData = true;
		return true;
	}
	return false;
}

bool PrimitiveTemplate::ParseMaterials( GPValue *grp )
{
	const char *val;
	TMediaElement handle;
	GPObject *list;

	if ( !g_rendererExists )
	{
#line 1214
		assertFailMsg( 0, "g_rendererExists is false in SinglePlayer" );
		return true;
	}
	if ( grp->IsList() )
	{
		for ( list = grp->GetList(); list; list = list->GetNext() )
		{
			val = list->GetName();
			handle.material = FX_RegisterMaterial(val);
			mMediaHandles.AddHandle(handle);
		}
	}
	else
	{
		val = grp->GetTopValue();
		if ( val )
		{
			handle.material = FX_RegisterMaterial(val);
			mMediaHandles.AddHandle(handle);
		}
		else
		{
			FX_Print("PrimitiveTemplate::ParseMaterials called with an empty list!\n");
			return false;
		}
	}
	return true;
}

bool PrimitiveTemplate::ParseModels( GPValue *grp )
{
	const char *val;
	TMediaElement item;
	GPObject *list;

	if ( grp->IsList() )
	{
		for ( list = grp->GetList(); list; list = list->GetNext() )
		{
			val = list->GetName();
			item.model = FX_ModelRegister(val);
			if ( !item.model )
			{
				FX_Print("PrimitiveTemplate::ParseModels, could not register model '%s'\n", val);
				return false;
			}
			mMediaHandles.AddHandle(item);
		}
	}
	else
	{
		val = grp->GetTopValue();
		if ( !val )
		{
			FX_Print("PrimitiveTemplate::ParseModels called with an empty list!\n");
			return false;
		}
		item.model = FX_ModelRegister(val);
		if ( !item.model )
		{
			FX_Print("PrimitiveTemplate::ParseModels, could not register model '%s'\n", val);
			return false;
		}
		mMediaHandles.AddHandle(item);
	}
	return true;
}

bool PrimitiveTemplate::ParseImpactFxStrings( GPValue *grp )
{
	const char *val;
	EffectTemplate *fx;
	GPObject *list;

	if ( grp->IsList() )
	{
		for ( list = grp->GetList(); list; list = list->GetNext() )
		{
			val = list->GetName();
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mImpactFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Impact effect file not found.\n");
				return false;
			}
		}
	}
	else
	{
		val = grp->GetTopValue();
		if ( val )
		{
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mImpactFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Impact effect file not found.\n");
				return false;
			}
		}
		else
		{
			FX_Print("PrimitiveTemplate::ParseImpactFxStrings called with an empty list!\n");
			return false;
		}
	}
	mAttributeFlags |= FX_IMPACT_FX | FX_USE_PHYSICS;
	return true;
}

bool PrimitiveTemplate::ParseDeathFxStrings( GPValue *grp )
{
	const char *val;
	EffectTemplate *fx;
	GPObject *list;

	if ( grp->IsList() )
	{
		for ( list = grp->GetList(); list; list = list->GetNext() )
		{
			val = list->GetName();
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mDeathFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Death effect file not found.\n");
				return false;
			}
		}
	}
	else
	{
		val = grp->GetTopValue();
		if ( val )
		{
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mDeathFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Death effect file not found.\n");
				return false;
			}
		}
		else
		{
			FX_Print("PrimitiveTemplate::ParseDeathFxStrings called with an empty list!\n");
			return false;
		}
	}
	mAttributeFlags |= FX_DEATH_FX;
	return true;
}

bool PrimitiveTemplate::ParseEmitterFxStrings( GPValue *grp )
{
	const char *val;
	EffectTemplate *fx;
	GPObject *list;

	if ( grp->IsList() )
	{
		for ( list = grp->GetList(); list; list = list->GetNext() )
		{
			val = list->GetName();
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mEmitterFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Emitter effect file not found.\n");
				return false;
			}
		}
	}
	else
	{
		val = grp->GetTopValue();
		if ( val )
		{
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mEmitterFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Emitter effect file not found.\n");
				return false;
			}
		}
		else
		{
			FX_Print("PrimitiveTemplate::ParseEmitterFxStrings called with an empty list!\n");
			return false;
		}
	}
	mAttributeFlags |= FX_EMIT_FX;
	return true;
}

bool PrimitiveTemplate::ParsePlayFxStrings( GPValue *grp )
{
	const char *val;
	EffectTemplate *fx;
	GPObject *list;

	if ( grp->IsList() )
	{
		for ( list = grp->GetList(); list; list = list->GetNext() )
		{
			val = list->GetName();
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mPlayFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Effect file not found.\n");
				return false;
			}
		}
	}
	else
	{
		val = grp->GetTopValue();
		if ( val )
		{
			fx = FX_RegisterEffect(val);
			if ( fx )
			{
				mPlayFxHandles.AddEffect(fx);
			}
			else
			{
				FX_Print("FxTemplate: Effect file not found.\n");
				return false;
			}
		}
		else
		{
			FX_Print("PrimitiveTemplate::ParsePlayFxStrings called with an empty list!\n");
			return false;
		}
	}
	return true;
}

void PrimitiveTemplate::ParseChannelRgbCurve( GPValue *pairs, FxChannelId channel )
{
	GPObject *list;
	GPObject *listIter;
	int keyCount;
	float (*keys)[4];

	list = pairs->GetList();
	keyCount = 0;
	for ( listIter = list; listIter; listIter = listIter->GetNext() )
		keyCount++;
#ifdef EFFECTSED
	keys = new float[keyCount][4];
#else
	keys = (float (*)[4])Hunk_AllocateTempMemoryInternal(keyCount * sizeof(keys[0]));
#endif
	keyCount = 0;
	for ( listIter = list; listIter; listIter = listIter->GetNext() )
	{
		sscanf(listIter->GetName(), "%f %f %f %f", &keys[keyCount][0], &keys[keyCount][1], &keys[keyCount][2], &keys[keyCount][3]);
		keyCount++;
	}
#ifdef EFFECTSED
	FxCurve_Release((FxCurve *)mFxChannels[channel].curve);
#endif
	mFxChannels[channel].curve = FxCurve_AllocAndCreateWithKeys(keys[0], 3, keyCount);
#ifdef EFFECTSED
	delete[] keys;
#else
	Hunk_FreeTempMemory(keys);
#endif
}

void PrimitiveTemplate::ParseChannelCurve( GPValue *pairs, FxChannelId channel )
{
	GPObject *list;
	GPObject *listIter;
	int keyCount;
	float (*keys)[2];

	list = pairs->GetList();
	keyCount = 0;
	for ( listIter = list; listIter; listIter = listIter->GetNext() )
		keyCount++;
#ifdef EFFECTSED
	keys = new float[keyCount][2];
#else
	keys = (float (*)[2])Hunk_AllocateTempMemoryInternal(keyCount * sizeof(keys[0]));
#endif
	keyCount = 0;
	for ( listIter = list; listIter; listIter = listIter->GetNext() )
	{
		sscanf(listIter->GetName(), "%f %f", &keys[keyCount][0], &keys[keyCount][1]);
		keyCount++;
	}
#ifdef EFFECTSED
	FxCurve_Release((FxCurve *)mFxChannels[channel].curve);
#endif
	mFxChannels[channel].curve = FxCurve_AllocAndCreateWithKeys(keys[0], 1, keyCount);
#ifdef EFFECTSED
	delete[] keys;
#else
	Hunk_FreeTempMemory(keys);
#endif
}

// Original name unknown.
void PrimitiveTemplate::ParseChannelScale( const char *val, FxChannelId channel )
{
	float min;
	float max;

	if ( ParseFloat(val, &min, &max) )
		mFxChannels[channel].scaleRange.SetRange( min, max );
}

bool PrimitiveTemplate::ParseChannel( BackCompatibleParameters *backCompatibleParameters, GPGroup *grp, FxChannelId channelId )
{
	GPValue *pairs;
	const char *key;
	const char *val;

	for ( pairs = grp->GetPairs(); pairs; pairs = pairs->GetNext() )
	{
		key = pairs->GetName();
		val = pairs->GetTopValue();
		if ( !stricmp(key, "curve") )
		{
			if ( channelId == FXCHAN_COLOR || channelId == FXCHAN_COLOR_RAND )
				ParseChannelRgbCurve(pairs, channelId);
			else
				ParseChannelCurve(pairs, channelId);
		}
		else if ( !stricmp(key, "scale") )
		{
			ParseChannelScale(val, channelId);
		}
		else if ( !stricmp(key, "start") )
		{
			if ( channelId == FXCHAN_COLOR || channelId == FXCHAN_COLOR_RAND )
				ParseBackCompatibleStart3(backCompatibleParameters, val, channelId);
			else
				ParseBackCompatibleStart(backCompatibleParameters, val, channelId);
		}
		else if ( !stricmp(key, "end") )
		{
			if ( channelId == FXCHAN_COLOR || channelId == FXCHAN_COLOR_RAND )
				ParseBackCompatibleEnd3(backCompatibleParameters, val, channelId);
			else
				ParseBackCompatibleEnd(backCompatibleParameters, val, channelId);
		}
		else if ( !stricmp(key, "parm") || !stricmp(key, "parms") )
		{
			ParseBackCompatibleParm(backCompatibleParameters, val, channelId);
		}
		else if ( !stricmp(key, "flags") || !stricmp(key, "flag") )
		{
			ParseBackCompatibleFlags(backCompatibleParameters, val, channelId);
		}
		else
		{
			FX_Print("Unknown key parsing a channel: %s\n", key);
		}
	}
	return true;
}

// Original name unknown.
bool PrimitiveTemplate::ParseMaterialImpact( const char *val )
{
	I_strncpyz(mMaterialImpact, val, sizeof(mMaterialImpact));
	return true;
}

bool PrimitiveTemplate::ParsePrimitiveInternal( BackCompatibleParameters *backCompatibleParameters, GPGroup *grp )
{
	GPGroup *subGrp;
	GPValue *pairs;
	const char *key;
	const char *val;

	pairs = grp->GetPairs();
	key = NULL;
	InitBackCompatibleParameters(backCompatibleParameters);
	while ( pairs )
	{
		key = pairs->GetName();
		val = pairs->GetTopValue();
		if ( !stricmp(key, "count") )
		{
			if ( !ParseCount(val) )
				break;
		}
		else if ( !stricmp(key, "shaders") || !stricmp(key, "shader") )
		{
			if ( !ParseMaterials(pairs) )
				break;
		}
		else if ( !stricmp(key, "models") || !stricmp(key, "model") )
		{
			if ( !ParseModels(pairs) )
				break;
		}
		else if ( !stricmp(key, "impactfx") )
		{
			if ( !ParseImpactFxStrings(pairs) )
				break;
		}
		else if ( !stricmp(key, "deathfx") )
		{
			if ( !ParseDeathFxStrings(pairs) )
				break;
		}
		else if ( !stricmp(key, "emitfx") )
		{
			if ( !ParseEmitterFxStrings(pairs) )
				break;
		}
		else if ( !stricmp(key, "playfx") )
		{
			if ( !ParsePlayFxStrings(pairs) )
				break;
		}
		else if ( !stricmp(key, "life") )
		{
			if ( !ParseLife(val) )
				break;
		}
		else if ( !stricmp(key, "cullrange") )
		{
			mSpawnRange.mMax = atof(val);
		}
		else if ( !stricmp(key, "spawnRange") )
		{
			if ( !ParseSpawnRange(val) )
				break;
		}
		else if ( !stricmp(key, "delay") )
		{
			if ( !ParseDelay(val) )
				break;
		}
		else if ( !stricmp(key, "bounce") || !stricmp(key, "intensity") )
		{
			if ( !ParseElasticity(val) )
				break;
		}
		else if ( !stricmp(key, "min") )
		{
			if ( !ParseMin(val) )
				break;
		}
		else if ( !stricmp(key, "max") )
		{
			if ( !ParseMax(val) )
				break;
		}
		else if ( !stricmp(key, "angle") || !stricmp(key, "angles") )
		{
			if ( !ParseAngle(val) )
				break;
		}
		else if ( !stricmp(key, "angleDelta") )
		{
			if ( !ParseAngleDelta(val) )
				break;
		}
		else if ( !stricmp(key, "velocity") || !stricmp(key, "vel") )
		{
			if ( !ParseVelocity(val) )
				break;
		}
		else if ( !stricmp(key, "acceleration") || !stricmp(key, "accel") )
		{
			if ( !ParseAcceleration(val) )
				break;
		}
		else if ( !stricmp(key, "gravity") )
		{
			if ( !ParseGravity(val) )
				break;
		}
		else if ( !stricmp(key, "density") )
		{
			if ( !ParseDensity(val) )
				break;
		}
		else if ( !stricmp(key, "variance") )
		{
			if ( !ParseVariance(val) )
				break;
		}
		else if ( !stricmp(key, "origin") )
		{
			if ( !ParseOrigin1(val) )
				break;
		}
		else if ( !stricmp(key, "origin2") )
		{
			if ( !ParseOrigin2(val) )
				break;
		}
		else if ( !stricmp(key, "radius") )
		{
			if ( !ParseRadius(val) )
				break;
		}
		else if ( !stricmp(key, "height") )
		{
			if ( !ParseHeight(val) )
				break;
		}
		else if ( !stricmp(key, "wind") )
		{
			if ( !ParseWindModifier(val) )
				break;
		}
		else if ( !stricmp(key, "rotation") )
		{
			if ( !ParseRotation(val) )
				break;
		}
		else if ( !I_stricmp(key, "rotationDelta") )
		{
			if ( !ParseRotationDelta(val) )
				break;
		}
		else if ( !stricmp(key, "flags") || !stricmp(key, "flag") )
		{
			if ( !ParseAttributeFlags(val) )
				break;
		}
		else if ( !stricmp(key, "spawnFlags") || !stricmp(key, "spawnFlag") )
		{
			if ( !ParseSpawnFlags(val) )
				break;
		}
		else if ( !stricmp(key, "nonUniformScale") )
		{
			mNonUniformScale = atoi(val) != 0;
		}
		else if ( !stricmp(key, "useLength") )
		{
			useLength = atoi(val) != 0;
		}
		else if ( !stricmp(key, "name") )
		{
			if ( !val )
				break;
			I_strncpyz(mName, val, sizeof(mName));
		}
		else if ( !stricmp(key, "shaderImpact") )
		{
			if ( !ParseMaterialImpact(val) )
				break;
		}
		else if ( !stricmp(key, "sequenceStartFrameMode") )
		{
			if ( !ParseSequenceStartFrameMode(val) )
				break;
		}
		else if ( !stricmp(key, "sequenceFixedFrameValue") )
		{
			if ( !ParseSequenceFixedFrameValue(val) )
				break;
		}
		else if ( !stricmp(key, "sequencePlayRateMode") )
		{
			if ( !ParseSequencePlayRateMode(val) )
				break;
		}
		else if ( !stricmp(key, "sequenceFixedFpsValue") )
		{
			if ( !ParseSequenceFixedFpsValue(val) )
				break;
		}
		else if ( !stricmp(key, "sequenceLoopMode") )
		{
			if ( !ParseSequenceLoopMode(val) )
				break;
		}
		else if ( !stricmp(key, "sequenceLoopTimes") )
		{
			if ( !ParseSequenceLoopTimes(val) )
				break;
		}
		else if ( !stricmp(key, "spawnFrustumCullRadius") )
		{
			if ( !ParseSpawnFrustumCullRadius(val) )
				break;
		}
		else
		{
			FX_Print("Unknown key parsing an effect primitive: %s\n", key);
			return false;
		}
		pairs = pairs->GetNext();
		key = NULL;
	}
	if ( key )
	{
		FX_Print("^1FX Error while parsing key '%s'\n", key);
		return false;
	}
	if ( mMin[0] > mMax[0] || mMin[1] > mMax[1] || mMin[2] > mMax[2] )
	{
		FX_Print("^1FX bounding box mins / maxs invalid for effect '%s'\n", mName);
		return false;
	}
	if ( mMax[0] - mMin[0] > mMax[2] - mMin[2] || mMax[1] - mMin[1] > mMax[2] - mMin[2] )
	{
		FX_Print("^1FX bounding box width or depth is larger than height for effect '%s'\n", mName);
		return false;
	}
	subGrp = grp->GetSubGroups();
	while ( subGrp )
	{
		key = subGrp->GetName();
		if ( !stricmp(key, "rgb") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_COLOR) )
				break;
		}
		else if ( !stricmp(key, "rgb2") || !stricmp(key, "rgbRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_COLOR_RAND) )
				break;
		}
		else if ( !stricmp(key, "alpha") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_ALPHA) )
				break;
		}
		else if ( !stricmp(key, "alphaRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_ALPHA_RAND) )
				break;
		}
		else if ( !stricmp(key, "size") || !stricmp(key, "width") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_SIZE) )
				break;
		}
		else if ( !stricmp(key, "sizeRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_SIZE_RAND) )
				break;
		}
		else if ( !stricmp(key, "size2") || !stricmp(key, "width2") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_SIZE2) )
				break;
		}
		else if ( !stricmp(key, "size2Rand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_SIZE2_RAND) )
				break;
		}
		else if ( !stricmp(key, "length") || !stricmp(key, "height") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_LENGTH) )
				break;
		}
		else if ( !stricmp(key, "lengthRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_LENGTH_RAND) )
				break;
		}
		else if ( !stricmp(key, "rotationDelta") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_ROTATION_DELTA) )
				break;
		}
		else if ( !stricmp(key, "rotationDeltaRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_ROTATION_DELTA_RAND) )
				break;
		}
		else if ( !stricmp(key, "velocityX") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY_X) )
				break;
		}
		else if ( !stricmp(key, "velocityY") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY_Y) )
				break;
		}
		else if ( !stricmp(key, "velocityZ") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY_Z) )
				break;
		}
		else if ( !stricmp(key, "velocityXRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY_X_RAND) )
				break;
		}
		else if ( !stricmp(key, "velocityYRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY_Y_RAND) )
				break;
		}
		else if ( !stricmp(key, "velocityZRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY_Z_RAND) )
				break;
		}
		else if ( !stricmp(key, "velocity2X") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY2_X) )
				break;
		}
		else if ( !stricmp(key, "velocity2Y") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY2_Y) )
				break;
		}
		else if ( !stricmp(key, "velocity2Z") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY2_Z) )
				break;
		}
		else if ( !stricmp(key, "velocity2XRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY2_X_RAND) )
				break;
		}
		else if ( !stricmp(key, "velocity2YRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY2_Y_RAND) )
				break;
		}
		else if ( !stricmp(key, "velocity2ZRand") )
		{
			if ( !ParseChannel(backCompatibleParameters, subGrp, FXCHAN_VELOCITY2_Z_RAND) )
				break;
		}
		else
		{
			FX_Print("Unknown group key parsing a particle: %s\n", key);
			return false;
		}
		subGrp = subGrp->GetNext();
		key = NULL;
	}
	if ( key )
	{
		FX_Print("^1FX Error while parsing key '%s'\n", key);
		return false;
	}
	MigrateBackCompatibleParameters(backCompatibleParameters);
	return true;
}

bool PrimitiveTemplate::ParsePrimitive( GPGroup *grp )
{
	bool success;
	BackCompatibleParameters *backCompatibleParameters;

#ifdef EFFECTSED
	backCompatibleParameters = new BackCompatibleParameters;
#else
	backCompatibleParameters = (BackCompatibleParameters *)Hunk_AllocateTempMemoryInternal(sizeof(*backCompatibleParameters));
#endif
	success = ParsePrimitiveInternal(backCompatibleParameters, grp);
#ifdef EFFECTSED
	delete backCompatibleParameters;
#else
	Hunk_FreeTempMemory(backCompatibleParameters);
#endif
	return success;
}

void FX_Print( const char *fmt, ... )
{
	va_list argptr;
	char msg[1024];

	va_start(argptr, fmt);
	_vsnprintf(msg, sizeof(msg), fmt, argptr);
	va_end(argptr);
#ifdef EFFECTSED
	// skip a leading colour code
	if ( strlen(msg) > 2 && msg[0] == '^' )
		WarningBox(msg + 2);
	else
		WarningBox(msg);
#else
	Com_Printf(msg);
#endif
}

Material *FX_RegisterMaterial( const char *material )
{
#ifdef EFFECTSED
	return (Material *)Media_Register(material, 0);
#elif defined(DEDICATED)
	return NULL;
#else
	return re.RegisterMaterial(material, 3, 6);
#endif
}

XModel *FX_ModelRegister( const char *name )
{
	XModel *model;

	if ( !Com_ValidXModelName(name) )
		return NULL;
#ifdef EFFECTSED
	model = (XModel *)Media_Register(name, 1);
#else
	model = FX_XModelPrecache(name + 7);
#endif
	return model;
}

int FX_GetPrimMediaType( PrimType type )
{
	switch ( type )
	{
	case PT_PARTICLE:
	case PT_TAIL:
	case PT_DECAL:
	case PT_ORIENTEDPARTICLE:
	case PT_CLOUD:
		return MEDIA_MATERIALS;
	case PT_EMITTER:
		return MEDIA_MODELS;
	default:
#line 2193
		assertFailMsg( 0, va( "unhandled fx prim type %d", type ) );
		return MEDIA_MATERIALS;
	}
}

void FxRange::SetRange( float min, float max )
{
	mMin = min;
	mMax = max;
}

float FxRange::GetVal() const
{
	if ( mMin == mMax )
		return mMin;
	return flrand(mMin, mMax);
}

float FxRange::GetValPct( float percent ) const
{
	return mMin + ( mMax - mMin ) * percent;
}
