#pragma once


















TU_STATIC void Vector2Clear(vec2_t v)
{
	v[0] = 0;
	v[1] = 0;
}


TU_STATIC void Vector2Set(vec2_t v, const float x, const float y)
{
	v[0] = x;
	v[1] = y;
}


TU_STATIC void Vector2Copy(const vec2_t a, vec2_t b)
{
	b[0] = a[0];
	b[1] = a[1];
}


TU_STATIC void Vector2Negate(const vec2_t a, vec2_t b)
{
	b[0] = -a[0];
	b[1] = -a[1];
}


TU_STATIC void Vec2Inverse(vec2_t v)
{
	v[0] = -v[0];
	v[1] = -v[1];
}


TU_STATIC void Vector2Add(const vec2_t a, const vec2_t b, vec2_t c)
{
	c[0] = a[0] + b[0];
	c[1] = a[1] + b[1];
}


TU_STATIC void Vector2Subtract(const vec2_t a, const vec2_t b, vec2_t c)
{
	c[0] = a[0] - b[0];
	c[1] = a[1] - b[1];
}


TU_STATIC void Vec2Avg(const vec2_t a, const vec2_t b, vec2_t sum)
{
	sum[0] = (a[0] + b[0]) * 0.5f;
	sum[1] = (a[1] + b[1]) * 0.5f;
}


TU_STATIC void Vec2Lerp(const vec2_t from, const vec2_t to, float frac, vec2_t out)
{
	out[0] = (to[0] - from[0]) * frac + from[0];
	out[1] = (to[1] - from[1]) * frac + from[1];
}


TU_STATIC void Vec2Scale(const vec2_t v, const float s, vec2_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
}


TU_STATIC void Vec2Mul(const vec2_t a, const vec2_t b, vec2_t o)
{
	o[0] = a[0] * b[0];
	o[1] = a[1] * b[1];
}


TU_STATIC void VectorMA2(const vec2_t v, const float s, const vec2_t b, vec2_t o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
}


TU_STATIC void Vec2MadMad(const vec2_t start, float scale0, const vec2_t dir0, float scale1, const vec2_t dir1, vec2_t out)
{
	out[0] = start[0] + scale0 * dir0[0] + scale1 * dir1[0];
	out[1] = start[1] + scale0 * dir0[1] + scale1 * dir1[1];
}


TU_STATIC float Dot2Product(const vec2_t a, const vec2_t b)
{
	return a[0] * b[0] + a[1] * b[1];
}


TU_STATIC bool Vector2Compare(const vec2_t v1, const vec2_t v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1];
}


TU_STATIC float Vec2Multiply(const vec2_t v)
{
	return v[0] * v[0] + v[1] * v[1];
}


TU_STATIC vec_t Vec2Length(const vec2_t v)
{
	return I_sqrt(v[0] * v[0] + v[1] * v[1]);
}


TU_STATIC void Vec2NormalizeFast(vec2_t v)
{
	const float invLength = I_rsqrt(v[0] * v[0] + v[1] * v[1]);
	v[0] = v[0] * invLength;
	v[1] = v[1] * invLength;
}


TU_STATIC int Vec2CompareEpsilon(const float *a, const float *b, float epsilon)
{
	return VecNCompareCustomEpsilon(a, b, epsilon, 2);
}


TU_STATIC void VectorClear(vec3_t v)
{
	v[0] = 0;
	v[1] = 0;
	v[2] = 0;
}


TU_STATIC void VectorSet(vec3_t v, const float x, const float y, const float z)
{
	v[0] = x;
	v[1] = y;
	v[2] = z;
}


TU_STATIC void VectorCopy(const vec3_t a, vec3_t b)
{
	b[0] = a[0];
	b[1] = a[1];
	b[2] = a[2];
}


TU_STATIC void Vec3CopyOrClear(const vec3_t in, vec3_t out)
{
	if (in)
		VectorCopy(in, out);
	else
		VectorClear(out);
}


TU_STATIC void VectorNegate(const vec3_t a, vec3_t b)
{
	b[0] = -a[0];
	b[1] = -a[1];
	b[2] = -a[2];
}


TU_STATIC void VectorInverse(vec3_t v)
{
	v[0] = -v[0];
	v[1] = -v[1];
	v[2] = -v[2];
}


TU_STATIC void VectorAdd(const vec3_t a, const vec3_t b, vec3_t c)
{
	c[0] = a[0] + b[0];
	c[1] = a[1] + b[1];
	c[2] = a[2] + b[2];
}


TU_STATIC void VectorSubtract(const vec3_t a, const vec3_t b, vec3_t c)
{
	c[0] = a[0] - b[0];
	c[1] = a[1] - b[1];
	c[2] = a[2] - b[2];
}


TU_STATIC void Vec3Avg(const vec3_t a, const vec3_t b, vec3_t sum)
{
	sum[0] = (a[0] + b[0]) * 0.5f;
	sum[1] = (a[1] + b[1]) * 0.5f;
	sum[2] = (a[2] + b[2]) * 0.5f;
}


inline void Vec3Lerp(const vec3_t start, const vec3_t end, float fraction, vec3_t endpos)
{
	endpos[0] = start[0] + fraction * (end[0] - start[0]);
	endpos[1] = start[1] + fraction * (end[1] - start[1]);
	endpos[2] = start[2] + fraction * (end[2] - start[2]);
}


TU_STATIC void VectorScale(const vec3_t v, const float s, vec3_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
	o[2] = s * v[2];
}


TU_STATIC void Vec3Mul(const vec3_t a, const vec3_t b, vec3_t o)
{
	o[0] = a[0] * b[0];
	o[1] = a[1] * b[1];
	o[2] = a[2] * b[2];
}


