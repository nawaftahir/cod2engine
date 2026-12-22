#pragma once

#include <string.h>
#include <string>
#include <vector>
#include "fx_shared.h"
#include "../universal/assertive.h"
#include "../universal/q_shared.h"
#include "../renderer/tr_public.h"
#include "FxChannel.h"
#include "FxMemMgr.h"
#include "FxTemplate.h"

// retail tests the exponent bits
#undef IS_NAN
#define IS_NAN(x) (((*(int *)&(x)) & 0x7f800000) == 0x7f800000)

struct FxBoltInfo
{
	int dobjHandle;
	int boneIndex;
};

#include "FxCamera.h"

#include "FxHelper.h"

extern FxHelper *theFxHelper;

float crandom();

class FxBoltFramePtr;

// A bone orientation shared by every effect bolted to it, refreshed once per frame.
class FxBoltFrame
{
public:
	FxBoltFrame *AddRef()
	{
		mRefCount++;
		return this;
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	FxBoltFrame( const FxBoltInfo &bolt );

	static FxBoltFramePtr Acquire( const FxBoltInfo &bolt );
	void Release();
	const orientation_t *GetOrientation();

	int mRefCount;
	int mTimeStamp;
	orientation_t mOrient;
	FxBoltFrame *mNextFrame;
	FxBoltInfo mBolt;

	static FxBoltFrame *g_mFrameList;
	static FxMemMgr<FxBoltFrame> gmMemMgr;
};

class FxBoltFramePtr
{
public:
	FxBoltFramePtr();
	FxBoltFramePtr( FxBoltFrame *frame );
	~FxBoltFramePtr();
	void operator=( const FxBoltFramePtr &other );
	bool IsValid() const;
	void operator=( FxBoltFrame *frame );
	FxBoltFrame *Get() const;

private:
	FxBoltFrame *mFramePtr;
};

inline FxBoltFramePtr::FxBoltFramePtr()
{
	mFramePtr = 0;
}

inline FxBoltFramePtr::FxBoltFramePtr( FxBoltFrame *frame )
{
	mFramePtr = frame->AddRef();
}

inline FxBoltFramePtr::~FxBoltFramePtr()
{
	if ( mFramePtr )
		mFramePtr->Release();
}

inline void FxBoltFramePtr::operator=( const FxBoltFramePtr &other )
{
	if ( mFramePtr == other.mFramePtr )
		return;
	if ( mFramePtr )
	{
		mFramePtr->Release();
		mFramePtr = 0;
	}
	if ( other.IsValid() )
		mFramePtr = other.mFramePtr->AddRef();
}

inline void FxBoltFramePtr::operator=( FxBoltFrame *frame )
{
	if ( mFramePtr == frame )
		return;
	if ( mFramePtr )
		mFramePtr->Release();
	mFramePtr = frame->AddRef();
}

inline FxBoltFrame *FxBoltFramePtr::Get() const
{
#line 92
	assert( mFramePtr );
	return mFramePtr;
}

inline bool FxBoltFramePtr::IsValid() const
{
	return mFramePtr != 0;
}

struct FxGfxEntity
{
	Material *customMaterial;
	float rotation;
	vec3_t axis[3];
	vec3_t dlightColor;
	float materialTime;
	vec3_t origin;
	float radius[2];
	unsigned char materialRGBA[4];
	int materialSubimageIndex;
	float scale;
	vec3_t endpos;
};

class Line;
class Emitter;
class Light;
class Particle;
class OrientedParticle;
class Cloud;
class Cylinder;
class Effect;
class Tail;

class Effect
{
public:
	Effect();
	virtual ~Effect();
	virtual void Die();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();

	virtual float GetVisibility( const vec3_t start, const vec3_t dir, float halfLen )
	{
		return 1.0f;
	}

	virtual void CreateChannelInstances( const PrimitiveTemplate *primTemp ) = 0;

	void ClearFlags( int flags )
	{
		mFlags &= ~flags;
	}

	void SetMin( const vec3_t mins )
	{
		if ( mins )
			VectorCopy( mins, mMin );
		else
			VectorClear( mMin );
	}

	void SetMax( const vec3_t maxs )
	{
		if ( maxs )
			VectorCopy( maxs, mMax );
		else
			VectorClear( mMax );
	}

	void SetOrigin1( const vec3_t origin )
	{
		if ( origin )
			VectorCopy( origin, mOrigin1 );
		else
			VectorClear( mOrigin1 );
#line 200
		assert( !IS_NAN((mOrigin1)[0]) && !IS_NAN((mOrigin1)[1]) && !IS_NAN((mOrigin1)[2]) );
	}

	void SetFlags( int flags )
	{
		mFlags = flags;
	}

