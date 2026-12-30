#include "gfx.h"

int marker_r_staticmodel_load_obj;

GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);
void XSurfaceGetVerts(const XSurface *surf, DObjSkelMat *boneMatrix, float *pVert, float *pTexCoord, float *pNormal);

void ConvertQuatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out);

void Image_Generate3D(GfxImage *image, const byte *pixels, int width, int height, int depth, D3DFORMAT imageFormat);
int XSurfaceGetNumVerts(const XSurface *surface);
int XSurfaceGetBoneOffset(const XSurface *surf);

#ifndef GFX_TOOLS
static 
#endif
void R_QuantizeStaticModelColor(const float *color, byte *out) // original name unknown
{
    out[2] = (byte)I_max(0, I_min(255, I_fround(color[0] * 255.0f)));
    out[1] = (byte)I_max(0, I_min(255, I_fround(color[1] * 255.0f)));
    out[0] = (byte)I_max(0, I_min(255, I_fround(color[2] * 255.0f)));
    out[3] = (byte)I_max(0, I_min(255, I_fround(color[3] * 255.0f)));
}

static struct
{
    int lightingEntryCols;
    int lightingEntryRows;
    float texelScaleX;
    float texelScaleY;
    byte *lightingImagePixels;
} smodelLoadGlob;
void R_AllocStaticModels(GfxAabbTree *tree);
static int CompareStaticModels(const void *a, const void *b);
static int R_SortGfxAabbTreeChildren(GfxWorld *world, const float *mins, const float *maxs, int *staticModels, int staticModelCount);
void R_SortGfxAabbTree(GfxWorld *world, GfxAabbTree *tree);
void R_AddStaticModelToAabbTree_r(GfxWorld *world, GfxAabbTree *tree, int smodelIndex);
static void R_AddStaticModelToCell(GfxWorld *world, GfxStaticModelInstance *smodelInst, int cellIndex);
#ifndef GFX_TOOLS
static
#endif
void R_FilterStaticModelIntoCells_r(GfxWorld *world, mnode_t *node, GfxStaticModelInstance *smodelInst, const vec_t *mins, const vec_t *maxs);

void R_AllocStaticModels(GfxAabbTree *tree)
{
    int *staticModels;
    int childIndex;

    if (tree->staticModelCount)
    {
        staticModels = (int *)Hunk_AllocAlignInternal(tree->staticModelCount * 4, 4);
        memcpy(staticModels, tree->staticModels, tree->staticModelCount * 4);
        tree->staticModels = staticModels;
    }
    for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
        R_AllocStaticModels(&tree->children[childIndex]);
}

static int R_SortGfxAabbTreeChildren(GfxWorld *world, const float *mins, const float *maxs, int *staticModels, int staticModelCount)
{
    GfxStaticModelInstance *smodelInst;
    int childCount;
    int smodelChildIndex;
    int smodelIndex;
    int smodelSwapIndex;

    childCount = 0;
    for (smodelChildIndex = 0; smodelChildIndex < staticModelCount; ++smodelChildIndex)
    {
        smodelIndex = staticModels[smodelChildIndex];
        smodelInst = &world->smodelInsts[smodelIndex];
        if (!(smodelInst->mins[0] < mins[0])
            && !(smodelInst->mins[1] < mins[1])
            && !(smodelInst->mins[2] < mins[2])
            && !(smodelInst->maxs[0] > maxs[0])
            && !(smodelInst->maxs[1] > maxs[1])
            && !(smodelInst->maxs[2] > maxs[2]))
        {
            smodelSwapIndex = staticModels[childCount];
            staticModels[childCount] = smodelIndex;
            staticModels[smodelChildIndex] = smodelSwapIndex;
            ++childCount;
        }
    }
    return childCount < 2 ? 0 : childCount;
}

static int CompareStaticModels(const void *smodel0, const void *smodel1)
{
    return *(const int *)smodel0 - *(const int *)smodel1;
}

