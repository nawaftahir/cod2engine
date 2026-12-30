// Inline vec2, vec3, vec4 and byte4 helpers. Included by com_math.h.
#pragma once

#define DotProduct Vec3Dot	// the Quake III names
#define VectorCompare Vec3Compare

/*
==============
Vector2Clear
==============
*/
TU_STATIC void Vector2Clear(vec2_t v)
{
	v[0] = 0;
	v[1] = 0;
}

/*
==============
Vector2Set
==============
*/
TU_STATIC void Vector2Set(vec2_t v, const float x, const float y)
{
	v[0] = x;
	v[1] = y;
}

/*
==============
Vector2Copy
==============
*/
TU_STATIC void Vector2Copy(const vec2_t a, vec2_t b)
{
	b[0] = a[0];
	b[1] = a[1];
}

#ifdef COD2MAP
TU_STATIC void Vector2Negate(const vec2_t a, vec2_t b)
{
	b[0] = -a[0];
	b[1] = -a[1];
}
#endif

#ifdef COD2MAP
TU_STATIC void Vec2Inverse(vec2_t v)
{
	v[0] = -v[0];
	v[1] = -v[1];
}
#endif

/*
==============
Vector2Add
==============
*/
TU_STATIC void Vector2Add(const vec2_t a, const vec2_t b, vec2_t c)
{
	c[0] = a[0] + b[0];
	c[1] = a[1] + b[1];
}

/*
==============
Vector2Subtract
==============
*/
TU_STATIC void Vector2Subtract(const vec2_t a, const vec2_t b, vec2_t c)
{
	c[0] = a[0] - b[0];
	c[1] = a[1] - b[1];
}

#ifdef COD2MAP
TU_STATIC void Vec2Avg(const vec2_t a, const vec2_t b, vec2_t sum)
{
	sum[0] = (a[0] + b[0]) * 0.5f;
	sum[1] = (a[1] + b[1]) * 0.5f;
}
#endif

#ifdef COD2MAP
TU_STATIC void Vec2LerpFrom(const vec2_t from, const vec2_t to, float frac, vec2_t out)
{
	out[0] = (to[0] - from[0]) * frac + from[0];
	out[1] = (to[1] - from[1]) * frac + from[1];
}
#endif

/*
==============
Vec2Scale
==============
*/
TU_STATIC void Vec2Scale(const vec2_t v, const float s, vec2_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
}

#ifdef COD2MAP
TU_STATIC void Vec2Mul(const vec2_t a, const vec2_t b, vec2_t o)
{
	o[0] = a[0] * b[0];
	o[1] = a[1] * b[1];
}
#endif

/*
==============
VectorMA2
==============
*/
TU_STATIC void VectorMA2(const vec2_t v, const float s, const vec2_t b, vec2_t o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
}

#ifdef COD2MAP
TU_STATIC void Vec2MadMad(const vec2_t start, float scale0, const vec2_t dir0, float scale1, const vec2_t dir1, vec2_t out)
{
	out[0] = start[0] + scale0 * dir0[0] + scale1 * dir1[0];
	out[1] = start[1] + scale0 * dir0[1] + scale1 * dir1[1];
}
#endif

/*
==============
Dot2Product
==============
*/
TU_STATIC float Dot2Product(const vec2_t a, const vec2_t b)
{
	return a[0] * b[0] + a[1] * b[1];
}

/*
==============
Vector2Compare
==============
*/
TU_STATIC bool Vector2Compare(const vec2_t v1, const vec2_t v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1];
}

/*
==============
Vec2Multiply
==============
*/
#ifdef VEC2MULTIPLY_EXTERN
float Vec2Multiply(const vec2_t v);
#else
TU_STATIC float Vec2Multiply(const vec2_t v)
{
	return v[0] * v[0] + v[1] * v[1];
}
#endif

