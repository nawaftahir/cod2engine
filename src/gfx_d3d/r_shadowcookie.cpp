#include <algorithm>
#include "r_scene.h"
#include "r_tess_dispatch.h"
void R_SetupViewProjectionMatrices(GfxViewParms *viewParms);
void R_SortDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount);
extern "C" int Vec3MajorAxis(const vec3_t v);
#define SHADOWCOOKIE_VIEW_SIZE (128.0f / 126.0f * 2.0f)
ShadowCookieGlob shadowCookieGlob;

#ifdef GFX_TOOLS
#define SHADOWCOOKIE_ARG(type, arg) (*(type const volatile *)&(arg))
#else
#define SHADOWCOOKIE_ARG(type, arg) (arg)
#endif
void Com_Memset(void *dest, const int val, int count);
extern DxGlobals dx;
extern const dvar_t *sc_debugCasterCount;
extern const dvar_t *sc_debugReceiverCount;
extern const dvar_t *sc_blur;
extern const dvar_t *r_zFeather;
int R_BeginDrawGroupSection(int group);
void R_BeginDrawGroupLoop(int group, int view);
int R_EndDrawGroupLoop(int group, int view);
void R_EndDrawGroupSection(int group);
void R_AddCmdSetRenderTarget(GfxRenderTargetId renderTargetId);
void R_AddCmdSetViewport(int x, int y, int width, int height);
void R_AddCmdClearScreen(int whichToClear, const float *color, float depth, int stencil);
void R_AddCmdBeginView(int viewCount, const GfxSceneDef *sceneDef,
	const GfxViewParms *viewParms, const GfxLodParms *lodParms);
void R_AddCmdDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount,
	MaterialTechniqueType technique, GfxDrawSurfOrder order);
void R_AddCmdShadowCookie(const D3DMATRIX *lookupMatrix, float fade);
void R_AddCmdHeaderOnly1C();
void qsortDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount);
extern const dvar_t *sc_length;
extern const dvar_t *sc_fadeRange;
extern const dvar_t *sc_wantCount;
extern const dvar_t *sc_wantCountMargin;
extern const dvar_t *sc_shadowInRate;
extern const dvar_t *sc_shadowOutRate;
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_AddXModelSurfaces(int entIndex);
void R_FrustumClipPlanes(const D3DMATRIX *viewProjection, const vec4_t *sides,
	int sideCount, DpvsPlane *planes);
extern "C" void MatrixMultiply44(const float first[4][4], const float second[4][4], float out[4][4]);
extern "C" void MatrixInverse44(const float *matrix, float *out);
extern vidConfig_t vidConfig;
extern "C" void MatrixIdentity44(float matrix[4][4]);
void R_AddCmdDrawStretchPic(float x, float y, float width, float height,
	float s0, float t0, float s1, float t1, const vec_t *color, MaterialHandle material);
void R_PopulateCandidates(const float *viewOrigin, ShadowCandidate *candidates);
void R_ResetShadowCookies();
TOOLS_STATIC void R_EmitShadowCookieSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType techType);
void R_ClearShadowReceiverTarget();
void R_DrawShadowCookies(int viewIndex, const GfxViewParms *viewParms, const ShadowCookieList *shadows);
static bool R_ShadowCandidatePred(const ShadowCandidate &a, const ShadowCandidate &b);
static void R_GetSunAxes(vec3_t *sunAxis);
static void R_GenerateShadowCookieViewParms(const float *modelMin, const float *modelMax, GfxViewParms *shadowViewParms);
static bool R_OutsideOfShadowFrustumPlanes(const DpvsPlane *planes, const float *minmax);
void R_DecomposeSort(unsigned int sortValue, int *entIndex, const Material **material, int *lmapIndex);
static void R_AddShadowReceivers(ShadowCookie *cookie, int sourceCount, int casterIndex);
static void R_AddShadowCookie(const GfxViewParms *viewParms, int sourceCount, int entIndex, float fade, ShadowCookieList *cookieList);
void R_AddCasters(const GfxViewParms *viewParms, const ShadowCandidate *candidates, ShadowCookieList *shadows);
void R_DrawShadowCookieOverlay();
static bool R_ShadowCandidatePred(const ShadowCandidate &a, const ShadowCandidate &b)
{
	return a.weight < b.weight;
}
TOOLS_STATIC void R_EmitShadowCookieSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType techType)
{
#ifdef GFX_TOOLS
	R_SortDrawSurfs(drawSurfs, drawSurfCount);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, techType);
