#include "../universal/assertive.h"
#include "../universal/com_memory.h"
#include "FxScheduler.h"
#include "FxArchive.h"

#undef IS_NAN
#define IS_NAN(x) (((*(int *)&x) & (255 << 23)) == (255 << 23))

#include "../cgame/cg_local.h"

#ifdef EFFECTSED
// The asserts print the original name of these variables; gcc reserves it.
#define or or_
#endif

#ifndef EFFECTSED
FxBoltFrame *FxBoltFrame::g_mFrameList = NULL;
#endif
FxMemMgr<FxBoltFrame> FxBoltFrame::gmMemMgr;
FxMemMgr<Effect> Effect::gmMemMgr;
FxMemMgr<Light> Light::gmMemMgr;
FxMemMgr<Particle> Particle::gmMemMgr;
FxMemMgr<Line> Line::gmMemMgr;
FxMemMgr<OrientedParticle> OrientedParticle::gmMemMgr;
FxMemMgr<Tail> Tail::gmMemMgr;
FxMemMgr<Cylinder> Cylinder::gmMemMgr;
FxMemMgr<Emitter> Emitter::gmMemMgr;
FxMemMgr<Cloud> Cloud::gmMemMgr;
#ifdef EFFECTSED
int marker_FxPrimitives = 0;
FxBoltFrame *FxBoltFrame::g_mFrameList = NULL;
#else
int marker_FxPrimitives;
#endif

static void FX_ColorToBytes( const vec3_t rgb, unsigned char *out )
{
	int value;
	int i;

	for ( i = 0; i < 3; i++ )
	{
		value = I_clamp( (int)( rgb[i] * 255.0f ), 0, 255 );
		out[i] = value;
	}
}

FxBoltFramePtr FxBoltFrame::Acquire( const FxBoltInfo &bolt )
{
	FxBoltFrame *frame;

	for ( frame = g_mFrameList; frame; frame = frame->mNextFrame )
	{
		if ( frame->mBolt.dobjHandle == bolt.dobjHandle && frame->mBolt.boneIndex == bolt.boneIndex )
			return FxBoltFramePtr( frame );
	}
	return FxBoltFramePtr( new FxBoltFrame( bolt ) );
}

void FxBoltFrame::Release()
{
	FxBoltFrame **ppPrev;

	mRefCount--;
	if ( !mRefCount )
	{
		for ( ppPrev = &g_mFrameList; *ppPrev; ppPrev = &( *ppPrev )->mNextFrame )
		{
			if ( *ppPrev == this )
			{
				*ppPrev = mNextFrame;
				break;
			}
		}
		delete this;
	}
}

const orientation_t *FxBoltFrame::GetOrientation()
{
#ifdef EFFECTSED
	if ( mBolt.dobjHandle < 0 )
		return 0;
	if ( mTimeStamp != theFxHelper->mTime )
	{
		mTimeStamp = theFxHelper->mTime;
		if ( !FX_GetBoneOrientation( &mBolt, &mOrient ) )
		{
			mBolt.dobjHandle = -1;
			mBolt.boneIndex = -1;
			return 0;
		}
	}
	return &mOrient;
#elif defined(DEDICATED)
	return 0;
#else
	if ( mBolt.dobjHandle < 0 )
		return 0;
#ifdef COD2SP
	if ( mTimeStamp != CL_GetSkelTimeStamp() )
	{
		mTimeStamp = CL_GetSkelTimeStamp();
#else // !COD2SP
	if ( mTimeStamp != CL_GetSkelTimeStamp( 0 ) )
	{
		mTimeStamp = CL_GetSkelTimeStamp( 0 );
#endif // COD2SP
		if ( !FX_GetBoneOrientation( &mBolt, &mOrient ) )
		{
			mBolt.dobjHandle = -1;
			mBolt.boneIndex = -1;
			return 0;
		}
	}
	return &mOrient;
#endif
}

FxBoltFrame::FxBoltFrame( const FxBoltInfo &bolt )
{
	mRefCount = 0;
#ifdef EFFECTSED
	mTimeStamp = -1;
#else
	mTimeStamp = 0;
#endif
	mBolt = bolt;
	mNextFrame = g_mFrameList;
	g_mFrameList = this;
}

#ifndef EFFECTSED

void FxBoltFramePtr::Archive( FxArchive *arch )
{
	FxBoltInfo bolt;

	if ( arch->IsReading() )
	{
		bolt.dobjHandle = arch->ReadInt();
		if ( bolt.dobjHandle >= 0 )
		{
			bolt.boneIndex = arch->ReadInt();
			*this = FxBoltFrame::Acquire( bolt );
		}
		else
		{
			*this = 0;
		}
	}
	else if ( mFramePtr )
	{
		arch->WriteInt( mFramePtr->mBolt.dobjHandle );
		arch->WriteInt( mFramePtr->mBolt.boneIndex );
	}
	else
	{
		arch->WriteInt( -1 );
	}
}

#endif

static void *FxModelAlloc( int size )
{
	return Hunk_AllocInternal( size );
}

XModel *FX_XModelPrecache( const char *name )
{
	return XModelPrecache( name, FxModelAlloc, FxModelAlloc );
}

Effect::Effect()
{
}

Effect::~Effect()
{
}

void Effect::Die()
{
}

bool Effect::Cull()
{
	return false;
}

void Effect::Draw()
{
}

bool Effect::GetBoltOrientation( const orientation_t **or_ )
{
#line 205
	assert( or );
	if ( mBolt.IsValid() )
	{
		*or_ = mBolt.Get()->GetOrientation();
		if ( !*or_ )
			return false;
	}
	return true;
}

// Frustum planes to test against; some effects skip the far planes.
int Effect::GetCullPlaneCount()
{
	if ( mFlags & 0x2000000 )
		return I_min( 5, theFxHelper->mCamera.numPlanes );
	return theFxHelper->mCamera.numPlanes;
}

bool Effect::Update()
{
	int lifeTime;

	if ( mTimeStart > theFxHelper->mTime )
		return false;
	lifeTime = GetLifeTime();
#line 237
	assert( lifeTime != 0 );
	mFrameNormTime = (float)( theFxHelper->mTime - mTimeStart ) / lifeTime;
	if ( mFrameNormTime > 1.0f )
		mFrameNormTime = 1.0f;
	if ( mFrameNormTime < 0.0f )
		mFrameNormTime = 0.0f;
	return true;
}

void Effect::SetTimeStartEnd( int start, int end )
{
#line 252
	assert( end > start );
	mTimeStart = start;
	mTimeEnd = end;
}

int Effect::GetAge()
{
	int age;

	age = theFxHelper->mTime - mTimeStart;
#line 263
	vassert( (age >= 0), "(age) = %i", age );
	return age;
}

void Effect::SetBoltFrame( const FxBoltFramePtr *boltFrame )
{
#line 271
	assert( boltFrame );
	mBolt = *boltFrame;
}

#ifndef EFFECTSED

unsigned char Effect::TypeID()
{
	return 0;
}

void Effect::Archive( FxArchive *arch )
{
	arch->ArchiveVec3( mOrigin1 );
	arch->ArchiveInt( &mTimeStart );
	arch->ArchiveInt( &mTimeEnd );
	arch->ArchiveInt( &mFlags );
	arch->ArchiveInt( &mGroupFlags );
	arch->ArchiveVec3( mMin );
	arch->ArchiveVec3( mMax );
	arch->ArchiveEffect( &mImpactFx );
	arch->ArchiveEffect( &mDeathFx );
	arch->ArchiveData( &mRefEnt, sizeof( mRefEnt ) );
	arch->ArchiveEffect( &mFx );
	arch->ArchiveInt( &mPrimIndex );
	arch->ArchiveMaterial( &mRefEnt.customMaterial );
	arch->ArchiveModel( &mModel );
	mBolt.Archive( arch );
	if ( arch->IsReading() )
	{
		mClusterId = FX_GetCluster( mRefEnt.origin );
		FX_SetSortGroup( this );
	}
}

void Effect::FixupArchiveLoad( const PrimitiveTemplate *primTemplate )
{
}

#endif

static void FX_AddFxToScene( Effect *effect, int reType )
{
	GfxEntity ent;

	memset( &ent, 0, sizeof( ent ) );
	ent.reType = reType;
	ent.customMaterial = effect->mRefEnt.customMaterial;
	ent.rotation = effect->mRefEnt.rotation;
	AxisCopy( effect->mRefEnt.axis, ent.axis );
	VectorCopy( effect->mRefEnt.origin, ent.origin );
	ent.radius[0] = effect->mRefEnt.radius[0];
	ent.radius[1] = effect->mRefEnt.radius[1];
	ent.materialRGBA[0] = effect->mRefEnt.materialRGBA[0];
	ent.materialRGBA[1] = effect->mRefEnt.materialRGBA[1];
	ent.materialRGBA[2] = effect->mRefEnt.materialRGBA[2];
	ent.materialRGBA[3] = effect->mRefEnt.materialRGBA[3];
	ent.materialSubimageIndex = effect->mRefEnt.materialSubimageIndex;
	ent.scale = effect->mRefEnt.scale;
	VectorCopy( effect->mRefEnt.endpos, ent.endpos );
	if ( effect->mFlags & 1 )
		ent.renderFxFlags |= 8;
	if ( effect->mFlags & 0x4000000 )
		ent.renderFxFlags |= 0x80;
	theFxHelper->AddFxToScene( &ent, effect->mModel );
}

Particle::Particle()
{
	VectorClear( mImpactVector );
}

Particle::~Particle()
{
}

void Particle::Die()
{
	vec3_t norm;
	float vecLength;

	if ( ( mFlags & 0x200 ) && !( mFlags & 0x400 ) && mDeathFx )
	{
		VectorSet( norm, flrand( -1.0f, 1.0f ), flrand( -1.0f, 1.0f ), flrand( -1.0f, 1.0f ) );
		vecLength = Vec3Length( norm );
		if ( vecLength < 1e-6 )
			VectorSet( norm, 0.0f, 0.0f, 1.0f );
		else
			VectorScale( norm, 1.0f / vecLength, norm );
		theFxScheduler->PlayEffect( mDeathFx, mOrigin1, norm );
	}
}

bool Particle::Cull()
{
	return theFxHelper->CullSphere( mRefEnt.origin, mRefEnt.radius[0], GetCullPlaneCount() );
}

void Particle::Draw()
{
	if ( mRefEnt.radius[0] == 0.0f || mRefEnt.radius[1] == 0.0f )
		return;
	FX_AddFxToScene( this, 4 );
}

bool Particle::Update()
{
	const orientation_t *or_;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	if ( !UpdateOrigin( or_ ) )
		return false;
	if ( or_ )
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
	else
		VectorCopy( mOrigin1, mRefEnt.origin );
	UpdateSize();
	if ( mRefEnt.radius[0] == 0.0f )
		return true;
	UpdateSize2();
	if ( mRefEnt.radius[1] == 0.0f )
		return true;
	UpdateRGB();
	UpdateAlpha();
	UpdateRotation();
	UpdateSubimage();
	return true;
}

void Particle::SetAxis( const vec3_t *ax )
{
#line 454
	assertVec3( Vec3IsNormalized( ax[0] ), ax[0] );
#line 455
	assertVec3( Vec3IsNormalized( ax[1] ), ax[1] );
#line 456
	assertVec3( Vec3IsNormalized( ax[2] ), ax[2] );
	Vec3CopyOrClear( ax[0], mAxis[0] );
	Vec3CopyOrClear( ax[1], mAxis[1] );
	Vec3CopyOrClear( ax[2], mAxis[2] );
}

void FxChannelInstance_Create( const FxChannel *master, FxChannelInstance *createe )
{
#line 466
	assert( master );
#line 467
	assert( createe );
	FxCurveIterator_Create( &createe->curveIterator, master->curve );
	createe->scale = master->scaleRange.GetVal();
}

void Particle::CreateChannelInstances( const PrimitiveTemplate *primTemp )
{
#line 476
	assert( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_COLOR], &colorChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_COLOR_RAND], &colorRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_ALPHA], &alphaChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_ALPHA_RAND], &alphaRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE], &sizeChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE_RAND], &sizeRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE2], &size2ChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE2_RAND], &size2RandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_ROTATION_DELTA], &rotationDeltaChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_ROTATION_DELTA_RAND], &rotationDeltaRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY_X], &velocityXChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY_Y], &velocityYChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY_Z], &velocityZChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY_X_RAND], &velocityXRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY_Y_RAND], &velocityYRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY_Z_RAND], &velocityZRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY2_X], &velocity2XChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY2_Y], &velocity2YChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY2_Z], &velocity2ZChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY2_X_RAND], &velocity2XRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY2_Y_RAND], &velocity2YRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_VELOCITY2_Z_RAND], &velocity2ZRandChannelInstance );
}