/*
==============
Vec2Length
==============
*/
TU_STATIC vec_t Vec2Length(const vec2_t v)
{
#if defined(NDEBUG) || defined(DEDICATED) || defined(GFX_DLL) || defined(COD2MAP)
	return I_sqrt(v[0] * v[0] + v[1] * v[1]);
#else
	return sqrt(v[0] * v[0] + v[1] * v[1]);
#endif
}

#ifdef COD2MAP
TU_STATIC void Vec2NormalizeFast(vec2_t v)
{
	const float invLength = I_rsqrt(v[0] * v[0] + v[1] * v[1]);
	v[0] = v[0] * invLength;
	v[1] = v[1] * invLength;
}
#endif

#ifdef COD2MAP
TU_STATIC int Vec2CompareCustomEpsilon(const float *a, const float *b, float epsilon)
{
	return VecNCompareCustomEpsilon(a, b, epsilon, 2);
}
#endif

/*
==============
VectorClear
==============
*/
TU_STATIC void VectorClear(vec3_t v)
{
	v[0] = 0;
	v[1] = 0;
	v[2] = 0;
}

/*
==============
VectorSet
==============
*/
TU_STATIC void VectorSet(vec3_t v, const float x, const float y, const float z)
{
	v[0] = x;
	v[1] = y;
	v[2] = z;
}

/*
==============
VectorCopy
==============
*/
TU_STATIC void VectorCopy(const vec3_t a, vec3_t b)
{
	b[0] = a[0];
	b[1] = a[1];
	b[2] = a[2];
}

/*
==============
Vec3CopyOrClear
==============
*/
TU_STATIC void Vec3CopyOrClear(const vec3_t in, vec3_t out)
{
	if (in)
		VectorCopy(in, out);
	else
		VectorClear(out);
}

/*
==============
VectorNegate
==============
*/
TU_STATIC void VectorNegate(const vec3_t a, vec3_t b)
{
	b[0] = -a[0];
	b[1] = -a[1];
	b[2] = -a[2];
}

/*
==============
VectorInverse
==============
*/
TU_STATIC void VectorInverse(vec3_t v)
{
	v[0] = -v[0];
	v[1] = -v[1];
	v[2] = -v[2];
}

/*
==============
VectorAdd
==============
*/
TU_STATIC void VectorAdd(const vec3_t a, const vec3_t b, vec3_t c)
{
	c[0] = a[0] + b[0];
	c[1] = a[1] + b[1];
	c[2] = a[2] + b[2];
}

/*
==============
VectorSubtract
==============
*/
TU_STATIC void VectorSubtract(const vec3_t a, const vec3_t b, vec3_t c)
{
	c[0] = a[0] - b[0];
	c[1] = a[1] - b[1];
	c[2] = a[2] - b[2];
}

/*
==============
Vec3Avg
==============
*/
TU_STATIC void Vec3Avg(const vec3_t a, const vec3_t b, vec3_t sum)
{
	sum[0] = (a[0] + b[0]) * 0.5f;
	sum[1] = (a[1] + b[1]) * 0.5f;
	sum[2] = (a[2] + b[2]) * 0.5f;
}

/*
==============
Vec3LerpFrom
==============
*/
TU_STATIC void Vec3LerpFrom(const vec3_t from, const vec3_t to, float frac, vec3_t out)
{
	out[0] = from[0] + (to[0] - from[0]) * frac;
	out[1] = from[1] + (to[1] - from[1]) * frac;
	out[2] = from[2] + (to[2] - from[2]) * frac;
}

/*
==============
VectorScale
==============
*/
TU_STATIC void VectorScale(const vec3_t v, const float s, vec3_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
	o[2] = s * v[2];
}

/*
==============
Vec3Mul
==============
*/
TU_STATIC void Vec3Mul(const vec3_t a, const vec3_t b, vec3_t o)
{
	o[0] = a[0] * b[0];
	o[1] = a[1] * b[1];
	o[2] = a[2] * b[2];
}

/*
==============
VectorMA
==============
*/
TU_STATIC void VectorMA(const vec3_t v, const float s, const vec3_t b, vec3_t o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
	o[2] = v[2] + s * b[2];
}