#else
	qsortDrawSurfs(drawSurfs, drawSurfCount);
	R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, techType, (GfxDrawSurfOrder)0);
#endif
}
static void R_GetSunAxes(vec3_t *sunAxis)
{
	const float *dir;
#line 77
	assert( rgp.world );
	dir = rgp.world->sunLight.position;
	VectorNegate(dir, sunAxis[0]);
	if (sunAxis[0][1] * sunAxis[0][1] + sunAxis[0][0] * sunAxis[0][0] < 0.1f)
		VectorSet(sunAxis[2], 1.0f, 0.0f, 0.0f);
	else
		VectorSet(sunAxis[2], 0.0f, 0.0f, 1.0f);
	Vec3Cross(sunAxis[2], sunAxis[0], sunAxis[1]);
	Vec3Normalize(sunAxis[1]);
	Vec3Cross(sunAxis[0], sunAxis[1], sunAxis[2]);
}



static void R_GenerateShadowCookieViewParms(const float *modelMin, const float *modelMax, GfxViewParms *shadowViewParms)
{
	double unused = 0.0;
	vec3_t sunAxes[3];
	vec3_t projectedMax;
	vec3_t projectedMin;
	float scale;
	float inverseLength;
	int cornerIter;
	int dimIter;
	int outDimIter;
	int rowIter;

#line 105
	assert( modelMin );
	assert( modelMax );
	assert( shadowViewParms );
	R_GetSunAxes(sunAxes);
	VectorNegate(sunAxes[1], sunAxes[1]);
	for (cornerIter = 0; cornerIter != 8; ++cornerIter)
	{
		vec3_t corner;

		if (cornerIter & 1)
			corner[0] = modelMax[0];
		else
			corner[0] = modelMin[0];
		if (cornerIter & 2)
			corner[1] = modelMax[1];
		else
			corner[1] = modelMin[1];
		if (cornerIter & 4)
			corner[2] = modelMax[2];
		else
			corner[2] = modelMin[2];
		for (dimIter = 0; dimIter != 3; ++dimIter)
		{
			float projected = (((corner[0] * sunAxes[dimIter][0] + corner[1] * sunAxes[dimIter][1] + corner[2] * sunAxes[dimIter][2])));
			if (!cornerIter || projected > projectedMax[dimIter])
				projectedMax[dimIter] = projected;
			if (!cornerIter || projected < projectedMin[dimIter])
				projectedMin[dimIter] = projected;
		}
	}
	for (dimIter = 0; dimIter != 3; ++dimIter)
	{
		outDimIter = (dimIter + 2) % 3;
		scale = projectedMax[dimIter] - projectedMin[dimIter];
		scale = 2.0f / scale;
		scale *= 0.9375f;
		if (outDimIter != 2)
		{
			for (rowIter = 0; rowIter < 3; ++rowIter)
				shadowViewParms->viewMatrix.m[rowIter][outDimIter] = sunAxes[dimIter][rowIter] * scale;
			shadowViewParms->viewMatrix.m[3][outDimIter] = (projectedMin[dimIter] + projectedMax[dimIter]) * -0.5f * scale;
		}
		else
		{
			for (rowIter = 0; rowIter < 3; ++rowIter)
				shadowViewParms->viewMatrix.m[rowIter][outDimIter] = sunAxes[dimIter][rowIter];
			shadowViewParms->viewMatrix.m[3][outDimIter] = (projectedMin[dimIter] + projectedMax[dimIter]) * -0.5f;
#line 155
			assert( sc_length->current.value > 0 );
			inverseLength = 1.0f / sc_length->current.value;
			for (rowIter = 0; rowIter < 4; ++rowIter)
				shadowViewParms->viewMatrix.m[rowIter][outDimIter] *= inverseLength;
		}
	}
	shadowViewParms->viewMatrix.m[0][3] = 0.0f;
	shadowViewParms->viewMatrix.m[1][3] = 0.0f;
	shadowViewParms->viewMatrix.m[2][3] = 0.0f;
	shadowViewParms->viewMatrix.m[3][3] = 1.0f;
	VectorCopy(sunAxes[0], shadowViewParms->axis[0]);
	VectorCopy(sunAxes[1], shadowViewParms->axis[1]);
	VectorCopy(sunAxes[2], shadowViewParms->axis[2]);
	VectorCopy(vec3_origin, shadowViewParms->origin);
	OrthographicMatrix((float (*)[4])&shadowViewParms->projectionMatrix, SHADOWCOOKIE_VIEW_SIZE, SHADOWCOOKIE_VIEW_SIZE, 1.0f);
	shadowViewParms->depthHackNearClip = -shadowViewParms->projectionMatrix.m[3][2];
	R_SetupViewProjectionMatrices(shadowViewParms);
	shadowViewParms->viewport.X = 0;
	shadowViewParms->viewport.Y = 0;
	shadowViewParms->viewport.Width = 128;
	shadowViewParms->viewport.Height = 128;
	shadowViewParms->viewport.MinZ = 0.0f;
	shadowViewParms->viewport.MaxZ = 1.0f;
}