void Particle::SetRandomVelocityWeights( float weight1, float weight2, float weight3 )
{
#line 507
	assertMsg( (weight1 >= 0.0f), "(weight1) = %g", weight1 );
#line 508
	assertMsg( (weight2 >= 0.0f), "(weight2) = %g", weight2 );
#line 509
	assertMsg( (weight3 >= 0.0f), "(weight3) = %g", weight3 );
#line 510
	assertMsg( (weight1 <= 1.0f), "(weight1) = %g", weight1 );
#line 511
	assertMsg( (weight2 <= 1.0f), "(weight2) = %g", weight2 );
#line 512
	assertMsg( (weight3 <= 1.0f), "(weight3) = %g", weight3 );
	VectorSet( mRandomVelocityWeights, weight1, weight2, weight3 );
}

void Particle::SetRandomVelocity2Weights( float weight1, float weight2, float weight3 )
{
#line 520
	assertMsg( (weight1 >= 0.0f), "(weight1) = %g", weight1 );
#line 521
	assertMsg( (weight2 >= 0.0f), "(weight2) = %g", weight2 );
#line 522
	assertMsg( (weight3 >= 0.0f), "(weight3) = %g", weight3 );
#line 523
	assertMsg( (weight1 <= 1.0f), "(weight1) = %g", weight1 );
#line 524
	assertMsg( (weight2 <= 1.0f), "(weight2) = %g", weight2 );
#line 525
	assertMsg( (weight3 <= 1.0f), "(weight3) = %g", weight3 );
	VectorSet( mRandomVelocity2Weights, weight1, weight2, weight3 );
}

float Particle::GetVisibility( const vec3_t start, const vec3_t dir, float halfLen )
{
	vec3_t delta;
	vec3_t projPt;
	float dot;
	float distSq;

#line 538
	assert( mFlags & FX_BLOCKS_SIGHT );
	VectorSubtract( mRefEnt.origin, start, delta );
	dot = DotProduct( delta, dir );
	if ( I_fabs( dot - halfLen ) > halfLen )
		return 1.0f;
	VectorMA( start, dot, dir, projPt );
	distSq = Vec3DistanceSq( mRefEnt.origin, projPt );
	if ( distSq < mRefEnt.radius[0] * mRefEnt.radius[0] )
		return 1.0f - mRefEnt.materialRGBA[3] * 0.003921569f;
	return 1.0f;
}

#ifndef EFFECTSED

void Particle::AddVisibility()
{
	EffectVisInfo *vis;

	vis = &g_effectVisArray[g_effectVisArrayCount];
	g_effectVisArrayCount++;
	VectorCopy( mRefEnt.origin, vis->origin );
	vis->radiusSq = mRefEnt.radius[0] * mRefEnt.radius[0];
	vis->visibility = 1.0f - mRefEnt.materialRGBA[3] * 0.0039215689f;
}

#endif

float Particle::GetNormalizedDuration( float time, float totalTime )
{
	float duration;

#line 581
	assertMsg( (time >= 0.0f), "(time) = %g", time );
#line 582
	assertMsg( (totalTime > 0.0f), "(totalTime) = %g", totalTime );
	duration = time / totalTime;
	if ( duration > 1.0f )
		duration = 1.0f;
#line 589
	vassert( (duration >= 0.0f), "(duration) = %g", duration );
	return duration;
}

// A slow particle landing on a floor, or one stuck at its start, comes to rest.
bool FX_ShouldStopMoving( const vec3_t velocity, const vec3_t normal, float fraction )
{
	if ( normal[2] > 0.0f && Vec3LengthSq( velocity ) < 16.0f )
		return true;
	if ( fraction == 0.0f )
		return true;
	return false;
}

void Particle::StopPhysics()
{
	mFlags &= ~0x820;
	mFlags |= 0x1000000;
}

