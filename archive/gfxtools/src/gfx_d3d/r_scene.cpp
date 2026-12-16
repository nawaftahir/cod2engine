// Scene setup, draw surface list and view rendering.
#include "r_scene.h"

__declspec(align(128)) GfxScene scene;
int r_sceneUnknown1 = 0; // unreferenced in retail, name unknown
static GfxViewParms lockPvsViewParms = { 0 };
surfaceType_t s_entitySurface = (surfaceType_t)2;
byte s_XModelSurfaceSize[8] = {0, 0, 0, 16, 56, 0, 0, 0};

void Byte4UnpackRgba(const byte *from, float *to)
{
    const float oneOver255 = 0.003921568859368563f;
    to[0] = from[0] * oneOver255;
    to[1] = from[1] * oneOver255;
    to[2] = from[2] * oneOver255;
    to[3] = from[3] * oneOver255;
}

void Byte4UnpackBgra(const byte *from, float *to)
{
    const float oneOver255 = 0.003921568859368563f;
    to[0] = from[2] * oneOver255;
    to[1] = from[1] * oneOver255;
    to[2] = from[0] * oneOver255;
    to[3] = from[3] * oneOver255;
}

// Names unconfirmed; Retail 10023710/30 and 10023730/36, uncalled retail copies of the sort-key decode.
int R_SortKeyEntIndex(unsigned int sortKey)
{
	int entIndex = ((sortKey & 0x80000000) ? sortKey >> 17 : sortKey) & 0xfff;
	if (entIndex >= 0x800)
		entIndex = GFXENT_WORLD;
	return entIndex;
}

Material *R_SortKeyMaterial(unsigned int sortKey)
{
	return rgp.sortedMaterials[(sortKey & 0x80000000) ? (sortKey >> 5) & 0xfff : (sortKey >> 17) & 0xfff];
}


































// Names unconfirmed; Retail 10023760/13 and 10023770/29, uncalled retail copies (zero 52 and 116 bytes).
void R_ClearSceneEntityRecord(GfxSceneEntity *sceneEnt)
{
	assert( sceneEnt );
	memset(sceneEnt, 0, sizeof(*sceneEnt));
}



static void R_ClearEntityRecord(GfxEntity *ent)
{
	assert( ent );
	memset(ent, 0, sizeof(*ent));
}


// Retail 10023780/128; private helper name unconfirmed.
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
    GfxSceneEntity *sceneEnt[2];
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
    sceneEnt[0] = &scene.sceneEnts[index0];
    sceneEnt[1] = &scene.sceneEnts[index1];
    switch (type)
    {
    case 0:
        return (int)DObjGetModel(sceneEnt[0]->u.obj, 0) - (int)DObjGetModel(sceneEnt[1]->u.obj, 0);
    case 1:
    case 2:
        return (int)sceneEnt[0]->u.model - (int)sceneEnt[1]->u.model;
    case 3:
        return sceneEnt[0]->u.bmodel - sceneEnt[1]->u.bmodel;
    default:
        return ent0->customMaterial - ent1->customMaterial;
    }

}

// Name unconfirmed; Retail out-of-line copy 100238d0.
static int R_CountMatchingSceneEntities(const int *sortedIndices, int entIndex)
{
    int nextIndex;
    for (nextIndex = entIndex + 1; nextIndex != scene.def.entityCount; ++nextIndex)
    {
        if (R_CompareDumpSceneEntities(&sortedIndices[entIndex], &sortedIndices[nextIndex]))
            break;
    }
    return nextIndex - entIndex;
}

