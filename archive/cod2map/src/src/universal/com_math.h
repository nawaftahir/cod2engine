#pragma once
// COM_MATH_SINCOS_ONLY: the splines files take only FastSinCos (their q_shared.h has its own vector types)
#ifndef COM_MATH_SINCOS_ONLY

#include "math.h"
#ifdef __cplusplus
#define EXTERN_C extern "C"
#include "assertive.h"
#else
#define EXTERN_C extern
#endif

typedef unsigned char byte;

typedef float vec_t;

typedef vec_t vec2_t[2];
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];

typedef struct orientation_t
{
	float origin[3];
	float axis[3][3];
} orientation_t;


typedef int fixed4_t;
typedef int fixed8_t;
typedef int fixed16_t;

#ifdef __cplusplus
static const float fourOver255 = 4.0f / 255.0f;
#endif

EXTERN_C int VecNCompareCustomEpsilon(const float *v0, const float *v1, float epsilon, int coordCount);

#ifndef TU_STATIC
#define TU_STATIC inline   /* one COMDAT copy, in the first file that uses it */
#endif

/*
==============
I_fsel
==============
*/
TU_STATIC float I_fsel(const float x, const float y, const float z)
{
	return x >= 0.0f ? y : z;
}

/*
==============
I_sgn
==============
*/
TU_STATIC float I_sgn(const float x)
{
	return I_fsel(x, 1.0, -1.0);
}

/*
==============
I_fabs
==============
*/
TU_STATIC float I_fabs(const float value)
{
	return fabs(value);
}

/*
==============
I_rsqrt
==============
*/
TU_STATIC float I_rsqrt(const float number)
{
	long i;
	float x2, y;
	const float threehalfs = 1.5F;

	x2 = number * 0.5F;
	y = number;
	i = *(long*)&y;                        // evil floating point bit level hacking
	i = 0x5f3759df - (i >> 1);               // what the fuck?
	y = *(float*)&i;
	y = y * (threehalfs - (x2 * y * y));   // 1st iteration
//	y  = y * ( threehalfs - ( x2 * y * y ) );   // 2nd iteration, this can be removed

	return y;
}

#ifdef __cplusplus
/*
==============
I_sqrt
==============
*/
TU_STATIC float I_sqrt(const float value)
{
	return sqrt(value);
}
#else
#define I_sqrt sqrt
#endif

/*
==============
I_sel
==============
*/
TU_STATIC int I_sel(const int x, const int y, const int z)
{
	if ( x >= 0 )
	{
		return y;
	}

	return z;
}

/*
==============
I_side
==============
*/
TU_STATIC int I_side(const float x)
{
	return x >= 0.0;
}

/*
==============
I_fmax
==============
*/
TU_STATIC float I_fmax(const float x, const float y)
{
	return I_fsel(x - y, x, y);
}

/*
==============
I_fmin
==============
*/
TU_STATIC float I_fmin(const float x, const float y)
{
	return I_fsel(y - x, x, y);
}

/*
==============
I_fround
==============
*/

/*
==============
I_max
==============
*/
TU_STATIC int I_max(const int x, const int y)
{
	return I_sel(x - y, x, y);
}

/*
==============
I_min
==============
*/
TU_STATIC int I_min(const int x, const int y)
{
	return I_sel(y - x, x, y);
}

/*
==============
I_fclamp
==============
*/
TU_STATIC float I_fclamp(const float val, const float min, const float max)
{
	return I_fsel(min - val, min, I_fsel(val - max, max, val));
}

#ifdef __cplusplus
/*
==============
FloatAsInt
==============
*/
TU_STATIC int FloatAsInt(const float &f)
{
	return *(const int *)&f;
}

TU_STATIC int FloatAsInt(const float *f)
{
	return *(const int *)f;
}

#endif

/*
==============
FloatIdentity
==============
*/
TU_STATIC float FloatIdentity(const float f)
{
	return f;
}

#ifdef __cplusplus
// float from its raw little-endian bits
TU_STATIC float FloatFromBits( int l )
{
	union
	{
		int i;
		float f;
	} dat;

	dat.i = l;
	return FloatIdentity( dat.f );
}
#endif