void Particle::ApplyImpact( const orientation_t *or_, float normTime, const vec3_t velocity, float traceFraction, const vec3_t traceNormal )
{
	vec3_t normal;
	vec3_t reflectVelocity;
	float dot;
	vec3_t delta;

#line 624
	assertMsg( (!(((*(int *)&this->mElasticity)&(255<<23))==(255<<23)) && this->mElasticity >= 0 && this->mElasticity <= 1.0f), "(this->mElasticity) = %g", this->mElasticity );
	if ( FX_ShouldStopMoving( velocity, traceNormal, traceFraction ) )
	{
		StopPhysics();
		return;
	}
	if ( or_ )
		OrientationDirFromWorldDir( or_, traceNormal, normal );
	else
		VectorCopy( traceNormal, normal );
	GetTotalVelocity( normTime, reflectVelocity, or_ );
#line 638
	assert( !IS_NAN((reflectVelocity)[0]) && !IS_NAN((reflectVelocity)[1]) && !IS_NAN((reflectVelocity)[2]) );
#line 639
	assertVec3( Vec3LengthSq( reflectVelocity ) < 1.0e12, reflectVelocity );
	VectorSubtract( reflectVelocity, mImpactVector, delta );
	VectorScale( reflectVelocity, mElasticity, reflectVelocity );
	VectorSubtract( reflectVelocity, delta, mImpactVector );
#line 645
	assert( !IS_NAN((normal)[0]) && !IS_NAN((normal)[1]) && !IS_NAN((normal)[2]) );
	dot = DotProduct( reflectVelocity, normal );
#line 647
	assert( !IS_NAN(dot) );
#line 648
	assertMsg( (I_fabs( dot ) < 1000000.0f), "(dot) = %g", dot );
#line 649
	assertVec3( Vec3LengthSq( normal ) < 2.0f, normal );
	VectorMA( mImpactVector, dot * -2.0f, normal, mImpactVector );
#line 652
	assert( !IS_NAN((this->mImpactVector)[0]) && !IS_NAN((this->mImpactVector)[1]) && !IS_NAN((this->mImpactVector)[2]) );
}

static bool FX_TraceHit( const trace_t *trace )
{
#line 658
	assert( trace );
	if ( trace->startsolid )
		return false;
	if ( trace->allsolid )
		return false;
	if ( trace->fraction == 1.0f )
		return false;
	return true;
}

bool Particle::UpdateOrigin( const orientation_t *or_ )
{
	trace_t trace;
	vec3_t new_origin;
	vec3_t velocity;
	vec3_t mins;
	vec3_t maxs;
	vec3_t start;
	vec3_t end;
	vec3_t endpos;
	float ftime;
	float normTime;
	float lifeTime;
	float age;

#line 688
	assert( !IS_NAN((this->mOrigin1)[0]) && !IS_NAN((this->mOrigin1)[1]) && !IS_NAN((this->mOrigin1)[2]) );
	if ( mFlags & 0x1000000 )
		return true;
	if ( !theFxHelper->mFrameTime )
		return true;
	ftime = theFxHelper->mFrameTime * 0.001f;
#line 700
	assert( !IS_NAN(ftime) );
#line 701
	assertMsg( (ftime >= 0.0f), "(ftime) = %g", ftime );
	age = GetAge() * 0.001f;
	lifeTime = GetLifeTime() * 0.001f;
	normTime = GetNormalizedDuration( age, lifeTime );
	GetTotalVelocity( normTime, velocity, or_ );
#line 709
	assert( !IS_NAN((velocity)[0]) && !IS_NAN((velocity)[1]) && !IS_NAN((velocity)[2]) );
	VectorMA( mOrigin1, ftime, velocity, new_origin );
#line 712
	assert( !IS_NAN((new_origin)[0]) && !IS_NAN((new_origin)[1]) && !IS_NAN((new_origin)[2]) );
	if ( mFlags & 0x20 )
	{
		if ( or_ )
		{
			OrientationPosToWorldPos( or_, mOrigin1, start );
			OrientationPosToWorldPos( or_, new_origin, end );
		}
		else
		{
			VectorCopy( mOrigin1, start );
			VectorCopy( new_origin, end );
		}
#line 727
		assert( !IS_NAN((start)[0]) && !IS_NAN((start)[1]) && !IS_NAN((start)[2]) );
#line 728
		assert( !IS_NAN((end)[0]) && !IS_NAN((end)[1]) && !IS_NAN((end)[2]) );
		if ( mFlags & 0x40 )
		{
			VectorCopy( mMin, mins );
			VectorCopy( mMax, maxs );
			theFxHelper->Trace( &trace, start, mins, maxs, end, -1, 1 );
		}
		else
			theFxHelper->Trace( &trace, start, vec3_origin, vec3_origin, end, -1, 1 );
#line 740
		assert( !IS_NAN(trace.fraction) );
		if ( FX_TraceHit( &trace ) )
		{
			if ( mFlags & 0x800 )
			{
				Vec3Lerp( start, end, trace.fraction, endpos );
				theFxScheduler->PlayEffect( mImpactFx, endpos, trace.normal );
			}
			if ( mFlags & 0x400 )
				return false;
#line 756
			assertMsg( (trace.fraction >= 0 && trace.fraction <= 1.0f), "(trace.fraction) = %g", trace.fraction );
			normTime = GetNormalizedDuration( ftime * trace.fraction + age, lifeTime );
			ApplyImpact( or_, normTime, velocity, trace.fraction, trace.normal );
			Vec3Lerp( mOrigin1, new_origin, trace.fraction, mOrigin1 );
#line 763
			assert( !IS_NAN((this->mOrigin1)[0]) && !IS_NAN((this->mOrigin1)[1]) && !IS_NAN((this->mOrigin1)[2]) );
			return true;
		}
	}
	VectorCopy( new_origin, mOrigin1 );
#line 771
	assert( !IS_NAN((mOrigin1)[0]) && !IS_NAN((mOrigin1)[1]) && !IS_NAN((mOrigin1)[2]) );
	return true;
}

void Particle::CalcVelocityValue( float normTime, vec3_t outVector, const orientation_t *or_ )
{
	vec3_t sampledVel;

	if ( mFlags & 0x80000 )
	{
		sampledVel[0] = FxChannelInstance_SampleTimeBlend( &velocityXChannelInstance, &velocityXRandChannelInstance, mRandomVelocityWeights[0], normTime );
		sampledVel[1] = FxChannelInstance_SampleTimeBlend( &velocityYChannelInstance, &velocityYRandChannelInstance, mRandomVelocityWeights[1], normTime );
		sampledVel[2] = FxChannelInstance_SampleTimeBlend( &velocityZChannelInstance, &velocityZRandChannelInstance, mRandomVelocityWeights[2], normTime );
	}
	else
	{
		sampledVel[0] = FxChannelInstance_GetValue1d( &velocityXChannelInstance, normTime );
		sampledVel[1] = FxChannelInstance_GetValue1d( &velocityYChannelInstance, normTime );
		sampledVel[2] = FxChannelInstance_GetValue1d( &velocityZChannelInstance, normTime );
	}
	if ( mFlags & 0x200000 )
	{
		if ( or_ )
			OrientationDirFromWorldDir( or_, sampledVel, outVector );
		else
			VectorCopy( sampledVel, outVector );
	}
	else if ( or_ )
		VectorCopy( sampledVel, outVector );
	else
		AxisTransformVector( mAxis, sampledVel[0], sampledVel[1], sampledVel[2], outVector );
}

void Particle::CalcVelocity2Value( float normTime, vec3_t outVector, const orientation_t *or_ )
{
	vec3_t sampledVel;

	if ( mFlags & 0x100000 )
	{
		sampledVel[0] = FxChannelInstance_SampleTimeBlend( &velocity2XChannelInstance, &velocity2XRandChannelInstance, mRandomVelocity2Weights[0], normTime );
		sampledVel[1] = FxChannelInstance_SampleTimeBlend( &velocity2YChannelInstance, &velocity2YRandChannelInstance, mRandomVelocity2Weights[1], normTime );
		sampledVel[2] = FxChannelInstance_SampleTimeBlend( &velocity2ZChannelInstance, &velocity2ZRandChannelInstance, mRandomVelocity2Weights[2], normTime );
	}
	else
	{
		sampledVel[0] = FxChannelInstance_GetValue1d( &velocity2XChannelInstance, normTime );
		sampledVel[1] = FxChannelInstance_GetValue1d( &velocity2YChannelInstance, normTime );
		sampledVel[2] = FxChannelInstance_GetValue1d( &velocity2ZChannelInstance, normTime );
	}
	if ( mFlags & 0x400000 )
	{
		if ( or_ )
			OrientationDirFromWorldDir( or_, sampledVel, outVector );
		else
			VectorCopy( sampledVel, outVector );
	}
	else if ( or_ )
		VectorCopy( sampledVel, outVector );
	else
		AxisTransformVector( mAxis, sampledVel[0], sampledVel[1], sampledVel[2], outVector );
}