static bool R_OutsideOfShadowFrustumPlanes(const DpvsPlane *planes, const float *minmax)
{
	int plane;

	for (plane = 0; plane != 5; ++plane)
	{
		const DpvsPlane *p = &planes[plane];
		float dist = *(const float *)((const byte *)minmax + p->side[0]) * p->coeffs[0];
		dist += *(const float *)((const byte *)minmax + p->side[1]) * p->coeffs[1];
		dist += *(const float *)((const byte *)minmax + p->side[2]) * p->coeffs[2];
		dist += p->coeffs[3];
		if (dist <= 0.0f)
			return true;
	}
	return false;
}

static const vec4_t shadowFrustumSidePlanes[5] = {{-1.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f},
	{0.0f, -1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}};















static void R_AddShadowReceivers(ShadowCookie *cookie, int sourceCount, int casterIndex) // original name unknown
{
	DpvsPlane planes[5];
	const GfxDrawSurf *drawSurf;
	const Material *material;
	const float *bounds;
	int surfIndex;
	int entIndex;
	int lmapIndex;
	cookie->firstUnusedDrawSurf = scene.drawSurfCount;
	cookie->firstReceiverDrawSurf = scene.drawSurfCount;
	R_FrustumClipPlanes(&cookie->shadowViewParms->viewMatrix, shadowFrustumSidePlanes, 5, planes);
	for (surfIndex = 0; surfIndex != sourceCount; ++surfIndex)
	{
		drawSurf = &scene.drawSurfs[surfIndex];
#line 234
		assertInt( *drawSurf->surface > SF_BAD && *drawSurf->surface < SF_NUM_SURFACE_TYPES, *drawSurf->surface );
		R_DecomposeSort(drawSurf->sort, &entIndex, &material, &lmapIndex);

		assert( material );
		if (!material->techniqueSet->techniques[TECHNIQUE_SHADOWCOOKIE_RECEIVER])
			continue;
		if (entIndex == casterIndex)
			continue;
		if (*drawSurf->surface == SF_TRIANGLES)
		{
			bounds = ((const srfTriangles_t *)drawSurf->surface)->bounds[0];
		}
		else
		{
			if (entIndex >= 2046)
				continue;
			if (!(scene.def.entities[entIndex].renderFxFlags & 0x100))
				continue;
			bounds = scene.sceneEnts[entIndex].curMins;
		}
		if (R_OutsideOfShadowFrustumPlanes(planes, bounds))
			continue;
		scene.drawSurfs[cookie->firstUnusedDrawSurf] = *drawSurf;
		++cookie->firstUnusedDrawSurf;













		assertInt( frontEndDataOut->drawSurfCount < ARRAY_COUNT(frontEndDataOut->drawSurfs), frontEndDataOut->drawSurfCount );
		assert( &scene.drawSurfs[scene.drawSurfCount] == &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount] );
		++scene.drawSurfCount;
		++frontEndDataOut->drawSurfCount;
	}
}