void R_SortGfxAabbTree(GfxWorld *world, GfxAabbTree *tree)
{
    GfxStaticModelInstance *smodelInst;
    GfxAabbTree *childTree;
    vec3_t mins;
    vec3_t maxs;
    vec3_t childMins;
    vec3_t childMaxs;
    vec3_t middle;
    int childCount[4];
    int *staticModels;
    int staticModelCount;
    int childIndex;
    int count;
    int i;

    qsort(tree->staticModels, tree->staticModelCount, 4, CompareStaticModels);
    if (tree->childCount)
    {
        for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
            R_SortGfxAabbTree(world, &tree->children[childIndex]);
        return;
    }
    mins[0] = FLT_MAX;
    mins[1] = FLT_MAX;
    mins[2] = FLT_MAX;
    maxs[0] = -FLT_MAX;
    maxs[1] = -FLT_MAX;
    maxs[2] = -FLT_MAX;
    for (i = 0; i < tree->staticModelCount; ++i)
    {
        smodelInst = &world->smodelInsts[tree->staticModels[i]];
        if (mins[0] > smodelInst->mins[0])
            mins[0] = smodelInst->mins[0];
        if (maxs[0] < smodelInst->maxs[0])
            maxs[0] = smodelInst->maxs[0];
        if (mins[1] > smodelInst->mins[1])
            mins[1] = smodelInst->mins[1];
        if (maxs[1] < smodelInst->maxs[1])
            maxs[1] = smodelInst->maxs[1];
        if (mins[2] > smodelInst->mins[2])
            mins[2] = smodelInst->mins[2];
        if (maxs[2] < smodelInst->maxs[2])
            maxs[2] = smodelInst->maxs[2];
    }
    if (!tree->surfaceCount)
    {
        VectorCopy(mins, tree->mins);
        VectorCopy(maxs, tree->maxs);
    }
    if (tree->staticModelCount < 8)
        return;
    VectorAdd(mins, maxs, middle);
    VectorScale(middle, 0.5f, middle);
    staticModels = tree->staticModels;
    staticModelCount = tree->staticModelCount;

    childMins[0] = mins[0];
    childMins[1] = mins[1];
    childMins[2] = mins[2];
    childMaxs[1] = maxs[1];
    childMaxs[2] = maxs[2];
    childMaxs[0] = middle[0];
    childCount[0] = R_SortGfxAabbTreeChildren(world, childMins, childMaxs, staticModels, staticModelCount);
    staticModels += childCount[0];
    staticModelCount -= childCount[0];

    childMins[1] = mins[1];
    childMins[2] = mins[2];
    childMaxs[0] = maxs[0];
    childMaxs[1] = maxs[1];
    childMaxs[2] = maxs[2];
    childMins[0] = middle[0];
    childCount[1] = R_SortGfxAabbTreeChildren(world, childMins, childMaxs, staticModels, staticModelCount);
    staticModels += childCount[1];
    staticModelCount -= childCount[1];

    childMins[0] = mins[0];
    childMins[1] = mins[1];
    childMins[2] = mins[2];
    childMaxs[0] = maxs[0];
    childMaxs[2] = maxs[2];
    childMaxs[1] = middle[1];
    childCount[2] = R_SortGfxAabbTreeChildren(world, childMins, childMaxs, staticModels, staticModelCount);
    staticModels += childCount[2];
    staticModelCount -= childCount[2];

    childMins[0] = mins[0];
    childMins[2] = mins[2];
    childMaxs[0] = maxs[0];
    childMaxs[1] = maxs[1];
    childMaxs[2] = maxs[2];
    childMins[1] = middle[1];
    childCount[3] = R_SortGfxAabbTreeChildren(world, childMins, childMaxs, staticModels, staticModelCount);
    staticModels += childCount[3];
    staticModelCount -= childCount[3];

    count = 0;
    for (i = 0; i < 4; ++i)
        count += childCount[i] != 0;
    if (!count)
        return;
    if (tree->surfaceCount)
        ++count;
    if (staticModelCount)
        ++count;
    tree->children = (GfxAabbTree *)Hunk_AllocAlignInternal(count * sizeof(GfxAabbTree), 4);
    if (tree->surfaceCount)
    {
        childTree = &tree->children[tree->childCount++];
        childTree->mins[0] = tree->mins[0];
        childTree->mins[1] = tree->mins[1];
        childTree->mins[2] = tree->mins[2];
        childTree->maxs[0] = tree->maxs[0];
        childTree->maxs[1] = tree->maxs[1];
        childTree->maxs[2] = tree->maxs[2];
        childTree->startSurfIndex = tree->startSurfIndex;
        childTree->surfaceCount = tree->surfaceCount;
    }
    staticModels = tree->staticModels;
    staticModelCount = tree->staticModelCount;
    for (i = 0; i < 4; ++i)
    {
        count = childCount[i];
        if (count)
        {
            childTree = &tree->children[tree->childCount++];
            childTree->staticModelCount = count;
            childTree->staticModels = staticModels;
            R_SortGfxAabbTree(world, childTree);
            staticModels += count;
            staticModelCount -= count;
        }
    }
    if (staticModelCount)
    {
        childTree = &tree->children[tree->childCount++];
        childTree->staticModelCount = staticModelCount;
        childTree->staticModels = staticModels;
        R_SortGfxAabbTree(world, childTree);
    }
}

