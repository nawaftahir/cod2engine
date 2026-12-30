#ifdef COD2MAP
#include "cod2map.h"
#else
#include "../src/universal/q_shared.h"
#endif
#include "../src/universal/assertive.h"
#include "texturevecs.h"

static const float baseaxis[6][3][3] =
{
	{ {  0,  0,  1 }, { 1, 0, 0 }, { 0, -1,  0 } },
	{ {  0,  0, -1 }, { 1, 0, 0 }, { 0, -1,  0 } },
	{ {  1,  0,  0 }, { 0, 1, 0 }, { 0,  0, -1 } },
	{ { -1,  0,  0 }, { 0, 1, 0 }, { 0,  0, -1 } },
	{ {  0,  1,  0 }, { 1, 0, 0 }, { 0,  0, -1 } },
	{ {  0, -1,  0 }, { 1, 0, 0 }, { 0,  0, -1 } }
};

void TexturePlanesFromBasis( const vec3_t normal, vec3_t xv, vec3_t yv ) // original name unknown
{
	float dot;
	unsigned int i;
	float bestDot;
	int bestAxis;

	bestDot  = 0.0f;
	bestAxis = 0;

	for ( i = 0; i < 6; i++ )
	{
		dot = Vec3Dot( normal, baseaxis[i][0] );
		if ( dot > bestDot )
		{
			bestDot  = dot;
			bestAxis = i;
		}
	}

	VectorCopy( baseaxis[bestAxis][1], xv );
	VectorCopy( baseaxis[bestAxis][2], yv );
}

void TextureVecsForNormal( const vec3_t normal, vec3_t xv, vec3_t yv, int *s, int *t )
{
#line 46
	assert( normal );
	assert( xv );
	assert( yv );
	assert( s );
	assert( t );

	TexturePlanesFromBasis( normal, xv, yv );

	if ( xv[0] != 0.0f )
		*s = 0;
	else if ( xv[1] != 0.0f )
		*s = 1;
	else
		*s = 2;

	if ( yv[0] != 0.0f )
		*t = 0;
	else if ( yv[1] != 0.0f )
		*t = 1;
	else
		*t = 2;
}

void ExtractTextureVecs( const vec3_t planeNormal, float planeDist, vec4_t *texVecs, // original name unknown
                       vec2_t scale, vec2_t shift, float *rotate, float *skew )
{
	int i;
	int t;
	float d;
	float pvecs[2][3];
	int r;
	int s;

	TextureVecsForNormal( planeNormal, pvecs[0], pvecs[1], &s, &t );

#line 85
	vassert( (s != t), "(s) = %i", s );

	r = ( 3 - s ) - t;

#line 88
	vassert( (pvecs[0][s] == 1 || pvecs[0][s] == -1), "(pvecs[0][s]) = %g", pvecs[0][s] );
	vassert( (pvecs[0][t] == 0), "(pvecs[0][t]) = %g", pvecs[0][t] );
	vassert( (pvecs[0][r] == 0), "(pvecs[0][r]) = %g", pvecs[0][r] );

	vassert( (pvecs[1][s] == 0), "(pvecs[1][s]) = %g", pvecs[1][s] );
	vassert( (pvecs[1][t] == 1 || pvecs[1][t] == -1), "(pvecs[1][t]) = %g", pvecs[1][t] );
	vassert( (pvecs[1][r] == 0), "(pvecs[1][r]) = %g", pvecs[1][r] );

#line 97
	iassert( planeNormal[r] != 0 );

	for ( i = 0; i < 2; i++ )
	{
		if ( texVecs[i][r] != 0.0f )
		{
			d = texVecs[0][r] / planeNormal[r];
			VectorMA( texVecs[0], -d, planeNormal, texVecs[0] );
			texVecs[0][3] = planeDist * d + texVecs[0][3];
		}
	}

	*skew = Vec3Dot( texVecs[0], texVecs[1] ) / Vec3LengthSq( texVecs[1] );
	*skew = SnapFloatToGrid( *skew, 1000.0f, 0.00001f );
	VectorMA( texVecs[0], -*skew, texVecs[1], texVecs[0] );

	scale[0] = 1.0f / Vec3Length( texVecs[0] );
	scale[1] = 1.0f / Vec3Length( texVecs[1] );

	if ( texVecs[0][s] * pvecs[0][s] * texVecs[1][t] * pvecs[1][t] < 0.0f )
	{
		scale[1] = -scale[1];
	}

	scale[0] = SnapFloatToGrid( scale[0], 8.0f, 0.001f );
	scale[1] = SnapFloatToGrid( scale[1], 8.0f, 0.001f );

	*rotate = (float)atan2( texVecs[0][t] * pvecs[0][s], texVecs[0][s] * pvecs[0][s] ) * (180.0f / M_PI);
	*rotate = SnapFloatToGrid( *rotate, 4.0f, 0.005f );

	shift[0] = -texVecs[0][3] * scale[0];
	shift[1] = -texVecs[1][3] * scale[1];

	shift[0] = SnapFloatToGrid( shift[0], 8.0f, 0.001f );
	shift[1] = SnapFloatToGrid( shift[1], 8.0f, 0.001f );
}

void BuildTextureVecs( const vec3_t normal, const vec2_t scale, const vec2_t shift,
                       float rotate, float skew, vec4_t *texVecs )
{
	int t;
	int r;
	float sinVal;
	float pvecs[2][3];
	int s;
	vec2_t texScale;
	float cosVal;

	Vector2Copy( scale, texScale );

	if ( texScale[0] == 0.0f )
		texScale[0] = 128.0f;
	if ( texScale[1] == 0.0f )
		texScale[1] = 128.0f;

	TextureVecsForNormal( normal, pvecs[0], pvecs[1], &s, &t );

#line 153
	vassert( (s != t), "(s) = %i", s );

	r = ( 3 - s ) - t;

#line 156
	vassert( (pvecs[0][s] == 1 || pvecs[0][s] == -1), "(pvecs[0][s]) = %g", pvecs[0][s] );
	vassert( (pvecs[0][t] == 0), "(pvecs[0][t]) = %g", pvecs[0][t] );
	vassert( (pvecs[0][r] == 0), "(pvecs[0][r]) = %g", pvecs[0][r] );

	vassert( (pvecs[1][s] == 0), "(pvecs[1][s]) = %g", pvecs[1][s] );
	vassert( (pvecs[1][t] == 1 || pvecs[1][t] == -1), "(pvecs[1][t]) = %g", pvecs[1][t] );
	vassert( (pvecs[1][r] == 0), "(pvecs[1][r]) = %g", pvecs[1][r] );

	SinCosDegrees( rotate, &sinVal, &cosVal );

	texVecs[0][s] = pvecs[0][s] / texScale[0] * cosVal;
	texVecs[0][t] = pvecs[0][s] / texScale[0] * sinVal;
	texVecs[0][r] = 0;

	texVecs[1][s] = -sinVal * ( pvecs[1][t] / texScale[1] );
	texVecs[1][t] = pvecs[1][t] / texScale[1] * cosVal;
	texVecs[1][r] = 0;

	VectorMA( texVecs[0], skew, texVecs[1], texVecs[0] );

	texVecs[0][3] = -shift[0] / texScale[0];
	texVecs[1][3] = -shift[1] / texScale[1];
}

