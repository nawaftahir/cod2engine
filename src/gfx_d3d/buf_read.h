#pragma once

extern "C" int VecNCompareCustomEpsilon(const float *v0, const float *v1, float epsilon, int coordCount);
inline int Vec3CompareEpsilon(const vec3_t a, const vec3_t b)
{
	return VecNCompareCustomEpsilon(a, b, EQUAL_EPSILON, 3);
}
template<typename T>
T Buf_Read(const byte **pos);
#define BUF_READ_SPEC(T) \
template<> T Buf_Read<T>(const byte **pos) \
{ \
	union \
	{ \
		T value; \
		byte bytes[sizeof(T)]; \
	} u; \
	memcpy(u.bytes, *pos, sizeof(T)); \
	*pos += sizeof(T); \
	return u.value; \
}
BUF_READ_SPEC(short)
BUF_READ_SPEC(unsigned short)
BUF_READ_SPEC(float)