// Name unproven (inlined into R_RenderScene on Mac; comparator name is from Mac debug info).
static void R_DumpSceneEntities()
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
            Com_Printf("%s\n", XModelGetName(DObjGetModel(sceneEnt->u.obj, 0)));
            break;
        }
        case 1:
        case 2:
        {
            Com_Printf("%s\n", XModelGetName(sceneEnt->u.model));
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













static int R_AllocSceneEntity()
{
	static int warnCount;
	int entIndex;

	assert( rg.inFrame );

	if (!r_drawEntities->current.enabled)
		return -1;

	entIndex = scene.def.entityCount;
	if ((unsigned int)entIndex < ARRAY_COUNT(scene.sceneEnts))
	{
		if ((unsigned int)frontEndDataOut->entityCount < ARRAY_COUNT(frontEndDataOut->entities))
		{





			assert( &frontEndDataOut->entities[frontEndDataOut->entityCount] == &scene.def.entities[entIndex] );
			++frontEndDataOut->entityCount;
			++scene.def.entityCount;
			return entIndex;
		}
		if (warnCount != frontEndDataOut->frameCount)
		{
			warnCount = frontEndDataOut->frameCount;
			ri.Printf(2, "too many visible models (more than %i)\n", 2046);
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




// Retail 10023cc0/128; private helper name unconfirmed.
GfxEntity *R_AddModelRefEntity(const GfxEntity *refEnt, GfxModel sceneModel, const centity_s *cent)
{
	int entIndex;
	GfxSceneEntity *sceneEnt;
	GfxEntity *ent;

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
	return ent;
}










// PC 1.0 10023d40: resolve the scene record from the entity-array index.
void R_UpdateGfxEntityBounds(GfxEntity *ent)
{
	int entIndex;

	assert( ent );

	entIndex = ent - scene.def.entities;
	assertInt( (entIndex >= 0) && (entIndex < ARRAY_COUNT(scene.sceneEnts)), entIndex );
	R_UpdateXModelBounds(&scene.sceneEnts[entIndex], ent);
}



// Retail 10023d70/61: bounds must precede DObj surface publication.
void R_SkinGfxEntity(GfxEntity *ent)
{
	int entIndex;
	GfxSceneEntity *sceneEnt;

	assert( ent );

	entIndex = ent - scene.def.entities;
	assertInt( (entIndex >= 0) && (entIndex < ARRAY_COUNT(scene.sceneEnts)), entIndex );
	sceneEnt = &scene.sceneEnts[entIndex];
	R_UpdateXModelBounds(sceneEnt, ent);
	R_SkinSceneDObj(sceneEnt, ent);
}



// Retail 10023db0/209: higher entity types warn before allocation is attempted.
GfxEntity *R_AddRefEntityToScene(const GfxEntity *refEnt, GfxModel sceneModel, const centity_s *cent)
{
	static int refEntityWarnFrame;
	int entIndex;

	assert( rg.registered );

	if (refEnt->reType <= RT_LAST_DYNAMIC_XMODEL)
		return R_AddModelRefEntity(refEnt, sceneModel, cent);


	assert( !cent );

	if (com_statmon->current.enabled && (unsigned int)frontEndDataOut->entityCount >= 1841)
		ri.StatMon_Warning(5, 3000, "gfx/2d/warning@models.jpg");
	if (refEnt->reType < 0 || refEnt->reType >= RT_MAX_REF_ENTITY_TYPE)
		R_Error(ERR_DROP, "R_AddRefEntityToScene: bad reType %i", refEnt->reType);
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

// name unconfirmed (refexport slot 24); entry layout unknown, 17 floats each
void R_ResetEntries(int count, float (*entries)[17])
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




void R_AddPolyToScene(MaterialHandle material, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts)
{
	srfPoly_t *poly;
	int entIndex;
	const Material *surfMaterial;

	assertInt( lmapIndex >= 0 && lmapIndex < rgp.world->lightmapCount || lmapIndex == 31, lmapIndex );
	assertInt( vertCount >= 3, vertCount );
	assert( verts );

	if (!rg.registered)
		return;



	assert( rg.inFrame );
	if (!material)
		material = rgp.defaultMaterial;
	if (frontEndDataOut->polyVertCount + vertCount > 8192 || frontEndDataOut->polyCount >= 2048)
		return;

	poly = &frontEndDataOut->polys[frontEndDataOut->polyCount];
	poly->surfaceType = SF_POLY;
	poly->material = material;
	poly->lmapIndex = lmapIndex;
	poly->vertCount = vertCount;
	poly->verts = &frontEndDataOut->polyVerts[frontEndDataOut->polyVertCount];
	memcpy(poly->verts, verts, vertCount * sizeof(*verts));
	entIndex = scene.polyCount % 2048 + 2048;
	surfMaterial = Material_FromHandle(material);
	R_AddDrawSurf(&poly->surfaceType, entIndex, surfMaterial, lmapIndex);
	++frontEndDataOut->polyCount;
	frontEndDataOut->polyVertCount += vertCount;
	++scene.polyCount;
}














void R_AddLightToScene(const vec_t *org, float radius, float r, float g, float b)
{
	GfxLight *light;

	if (!rg.registered)
		return;
	if (!rgp.world)
		return;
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

// Retail 10024050/37; KisakCOD name.
static byte LerpByte(byte from, byte to, float frac)
{
    return (byte)(from + (to - from) * frac);
}








static void R_UpdateFrameFog()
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





		assertInt( frontEndDataOut->fogSettings.techniqueOffset == FOG_OFFSET_LINEAR || frontEndDataOut->fogSettings.techniqueOffset == FOG_OFFSET_EXP, frontEndDataOut->fogSettings.techniqueOffset );
	}
	else
	{
		frontEndDataOut->fogSettings.techniqueOffset = FOG_OFFSET_NONE;
	}
}

// Names unconfirmed; retail 10024280/46, 100242b0/46, 100242e0/32: uncalled copies of
// pieces of R_SetViewParmsForScene.
float R_GetDefaultNearClip()
{
    return I_fmax(0.01f, r_znear->current.value);
}

static void R_SetupProjection(GfxViewParms *viewParms, float fovX, float fovY, float zNear)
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
// Mac name R_DecomposeSort; retail 10024310/102, inlined in R_AddShadowReceivers.
void R_DecomposeSort(unsigned int sortValue, int *entIndex, const Material **material, int *lmapIndex)
{
	*entIndex = R_SortKeyEntIndex(sortValue);
	*material = R_SortKeyMaterial(sortValue);
	if (sortValue & 0x80000000)
		*lmapIndex = sortValue & 0x1f;
	else
		*lmapIndex = (sortValue >> 12) & 0x1f;
}
// Retail 10024380/117; unsigned arithmetic preserves packed-key wraparound.
void R_AddDrawSurf(const surfaceType_t *surface, int entIndex, const Material *material, int lmapIndex)
{
	unsigned int sort;
	int drawSurfIndex;
	int surfEntIndex;
	const Material *surfMaterial;
	GfxDrawSurf *drawSurf;
	assert( rg.inFrame );


	assertInt( *surface > SF_BAD && *surface < SF_NUM_SURFACE_TYPES, *surface );
	assert( material );
	assertInt( material->info.sortedIndex >= 0 && material->info.sortedIndex < rgp.materialCount, material->info.sortedIndex );
	assert( rgp.sortedMaterials[material->info.sortedIndex] == material );
	assert( entIndex != GFXENT_WORLD );
	assertInt( entIndex >= 0 && entIndex <= ((1 << 12) - 1), entIndex );
	assertInt( (lmapIndex >= 0 && lmapIndex < rgp.world->lightmapCount) || lmapIndex == 31, lmapIndex );

	if (frontEndDataOut->drawSurfCount >= 65536)
	{
		drawSurf = frontEndDataOut->drawSurfs;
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
	if (*surface == SF_ENTITY && fx_sort->current.enabled)
		sort = ((((entIndex - 0x4000) << 12) + material->info.sortedIndex) << 5) + lmapIndex;
	else
		sort = (((material->info.sortedIndex << 5) + lmapIndex) << 12) + entIndex;
	drawSurf->sort = sort;
	drawSurf->surface = surface;























	assert( &scene.drawSurfs[scene.drawSurfCount] == &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount] );
	++scene.drawSurfCount;
	++frontEndDataOut->drawSurfCount;
}

// Names unconfirmed; retail 10024400/21, uncalled copy of R_AddDrawSurf with lmapIndex 31.
void R_AddDrawSurfLmap31(const surfaceType_t *surface, int entIndex, const Material *material)
{
    R_AddDrawSurf(surface, entIndex, material, 31);
}

// Mac name R_AddDrawSurfForSurface (r_scene.c); retail 10024420/25, uncalled here.
void R_AddDrawSurfForSurface(const GfxSurface *surf, int entIndex)
{
    R_AddDrawSurf(surf->data, entIndex, surf->material, surf->lightmapIndex);
}

// Name unconfirmed; retail 10024440/25, uncalled copy that swaps two draw surfaces.
static void R_SwapDrawSurfs(GfxDrawSurf *a, GfxDrawSurf *b)
{
	GfxDrawSurf temp = *a;
	*a = *b;
	*b = temp;
}

// Retail 10024460/70: selection sort swaps the entire surface record.
static void R_ShortSortDrawSurfs(GfxDrawSurf *lo, GfxDrawSurf *hi)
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

// Retail 100244b0/301: keep retail's second division by the record size.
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

// Name unconfirmed; Retail 100245e0/30, the dynamic shadow test of R_GenerateSceneCommands.
static int R_SceneDynamicShadowsEnabled()
{
    if (r_rendererInUse->current.integer == 2)
        return 0;
    if (sc_enable->current.enabled)
        return 1;
    return 0;
}

// Mac name; Retail 10024600/5, uncalled forward to qsortDrawSurfs.
void R_SortDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount)
{
    qsortDrawSurfs(drawSurfs, drawSurfCount);
}






































































// Retail 10024610/99; disabled brush drawing still updates cullState.
void R_AddBModelSurfaces(GfxSceneEntity *sceneEnt, int entIndex)
{
	const GfxBrushModel *bmodel;
	const GfxSurface *surf;
	int surfIndex;
	int index;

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
		R_AddDrawSurf(&surface->surfType, entIndex, material, 31);
		if (r_showTriCounts->current.enabled)
			triCount += XSurfaceGetNumTris(surface->xsurf);
		else if (r_showVertCounts->current.enabled)
			vertCount += XSurfaceGetNumVerts(surface->xsurf);
		surface = (GfxModelSurface *)((byte *)surface + s_XModelSurfaceSize[surface->surfType]);
	}
	if (r_showTriCounts->current.enabled)
		R_AddScaledDebugString(&frontEndDataOut->debugGlobals, rg.debugViewParms, ent->origin, colorCyan, va("%i", triCount));
	else if (r_showVertCounts->current.enabled)
		R_AddScaledDebugString(&frontEndDataOut->debugGlobals, rg.debugViewParms, ent->origin, colorCyan, va("%i", vertCount));
	else if (r_showSurfCounts->current.enabled)
		R_AddScaledDebugString(&frontEndDataOut->debugGlobals, rg.debugViewParms, ent->origin, colorCyan, va("%i", sceneEnt->surfCount));
}

// Name unconfirmed; Retail 100247b0/30, the world surface step of R_GenerateSceneCommands.
static void R_SceneAddWorldSurfaces(const GfxViewParms *viewParms, int cameraCell)
{
    if (rgp.world && rgp.world->cells)
        R_AddWorldSurfacesDpvs(viewParms, cameraCell);
}

// Name unconfirmed; Retail 100247d0/32, the lit technique choice of R_RenderSceneNormal.
MaterialTechniqueType R_SceneLitTechnique()
{
	return TECHNIQUE_EMISSIVE;
}

// Retail 100247f0/296: capture each partition before emitting its commands.
static void R_DrawPointLightSurfs(const PointLightPartition *partitions, int lightCount)
{
    for (int i = 0; i < lightCount; ++i)
    {
        const GfxLight *light = partitions[i].light;
        GfxDrawSurf *surfs = scene.drawSurfs + partitions[i].firstDrawSurf;
        int count = partitions[i].drawSurfCount;
        R_AddCmdDrawFullScreenColoredQuad(0.0f, 0.0f, 1.0f, 1.0f,
            colorWhite, rgp.clearAlphaStencilMaterial);
        R_AddCmdLightProperties(0, light);
        R_AddCmdDrawSurfsOrder0(surfs, count, TECHNIQUE_POINTLIGHT);
    }
}

// Retail 10024920/156: fog is BGRA; the clear-color dvar is RGBA.
void R_GetClearColor(float *color)
{
	if (rg.fogSettings[FOG_CURRENT].registered)
		Byte4UnpackBgra(rg.fogSettings[FOG_CURRENT].color.array, color);
	else if (frontEndDataOut->frameCount & 1)
		Byte4UnpackRgba(r_clearColor2->current.color, color);
	else
		Byte4UnpackRgba(r_clearColor->current.color, color);
	color[3] = 1.0f;
}

// Retail 100249c0/97: shadow type1 permits a color-only multisampled clear.
void R_AddClearCommandsForFrameBuffer()
{
	float color[4];

	R_GetClearColor(color);
	R_AddCmdClearScreen(6, color, 1.0f, 0);
}

// Name unconfirmed; retail 10024a30/9, uncalled copy forwarding to R_AddClearCommandsForFrameBuffer.
void R_AddClearCommandsForFrameBufferCopy()
{
	R_AddClearCommandsForFrameBuffer();
}

// Retail 10024a40/53: the target constant10191488 is white, including alpha.
// Name unconfirmed; Retail 10024a80/14, uncalled multisample test.
int R_SceneNoMultiSample()
{
    return !dx.multiSampleQuality;
}

struct GfxDrawGroupState
{
    bool isIssuingGlue;
    int begin;
    int perView[4];
    int end;
};
extern GfxDrawGroupState delayedGroup[5];
int R_BeginDelayedDrawing();
void R_EndDelayedDrawing(int marker);






















































































































// Retail 10024a90/456: floatZ precedes shadow depth when available.
static void R_RenderSceneDepth(int viewIndex, const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount, int dynamicShadowType)
{
	if (dynamicShadowType == 1)
	{
		if (!R_BeginDrawGroupSection(0))
		{
			R_AddCmdSetRenderTarget(R_RENDERTARGET_DYNAMICSHADOWS);
			R_AddCmdClearScreen(7, colorWhite, 1.0f, 0);
		}
		R_BeginDrawGroupLoop(0, viewIndex);
		assert( rg.lodParmsValid );
		R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
		R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_DEPTH_PREPASS);
		R_EndDrawGroupLoop(0, viewIndex);
		R_EndDrawGroupSection(0);
	}
}

// Name unconfirmed; Retail 10024c60/29, the point light test of R_GenerateSceneCommands.
static bool R_ScenePointLightsEnabled()
{
    if (r_rendererInUse->current.integer == 2)
        return false;
    if (r_dlightLimit->current.integer)
        return true;
    return false;
}





// Retail 10024c80/261: DX7 base, lighting and emissive passes share one view.
static void R_RenderSceneDx7(int viewIndex, const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount)
{
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
	R_AddClearCommandsForFrameBuffer();
	R_AddCmdLightProperties(0, &rgp.world->sunLight);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_SKY);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_LIGHTMAP);
	R_AddCmdDrawSun(viewIndex);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_EMISSIVE);
}



