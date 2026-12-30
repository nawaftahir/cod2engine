#include "r_scene.h"

__declspec(align(128)) GfxScene scene;
#ifdef GFX_TOOLS
int r_sceneUnknown1 = 0; // original name unknown
static GfxViewParms lockPvsViewParms = { 0 };
#else
static GfxViewParms lockPvsViewParms;
#endif
surfaceType_t s_entitySurface = (surfaceType_t)2;
#ifdef GFX_TOOLS
byte s_XModelSurfaceSize[8] = {0, 0, 0, 16, 56, 0, 0, 0};
#else
byte s_XModelSurfaceSize[8] = {0, 0, 0, 16, 56, 16, 0, 0};
#endif

int R_SortKeyEntIndex(unsigned int sortKey) // original name unknown
{
#ifndef GFX_TOOLS
    int entIndex = (sortKey & 0x80000000) ? (sortKey >> 19) & 0xfff : (sortKey >> 4) & 0xfff;
#else
	int entIndex = ((sortKey & 0x80000000) ? sortKey >> 17 : sortKey) & 0xfff;
#endif
	if (entIndex >= 0x800)
		entIndex = GFXENT_WORLD;
	return entIndex;
}

Material *R_SortKeyMaterial(unsigned int sortKey) // original name unknown
{
#ifndef GFX_TOOLS
    return rgp.sortedMaterials[(sortKey & 0x80000000) ? (sortKey >> 9) & 0x3ff : (sortKey >> 21) & 0x3ff];
#else
	return rgp.sortedMaterials[(sortKey & 0x80000000) ? (sortKey >> 5) & 0xfff : (sortKey >> 17) & 0xfff];
#endif
}
// original name unknown

void R_ClearSceneEntityRecord(GfxSceneEntity *sceneEnt)
{
#line 78
	assert( sceneEnt );
	memset(sceneEnt, 0, sizeof(*sceneEnt));
}

TOOLS_STATIC void R_ClearEntityRecord(GfxEntity *ent) // original name unknown
{


	assert( ent );
	memset(ent, 0, sizeof(*ent));
}
// original name unknown

void R_CopyRefEntityToScene(int entIndex, const GfxEntity *refEnt, GfxModel sceneModel)
{
	GfxSceneEntity *sceneEnt;
	GfxEntity *backEndRefEnt;


	assert( refEnt );
	assert( refEnt->reType > RT_LAST_XMODEL );

	sceneEnt = &scene.sceneEnts[entIndex];
	backEndRefEnt = &scene.def.entities[entIndex];

	assert( backEndRefEnt );
	*backEndRefEnt = *refEnt;
	if (refEnt->scale == 0.0f)
		backEndRefEnt->scale = 1.0f;
	R_ClearSceneEntityRecord(sceneEnt);
	if (refEnt->reType >= RT_SPRITE)
		R_AddDrawSurf(&s_entitySurface, entIndex, refEnt->customMaterial, 31);
	else
		sceneEnt->u = sceneModel;
}

static int R_CompareDumpSceneEntities(const void *e0, const void *e1)
{
    int index0;
    int index1;
    GfxEntity *ent0;
    GfxEntity *ent1;
#ifndef GFX_TOOLS
    GfxSceneEntity *sceneEnt0;
    GfxSceneEntity *sceneEnt1;
    const DObj *obj0;
    const DObj *obj1;
#else
    GfxSceneEntity *sceneEnt[2];
#endif
    int type;
    int diff;

    index0 = *(const int *)e0;
    index1 = *(const int *)e1;
    ent0 = &frontEndDataOut->entities[index0];
    ent1 = &frontEndDataOut->entities[index1];
    type = ent0->reType;
    diff = type - ent1->reType;
    if (diff)
        return diff;
#ifndef GFX_TOOLS
    sceneEnt0 = &scene.sceneEnts[index0];
#else
    sceneEnt[0] = &scene.sceneEnts[index0];
#endif
#ifndef GFX_TOOLS
    sceneEnt1 = &scene.sceneEnts[index1];
#else
    sceneEnt[1] = &scene.sceneEnts[index1];
#endif
    switch (type)
    {
    case 0:
#ifndef GFX_TOOLS
        obj0 = sceneEnt0->u.obj;
        obj1 = sceneEnt1->u.obj;
#endif
#ifndef GFX_TOOLS
        return (int)ri.DObjGetModel(obj0, 0) - (int)ri.DObjGetModel(obj1, 0);
#else
        return (int)DObjGetModel(sceneEnt[0]->u.obj, 0) - (int)DObjGetModel(sceneEnt[1]->u.obj, 0);
#endif
    case 1:
    case 2:
#ifndef GFX_TOOLS
        return (int)sceneEnt0->u.model - (int)sceneEnt1->u.model;
#else
        return (int)sceneEnt[0]->u.model - (int)sceneEnt[1]->u.model;
#endif
    case 3:
#ifndef GFX_TOOLS
        return sceneEnt0->u.bmodel - sceneEnt1->u.bmodel;
#else
        return sceneEnt[0]->u.bmodel - sceneEnt[1]->u.bmodel;
#endif
    default:
        return ent0->customMaterial - ent1->customMaterial;
    }

}
// original name unknown

TOOLS_STATIC int R_CountMatchingSceneEntities(const int *sortedIndices, int entIndex)
{
    int nextIndex;
    for (nextIndex = entIndex + 1; nextIndex != scene.def.entityCount; ++nextIndex)
    {
        if (R_CompareDumpSceneEntities(&sortedIndices[entIndex], &sortedIndices[nextIndex]))
            break;
    }
    return nextIndex - entIndex;
}

TOOLS_STATIC void R_DumpSceneEntities()
{
    const char *typeNames[10];
    int sortedIndices[2046];
    GfxEntity *ent;
    GfxSceneEntity *sceneEnt;
    int entIndex;
    int count;

    typeNames[0] = "dobj";
    typeNames[1] = "xmodel";
    typeNames[2] = "smodel";
    typeNames[3] = "bmodel";
    typeNames[4] = "sprite";
    typeNames[5] = "rail core";
    typeNames[6] = "cloud";
    typeNames[7] = "oriented";
    typeNames[8] = "line";
    typeNames[9] = "cylinder";
    for (entIndex = 0; entIndex != scene.def.entityCount; ++entIndex)
        sortedIndices[entIndex] = entIndex;
    qsort(sortedIndices, scene.def.entityCount, sizeof(int), R_CompareDumpSceneEntities);
    for (entIndex = 0; entIndex != scene.def.entityCount; entIndex += count)
    {
        sceneEnt = &scene.sceneEnts[sortedIndices[entIndex]];
        ent = &frontEndDataOut->entities[sortedIndices[entIndex]];
        count = R_CountMatchingSceneEntities(sortedIndices, entIndex);
        Com_Printf("%3i: %-8s: ", count, typeNames[ent->reType]);
        switch (ent->reType)
        {
        case 0:
        {
#ifndef GFX_TOOLS
            const DObj_s *obj = sceneEnt->u.obj;
#endif
#ifndef GFX_TOOLS
            Com_Printf("%s\n", ri.XModelGetName(ri.DObjGetModel(obj, 0)));
#else
            Com_Printf("%s\n", XModelGetName(DObjGetModel(sceneEnt->u.obj, 0)));
#endif
            break;
        }
        case 1:
        case 2:
        {
#ifndef GFX_TOOLS
            const XModel *model = sceneEnt->u.model;
#endif
#ifndef GFX_TOOLS
            Com_Printf("%s\n", ri.XModelGetName(model));
#else
            Com_Printf("%s\n", XModelGetName(sceneEnt->u.model));
#endif
            break;
        }
        case 3:
        {
            Com_Printf("*%i\n", sceneEnt->u.bmodel - rgp.world->models);
            break;
        }
        default:
            Com_Printf("%s\n", ent->customMaterial ? ent->customMaterial->info.name : "(null)");
            break;
        }
    }
}