void R_AddStaticModelToAabbTree_r(GfxWorld *world, GfxAabbTree *tree, int smodelIndex)
{
    GfxStaticModelInstance *smodelInst;
    GfxAabbTree *childTree;
    GfxAabbTree *children;
    int *staticModels;
    int allocCount;
    int childIndex;

    if (((tree->staticModelCount - 1) & tree->staticModelCount) == 0)
    {
        if (tree->staticModelCount)
            allocCount = 2 * tree->staticModelCount;
        else
            allocCount = 1;
        staticModels = (int *)RI_Hunk_AllocateTempMemory(allocCount * 4);
        memcpy(staticModels, tree->staticModels, tree->staticModelCount * 4);
        tree->staticModels = staticModels;
    }
    tree->staticModels[tree->staticModelCount] = smodelIndex;
    ++tree->staticModelCount;
    if (!tree->childCount)
        return;
    smodelInst = &world->smodelInsts[smodelIndex];
    for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
    {
        childTree = &tree->children[childIndex];
        if (childTree->mins[0] > smodelInst->mins[0])
            continue;
        if (childTree->mins[1] > smodelInst->mins[1])
            continue;
        if (childTree->mins[2] > smodelInst->mins[2])
            continue;
        if (childTree->maxs[0] < smodelInst->maxs[0])
            continue;
        if (childTree->maxs[1] < smodelInst->maxs[1])
            continue;
        if (childTree->maxs[2] < smodelInst->maxs[2])
            continue;
        R_AddStaticModelToAabbTree_r(world, childTree, smodelIndex);
        return;
    }
    for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
    {
        childTree = &tree->children[childIndex];
        if (!childTree->surfaceCount)
        {
            if (childTree->mins[0] > smodelInst->mins[0])
                childTree->mins[0] = smodelInst->mins[0];
            if (childTree->maxs[0] < smodelInst->maxs[0])
                childTree->maxs[0] = smodelInst->maxs[0];
            if (childTree->mins[1] > smodelInst->mins[1])
                childTree->mins[1] = smodelInst->mins[1];
            if (childTree->maxs[1] < smodelInst->maxs[1])
                childTree->maxs[1] = smodelInst->maxs[1];
            if (childTree->mins[2] > smodelInst->mins[2])
                childTree->mins[2] = smodelInst->mins[2];
            if (childTree->maxs[2] < smodelInst->maxs[2])
                childTree->maxs[2] = smodelInst->maxs[2];
            R_AddStaticModelToAabbTree_r(world, childTree, smodelIndex);
            return;
        }
    }
    children = (GfxAabbTree *)Hunk_AllocAlignInternal((tree->childCount + 1) * sizeof(GfxAabbTree), 4);

    memcpy(children, tree->children, tree->childCount * sizeof(GfxAabbTree));
    tree->children = children;
    childTree = &tree->children[tree->childCount++];
    childTree->mins[0] = smodelInst->mins[0];
    childTree->mins[1] = smodelInst->mins[1];
    childTree->mins[2] = smodelInst->mins[2];
    childTree->maxs[0] = smodelInst->maxs[0];
    childTree->maxs[1] = smodelInst->maxs[1];
    childTree->maxs[2] = smodelInst->maxs[2];
    R_AddStaticModelToAabbTree_r(world, childTree, smodelIndex);
}

