#include "../qcommon/qcommon.h"
#include "../universal/com_math.h"
struct XModel;
#include "../EffectsCore/FxHelper.h"
#include "cg_local.h"

extern FxHelper *theFxHelper;

#define MAX_MARK_POLYS 1024

__declspec(align(128)) MarkPoly cg_markPolys[MAX_MARK_POLYS];
MarkPoly *cg_freeMarkPolys;
int markTotal;
__declspec(align(128)) GfxWorldVertex markVerts[1024];

// name from CoD4 com_pack
/*
===================
Byte4PackVertexColor
===================
*/
inline void Byte4PackVertexColor(const float *from, unsigned char *to)
{
	to[2] = (unsigned char)I_max(0, I_min(255, I_fround(from[0] * 255.0f)));
	to[1] = (unsigned char)I_max(0, I_min(255, I_fround(from[1] * 255.0f)));
	to[0] = (unsigned char)I_max(0, I_min(255, I_fround(from[2] * 255.0f)));
	to[3] = (unsigned char)I_max(0, I_min(255, I_fround(from[3] * 255.0f)));
}

/*
===================
CG_InitMarkPolys
===================
*/
void CG_InitMarkPolys(void)
{
	int i;
	MarkPoly *lasttrav;
	MarkPoly *trav;

	memset(cg_markPolys, 0, sizeof(cg_markPolys));
	cg->activeMarkPolys.nextMark = &cg->activeMarkPolys;
	cg->activeMarkPolys.prevMark = &cg->activeMarkPolys;
	cg_freeMarkPolys = cg_markPolys;
	trav = &cg_markPolys[1];
	lasttrav = &cg_markPolys[0];
	for (i = 0; i < MAX_MARK_POLYS - 1; i++)
	{
		lasttrav->nextMark = trav;
		lasttrav = trav;
		trav = trav + 1;
	}
}

/*
===================
CG_FreeMarkPoly
===================
*/
void CG_FreeMarkPoly(MarkPoly *le)
{
	if (!le->prevMark)
		Com_Error(ERR_DROP, "CG_FreeLocalEntity: not active");
	le->prevMark->nextMark = le->nextMark;
	le->nextMark->prevMark = le->prevMark;
	le->nextMark = cg_freeMarkPolys;
	cg_freeMarkPolys = le;
}

/*
===================
CG_LeastRecentlyDrawnMark
===================
*/
#line 84
MarkPoly *CG_LeastRecentlyDrawnMark(void)
{
	MarkPoly *markPoly;
	MarkPoly *oldest;

	assert(cg);
	assert(theFxHelper);

	oldest = cg->activeMarkPolys.prevMark;
	markPoly = cg->activeMarkPolys.prevMark;

	while (markPoly != &cg->activeMarkPolys)
	{
		assert(markPoly);
		if (markPoly->lastFrameDrawn < oldest->lastFrameDrawn)
			oldest = markPoly;
		markPoly = markPoly->prevMark;
	}
	return oldest;
}

/*
===================
CG_AllocMark
===================
*/
static MarkPoly *CG_AllocMark(void)
{
	MarkPoly *le;

	if (!cg_freeMarkPolys)
		CG_FreeMarkPoly(CG_LeastRecentlyDrawnMark());

	le = cg_freeMarkPolys;
	cg_freeMarkPolys = cg_freeMarkPolys->nextMark;

	memset(le, 0xbc, sizeof(*le));

	le->nextMark = cg->activeMarkPolys.nextMark;
	le->prevMark = &cg->activeMarkPolys;
	cg->activeMarkPolys.nextMark->prevMark = le;
	cg->activeMarkPolys.nextMark = le;
	return le;
}

/*
===================
CG_ImpactMark
===================
*/
#line 157
void CG_ImpactMark(MaterialHandle markMaterial, const vec_t *origin, const vec_t *dir, float orientation, const vec_t *color, float radius)
{
	vec3_t axis[3];
	vec3_t originalPoints[4];
	GfxColor nativeColor;
	int i;
	int j;
	int numFragments;
	GfxMarkFragment markFragments[384];
	GfxMarkFragment *markFragmentInstance;
	MarkPoly *mark;
	GfxWorldVertex *verts;

	assertMsg((radius > 0), "(radius) = %g", radius);

	// create the texture axis
	const float *normal = dir;
	Vec3NormalizeTo(normal, axis[0]);
	PerpendicularVector(axis[0], axis[1]);
	RotatePointAroundVector(axis[2], axis[0], axis[1], orientation);
	Vec3Cross(axis[0], axis[2], axis[1]);

	// create the full polygon
	for (i = 0; i < 3; i++)
	{
		originalPoints[0][i] = origin[i] - radius * axis[1][i] - radius * axis[2][i];
		originalPoints[1][i] = origin[i] + radius * axis[1][i] - radius * axis[2][i];
		originalPoints[2][i] = (axis[2][i] + axis[1][i]) * radius + origin[i];
		originalPoints[3][i] = radius * axis[2][i] + (origin[i] - radius * axis[1][i]);
	}

	// get the fragments
	numFragments = CL_MarkFragments(originalPoints, origin, axis, radius,
	                                1024, markVerts,
	                                384, markFragments,
	                                markMaterial);

	Byte4PackVertexColor(color, nativeColor.array);

	for (i = 0, markFragmentInstance = markFragments; i < numFragments; i++, markFragmentInstance++)
	{
		assertMsg((markFragmentInstance->lmapIndex >= 0 && markFragmentInstance->lmapIndex < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1))) || markFragmentInstance->lmapIndex == 31), "(markFragmentInstance->lmapIndex) = %i", markFragmentInstance->lmapIndex);
		assertMsg((markFragmentInstance->pointCount <= 3 + 6), "(markFragmentInstance->pointCount) = %i", markFragmentInstance->pointCount);

		verts = &markVerts[markFragmentInstance->firstPoint];
		for (j = 0; j < markFragmentInstance->pointCount; j++)
			Byte4Copy(nativeColor.array, verts[j].color.array);
		mark = CG_AllocMark();
		iassert(mark);
		VectorCopy(origin, mark->origin);
		mark->radius = radius;
		mark->mtlHandle = markFragmentInstance->markMaterial;
		mark->lmapIndex = markFragmentInstance->lmapIndex;
		mark->vertCount = markFragmentInstance->pointCount;
		mark->lastFrameDrawn = cg->clientFrame;
		memcpy(mark->verts, &markVerts[markFragmentInstance->firstPoint], markFragmentInstance->pointCount * sizeof(GfxWorldVertex));
	}
}

/*
===================
CG_AddMarks
===================
*/
#line 221
void CG_AddMarks(void)
{
	MarkPoly *markPoly;

	assert(Sys_IsMainThread());

	for (markPoly = cg->activeMarkPolys.nextMark; markPoly != &cg->activeMarkPolys; markPoly = markPoly->nextMark)
	{
		if (!theFxHelper->CullSphere(markPoly->origin, markPoly->radius, theFxHelper->mCamera.numPlanes))
		{
			markPoly->lastFrameDrawn = cg->clientFrame;
			CL_AddPolyToScene(markPoly->mtlHandle, markPoly->lmapIndex, markPoly->vertCount, markPoly->verts);
		}
	}
}