static int R_AllocSceneEntity() // original name unknown
{
	static int warnCount;
	int entIndex;

#line 232
	assert( rg.inFrame );

	if (!r_drawEntities->current.enabled)
		return -1;

	entIndex = scene.def.entityCount;
	if ((unsigned int)entIndex < ARRAY_COUNT(scene.sceneEnts))
	{
		if ((unsigned int)frontEndDataOut->entityCount < ARRAY_COUNT(frontEndDataOut->entities))
		{

#line 247
			assert( &frontEndDataOut->entities[frontEndDataOut->entityCount] == &scene.def.entities[entIndex] );
			++frontEndDataOut->entityCount;
			++scene.def.entityCount;
			return entIndex;
		}
		if (warnCount != frontEndDataOut->frameCount)
		{
			warnCount = frontEndDataOut->frameCount;
#ifndef GFX_TOOLS
#ifdef COD2SP
                ri.Printf(2, "too many visible models (more than %i)\n", 2046);
#else
                ri.Printf(2, "too many visible models (more than %i)\n", 8184);
#endif
                return -1;
#else
			ri.Printf(2, "too many visible models (more than %i)\n", 2046);
#endif
		}
	}
	else if (warnCount != frontEndDataOut->frameCount)
	{
		warnCount = frontEndDataOut->frameCount;
		ri.Printf(2, "too many scene entities (more than %i)\n", 2046);
	}
	return -1;
}

int R_AddStaticModelToScene(int smodelIndex)
{
	int entIndex;
	GfxEntity *backEndRefEnt;
	GfxStaticModelInstance *smodelInst;
	GfxSceneEntity *sceneEnt;

	entIndex = R_AllocSceneEntity();
	if (entIndex < 0)
		return -1;

	backEndRefEnt = &scene.def.entities[entIndex];
	smodelInst = &rgp.world->smodelInsts[smodelIndex];
	R_ClearEntityRecord(backEndRefEnt);
	backEndRefEnt->reType = RT_STATICMODEL;
	VectorCopy(smodelInst->origin, backEndRefEnt->origin);
	AxisCopy(smodelInst->axis, backEndRefEnt->axis);
	backEndRefEnt->scale = smodelInst->scale;
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		backEndRefEnt->lighting.dx7.colorForDir = (FxMemMgr_Emitter *(*)[2])&rgp.world->smodelLightingColorTable[smodelIndex];
		backEndRefEnt->lighting.dx7.sunVisibility = rgp.world->smodelLightingSunVisTable[smodelIndex];
#line 299
		assertFloat( backEndRefEnt->lighting.dx7.sunVisibility >= 0.0f, backEndRefEnt->lighting.dx7.sunVisibility );
	}
	else
	{
		VectorCopy(smodelInst->baseLightingCoords, backEndRefEnt->lighting.baseCoords);
	}

	sceneEnt = &scene.sceneEnts[entIndex];
	R_ClearSceneEntityRecord(sceneEnt);
	sceneEnt->cullState = CULL_STATE_BOUNDED;
	sceneEnt->u.model = smodelInst->model;
	VectorCopy(smodelInst->mins, sceneEnt->curMins);
	VectorCopy(smodelInst->maxs, sceneEnt->curMaxs);
	return entIndex;
}
// original name unknown

GfxEntity *R_AddModelRefEntity(const GfxEntity *refEnt, GfxModel sceneModel, const centity_s *cent)
{
	int entIndex;
	GfxSceneEntity *sceneEnt;
	GfxEntity *ent;

#line 325
	assert( refEnt->reType <= RT_LAST_DYNAMIC_XMODEL );
	assert( sceneModel.data );
	assert( Vec3IsNormalized( refEnt->axis[0] ) );
	assert( Vec3IsNormalized( refEnt->axis[1] ) );
	assert( Vec3IsNormalized( refEnt->axis[2] ) );

	entIndex = R_AllocSceneEntity();
	if (entIndex < 0)
		return NULL;

	sceneEnt = &scene.sceneEnts[entIndex];
	ent = &scene.def.entities[entIndex];
	*ent = *refEnt;
	if (refEnt->scale == 0.0f)
		ent->scale = 1.0f;
	R_ClearSceneEntityRecord(sceneEnt);
	sceneEnt->u = sceneModel;
	sceneEnt->cent = cent;
#ifndef GFX_TOOLS
    if (refEnt->reType == 1)
        R_DrawModel(entIndex);
#endif
	return ent;
}

__declspec(noinline) void R_UpdateGfxEntityBounds(GfxEntity *ent)
{
	int entIndex;

#line 360
	assert( ent );

	entIndex = ent - scene.def.entities;
	assertInt( (entIndex >= 0) && (entIndex < ARRAY_COUNT(scene.sceneEnts)), entIndex );
	R_UpdateXModelBounds(&scene.sceneEnts[entIndex], ent);
}

__declspec(noinline) void R_SkinGfxEntity(GfxEntity *ent)
{
	int entIndex;
	GfxSceneEntity *sceneEnt;



#line 375
	assert( ent );

	entIndex = ent - scene.def.entities;
	assertInt( (entIndex >= 0) && (entIndex < ARRAY_COUNT(scene.sceneEnts)), entIndex );
	sceneEnt = &scene.sceneEnts[entIndex];
	R_UpdateXModelBounds(sceneEnt, ent);
	R_SkinSceneDObj(sceneEnt, ent);
}

GfxEntity *R_AddRefEntityToScene(const GfxEntity *refEnt, GfxModel sceneModel, const centity_s *cent)
{
	static int refEntityWarnFrame;
	int entIndex;



#line 392
	assert( rg.registered );

	if (refEnt->reType <= RT_LAST_DYNAMIC_XMODEL)
		return R_AddModelRefEntity(refEnt, sceneModel, cent);


	assert( !cent );

#if !defined(GFX_TOOLS) && !defined(COD2SP)
    if (com_statmon->current.enabled && (unsigned int)frontEndDataOut->entityCount >= 7365)
#else
	if (com_statmon->current.enabled && (unsigned int)frontEndDataOut->entityCount >= 1841)
#endif
		ri.StatMon_Warning(5, 3000, "gfx/2d/warning@models.jpg");
	if (refEnt->reType < 0 || refEnt->reType >= RT_MAX_REF_ENTITY_TYPE)
#ifndef GFX_TOOLS
        R_Error(ERR_DROP, "\x15R_AddRefEntityToScene: bad reType %i", refEnt->reType);
#else
		R_Error(ERR_DROP, "R_AddRefEntityToScene: bad reType %i", refEnt->reType);
#endif
	if ((unsigned int)frontEndDataOut->entityCount >= ARRAY_COUNT(frontEndDataOut->entities))
	{
		if (refEntityWarnFrame != frontEndDataOut->frameCount)
		{
			refEntityWarnFrame = frontEndDataOut->frameCount;
			ri.Printf(2, "refEntity buffer exceeded - not drawing model\n");
		}
		return NULL;
	}

	entIndex = R_AllocSceneEntity();
	if (entIndex < 0)
		return NULL;
	R_CopyRefEntityToScene(entIndex, refEnt, sceneModel);
	return &scene.def.entities[entIndex];
}
// unknown