#ifndef GFX_TOOLS

#endif
static void R_AddStaticModelToCell(GfxWorld *world, GfxStaticModelInstance *smodelInst, int cellIndex)
{
    GfxCell *cell;
    GfxAabbTree *tree;
    int smodelIndex;

#line 321
    assert( smodelInst );
    assert( cellIndex >= 0 && cellIndex < world->cellCount );
    cell = &world->cells[cellIndex];
    smodelIndex = smodelInst - world->smodelInsts;
    tree = cell->aabbTree;

    assert( tree );
    if (!tree->staticModelCount || tree->staticModels[tree->staticModelCount - 1] != smodelIndex)
        R_AddStaticModelToAabbTree_r(world, cell->aabbTree, smodelIndex);
}

void R_FilterStaticModelIntoCells_r(GfxWorld *world, mnode_t *node, GfxStaticModelInstance *smodelInst, const vec_t *mins, const vec_t *maxs)
{
    int boxSide;

    for (;;)
    {
        if (node->cellIndex != -2)
        {
            if (node->cellIndex < 0)
                return;
            R_AddStaticModelToCell(world, smodelInst, node->cellIndex);
            return;
        }
        boxSide = BoxOnPlaneSide(mins, maxs, node->u.node.plane);
        if (boxSide == 3)
        {
            if (node->u.node.plane->type < 3)
            {
                vec3_t localmins;
                vec3_t localmaxs;

                VectorCopy(mins, localmins);
                localmins[node->u.node.plane->type] = node->u.node.plane->dist;
                VectorCopy(maxs, localmaxs);
                localmaxs[node->u.node.plane->type] = node->u.node.plane->dist;
#line 364
                assert( BoxOnPlaneSide( localmins, maxs, node->u.node.plane ) == BOXSIDE_FRONT );
                if (localmins[node->u.node.plane->type] < maxs[node->u.node.plane->type])
                    R_FilterStaticModelIntoCells_r(world, node->u.node.children[0], smodelInst, localmins, maxs);
                R_FilterStaticModelIntoCells_r(world, node->u.node.children[1], smodelInst, mins, localmaxs);
                return;
            }
            R_FilterStaticModelIntoCells_r(world, node->u.node.children[0], smodelInst, mins, maxs);
            node = node->u.node.children[1];
            continue;
        }

#line 383
        assert( boxSide == BOXSIDE_FRONT || boxSide == BOXSIDE_BACK );
        node = node->u.node.children[boxSide - 1];
    }
}