#ifdef COD2MAP
TU_STATIC void Vec3MadMad(const vec3_t start, float scale0, const vec3_t dir0, float scale1, const vec3_t dir1, vec3_t out)
{
	out[0] = start[0] + scale0 * dir0[0] + scale1 * dir1[0];
	out[1] = start[1] + scale0 * dir0[1] + scale1 * dir1[1];
	out[2] = start[2] + scale0 * dir0[2] + scale1 * dir1[2];
}
#endif

/*
==============
Vec3Dot
==============
*/
TU_STATIC float Vec3Dot(const vec3_t a, const vec3_t b)
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

/*
==============
Vec3Compare
==============
*/
TU_STATIC bool Vec3Compare(const vec3_t v1, const vec3_t v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1] && v1[2] == v2[2];
}

/*
==============
Vec3LengthSq
==============
*/
TU_STATIC vec_t Vec3LengthSq(const vec3_t v)
{
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
}

/*
==============
Vec3Length
==============
*/
TU_STATIC vec_t Vec3Length(const vec3_t v)
{
#if defined(NDEBUG) || defined(DEDICATED) || defined(GFX_DLL) || defined(COD2MAP)
	return I_sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
#else
	return sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
#endif
}

#ifdef COD2MAP
TU_STATIC void Vec3NormalizeFast(vec3_t v)
{
	const float invLength = I_rsqrt(Vec3LengthSq(v));
	v[0] = v[0] * invLength;
	v[1] = v[1] * invLength;
	v[2] = v[2] * invLength;
}
#endif

#ifndef NDEBUG
// for asserts
TU_STATIC int Vec3IsNormalized(const vec3_t v)
{
#ifdef GFX_TOOLS
	return fabs(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] - 1.0f) < 0.002f;
#else
	if ( I_fabs(Vec3LengthSq(v) - 1.0f) < 0.0020000001f )
		return 1;

	return 0;
#endif
}
#endif

#ifdef COD2MAP
TU_STATIC int Vec3IsNormalizedEpsilon(const vec3_t v, float epsilon)
{
	const float lengthSq = Vec3LengthSq(v);
	return I_fabs(lengthSq - 1.0f) < epsilon;
}
#endif

#ifdef COD2MAP
TU_STATIC int Vec3IsOrthogonal(const vec3_t v0, const vec3_t v1)
{
	if ( I_fabs(Vec3Dot(v0, v1)) < 0.001f )
		return 1;

	return 0;
}
#endif

#ifdef COD2MAP
TU_STATIC int Vec3CompareEpsilon(const float *a, const float *b)
{
	return VecNCompareCustomEpsilon(a, b, 0.001f, 3);
}
#endif

#ifdef COD2MAP
TU_STATIC int Vec3CompareCustomEpsilon(const float *a, const float *b, float epsilon)
{
	return VecNCompareCustomEpsilon(a, b, epsilon, 3);
}
#endif

#ifdef COD2MAP
TU_STATIC void Perp2D(const vec3_t in, vec3_t out)
{
	VectorSet(out, in[1], -in[0], 0);
}
#endif

/*
==============
Vector4Clear
==============
*/
TU_STATIC void Vector4Clear(vec4_t v)
{
	v[0] = 0;
	v[1] = 0;
	v[2] = 0;
	v[3] = 0;
}

/*
==============
Vector4Set
==============
*/
TU_STATIC void Vector4Set(vec4_t v, const float x, const float y, const float z, const float w)
{
	v[0] = x;
	v[1] = y;
	v[2] = z;
	v[3] = w;
}

/*
==============
VectorCopy4
==============
*/
TU_STATIC void VectorCopy4(const vec4_t a, vec4_t b)
{
	b[0] = a[0];
	b[1] = a[1];
	b[2] = a[2];
	b[3] = a[3];
}

/*
==============
Vec4Scale
==============
*/
TU_STATIC void Vec4Scale(const vec4_t v, const float s, vec4_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
	o[2] = s * v[2];
	o[3] = s * v[3];
}