void R_DefaultVertexFrames(int count, float (*entries)[17])
{
    float *e;
    int n;

    if (count <= 0)
        return;
    e = &entries[0][5];
    for (n = count; n; n--)
    {
        e[-2] = 0.0f;
        e[-1] = 0.0f;
        e[0] = 1.0f;
        e[6] = 0.0f;
        e[7] = 1.0f;
        e[8] = 0.0f;
        e[9] = 1.0f;
        e[10] = 0.0f;
        e[11] = 0.0f;
        e += 17;
    }
}

#ifndef GFX_TOOLS
void R_AddPolyToScene(Material *surfMaterial, unsigned short lmapIndex,
    unsigned short vertCount, const GfxWorldVertex *verts)
#else
void R_AddPolyToScene(MaterialHandle material, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts)
#endif
{
#ifdef GFX_TOOLS
	srfPoly_t *poly;
	int entIndex;
	const Material *surfMaterial;
#endif

#line 454
	assertInt( lmapIndex >= 0 && lmapIndex < rgp.world->lightmapCount || lmapIndex == 31, lmapIndex );
	assertInt( vertCount >= 3, vertCount );
	assert( verts );

	if (!rg.registered)
		return;



	assert( rg.inFrame );
#ifndef GFX_TOOLS
    if (!surfMaterial)
#else
	if (!material)
#endif
#ifndef GFX_TOOLS
        surfMaterial = rgp.defaultMaterial;
#else
		material = rgp.defaultMaterial;
#endif
#ifndef GFX_TOOLS
    GfxBackEndData *data = frontEndDataOut;
    int count = (unsigned short)vertCount;
#endif
#ifndef GFX_TOOLS
    if (data->polyVertCount + count > 8192 || data->polyCount >= 2048)
#else
	if (frontEndDataOut->polyVertCount + vertCount > 8192 || frontEndDataOut->polyCount >= 2048)
#endif
		return;

#ifndef GFX_TOOLS
    srfPoly_t *poly = &data->polys[data->polyCount];
    poly->lmapIndex = (unsigned short)lmapIndex;
    poly->material = surfMaterial;
    poly->vertCount = (unsigned short)vertCount;
#else
	poly = &frontEndDataOut->polys[frontEndDataOut->polyCount];
#endif
	poly->surfaceType = SF_POLY;
#ifndef GFX_TOOLS
    poly->verts = &data->polyVerts[data->polyVertCount];
#else
	poly->material = material;
	poly->lmapIndex = lmapIndex;
	poly->vertCount = vertCount;
	poly->verts = &frontEndDataOut->polyVerts[frontEndDataOut->polyVertCount];
#endif
#ifndef GFX_TOOLS
    memcpy(poly->verts, verts, count * sizeof(*verts));
#else
	memcpy(poly->verts, verts, vertCount * sizeof(*verts));
	entIndex = scene.polyCount % 2048 + 2048;
	surfMaterial = Material_FromHandle(material);
#endif
#ifndef GFX_TOOLS
    R_AddDrawSurf(&poly->surfaceType, scene.polyCount % 2048 + 2048, surfMaterial, (unsigned short)lmapIndex);
#else
	R_AddDrawSurf(&poly->surfaceType, entIndex, surfMaterial, lmapIndex);
#endif
#ifndef GFX_TOOLS
    ++data->polyCount;
#else
	++frontEndDataOut->polyCount;
#endif
#ifndef GFX_TOOLS
    data->polyVertCount += count;
#else
	frontEndDataOut->polyVertCount += vertCount;
#endif
	++scene.polyCount;
}

void R_AddLightToScene(const vec_t *org, float radius, float r, float g, float b)
{
	GfxLight *light;

	if (!rg.registered)
		return;
	if (!rgp.world)
		return;
#line 505
	assert( rg.inFrame );
	if (radius <= 0.0f)
		return;
	if (scene.dlightCount >= r_dlightLimit->current.integer)
		return;


	assertMsg( scene.dlightCount < MAX_DLIGHTS, va( "%i %i", scene.dlightCount, r_dlightLimit->current.integer ) );
	light = &scene.dlights[scene.dlightCount];
	++scene.dlightCount;
	light->def = rgp.dlightDef;
	VectorCopy(org, light->position);
	light->position[3] = radius;
	light->color[0] = r;
	light->color[1] = g;
	light->color[2] = b;
}

TOOLS_STATIC byte LerpByte(byte from, byte to, float frac)
{
    return (byte)(from + (to - from) * frac);
}

TOOLS_STATIC void R_UpdateFrameFog()
{
	int fadeTime;
	float lerpPos;

	if (scene.def.time >= rg.fogSettings[4].finishTime)
	{
		rg.fogSettings[FOG_CURRENT] = rg.fogSettings[4];
	}
	else if (rg.fogSettings[3].techniqueOffset != rg.fogSettings[4].techniqueOffset)
	{
		rg.fogSettings[FOG_CURRENT] = rg.fogSettings[4];
		rg.fogSettings[4].finishTime = 0;
	}
	else
	{
		fadeTime = rg.fogSettings[4].finishTime - rg.fogSettings[4].startTime;
		if (fadeTime <= 0)
			fadeTime = 1;
		lerpPos = (float)(scene.def.time - rg.fogSettings[4].startTime) / fadeTime;
		if (lerpPos > 1.0f)
			lerpPos = 1.0f;
		rg.fogSettings[FOG_CURRENT].fogStart = (rg.fogSettings[4].fogStart - rg.fogSettings[3].fogStart) * lerpPos + rg.fogSettings[3].fogStart;
		rg.fogSettings[FOG_CURRENT].fogEnd = (rg.fogSettings[4].fogEnd - rg.fogSettings[3].fogEnd) * lerpPos + rg.fogSettings[3].fogEnd;
#line 560
		assertMsg( rg.fogSettings[FOG_CURRENT].fogStart < rg.fogSettings[FOG_CURRENT].fogEnd, va( "fogStart = %g, fogEnd = %g", rg.fogSettings[FOG_CURRENT].fogStart, rg.fogSettings[FOG_CURRENT].fogEnd ) );
		rg.fogSettings[FOG_CURRENT].density = (rg.fogSettings[4].density - rg.fogSettings[3].density) * lerpPos + rg.fogSettings[3].density;
		rg.fogSettings[FOG_CURRENT].color.array[0] = LerpByte(rg.fogSettings[3].color.array[0], rg.fogSettings[4].color.array[0], lerpPos);
		rg.fogSettings[FOG_CURRENT].color.array[1] = LerpByte(rg.fogSettings[3].color.array[1], rg.fogSettings[4].color.array[1], lerpPos);
		rg.fogSettings[FOG_CURRENT].color.array[2] = LerpByte(rg.fogSettings[3].color.array[2], rg.fogSettings[4].color.array[2], lerpPos);
		rg.fogSettings[FOG_CURRENT].color.array[3] = LerpByte(rg.fogSettings[3].color.array[3], rg.fogSettings[4].color.array[3], lerpPos);
		rg.fogSettings[FOG_CURRENT].techniqueOffset = rg.fogSettings[4].techniqueOffset;
		rg.fogSettings[FOG_CURRENT].registered = 1;
		rg.fogSettings[FOG_CURRENT].clearScreen = rg.fogSettings[4].clearScreen || rg.fogSettings[3].clearScreen;
	}

	if (rg.fogIndex)
	{
		frontEndDataOut->fogSettings = rg.fogSettings[FOG_CURRENT];

#line 579
		assertInt( frontEndDataOut->fogSettings.techniqueOffset == FOG_OFFSET_LINEAR || frontEndDataOut->fogSettings.techniqueOffset == FOG_OFFSET_EXP, frontEndDataOut->fogSettings.techniqueOffset );
	}
	else
	{
		frontEndDataOut->fogSettings.techniqueOffset = FOG_OFFSET_NONE;
	}
}

