#pragma once

#ifdef EFFECTSED
#include <string>
#include <vector>
#endif
#include "FxChannel.h"
#include "FxMemMgr.h"
#include "GenericParser2.h"

struct XModel;
struct Material;
struct EffectTemplate;

struct BackCompatibleParameters
{
	FxChannelBackwardCompatible fxChannels[24];
};

enum FxChannelId
{
	FXCHAN_COLOR,
	FXCHAN_COLOR_RAND,
	FXCHAN_ALPHA,
	FXCHAN_ALPHA_RAND,
	FXCHAN_SIZE,
	FXCHAN_SIZE_RAND,
	FXCHAN_SIZE2,
	FXCHAN_SIZE2_RAND,
	FXCHAN_LENGTH,
	FXCHAN_LENGTH_RAND,
	FXCHAN_ROTATION_DELTA,
	FXCHAN_ROTATION_DELTA_RAND,
	FXCHAN_VELOCITY_X,
	FXCHAN_VELOCITY_Y,
	FXCHAN_VELOCITY_Z,
	FXCHAN_VELOCITY_X_RAND,
	FXCHAN_VELOCITY_Y_RAND,
	FXCHAN_VELOCITY_Z_RAND,
	FXCHAN_VELOCITY2_X,
	FXCHAN_VELOCITY2_Y,
	FXCHAN_VELOCITY2_Z,
	FXCHAN_VELOCITY2_X_RAND,
	FXCHAN_VELOCITY2_Y_RAND,
	FXCHAN_VELOCITY2_Z_RAND,
	FXCHAN_COUNT
};

enum
{
	FX_DEPTH_HACK                = 0x1,
	FX_RELATIVE                  = 0x2,
	FX_SET_SHADER_TIME           = 0x4,
	FX_USE_MODEL                 = 0x10,
	FX_USE_PHYSICS               = 0x20,
	FX_USE_BBOX                  = 0x40,
	FX_USE_ALPHA                 = 0x80,
	FX_EMIT_FX                   = 0x100,
	FX_DEATH_FX                  = 0x200,
	FX_IMPACT_KILLS              = 0x400,
	FX_IMPACT_FX                 = 0x800,
	FX_BLOCKS_SIGHT              = 0x1000,
	FX_RAND_COLORS               = 0x2000,
	FX_RAND_ALPHA                = 0x4000,
	FX_RAND_SIZE                 = 0x8000,
	FX_RAND_SIZE2                = 0x10000,
	FX_RAND_LENGTH               = 0x20000,
	FX_RAND_ROTATION_DELTA       = 0x40000,
	FX_RAND_VELOCITY             = 0x80000,
	FX_RAND_VELOCITY2            = 0x100000,
	FX_ABSOLUTE_VEL              = 0x200000,
	FX_ABSOLUTE_VEL2             = 0x400000,
	FX_AFFECTED_BY_WIND          = 0x800000,
	FX_DISABLE_FAR_PLANE_CULLING = 0x2000000
};

enum
{
	FX_ORG_ON_SPHERE        = 0x1,
	FX_AXIS_FROM_SPHERE     = 0x2,
	FX_ORG_ON_CYLINDER      = 0x4,
	FX_ORG2_FROM_TRACE      = 0x8,
	FX_TRACE_IMPACT_FX      = 0x10,
	FX_ORG2_IS_OFFSET       = 0x20,
	FX_CHEAP_ORG_CALC       = 0x40,
	FX_CHEAP_ORG2_CALC      = 0x80,
	FX_RAND_ROT_AROUND_FWD  = 0x100,
	FX_EVEN_DISTRIBUTION    = 0x200,
	FX_FRUSTUM_CULL         = 0x400
};

enum
{
	FX_LINEAR    = 0x1,
	FX_RAND      = 0x2,
	FX_NONLINEAR = 0x4,
	FX_WAVE      = 0x8,
	FX_CLAMP     = 0xC
};

enum PrimType
{
	PT_NONE,
	PT_PARTICLE,
	PT_LINE,
	PT_TAIL,
	PT_CYLINDER,
	PT_EMITTER,
	PT_DECAL,
	PT_ORIENTEDPARTICLE,
	PT_FXRUNNER,
	PT_LIGHT,
	PT_CAMERASHAKE,
	PT_SCREENFLASH,
	PT_CLOUD
};