GfxViewParms *R_AllocViewParms();














static void R_AddShadowCookie(const GfxViewParms *viewParms, int sourceCount, int entIndex, float fade, ShadowCookieList *cookieList)
{
	GfxSceneEntity *sceneEnt;
	GfxEntity *ent;
	ShadowCookie *cookie;
	vec3_t span;
	int dimIter;

	sceneEnt = &scene.sceneEnts[entIndex];
	ent = &scene.def.entities[entIndex];
#ifdef GFX_TOOLS
	CG_UsedDObjCalcPose(sceneEnt->cent);
#else
	ri.CG_UsedDObjCalcPose(sceneEnt->cent);
#endif
	R_UpdateXModelBounds(sceneEnt, ent);
	VectorSubtract(sceneEnt->curMaxs, sceneEnt->curMins, span);
	if (Vec3LengthSq( span ) == 0.0f)
		return;
#line 309
	assert( Vec3LengthSq( span ) > 0.0f );

	assertInt( cookieList->cookieCount >= 0, cookieList->cookieCount );
	assertInt( cookieList->cookieCount < 24, cookieList->cookieCount );
	cookie = &cookieList->cookies[cookieList->cookieCount++];
	cookie->shadowViewParms = R_AllocViewParms();
	R_GenerateShadowCookieViewParms(sceneEnt->curMins, sceneEnt->curMaxs, cookie->shadowViewParms);
	cookie->fade = fade;
	cookie->shadowLookupMatrix = cookie->shadowViewParms->viewProjectionMatrix;
	cookie->shadowLookupMatrix.m[0][1] *= -1.0f;
	cookie->shadowLookupMatrix.m[1][1] *= -1.0f;
	cookie->shadowLookupMatrix.m[2][1] *= -1.0f;
	cookie->shadowLookupMatrix.m[3][1] *= -1.0f;
	for (dimIter = 0; dimIter != 2; ++dimIter)
	{
		cookie->shadowLookupMatrix.m[0][dimIter] *= 0.5f;
		cookie->shadowLookupMatrix.m[1][dimIter] *= 0.5f;
		cookie->shadowLookupMatrix.m[2][dimIter] *= 0.5f;
		cookie->shadowLookupMatrix.m[3][dimIter] = (cookie->shadowLookupMatrix.m[3][dimIter] + 1.0f) * 0.5f;
	}
	VectorCopy(sceneEnt->curMins, cookie->boxMin);
	VectorCopy(sceneEnt->curMaxs, cookie->boxMax);
	cookie->firstCasterDrawSurf = scene.drawSurfCount;
	if (cookieList->cookieCount <= sc_debugCasterCount->current.integer)
	{











		assert( scene.def.entities[entIndex].reType == RT_DOBJ );
		rg.debugViewParms = viewParms;
#ifdef GFX_TOOLS
		CG_CullIn(sceneEnt->cent);
		R_SkinSceneEnt(sceneEnt, ent);
#else
		ri.CG_CullIn(sceneEnt->cent);
		if (ent->reType == RT_XMODEL)
			R_SkinXModel(sceneEnt, ent, -1);
		else
			R_SkinSceneDObj(sceneEnt, ent);
#endif
		R_AddXModelSurfaces(entIndex);
	}
	R_AddShadowReceivers(cookie, sourceCount, entIndex);
}
// original name unknown
TOOLS_STATIC void R_ClearShadowCookieTarget(const float *color)
{
	R_AddCmdClearScreen(7, color, 1.0f, 0);
}

