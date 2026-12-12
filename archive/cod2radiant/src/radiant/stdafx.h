#pragma once
#define VC_EXTRALEAN
// MFC header routines omit frames; game routines retain them.
#pragma optimize("y", on)
#include <math.h>
#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>
#include <afxdlgs.h>
#pragma optimize("y", off)
#include "../src/universal/com_math.h"
char *va(const char *format, ...);
int Q_stricmp(const char *s1, const char *s2);
#include "../src/universal/splines/splines.h"
#include "MainFrm.h"
#include <afxtempl.h>
#include "qe3.h"

extern CArray<SelFace, const SelFace &> g_SelectedFaces;
int VecNCompareCustomEpsilon(const float *v0, const float *v1, float epsilon, int coordCount);
TU_STATIC int Vec3CompareEpsilon(const vec3_t v1, const vec3_t v2)
{
	return VecNCompareCustomEpsilon(v1, v2, 0.001f, 3);
}
TU_STATIC void Vec2Avg(const vec2_t a, const vec2_t b, vec2_t out)
{
	out[0] = (a[0] + b[0]) * 0.5f;
	out[1] = (a[1] + b[1]) * 0.5f;
}
// a + (b - a) * t per component of a 4-vector
TU_STATIC void Vec4Lerp(const float *a, const float *b, float *out, float t)
{
	out[0] = (b[0] - a[0]) * t + a[0];
	out[1] = (b[1] - a[1]) * t + a[1];
	out[2] = (b[2] - a[2]) * t + a[2];
	out[3] = (b[3] - a[3]) * t + a[3];
}
TU_STATIC void Byte4Set(unsigned char *p, unsigned char a, unsigned char b, unsigned char c, unsigned char d)
{
	p[2] = b;
	p[1] = a;
	p[0] = c;
	p[3] = d;
}
// RTTI .?AVAbstractFileWrapper@@; the slot 0 name is unknown, it is named after its first body 0x00467df0
class AbstractFileWrapper
{
public:
	AbstractFileWrapper();
	virtual void Printf(const char *fmt, ...) = 0;
};
// RTTI .?AVMemoryFileWrapper@@, vtable 0x0054ebb0
class MemoryFileWrapper : public AbstractFileWrapper
{
public:
	MemoryFileWrapper(CFile *file) { m_file = file; }
	void Printf(const char *fmt, ...)
	{
		char buf[0x4000];
		va_list args;

		va_start(args, fmt);
		int len = _vsnprintf(buf, sizeof(buf), fmt, args);
		if (len > 0)
			m_file->Write(buf, len);
	}
	CFile *m_file;
};
// RTTI .?AVNormalFileWrapper@@, vtable 0x0054e52c
class NormalFileWrapper : public AbstractFileWrapper
{
public:
	NormalFileWrapper(FILE *file);
	void Printf(const char *fmt, ...);
	FILE *fp;
};