void Particle::CalcGravityValue( float normTime, vec3_t outVector, const orientation_t *or_ )
{
	vec3_t gravityValue;

	IntegrateGravity( (int)( GetLifeTime() * normTime ), gravityValue );
	if ( or_ )
		OrientationDirFromWorldDir( or_, gravityValue, outVector );
	else
		VectorCopy( gravityValue, outVector );
}

#ifdef EFFECTSED

void Particle::CalcWindValue( vec3_t outVector, const vec3_t velocity )
{
	vec3_t relativeWind; // never used: the original has it too, without reading velocity

	VectorClear( outVector );
	if ( mFlags & 0x800000 )
		VectorScale( cg->wind, mWindWeight * 0.01f, outVector );
	VectorSubtract( cg->wind, velocity, relativeWind );
}

#endif

void Particle::IntegrateVelocity( float normDuration, vec3_t outVector )
{
	vec3_t value;

	if ( mFlags & 0x80000 )
	{
		value[0] = FxChannelInstance_IntegrateBlend( &velocityXChannelInstance, &velocityXRandChannelInstance, mRandomVelocityWeights[0], normDuration );
		value[1] = FxChannelInstance_IntegrateBlend( &velocityYChannelInstance, &velocityYRandChannelInstance, mRandomVelocityWeights[1], normDuration );
		value[2] = FxChannelInstance_IntegrateBlend( &velocityZChannelInstance, &velocityZRandChannelInstance, mRandomVelocityWeights[2], normDuration );
	}
	else
	{
		value[0] = FxChannelInstance_Integrate( &velocityXChannelInstance, normDuration );
		value[1] = FxChannelInstance_Integrate( &velocityYChannelInstance, normDuration );
		value[2] = FxChannelInstance_Integrate( &velocityZChannelInstance, normDuration );
	}
	if ( mFlags & 0x200000 )
		VectorCopy( value, outVector );
	else
		AxisTransformVector( mAxis, value[0], value[1], value[2], outVector );
	VectorScale( outVector, GetLifeTime() * 0.001f, outVector );
}

void Particle::IntegrateVelocity2( float normDuration, vec3_t outVector )
{
	vec3_t value;

	if ( mFlags & 0x80000 )
	{
		value[0] = FxChannelInstance_IntegrateBlend( &velocity2XChannelInstance, &velocity2XRandChannelInstance, mRandomVelocity2Weights[0], normDuration );
		value[1] = FxChannelInstance_IntegrateBlend( &velocity2YChannelInstance, &velocity2YRandChannelInstance, mRandomVelocity2Weights[1], normDuration );
		value[2] = FxChannelInstance_IntegrateBlend( &velocity2ZChannelInstance, &velocity2ZRandChannelInstance, mRandomVelocity2Weights[2], normDuration );
	}
	else
	{
		value[0] = FxChannelInstance_Integrate( &velocity2XChannelInstance, normDuration );
		value[1] = FxChannelInstance_Integrate( &velocity2YChannelInstance, normDuration );
		value[2] = FxChannelInstance_Integrate( &velocity2ZChannelInstance, normDuration );
	}
	if ( mFlags & 0x400000 )
		VectorCopy( value, outVector );
	else
		AxisTransformVector( mAxis, value[0], value[1], value[2], outVector );
	VectorScale( outVector, GetLifeTime() * 0.001f, outVector );
}

void Particle::IntegrateGravity( int duration, vec3_t outVector )
{
#line 930
	assertMsg( (duration >= 0), "(duration) = %i", duration );
	outVector[0] = 0.0f;
	outVector[1] = 0.0f;
	outVector[2] = mGravity * duration * 0.001f;
}

void Particle::IntegrateTotalVelocity( int duration, vec3_t outVector )
{
	int lifeTime;
	float normDuration;
	vec3_t velocitySum;
	vec3_t velocity2Sum;
	vec3_t gravity;

#line 946
	assertMsg( (duration > 0), "(duration) = %i", duration );
	lifeTime = GetLifeTime();
#line 949
	assertMsg( (lifeTime > 0), "(lifeTime) = %i", lifeTime );
#ifdef EFFECTSED
	if ( duration >= lifeTime )
	{
		normDuration = 1.0f;
	}
	else
	{
		normDuration = (float)duration / lifeTime;
#line 952
		vassert( (normDuration > 0.0f), "(normDuration) = %g", normDuration );
	}
#else
	normDuration = !( duration < lifeTime ) ? 1.0f : (float)duration / lifeTime;
#endif
	IntegrateVelocity( normDuration, velocitySum );
	IntegrateVelocity2( normDuration, velocity2Sum );
	IntegrateGravity( duration, gravity );
	VectorScale( gravity, duration * 0.001f, gravity );
	VectorAdd( velocitySum, velocity2Sum, outVector );
	VectorAdd( outVector, gravity, outVector );
}

void Particle::GetTotalVelocityAtTime0( vec3_t outVector )
{
	const orientation_t *or_;

	if ( mBolt.IsValid() )
	{
		or_ = mBolt.Get()->GetOrientation();
		if ( !or_ )
		{
			VectorClear( outVector );
			return;
		}
	}
	else
		or_ = 0;
	GetTotalVelocity( 0.0f, outVector, or_ );
}

void Particle::GetTotalVelocity( float normTime, vec3_t outVector, const orientation_t *or_ )
{
	vec3_t velocityValue;
	vec3_t velocity2Value;
	vec3_t gravityValue;
#ifdef EFFECTSED
	vec3_t wind;
#endif

#line 993
	assertMsg( (normTime >= 0), "(normTime) = %g", normTime );
#line 994
	assertMsg( (normTime <= 1), "(normTime) = %g", normTime );
	CalcVelocityValue( normTime, velocityValue, or_ );
	CalcVelocity2Value( normTime, velocity2Value, or_ );
	CalcGravityValue( normTime, gravityValue, or_ );
#ifdef EFFECTSED
	CalcWindValue( wind, velocityValue );
#endif
	VectorAdd( velocityValue, velocity2Value, outVector );
	VectorAdd( outVector, gravityValue, outVector );
#ifdef EFFECTSED
	VectorAdd( outVector, wind, outVector );
#endif
	VectorAdd( outVector, mImpactVector, outVector );
}

void Particle::UpdateSize()
{
	if ( mFlags & 0x8000 )
		mRefEnt.radius[0] = FxChannelInstance_SampleTimeBlend( &sizeChannelInstance, &sizeRandChannelInstance, mRandomSizeWeight, mFrameNormTime );
	else
		mRefEnt.radius[0] = FxChannelInstance_GetValue1d( &sizeChannelInstance, mFrameNormTime );
}

void Particle::UpdateSize2()
{
	if ( mNonUniformScale )
	{
		if ( mFlags & 0x10000 )
			mRefEnt.radius[1] = FxChannelInstance_SampleTimeBlend( &size2ChannelInstance, &size2RandChannelInstance, mRandomSize2Weight, mFrameNormTime );
		else
			mRefEnt.radius[1] = FxChannelInstance_GetValue1d( &size2ChannelInstance, mFrameNormTime );
	}
	else
	{
		mRefEnt.radius[1] = mRefEnt.radius[0];
	}
}

void Particle::UpdateRGB()
{
	vec3_t rgbVal;

	if ( mFlags & 0x2000 )
		FxChannelInstance_Blend3d( &colorChannelInstance, &colorRandChannelInstance, mRandomColorsWeight, rgbVal, mFrameNormTime );
	else
		FxChannelInstance_GetValue3d( &colorChannelInstance, rgbVal, mFrameNormTime );
	FX_ColorToBytes( rgbVal, mRefEnt.materialRGBA );
}