TU_STATIC void VectorMA(const vec3_t v, const float s, const vec3_t b, vec3_t o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
	o[2] = v[2] + s * b[2];
}


TU_STATIC void Vec3MadMad(const vec3_t start, float scale0, const vec3_t dir0, float scale1, const vec3_t dir1, vec3_t out)
{
	out[0] = start[0] + scale0 * dir0[0] + scale1 * dir1[0];
	out[1] = start[1] + scale0 * dir0[1] + scale1 * dir1[1];
	out[2] = start[2] + scale0 * dir0[2] + scale1 * dir1[2];
}


TU_STATIC float Vec3Dot(const vec3_t a, const vec3_t b)
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}


TU_STATIC bool Vec3Compare(const vec3_t v1, const vec3_t v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1] && v1[2] == v2[2];
}


TU_STATIC vec_t Vec3LengthSq(const vec3_t v)
{
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
}


TU_STATIC vec_t VectorLength(const vec3_t v)
{
	return I_sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}


TU_STATIC void Vec3NormalizeFast(vec3_t v)
{
	const float invLength = I_rsqrt(Vec3LengthSq(v));
	v[0] = v[0] * invLength;
	v[1] = v[1] * invLength;
	v[2] = v[2] * invLength;
}


TU_STATIC int Vec3IsNormalized(const vec3_t v)
{
	if ( I_fabs(Vec3LengthSq(v) - 1.0f) < 0.0020000001f )
		return 1;

	return 0;
}


TU_STATIC int Vec3IsNormalizedEpsilon(const vec3_t v, float epsilon)
{
	if ( I_fabs(Vec3LengthSq(v) - 1.0f) < epsilon )
		return 1;

	return 0;
}


TU_STATIC int Vec3IsOrthogonal(const vec3_t v0, const vec3_t v1)
{
	if ( I_fabs(Vec3Dot(v0, v1)) < 0.001f )
		return 1;

	return 0;
}


TU_STATIC int Vec3Equal(const float *a, const float *b)
{
	return VecNCompareCustomEpsilon(a, b, 0.001f, 3);
}


TU_STATIC int Vec3CompareEpsilon(const float *a, const float *b, float epsilon)
{
	return VecNCompareCustomEpsilon(a, b, epsilon, 3);
}


TU_STATIC void Perp2D(const vec3_t in, vec3_t out)
{
	VectorSet(out, in[1], -in[0], 0);
}


TU_STATIC void Vector4Clear(vec4_t v)
{
	v[0] = 0;
	v[1] = 0;
	v[2] = 0;
	v[3] = 0;
}


TU_STATIC void Vector4Set(vec4_t v, const float x, const float y, const float z, const float w)
{
	v[0] = x;
	v[1] = y;
	v[2] = z;
	v[3] = w;
}


TU_STATIC void VectorCopy4(const vec4_t a, vec4_t b)
{
	b[0] = a[0];
	b[1] = a[1];
	b[2] = a[2];
	b[3] = a[3];
}


TU_STATIC void Vec4Negate(const vec4_t a, vec4_t b)
{
	b[0] = -a[0];
	b[1] = -a[1];
	b[2] = -a[2];
	b[3] = -a[3];
}


TU_STATIC void VectorAdd4(const vec4_t a, const vec4_t b, vec4_t c)
{
	c[0] = a[0] + b[0];
	c[1] = a[1] + b[1];
	c[2] = a[2] + b[2];
	c[3] = a[3] + b[3];
}


TU_STATIC void VectorSubtract4(const vec4_t a, const vec4_t b, vec4_t c)
{
	c[0] = a[0] - b[0];
	c[1] = a[1] - b[1];
	c[2] = a[2] - b[2];
	c[3] = a[3] - b[3];
}


TU_STATIC void Vec4Lerp(const vec4_t from, const vec4_t to, float frac, vec4_t out)
{
	out[0] = (to[0] - from[0]) * frac + from[0];
	out[1] = (to[1] - from[1]) * frac + from[1];
	out[2] = (to[2] - from[2]) * frac + from[2];
	out[3] = (to[3] - from[3]) * frac + from[3];
}


TU_STATIC float DotProduct4(const vec4_t a, const vec4_t b)
{
	return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}

TU_STATIC void VectorScale4(const vec4_t v, const float s, vec4_t o)
{
	o[0] = s * v[0];
	o[1] = s * v[1];
	o[2] = s * v[2];
	o[3] = s * v[3];
}


TU_STATIC void Vec4Mul(const vec4_t a, const vec4_t b, vec4_t out)
{
	out[0] = a[0] * b[0];
	out[1] = a[1] * b[1];
	out[2] = a[2] * b[2];
	out[3] = a[3] * b[3];
}


TU_STATIC void VectorMA4(const vec4_t v, const float s, const vec4_t b, vec4_t o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
	o[2] = v[2] + s * b[2];
	o[3] = v[3] + s * b[3];
}


TU_STATIC void Vec4Inverse(vec4_t v)
{
	v[0] = -v[0];
	v[1] = -v[1];
	v[2] = -v[2];
	v[3] = -v[3];
}

inline bool Vector4Compare(const vec4_t v1, const vec4_t v2)
{
	return v1[0] == v2[0] && v1[1] == v2[1] && v1[2] == v2[2] && v1[3] == v2[3];
}


TU_STATIC void Byte4Copy(const unsigned char *from, unsigned char *to)
{
	*(int *)to = *(const int *)from;
}

TU_STATIC vec_t Vec4LengthSq(const vec4_t v)
{
	return v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3];
}


TU_STATIC vec_t Vec4Length(const vec4_t v)
{
	return I_sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
}


TU_STATIC int Vec4CompareEpsilon(const float *a, const float *b, float epsilon)
{
	return VecNCompareCustomEpsilon(a, b, epsilon, 4);
}