#ifdef GFX_TOOLS
static
#endif
void R_StaticModelBounds(XModel *model, const vec3_t *axis, float *mins, float *maxs) // original name unknown
{
    XSurface **surfaces;
    DObjSkelMat *boneMatrix;
    const DObjAnimMat *basePose;
    vec3_t *verts;
    int *partBits;
    int surfaceCount;
    int surfaceIndex;
    int numBones;
    int boneIndex;
    mins[0] = FLT_MAX;
    mins[1] = FLT_MAX;
    mins[2] = FLT_MAX;
    maxs[0] = -FLT_MAX;
    maxs[1] = -FLT_MAX;
    maxs[2] = -FLT_MAX;
#ifndef GFX_TOOLS
    surfaceCount = ri.XModelGetSurfaces(model, &surfaces, 0, &partBits);
#else
    surfaceCount = XModelGetSurfaces(model, &surfaces, 0, &partBits);
#endif
#line 410
    assert( surfaces );
#ifndef GFX_TOOLS
    boneMatrix = (DObjSkelMat *)ri.Hunk_AllocateTempMemoryInternal(DOBJ_MAX_PARTS * sizeof(DObjSkelMat));
#else
    boneMatrix = (DObjSkelMat *)RI_Hunk_AllocateTempMemory(DOBJ_MAX_PARTS * sizeof(DObjSkelMat));
#endif
#ifndef GFX_TOOLS
    verts = (vec3_t *)ri.Hunk_AllocateTempMemoryInternal(0xff78);
#else
    verts = (vec3_t *)RI_Hunk_AllocateTempMemory(0xff78);
#endif
#ifndef GFX_TOOLS
    numBones = ri.XModelNumBones(model);
#else
    numBones = XModelNumBones(model);
#endif

#line 416
    assert( numBones <= DOBJ_MAX_PARTS );
#ifndef GFX_TOOLS
    basePose = (const DObjAnimMat *)ri.XModelGetBasePose(model);
#else
    basePose = (const DObjAnimMat *)XModelGetBasePose(model);
#endif
    for (boneIndex = 0; boneIndex < numBones; ++boneIndex, ++basePose)
        ConvertQuatToSkelMat(basePose, &boneMatrix[boneIndex]);

#line 423
    assert( surfaceCount > 0 );
    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
    {
        XSurface *surface = surfaces[surfaceIndex];
        int vertCount = XSurfaceGetNumVerts(surface);
        XSurfaceGetVerts(surface, boneMatrix, (float *)verts, 0, 0);

        assert( vertCount > 0 );
        for (int vertIndex = 0; vertIndex < vertCount; ++vertIndex)
        {
            for (int axisIndex = 0; axisIndex < 3; ++axisIndex)
            {
                float dot = verts[vertIndex][0] * axis[0][axisIndex] + verts[vertIndex][1] * axis[1][axisIndex] + verts[vertIndex][2] * axis[2][axisIndex];
                if (mins[axisIndex] > dot)
                    mins[axisIndex] = dot;
                if (maxs[axisIndex] < dot)
                    maxs[axisIndex] = dot;
            }
        }
    }
#ifndef GFX_TOOLS
    ri.Hunk_FreeTempMemory(verts);
#else
    RI_Hunk_FreeTempMemory(verts);
#endif
#ifndef GFX_TOOLS
    ri.Hunk_FreeTempMemory(boneMatrix);
#else
    RI_Hunk_FreeTempMemory(boneMatrix);
#endif
}

