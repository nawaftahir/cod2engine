/*
texturevecs.cpp — Texture vector computation
*/

#include "cod2map.h"

float SnapFloatToGrid( float value, float grid, float epsilon );
void SinCosDegrees( float angle, float *s, float *c );

static const struct
{
  vec3_t normal;
  vec3_t xv;
  vec3_t yv;
}
s_textureAxes[NUM_TEXTURE_AXES] =
{
  { {  0,  0,  1 }, { 1, 0, 0 }, { 0, -1,  0 } },
  { {  0,  0, -1 }, { 1, 0, 0 }, { 0, -1,  0 } },
  { {  1,  0,  0 }, { 0, 1, 0 }, { 0,  0, -1 } },
  { { -1,  0,  0 }, { 0, 1, 0 }, { 0,  0, -1 } },
  { {  0,  1,  0 }, { 1, 0, 0 }, { 0,  0, -1 } },
  { {  0, -1,  0 }, { 1, 0, 0 }, { 0,  0, -1 } }
};

extern "C" {




void TexturePlanesFromBasis( const vec3_t normal, vec3_t xv, vec3_t yv )
{
  float dot;
  unsigned int i;
  float bestDot;
  int bestAxis;

  bestDot  = 0.0f;
  bestAxis = 0;

  for ( i = 0; i < NUM_TEXTURE_AXES; i++ )
  {
    dot = Vec3Dot( normal, s_textureAxes[i].normal );
    if ( dot > bestDot )
    {
      bestDot  = dot;
      bestAxis = i;
    }
  }

  VectorCopy( s_textureAxes[bestAxis].xv, xv );
  VectorCopy( s_textureAxes[bestAxis].yv, yv );
}

void TextureVecsForNormal( const vec3_t normal, vec3_t xv, vec3_t yv, int *s, int *t )
{
#line 46
  Assert( normal );
#line 47
  Assert( xv );
#line 48
  Assert( yv );
#line 49
  Assert( s );
#line 50
  Assert( t );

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

void ExtractTextureVecs( const vec3_t planeNormal, float planeDist, vec4_t *texVecs,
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
  AssertFatalVar( s != t, s, "%i" );

  r = ( 3 - s ) - t;

#line 88
  AssertFatalVar( pvecs[0][s] == 1 || pvecs[0][s] == -1, pvecs[0][s], "%g" );
#line 89
  AssertFatalVar( pvecs[0][t] == 0, pvecs[0][t], "%g" );
#line 90
  AssertFatalVar( pvecs[0][r] == 0, pvecs[0][r], "%g" );

#line 92
  AssertFatalVar( pvecs[1][s] == 0, pvecs[1][s], "%g" );
#line 93
  AssertFatalVar( pvecs[1][t] == 1 || pvecs[1][t] == -1, pvecs[1][t], "%g" );
#line 94
  AssertFatalVar( pvecs[1][r] == 0, pvecs[1][r], "%g" );

#line 97
  AssertFatal( planeNormal[r] != 0 );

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

  scale[0] = 1.0f / VectorLength( texVecs[0] );
  scale[1] = 1.0f / VectorLength( texVecs[1] );

  if ( texVecs[0][s] * pvecs[0][s] * texVecs[1][t] * pvecs[1][t] < 0.0f )
  {
    scale[1] = -scale[1];
  }

  scale[0] = SnapFloatToGrid( scale[0], 8.0f, 0.001f );
  scale[1] = SnapFloatToGrid( scale[1], 8.0f, 0.001f );

  *rotate = (float)atan2( texVecs[0][t] * pvecs[0][s],
                          texVecs[0][s] * pvecs[0][s] ) * (180.0f / (float)Q_PI);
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
  AssertFatalVar( s != t, s, "%i" );

  r = ( 3 - s ) - t;

#line 156
  AssertFatalVar( pvecs[0][s] == 1 || pvecs[0][s] == -1, pvecs[0][s], "%g" );
#line 157
  AssertFatalVar( pvecs[0][t] == 0, pvecs[0][t], "%g" );
#line 158
  AssertFatalVar( pvecs[0][r] == 0, pvecs[0][r], "%g" );

#line 160
  AssertFatalVar( pvecs[1][s] == 0, pvecs[1][s], "%g" );
#line 161
  AssertFatalVar( pvecs[1][t] == 1 || pvecs[1][t] == -1, pvecs[1][t], "%g" );
#line 162
  AssertFatalVar( pvecs[1][r] == 0, pvecs[1][r], "%g" );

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

} // extern "C"