TU_STATIC void Vec4Negate(const vec4_t a, vec4_t b)
{
	b[0] = -a[0];
	b[1] = -a[1];
	b[2] = -a[2];
	b[3] = -a[3];
}

/*
==============
Vec4Add
==============
*/
TU_STATIC void Vec4Add(const vec4_t a, const vec4_t b, vec4_t c)
{
	c[0] = a[0] + b[0];
	c[1] = a[1] + b[1];
	c[2] = a[2] + b[2];
	c[3] = a[3] + b[3];
}

/*
==============
VectorSubtract4
==============
*/
TU_STATIC void VectorSubtract4(const vec4_t a, const vec4_t b, vec4_t c)
{
	c[0] = a[0] - b[0];
	c[1] = a[1] - b[1];
	c[2] = a[2] - b[2];
	c[3] = a[3] - b[3];
}

#ifndef COD2RADIANT	// the editor has its own
TU_STATIC void Vec4Lerp(const vec4_t from, const vec4_t to, const float frac, vec4_t result)
{
	result[0] = from[0] + (to[0] - from[0]) * frac;
	result[1] = from[1] + (to[1] - from[1]) * frac;
	result[2] = from[2] + (to[2] - from[2]) * frac;
	result[3] = from[3] + (to[3] - from[3]) * frac;
}
#endif

#ifdef COD2MAP	// the map compiler has it before VectorScale4
/*
==============
DotProduct4
==============
*/
TU_STATIC float DotProduct4(const vec4_t a, const vec4_t b)
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}
#endif

/*
==============
VectorScale4
==============
*/
#ifndef W32_CLIENT
TU_STATIC void VectorScale4(const vec4_t v, const float s, vec4_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
	o[2] = s * v[2];
	o[3] = s * v[3];
}
#else
#define VectorScale4(v, s, o) ((o)[0] = (s) * (v)[0], (o)[1] = (s) * (v)[1], (o)[2] = (s) * (v)[2], (o)[3] = (s) * (v)[3])
#endif

#ifndef COD2MAP
/*
==============
DotProduct4
==============
*/
TU_STATIC float DotProduct4(const vec4_t a, const vec4_t b)
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}
#endif

TU_STATIC void Vec4Mul(const vec4_t a, const vec4_t b, vec4_t out)
{
	out[0] = a[0] * b[0];
	out[1] = a[1] * b[1];
	out[2] = a[2] * b[2];
	out[3] = a[3] * b[3];
}

/*
==============
VectorMA4
==============
*/
TU_STATIC void VectorMA4(const vec4_t v, const float s, const vec4_t b, vec4_t o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
	o[2] = v[2] + s * b[2];
	o[3] = v[3] + s * b[3];
}

#ifndef COD2RADIANT	// not in the editor
TU_STATIC void Vec4Inverse(vec4_t v)
{
	v[0] = -v[0];
	v[1] = -v[1];
	v[2] = -v[2];
	v[3] = -v[3];
}
#endif

/*
==============
Vec4Compare
==============
*/
TU_STATIC bool Vec4Compare(const vec4_t v1, const vec4_t v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1] && v1[2] == v2[2] && v1[3] == v2[3];
}

/*
==============
Byte4Copy
==============
*/
TU_STATIC void Byte4Copy(const unsigned char *from, unsigned char *to)
{
	*(int *)to = *(const int *)from;
}

/*
==============
Vec4LengthSq
==============
*/
TU_STATIC vec_t Vec4LengthSq(const vec4_t v)
{
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
}

#ifdef COD2SP
#define Vec2LengthSq( v ) Vec2Multiply( v )
#else // !COD2SP
vec_t Vec2LengthSq( const vec2_t v );
#endif // COD2SP
bool Vec4IsNormalized(const vec4_t v);
TU_STATIC vec_t Vec4Length(const vec4_t v)
{
	return I_sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
}