// Retail 10024d90/451: group4 starts here and remains open for later drawing.
static void R_RenderSceneFullbright(int viewIndex, const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount)
{
	if (!R_BeginDrawGroupSection(3))
	{
		R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
		R_AddCmdSetViewport(0, 0, vidConfig.width, vidConfig.height);
		R_AddClearCommandsForFrameBuffer();
	}
	R_BeginDrawGroupLoop(3, viewIndex);
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_UNLIT);
	R_AddCmdDrawSun(viewIndex);
	R_EndDrawGroupLoop(3, viewIndex);
	R_EndDrawGroupSection(3);

	if (!R_BeginDrawGroupSection(4))
		R_AddCmdSetViewport(0, 0, vidConfig.width, vidConfig.height);
	R_BeginDrawGroupLoop(4, viewIndex);




	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
}

// Retail 10024f60/217: debug shader uses technique33 without sun/light passes.
static void R_RenderSceneDebugShader(const GfxViewParms *viewParms, GfxDrawSurf *drawSurfs, int drawSurfCount)
{
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddCmdSetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
	R_AddClearCommandsForFrameBuffer();
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_DEBUG_BUMPMAP);
}




// Retail 10025040/694: preserve delayed-group boundaries and live post settings.
static void R_RenderSceneNormal(int viewIndex, const GfxViewParms *viewParms, const GfxSceneRenderOptions *options,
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
		R_AddClearCommandsForFrameBuffer();
		R_AddCmdLightProperties(0, &rgp.world->sunLight);
	}
	R_BeginDrawGroupLoop(2, viewIndex);
	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_SKY);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_LIGHTMAP);
	R_AddCmdDrawSun(viewIndex);
	if (!R_EndDrawGroupLoop(2, viewIndex) && options->fullScreen)
		R_AddCmdApplyEarlyPostEffects();
	R_EndDrawGroupSection(2);

	R_BeginDrawGroupSection(3);
	R_BeginDrawGroupLoop(3, viewIndex);





	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	R_DrawPointLightSurfs(partitions, lightCount);
	R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_EMISSIVE);
	R_EndDrawGroupLoop(3, viewIndex);
	R_EndDrawGroupSection(3);

	R_BeginDrawGroupSection(4);
	R_BeginDrawGroupLoop(4, viewIndex);


	assert( rg.lodParmsValid );
	R_AddCmdBeginView(scene.viewCount, &scene.def, viewParms, &rg.lodParms);
	if (options->fullScreen)
		R_AddCmdApplyLatePostEffects(options->blurRadius);
	R_AddCmdDrawSunPostEffects(viewIndex);
}