void R_ScaleStaticModelLighting(float directLightScale, float indirectLightScale, float *sunVisibility, vec4_t *colorForDir)
{
    int i;
#line 453
    assert( sunVisibility );
    assert( colorForDir );
    *sunVisibility *= directLightScale;
    for (i = 0; i != 6; ++i)
    {
        colorForDir[i][0] *= indirectLightScale;
        colorForDir[i][1] *= indirectLightScale;
        colorForDir[i][2] *= indirectLightScale;
        colorForDir[i][3] *= indirectLightScale;
    }
}
float RB_GetLightingAtPoint(const GfxLightGrid *grid, const float *origin, vec4_t *colors);
void R_CacheStaticModelLighting(const GfxWorld *world, GfxStaticModelInstance *smodelInst, float sunVisibility, vec4_t *colorForDir)
{
    int smodelIndex;
    int cornerIndex;
    int baseX;
    int baseY;
    int x;
    int y;
    int z;
    vec4_t color;
    assert( smodelInst );
    assert( world );
    assert( colorForDir );
    assertFloat( sunVisibility >= 0.0f, sunVisibility );
    smodelIndex = world->smodelCount - 1;

    assert( smodelInst == &world->smodelInsts[smodelIndex] );
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
    {
        memcpy(world->smodelLightingColorTable[smodelIndex], colorForDir, sizeof(world->smodelLightingColorTable[smodelIndex]));
        world->smodelLightingSunVisTable[smodelIndex] = sunVisibility;
        return;
    }
    baseX = (smodelIndex % smodelLoadGlob.lightingEntryCols) * 2;
    baseY = (smodelIndex / smodelLoadGlob.lightingEntryCols) * 2;
    cornerIndex = 0;
    for (z = 0; z < 2; ++z)
    {
        for (y = baseY; y < baseY + 2; ++y)
        {
            for (x = baseX; x < baseX + 2; ++x)
            {
                color[0] = ((const float *)colorForDir)[cornerIndex];
                color[1] = ((const float *)colorForDir)[cornerIndex + 8];
                color[2] = ((const float *)colorForDir)[cornerIndex + 16];
                color[3] = sunVisibility;
                R_QuantizeStaticModelColor(color, &smodelLoadGlob.lightingImagePixels[
                    ((z * smodelLoadGlob.lightingEntryRows * 2 + y) * smodelLoadGlob.lightingEntryCols * 2 + x) * 4]);
                ++cornerIndex;
            }
        }
    }

#line 511
    assert( cornerIndex == R_SMODEL_LIGHT_IMAGE_PIXELS_PER_MODEL );
    smodelInst->baseLightingCoords[0] = (baseX + 1.0f) * smodelLoadGlob.texelScaleX;
    smodelInst->baseLightingCoords[1] = (baseY + 1.0f) * smodelLoadGlob.texelScaleY;
    smodelInst->baseLightingCoords[2] = 0.5f;
}

void R_GetStaticModelLightingFromGrid(const GfxWorld *world, GfxStaticModelInstance *smodelInst, float *sunVisibility, vec4_t *colorForDir)
{
    vec3_t origin;

#line 523
    assert( smodelInst );
    assert( world );
    assert( colorForDir );
    assert( sunVisibility );
    Vec3Avg(smodelInst->mins, smodelInst->maxs, origin);
    *sunVisibility = RB_GetLightingAtPoint(&world->lightGrid, origin, colorForDir);
}

void R_GetStaticModelLightingFromGround(const vec_t *groundLight, float *sunVisibility, vec4_t *colorForDir)
{
    int i;

#line 537
    assert( colorForDir );
    assert( sunVisibility );
    for (i = 0; i != 3; ++i)
    {
        Vector4Set(colorForDir[i * 2], groundLight[i], groundLight[i], groundLight[i], groundLight[i]);
        Vector4Set(colorForDir[i * 2 + 1], groundLight[i], groundLight[i], groundLight[i], groundLight[i]);
    }
    *sunVisibility = groundLight[3];
}

void R_PrepareStaticModelLightingCache(GfxWorld *world, int smodelCount)
{
    int size;

    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
    {
        world->smodelLightingColorTable = (vec4_t (*)[6])ri.Hunk_AllocInternal(smodelCount * sizeof(vec4_t[6]));
        world->smodelLightingSunVisTable = (float *)ri.Hunk_AllocInternal(smodelCount * sizeof(float));
        return;
    }
    smodelLoadGlob.lightingEntryCols = 1;
    while (smodelLoadGlob.lightingEntryCols * smodelLoadGlob.lightingEntryCols < smodelCount)
        smodelLoadGlob.lightingEntryCols *= 2;
    smodelLoadGlob.lightingEntryRows = smodelLoadGlob.lightingEntryCols;
    if (smodelLoadGlob.lightingEntryCols * smodelLoadGlob.lightingEntryRows >= smodelCount * 2)
        smodelLoadGlob.lightingEntryRows = (smodelLoadGlob.lightingEntryRows + 1) >> 1;
    smodelLoadGlob.texelScaleX = 1.0f / (smodelLoadGlob.lightingEntryCols * 2);
    smodelLoadGlob.texelScaleY = 1.0f / (smodelLoadGlob.lightingEntryRows * 2);
#line 575
    assertMsg( smodelLoadGlob.lightingEntryCols * smodelLoadGlob.lightingEntryRows >= smodelCount, va( "%i %i %i", smodelLoadGlob.lightingEntryCols, smodelLoadGlob.lightingEntryRows, smodelCount ) );
    size = smodelLoadGlob.lightingEntryCols * smodelLoadGlob.lightingEntryRows * R_SMODEL_LIGHT_IMAGE_PIXELS_PER_MODEL * 4;
    smodelLoadGlob.lightingImagePixels = (byte *)RI_Hunk_AllocateTempMemory(size);
    memset(smodelLoadGlob.lightingImagePixels, 0x80, size);
}