float R_GetDefaultNearClip()
{
    return I_fmax(0.01f, r_znear->current.value);
}

TOOLS_STATIC void R_SetupProjection(GfxViewParms *viewParms, float fovX, float fovY, float zNear)
{
	InfinitePerspectiveMatrix((float (*)[4])&viewParms->projectionMatrix, fovX, fovY, zNear);
	viewParms->depthHackNearClip = r_znear_depthhack->current.value;
}

void R_SetupViewProjectionMatrices(GfxViewParms *viewParms)
{
    MatrixMultiply44((const float (*)[4])&viewParms->viewMatrix,
        (const float (*)[4])&viewParms->projectionMatrix,
        (float (*)[4])&viewParms->viewProjectionMatrix);
    MatrixInverse44((const float *)&viewParms->viewProjectionMatrix,
        (float *)&viewParms->inverseViewProjectionMatrix);
}

void R_DecomposeSort(unsigned int sortValue, int *entIndex, const Material **material, int *lmapIndex)
{
#ifndef GFX_TOOLS
    unsigned int fxSort = sortValue & 0x80000000;
    int ent = fxSort ? (sortValue >> 19) & 0xfff : (sortValue >> 4) & 0xfff;
    if (ent >= 0x800)
        ent = 0x7fe;
#endif
	*entIndex = R_SortKeyEntIndex(sortValue);
#ifndef GFX_TOOLS
    *material = rgp.sortedMaterials[fxSort ? (sortValue >> 9) & 0x3ff : (sortValue >> 21) & 0x3ff];
#else
	*material = R_SortKeyMaterial(sortValue);
	if (sortValue & 0x80000000)
#endif
#ifndef GFX_TOOLS
    *lmapIndex = fxSort ? (sortValue >> 4) & 0x1f : (sortValue >> 16) & 0x1f;
#else
		*lmapIndex = sortValue & 0x1f;
	else
		*lmapIndex = (sortValue >> 12) & 0x1f;
#endif
}

void R_AddDrawSurf(const surfaceType_t *surface, int entIndex, const Material *material, int lmapIndex)
{
#ifndef GFX_TOOLS
    GfxBackEndData *data = frontEndDataOut;
#else
	unsigned int sort;
	int drawSurfIndex;
	int surfEntIndex;
	const Material *surfMaterial;
	GfxDrawSurf *drawSurf;
#endif
#line 626
	assert( rg.inFrame );


	assertInt( *surface > SF_BAD && *surface < SF_NUM_SURFACE_TYPES, *surface );
	assert( material );
	assertInt( material->info.sortedIndex >= 0 && material->info.sortedIndex < rgp.materialCount, material->info.sortedIndex );
	assert( rgp.sortedMaterials[material->info.sortedIndex] == material );
	assert( entIndex != GFXENT_WORLD );
	assertInt( entIndex >= 0 && entIndex <= ((1 << 12) - 1), entIndex );
	assertInt( (lmapIndex >= 0 && lmapIndex < rgp.world->lightmapCount) || lmapIndex == 31, lmapIndex );

#ifndef GFX_TOOLS
    if (data->drawSurfCount >= 65536)
#else
	if (frontEndDataOut->drawSurfCount >= 65536)
#endif
#ifndef GFX_TOOLS
        return;
#else
	{
		drawSurf = frontEndDataOut->drawSurfs;
#endif
#ifndef GFX_TOOLS
    GfxDrawSurf *drawSurf = &data->drawSurfs[data->drawSurfCount];
    unsigned int sort = *surface;
#else
		for (drawSurfIndex = 0; drawSurfIndex < 65536; ++drawSurfIndex, ++drawSurf)
		{
			if (drawSurf->sort & 0x80000000)
				surfEntIndex = (drawSurf->sort >> 17) & 0xfff;
			else
				surfEntIndex = drawSurf->sort & 0xfff;
			if (surfEntIndex >= 0x800)
				surfEntIndex = GFXENT_WORLD;
			surfMaterial = R_SortKeyMaterial(drawSurf->sort);
			ri.Printf(0, "surf %p type %2i ent %4i material %s\n", drawSurf->surface, *drawSurf->surface, surfEntIndex, surfMaterial->info.name);
		}
		R_Error(ERR_DROP, "MAX_DRAWSURFS ( %i ) exceeded\n", 65536);
	}

	drawSurf = &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount];
#endif
	if (*surface == SF_ENTITY && fx_sort->current.enabled)
#ifndef GFX_TOOLS
        sort += (((((unsigned int)entIndex - 4096) << 10) + material->info.sortedIndex)
            * 32 + lmapIndex) * 16;
#else
		sort = ((((entIndex - 0x4000) << 12) + material->info.sortedIndex) << 5) + lmapIndex;
#endif
	else
#ifndef GFX_TOOLS
        sort += (((material->info.sortedIndex * 32u + lmapIndex) << 12) + entIndex) * 16;
#else
		sort = (((material->info.sortedIndex << 5) + lmapIndex) << 12) + entIndex;
#endif
	drawSurf->sort = sort;
	drawSurf->surface = surface;

	assert( &scene.drawSurfs[scene.drawSurfCount] == &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount] );
	++scene.drawSurfCount;
#ifndef GFX_TOOLS
    ++data->drawSurfCount;
#else
	++frontEndDataOut->drawSurfCount;
#endif
}
// original name unknown

void R_AddDrawSurfLmap31(const surfaceType_t *surface, int entIndex, const Material *material)
{
    R_AddDrawSurf(surface, entIndex, material, 31);
}

void R_AddDrawSurfForSurface(const GfxSurface *surf, int entIndex)
{
    R_AddDrawSurf(surf->data, entIndex, surf->material, surf->lightmapIndex);
}
// original name unknown

TOOLS_STATIC void R_SwapDrawSurfs(GfxDrawSurf *a, GfxDrawSurf *b)
{
	GfxDrawSurf temp = *a;
	*a = *b;
	*b = temp;
}

