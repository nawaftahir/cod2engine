#pragma once

#include "fx_shared.h"
#include "../universal/assertive.h"

struct FxCurve
{
	int dimensionCount;
	int keyCount;
#ifdef EFFECTSED
	int refCount;
#endif
	float keys[1];
};

struct FxCurveIterator
{
	const FxCurve *master;
	int currentKeyIndex;
};

const FxCurve *FxCurve_AllocAndCreateWithKeys( const float *keyArray, int dimensionCount, int keyCount );
const FxCurve *FxCurve_Reference( const FxCurve *original );
void FxCurve_Release( FxCurve *releasee );
void FxCurveIterator_Create( FxCurveIterator *createe, const FxCurve *master );
void FxCurveIterator_Release( FxCurveIterator *releasee );
float FxCurve_Integrate( const FxCurve *curve, float normDuration );

inline float FxCurve_Interpolate1d( const float *key, float intermediateTime )
{
	float time0;
	float time1;
	float value0;
	float value1;

	time0 = key[0];
	time1 = key[2];
	value0 = key[1];
	value1 = key[3];
#line 54
	assert3( time0 <= intermediateTime && intermediateTime <= time1 && time0 != time1, "%g, %g, %g", time0, time1, intermediateTime );
	return ( intermediateTime - time0 ) * ( value1 - value0 ) / ( time1 - time0 ) + value0;
}

inline void FxCurve_Interpolate3d( const float *key, float intermediateTime, float *result )
{
	float time0;
	float time1;
	const float *value0;
	const float *value1;

	time0 = key[0];
	time1 = key[4];
	value0 = &key[1];
	value1 = &key[5];
#line 72
	assert3( time0 <= intermediateTime && intermediateTime <= time1 && time0 != time1, "%g, %g, %g", time0, time1, intermediateTime );
	Vec3LerpFrom( value0, value1, ( intermediateTime - time0 ) / ( time1 - time0 ), result );
}

inline void FxCurveIterator_MoveToTime( FxCurveIterator *source, float time )
{
	const float *key;
	int keySize;

#line 83
	assert( source );
	assert( source->master );
	assert( source->master->keys );
	assertMsg( (time >= 0.0f && time <= 1.0f), "(time) = %g", time );
	assertMsg( (source->master->keyCount > 0), "(source->master->keyCount) = %i", source->master->keyCount );
	assertMsg( (source->master->dimensionCount > 0), "(source->master->dimensionCount) = %i", source->master->dimensionCount );
	assert2( source->currentKeyIndex >= 0 && source->currentKeyIndex < source->master->keyCount, "%i, %i", source->currentKeyIndex, source->master->keyCount );
	keySize = source->master->dimensionCount + 1;
	key = &source->master->keys[source->currentKeyIndex * keySize];
	if ( time < key[0] )
	{
		source->currentKeyIndex = 0;
		key = source->master->keys;
	}
	while ( time > key[keySize] )
	{
		source->currentKeyIndex++;
		key += keySize;
	}
#line 106
	vassert2( key == &source->master->keys[source->currentKeyIndex * keySize], "%p != %p", key, &source->master->keys[source->currentKeyIndex * keySize] );
	vassert2( source->currentKeyIndex >= 0 && source->currentKeyIndex < source->master->keyCount, "%i, %i", source->currentKeyIndex, source->master->keyCount );
}

inline float FxCurveIterator_SampleTime( FxCurveIterator *source, float time )
{
	const float *key;
	float value;

#line 117
	assertMsg( (source->master->refCount > 0), "(source->master->refCount) = %i", source->master->refCount );
	FxCurveIterator_MoveToTime( source, time );
#line 124
	assert2( source->currentKeyIndex >= 0 && source->currentKeyIndex + 1 < source->master->keyCount, "%i, %i", source->currentKeyIndex, source->master->keyCount );
	key = &source->master->keys[source->currentKeyIndex * 2];
	value = FxCurve_Interpolate1d( key, time );
	return value;
}

inline void FxCurveIterator_SampleTimeVec3( FxCurveIterator *source, float *replyVector, float time )
{
	const float *key;

#line 139
	assert( source->master->refCount > 0 );
	FxCurveIterator_MoveToTime( source, time );
#line 146
	assert2( source->currentKeyIndex >= 0 && source->currentKeyIndex + 1 < source->master->keyCount, "%i, %i", source->currentKeyIndex, source->master->keyCount );
	key = &source->master->keys[source->currentKeyIndex * 4];
	FxCurve_Interpolate3d( key, time, replyVector );
}

int FxCurve_GetKeyCount( const FxCurve *curve );
int FxCurve_GetKeys( const FxCurve *curve, float *replyBuffer, int dimensionsWanted, int maxKeys );
