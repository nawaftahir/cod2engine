#include <stdlib.h>
#include <string.h>
#include "fx_shared.h"
#include "../universal/com_math.h"
#include "../universal/assertive.h"

void *Hunk_AllocAlignInternal( int size, int alignment );
#include "FxCurve.h"

// Pads the key array with keys at t = 0 and t = 1 when the source lacks them.
const FxCurve *FxCurve_AllocAndCreateWithKeys( const float *keyArray, int dimensionCount, int keyCount )
{
	bool needStartKey;
	bool needEndKey;
	int createdKeyCount;
	int keyIndex;
	int dimensionId;
	FxCurve *newCurve;
	int keySize;

#line 20
	assert( keyArray );
#line 21
	assertMsg( (keyCount > 0), "(keyCount) = %i", keyCount );
#line 22
	assertMsg( (dimensionCount > 0), "(dimensionCount) = %i", dimensionCount );

	keySize = dimensionCount + 1;
	needStartKey = keyArray[0] != 0.0f;
	needEndKey = keyArray[( keyCount - 1 ) * keySize] != 1.0f;
	createdKeyCount = keyCount + ( needStartKey != 0 ) + ( needEndKey != 0 );
#line 30
	vassert( (createdKeyCount >= 2), "(createdKeyCount) = %i", createdKeyCount );

#ifdef EFFECTSED
	newCurve = (FxCurve *)malloc( sizeof( FxCurve ) - sizeof( float ) + keySize * createdKeyCount * sizeof( float ) );
	newCurve->refCount = 1;
#else
	newCurve = (FxCurve *)Hunk_AllocAlignInternal( sizeof( FxCurve ) - sizeof( float ) + keySize * createdKeyCount * sizeof( float ), 4 );
#endif
	newCurve->dimensionCount = dimensionCount;
	keyIndex = 0;
	if ( needStartKey )
	{
		newCurve->keys[keyIndex * keySize] = 0.0f;
		for ( dimensionId = 0; dimensionId != dimensionCount; dimensionId++ )
			newCurve->keys[keyIndex * keySize + dimensionId + 1] = keyArray[dimensionId + 1];
		keyIndex++;
	}
	memcpy( &newCurve->keys[keyIndex * keySize], keyArray, keyCount * keySize * sizeof( float ) );
	keyIndex += keyCount;
	if ( needEndKey )
	{
		newCurve->keys[keyIndex * keySize] = 1.0f;
		for ( dimensionId = 0; dimensionId != dimensionCount; dimensionId++ )
			newCurve->keys[keyIndex * keySize + dimensionId + 1] = keyArray[dimensionId + 1];
		keyIndex++;
	}
#line 62
	vassert2( keyIndex == createdKeyCount, "%i != %i", keyIndex, createdKeyCount );
#line 63
	vassert( (newCurve->keys[0 * keySize + 0] == 0.0f), "(newCurve->keys[0 * keySize + 0]) = %g", newCurve->keys[0 * keySize + 0] );
#line 64
	vassert( (newCurve->keys[(createdKeyCount - 1) * keySize + 0] == 1.0f), "(newCurve->keys[(createdKeyCount - 1) * keySize + 0]) = %g", newCurve->keys[(createdKeyCount - 1) * keySize + 0] );
	newCurve->keyCount = keyCount;
	return newCurve;
}

// Curves are shared; a reference only counts up.
const FxCurve *FxCurve_Reference( const FxCurve *original )
{
#line 73
	assert( original );
#line 76
	assert( original->refCount > 0 );
#ifdef EFFECTSED
	++( (FxCurve *)original )->refCount;
#endif
	return original;
}