void Particle::UpdateAlpha()
{
	float alphaVal;

	if ( mFlags & 0x4000 )
		alphaVal = FxChannelInstance_SampleTimeBlend( &alphaChannelInstance, &alphaRandChannelInstance, mRandomAlphaWeight, mFrameNormTime );
	else
		alphaVal = FxChannelInstance_GetValue1d( &alphaChannelInstance, mFrameNormTime );
	alphaVal = I_fclamp( alphaVal, 0.0f, 1.0f );
	if ( mFlags & 0x80 )
		mRefEnt.materialRGBA[3] = (unsigned char)( alphaVal * 255.0f );
	else
	{
		mRefEnt.materialRGBA[0] = (unsigned char)( mRefEnt.materialRGBA[0] * alphaVal );
		mRefEnt.materialRGBA[1] = (unsigned char)( mRefEnt.materialRGBA[1] * alphaVal );
		mRefEnt.materialRGBA[2] = (unsigned char)( mRefEnt.materialRGBA[2] * alphaVal );
		mRefEnt.materialRGBA[3] = 255;
	}
}

void Particle::UpdateRotation()
{
	float delta;

	if ( mFlags & 0x40000 )
		delta = FxChannelInstance_SampleTimeBlend( &rotationDeltaChannelInstance, &rotationDeltaRandChannelInstance, mRandomRotationDeltaWeight, mFrameNormTime );
	else
		delta = FxChannelInstance_GetValue1d( &rotationDeltaChannelInstance, mFrameNormTime );
	mRefEnt.rotation += theFxHelper->mFrameTime * 0.01f * delta;
}

void Particle::UpdateSubimage()
{
	int subimageCount;

#line 1098
	assertMsg( (mFrameNormTime >= 0), "(mFrameNormTime) = %g", mFrameNormTime );
#line 1099
	assertMsg( (mFrameNormTime <= 1.0f), "(mFrameNormTime) = %g", mFrameNormTime );
#ifdef EFFECTSED
	if ( !mRefEnt.customMaterial )
		return;
#endif
	subimageCount = theFxHelper->GetMaterialSubimageCount( mRefEnt.customMaterial );
	if ( subimageCount == 1 )
	{
		mRefEnt.materialSubimageIndex = 0;
		return;
	}
	mRefEnt.materialSubimageIndex = mStartFrame + (int)( ( theFxHelper->mTime - mTimeStart ) * mPlayRate );
	if ( mLoopMode == 0 )
	{
		if ( mRefEnt.materialSubimageIndex >= subimageCount )
			mRefEnt.materialSubimageIndex %= subimageCount;
	}
	else if ( mLoopMode == 1 )
	{
		if ( mLoopTimes > 0 )
		{
			if ( mRefEnt.materialSubimageIndex >= subimageCount )
			{
				if ( mRefEnt.materialSubimageIndex >= ( mLoopTimes + 1 ) * subimageCount )
				{
					mLoopTimes = 0;
					mRefEnt.materialSubimageIndex = subimageCount - 1;
				}
				else
					mRefEnt.materialSubimageIndex %= subimageCount;
			}
		}
		else if ( mRefEnt.materialSubimageIndex >= subimageCount )
			mRefEnt.materialSubimageIndex = subimageCount - 1;
	}
	else
	{
#line 1146
		assertFailMsg( 1, "Unhandled loop mode case in Particle::UpdateSubimage()" );
	}
#line 1149
	iassert( mRefEnt.materialSubimageIndex < subimageCount );
}

#ifndef EFFECTSED

unsigned char Particle::TypeID()
{
	return 1;
}

void Particle::Archive( FxArchive *arch )
{
	Effect::Archive( arch );
	arch->ArchiveVec3( mImpactVector );
	arch->ArchiveVec3( mAxis[0] );
	arch->ArchiveVec3( mAxis[1] );
	arch->ArchiveVec3( mAxis[2] );
	arch->ArchiveFloat( &mElasticity );
	arch->ArchiveByte( (unsigned char *)&mNonUniformScale );
	arch->ArchiveChannelInstance( &colorChannelInstance );
	arch->ArchiveChannelInstance( &colorRandChannelInstance );
	arch->ArchiveChannelInstance( &alphaChannelInstance );
	arch->ArchiveChannelInstance( &alphaRandChannelInstance );
	arch->ArchiveChannelInstance( &sizeChannelInstance );
	arch->ArchiveChannelInstance( &sizeRandChannelInstance );
	arch->ArchiveChannelInstance( &size2ChannelInstance );
	arch->ArchiveChannelInstance( &size2RandChannelInstance );
	arch->ArchiveChannelInstance( &rotationDeltaChannelInstance );
	arch->ArchiveChannelInstance( &rotationDeltaRandChannelInstance );
	arch->ArchiveChannelInstance( &velocityXChannelInstance );
	arch->ArchiveChannelInstance( &velocityYChannelInstance );
	arch->ArchiveChannelInstance( &velocityZChannelInstance );
	arch->ArchiveChannelInstance( &velocityXRandChannelInstance );
	arch->ArchiveChannelInstance( &velocityYRandChannelInstance );
	arch->ArchiveChannelInstance( &velocityZRandChannelInstance );
	arch->ArchiveChannelInstance( &velocity2XChannelInstance );
	arch->ArchiveChannelInstance( &velocity2YChannelInstance );
	arch->ArchiveChannelInstance( &velocity2ZChannelInstance );
	arch->ArchiveChannelInstance( &velocity2XRandChannelInstance );
	arch->ArchiveChannelInstance( &velocity2YRandChannelInstance );
	arch->ArchiveChannelInstance( &velocity2ZRandChannelInstance );
	arch->ArchiveInt( &mStartFrame );
	arch->ArchiveFloat( &mPlayRate );
	arch->ArchiveInt( &mLoopMode );
	arch->ArchiveInt( &mLoopTimes );
	arch->ArchiveFloat( &mRandomColorsWeight );
	arch->ArchiveFloat( &mRandomAlphaWeight );
	arch->ArchiveFloat( &mRandomSizeWeight );
	arch->ArchiveFloat( &mRandomSize2Weight );
	arch->ArchiveFloat( &mRandomRotationDeltaWeight );
	arch->ArchiveVec3( mRandomVelocityWeights );
	arch->ArchiveVec3( mRandomVelocity2Weights );
}

void Particle::FixupArchiveLoad( const PrimitiveTemplate *primTemplate )
{
	Effect::FixupArchiveLoad( primTemplate );
	colorChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_COLOR].curve;
	colorRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_COLOR_RAND].curve;
	alphaChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_ALPHA].curve;
	alphaRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_ALPHA_RAND].curve;
	sizeChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_SIZE].curve;
	sizeRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_SIZE_RAND].curve;
	size2ChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_SIZE2].curve;
	size2RandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_SIZE2_RAND].curve;
	rotationDeltaChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_ROTATION_DELTA].curve;
	rotationDeltaRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_ROTATION_DELTA_RAND].curve;
	velocityXChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY_X].curve;
	velocityYChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY_Y].curve;
	velocityZChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY_Z].curve;
	velocityXRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY_X_RAND].curve;
	velocityYRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY_Y_RAND].curve;
	velocityZRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY_Z_RAND].curve;
	velocity2XChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY2_X].curve;
	velocity2YChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY2_Y].curve;
	velocity2ZChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY2_Z].curve;
	velocity2XRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY2_X_RAND].curve;
	velocity2YRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY2_Y_RAND].curve;
	velocity2ZRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_VELOCITY2_Z_RAND].curve;
}

#endif

OrientedParticle::OrientedParticle()
{
}

OrientedParticle::~OrientedParticle()
{
}

bool OrientedParticle::Cull()
{
	return theFxHelper->CullSphere( mRefEnt.origin, mRefEnt.radius[0], GetCullPlaneCount() );
}

void OrientedParticle::Draw()
{
	FX_AddFxToScene( this, 7 );
}

bool OrientedParticle::Update()
{
	const orientation_t *or_;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	if ( !UpdateOrigin( or_ ) )
		return false;
	UpdateSize();
	UpdateSize2();
	UpdateRGB();
	UpdateAlpha();
	UpdateRotation();
	UpdateSubimage();
	if ( or_ )
	{
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
		OrientationDirToWorldDir( or_, mNormal, mRefEnt.axis[0] );
	}
	else
	{
		VectorCopy( mOrigin1, mRefEnt.origin );
		VectorCopy( mNormal, mRefEnt.axis[0] );
	}
	return true;
}