#ifdef __cplusplus
/*
==============
Q_rint
==============
*/
TU_STATIC int Q_rint(const float in)
{
	return (int)floor(in + 0.5f);
}
#endif

/*
==============
I_clamp
==============
*/
TU_STATIC int I_clamp(const int val, const int min, const int max)
{
	return I_sel(min - val, min, I_sel(val - max, max, val));
}

/*
==============
I_square
==============
*/
TU_STATIC float I_square(const float x)
{
	return x * x;
}

/*
==============
FloatIsNegative
==============
*/
TU_STATIC int const FloatIsNegative(const float x)
{
	return *(const int *)&x < 0;
}

/*
==============
FloatSign
==============
*/
TU_STATIC int const FloatSign(const float x)
{
	const float f = x;
	return -2 * (*(const int *)&f < 0) + 1;
}

/*
==============
FastCeil
==============
*/
TU_STATIC int const FastCeil(const float x)
{
	return (int)ceil(x);
}

/*
==============
lerp
==============
*/
TU_STATIC float lerp(float from, float to, float t)
{
	return (1 - t) * from + to * t;
}

/* unused here, original name unknown */
TU_STATIC byte ClampByte(const int i)
{
	if ( i < 0 )
		return 0;
	if ( i > 255 )
		return 255;
	return i;
}

TU_STATIC int I_ClampNonNegative(int value)
{
	return value & ~(value >> 31);
}

TU_STATIC float FloatLerp(float from, float to, float frac)
{
	return (to - from) * frac + from;
}

#ifdef __cplusplus
/*
==============
ClampFloat
==============
*/
TU_STATIC float ClampFloat(float x, float min, float max)
{
#line 397 "c:\\trees\\cod2src\\cod2map\\../src/universal/com_math.h"
	assert(min < max);
#line 246 "c:\\trees\\cod2src\\cod2map\\../src/universal/com_math.h"
	if (x < min)
		return min;
	if (x > max)
		return max;
	return x;
}
#endif

/*
==============
I_fround
==============
*/
TU_STATIC int I_fround(const float x)
{
	// fistp rounds to nearest; the bias sends exact halves up
	const double bias = 1.0 / (1 << 30);
	int result;

	__asm fld x
	__asm fadd bias
	__asm fistp result

	return result;
}

/*
==============
I_ffloor
==============
*/
TU_STATIC int I_ffloor(const float x)
{
	// fistp rounds to nearest; 0.5 - 2^-30 sends non-integers down
	const double bias = 0.5 - 1.0 / (1 << 30);
	int result;

	__asm fld x
	__asm fsub bias
	__asm fistp result

	return result;
}

/*
==============
I_fceil
==============
*/
TU_STATIC int I_fceil(const float x)
{
	// 0.5 - 2^-30 sends non-integers up
	const double bias = 0.5 - 1.0 / (1 << 30);
	int result;

	__asm fld x
	__asm fadd bias
	__asm fistp result

	return result;
}

#endif
#ifndef TU_STATIC
#define TU_STATIC inline   /* one COMDAT copy, in the first file that uses it */
#endif
/*
==============
FastSinCos
==============
*/
TU_STATIC void FastSinCos(const float value, float *pSin, float *pCos)
{
	// one fsincos; MSVC 7.1 never emits it from C
	__asm
	{
		push eax
		push ecx
		fld value
		fsincos
		mov ecx, pCos
		mov eax, pSin
		fstp dword ptr [ecx]
		fstp dword ptr [eax]
		pop ecx
		pop eax
	}
}
#ifndef COM_MATH_SINCOS_ONLY

/*
==============
SinCos
==============
*/
TU_STATIC void SinCos(double value, double *pSin, double *pCos)
{
	__asm
	{
		push eax
		push ecx
		fld value
		fsincos
		mov ecx, pCos
		mov eax, pSin
		fstp qword ptr [ecx]
		fstp qword ptr [eax]
		pop ecx
		pop eax
	}
}

