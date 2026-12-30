#ifdef COD2MAP
#include "../src/universal/q_shared.h"
#include "radassert.h"
#else
#include "../cod2rad/cod2rad.h"
#endif
#include "collvec.h"

#define radAssertVa(cond, flag, fmt, a1) RAD_ASSERT(cond, flag, va("%s\n\t%s", #cond, va(fmt, a1)))

#ifndef COD2MAP
char s_assertDisable_MakeCollisionVec;
#endif

static void MakeCollisionVec(const float *dir0, const float *dir1, const float *edgePt0, const float *apexPt,
	const float *edgePt1, float *out)
{
	double normal[3];
	double dist;
	double scale;
	double invScale;

	normal[0] = dir0[1] * dir1[2] - dir0[2] * dir1[1];
	normal[1] = dir0[2] * dir1[0] - dir0[0] * dir1[2];
	normal[2] = dir0[0] * dir1[1] - dir0[1] * dir1[0];

	dist = ((edgePt0[1] + edgePt1[1]) * normal[1] + (edgePt0[0] + edgePt1[0]) * normal[0] + (edgePt0[2] + edgePt1[2]) * normal[2]) * 0.5;
	scale = apexPt[1] * normal[1] + apexPt[0] * normal[0] + apexPt[2] * normal[2] - dist;

#line 16
	radAssertVa(scale > 0, s_assertDisable_MakeCollisionVec, "scale = %lg", scale);

	invScale = 1.0 / scale;
	out[0] = normal[0] * invScale;
	out[1] = normal[1] * invScale;
	out[2] = normal[2] * invScale;
	out[3] = dist * invScale;
}

void MakeCollisionVecs(const float *v0, const float *v1, const float *v2, const float *normal, float *svec, float *tvec)
{
	vec3_t d1;
	vec3_t d2;

	VectorSubtract(v1, v0, d1);
	VectorSubtract(v2, v0, d2);

	MakeCollisionVec(normal, d2, v0, v1, v2, svec);
	MakeCollisionVec(d1, normal, v0, v2, v1, tvec);
}