void R_ClearShadowReceiverTarget() // original name unknown
{
#ifndef GFX_TOOLS
	if (r_rendererInUse->current.integer != 2 && r_zFeather->current.enabled && dx.renderTargets[6].colorSurface)
		R_AddCmdClearScreen(1, colorWhite, 0.0f, 0);
#endif
}




























void R_DrawShadowCookies(int viewIndex, const GfxViewParms *viewParms, const ShadowCookieList *shadows)
{
	const ShadowCookie *cookie;
	GfxDrawSurf *drawSurfs;
	int cookieIndex;
	int receiverCount;
	int casterCount;
	bool needsClear;
	needsClear = R_BeginDrawGroupSection(1) ? false : true;
	R_BeginDrawGroupLoop(1, viewIndex);
	float clearColor[4] = { 0.5f, 0.5f, 0.5f, 0.0f };
	for (cookieIndex = 0; cookieIndex != shadows->cookieCount; ++cookieIndex)
	{
		cookie = &shadows->cookies[cookieIndex];
		receiverCount = cookie->firstUnusedDrawSurf - cookie->firstReceiverDrawSurf;
		casterCount = cookie->firstReceiverDrawSurf - cookie->firstCasterDrawSurf;
		if (!receiverCount)
			continue;
		if (!casterCount)
			continue;
		if (cookieIndex >= sc_debugCasterCount->current.integer)
			continue;
		R_AddCmdShadowCookie(&cookie->shadowLookupMatrix, cookie->fade);
		R_AddCmdSetRenderTarget(R_RENDERTARGET_SHADOWCOOKIE);
		R_ClearShadowCookieTarget(clearColor);
#line 416
		assert( rg.lodParmsValid );
		R_AddCmdBeginView(scene.viewCount, &scene.def, cookie->shadowViewParms, &rg.lodParms);
		R_AddCmdSetViewport(1, 1, 126, 126);
		drawSurfs = &scene.drawSurfs[cookie->firstCasterDrawSurf];
		R_EmitShadowCookieSurfs(drawSurfs, casterCount, TECHNIQUE_SHADOWCOOKIE_CASTER);
		R_AddCmdSetViewport(0, 0, 128, 128);
		if (sc_blur->current.integer)
			R_AddCmdHeaderOnly1C();
		R_AddCmdSetRenderTarget((GfxRenderTargetId)3);
		if (needsClear)
		{
			needsClear = false;
			R_ClearShadowReceiverTarget();
		}




		assert( rg.lodParmsValid );
		R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
		if (cookieIndex < sc_debugReceiverCount->current.integer)
		{
			drawSurfs = &scene.drawSurfs[cookie->firstReceiverDrawSurf];
			R_EmitShadowCookieSurfs(drawSurfs, receiverCount, TECHNIQUE_SHADOWCOOKIE_RECEIVER);
		}
	}
	if (needsClear)
	{
		R_AddCmdSetRenderTarget((GfxRenderTargetId)3);
		R_ClearShadowReceiverTarget();
	}
	R_EndDrawGroupLoop(1, viewIndex);
	R_EndDrawGroupSection(1);
}