#ifndef EFFECTSED

unsigned char OrientedParticle::TypeID()
{
	return 7;
}

void OrientedParticle::Archive( FxArchive *arch )
{
	Particle::Archive( arch );
	arch->ArchiveVec3( mNormal );
}

#endif

Cloud::Cloud()
{
	GenerateRandomTumbleAxis();
}

Cloud::~Cloud()
{
}

void Cloud::Die()
{
}

bool Cloud::Cull()
{
#ifdef EFFECTSED
	int planeCount;

	planeCount = theFxHelper->mCamera.numPlanes;
	if ( mFlags & 0x2000000 )
		planeCount = I_min( 5, planeCount );
	return theFxHelper->CullSphere( mRefEnt.origin, mRefEnt.scale + I_fmax( mRefEnt.radius[0], mRefEnt.radius[1] ), planeCount );
#else
	return theFxHelper->CullSphere( mRefEnt.origin, mRefEnt.scale + I_fmax( mRefEnt.radius[0], mRefEnt.radius[1] ), GetCullPlaneCount() );
#endif
}

void Cloud::GenerateRandomTumbleAxis()
{
	float lengthSq;
	int attempt;
	int i;

	for ( attempt = 0; attempt != 4; attempt++ )
	{
		for ( i = 0; i != 3; i++ )
			tumbleAxis[i] = flrand( -1.0f, 1.0f );
		lengthSq = Vec3LengthSq( tumbleAxis );
		if ( lengthSq >= 0.01f && lengthSq <= 1.0f )
		{
			Vec3Normalize( tumbleAxis );
			return;
		}
	}
	tumbleAxis[0] = 1.0f;
	tumbleAxis[1] = 0.0f;
	tumbleAxis[2] = 0.0f;
}

void Cloud::Draw()
{
	FX_AddFxToScene( this, 6 );
}

void Cloud::CreateChannelInstances( const PrimitiveTemplate *primTemp )
{
#line 1393
	assert( primTemp );
	Particle::CreateChannelInstances( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_LENGTH], &lengthChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_LENGTH_RAND], &lengthRandChannelInstance );
}

void Cloud::UpdateLength()
{
	if ( !useLength )
		return;
	{
		if ( mFlags & 0x20000 )
			length = FxChannelInstance_SampleTimeBlend( &lengthChannelInstance, &lengthRandChannelInstance, randomLengthWeight, mFrameNormTime );
		else
			length = FxChannelInstance_GetValue1d( &lengthChannelInstance, mFrameNormTime );
	}
}

bool Cloud::Update()
{
	const orientation_t *or_;
	vec4_t quat;
	vec3_t oldOrigin;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	VectorCopy( mOrigin1, oldOrigin );
#line 1429
	assert( !IS_NAN((oldOrigin)[0]) && !IS_NAN((oldOrigin)[1]) && !IS_NAN((oldOrigin)[2]) );
	if ( !UpdateOrigin( or_ ) )
		return false;
	UpdateSize();
	UpdateSize2();
	UpdateLength();
	UpdateRGB();
	UpdateAlpha();
	UpdateRotation();
	AngleAxisToQuat( mRefEnt.rotation, tumbleAxis, quat );
	QuatToAxis( quat, mRefEnt.axis );
	mRefEnt.scale = mRefEnt.radius[0];
	mRefEnt.radius[0] = mRefEnt.radius[1];
	mRefEnt.radius[1] = useLength ? length : mRefEnt.radius[0];
	if ( or_ )
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
	else
		VectorCopy( mOrigin1, mRefEnt.origin );
	VectorCopy( oldOrigin, mRefEnt.endpos );
	return true;
}

#ifndef EFFECTSED

unsigned char Cloud::TypeID()
{
	return 12;
}

void Cloud::Archive( FxArchive *arch )
{
	Particle::Archive( arch );
	arch->ArchiveVec3( tumbleAxis );
	arch->ArchiveChannelInstance( &lengthChannelInstance );
	arch->ArchiveChannelInstance( &lengthRandChannelInstance );
	arch->ArchiveFloat( &randomLengthWeight );
	arch->ArchiveByte( (unsigned char *)&useLength );
}

void Cloud::FixupArchiveLoad( const PrimitiveTemplate *primTemplate )
{
	Particle::FixupArchiveLoad( primTemplate );
	lengthChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_LENGTH].curve;
	lengthRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_LENGTH_RAND].curve;
}

#endif

Line::Line()
{
}

Line::~Line()
{
}

void Line::Die()
{
}

bool Line::Cull()
{
	return theFxHelper->CullCylinder( mRefEnt.origin, mRefEnt.endpos, mRefEnt.radius[0], mRefEnt.radius[0], GetCullPlaneCount() );
}

void Line::Draw()
{
	FX_AddFxToScene( this, 8 );
}

bool Line::Update()
{
	const orientation_t *or_;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	if ( or_ )
	{
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
		OrientationPosToWorldPos( or_, mOrigin2, mRefEnt.endpos );
	}
	else
	{
		VectorCopy( mOrigin1, mRefEnt.origin );
		VectorCopy( mOrigin2, mRefEnt.endpos );
	}
	UpdateSize();
	UpdateRGB();
	UpdateAlpha();
	return true;
}

#ifndef EFFECTSED

unsigned char Line::TypeID()
{
	return 2;
}

void Line::Archive( FxArchive *arch )
{
	Particle::Archive( arch );
	arch->ArchiveVec3( mOrigin2 );
}

#endif

Tail::Tail()
{
}

Tail::~Tail()
{
}

void Tail::InitEndPoint()
{
	UpdateLength();
	CalcNewEndpoint( 0 );
}

bool Tail::Cull()
{
	return theFxHelper->CullCylinder( mRefEnt.origin, mRefEnt.endpos, mRefEnt.radius[0], mRefEnt.radius[0], GetCullPlaneCount() );
}

void Tail::CreateChannelInstances( const PrimitiveTemplate *primTemp )
{
#line 1600
	assert( primTemp );
	Particle::CreateChannelInstances( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_LENGTH], &lengthChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_LENGTH_RAND], &lengthRandChannelInstance );
}

void Tail::Draw()
{
	FX_AddFxToScene( this, 8 );
}

bool Tail::Update()
{
	const orientation_t *or_;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	VectorCopy( mOrigin1, mOldOrigin );
#line 1628
	assert( !IS_NAN((mOldOrigin)[0]) && !IS_NAN((mOldOrigin)[1]) && !IS_NAN((mOldOrigin)[2]) );
	if ( !UpdateOrigin( or_ ) )
		return false;
	if ( or_ )
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
	else
		VectorCopy( mOrigin1, mRefEnt.origin );
	UpdateSize();
	UpdateLength();
	UpdateRGB();
	UpdateAlpha();
	UpdateSubimage();
	CalcNewEndpoint( or_ );
	return true;
}

void Tail::UpdateLength()
{
	if ( mFlags & 0x20000 )
		length = FxChannelInstance_SampleTimeBlend( &lengthChannelInstance, &lengthRandChannelInstance, randomLengthWeight, mFrameNormTime );
	else
		length = FxChannelInstance_GetValue1d( &lengthChannelInstance, mFrameNormTime );
}

void Tail::CalcNewEndpoint( const orientation_t *or_ )
{
	float len;
	vec3_t direction;

	VectorSubtract( mOldOrigin, mOrigin1, direction );
	len = Vec3Length( direction );
	if ( len > 0.0f )
	{
		VectorScale( direction, 1.0f / len, direction );
		if ( or_ )
		{
			VectorMA( mOrigin1, length, direction, direction );
			OrientationPosToWorldPos( or_, direction, mRefEnt.endpos );
		}
		else
			VectorMA( mOrigin1, length, direction, mRefEnt.endpos );
	}
}

#ifndef EFFECTSED

unsigned char Tail::TypeID()
{
	return 3;
}

void Tail::Archive( FxArchive *arch )
{
	Particle::Archive( arch );
	arch->ArchiveVec3( mOldOrigin );
	arch->ArchiveChannelInstance( &lengthChannelInstance );
	arch->ArchiveChannelInstance( &lengthRandChannelInstance );
	arch->ArchiveFloat( &randomLengthWeight );
}