#ifndef COD2RADIANT	// not in the editor
#ifndef W32_CLIENT	// nor in the client
TU_STATIC int Vec4CompareCustomEpsilon(const float *a, const float *b, float epsilon)
{
	return VecNCompareCustomEpsilon(a, b, epsilon, 4);
}
#endif
#endif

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

#ifndef COD2RADIANT	// not in the editor
#ifndef W32_CLIENT	// nor in the client
TU_STATIC void Byte4SwapRedBlue(const unsigned char *in, unsigned char *out)
{
	Byte4SetRgba(out, in[0], in[1], in[2], in[3]);
}
#endif
#endif

TU_STATIC unsigned int Byte4PackBgra(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
	unsigned char color[4];
	color[2] = r;
	color[1] = g;
	color[0] = b;
	color[3] = a;
	return *(unsigned int *)color;
}

#ifndef COD2RADIANT	// the editor has its own
TU_STATIC void Byte4Set(unsigned char *to, unsigned char x, unsigned char y, unsigned char z, unsigned char w)
{
	to[0] = x;
	to[1] = y;
	to[2] = z;
	to[3] = w;
}
#endif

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

TU_STATIC void Byte4UnpackRgba(const byte *from, vec4_t to)
{
	to[0] = from[0] * (1.0f / 255.0f);
	to[1] = from[1] * (1.0f / 255.0f);
	to[2] = from[2] * (1.0f / 255.0f);
	to[3] = from[3] * (1.0f / 255.0f);
}

TU_STATIC void Byte4UnpackBgra(const byte *from, vec4_t to)
{
	to[0] = from[2] * (1.0f / 255.0f);
	to[1] = from[1] * (1.0f / 255.0f);
	to[2] = from[0] * (1.0f / 255.0f);
	to[3] = from[3] * (1.0f / 255.0f);
}

TU_STATIC void Byte4PackVertexColor(const float *from, unsigned char *to)
{
	to[2] = I_max(0, I_min(255, I_fround(from[0] * 255.0f)));
	to[1] = I_max(0, I_min(255, I_fround(from[1] * 255.0f)));
	to[0] = I_max(0, I_min(255, I_fround(from[2] * 255.0f)));
	to[3] = I_max(0, I_min(255, I_fround(from[3] * 255.0f)));
}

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

#if !defined(COD2RADIANT) && (!defined(W32_CLIENT) || defined(ANIM_LERP))	// the client has it in xanim.cpp only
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
#endif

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

TU_STATIC float FloatLerp(float from, float to, float frac)
{
	return (to - from) * frac + from;
}

#if !defined(COD2RADIANT) && (!defined(W32_CLIENT) || defined(ANIM_LERP))	// the client has it in xanim.cpp only
TU_STATIC void Vec3MadVec3Lerp(const float *from, float scale, const float *to1, const float *to2, float frac, float *out)
{
	out[0] = from[0] + FloatLerp(to1[0], to2[0], frac) * scale;
	out[1] = from[1] + FloatLerp(to1[1], to2[1], frac) * scale;
	out[2] = from[2] + FloatLerp(to1[2], to2[2], frac) * scale;
}
#endif

TU_STATIC void Short2CopyAsVec2(const short *from, float *to)
{
	to[0] = (float)from[0];
	to[1] = (float)from[1];
}

#if defined(GFX_DLL) || defined(COD2RAD)
inline void Vec2Lerp(const vec2_t start, const vec2_t end, float fraction, vec2_t endpos)
{
	endpos[0] = start[0] + fraction * (end[0] - start[0]);
	endpos[1] = start[1] + fraction * (end[1] - start[1]);
}
#endif

inline void Vec3Lerp(const vec3_t start, const vec3_t end, float fraction, vec3_t endpos)
{
	endpos[0] = start[0] + fraction * (end[0] - start[0]);
	endpos[1] = start[1] + fraction * (end[1] - start[1]);
	endpos[2] = start[2] + fraction * (end[2] - start[2]);
}