enum StartFrameMode
{
	SFM_FIXED_FRAME,
	SFM_RANDOM,
	SFM_INDEXED,
	SFM_MODE_COUNT
};

enum PlayRateMode
{
	PRM_FIXED_FPS,
	PRM_SYNC_TO_PARTICLE_LIFETIME,
	PRM_MODE_COUNT
};

enum LoopMode
{
	LM_FOREVER,
	LM_TIMES,
	LM_MODE_COUNT
};

union EffectTemplateLoadPtr
{
	EffectTemplate *fx;
	const char *name;
};

union TMediaElement
{
	XModel *model;
	Material *material;
	EffectTemplateLoadPtr u;
	void *data;
};

struct TMediaList
{
	TMediaElement *elements;
	unsigned short size;
	unsigned short maxSize;
};

struct MediaHandles
{
	void Shutdown();
	void AddHandle( TMediaElement item );
	void AddEffect( EffectTemplate *fx );
#ifdef EFFECTSED
	void CopyFrom( const MediaHandles *src );
	void Reload( int mediaType );
	void SaveNames( int mediaType );
#endif
	EffectTemplate *GetEffect() const;
	TMediaElement GetHandle() const;
	const TMediaList &GetHandleArray() const { return mMediaList; }

	TMediaList mMediaList;
#ifdef EFFECTSED
	std::vector<std::string> mNames;
#endif
};

struct FxFlagEntry
{
	const char *flag;
	unsigned int masks[2];
};

struct PrimitiveTemplate
{
	void Init();
	void Shutdown();
#ifdef EFFECTSED
	void CopyTo( PrimitiveTemplate *dest );
#endif
	void InitBackCompatibleParameters( BackCompatibleParameters *backCompatibleParameters );
	void MigrateBackCompatibleParameters( BackCompatibleParameters *backCompatibleParameters );
	bool ParseFloat( const char *val, float *min, float *max );
	bool ParseVector( const char *val, vec3_t min, vec3_t max );
	bool ParseGroupFlags( const char *val, int *groupFlags );
	bool ParseMin( const char *val );
	bool ParseMax( const char *val );
	bool ParseLife( const char *val );
	bool ParseSpawnRange( const char *val );
	bool ParseDelay( const char *val );
	bool ParseCount( const char *val );
	bool ParseElasticity( const char *val );
	bool ParseOrigin1( const char *val );
	bool ParseOrigin2( const char *val );
	bool ParseRadius( const char *val );
	bool ParseHeight( const char *val );
	bool ParseWindModifier( const char *val );
	bool ParseRotation( const char *val );
	float GetBackCompatibleRange( float min, float max );
	void CreateBackCompatibleRotationDeltaCurve( float initialValue, float keyScale, float lifetime, int channelId, float graphScale );
	void CreateBackCompatibleVelocityCurve( float initialValue, float keyScale, int channelId, float graphScale );
	void CreateBackCompatibleAccelerationCurve( float initialValue, float keyScale, float lifetime, int channelId, float graphScale );
	bool ParseRotationDelta( const char *val );
	bool ParseAngle( const char *val );
	bool ParseAngleDelta( const char *val );
	bool ParseVelocity( const char *val );
	bool ParseFlag( const char *flag, const FxFlagEntry *flagEntries, int flagEntryCount );
	bool ParseFlags( const char *line, const FxFlagEntry *flagEntries, int flagEntryCount );
	bool ParseAttributeFlags( const char *val );
	bool ParseSpawnFlags( const char *val );
	bool ParseAcceleration( const char *val );
	bool ParseGravity( const char *val );
	bool ParseDensity( const char *val );
	bool ParseVariance( const char *val );
	bool ParseSequenceStartFrameMode( const char *val );
	bool ParseSequenceFixedFrameValue( const char *val );
	bool ParseSequencePlayRateMode( const char *val );
	bool ParseSequenceFixedFpsValue( const char *val );
	bool ParseSequenceLoopMode( const char *val );
	bool ParseSequenceLoopTimes( const char *val );
	bool ParseSpawnFrustumCullRadius( const char *val );
	bool ParseBackCompatibleStart3( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId );
	bool ParseBackCompatibleEnd3( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId );
	bool ParseBackCompatibleStart( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId );
	bool ParseBackCompatibleEnd( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId );
	bool ParseBackCompatibleParm( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId );
	bool ParseBackCompatibleFlags( BackCompatibleParameters *backCompatibleParameters, const char *val, FxChannelId channelId );
	bool ParseMaterials( GPValue *grp );
	bool ParseModels( GPValue *grp );
	bool ParseImpactFxStrings( GPValue *grp );
	bool ParseDeathFxStrings( GPValue *grp );
	bool ParseEmitterFxStrings( GPValue *grp );
	bool ParsePlayFxStrings( GPValue *grp );
	void ParseChannelRgbCurve( GPValue *pairs, FxChannelId channel );
	void ParseChannelCurve( GPValue *pairs, FxChannelId channel );
	void ParseChannelScale( const char *val, FxChannelId channel );
	bool ParseChannel( BackCompatibleParameters *backCompatibleParameters, GPGroup *grp, FxChannelId channelId );
	bool ParseMaterialImpact( const char *val );
	bool ParsePrimitiveInternal( BackCompatibleParameters *backCompatibleParameters, GPGroup *grp );
	bool ParsePrimitive( GPGroup *grp );

