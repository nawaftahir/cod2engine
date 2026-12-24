/*
tangentspace.cpp — Tangent space generation
*/

#include "cod2map.h"

#define MAX_TANGENT_SPACE_VERTS 0x10000

extern "C" {


static char *MulAdd( char *base, int stride, int index )
{
  return index * stride + base;
}

static void TangentSpaceAccumulate( float weight, const vec3_t v, char *base, int stride, int index )
{
  float *p = (float *)MulAdd( base, stride, index );
  VectorMA( p, weight, v, p );
}

void TangentSpaceCalcTBForTriangle( const vec3_t pos0, const vec3_t pos1, const vec3_t pos2,
                                    const vec2_t uv0,  const vec2_t uv1,  const vec2_t uv2,
                                    vec3_t tangent, vec3_t bitangent )
{
  float du1, du2;
  float dv1, dv2;
  float dx1, dx2;
  float dy1, dy2;
  float dz1, dz2;

  du1 = uv1[0] - uv0[0];
  du2 = uv2[0] - uv0[0];
  dv1 = uv1[1] - uv0[1];
  dv2 = uv2[1] - uv0[1];

  if ( du1 * dv2 < du2 * dv1 )
  {
    dx1 = pos1[0] - pos0[0];
    dx2 = pos2[0] - pos0[0];
    tangent[0]   = dx2 * dv1 - dx1 * dv2;
    bitangent[0] = dx1 * du2 - dx2 * du1;

    dy1 = pos1[1] - pos0[1];
    dy2 = pos2[1] - pos0[1];
    tangent[1]   = dy2 * dv1 - dy1 * dv2;
    bitangent[1] = dy1 * du2 - dy2 * du1;

    dz1 = pos1[2] - pos0[2];
    dz2 = pos2[2] - pos0[2];
    tangent[2]   = dv1 * dz2 - dv2 * dz1;
    bitangent[2] = du2 * dz1 - du1 * dz2;
  }
  else
  {
    dx1 = pos1[0] - pos0[0];
    dx2 = pos2[0] - pos0[0];
    tangent[0]   = dx1 * dv2 - dx2 * dv1;
    bitangent[0] = dx2 * du1 - dx1 * du2;

    dy1 = pos1[1] - pos0[1];
    dy2 = pos2[1] - pos0[1];
    tangent[1]   = dy1 * dv2 - dy2 * dv1;
    bitangent[1] = dy2 * du1 - dy1 * du2;

    dz1 = pos1[2] - pos0[2];
    dz2 = pos2[2] - pos0[2];
    tangent[2]   = dv2 * dz1 - dv1 * dz2;
    bitangent[2] = du1 * dz2 - du2 * dz1;
  }

  Vec3Normalize( tangent );
  Vec3Normalize( bitangent );
}

static void TangentSpaceCalcTBForTriangleFromSources( const TangentSources_t *sources,
                                                      int i0, int i1, int i2,
                                                      vec3_t tangent, vec3_t bitangent )
{
  const float *uv0  = (const float *)MulAdd( (char *)sources->uv,  sources->uvStride,  i0 );
  const float *uv1  = (const float *)MulAdd( (char *)sources->uv,  sources->uvStride,  i1 );
  const float *uv2  = (const float *)MulAdd( (char *)sources->uv,  sources->uvStride,  i2 );
  const float *pos0 = (const float *)MulAdd( (char *)sources->pos, sources->posStride, i0 );
  const float *pos1 = (const float *)MulAdd( (char *)sources->pos, sources->posStride, i1 );
  const float *pos2 = (const float *)MulAdd( (char *)sources->pos, sources->posStride, i2 );

  TangentSpaceCalcTBForTriangle( pos0, pos1, pos2, uv0, uv1, uv2, tangent, bitangent );
}

static float TangentSpaceAngleBetweenVectors( const vec3_t a, const vec3_t b )
{
  float dot = Vec3Dot( a, b );

  if ( dot <= -1.0f )
    return -(float)Q_PI;

  if ( dot >= 1.0f )
    return (float)Q_PI;

  return acos( dot );
}

static void TangentSpaceCalcTriangleAngles( const TangentSources_t *sources,
                                            int i0, int i1, int i2, float angles[3] )
{
  const float *v0 = (const float *)MulAdd( (char *)sources->pos, sources->posStride, i0 );
  const float *v1 = (const float *)MulAdd( (char *)sources->pos, sources->posStride, i1 );
  const float *v2 = (const float *)MulAdd( (char *)sources->pos, sources->posStride, i2 );
  vec3_t edge01, edge12, edge20;

  VectorSubtract( v0, v1, edge01 );
  VectorSubtract( v1, v2, edge12 );
  VectorSubtract( v2, v0, edge20 );

  Vec3Normalize( edge01 );
  Vec3Normalize( edge12 );
  Vec3Normalize( edge20 );

  angles[0] = TangentSpaceAngleBetweenVectors( edge20, edge01 );
  angles[1] = TangentSpaceAngleBetweenVectors( edge01, edge12 );
  angles[2] = TangentSpaceAngleBetweenVectors( edge12, edge20 );
}

void TangentSpaceGenerate( const TangentSources_t *sources, int vertCount,
                           const unsigned short *indices, int indexCount )
{
  char *t, *b, *n;
  int i, j;
  vec3_t tangent, temp;
  float angles[3];
  int i0, i1, i2;

#line 161
  Assert( sources );
#line 162
  Assert( indices );
#line 163
  Assert( vertCount <= MAX_TANGENT_SPACE_VERTS );

  for ( i = 0; i < vertCount; i++ )
  {
    VectorClear( (float *)MulAdd( (char *)sources->tangent,   sources->tangentStride,   i ) );
    VectorClear( (float *)MulAdd( (char *)sources->bitangent, sources->bitangentStride, i ) );
  }

  for ( j = 0; j < indexCount; j += 3 )
  {
    i0 = indices[j];
    i1 = indices[j + 1];
    i2 = indices[j + 2];

#line 180
    Assert( i0 >= 0 && i0 < vertCount );
#line 181
    Assert( i1 >= 0 && i1 < vertCount );
#line 182
    Assert( i2 >= 0 && i2 < vertCount );

    TangentSpaceCalcTBForTriangleFromSources( sources, i0, i1, i2, tangent, temp );
    TangentSpaceCalcTriangleAngles( sources, i0, i1, i2, angles );

    TangentSpaceAccumulate( angles[0], tangent, (char *)sources->tangent,   sources->tangentStride,   i0 );
    TangentSpaceAccumulate( angles[1], tangent, (char *)sources->tangent,   sources->tangentStride,   i1 );
    TangentSpaceAccumulate( angles[2], tangent, (char *)sources->tangent,   sources->tangentStride,   i2 );

    TangentSpaceAccumulate( angles[0], temp,    (char *)sources->bitangent, sources->bitangentStride, i0 );
    TangentSpaceAccumulate( angles[1], temp,    (char *)sources->bitangent, sources->bitangentStride, i1 );
    TangentSpaceAccumulate( angles[2], temp,    (char *)sources->bitangent, sources->bitangentStride, i2 );
  }

  t = (char *)sources->tangent;
  b = (char *)sources->bitangent;
  n = (char *)sources->normal;

  for ( i = 0; i < vertCount; i++ )
  {
    VectorMA( (float *)t, -Vec3Dot( (float *)t, (float *)n ), (float *)n, (float *)t );

    if ( Vec3Normalize( (float *)t ) < 0.001f )
    {
      Vec3Cross( (float *)b, (float *)n, (float *)t );
      if ( Vec3Normalize( (float *)t ) < 0.001f )
        PerpendicularVector( (float *)n, (float *)t );
    }

    Vec3Cross( (float *)n, (float *)t, temp );

    if ( Vec3Dot( temp, (float *)b ) < 0.0f )
      VectorNegate( temp, (float *)b );
    else
      VectorCopy( temp, (float *)b );

    t += sources->tangentStride;
    b += sources->bitangentStride;
    n += sources->normalStride;
  }
}

} // extern "C"