// Retail 10025300/126: fullbright wins over DX7, then shader debug, then normal.
static void R_RenderSceneMode(int viewIndex, const GfxViewParms *viewParms,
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

// Retail 10025380/386: snapshot the base draw list after marks/effects emit it.
static void R_GenerateSceneCommands(int viewIndex, const GfxViewParms *viewParmsDpvs, const GfxViewParms *viewParmsDraw, const GfxSceneRenderOptions *options)
{
	int drawSurfCount;
	GfxDrawSurf *drawSurfs;
	ShadowCookieList shadows;
	int dynamicShadowType;
	PointLightPartition partitions[256];
	int lightCount;

	R_SceneAddWorldSurfaces(viewParmsDpvs, R_CellForPoint(viewParmsDpvs->origin));
	CG_AddMarks();
	FX_UpdateAndDraw();
	drawSurfCount = scene.drawSurfCount;
	drawSurfs = scene.drawSurfs;
	qsortDrawSurfs(drawSurfs, drawSurfCount);
	dynamicShadowType = R_SceneDynamicShadowsEnabled();
	if (dynamicShadowType)
		R_GenerateShadowCookies(viewParmsDpvs, viewParmsDraw, &shadows);
	lightCount = 0;
	if (R_ScenePointLightsEnabled())
		lightCount = R_GetPointLightPartitions(drawSurfs, drawSurfCount, partitions, 256);
	R_RenderSceneMode(viewIndex, viewParmsDraw, options, drawSurfs, drawSurfCount, dynamicShadowType, &shadows, partitions, lightCount);
	if (r_showTris->current.integer)
	{
		if (r_showTris->current.integer & 2)
			R_AddCmdClearScreen(6, colorWhite, 1.0f, 0);
		R_AddCmdDrawSurfsOrder0(drawSurfs, drawSurfCount, TECHNIQUE_WIREFRAME_SOLID);
	}
	R_UnlockSkinnedCache();
	if (dynamicShadowType == 1 && sc_showOverlay->current.enabled)
		R_DrawShadowCookieOverlay();
}

















































void R_ClearScene()
{
	assert( rg.inFrame );
	assert( Sys_IsMainThread() || Sys_IsRenderThread() );

	++scene.viewCount;








	assertInt( scene.def.entityCount >= 0 && scene.def.entityCount <= ARRAY_COUNT(scene.sceneEnts), scene.def.entityCount );
	assertInt( scene.sceneEntMaterialCount >= 0 && scene.sceneEntMaterialCount <= ARRAY_COUNT(scene.sceneMaterials), scene.sceneEntMaterialCount );
	memset(scene.sceneEnts, 0xb0, scene.def.entityCount * sizeof(scene.sceneEnts[0]));
	memset(scene.sceneMaterials, 0xb0, scene.sceneEntMaterialCount * sizeof(scene.sceneMaterials[0]));

	scene.dlightCount = 0;
	scene.drawSurfCount = 0;
	scene.drawSurfs = &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount];
	scene.polyCount = 0;
	scene.def.entityCount = 0;
	scene.def.entities = &frontEndDataOut->entities[frontEndDataOut->entityCount];
	scene.sceneEntMaterialCount = 0;
	R_ClearDpvsScene();
}