void Tail::FixupArchiveLoad( const PrimitiveTemplate *primTemplate )
{
	Particle::FixupArchiveLoad( primTemplate );
	lengthChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_LENGTH].curve;
	lengthRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_LENGTH_RAND].curve;
}

#endif

Cylinder::Cylinder()
{
}

Cylinder::~Cylinder()
{
}

bool Cylinder::Cull()
{
	return theFxHelper->CullCylinder( mRefEnt.origin, mRefEnt.endpos, mRefEnt.radius[1], mRefEnt.radius[0], GetCullPlaneCount() );
}

void Cylinder::Draw()
{
	FX_AddFxToScene( this, 9 );
}

bool Cylinder::Update()
{
	const orientation_t *or_;
	vec3_t end;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	UpdateSize();
	UpdateSize2();
	UpdateLength();
	UpdateRGB();
	UpdateAlpha();
	if ( or_ )
	{
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
		VectorMA( mOrigin1, length, mRefEnt.axis[0], end );
		OrientationPosToWorldPos( or_, end, mRefEnt.endpos );
	}
	else
	{
		VectorCopy( mOrigin1, mRefEnt.origin );
		VectorMA( mOrigin1, length, mRefEnt.axis[0], mRefEnt.endpos );
	}
	return true;
}

#ifndef EFFECTSED

unsigned char Cylinder::TypeID()
{
	return 4;
}

void Cylinder::Archive( FxArchive *arch )
{
	Tail::Archive( arch );
}

#endif

Emitter::Emitter()
{
}

Emitter::~Emitter()
{
}

bool Emitter::Cull()
{
	return false;
}

void Emitter::Draw()
{
	if ( mFlags & 0x10 )
	{
#line 1821
		assert( mModel );
		if ( mRefEnt.scale != 0.0f )
			FX_AddFxToScene( this, 1 );
	}
}

bool Emitter::Update()
{
	const orientation_t *or_;
	vec3_t prevOrigin;
	vec3_t bindVelocity;
	vec3_t localAxis[3];
	int i;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
#line 1844
	assert( !IS_NAN((mOrigin1)[0]) && !IS_NAN((mOrigin1)[1]) && !IS_NAN((mOrigin1)[2]) );
	VectorCopy( mOrigin1, prevOrigin );
	if ( !UpdateOrigin( or_ ) )
		return false;
	if ( VectorCompare( prevOrigin, mOrigin1 ) )
		VectorScale( mAngleDelta, 0.7f, mAngleDelta );
	UpdateAngles();
	UpdateSize();
	if ( or_ )
		VectorClear( bindVelocity );
	if ( mFlags & 0x10 )
	{
#line 1867
		assert( mModel );
		if ( or_ )
		{
			OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
			for ( i = 0; i <= 2; i++ )
			{
				VectorCopy( mRefEnt.axis[i], localAxis[i] );
				OrientationDirToWorldDir( or_, localAxis[i], mRefEnt.axis[i] );
			}
			mRefEnt.scale = mRefEnt.radius[0];
			if ( mOldTime < theFxHelper->mTime )
			{
#line 1882
				assert( !IS_NAN((or->origin)[0]) && !IS_NAN((or->origin)[1]) && !IS_NAN((or->origin)[2]) );
#line 1883
				assert( !IS_NAN((mOldBindOrg)[0]) && !IS_NAN((mOldBindOrg)[1]) && !IS_NAN((mOldBindOrg)[2]) );
				VectorSubtract( or_->origin, mOldBindOrg, bindVelocity );
#line 1887
				assert( !IS_NAN((bindVelocity)[0]) && !IS_NAN((bindVelocity)[1]) && !IS_NAN((bindVelocity)[2]) );
				VectorScale( bindVelocity, ( theFxHelper->mTime - mOldTime ) * 0.001f, bindVelocity );
#line 1891
				assert( !IS_NAN((bindVelocity)[0]) && !IS_NAN((bindVelocity)[1]) && !IS_NAN((bindVelocity)[2]) );
			}
		}
		else
		{
			VectorCopy( mOrigin1, mRefEnt.origin );
			mRefEnt.scale = mRefEnt.radius[0];
		}
	}
	UpdateEmitFx( bindVelocity, or_ );
	return true;
}

// Spawns the emitted effect at even spacing along the path travelled this frame.
void Emitter::UpdateEmitFx( const vec3_t bindVelocity, const orientation_t *or_ )
{
	vec3_t newEffectAxis[3];
	vec3_t org;
	vec3_t oldorg;
	vec3_t v;
	vec3_t velocity;
	float ftime;
	float step2;
	int i;
	int t;
	int dif;
	float ftimeTotal;
	float age;
	float lifeTime;
	float normTime;
	float len;
	vec3_t worldorg;
	float VV;
	float dt; // original name unknown
	float t2;
	float denom;
	float numer;
	int dF;

	if ( !( mFlags & 0x100 ) )
		return;
	if ( !theFxHelper->mFrameTime )
		return;
	step2 = mStep * mStep;
	dif = 0;
	ftimeTotal = 0.0f;
	t = mOldTime;
	age = GetAge() * 0.001f;
	lifeTime = GetLifeTime() * 0.001f;
#line 1942
	assertMsg( (age >= 0.0f), "(age) = %g", age );
#line 1943
	assertMsg( (lifeTime >= 0.0f), "(lifeTime) = %g", lifeTime );
	while ( t < theFxHelper->mTime )
	{
		dif += 12;
		ftime = dif * 0.001f;
#line 1952
		assert( !IS_NAN((mOldOrigin)[0]) && !IS_NAN((mOldOrigin)[1]) && !IS_NAN((mOldOrigin)[2]) );
#line 1953
		assert( !IS_NAN((mOldBindOrg)[0]) && !IS_NAN((mOldBindOrg)[1]) && !IS_NAN((mOldBindOrg)[2]) );
		VectorAdd( mOldOrigin, mOldBindOrg, oldorg );
#line 1958
		assert( !IS_NAN(ftime) );
#line 1959
		assert( !IS_NAN((mOldVelocity)[0]) && !IS_NAN((mOldVelocity)[1]) && !IS_NAN((mOldVelocity)[2]) );
		normTime = GetNormalizedDuration( age + ftimeTotal, lifeTime );
		GetTotalVelocity( normTime, velocity, or_ );
		VectorMA( mOldOrigin, ftime, velocity, org );
#line 1966
		assert( !IS_NAN((org)[0]) && !IS_NAN((org)[1]) && !IS_NAN((org)[2]) );
		if ( or_ )
		{
#line 1970
			assert( !IS_NAN((bindVelocity)[0]) && !IS_NAN((bindVelocity)[1]) && !IS_NAN((bindVelocity)[2]) );
			for ( i = 0; i <= 2; i++ )
				org[i] += ftime * bindVelocity[i];
#line 1975
			assert( !IS_NAN((org)[0]) && !IS_NAN((org)[1]) && !IS_NAN((org)[2]) );
		}
		if ( step2 > Vec3DistanceSq( org, oldorg ) )
		{
			t += 12;
			continue;
		}
		if ( or_ )
		{
			OrientationPosToWorldPos( or_, org, worldorg );
			theFxScheduler->PlayEffect( mEmitterFx, worldorg, 0, &mBolt.Get()->mBolt );
		}
		else
		{
			len = Vec3Length( velocity );
			if ( len > 0.0f )
			{
				VectorScale( velocity, 1.0f / len, newEffectAxis[0] );
				MakeNormalVectors( newEffectAxis[0], newEffectAxis[1], newEffectAxis[2] );
			}
			else
			{
				VectorCopy( mRefEnt.axis[0], newEffectAxis[0] );
				VectorCopy( mRefEnt.axis[1], newEffectAxis[1] );
				VectorCopy( mRefEnt.axis[2], newEffectAxis[2] );
			}
#line 2007
			assertVec3( Vec3IsNormalized( newEffectAxis[0] ), newEffectAxis[0] );
#line 2008
			assertVec3( Vec3IsNormalized( newEffectAxis[1] ), newEffectAxis[1] );
#line 2009
			assertVec3( Vec3IsNormalized( newEffectAxis[2] ), newEffectAxis[2] );
			theFxScheduler->PlayEffect( mEmitterFx, org, newEffectAxis, 0 );
		}
		VV = DotProduct( velocity, velocity );
		dt = dif * 0.001f;
		t2 = dt * dt;
		denom = 2.0f * VV * dt;
		if ( denom != 0.0f )
		{
			numer = VV * t2 - step2;
			dF = I_fround( numer / denom * 1000.0f );
			dif -= dF;
			if ( dif < t - mOldTime )
				dif = t - mOldTime;
#line 2032
			assertMsg( (dif >= 0.0f), "(dif) = %g", dif );
			ftime = dif * 0.001f;
			normTime = GetNormalizedDuration( age + ftimeTotal + ftime, lifeTime );
			GetTotalVelocity( normTime, velocity, or_ );
			VectorMA( mOldOrigin, ftime, velocity, org );
#line 2040
			assert( !IS_NAN((org)[0]) && !IS_NAN((org)[1]) && !IS_NAN((org)[2]) );
		}
#line 2044
		assert( !IS_NAN((mOldVelocity)[0]) && !IS_NAN((mOldVelocity)[1]) && !IS_NAN((mOldVelocity)[2]) );
#line 2045
		assert( !IS_NAN(dif) );
		normTime = GetNormalizedDuration( age + ftimeTotal + ftime, lifeTime );
		GetTotalVelocity( normTime, v, or_ );
#line 2050
		assert( !IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]) );
		VectorCopy( org, mOldOrigin );