	void SetGroupFlags( int flags )
	{
		mGroupFlags = flags;
	}

	void SetImpactFx( const EffectTemplate *fx )
	{
		mImpactFx = fx;
	}

	void SetDeathFx( const EffectTemplate *fx )
	{
		mDeathFx = fx;
	}

	void SetFx( const EffectTemplate *fx )
	{
		mFx = fx;
	}

	void SetPrimIndex( int index )
	{
		mPrimIndex = index;
	}

	int GetTimeStart()
	{
		return mTimeStart;
	}

	const EffectTemplate *GetFx()
	{
		return mFx;
	}

	int GetPrimIndex()
	{
		return mPrimIndex;
	}

	void SetTimeStartEnd( int start, int end );
	void SetBoltFrame( const FxBoltFramePtr *boltFrame );

	int GetLifeTime()
	{
		return mTimeEnd - mTimeStart;
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	bool GetBoltOrientation( const orientation_t **orient );
	int GetCullPlaneCount();
	int GetAge();

	vec3_t mOrigin1;
	int mGroupFlags;
	vec3_t mMin;
	vec3_t mMax;
	const EffectTemplate *mImpactFx;
	const EffectTemplate *mDeathFx;
	const EffectTemplate *mFx;
	int mPrimIndex;
	float mFrameNormTime;
	FxGfxEntity mRefEnt;
	int mFlags;
	int mClusterId;
	int mSortGroup;
	XModel *mModel;
	int mTimeStart;
	int mTimeEnd;
	FxBoltFramePtr mBolt;

	static FxMemMgr<Effect> gmMemMgr;
};

class Light : public Effect
{
public:
	Light();
	virtual ~Light();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();
	virtual void CreateChannelInstances( const PrimitiveTemplate *primTemp );

	void SetRandomColorsWeight( float blend )
	{
		mRandomColorsWeight = blend;
	}

	void SetRandomSizeWeight( float blend )
	{
		mRandomSizeWeight = blend;
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	void UpdateSize();
	void UpdateRGB();

	float mRandomColorsWeight;
	float mRandomSizeWeight;
	FxChannelInstance colorChannelInstance;
	FxChannelInstance colorRandChannelInstance;
	FxChannelInstance sizeChannelInstance;
	FxChannelInstance sizeRandChannelInstance;

	static FxMemMgr<Light> gmMemMgr;
};

class Flash : public Light
{
public:
	Flash() {}
	virtual ~Flash() {}
	virtual bool Update();

	virtual bool Cull()
	{
		return false;
	}

	virtual void Draw();

	void SetMaterial( Material *material )
	{
		mRefEnt.customMaterial = material;
	}

	void Init();
};

class Particle : public Effect
{
public:
	Particle();
	virtual ~Particle();
	virtual void Die();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();
	virtual float GetVisibility( const vec3_t start, const vec3_t dir, float halfLen );
	void AddVisibility();
	virtual void CreateChannelInstances( const PrimitiveTemplate *primTemp );

	void SetMaterial( Material *material )
	{
		mRefEnt.customMaterial = material;
	}

	void SetGravity( float gravity )
	{
		mGravity = gravity;
	}

	void SetRotation( float rotation )
	{
		mRefEnt.rotation = rotation;
	}

	void SetElasticity( float elasticity )
	{
		mElasticity = elasticity;
	}

	void SetNonUniformScale( bool nonUniformScale )
	{
		mNonUniformScale = nonUniformScale;
	}

	void SetStartFrame( int frame )
	{
		mStartFrame = frame;
	}

	void SetPlayRate( float rate )
	{
		mPlayRate = rate;
	}

	void SetLoopMode( int mode )
	{
		mLoopMode = mode;
	}

	void SetLoopTimes( int times )
	{
		mLoopTimes = times;
	}

	void SetRandomColorsWeight( float blend )
	{
		mRandomColorsWeight = blend;
	}

	void SetRandomAlphaWeight( float blend )
	{
		mRandomAlphaWeight = blend;
	}

	void SetRandomSizeWeight( float blend )
	{
		mRandomSizeWeight = blend;
	}

	void SetRandomSize2Weight( float blend )
	{
		mRandomSize2Weight = blend;
	}

	void SetRandomRotationDeltaWeight( float blend )
	{
		mRandomRotationDeltaWeight = blend;
	}