void R_FinishStaticModelLightingCache(GfxWorld *world)
{
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
        return;
#line 592
    assert( world );
    assert( smodelLoadGlob.lightingImagePixels );
    world->smodelLightingImage = Image_Alloc("*smodel_lighting", 2, 1, 4);

    sanity( world->smodelLightingImage );
    Image_Generate3D(world->smodelLightingImage, smodelLoadGlob.lightingImagePixels, smodelLoadGlob.lightingEntryCols * 2,
        smodelLoadGlob.lightingEntryRows * 2, 2, D3DFMT_A8R8G8B8);
    VectorSet(world->smodelLightingLookupScale, smodelLoadGlob.texelScaleX * 0.5f, smodelLoadGlob.texelScaleY * 0.5f, 0.25f);

    memset(&smodelLoadGlob, 0, sizeof(smodelLoadGlob));
}

bool R_ValidateStaticModel(XModel *model)
{
    XSurface **surfaces;
    int *partBits;
    int lodCount;
    int lodIndex;
    int surfCount;
    int surfIndex;

    lodCount = XModelGetNumLods(model);
    for (lodIndex = 0; lodIndex < lodCount; ++lodIndex)
    {
        surfCount = XModelGetSurfaces(model, &surfaces, lodIndex, &partBits);
        for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
        {
            if (XSurfaceGetBoneOffset(surfaces[surfIndex]) == XSURFACE_BONE_OFFSET_WEIGHT)
            {
                Com_Printf("^1ERROR: model '%s' is not a valid static model, since lod %i surf %i has more than one bone.  Static models should be set to 'rigid' in asset manager.\n",
                    XModelGetName(model), lodIndex, surfIndex);
                return false;
            }
        }
    }
#ifdef GFX_TOOLS
    for (lodIndex = 0; lodIndex < lodCount; ++lodIndex)
    {
        surfCount = XModelGetSurfaces(model, &surfaces, lodIndex, &partBits);
        for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
#line 636
            assert( surfaces[surfIndex]->triCount * 3 <= surfaces[surfIndex]->vertCount * TRI_VERT_RATIO );
    }
#endif
    return true;
}

void R_CreateStaticModel(GfxWorld *world, XModel *model, const vec_t *origin, const vec_t *angles, vec_t scale, GfxStaticModelInstance *smodelInst)
{
    smodelInst->model = model;
    VectorCopy(origin, smodelInst->origin);
    AnglesToAxis(angles, smodelInst->axis);
    smodelInst->scale = scale;
    R_StaticModelBounds(model, smodelInst->axis, smodelInst->mins, smodelInst->maxs);
    VectorMA(origin, scale, smodelInst->mins, smodelInst->mins);
    VectorMA(origin, scale, smodelInst->maxs, smodelInst->maxs);
#line 656
    assert( scale );
    smodelInst->cullDist = XModelGetLodOutDist(model) * scale;

    assert( world );
    assert( world->nodes );
    R_FilterStaticModelIntoCells_r(world, world->nodes, smodelInst, smodelInst->mins, smodelInst->maxs);
}