#line 2054
		assert( !IS_NAN(dif) );
#line 2055
		assert( !IS_NAN((mOldOrigin)[0]) && !IS_NAN((mOldOrigin)[1]) && !IS_NAN((mOldOrigin)[2]) );
		VectorCopy( v, mOldVelocity );
#line 2059
		assert( !IS_NAN((mOldBindOrg)[0]) && !IS_NAN((mOldBindOrg)[1]) && !IS_NAN((mOldBindOrg)[2]) );
		if ( or_ )
		{
#line 2063
			assert( !IS_NAN((bindVelocity)[0]) && !IS_NAN((bindVelocity)[1]) && !IS_NAN((bindVelocity)[2]) );
			VectorMA( mOldBindOrg, dif * 0.001f, bindVelocity, mOldBindOrg );
#line 2066
			assert( !IS_NAN((mOldBindOrg)[0]) && !IS_NAN((mOldBindOrg)[1]) && !IS_NAN((mOldBindOrg)[2]) );
		}
		mOldTime += dif;
		ftimeTotal += ftime;
		dif = 0;
		t = mOldTime;
		PickStep();
		step2 = mStep * mStep;
	}
}

void Emitter::UpdateAngles()
{
	VectorMA( mAngles, theFxHelper->mFrameTime * 0.01f, mAngleDelta, mAngles );
	AnglesToAxis( mAngles, mRefEnt.axis );
}

#ifndef EFFECTSED

unsigned char Emitter::TypeID()
{
	return 5;
}

void Emitter::Archive( FxArchive *arch )
{
	Particle::Archive( arch );
	arch->ArchiveVec3( mOldOrigin );
	arch->ArchiveVec3( mOldVelocity );
	arch->ArchiveVec3( mOldBindOrg );
	arch->ArchiveInt( &mOldTime );
	arch->ArchiveFloat( &mStep );
	arch->ArchiveVec3( mAngles );
	arch->ArchiveVec3( mAngleDelta );
	arch->ArchiveEffect( &mEmitterFx );
	arch->ArchiveFloat( &mDensity );
	arch->ArchiveFloat( &mVariance );
	if ( !mModel )
		mFlags &= ~0x10;
}

#endif

Light::Light()
{
}

Light::~Light()
{
}

void Light::CreateChannelInstances( const PrimitiveTemplate *primTemp )
{
#line 2139
	assert( primTemp );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_COLOR], &colorChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_COLOR_RAND], &colorRandChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE], &sizeChannelInstance );
	FxChannelInstance_Create( &primTemp->mFxChannels[FXCHAN_SIZE_RAND], &sizeRandChannelInstance );
}

bool Light::Cull()
{
	return theFxHelper->CullSphere( mRefEnt.origin, mRefEnt.radius[0], GetCullPlaneCount() );
}

void Light::Draw()
{
	theFxHelper->AddLightToScene( mRefEnt.origin, mRefEnt.radius[0], mRefEnt.dlightColor[0], mRefEnt.dlightColor[1], mRefEnt.dlightColor[2] );
}

bool Light::Update()
{
	const orientation_t *or_;

	or_ = 0;
	if ( !Effect::Update() )
		return false;
	if ( !GetBoltOrientation( &or_ ) )
		return false;
	UpdateSize();
	UpdateRGB();
	if ( or_ )
		OrientationPosToWorldPos( or_, mOrigin1, mRefEnt.origin );
	else
		VectorCopy( mOrigin1, mRefEnt.origin );
	return true;
}

void Light::UpdateSize()
{
	if ( mFlags & 0x8000 )
		mRefEnt.radius[0] = FxChannelInstance_SampleTimeBlend( &sizeChannelInstance, &sizeRandChannelInstance, mRandomSizeWeight, mFrameNormTime );
	else
		mRefEnt.radius[0] = FxChannelInstance_GetValue1d( &sizeChannelInstance, mFrameNormTime );
}

void Light::UpdateRGB()
{
	if ( mFlags & 0x2000 )
		FxChannelInstance_Blend3d( &colorChannelInstance, &colorRandChannelInstance, mRandomColorsWeight, mRefEnt.dlightColor, mFrameNormTime );
	else
		FxChannelInstance_GetValue3d( &colorChannelInstance, mRefEnt.dlightColor, mFrameNormTime );
}

#ifndef EFFECTSED

unsigned char Light::TypeID()
{
	return 9;
}

void Light::Archive( FxArchive *arch )
{
	Effect::Archive( arch );
	arch->ArchiveChannelInstance( &colorChannelInstance );
	arch->ArchiveChannelInstance( &colorRandChannelInstance );
	arch->ArchiveChannelInstance( &sizeChannelInstance );
	arch->ArchiveChannelInstance( &sizeRandChannelInstance );
	arch->ArchiveFloat( &mRandomColorsWeight );
	arch->ArchiveFloat( &mRandomSizeWeight );
}

void Light::FixupArchiveLoad( const PrimitiveTemplate *primTemplate )
{
	Effect::FixupArchiveLoad( primTemplate );
	colorChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_COLOR].curve;
	colorRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_COLOR_RAND].curve;
	sizeChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_SIZE].curve;
	sizeRandChannelInstance.curveIterator.master = primTemplate->mFxChannels[FXCHAN_SIZE_RAND].curve;
}

#endif

bool Flash::Update()
{
	if ( !Effect::Update() )
		return false;
	UpdateRGB();
	return true;
}

// Fades the flash by distance from the camera and by how far off-axis it is.
void Flash::Init()
{
	vec3_t dif;
	float mod = 1.0f;
	float dis;

	VectorSubtract( mOrigin1, theFxHelper->mCamera.vieworg, dif );
	dis = Vec3Normalize( dif );
	mod = DotProduct( dif, theFxHelper->mCamera.frustum[0] );
	if ( dis > 600.0f || ( mod < 0.5f && dis > 100.0f ) )
		mod = 0.0f;
	else if ( mod < 0.5f && dis <= 100.0f )
		mod += 1.1f;
	mod = ( 1.0f - dis * dis / 360000.0f ) * mod;
	colorChannelInstance.scale *= mod;
}

void Flash::Draw()
{
	int x;
	vec4_t color;

	for ( x = 0; x < 3; x++ )
		color[x] = ClampFloat( mRefEnt.dlightColor[x], 0.0f, 1.0f );
	color[3] = 1.0f;
	Byte4PackRgba( color, mRefEnt.materialRGBA );
	VectorCopy( theFxHelper->mCamera.vieworg, mRefEnt.origin );
	VectorMA( mRefEnt.origin, 8.0f, theFxHelper->mCamera.frustum[0], mRefEnt.origin );
	mRefEnt.radius[0] = 12.0f;
	mRefEnt.radius[1] = mRefEnt.radius[0];
	FX_AddFxToScene( this, 4 );
}

#ifndef EFFECTSED

unsigned char Flash::TypeID()
{
	return 11;
}

void Flash::Archive( FxArchive *arch )
{
	Light::Archive( arch );
}

#endif