void R_DrawShadowCookieOverlay()
{
	D3DMATRIX identity;
	float size;

#ifdef GFX_TOOLS
	MatrixIdentity44(identity.m);
	size = (float)vidConfig.width * 0.25f;
#else
	size = (float)vidConfig.width * 0.25f;
	MatrixIdentity44(identity.m);
#endif
	R_AddCmdShadowCookie(&identity, 1.0f);
	R_AddCmdDrawStretchPic(4.0f, 4.0f, size, size, 0.0f, 0.0f, 1.0f, 1.0f, colorWhite, rgp.shadowCookieOverlayMaterial);
}






































#ifndef GFX_TOOLS
#pragma optimize("p", on)
#endif
void R_PopulateCandidates(const float *viewOrigin, ShadowCandidate *candidates)
{
	ShadowCandidate *worstCandidate;
	GfxEntity *entity;
	GfxSceneEntity *sceneEnt;
	vec3_t mins;
	vec3_t maxs;
	vec3_t span;
#ifndef GFX_TOOLS
	vec3_t spanSq;
	vec3_t diff;
	float entityDistance;
	int majorAxis;
#endif
	float entityMajorAxisLength;
	float entityWeight;
	int candidateIter;
	int entIndex;
	int shadowHint;

	for (candidateIter = 0; candidateIter != 24; ++candidateIter)
	{
		candidates[candidateIter].entIndex = -1;
		candidates[candidateIter].weight = 100000000.0f;
	}
	worstCandidate = candidates;
	for (entIndex = 0; entIndex < scene.def.entityCount; ++entIndex)
	{
		entity = &scene.def.entities[entIndex];
#line 522
		assert( entity );
		if (entity->reType != RT_DOBJ)
			continue;
		if (entity->renderFxFlags & 8)
			continue;
		sceneEnt = &scene.sceneEnts[entIndex];



		assert( sceneEnt );
		shadowHint = entity->renderFxFlags & 0xe00;
		if (shadowHint == (1 << (9)))
			continue;
		ri.DObjGetBounds(sceneEnt->u.obj, mins, maxs);
		VectorSubtract(maxs, mins, span);
#ifdef GFX_TOOLS
		entityMajorAxisLength = span[Vec3MajorAxis(span)];
#else
		Vec3Mul(span, span, spanSq);
		majorAxis = spanSq[1] > spanSq[0] ? 1 : 0;
		if (spanSq[2] > spanSq[majorAxis])
			majorAxis = 2;
		entityMajorAxisLength = span[majorAxis];
#endif
		if (entityMajorAxisLength == 0.0f)
			continue;
#ifdef GFX_TOOLS
		entityWeight = Vec3Distance(viewOrigin, entity->origin) / entityMajorAxisLength;
#else
		VectorSubtract(entity->origin, viewOrigin, diff);
		entityDistance = Vec3Length(diff);
		entityWeight = entityDistance / entityMajorAxisLength;
#endif
		if (entityWeight >= 100000000.0f)
			continue;










#line 553
		assertInt( shadowHint == (0 << (9)) || shadowHint == (4 << (9)) || shadowHint == (3 << (9)) || shadowHint == (2 << (9)), shadowHint );
		if (shadowHint == (4 << (9)))
			entityWeight = 0.0f;
		else if (shadowHint == (3 << (9)))
			entityWeight *= 0.25f;
		else if (shadowHint == (2 << (9)))
			entityWeight *= 4.0f;


		assert( worstCandidate );
		if (!(entityWeight > worstCandidate->weight))
		{
			worstCandidate->entIndex = entIndex;
			worstCandidate->weight = entityWeight;
			worstCandidate = candidates;
			for (candidateIter = 1; candidateIter != 24; ++candidateIter)
			{
				if (candidates[candidateIter].weight > worstCandidate->weight)
					worstCandidate = &candidates[candidateIter];
			}
		}
	}
}
#ifndef GFX_TOOLS
#pragma optimize("p", off)
#endif








