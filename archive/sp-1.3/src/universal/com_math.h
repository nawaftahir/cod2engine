#pragma once

#include "math.h"

#ifdef _MSC_VER
#define TU_STATIC inline
#else
#define TU_STATIC static inline
#endif

#ifndef EXTERN_C
#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif
#endif

#ifndef COM_MATH_SINCOS_ONLY	// the splines files have their own vector types
#if defined(__cplusplus) && !defined(NDEBUG) && !defined(COD2RADIANT)
#include "assertive.h"
#endif

typedef unsigned char byte;

typedef float vec_t;

typedef vec_t vec2_t[2];
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];

typedef int fixed4_t;
typedef int fixed8_t;
typedef int fixed16_t;

typedef struct orientation_t
{
	float origin[3];
	float axis[3][3];
} orientation_t;

#if defined(_MSC_VER) && defined(__cplusplus)	// GCC and C files would keep a copy everywhere
static const float fourOver255 = 4.0f / 255.0f;	// the editor keeps an unused copy in the files that name it
#endif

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

#ifdef COD2SP
#define IS_NAN( x ) ( ( *(int *)&( x ) & 0x7f800000 ) == 0x7f800000 )
#else // !COD2SP
#ifdef GFX_TOOLS
#define IS_NAN(x) ((*(int *)&(x) & 0x7f800000) == 0x7f800000)
#else
#define IS_NAN isnan
#endif
#endif // COD2SP

// gcc has a double M_PI in math.h, Visual C++ has none
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// angle indexes
#define PITCH               0       // up / down
#define YAW                 1       // left / right
#define ROLL                2       // fall over

#define DEG2RAD( a ) ( ( ( a ) * M_PI ) / 180.0F )
#define RAD2DEG( a ) ( ( ( a ) * 180.0f ) / M_PI )

#define DEGINRAD  ( 180.0f / M_PI ) // degrees in one radian
#define RADINDEG  ( M_PI / 180.0f ) // radian in one degree

#define Square( x ) ( ( x ) * ( x ) )

// scales by one single-precision constant
#define ANGLE2SHORT( x )  ( (int)( ( x ) * ( 65536.0f / 360.0f ) ) & 65535 )
#define SHORT2ANGLE( x )  ( ( x ) * ( 360.0f / 65536.0f ) )

#define SnapVector( v ) {v[0] = ( (int)( v[0] ) ); v[1] = ( (int)( v[1] ) ); v[2] = ( (int)( v[2] ) );}


#ifndef TU_STATIC
#endif

// Scalar helpers.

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

/*
==============
I_sqrt
==============
*/
#if defined(__cplusplus) && !defined(COD2RADIANT)	// the editor has no copy of it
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
#if defined(DEDICATED) || (!defined(NDEBUG) && !defined(GFX_DLL))
	if ( x >= 0 )
	{
		return y;
	}

	return z;
#else
	return x >= 0 ? y : z;
#endif
}