TOOLS_STATIC void R_ShortSortDrawSurfs(GfxDrawSurf *lo, GfxDrawSurf *hi) // original name unknown
{
    while (hi > lo)
    {
        GfxDrawSurf *max = lo;
        for (GfxDrawSurf *p = lo + 1; p <= hi; ++p)
            if (p->sort > max->sort)
                max = p;
        GfxDrawSurf temp = *max;
        *max = *hi;
        *hi = temp;
        --hi;
    }
}

void qsortDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount)
{
    GfxDrawSurf *lostk[30];
    GfxDrawSurf *histk[30];
    if (drawSurfCount < 2)
        return;
    int stkptr = 0;
    GfxDrawSurf *lo = drawSurfs;
    GfxDrawSurf *hi = drawSurfs + drawSurfCount - 1;
    for (;;)
    {
        int size = (unsigned int)(hi - lo) / sizeof(*lo) + 1;
        if (size <= 8)
        {
            R_ShortSortDrawSurfs(lo, hi);
        }
        else
        {
            GfxDrawSurf *mid = lo + size / 2;
            R_SwapDrawSurfs(mid, lo);
            GfxDrawSurf *loguy = lo;
            GfxDrawSurf *higuy = hi + 1;
            for (;;)
            {
                do { ++loguy; } while (loguy <= hi && loguy->sort <= lo->sort);
                do { --higuy; } while (higuy > lo && higuy->sort >= lo->sort);
                if (higuy < loguy)
                    break;
                R_SwapDrawSurfs(loguy, higuy);
            }
            R_SwapDrawSurfs(lo, higuy);
            if (higuy - 1 - lo >= hi - loguy)
            {
                if (lo < higuy - 1)
                {
                    lostk[stkptr] = lo;
                    histk[stkptr++] = higuy - 1;
                }
                if (loguy < hi)
                {
                    lo = loguy;
                    continue;
                }
            }
            else
            {
                if (loguy < hi)
                {
                    lostk[stkptr] = loguy;
                    histk[stkptr++] = hi;
                }
                if (lo < higuy - 1)
                {
                    hi = higuy - 1;
                    continue;
                }
            }
        }
        if (--stkptr < 0)
            return;
        lo = lostk[stkptr];
        hi = histk[stkptr];
    }
}


TOOLS_STATIC int R_DynamicShadowType()
{
    if (r_rendererInUse->current.integer == 2)
        return 0;
    if (sc_enable->current.enabled)
        return 1;
    return 0;
}

void R_SortDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount)
{
    qsortDrawSurfs(drawSurfs, drawSurfCount);
}

void R_AddBModelSurfaces(GfxSceneEntity *sceneEnt, int entIndex)
{
	const GfxBrushModel *bmodel;
	const GfxSurface *surf;
	int surfIndex;
	int index;

#line 884
	assert( sceneEnt );
	assert( sceneEnt->cullState == CULL_STATE_OUT );
	sceneEnt->cullState = CULL_STATE_IN;

	if (!r_drawBModels->current.enabled)
		return;

	bmodel = sceneEnt->u.bmodel;

	assert( bmodel );
	surfIndex = bmodel->startSurfIndex;
	for (index = 0; index < bmodel->surfaceCount; ++index, ++surfIndex)
	{
		surf = &rgp.world->surfaces[surfIndex];
		R_AddDrawSurfForSurface(surf, entIndex);
	}
}

void R_AddXModelSurfaces(int entIndex)
{
	GfxSceneEntity *sceneEnt;
	GfxEntity *ent;
	GfxModelSurface *surface;
	const Material *material;
	int triCount;
	int vertCount;
	int surfIndex;
	sceneEnt = &scene.sceneEnts[entIndex];
#line 911
	assert( sceneEnt );

	ent = &scene.def.entities[entIndex];
	assert( ent );

	triCount = 0;
	vertCount = 0;
	surface = (GfxModelSurface *)sceneEnt->surfs;
	for (surfIndex = 0; surfIndex < sceneEnt->surfCount; ++surfIndex)
	{
		material = sceneEnt->materials[surfIndex];
		if (!material)
			continue;
#ifndef GFX_TOOLS
        R_AddDrawSurf(&surface->surfType, surface->surfType == 5 ? 2047 : entIndex, material, 31);
#else
		R_AddDrawSurf(&surface->surfType, entIndex, material, 31);
#endif
		if (r_showTriCounts->current.enabled)
#ifndef GFX_TOOLS
            triCount += surface->xsurf->triCount;
#else
			triCount += XSurfaceGetNumTris(surface->xsurf);
#endif
		else if (r_showVertCounts->current.enabled)
#ifndef GFX_TOOLS
            vertCount += surface->xsurf->vertCount;
#else
			vertCount += XSurfaceGetNumVerts(surface->xsurf);
#endif
		surface = (GfxModelSurface *)((byte *)surface + s_XModelSurfaceSize[surface->surfType]);
	}
	if (r_showTriCounts->current.enabled)
		R_AddScaledDebugString(&frontEndDataOut->debugGlobals, rg.debugViewParms, ent->origin, colorCyan, va("%i", triCount));
	else if (r_showVertCounts->current.enabled)
		R_AddScaledDebugString(&frontEndDataOut->debugGlobals, rg.debugViewParms, ent->origin, colorCyan, va("%i", vertCount));
	else if (r_showSurfCounts->current.enabled)
		R_AddScaledDebugString(&frontEndDataOut->debugGlobals, rg.debugViewParms, ent->origin, colorCyan, va("%i", sceneEnt->surfCount));
}
// original name unknown

TOOLS_STATIC void R_SceneAddWorldSurfaces(const GfxViewParms *viewParms, int cameraCell)
{
    if (rgp.world && rgp.world->cells)
        R_AddWorldSurfacesDpvs(viewParms, cameraCell);
}
// original name unknown

MaterialTechniqueType R_SceneLitTechnique()
{
#ifndef GFX_TOOLS
    if (r_zFeather->current.enabled && dx.renderTargets[6].colorSurface)
#endif
#ifndef GFX_TOOLS
        return (MaterialTechniqueType)0x18;
    return (MaterialTechniqueType)0x15;
#else
	return TECHNIQUE_EMISSIVE;
#endif
}

TOOLS_STATIC void R_DrawPointLightSurfs(const PointLightPartition *partitions, int lightCount) // original name unknown
{
    for (int i = 0; i < lightCount; ++i)
    {
        const GfxLight *light = partitions[i].light;
        GfxDrawSurf *surfs = scene.drawSurfs + partitions[i].firstDrawSurf;
        int count = partitions[i].drawSurfCount;
        R_AddCmdDrawFullScreenColoredQuad(0.0f, 0.0f, 1.0f, 1.0f,
            colorWhite, rgp.clearAlphaStencilMaterial);
        R_AddCmdLightProperties(0, light);
#ifndef GFX_TOOLS
        R_AddCmdDrawSurfs(surfs, count, (MaterialTechniqueType)0x12, (GfxDrawSurfOrder)0);
#else
        R_AddCmdDrawSurfsOrder0(surfs, count, TECHNIQUE_POINTLIGHT);
#endif
    }
}