EXTERN_C const vec2_t vec2_origin;
EXTERN_C const vec3_t vec3_origin;
EXTERN_C const vec4_t vec4_origin;
extern const vec4_t colorBlack;
extern const vec4_t colorRed;
extern const vec4_t colorGreen;
extern const vec4_t colorLtGreen;
extern const vec4_t colorBlue;
extern const vec4_t colorLtBlue;
extern const vec4_t colorYellow;
extern const vec4_t colorLtYellow;
extern const vec4_t colorMdYellow;
extern const vec4_t colorMagenta;
extern const vec4_t colorCyan;
extern const vec4_t colorLtCyan;
extern const vec4_t colorMdCyan;
extern const vec4_t colorDkCyan;
extern const vec4_t colorWhite;
extern const vec4_t colorLtGrey;
extern const vec4_t colorMdGrey;
extern const vec4_t colorDkGrey;
extern const vec4_t colorOrange;
extern const vec4_t colorLtOrange;

#define IS_NAN isnan

// angle indexes
#define PITCH               0       // up / down
#define YAW                 1       // left / right
#define ROLL                2       // fall over

#define DEG2RAD( a ) ( ( ( a ) * M_PI ) / 180.0F )
#define RAD2DEG( a ) ( ( ( a ) * 180.0f ) / M_PI )

#define DEGINRAD  57.29577951308232 // degrees in one radian
#define RADINDEG  0.017453292519943295 // radian in one degree

#define Square( x ) ( ( x ) * ( x ) )

// scales by one single-precision constant
#define ANGLE2SHORT( x )  ( (int)( ( x ) * ( 65536.0f / 360.0f ) ) & 65535 )
#define SHORT2ANGLE( x )  ( ( x ) * ( 360.0f / 65536.0f ) )

#define SnapVector( v ) {v[0] = ( (int)( v[0] ) ); v[1] = ( (int)( v[1] ) ); v[2] = ( (int)( v[2] ) );}

float Q_fabs( float f );
float Q_acos( float c );