	char mName[32];
	char mMaterialImpact[32];
	PrimType mType;
	int mParentPrimIndex;
	FxRange mSpawnDelay;
	FxRange mSpawnCount;
	FxRange mLife;
	FxRange mSpawnRange;
	MediaHandles mMediaHandles;
	MediaHandles mImpactFxHandles;
	MediaHandles mDeathFxHandles;
	MediaHandles mEmitterFxHandles;
	MediaHandles mPlayFxHandles;
	int mAttributeFlags;
	int mSpawnFlags;
	int mGroupFlags;
	bool mNonUniformScale;
	bool useLength;
	vec3_t mMin;
	vec3_t mMax;
	FxRange mOrigin1X;
	FxRange mOrigin1Y;
	FxRange mOrigin1Z;
	FxRange mOrigin2X;
	FxRange mOrigin2Y;
	FxRange mOrigin2Z;
	FxRange mRadius;
	FxRange mHeight;
	FxRange mWindModifier;
	FxChannel mFxChannels[FXCHAN_COUNT];
	FxRange mRotation;
	FxRange mAngle1;
	FxRange mAngle2;
	FxRange mAngle3;
	FxRange mAngle1Delta;
	FxRange mAngle2Delta;
	FxRange mAngle3Delta;
	FxRange mGravity;
	FxRange mDensity;
	FxRange mVariance;
	FxRange mTexCoordS;
	FxRange mTexCoordT;
	FxRange mElasticity;
	StartFrameMode mSequenceStartFrameMode;
	int mSequenceFixedFrameValue;
	PlayRateMode mSequencePlayRateMode;
	float mSequenceFixedFpsValue;
	LoopMode mSequenceLoopMode;
	int mSequenceLoopTimes;
	float spawnFrustumCullRadius;
#ifdef EFFECTSED
	bool mEnabled; // the check box in the segment list; original name unknown
#endif

	static FxMemMgr<PrimitiveTemplate> gmMemMgr;
};

struct EffectTemplate
{
	const char *mEffectName;
	int mPrimitiveCount;
	PrimitiveTemplate *mPrimitives[24];
};

enum EMediaTypes
{
	MEDIA_MATERIALS,
	MEDIA_MODELS,
	MEDIA_EFFECTS
};

int FX_GetPrimMediaType( PrimType type );

void FX_Print( const char *fmt, ... );
extern const FxFlagEntry fxAttributeFlags[24];
extern const FxFlagEntry fxSpawnFlags[13];
#ifdef EFFECTSED
PrimType SegmentType_GetPrimType( int segType );
void CEffectSegment_Create( PrimitiveTemplate *primTemp );
const char *SegmentType_GetPrimName( PrimType type );
unsigned int FX_GetAttributeFlagMask();
#endif