/*
==============
I_side
==============
*/
TU_STATIC int I_side(const float x)
{
	return x >= 0.0f;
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

/*
==============
I_fsign
==============
*/
TU_STATIC float I_fsign(const float val)
{
	return I_fsel(val, 1.0f, -1.0f);
}

/*
==============
FloatAsInt
==============
*/
#ifdef __cplusplus
#ifdef COD2MAP	// not used
TU_STATIC int FloatAsInt(const float &f)
{
	return *(const int *)&f;
}
#endif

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

#if !defined(NDEBUG) && defined(__cplusplus)
#ifdef GFX_TOOLS
TU_STATIC int I_fround(const float x);
#endif
/*
==============
Q_rint
==============
*/
TU_STATIC int Q_rint(const float in)
{
#ifdef GFX_TOOLS
	return I_fround(in);
#else
	return (int)floor(in + 0.5f);
#endif
}
#endif

/*
==============
I_clamp
==============
*/
TU_STATIC int I_clamp(const int val, const int min, const int max)
{
#if defined(COD2MAP) && defined(__cplusplus)
#line 370
	assert( min < max );
#endif
#ifdef GFX_DLL
#ifdef GFX_TOOLS
#line 370 "e:\\projects\\cod2src\\src\\universal\\com_math.h"
	assert( min < max );
#endif
#endif
#if defined(GFX_DLL) || (defined(COD2MAP) && defined(__cplusplus))
	if (val < min)
		return min;
	if (val > max)
		return max;
	return val;
#elif defined(COD2MAP)
	return I_sel(min - val, min, I_min(max, val));
#else
	return I_sel(min - val, min, I_sel(val - max, max, val));
#endif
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
#if defined(DEDICATED) || (!defined(NDEBUG) && !defined(GFX_DLL))
	return -2 * FloatIsNegative(x) + 1;
#else
	const float f = x;
	return -2 * (*(const int *)&f < 0) + 1;
#endif
}

#ifndef DEDICATED
/*
==============
FastCeil
==============
*/
TU_STATIC int const FastCeil(const float x)
{
#if defined(_MSC_VER) && defined(NDEBUG) && !defined(GFX_DLL)
	// fistp rounds to nearest; 0.5 - 2^-30 sends non-integers up and keeps
	// exact integers in place
	const double bias = 0.5 - 1.0 / (1 << 30);
	int result;

	__asm fld x
	__asm fadd bias
	__asm fistp result

	return result;
#else
	return (int)ceil(x);
#endif
}
#endif

/*
==============
lerp
==============
*/
TU_STATIC float lerp(float from, float to, float t)
{
	return (1 - t) * from + to * t;
}

#ifndef COD2RADIANT	// not in the editor
#ifndef W32_CLIENT	// nor in the client
TU_STATIC byte ClampByte(const int i)
{
	return I_clamp(i, 0, 255);
}
#endif
#endif

TU_STATIC int I_ClampNonNegative(int value)
{
	return value & ~(value >> 31);
}

#ifdef __cplusplus
/*
==============
ClampFloat
==============
*/
TU_STATIC float ClampFloat(float x, float min, float max)
{
#if defined(EFFECTSED) || defined(COD2MAP)
#line 397
	assert(min < max);
#endif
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
#ifdef _MSC_VER
	// fistp rounds to nearest; the bias sends exact halves up
	const double bias = 1.0 / (1 << 30);
	int result;

	__asm fld x
	__asm fadd bias
	__asm fistp result

	return result;
#else
	return (int)floor(x + 0.5f);
#endif
}

#ifdef DEDICATED	// the server has it after I_fround
TU_STATIC int const FastCeil(const float x)
{
	return (int)ceil(x);
}
#endif

/*
==============
I_ffloor

==============
*/
TU_STATIC int I_ffloor(const float x)
{
#ifdef _MSC_VER
	// fistp rounds to nearest; 0.5 - 2^-30 sends non-integers down and keeps
	// exact integers in place
	const double bias = 0.5 - 1.0 / (1 << 30);
	int result;

	__asm fld x
	__asm fsub bias
	__asm fistp result

	return result;
#else
	return (int)floor(x);
#endif
}

#if !defined(NDEBUG) && !defined(COD2RADIANT) && !defined(GFX_DLL)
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

#ifndef FAST_CEIL
// FastCeil as a macro: the original has no separate function for it
#define FAST_CEIL(dst, x) { const double bias = 0.5 - 1.0 / (1 << 30); int result; __asm fld x __asm fadd bias __asm { fistp result } dst = result; }
#endif

#endif

/*
==============
FastSinCos
==============
*/
TU_STATIC void FastSinCos(const float value, float *pSin, float *pCos)
{
#ifdef _MSC_VER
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
#else
	*pSin = sin(value);
	*pCos = cos(value);
#endif
}

#ifndef COM_MATH_SINCOS_ONLY
/*
==============
SinCos
==============
*/
TU_STATIC void SinCos(double value, double *pSin, double *pCos)
{
#ifdef _MSC_VER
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
#else
	*pSin = sin(value);
	*pCos = cos(value);
#endif
}

#if defined(COD2RAD) || defined(COD2RADIANT)
// the light compiler and the editor pass the value last
TU_STATIC void SinCos(double *pSin, double *pCos, double value)
{
#ifdef _MSC_VER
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
#else
	*pSin = sin(value);
	*pCos = cos(value);
#endif
}
#endif

// Vector helpers, same rule; this block follows the scalar one.

EXTERN_C int VecNCompareCustomEpsilon( const float *v0, const float *v1, float epsilon, int coordCount );
#include "com_vector.h"

void SnapAngles(vec3_t angles);
void RoundFloatArray(vec3_t x, vec3_t y);
void TransposeMatrix( const vec3_t matrix[3], vec3_t transpose[3] );
void RotatePoint( vec3_t point, const vec3_t matrix[3] );
void CreateRotationMatrix( const vec3_t angles, vec3_t matrix[3] );
float randomf();
float crandom();
void GaussianRandom( float *f0, float *f1 );
void PointInCircleFromUniformDeviates( float radiusDeviate, float yawDeviate, float *point );
void PointOnSphereFromUniformDeviates( float heightDeviate, float yawDeviate, float *point );
void PointOnHemisphereFromUniformDeviates( float heightDeviate, float yawDeviate, float *point );
void SpiralPointsInCircle( int count, float *points, int stride );
void SpiralPointsOnHemisphere( int count, float *points, int stride );
void SpiralPointsOnSphere( int count, float *points, int stride );
float LinearTrack( float tgt, float cur, float rate, float deltaTime );
float LinearTrackAngle( float tgt, float cur, float rate, float deltaTime );
float DiffTrack( float tgt, float cur, float rate, float deltaTime );
float DiffTrackAngle( float tgt, float cur, float rate, float deltaTime );
float GraphGetValueFromFraction( int knotCount, const float (*knots)[2], float fraction );
int Q_log2( int val );
float Q_acos( float c );
signed char ClampChar( int i );
signed short ClampShort( int i );
byte DirToByte( const vec3_t dir );
void ByteToDir( const int b, vec3_t dir );
EXTERN_C float Vec3Distance( const vec3_t v1, const vec3_t v2 );
EXTERN_C float Vec3DistanceSq( const vec3_t p1, const vec3_t p2 );
float DistSqToSegment( const vec3_t p, const vec3_t start, const vec3_t dir, float length );
float Vec2Distance( const vec2_t v1, const vec2_t v2 );
float Vec2DistanceSq( const vec2_t p1, const vec2_t p2 );
EXTERN_C void Vec3Cross( const vec3_t v0, const vec3_t v1, vec3_t cross );
EXTERN_C int Vec3MajorAxis( const vec3_t v );
EXTERN_C void Vec3ProjectionCoords( const vec3_t normal, int *i, int *j );
EXTERN_C vec_t Vec3Normalize( vec3_t v );
EXTERN_C vec_t Vec2Normalize( vec3_t v );
vec_t Vec4Normalize( vec4_t v );
EXTERN_C vec_t Vec3NormalizeTo( const vec3_t v, vec3_t out );
vec_t Vec2NormalizeTo( const vec2_t v, vec2_t out );
int Vec3PackUnitVec( const vec3_t v );
void Vec3UnpackUnitVec( int packed, vec3_t v );
float Vec3MaxComponent( const vec3_t v );
void Vec3Rotate( const vec3_t in, const vec3_t mat[3], vec3_t out );
void Vec3RotateTranspose( const vec3_t in, const vec3_t matrix[3], vec3_t out );
void RotatePointAroundVector( vec3_t dst, const vec3_t dir, const vec3_t point, float degrees );
void AxisFromForwardYaw( vec3_t axis[3], float yaw );
EXTERN_C void MakeNormalVectors( const vec3_t forward, vec3_t right, vec3_t up );
float vectoyaw( const vec3_t vec );
vec_t vectosignedyaw( vec3_t vec );
float vectopitch( const vec3_t vec );
float vectosignedpitch( const vec3_t vec );
EXTERN_C void vectoangles( const vec3_t vec, vec3_t angles );
void vectosignedangles( const vec3_t vec, vec3_t angles );
EXTERN_C void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
void YawVectors( const float yaw, vec3_t forward, vec3_t right );
#if defined(COD2RAD) || defined(COD2RADIANT)	// built from an older revision: result first
EXTERN_C void PerpendicularVector( vec3_t dst, const vec3_t src );
#else
EXTERN_C void PerpendicularVector( const vec3_t src, vec3_t dst );
#endif
void PlaneNormalFromPoints( const vec3_t p0, const vec3_t p1, const vec3_t p2, vec3_t normal );
EXTERN_C void ProjectPointOntoVector( const vec3_t point, const vec3_t start, const vec3_t end, vec3_t out );
float PointToLineDistSq( const vec3_t point, const vec3_t start, const vec3_t end );
EXTERN_C float PointToBoxDistSq( const vec3_t pt, const vec3_t mins, const vec3_t maxs );
void AxisClear( vec3_t axis[3] );
EXTERN_C void MatrixIdentity44( float out[4][4] );
EXTERN_C void MatrixSet44( float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale );
EXTERN_C void MatrixMultiply( const float in1[3][3], const float in2[3][3], float out[3][3] );
void MatrixMultiplyInPlace( const float in1[3][3], float inout[3][3] );
void MatrixMultiply34( const float in1[3][4], const float in2[3][4], float out[3][4] );
EXTERN_C void MatrixMultiply43( const float in1[4][3], const float in2[4][3], float out[4][3] );
EXTERN_C void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] );
EXTERN_C void MatrixTranspose( const float in[3][3], float out[3][3] );
EXTERN_C void MatrixTranspose44( const float in[4][4], float out[4][4] );
EXTERN_C void MatrixInverse( const float in1[3][3], float out[3][3] );
EXTERN_C void MatrixInverseOrthogonal43( const float in[4][3], float out[4][3] );
EXTERN_C void MatrixInverse44( const float *mat, float *dst );
EXTERN_C void MatrixTransformVector( const vec3_t in1, const vec3_t in2[3], vec3_t out );
EXTERN_C void MatrixTransformVector44( const vec4_t in, const float mat[4][4], vec4_t out );
void MatrixTransposeTransformVector( const vec3_t in1, const vec3_t in2[3], vec3_t out );
void MatrixTransformVector43( const vec3_t in1, const float in2[4][3], vec3_t out );
void MatrixTransposeTransformVector43( const vec3_t in1, const float in2[4][3], vec3_t out );
void MatrixTransformVector43Equals( vec3_t inout, const float in2[4][3] );
void VectorAngleMultiply( vec2_t vec, float angle );
void QuatMultiply( const float *in1, const float *in2, float *out );
void QuatInverse( const vec4_t in, vec4_t out );
void QuatToAxis( const vec4_t quat, vec3_t axis[3] );
float QuatAxisLengthSq( const vec4_t q );
float SinSquaredDeg( float angle );
float QuatDiffAxisLengthSq( const vec4_t a, const vec4_t b );
float RotationToYaw( const vec2_t rot );
void PitchToQuat( float pitch, vec4_t quat );
void QuatFromYaw( float angle, vec4_t quat );
void RollToQuat( float roll, vec4_t quat );
void AngleAxisToQuat( float angle, const vec3_t axis, vec4_t quat );
void MatrixRotationX( vec3_t m[3], float angle );
void MatrixRotationY( vec3_t m[3], float angle );
void MatrixRotationZ( vec3_t m[3], float angle );
EXTERN_C void InfinitePerspectiveMatrix( float mtx[4][4], float fov_x, float fov_y, float zNear );
EXTERN_C void OrthographicMatrix( float mtx[4][4], float width, float height, float depth );
EXTERN_C void MatrixForViewer( float mtx[4][4], const vec3_t origin, const vec3_t axis[3] );
unsigned int ColorBytesFromRGB( float r, float g, float b );
unsigned int ColorBytesFromRGBA( float r, float g, float b, float a );
float ColorNormalize( const vec3_t in, vec3_t out );
float AngleMod( float a );
float LerpAngle( float from, float to, float frac );
float AngleSubtract( float a1, float a2 );
void AnglesSubtract( const vec3_t v1, const vec3_t v2, vec3_t v3 );
float AngleNormalize360( float angle );
float AngleNormalize180( float angle );
float AngleNormalize360Accurate( float angle );
float AngleNormalize180Accurate( float angle );
float AngleDelta( float angle1, float angle2 );
float RadiusFromBounds( const vec3_t mins, const vec3_t maxs );
float RadiusFromBounds2D( const vec2_t mins, const vec2_t maxs );
void ExtendBounds( vec3_t mins, vec3_t maxs, const vec3_t offset );
void ExpandBoundsToWidth( vec3_t mins, vec3_t maxs );
void ShrinkBoundsToHeight( vec3_t mins, vec3_t maxs );
EXTERN_C void ClearBounds( vec3_t mins, vec3_t maxs );
EXTERN_C void ClearBounds2D( vec2_t mins, vec2_t maxs );
EXTERN_C void AddPointToBounds( const vec3_t v, vec3_t mins, vec3_t maxs );
EXTERN_C void AddPointToBounds2D( const vec2_t v, vec2_t mins, vec2_t maxs );
EXTERN_C int PointInBounds( const vec3_t v, const vec3_t mins, const vec3_t maxs );
int PointInBounds2D( const vec2_t v, const vec2_t mins, const vec2_t maxs );
EXTERN_C int BoundsOverlap( const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2 );
int BoundsOverlap2D( const vec2_t mins1, const vec2_t maxs1, const vec2_t mins2, const vec2_t maxs2 );
EXTERN_C int BoundsOverlapEpsilon( const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2, float epsilon );
int BoundsOverlapEpsilon2D( const vec2_t mins1, const vec2_t maxs1, const vec2_t mins2, const vec2_t maxs2, float epsilon );
EXTERN_C void ExpandBounds( const vec3_t addedmins, const vec3_t addedmaxs, vec3_t mins, vec3_t maxs );
void ExpandBounds2D( const vec2_t addedmins, const vec2_t addedmaxs, vec2_t mins, vec2_t maxs );
EXTERN_C void GetRotatedBounds( const vec3_t baseBounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t rotatedBounds[2] );
void TransformBoundsExpand( const vec3_t bounds[2], const vec3_t origin, const vec3_t axis[3], vec3_t out[2] );
void AxisIdentity( vec3_t axis[3] );
EXTERN_C void AxisCopy( const vec3_t in[3], vec3_t out[3] );
void AxisTranspose( const vec3_t in[3], vec3_t out[3] );
EXTERN_C void AxisTransformVector( const vec3_t axes[3], float x, float y, float z, vec3_t out );
EXTERN_C void AnglesToAxis( const vec3_t angles, vec3_t axis[3] );
EXTERN_C void YawToAxis( float yaw, vec3_t axis[3] );
EXTERN_C void AxisToAngles( vec3_t axis[3], vec3_t angles );
EXTERN_C void AxisToSignedAngles( const vec3_t axis[3], vec3_t angles );
EXTERN_C int IntersectPlanes( const float **plane, vec3_t xyz );
EXTERN_C void SnapPointToIntersectingPlanes( const float **planes, vec3_t xyz, float snapGrid, float snapEpsilon );
EXTERN_C void SnapPointToPlanes( const vec4_t *planes, int planeCount, vec3_t xyz, float snapGrid, float snapEpsilon );
int WindingContainsCoplanarPoint( const vec3_t *verts, int vertCount, const vec3_t normal, const vec3_t point );
EXTERN_C int PlaneFromPoints( vec4_t plane, const vec3_t a, const vec3_t b, const vec3_t c );
void ProjectPointOnPlane( const vec3_t p, const vec3_t normal, vec3_t dst );
EXTERN_C void SetPlaneSignbits( struct cplane_s *out );
EXTERN_C int BoxOnPlaneSide( const vec3_t emins, const vec3_t emaxs, struct cplane_s *p );
int IsPosInsideArc( const vec3_t point, float posRadius, const vec3_t center, float arcRadius, float arcAngle0, float arcAngle1, float arcHalfHeight );
int BoxDistSqrdExceeds( const vec3_t absmin, const vec3_t absmax, const vec3_t org, float fogOpaqueDistSqrd );
EXTERN_C float Q_round( float x );
float Vec3ScaleToUnitMax( const vec3_t v, vec3_t out );
void VectorRotate( const vec3_t vIn, const vec3_t vRotation, vec3_t out );
void VectorRotateAroundOrigin( const vec3_t point, const vec3_t angles, const vec3_t origin, vec3_t out );
void SphericalToCartesian( vec3_t out, float radius, float angle );
float PitchForYawOnNormal( const float fYaw, const vec3_t normal );
void Rand_Init( int seed );
float flrand( float min, float max );
int irand( int min, int max );
void ConvertMatToQuat( const vec3_t mat[3], vec4_t out );
void SinCosDegrees( float angle, float *pSin, float *pCos );
EXTERN_C float SnapFloatBits( float f, int tolerance, int bits );
float SnapFloatToGrid( float value, float grid, float epsilon );
#endif