#ifdef __cplusplus
float crandom();
void GaussianRandom( float *f0, float *f1 );
void PointInCircleFromUniformDeviates( float radiusDeviate, float yawDeviate, float *point );
void PointOnSphereFromUniformDeviates( float heightDeviate, float yawDeviate, float *point );
void PointOnHemisphereFromUniformDeviates( float heightDeviate, float yawDeviate, float *point );
void SpiralPointsInCircle( int count, float *points, int stride );
void UniformPointsOnHemisphere( int count, float *points, int stride );
void SpiralPointsOnSphere( int count, float *points, int stride );
float LinearTrack( float tgt, float cur, float rate, float deltaTime );
float LinearTrackAngle( float tgt, float cur, float rate, float deltaTime );
float GraphGetValueFromFraction( int knotCount, const float (*knots)[2], float fraction );
int Q_log2( int val );
float Vec3DistanceSqToSegment( const vec3_t p, const vec3_t start, const vec3_t dir, float length );
EXTERN_C void Vec3ProjectionCoords( const vec3_t normal, int *i, int *j );
int Vec3PackNormalized( const vec3_t v );
void Vec3UnpackUnitVec( int packed, vec3_t v );
float Vec3MaxComponent( const vec3_t v );
void RotatePointAroundVector( vec3_t dst, const vec3_t dir, const vec3_t point, float degrees );
void RotateAroundDirection( vec3_t axis[3], float yaw );
EXTERN_C void MakeNormalVectors( const vec3_t forward, vec3_t right, vec3_t up );
float vectosignedpitch( const vec3_t vec );
void vectosignedangles( const vec3_t value1, vec3_t angles );
EXTERN_C void PerpendicularVector( const vec3_t src, vec3_t dst );
void PlaneNormalFromPoints( const vec3_t p0, const vec3_t p1, const vec3_t p2, vec3_t normal );
float PointToLineDistSq( const vec3_t point, const vec3_t start, const vec3_t end );
void MatrixIdentity44( float out[4][4] );
void MatrixSet44( float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale );
void MatrixMultiplyEquals( const float in1[3][3], float inout[3][3] );
void MatrixMultiply34( const float in1[3][4], const float in2[3][4], float out[3][4] );
void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] );
void MatrixTranspose( const vec3_t in[3], vec3_t out[3] );
void MatrixTranspose44( const float in[4][4], float out[4][4] );
void MatrixInverse44( const float *mat, float *dst );
void MatrixTransformVector44( const vec4_t vec, const float mat[4][4], vec4_t out );
void MatrixTransformVector43Equals( vec3_t inout, const float in2[4][3] );
void QuatInverse( const vec4_t in, vec4_t out );
void QuatToAxis( const vec4_t quat, vec3_t axis[3] );
float QuatEigenTrace( const vec4_t q );
float AngleEigenTrace( float angle );
float QuatDiffAxisLengthSq( const vec4_t a, const vec4_t b );
void PitchToQuat( float angle, vec4_t quat );
void QuatFromYaw( float angle, vec4_t quat );
void RollToQuat( float angle, vec4_t quat );
void AngleAxisToQuat( float angle, const vec3_t axis, vec4_t quat );
void MatrixRotationX( vec3_t m[3], float angle );
void MatrixRotationY( vec3_t m[3], float angle );
void MatrixRotationZ( vec3_t m[3], float angle );
void InfinitePerspectiveMatrix( float mtx[4][4], float fovX, float fovY, float zNear );
void OrthographicMatrix( float mtx[4][4], float width, float height, float depth );
void MatrixForViewer( float mtx[4][4], const vec3_t origin, const vec3_t axis[3] );
unsigned int ColorBytes3( float r, float g, float b );
unsigned int ColorBytes4( float r, float g, float b, float a );
float NormalizeColor( const vec3_t v, vec3_t out );
void ExtendBounds( vec3_t mins, vec3_t maxs, const vec3_t delta );
EXTERN_C void ClearBounds2D( vec2_t mins, vec2_t maxs );
EXTERN_C int PointInBounds( const vec3_t v, const vec3_t mins, const vec3_t maxs );
int PointInBounds2D( const vec2_t v, const vec2_t mins, const vec2_t maxs );
EXTERN_C int BoundsOverlap( const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2 );
int BoundsOverlap2D( const vec2_t mins1, const vec2_t maxs1, const vec2_t mins2, const vec2_t maxs2 );
EXTERN_C int BoundsOverlapEpsilon( const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2, float epsilon );
int BoundsOverlapEpsilon2D( const vec2_t mins1, const vec2_t maxs1, const vec2_t mins2, const vec2_t maxs2, float epsilon );
void ExpandBounds2D( const vec2_t addedmins, const vec2_t addedmaxs, vec2_t mins, vec2_t maxs );
void GetRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t out[2] );
void ExpandRotatedBounds( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t out[2] );
void AxisIdentity( vec3_t axis[3] );
EXTERN_C void AxisCopy( const vec3_t in[3], vec3_t out[3] );
void AxisTransformVector( const vec3_t axis[3], float x, float y, float z, vec3_t out );
void AxisToSignedAngles( const vec3_t axis[3], vec3_t angles );
EXTERN_C void SnapPointToPlanes( const vec4_t *planes, int planeCount, vec3_t xyz, float snapGrid, float snapEpsilon );
int WindingContainsCoplanarPoint( const vec3_t *verts, int vertCount, const vec3_t normal, const vec3_t point );
EXTERN_C void SetPlaneSignbits( struct cplane_s *out );
int IsPosInsideArc( const vec3_t pos, float radius, const vec3_t arcOrigin, float thickness, float minYaw, float maxYaw, float halfHeight );
EXTERN_C float Q_round( float x );
float Vec3ScaleToUnitMax( const vec3_t v, vec3_t out );
void ConvertMatToQuat( const vec3_t mat[3], vec4_t out );
EXTERN_C float SnapFloatBits( float f, int tolerance, int bits );
#endif

#include "com_vector.h"

