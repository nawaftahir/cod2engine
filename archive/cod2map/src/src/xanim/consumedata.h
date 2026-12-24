#pragma once

#include <string.h>

inline short XModelDataReadShort(const unsigned char **pos)
{
	union
	{
		unsigned char b[2];
		short s;
	} u;
	memcpy(u.b, *pos, sizeof(u.b));
	*pos += sizeof(u.b);
	return u.s;
}

inline unsigned short XModelDataReadUnsignedShort(const unsigned char **pos)
{
	unsigned short value;

	memcpy(&value, *pos, sizeof(value));
	*pos += sizeof(value);

	return value;
}

inline int XModelDataReadInt(const unsigned char **pos)
{
	int value = *(const int *)*pos;
	*pos += 4;
	return value;
}

inline float XModelDataReadFloat(const unsigned char **pos)
{
	union
	{
		unsigned char b[4];
		float f;
	} u;
	memcpy(u.b, *pos, sizeof(u.b));
	*pos += sizeof(u.b);
	return u.f;
}
