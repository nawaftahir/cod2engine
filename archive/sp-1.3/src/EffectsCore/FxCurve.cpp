#include <stdlib.h>
#include "../universal/com_math.h"
#include "../universal/assertive.h"
#include "FxCurve.h"
int marker_FxCurve;
#ifdef EFFECTSED
// Name unknown.
int FxCurve_GetKeyCount( const FxCurve *curve )
{
#line 11
	assert( curve );
#line 14
	assertMsg( (curve->refCount > 0), "(curve->refCount) = %i", curve->refCount );
	return curve->keyCount;
}

// Name unknown. Copies up to maxKeys keys, the time and dimensionsWanted values of each.
int FxCurve_GetKeys( const FxCurve *curve, float *replyBuffer, int dimensionsWanted, int maxKeys )
{
	int keySize;
	int keyIndex;
	int dimIndex;

#line 29
	assert( curve );
#line 30
	assert( replyBuffer );
#line 31
	assert( dimensionsWanted <= curve->dimensionCount );
#line 32
	assert( dimensionsWanted > 0 );
#line 35
	assert( curve->refCount > 0 );

	keySize = curve->dimensionCount + 1;
	for ( keyIndex = 0; keyIndex != curve->keyCount; keyIndex++ )
	{
		if ( keyIndex == maxKeys )
			break;
		for ( dimIndex = 0; dimIndex != dimensionsWanted + 1; dimIndex++ )
			replyBuffer[keyIndex * keySize + dimIndex] = curve->keys[keyIndex * keySize + dimIndex];
	}
	return keyIndex;
}

// Name unknown. Drops one reference; the last one frees the curve.
void FxCurve_Release( FxCurve *releasee )
{
#line 50
	assert( releasee );
#line 52
	assert( releasee->refCount > 0 );
	if ( !--releasee->refCount )
		free( releasee );
}
#endif

void FxCurveIterator_Create( FxCurveIterator *createe, const FxCurve *master )
{
#line 64
	assert( createe );
#line 66
	assert( master );
#line 67
	assertMsg( (master->keyCount > 0), "(master->keyCount) = %i", master->keyCount );
#line 68
	assertMsg( (master->dimensionCount > 0), "(master->dimensionCount) = %i", master->dimensionCount );
#line 69
	assert( master->keys );
#line 72
	assert( master->refCount > 0 );
#ifdef EFFECTSED
	FxCurve_Reference( master );
#endif
	createe->master = master;
	createe->currentKeyIndex = 0;
}

void FxCurveIterator_Release( FxCurveIterator *releasee )
{
#line 85
	assert( releasee );
#line 86
	assert( releasee->master );
#ifdef EFFECTSED
	FxCurve_Release( (FxCurve *)releasee->master );
#endif
	releasee->master = 0;
}

static float FxCurve_IntegrateSegment( float t0, float t1, float v0, float v1 )
{
	return ( ( v0 + v1 ) * 0.5f ) * ( t1 - t0 );
}

float FxCurve_Integrate( const FxCurve *curve, float normDuration )
{
	float result;
	int keyCount;
	int keySize;
	float val;
	const float *nextKey;
	const float *key;

#line 110
	assert( curve );
#line 111
	assert( curve->keys );
#line 112
	assertMsg( (curve->dimensionCount == 1), "(curve->dimensionCount) = %i", curve->dimensionCount );
#line 113
	assertMsg( (normDuration > 0.0f && normDuration <= 1.0f), "(normDuration) = %g", normDuration );

	keyCount = curve->keyCount;
	keySize = curve->dimensionCount + 1;
	key = curve->keys;
	nextKey = key + keySize;
	result = 0.0f;
	while ( nextKey[0] < normDuration )
	{
		result += FxCurve_IntegrateSegment( key[0], nextKey[0], key[1], nextKey[1] );
		key = nextKey;
		nextKey += keySize;
	}
	val = FxCurve_Interpolate1d( key, normDuration );
	result += FxCurve_IntegrateSegment( key[0], normDuration, key[1], val );
	return result;
}