/*
==============
Byte4Copy
==============
*/
/*
==============
Byte4Compare
==============
*/
TU_STATIC bool Byte4Compare(const unsigned char *a, const unsigned char *b)
{
	return *(const int *)a == *(const int *)b;
}

TU_STATIC void Byte4SetRgba(unsigned char *out, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	out[2] = r;
	out[1] = g;
	out[0] = b;
	out[3] = a;
}

TU_STATIC void Byte4SetBgra(unsigned char *to, unsigned char red, unsigned char green, unsigned char blue, unsigned char alpha)
{
	to[0] = blue;
	to[1] = green;
	to[2] = red;
	to[3] = alpha;
}

TU_STATIC void Byte4SwapRedBlue(const unsigned char *in, unsigned char *out)
{
	Byte4SetRgba(out, in[0], in[1], in[2], in[3]);
}

TU_STATIC unsigned int Byte4PackBgra(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	unsigned char color[4];
	color[2] = r;
	color[1] = g;
	color[0] = b;
	color[3] = a;
	return *(unsigned int *)color;
}

TU_STATIC void Byte4Set(unsigned char *to, unsigned char x, unsigned char y, unsigned char z, unsigned char w)
{
	to[0] = x;
	to[1] = y;
	to[2] = z;
	to[3] = w;
}

/*
==============
Byte4PackRgba
==============
*/
TU_STATIC void Byte4PackRgba(const float *from, unsigned char *to)
{
	to[0] = I_max(0, I_min(255, I_fround(from[0] * 255.0f)));
	to[1] = I_max(0, I_min(255, I_fround(from[1] * 255.0f)));
	to[2] = I_max(0, I_min(255, I_fround(from[2] * 255.0f)));
	to[3] = I_max(0, I_min(255, I_fround(from[3] * 255.0f)));
}

/* unused here, original name unknown */
TU_STATIC void Byte4UnpackRgba(const byte *from, vec4_t to)
{
	to[0] = from[0] * (1.0f / 255.0f);
	to[1] = from[1] * (1.0f / 255.0f);
	to[2] = from[2] * (1.0f / 255.0f);
	to[3] = from[3] * (1.0f / 255.0f);
}

// client r_scene.cpp body; Mac com_vector.h:717
TU_STATIC void Byte4UnpackBgra(const byte *from, vec4_t to)
{
	to[0] = from[2] * (1.0f / 255.0f);
	to[1] = from[1] * (1.0f / 255.0f);
	to[2] = from[0] * (1.0f / 255.0f);
	to[3] = from[3] * (1.0f / 255.0f);
}

// client cg_marks_mp.cpp body; Mac com_vector.h:729
TU_STATIC void Byte4PackVertexColor(const float *from, unsigned char *to)
{
	to[2] = I_max(0, I_min(255, I_fround(from[0] * 255.0f)));
	to[1] = I_max(0, I_min(255, I_fround(from[1] * 255.0f)));
	to[0] = I_max(0, I_min(255, I_fround(from[2] * 255.0f)));
	to[3] = I_max(0, I_min(255, I_fround(from[3] * 255.0f)));
}

/* unused here, original name unknown */
TU_STATIC void Byte4UnpackBgr(const byte *from, vec3_t to)
{
	to[0] = from[2] * (1.0f / 255.0f);
	to[1] = from[1] * (1.0f / 255.0f);
	to[2] = from[0] * (1.0f / 255.0f);
}

TU_STATIC float ShortLerpAsVec(short from, short to, float frac)
{
	return (float)from + (float)(to - from) * frac;
}

TU_STATIC void Short2LerpAsVec2(const short *from, const short *to, float frac, float *out)
{
	out[0] = ShortLerpAsVec(from[0], to[0], frac);
	out[1] = ShortLerpAsVec(from[1], to[1], frac);
}

TU_STATIC void Vec2MadShort2Lerp(const float *from, float scale, const short *to1, const short *to2, float frac, float *out)
{
	out[0] = from[0] + ShortLerpAsVec(to1[0], to2[0], frac) * scale;
	out[1] = from[1] + ShortLerpAsVec(to1[1], to2[1], frac) * scale;
}