// Retail 10025570: shared by the LOD callback and scene submission.
static void R_SetViewParmsForScene(const refdef_t *refdef, GfxViewParms *viewParms)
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






// Name unconfirmed; Retail 10025690/46, the options setup of R_RenderScene.
static void R_SetSceneRenderOptions(const refdef_t *refdef, GfxSceneRenderOptions *postProcessParms)
{
	int fullScreen;

	assert( refdef );
	assert( postProcessParms );
	assertFloat( refdef->blurRadius >= 0.0f, refdef->blurRadius );

	postProcessParms->blurRadius = refdef->blurRadius;
	fullScreen = refdef->width == vidConfig.width && refdef->height == vidConfig.height;
	postProcessParms->fullScreen = fullScreen;
}

#pragma intrinsic(tan)
// Retail 100256c0: API59 slot107; the reference FOV uses single-precision arithmetic.
void R_InitFrameBuffer(GfxRenderTarget *renderTarget);
void R_SetLodOrigin(const refdef_t *refdef)
{
    float invFovScale;

    rg.lodParmsValid = 1;

    if (r_lockPvs->modified)
    {
        ri.Dvar_ClearModified(r_lockPvs);
        R_SetViewParmsForScene(refdef, &lockPvsViewParms);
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

// Retail 100257a0/371: genuine API59 slot36; refdef's view index is at+84.
void R_RenderScene(const refdef_t *refdef)
{
	GfxViewParms *viewParmsDraw;
	const GfxViewParms *viewParmsDpvs;
	GfxSceneRenderOptions postProcessParms;
	assert( refdef->fov_x > 0 );
	assert( refdef->fov_y > 0 );
	assert( refdef->height > 0 );
	assert( refdef->width > 0 );
	assertInt( refdef->viewIndex >= 0 && refdef->viewIndex < 1, refdef->viewIndex );

	if (!rg.registered)
		return;
	if (r_norefresh->current.enabled)
		return;
	if (!rgp.world)
		R_Error(ERR_DROP, "R_RenderScene: NULL worldmodel");

	scene.def.time = refdef->time;
	scene.def.floatTime = scene.def.time * 0.001f;
	VectorCopy(refdef->vieworg, rg.viewOrg);
	VectorCopy(refdef->viewaxis[0], rg.viewDir);

	viewParmsDraw = R_AllocViewParms();
	R_SetViewParmsForScene(refdef, viewParmsDraw);
	R_SetSceneRenderOptions(refdef, &postProcessParms);
	R_SetLodOrigin(refdef);



















	assert( rg.lodParmsValid );
	viewParmsDpvs = r_lockPvs->current.enabled ? &lockPvsViewParms : viewParmsDraw;

	assert( viewParmsDraw->viewport.Width > 0 );
	assert( viewParmsDraw->viewport.Height > 0 );

	R_UpdateFrameFog();
	R_GenerateSceneCommands(refdef->viewIndex, viewParmsDpvs, viewParmsDraw, &postProcessParms);
	if (r_debugEntCounts->current.integer && scene.def.entityCount > r_debugEntCounts->current.integer)
	{
		ri.Dvar_SetInt(r_debugEntCounts, 0);
		R_DumpSceneEntities();
	}
}





// Editor views; names from the Radiant side.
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