void R_GetClearColor(float *color)
{
	if (rg.fogSettings[FOG_CURRENT].registered)
#ifndef GFX_TOOLS
    {
#endif
		Byte4UnpackBgra(rg.fogSettings[FOG_CURRENT].color.array, color);
#ifndef GFX_TOOLS
        color[3] = 1.0f;
    }
#endif
#ifndef GFX_TOOLS
    else
    {
#else
	else if (frontEndDataOut->frameCount & 1)
		Byte4UnpackRgba(r_clearColor2->current.color, color);
	else
#endif
		Byte4UnpackRgba(r_clearColor->current.color, color);
	color[3] = 1.0f;
}
#ifndef GFX_TOOLS
}
#endif

#ifndef GFX_TOOLS
void R_AddClearCommandsForFrameBuffer(int dynamicShadowType)
#else
void R_AddClearCommandsForFrameBuffer()
#endif
{
#ifndef GFX_TOOLS
    int flags;
    if (dx.multiSampleQuality && (dynamicShadowType == 1
        || (r_rendererInUse->current.integer != 2
            && r_zFeather->current.enabled && dx.renderTargets[6].colorSurface)))
        flags = 1;
    else
        flags = 7;
#endif
	float color[4];

	R_GetClearColor(color);
#ifndef GFX_TOOLS
    R_AddCmdClearScreen(flags, color, 1.0f, 0);
#else
	R_AddCmdClearScreen(6, color, 1.0f, 0);
#endif
}
// original name unknown

void R_AddClearCommandsForFrameBufferCopy(int dynamicShadowType)
{
#ifndef GFX_TOOLS
    R_AddClearCommandsForFrameBuffer(dynamicShadowType);
#else
	R_AddClearCommandsForFrameBuffer();
#endif
}
#ifndef GFX_TOOLS
void R_ClearFloatZ() // original name unknown
{
	R_AddCmdClearScreen(6, colorWhite, 1.0f, 0);
	R_AddCmdDrawFullScreenColoredQuad(0.0f, 0.0f, 1.0f, 1.0f, colorWhite, rgp.shadowClearMaterial);
}
#endif

int R_SceneNoMultiSample() // original name unknown
{
    return !dx.multiSampleQuality;
}

int R_BeginDelayedDrawing();
void R_EndDelayedDrawing(int marker);

TOOLS_STATIC void R_RenderSceneDepth(int viewIndex, const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount, int dynamicShadowType) // original name unknown
{
#ifndef GFX_TOOLS
    if (r_rendererInUse->current.integer != 2 && r_zFeather->current.enabled
        && dx.renderTargets[6].colorSurface)
    {
        if (!R_BeginDrawGroupSection(0))
        {
            R_AddCmdSetRenderTarget((GfxRenderTargetId)6);
            R_ClearFloatZ();
        }
        if (delayedGroup[0].isIssuingGlue)
        {
            R_EndDelayedDrawing(delayedGroup[0].begin);
            delayedGroup[0].isIssuingGlue = false;
        }
        delayedGroup[0].perView[viewIndex] = R_BeginDelayedDrawing();
        R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
        R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)2, (GfxDrawSurfOrder)0);
        R_EndDrawGroupLoop(0, viewIndex);
        R_EndDrawGroupSection(0);
    }
    else if (dynamicShadowType == 1)
#else
	if (dynamicShadowType == 1)
#endif
	{
		if (!R_BeginDrawGroupSection(0))
		{
			R_AddCmdSetRenderTarget(R_RENDERTARGET_DYNAMICSHADOWS);
			R_AddCmdClearScreen(7, colorWhite, 1.0f, 0);
		}
		R_BeginDrawGroupLoop(0, viewIndex);
#line 1140
		assert( rg.lodParmsValid );
		R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
#ifndef GFX_TOOLS
        R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)0, (GfxDrawSurfOrder)0);
#else
		R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_DEPTH_PREPASS);
#endif
		R_EndDrawGroupLoop(0, viewIndex);
		R_EndDrawGroupSection(0);
	}
}
// original name unknown

TOOLS_STATIC bool R_ScenePointLightsEnabled()
{
    if (r_rendererInUse->current.integer == 2)
        return false;
    if (r_dlightLimit->current.integer)
        return true;
    return false;
}

TOOLS_STATIC void R_RenderSceneDx7(int viewIndex, const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount) // original name unknown
{
#line 1165
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
#ifndef GFX_TOOLS
    R_AddClearCommandsForFrameBuffer(0);
#else
	R_AddClearCommandsForFrameBuffer();
#endif
	R_AddCmdLightProperties(0, &rgp.world->sunLight);
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)1, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_SKY);
#endif
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)6, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_LIGHTMAP);
#endif
	R_AddCmdDrawSun(viewIndex);
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)0x15, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_EMISSIVE);
#endif
}

TOOLS_STATIC void R_RenderSceneFullbright(int viewIndex, const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount) // original name unknown
{
	if (!R_BeginDrawGroupSection(3))
	{
		R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
		R_AddCmdSetViewport(0, 0, vidConfig.width, vidConfig.height);
#ifndef GFX_TOOLS
        R_AddClearCommandsForFrameBuffer(0);
#else
		R_AddClearCommandsForFrameBuffer();
#endif
	}
	R_BeginDrawGroupLoop(3, viewIndex);
#line 1188
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)3, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_UNLIT);
#endif
	R_AddCmdDrawSun(viewIndex);
	R_EndDrawGroupLoop(3, viewIndex);
	R_EndDrawGroupSection(3);

	if (!R_BeginDrawGroupSection(4))
		R_AddCmdSetViewport(0, 0, vidConfig.width, vidConfig.height);
	R_BeginDrawGroupLoop(4, viewIndex);

#line 1202
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
}

TOOLS_STATIC void R_RenderSceneDebugShader(const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount) // original name unknown
{
#line 1209
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
#ifndef GFX_TOOLS
    R_AddClearCommandsForFrameBuffer(0);
#else
	R_AddClearCommandsForFrameBuffer();
#endif
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)0x21, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_DEBUG_BUMPMAP);
#endif
}


TOOLS_STATIC void R_RenderSceneNormal(int viewIndex, const GfxViewParms *viewParms, const GfxSceneRenderOptions *options, // original name unknown
	GfxDrawSurf *drawSurfs, int drawSurfCount, int dynamicShadowType, const ShadowCookieList *shadows,
	const PointLightPartition *partitions, int lightCount)
{
	R_RenderSceneDepth(viewIndex, viewParms, drawSurfs, drawSurfCount, dynamicShadowType);
	if (dynamicShadowType == 1)
		R_DrawShadowCookies(viewIndex, viewParms, shadows);

	if (!R_BeginDrawGroupSection(2))
	{
		R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
		R_AddCmdSetViewport(0, 0, vidConfig.width, vidConfig.height);
#ifndef GFX_TOOLS
        R_AddClearCommandsForFrameBuffer(dynamicShadowType);
#else
		R_AddClearCommandsForFrameBuffer();
#endif
		R_AddCmdLightProperties(0, &rgp.world->sunLight);
	}
	R_BeginDrawGroupLoop(2, viewIndex);
#line 1236
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)1, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_SKY);
#endif
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)6, (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_LIGHTMAP);
#endif
	R_AddCmdDrawSun(viewIndex);
	if (!R_EndDrawGroupLoop(2, viewIndex) && options->fullScreen)
		R_AddCmdApplyEarlyPostEffects();
	R_EndDrawGroupSection(2);

	R_BeginDrawGroupSection(3);
	R_BeginDrawGroupLoop(3, viewIndex);