TU_STATIC void Vec4MadShort4Lerp(const float *from, float scale, const short *to1, const short *to2, float frac, float *out)
{
	out[0] = from[0] + ShortLerpAsVec(to1[0], to2[0], frac) * scale;
	out[1] = from[1] + ShortLerpAsVec(to1[1], to2[1], frac) * scale;
	out[2] = from[2] + ShortLerpAsVec(to1[2], to2[2], frac) * scale;
	out[3] = from[3] + ShortLerpAsVec(to1[3], to2[3], frac) * scale;
}

TU_STATIC void Vec2MadShort2(const float *from, float frac, const short *to, float *out)
{
	out[0] = from[0] + (float)to[0] * frac;
	out[1] = from[1] + (float)to[1] * frac;
}

TU_STATIC void Vec4MadShort4(const float *from, float frac, const short *to, float *out)
{
	out[0] = from[0] + (float)to[0] * frac;
	out[1] = from[1] + (float)to[1] * frac;
	out[2] = from[2] + (float)to[2] * frac;
	out[3] = from[3] + (float)to[3] * frac;
}

TU_STATIC void Short4ScaleAsVec4(short *from, float scale, float *to)
{
	to[0] = scale * from[0];
	to[1] = scale * from[1];
	to[2] = scale * from[2];
	to[3] = scale * from[3];
}

TU_STATIC void Vec3MadVec3Lerp(const float *from, float scale, const float *to1, const float *to2, float frac, float *out)
{
	out[0] = from[0] + FloatLerp(to1[0], to2[0], frac) * scale;
	out[1] = from[1] + FloatLerp(to1[1], to2[1], frac) * scale;
	out[2] = from[2] + FloatLerp(to1[2], to2[2], frac) * scale;
}

TU_STATIC void Short2CopyAsVec2(const short *from, float *to)
{
	to[0] = (float)from[0];
	to[1] = (float)from[1];
}

