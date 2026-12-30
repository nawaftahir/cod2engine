#pragma once

#include "../universal/com_math.h"
#include "FxCurve.h"

struct FxRange
{
	float mMin;
	float mMax;
	void SetRange( float newMin, float newMax );
	float GetVal() const;
	float GetValPct( float pct ) const;
};

// Pre-curve channel description kept for old effect files.
struct FxChannelBackwardCompatible
{
	FxRange start[3];
	FxRange end[3];
	FxRange parm;
	int flags;
	bool containsData;
};

struct FxChannel
{
	const FxCurve *curve;
	FxRange scaleRange;
};

struct FxChannelInstance
{
	FxCurveIterator curveIterator;
	float scale;
};

inline float FxChannelInstance_GetValue1d( FxChannelInstance *source, float time )
{
	return FxCurveIterator_SampleTime( &source->curveIterator, time ) * source->scale;
}

inline void FxChannelInstance_GetValue3d( FxChannelInstance *source, float *replyVector, float time )
{
	FxCurveIterator_SampleTimeVec3( &source->curveIterator, replyVector, time );
	VectorScale( replyVector, source->scale, replyVector );
}

inline float FxChannelInstance_SampleTimeBlend( FxChannelInstance *source0, FxChannelInstance *source1, float blendFactor, float time )
{
	float value[2];

#line 47
	assert( source0 );
#line 48
	assert( source1 );
#line 49
	assertMsg( (blendFactor >= 0.0f && blendFactor <= 1.0f), "(blendFactor) = %g", blendFactor );
	value[0] = FxCurveIterator_SampleTime( &source0->curveIterator, time );
	value[1] = FxCurveIterator_SampleTime( &source1->curveIterator, time );
	value[0] = value[0] + ( value[1] - value[0] ) * blendFactor;
	return value[0] * source0->scale;
}

inline void FxChannelInstance_Blend3d( FxChannelInstance *source0, FxChannelInstance *source1, float blendFactor, float *replyVector, float time )
{
	vec3_t value1;
	vec3_t delta;

#line 64
	assert( source0 );
#line 65
	assert( source1 );
#line 66
	assert( replyVector );
#line 67
	assertMsg( (blendFactor >= 0.0f && blendFactor <= 1.0f), "(blendFactor) = %g", blendFactor );
	FxCurveIterator_SampleTimeVec3( &source0->curveIterator, replyVector, time );
	FxCurveIterator_SampleTimeVec3( &source1->curveIterator, value1, time );
	VectorSubtract( value1, replyVector, delta );
	VectorMA( replyVector, blendFactor, delta, replyVector );
	VectorScale( replyVector, source0->scale, replyVector );
}

inline float FxChannelInstance_Integrate( FxChannelInstance *source, float normDuration )
{
	return FxCurve_Integrate( source->curveIterator.master, normDuration ) * source->scale;
}

inline float FxChannelInstance_IntegrateBlend( FxChannelInstance *source0, FxChannelInstance *source1, float blendFactor, float normDuration )
{
	float value[2];

#line 88
	assert( source0 );
#line 89
	assert( source1 );
#line 90
	assertMsg( (blendFactor >= 0.0f && blendFactor <= 1.0f), "(blendFactor) = %g", blendFactor );
	value[0] = FxCurve_Integrate( source0->curveIterator.master, normDuration );
	value[1] = FxCurve_Integrate( source1->curveIterator.master, normDuration );
	value[0] = value[0] + ( value[1] - value[0] ) * blendFactor;
	return value[0] * source0->scale;
}

void FxChannel_CreateDefault( FxChannel *createe, int dimensions, float value1, float value2 );
void FxChannel_Copy( const FxChannel *source, FxChannel *target );
void FxChannel_CreateViaMigration( const FxChannelBackwardCompatible *source, int dimensions, float lifetime, bool forceUnitScale, FxChannel *target );