	void SetWindWeight( float windModifier )
	{
		mWindWeight = windModifier;
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	void SetAxis( const vec3_t *ax );
	void SetRandomVelocityWeights( float weight1, float weight2, float weight3 );
	void SetRandomVelocity2Weights( float weight1, float weight2, float weight3 );
	void IntegrateTotalVelocity( int duration, vec3_t outVector );
	void GetTotalVelocityAtTime0( vec3_t outVector );

	float GetNormalizedDuration( float age, float life );
	void StopPhysics();
	void ApplyImpact( const orientation_t *or_, float normTime, const vec3_t velocity, float traceFraction, const vec3_t traceNormal );
	bool UpdateOrigin( const orientation_t *or_ );
	void CalcVelocityValue( float normTime, vec3_t outVector, const orientation_t *or_ );
	void CalcVelocity2Value( float normTime, vec3_t outVector, const orientation_t *or_ );
	void CalcGravityValue( float normTime, vec3_t outVector, const orientation_t *or_ );
	void CalcWindValue( vec3_t outVector, const vec3_t velocity );
	void IntegrateVelocity( float normDuration, vec3_t outVector );
	void IntegrateVelocity2( float normDuration, vec3_t outVector );
	void IntegrateGravity( int duration, vec3_t outVector );
	void GetTotalVelocity( float normTime, vec3_t outVector, const orientation_t *or_ );
	void UpdateSize();
	void UpdateSize2();
	void UpdateRGB();
	void UpdateAlpha();
	void UpdateRotation();
	void UpdateSubimage();

	vec3_t mImpactVector;
	vec3_t mAxis[3];
	float mGravity;
	float mWindWeight;
	int mCurrentRotation;
	float mElasticity;
	bool mNonUniformScale;
	int mStartFrame;
	float mPlayRate;
	int mLoopMode;
	int mLoopTimes;
	float mRandomColorsWeight;
	float mRandomAlphaWeight;
	float mRandomSizeWeight;
	float mRandomSize2Weight;
	float mRandomRotationDeltaWeight;
	vec3_t mRandomVelocityWeights;
	vec3_t mRandomVelocity2Weights;
	FxChannelInstance colorChannelInstance;
	FxChannelInstance colorRandChannelInstance;
	FxChannelInstance alphaChannelInstance;
	FxChannelInstance alphaRandChannelInstance;
	FxChannelInstance sizeChannelInstance;
	FxChannelInstance sizeRandChannelInstance;
	FxChannelInstance size2ChannelInstance;
	FxChannelInstance size2RandChannelInstance;
	FxChannelInstance rotationDeltaChannelInstance;
	FxChannelInstance rotationDeltaRandChannelInstance;
	FxChannelInstance velocityXChannelInstance;
	FxChannelInstance velocityYChannelInstance;
	FxChannelInstance velocityZChannelInstance;
	FxChannelInstance velocityXRandChannelInstance;
	FxChannelInstance velocityYRandChannelInstance;
	FxChannelInstance velocityZRandChannelInstance;
	FxChannelInstance velocity2XChannelInstance;
	FxChannelInstance velocity2YChannelInstance;
	FxChannelInstance velocity2ZChannelInstance;
	FxChannelInstance velocity2XRandChannelInstance;
	FxChannelInstance velocity2YRandChannelInstance;
	FxChannelInstance velocity2ZRandChannelInstance;

	static FxMemMgr<Particle> gmMemMgr;
};

class Cloud : public Particle
{
public:
	Cloud();
	virtual ~Cloud();
	virtual void Die();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();
	virtual void CreateChannelInstances( const PrimitiveTemplate *primTemp );

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	void GenerateRandomTumbleAxis();
	void UpdateLength();

	vec3_t tumbleAxis;
	float length;
	bool useLength;
	float randomLengthWeight;
	FxChannelInstance lengthChannelInstance;
	FxChannelInstance lengthRandChannelInstance;

	static FxMemMgr<Cloud> gmMemMgr;
};

class Line : public Particle
{
public:
	Line();
	virtual ~Line();
	virtual void Die();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();

	void SetOrigin2( const vec3_t origin )
	{
		VectorCopy( origin, mOrigin2 );
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	vec3_t mOrigin2;

	static FxMemMgr<Line> gmMemMgr;
};

class OrientedParticle : public Particle
{
public:
	OrientedParticle();
	virtual ~OrientedParticle();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();

	void SetNormal( const vec3_t normal )
	{
		VectorCopy( normal, mNormal );
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	vec3_t mNormal;

	static FxMemMgr<OrientedParticle> gmMemMgr;
};

class Tail : public Particle
{
public:
	Tail();
	virtual ~Tail();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();
	virtual void CreateChannelInstances( const PrimitiveTemplate *primTemp );

	void SetOldOrigin( const vec3_t org )
	{
#line 559
		assert( org );
		VectorCopy( org, mOldOrigin );
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	void InitEndPoint();

	void UpdateLength();
	void CalcNewEndpoint( const orientation_t *or_ );

	vec3_t mOldOrigin;
	float length;
	float randomLengthWeight;
	FxChannelInstance lengthChannelInstance;
	FxChannelInstance lengthRandChannelInstance;

	static FxMemMgr<Tail> gmMemMgr;
};

class Cylinder : public Tail
{
public:
	Cylinder();
	virtual ~Cylinder();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();