void R_AddCasters(const GfxViewParms *viewParms, const ShadowCandidate *candidates, ShadowCookieList *shadows)
{
	const GfxDrawSurf *drawSurf;
	float fadePoint;
	float fadeScale;
	float fadeVal;
	float entityWeight;
	float timeDeltaSeconds;
	
	int surfIndex;
	int candidateIter;
	int entIndex;
	int moveWeightCap;
	int sourceCount;

	shadows->cookieCount = 0;
	sourceCount = scene.drawSurfCount;
	for (surfIndex = 0; surfIndex != sourceCount; ++surfIndex)
	{
		drawSurf = &scene.drawSurfs[surfIndex];
#line 605
		assertInt( *drawSurf->surface > SF_BAD && *drawSurf->surface < SF_NUM_SURFACE_TYPES, *drawSurf->surface );
	}
	moveWeightCap = 0;
	fadePoint = (1.0f - sc_fadeRange->current.value) * shadowCookieGlob.weightCap;
	fadeScale = 1.0f / (shadowCookieGlob.weightCap * sc_fadeRange->current.value);
	for (candidateIter = 0; ; ++candidateIter)
	{
		if (candidateIter == 24)
		{
			moveWeightCap = -1;
			break;
		}
		const ShadowCandidate *list = SHADOWCOOKIE_ARG(const ShadowCandidate *, candidates);
		entIndex = list[candidateIter].entIndex;
		if (entIndex == -1)
			break;
		entityWeight = list[candidateIter].weight;






















		assertFloat( entityWeight < 100000000.0f, entityWeight );
		if (entityWeight > shadowCookieGlob.weightCap)
		{




			assert( sc_wantCount );
			assert( sc_wantCountMargin );
			if (candidateIter > sc_wantCount->current.integer + sc_wantCountMargin->current.integer)
				moveWeightCap = -1;
			else if (candidateIter < sc_wantCount->current.integer - sc_wantCountMargin->current.integer)
				moveWeightCap = 1;
			break;
		}
		if (entityWeight > fadePoint && entityWeight != 0.0f)
			fadeVal = (shadowCookieGlob.weightCap - entityWeight) * fadeScale;
		else
			fadeVal = 1.0f;
		R_AddShadowCookie(SHADOWCOOKIE_ARG(const GfxViewParms *, viewParms), sourceCount, entIndex, fadeVal, SHADOWCOOKIE_ARG(ShadowCookieList *, shadows));
	}
	if (shadowCookieGlob.lastTime == -1)
		timeDeltaSeconds = 0.0f;
	else
		timeDeltaSeconds = (scene.def.time - shadowCookieGlob.lastTime) * 0.001f;
	if (timeDeltaSeconds < 0.0f)
		timeDeltaSeconds = 0.0f;
	shadowCookieGlob.lastTime = scene.def.time;
	if (moveWeightCap > 0)
		shadowCookieGlob.weightCap += timeDeltaSeconds * sc_shadowOutRate->current.value;
	else if (moveWeightCap < 0)
		shadowCookieGlob.weightCap -= timeDeltaSeconds * sc_shadowInRate->current.value;
	if (shadowCookieGlob.weightCap < 0.0001f)
		shadowCookieGlob.weightCap = 0.0001f;
}


#ifdef GFX_TOOLS
void R_GenerateShadowCookies(const GfxViewParms *viewParmsDpvs, const GfxViewParms *viewParmsDraw, ShadowCookieList *shadows)
#else
void R_GenerateShadowCookies(const GfxViewParms *viewParmsDraw, ShadowCookieList *shadows)
#endif
{
	ShadowCandidate candidates[24];

	R_PopulateCandidates(viewParmsDraw->origin, candidates);
	std::sort(candidates, candidates + 24, R_ShadowCandidatePred);
	R_AddCasters(viewParmsDraw, candidates, shadows);
}

void R_ResetShadowCookies()
{
	memset(&shadowCookieGlob, sizeof(shadowCookieGlob), 0);
	shadowCookieGlob.weightCap = 10.0f;
	shadowCookieGlob.lastTime = -1;
}

int marker_r_shadowcookie;