#ifdef __cplusplus
vec_t Vec2LengthSq( const vec2_t v );
void MatrixTransformVector(const vec3_t in1, const vec3_t in2[3], vec3_t out);
void MatrixTransformVector43(const vec3_t in1, const float in2[4][3], vec3_t out);
void MatrixTransposeTransformVector(const vec3_t in1, const vec3_t in2[3], vec3_t out);
void MatrixTransposeTransformVector43(const vec3_t in1, const float in2[4][3], vec3_t out);
void MatrixInverse(const float in1[3][3], float out[3][3]);
void MatrixMultiply( const float in1[3][3], const float in2[3][3], float out[3][3] );
EXTERN_C void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
EXTERN_C void AnglesToAxis( const vec3_t angles, vec3_t axis[3] );
EXTERN_C vec_t Vec2Normalize( vec3_t v );
EXTERN_C vec_t Vec3Normalize( vec3_t v );
vec_t Vec4Normalize( vec4_t v );
vec_t Vec2NormalizeTo( const vec2_t v, vec2_t out );
EXTERN_C vec_t Vec3NormalizeTo( const vec3_t v, vec3_t out );
EXTERN_C void Vec3Cross(const vec3_t v0, const vec3_t v1, vec3_t cross);
float AngleNormalize360( float angle );
float AngleNormalize180( float angle );
float AngleDelta( float angle1, float angle2 );
EXTERN_C int BoxOnPlaneSide( vec3_t emins, vec3_t emaxs, struct cplane_s *p );
float RadiusFromBounds( const vec3_t mins, const vec3_t maxs );
float RadiusFromBounds2D( const vec2_t mins, const vec2_t maxs );
void SnapAngles(vec3_t angles);
EXTERN_C void vectoangles( const vec3_t value1, vec3_t angles );
EXTERN_C void AxisToAngles( vec3_t axis[3], vec3_t angles );
float AngleMod( float a );
float AngleSubtract( float a1, float a2 );
vec_t vectosignedyaw(vec3_t vec);
int BoxDistSqrdExceeds(const vec3_t absmin, const vec3_t absmax, const vec3_t org, float fogOpaqueDistSqrd);
EXTERN_C float Vec3Distance(const vec3_t v1, const vec3_t v2);
EXTERN_C float Vec3DistanceSq(const vec3_t v1, const vec3_t v2);
float DiffTrack(float tgt, float cur, float rate, float deltaTime);
float DiffTrackAngle(float tgt, float cur, float rate, float deltaTime);
float AngleNormalize180Accurate(float angle);
float AngleNormalize360Accurate(float angle);
void VectorAngleMultiply( vec2_t v, float degrees );
float vectoyaw( const vec3_t vec );
float vectopitch( const vec3_t vec );
float PitchForYawOnNormal(const float fYaw, const vec3_t normal);
float Abs(const vec3_t v);
void YawVectors2D(const float yaw, vec2_t forward, vec2_t right);
void YawVectors(const float yaw, vec3_t forward, vec3_t right);
void ShrinkBoundsToHeight(vec3_t mins, vec3_t maxs);
EXTERN_C void ClearBounds( vec3_t mins, vec3_t maxs );
EXTERN_C void AddPointToBounds(const vec3_t v, vec3_t mins, vec3_t maxs);
EXTERN_C void AddPointToBounds2D(const vec2_t v, vec2_t mins, vec2_t maxs);
byte DirToByte(const vec3_t dir);
void ByteToDir(const int b, vec3_t dir);
void Rand_Init(int seed);
float flrand(float min, float max); float randomf();
int irand(int min, int max);
float RotationToYaw(const vec2_t rot);
void AxisTranspose(const float in[3][3], float out[3][3]);
void MatrixMultiply43(const float in1[4][3], const float in2[4][3], float out[4][3]);
void MatrixInverseOrthogonal43(const float in[4][3], float out[4][3]);
void ExpandBoundsToWidth(vec3_t mins, vec3_t maxs);
void YawToAxis(float yaw, vec3_t axis[3]);
void ProjectPointOnPlane(const vec3_t p, const vec3_t normal, vec3_t dst);
void RoundFloatArray(vec3_t x, vec3_t y);
void TransposeMatrix( const vec3_t matrix[3], vec3_t transpose[3] );
void RotatePoint( vec3_t point, const vec3_t matrix[3] );
void AnglesSubtract(const vec3_t v1, const vec3_t v2, vec3_t v3);
float Vec2DistanceSq(const vec2_t v1, const vec2_t v2);
float Vec2Distance(const vec2_t v1, const vec2_t v2);
void CreateRotationMatrix( const vec3_t angles, vec3_t matrix[3] );
bool Vec4IsNormalized(const vec4_t v);

EXTERN_C int PlaneFromPoints(vec4_t plane, const vec3_t a, const vec3_t b, const vec3_t c);
EXTERN_C void ExpandBounds(const vec3_t addedmins, const vec3_t addedmaxs, vec3_t mins, vec3_t maxs);
void AxisClear(vec3_t out[3]);
void SinCosDegrees(float angle, float *s, float *c);
void MatrixTransformVectorCols(const vec3_t in, const vec3_t mat[3], vec3_t out);
float PointToBoxDistSq(const vec3_t point, const vec3_t mins, const vec3_t maxs);
float SnapFloatToGrid(float value, float granularity, float epsilon);
EXTERN_C int IntersectPlanes(const float **plane, vec3_t xyz);
EXTERN_C void SnapPointToIntersectingPlanes(const float **planes, vec3_t xyz, float snapGrid, float snapEpsilon);
void VectorRotateAngles(const vec3_t vIn, const vec3_t vRotation, vec3_t out);
void VectorRotateAnglesAroundPoint(const vec3_t point, const vec3_t angles, const vec3_t origin, vec3_t out);
void Vec3Rotate(const vec3_t in, const vec3_t matrix[3], vec3_t out);
void SphericalToCartesian(vec3_t out, float radius, float angle);
float LerpAngle(float from, float to, float frac);

struct GfxPointVertex
{
	float xyz[3];
	unsigned char color[4];
};
#endif
#endif