	void SetNormal( const vec3_t normal )
	{
		VectorCopy( normal, mRefEnt.axis[0] );
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	static FxMemMgr<Cylinder> gmMemMgr;
};

class Emitter : public Particle
{
public:
	void SetModel( XModel *model )
	{
		mModel = model;
	}

	void SetAngles( const vec3_t angles )
	{
		Vec3CopyOrClear( angles, mAngles );
	}

	void SetAngleDelta( const vec3_t angleDelta )
	{
		Vec3CopyOrClear( angleDelta, mAngleDelta );
	}

	void SetEmitterFx( const EffectTemplate *fx )
	{
		mEmitterFx = fx;
	}

	void SetDensity( float dist )
	{
		mDensity = dist;
	}

	void SetVariance( float dist )
	{
		mVariance = dist;
	}

	void SetOldTime( int time )
	{
		mOldTime = time;
	}

	void SetLastOrg( const vec3_t origin )
	{
		Vec3CopyOrClear( origin, mOldOrigin );
		if ( origin )
#line 654
			assert( !IS_NAN((mOldOrigin)[0]) && !IS_NAN((mOldOrigin)[1]) && !IS_NAN((mOldOrigin)[2]) );
	}

	void SetLastVel( const vec3_t velocity )
	{
		Vec3CopyOrClear( velocity, mOldVelocity );
	}

	void SetLastBindOrg( const vec3_t offset )
	{
		Vec3CopyOrClear( offset, mOldBindOrg );
	}

	void PickStep()
	{
		mStep = mDensity + crandom() * mVariance;
	}

	static void *operator new( unsigned int size )
	{
		return gmMemMgr.Alloc( size );
	}

	static void operator delete( void *p )
	{
		gmMemMgr.Free( p );
	}

	Emitter();
	virtual ~Emitter();
	virtual bool Update();
	virtual bool Cull();
	virtual void Draw();

	void UpdateEmitFx( const vec3_t bindVelocity, const orientation_t *or_ );
	void UpdateAngles();

	vec3_t mOldOrigin;
	vec3_t mOldVelocity;
	vec3_t mOldBindOrg;
	int mOldTime;
	float mStep;
	vec3_t mAngles;
	vec3_t mAngleDelta;
	const EffectTemplate *mEmitterFx;
	float mDensity;
	float mVariance;

	static FxMemMgr<Emitter> gmMemMgr;
};

struct EffectVisInfo
{
	vec3_t origin;
	float distSq;
	float visibility;
};

// the client skeleton frame stamp; it invalidates cached bolt orientations
int CL_GetSkelTimeStamp( int localClientNum );

void *Hunk_AllocInternal( int size );
XModel *FX_XModelPrecache( const char *name );
XModel *XModelPrecache( const char *name, void *( *Alloc )( int size ), void *( *AllocColl )( int size ) );
bool FX_GetBoneOrientation( const FxBoltInfo *bolt, orientation_t *orient );
int FX_GetCluster( const vec3_t origin );
void FX_SetSortGroup( Effect *effect );
float flrand( float min, float max );
float Vec3Normalize( vec3_t v );
float Vec3DistanceSq( const vec3_t p1, const vec3_t p2 );
void Vec3Lerp( const vec3_t start, const vec3_t end, float fraction, vec3_t endpos );
void AxisCopy( const vec3_t in[3], vec3_t out[3] );
void AxisTransformComponents( const vec3_t axis[3], float x, float y, float z, vec3_t out );
#define AxisTransformVector AxisTransformComponents
void MakeNormalVectors( const vec3_t forward, vec3_t right, vec3_t up );
void QuatFromAxisAngle( float angle, const vec3_t axis, vec4_t quat );
#define AngleAxisToQuat QuatFromAxisAngle
void QuatToAxis( const vec4_t quat, vec3_t axis[3] );
void AnglesToAxis( const vec3_t angles, vec3_t axis[3] );
void OrientationPosToWorld( const orientation_t *orient, const float *pos, float *out );
void OrientationDirToWorld( const orientation_t *orient, const float *dir, float *out );
void OrientationDirToLocal( const orientation_t *orient, const float *dir, float *out );
#define OrientationPosToWorldPos OrientationPosToWorld
#define OrientationDirToWorldDir OrientationDirToWorld
#define OrientationDirFromWorldDir OrientationDirToLocal

struct FxChannel;
struct FxChannelInstance;

void FxChannelInstance_Create( const FxChannel *master, FxChannelInstance *createe );
