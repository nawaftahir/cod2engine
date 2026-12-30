#ifdef COD2SP
#include "cg_local.h"
#include "../EffectsCore/FxHelper.h"
#else
#include "../qcommon/qcommon.h"
#include "../universal/com_math.h"
struct XModel;
#include "../EffectsCore/FxHelper.h"
#include "../cgame_mp/cg_local_mp.h"
#endif

extern FxHelper *theFxHelper;

#define MAX_MARK_POLYS 1024

#ifdef COD2SP
__declspec(align(128)) GfxWorldVertex markVerts[1024];
int cgmUnref34, marker_cg_marks, cgmUnref1; // original names unknown
MarkPoly *cg_freeMarkPolys;
__declspec(align(128)) MarkPoly cg_markPolys[MAX_MARK_POLYS];

extern const dvar_t *cg_marks;
extern const dvar_t *cg_marksLimit;

typedef struct Material *MaterialHandle;
extern float floorf(float x);
void CL_AddPolyToScene(MaterialHandle mtlHandle, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts);
int CL_MarkFragments(const vec3_t *points, const vec_t *origin, const vec3_t *axis, float radius, int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragmentBuffer, MaterialHandle markMaterial);
#else
__declspec(align(128)) MarkPoly cg_markPolys[MAX_MARK_POLYS];
MarkPoly *cg_freeMarkPolys;
int markTotal;
__declspec(align(128)) GfxWorldVertex markVerts[1024];
#endif

void CG_InitMarkPolys(void)
{
	int i;
	MarkPoly *lasttrav;
	MarkPoly *trav;

#ifdef COD2SP
	int limit = cg_marksLimit->current.integer;

	memset(cg_markPolys, 0, limit * sizeof(MarkPoly));
	MarkPoly *sentinel = &cg->activeMarkPolys;
	sentinel->nextMark = sentinel;
	sentinel->prevMark = sentinel;
#else
	memset(cg_markPolys, 0, sizeof(cg_markPolys));
	cg->activeMarkPolys.nextMark = &cg->activeMarkPolys;
	cg->activeMarkPolys.prevMark = &cg->activeMarkPolys;
#endif
	cg_freeMarkPolys = cg_markPolys;
	trav = &cg_markPolys[1];
	lasttrav = &cg_markPolys[0];
#ifdef COD2SP
	for (i = 0; i < limit - 1; i++)
#else
	for (i = 0; i < MAX_MARK_POLYS - 1; i++)
#endif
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
#ifdef COD2SP
		Com_Error(ERR_DROP, "\x15" "CG_FreeLocalEntity: not active");
#else
		Com_Error(ERR_DROP, "CG_FreeLocalEntity: not active");
#endif
	le->prevMark->nextMark = le->nextMark;
	le->nextMark->prevMark = le->prevMark;
	le->nextMark = cg_freeMarkPolys;
	cg_freeMarkPolys = le;
}

MarkPoly *CG_LeastRecentlyDrawnMark(void) // original name unknown
{
	MarkPoly *markPoly;
	MarkPoly *oldest;

#line 89
	assert(cg);
	assert(theFxHelper);

	oldest = cg->activeMarkPolys.prevMark;
#ifdef COD2SP
	markPoly = oldest;
#else
	markPoly = cg->activeMarkPolys.prevMark;
#endif

	while (markPoly != &cg->activeMarkPolys)
	{
#line 97
		assert(markPoly);
		if (markPoly->lastFrameDrawn < oldest->lastFrameDrawn)
			oldest = markPoly;
		markPoly = markPoly->prevMark;
	}
	return oldest;
}

static MarkPoly *CG_AllocMark(void)
{
	MarkPoly *le;

#ifdef COD2SP
	if (!cg_freeMarkPolys)
	{
		MarkPoly *mark;

		mark = cg->activeMarkPolys.prevMark;
		le = mark;
		while (mark != &cg->activeMarkPolys)
		{
			if (mark->lastFrameDrawn < le->lastFrameDrawn)
				le = mark;
			mark = mark->prevMark;
		}
		CG_FreeMarkPoly(le);
	}
#else
	if (!cg_freeMarkPolys)
		CG_FreeMarkPoly(CG_LeastRecentlyDrawnMark());
#endif

	le = cg_freeMarkPolys;
	cg_freeMarkPolys = cg_freeMarkPolys->nextMark;

#ifndef COD2SP
	memset(le, 0xbc, sizeof(*le));
#endif

	le->nextMark = cg->activeMarkPolys.nextMark;
	le->prevMark = &cg->activeMarkPolys;
	cg->activeMarkPolys.nextMark->prevMark = le;
	cg->activeMarkPolys.nextMark = le;
	return le;
}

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

#line 170
	assertMsg((radius > 0), "(radius) = %g", radius);
#ifdef COD2SP
	if (!cg_marks->current.enabled || cg->nomarks)
		return;
#endif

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
#ifdef COD2SP
		originalPoints[2][i] = origin[i] + radius * axis[1][i] + radius * axis[2][i];
#else
		originalPoints[2][i] = (axis[2][i] + axis[1][i]) * radius + origin[i];
#endif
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
#line 198
		assertMsg((markFragmentInstance->lmapIndex >= 0 && markFragmentInstance->lmapIndex < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1))) || markFragmentInstance->lmapIndex == 31), "(markFragmentInstance->lmapIndex) = %i", markFragmentInstance->lmapIndex);
		assertMsg((markFragmentInstance->pointCount <= 3 + 6), "(markFragmentInstance->pointCount) = %i", markFragmentInstance->pointCount);

		verts = &markVerts[markFragmentInstance->firstPoint];
		for (j = 0; j < markFragmentInstance->pointCount; j++)
#ifdef COD2SP
			verts[j].color.packed = nativeColor.packed;
#else
			Byte4Copy(nativeColor.array, verts[j].color.array);
#endif
		mark = CG_AllocMark();
#line 205
		iassert(mark);
#ifdef COD2SP
		mark->origin[0] = origin[0];
		mark->origin[1] = origin[1];
		mark->origin[2] = origin[2];
#else
		VectorCopy(origin, mark->origin);
#endif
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
void CG_AddMarks(void)
{
	MarkPoly *markPoly;

#line 225
	assert(Sys_IsMainThread());

#ifdef COD2SP
	if (!cg_marks->current.enabled)
		return;
#endif
	for (markPoly = cg->activeMarkPolys.nextMark; markPoly != &cg->activeMarkPolys; markPoly = markPoly->nextMark)
	{
		if (!theFxHelper->CullSphere(markPoly->origin, markPoly->radius, theFxHelper->mCamera.numPlanes))
		{
			markPoly->lastFrameDrawn = cg->clientFrame;
			CL_AddPolyToScene(markPoly->mtlHandle, markPoly->lmapIndex, markPoly->vertCount, markPoly->verts);
		}
	}
}