#line 1252
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_DrawPointLightSurfs(partitions, lightCount);
#ifndef GFX_TOOLS
    R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, R_SceneLitTechnique(), (GfxDrawSurfOrder)0);
#else
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_EMISSIVE);
#endif
	R_EndDrawGroupLoop(3, viewIndex);
	R_EndDrawGroupSection(3);

	R_BeginDrawGroupSection(4);
	R_BeginDrawGroupLoop(4, viewIndex);

#line 1263
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	if (options->fullScreen)
		R_AddCmdApplyLatePostEffects(options->blurRadius);
	R_AddCmdDrawSunPostEffects(viewIndex);
}

TOOLS_STATIC void R_RenderSceneMode(int viewIndex, const GfxViewParms *viewParms, // original name unknown
    const GfxSceneRenderOptions *options, GfxDrawSurf *drawSurfs, int drawSurfCount,
    int dynamicShadowType, const ShadowCookieList *shadows,
    const PointLightPartition *partitions, int lightCount)
{
    if (r_fullbright->current.enabled)
        R_RenderSceneFullbright(viewIndex, viewParms, drawSurfs, drawSurfCount);
    else if (r_rendererInUse->current.integer == 2)
        R_RenderSceneDx7(viewIndex, viewParms, drawSurfs, drawSurfCount);
    else if (r_debugShader->current.integer)
        R_RenderSceneDebugShader(viewParms, drawSurfs, drawSurfCount);
    else
        R_RenderSceneNormal(viewIndex, viewParms, options, drawSurfs, drawSurfCount,
            dynamicShadowType, shadows, partitions, lightCount);
}

#ifndef GFX_TOOLS
static void R_GenerateSceneCommands(const GfxViewParms *viewParmsDpvs, int viewIndex, // original name unknown
    const GfxViewParms *viewParmsDraw, const GfxSceneRenderOptions *options)
#else
static void R_GenerateSceneCommands(int viewIndex, const GfxViewParms *viewParmsDpvs, const GfxViewParms *viewParmsDraw, const GfxSceneRenderOptions *options)
#endif
{
#ifndef GFX_TOOLS
    int cell = R_CellForPoint(viewParmsDpvs->origin);
    R_SceneAddWorldSurfaces(viewParmsDpvs, cell);
#else
	int drawSurfCount;
	GfxDrawSurf *drawSurfs;
	ShadowCookieList shadows;
	int dynamicShadowType;
	PointLightPartition partitions[256];
	int lightCount;

	R_SceneAddWorldSurfaces(viewParmsDpvs, R_CellForPoint(viewParmsDpvs->origin));
#endif
#ifndef GFX_TOOLS
    ri.CG_AddMarks();
#else
	CG_AddMarks();
#endif
#ifndef GFX_TOOLS
    ri.FX_UpdateAndDraw();
#else
	FX_UpdateAndDraw();
#endif
#ifndef GFX_TOOLS
    int drawSurfCount = scene.drawSurfCount;
#else
	drawSurfCount = scene.drawSurfCount;
#endif
#ifndef GFX_TOOLS
    GfxDrawSurf *drawSurfs = scene.drawSurfs;
#else
	drawSurfs = scene.drawSurfs;
#endif
	qsortDrawSurfs(drawSurfs, drawSurfCount);
#ifndef GFX_TOOLS
    ShadowCookieList shadows;
    int dynamicShadowType = R_DynamicShadowType();
#else
	dynamicShadowType = R_DynamicShadowType();
#endif
	if (dynamicShadowType)
#ifndef GFX_TOOLS
        R_GenerateShadowCookies(viewParmsDraw, &shadows);
#else
		R_GenerateShadowCookies(viewParmsDpvs, viewParmsDraw, &shadows);
#endif
#ifndef GFX_TOOLS
    PointLightPartition partitions[256];
    int lightCount = 0;
#else
	lightCount = 0;
#endif
	if (R_ScenePointLightsEnabled())
		lightCount = R_GetPointLightPartitions(drawSurfs, drawSurfCount, partitions, 256);
	R_RenderSceneMode(viewIndex, viewParmsDraw, options, drawSurfs, drawSurfCount, dynamicShadowType, &shadows, partitions, lightCount);
	if (r_showTris->current.integer)
	{
		if (r_showTris->current.integer & 2)
			R_AddCmdClearScreen(6, colorWhite, 1.0f, 0);
#ifndef GFX_TOOLS
        R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, (MaterialTechniqueType)0x1d, (GfxDrawSurfOrder)0);
#else
		R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_WIREFRAME_SOLID);
#endif
	}
	R_UnlockSkinnedCache();
	if (dynamicShadowType == 1 && sc_showOverlay->current.enabled)
		R_DrawShadowCookieOverlay();
}

void R_ClearScene()
{
#line 1371
	assert( rg.inFrame );
	assert( Sys_IsMainThread() || Sys_IsRenderThread() );

#ifndef GFX_TOOLS
    GfxBackEndData *data;

    scene.viewCount++;
#else
	++scene.viewCount;



	assertInt( scene.def.entityCount >= 0 && scene.def.entityCount <= ARRAY_COUNT(scene.sceneEnts), scene.def.entityCount );
	assertInt( scene.sceneEntMaterialCount >= 0 && scene.sceneEntMaterialCount <= ARRAY_COUNT(scene.sceneMaterials), scene.sceneEntMaterialCount );
	memset(scene.sceneEnts, 0xb0, scene.def.entityCount * sizeof(scene.sceneEnts[0]));
	memset(scene.sceneMaterials, 0xb0, scene.sceneEntMaterialCount * sizeof(scene.sceneMaterials[0]));
#endif

	scene.dlightCount = 0;
	scene.drawSurfCount = 0;
	scene.drawSurfs = &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount];
	scene.polyCount = 0;
	scene.def.entityCount = 0;
	scene.def.entities = &frontEndDataOut->entities[frontEndDataOut->entityCount];
	scene.sceneEntMaterialCount = 0;
	R_ClearDpvsScene();
}

#ifndef GFX_TOOLS
static void R_SetViewParmsForScene(GfxViewParms *viewParms, const refdef_t *refdef)
#else
static void R_SetViewParmsForScene(const refdef_t *refdef, GfxViewParms *viewParms)
#endif
{
	float zNear;

	memset(viewParms, 0, sizeof(*viewParms));
	viewParms->viewport.X = refdef->x;
	viewParms->viewport.Y = refdef->y;
	viewParms->viewport.Width = refdef->width;
	viewParms->viewport.Height = refdef->height;
	viewParms->viewport.MinZ = 0.0f;
	viewParms->viewport.MaxZ = 1.0f;
	VectorCopy(refdef->vieworg, viewParms->origin);
	VectorCopy(refdef->viewaxis[0], viewParms->axis[0]);
	VectorCopy(refdef->viewaxis[1], viewParms->axis[1]);
	VectorCopy(refdef->viewaxis[2], viewParms->axis[2]);
	MatrixForViewer((float (*)[4])&viewParms->viewMatrix, viewParms->origin, viewParms->axis);
	if (refdef->zNear > 0.0f)
		zNear = refdef->zNear;
	else
		zNear = R_GetDefaultNearClip();
	R_SetupProjection(viewParms, refdef->fov_x, refdef->fov_y, zNear);
	R_SetupViewProjectionMatrices(viewParms);
}
// original name unknown

