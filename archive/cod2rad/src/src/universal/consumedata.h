#pragma once

// readers for binary files; each one moves pos past the value

/*
==============
ConsumeShort
==============
*/
inline short ConsumeShort(const byte **pos)
{
	union { byte b[2]; short s; } u;

	memcpy(u.b, *pos, sizeof(u.b));
	*pos += sizeof(u.b);
	return u.s;
}

/*
==============
ConsumeUShort
==============
*/
inline unsigned short ConsumeUShort(const byte **pos)
{
	union { byte b[2]; unsigned short s; } u;

	memcpy(u.b, *pos, sizeof(u.b));
	*pos += sizeof(u.b);
	return u.s;
}

/*
==============
ConsumeInt
==============
*/
inline int ConsumeInt(const byte **pos)
{
	union { byte b[4]; int i; } u;

	memcpy(u.b, *pos, sizeof(u.b));
	*pos += sizeof(u.b);
	return u.i;
}

/*
==============
ConsumeFloat
==============
*/
inline float ConsumeFloat(const byte **pos)
{
	union { byte b[4]; float f; } u;

	memcpy(u.b, *pos, sizeof(u.b));
	*pos += sizeof(u.b);
	return u.f;
}