TOOLS_STATIC void R_SetSceneRenderOptions(const refdef_t *refdef, GfxSceneRenderOptions *postProcessParms)
{
	int fullScreen;

#line 1433
	assert( refdef );
	assert( postProcessParms );
	assertFloat( refdef->blurRadius >= 0.0f, refdef->blurRadius );

	postProcessParms->blurRadius = refdef->blurRadius;
	fullScreen = refdef->width == vidConfig.width && refdef->height == vidConfig.height;
	postProcessParms->fullScreen = fullScreen;
}
#pragma intrinsic(tan)

void R_SetLodOrigin(const refdef_t *refdef)
{
    float invFovScale;

#ifdef GFX_TOOLS
    rg.lodParmsValid = 1;
#endif

    if (r_lockPvs->modified)
    {
        ri.Dvar_ClearModified(r_lockPvs);
#ifndef GFX_TOOLS
        R_SetViewParmsForScene(&lockPvsViewParms, refdef);
#else
        R_SetViewParmsForScene(refdef, &lockPvsViewParms);
#endif
    }
    if (r_lockPvs->current.enabled)
        VectorCopy(lockPvsViewParms.origin, rg.lodParms.origin);
    else
        VectorCopy(refdef->vieworg, rg.lodParms.origin);
    rg.lodParms.scale = r_lodScale->current.value;
    rg.lodParms.bias = r_lodBias->current.value;
    if (refdef->fov_x != 80.0f)
    {
        float halfFov = refdef->fov_x * 0.5f;
        invFovScale = (float)(tan(halfFov * (M_PI / 180.0f))
            / tan(DEG2RAD(80.0f * 0.5f)));
        rg.lodParms.scale *= invFovScale;
        rg.lodParms.bias *= invFovScale;
    }
}
#pragma function(tan)

void R_RenderScene(const refdef_t *refdef)
{
#ifdef GFX_TOOLS
	GfxViewParms *viewParmsDraw;
	const GfxViewParms *viewParmsDpvs;
	GfxSceneRenderOptions postProcessParms;
#endif
#line 1479
	assert( refdef->fov_x > 0 );
	assert( refdef->fov_y > 0 );
	assert( refdef->height > 0 );
	assert( refdef->width > 0 );
	assertInt( refdef->viewIndex >= 0 && refdef->viewIndex < 1, refdef->viewIndex );

	if (!rg.registered)
		return;
#ifndef GFX_TOOLS
    RB_LogPrint("====== R_RenderScene ======\n");
#endif
	if (r_norefresh->current.enabled)
		return;
	if (!rgp.world)
#ifndef GFX_TOOLS
        R_Error(ERR_DROP, "\x15R_RenderScene: NULL worldmodel");
#else
		R_Error(ERR_DROP, "R_RenderScene: NULL worldmodel");
#endif

	scene.def.time = refdef->time;
	scene.def.floatTime = scene.def.time * 0.001f;
	VectorCopy(refdef->vieworg, rg.viewOrg);
	VectorCopy(refdef->viewaxis[0], rg.viewDir);

#ifndef GFX_TOOLS
    GfxBackEndData *data = frontEndDataOut;
    GfxViewParms *viewParmsDraw = &data->viewParms[data->viewParmCount++];
#else
	viewParmsDraw = R_AllocViewParms();
#endif
#ifndef GFX_TOOLS
    R_SetViewParmsForScene(viewParmsDraw, refdef);
#else
	R_SetViewParmsForScene(refdef, viewParmsDraw);
	R_SetSceneRenderOptions(refdef, &postProcessParms);
	R_SetLodOrigin(refdef);
#endif



	assert( rg.lodParmsValid );
#ifndef GFX_TOOLS
    GfxSceneRenderOptions postProcessParms;
    postProcessParms.blurRadius = refdef->blurRadius;
    postProcessParms.fullScreen = refdef->width == vidConfig.width && refdef->height == vidConfig.height;
    const GfxViewParms *cullView = r_lockPvs->current.enabled ? &lockPvsViewParms : viewParmsDraw;
#else
	viewParmsDpvs = r_lockPvs->current.enabled ? &lockPvsViewParms : viewParmsDraw;
#endif

#line 1523
	assert( viewParmsDraw->viewport.Width > 0 );
	assert( viewParmsDraw->viewport.Height > 0 );

	R_UpdateFrameFog();
#ifndef GFX_TOOLS
    R_GenerateSceneCommands(cullView, refdef->viewIndex, viewParmsDraw, &postProcessParms);
#else
	R_GenerateSceneCommands(refdef->viewIndex, viewParmsDpvs, viewParmsDraw, &postProcessParms);
#endif
	if (r_debugEntCounts->current.integer && scene.def.entityCount > r_debugEntCounts->current.integer)
	{
		ri.Dvar_SetInt(r_debugEntCounts, 0);
		R_DumpSceneEntities();
	}
}

#ifdef GFX_TOOLS
void R_Ed_SetSceneParms(const float *org, const float (*axis)[3], const float *projection)
{
	GfxViewParms *viewParms;

	assert( org );
	assert( axis );
	assert( projection );

	viewParms = R_AllocViewParms();
	memset(&scene.def, 0, sizeof(scene.def));
	memset(viewParms, 0, sizeof(*viewParms));
	scene.def.time = ri.Milliseconds();
	scene.def.floatTime = scene.def.time * 0.001f;
	VectorCopy(org, viewParms->origin);
	AxisCopy(axis, viewParms->axis);
	MatrixForViewer((float (*)[4])&viewParms->viewMatrix, org, axis);
	viewParms->viewport.Width = dx.windows[dx.targetWindowIndex].width;
	viewParms->viewport.Height = dx.windows[dx.targetWindowIndex].height;
	viewParms->viewport.MinZ = 0.0f;
	viewParms->viewport.MaxZ = 1.0f;

	VectorCopy(org, rg.lodParms.origin);
	rg.lodParms.scale = r_lodScale->current.value;
	rg.lodParms.bias = r_lodBias->current.value;

	memcpy(&viewParms->projectionMatrix, projection, sizeof(viewParms->projectionMatrix));
	viewParms->depthHackNearClip = -projection[14];
	R_SetupViewProjectionMatrices(viewParms);
	VectorCopy(org, rg.viewOrg);
	VectorCopy(axis[0], rg.viewDir);
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddClearCommandsForFrameBuffer();
}

void R_Ed_SetupZ(const float *org, const float (*axis)[3], float scale)
{
	float projection[4][4];
	float invScale;

#line 1584
	assert( scale != 0 );
	invScale = 1.0f / scale;
	OrthographicMatrix(projection, dx.windows[dx.targetWindowIndex].width * invScale, dx.windows[dx.targetWindowIndex].height * invScale, -262144.0f);
	R_Ed_SetSceneParms(org, axis, projection[0]);
}

void R_Ed_SetupCamera(const float *org, const float (*axis)[3], float fovX, float fovY)
{
	float projection[4][4];

	InfinitePerspectiveMatrix(projection, fovX, fovY, R_GetDefaultNearClip());
	R_Ed_SetSceneParms(org, axis, projection[0]);
}
#endif

int marker_r_scene;
