// World (BSP) loading.
#include "gfx.h"
// Same identity helpers as q_shared.h, which clashes with gfx.h types.
static inline short LittleShort(short l) { return l; }
static inline int LittleLong(int l) { return l; }
static inline float FloatFromBits(int l) { int bits = l; return FloatIdentity(*(float *)&bits); }
#include "universal/parse_inline.h"
// Expands Com_ParseInternal here; retail keeps no out-of-line copy of it in this TU.
#define R_PARSE_TOKEN(token, data_p) { ParseThreadInfo *parse = Com_GetParseThreadInfo(); parseInfo_t *pi = &parse->parseInfo[parse->parseInfoNum]; if (pi->ungetToken) { pi->ungetToken = false; *(data_p) = pi->backup_text; pi->lines = pi->backup_lines; } token = Com_ParseExt(data_p, 1); }
#include <stdio.h>
#include <stdlib.h>


typedef char staticModelEntityLayoutCheck[(sizeof(GfxStaticModelInstance) == 96
    && offsetof(GfxWorld, smodelCount) == 0xf4
    && offsetof(GfxWorld, smodelInsts) == 0xf8
    && offsetof(GfxWorld, smodelLightingColorTable) == 0x12c
    && offsetof(GfxWorld, smodelLightingSunVisTable) == 0x130
    && offsetof(GfxBspLoad, fileBase) == 4
    && offsetof(dheader_t, lumps) + sizeof(lump_t) * 37 == 0x130
    && offsetof(refimport_t, XModelBad) == (GFX_VERSION >= 13 ? 0x17c : 0x178)
    && offsetof(refimport_t, XModelGetFlags) == (GFX_VERSION >= 13 ? 0x19c : 0x198)) ? 1 : -1];

extern GfxWorld s_world;
extern const dvar_t *r_showGroundLit;
// Retail 100030d9/10003128 call model registration out of line.
XModel *R_RegisterModel(const char *name);
bool R_ValidateStaticModel(XModel *model);
void R_CreateStaticModel(GfxWorld *world, XModel *model, const float *origin,
    const float *angles, float scale, GfxStaticModelInstance *instance);
void R_GetStaticModelLightingFromGrid(const GfxWorld *world,
    GfxStaticModelInstance *instance, float *sunVisibility, vec4_t *colorForDir);
void R_GetStaticModelLightingFromGround(const float *groundLight,
    float *sunVisibility, vec4_t *colorForDir);
void R_ScaleStaticModelLighting(float directScale, float indirectScale,
    float *sunVisibility, vec4_t *colorForDir);
void R_CacheStaticModelLighting(const GfxWorld *world,
    GfxStaticModelInstance *instance, float sunVisibility, vec4_t *colorForDir);

Material *Material_Register(const char *name, int imageTrack);
IDirect3DVertexBuffer9 *R_CreateWorldVertexBuffer(GfxWorldVertex *vertices, int vertexCount);
extern "C" void Com_Memcpy(void *dest, const void *src, int count);

extern const dvar_t *r_optimizeLightmaps;
extern vidConfig_t vidConfig;
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);

// Unreferenced 4-byte global after s_world in retail; name unknown.
int r_bspLoadUnknown4;
r_globals_load_t rgl;
// Unreferenced 16 bytes after rgl in retail; name unknown.
int r_bspLoadUnknown16[4];
typedef char occluderSizeCheck[sizeof(GfxOccluder) == 0x24 ? 1 : -1];

// Retail 10001940: lump element count, never inlined in retail (22 calls).

// CoD4 name; Retail out-of-line copy at 10001900: frustum side offsets from the coefficient signs.
void R_SetDpvsPlaneSides(DpvsPlane *plane)
{
    plane->side[0] = FloatAsInt(&plane->coeffs[0]) > 0 ? 12 : 0;
    plane->side[1] = FloatAsInt(&plane->coeffs[1]) > 0 ? 16 : 4;
    plane->side[2] = FloatAsInt(&plane->coeffs[2]) > 0 ? 20 : 8;
}

static __declspec(noinline) int R_GetLumpElemCount(const GfxBspLoad *load, int lumpIndex, int elemSize)
{
    const lump_t *lump = &load->header->lumps[lumpIndex];
    if (LittleLong(lump->filelen) + LittleLong(lump->fileofs) > load->fileSize)
        R_Error(ERR_DROP, "\x15LoadMap: lump extends past end of file in %s", s_world.name);
    if (lump->fileofs < 4)
        R_Error(ERR_DROP, "\x15LoadMap: funny lump offset in %s", s_world.name);
    int count = lump->filelen / elemSize;
    if (lump->filelen < 0 || count * elemSize != lump->filelen)
        R_Error(ERR_DROP, "\x15LoadMap: funny lump size in %s", s_world.name);
    return count;
}

// Disk layout of lump 35: 48 bytes, Kisak DiskBrushModel.
struct DiskBrushModel
{
    float mins[3];
    float maxs[3];
    int firstSurface;
    int surfaceCount;
    int unused[4];
};

// Likely name/signature: KisakCOD r_bsp_load_obj.cpp; Retail 100019c0.
void R_CopyLightmap(const byte *srcImage, int srcWidth, int srcHeight, int bytesPerPixel,
    byte *dstImage, int tileX, int tileY, int tilesWide)
{
    dstImage = &dstImage[bytesPerPixel * (srcWidth * tilesWide * srcHeight * tileY + srcWidth * tileX)];
    for (int y = 0; y < srcHeight; ++y)
    {
        Com_Memcpy(dstImage, srcImage, bytesPerPixel * srcWidth);
        srcImage += bytesPerPixel * srcWidth;
        dstImage += bytesPerPixel * srcWidth * tilesWide;
    }
}

// Retail 10001a20: vertex weight shared by each lightmap pair, per material.
static int R_DetermineLightmapCoupling(const GfxBspLoad *load, int (*coupling)[31])
{
    const lump_t *lump = &load->header->lumps[7];
    int surfCount = R_GetLumpElemCount(load, 7, sizeof(DiskTriangleSoup));
    const DiskTriangleSoup *in = (const DiskTriangleSoup *)(load->fileBase + lump->fileofs);
    int pageCount = R_GetLumpElemCount(load, 1, 0x400000);
    int lmapCount = 0;
    for (int index = 0; index < surfCount; ++index)
    {
        int lmapIndex = (short)in[index].lightmapIndex;
        if (lmapIndex != 31 && lmapCount <= lmapIndex)
            lmapCount = lmapIndex + 1;
    }
    if (pageCount && pageCount != lmapCount)
        R_Error(ERR_DROP, "\x15LoadMap: funny lump size in %s", s_world.name);
    int vertCount[31];
    memset(vertCount, 0, sizeof(vertCount));
    memset(coupling, 0, sizeof(int) * 31 * 31);
    for (int materialIndex = 0; materialIndex < load->materialCount; ++materialIndex)
    {
        for (int index = 0; index < surfCount; ++index)
        {
            if ((short)in[index].materialIndex != materialIndex)
                continue;
            int lmapIndex = (short)in[index].lightmapIndex;
            if (lmapIndex != 31)
                vertCount[lmapIndex] += (short)in[index].vertexCount;
        }
        for (int lmapIndex = 0; lmapIndex < lmapCount; ++lmapIndex)
        {
            if (!vertCount[lmapIndex])
                continue;
            for (int otherIndex = lmapIndex + 1; otherIndex < lmapCount; ++otherIndex)
            {
                if (!vertCount[otherIndex])
                    continue;
                int *weight = &coupling[lmapIndex][otherIndex];
                *weight = *weight + vertCount[otherIndex] + vertCount[lmapIndex];
                if (*weight < 0)
                    *weight = 0x7fffffff;
                coupling[otherIndex][lmapIndex] = *weight;
            }
            vertCount[lmapIndex] = 0;
        }
    }
    return lmapCount;
}

// Retail 10001bc0: greedy grouping of strongly coupled lightmaps into tiles.
static int R_BuildLightmapMergability(const GfxBspLoad *load, r_lightmapGroup_t *groupInfo, int *reorder)
{
    int index;
    int other;
    int coupling[31][31];
    int lmapCount = R_DetermineLightmapCoupling(load, coupling);
    byte used[31];
    memset(used, 0, sizeof(used));
    int groupCount = 0;
    int wideCount;
    int highCount;
    if (r_optimizeLightmaps->current.enabled)
    {
        wideCount = vidConfig.maxTextureSize / 1024;
        highCount = vidConfig.maxTextureSize / 1024;
    }
    else
    {
        wideCount = 1;
        highCount = 1;
    }
    int placed = 0;
    while (placed < lmapCount)
    {
        int remaining = lmapCount - placed;
        while (highCount * wideCount > remaining)
        {
            if (wideCount >= highCount)
                wideCount >>= 1;
            else
                highCount >>= 1;
        }
        int tileCount = highCount * wideCount;
        if (tileCount >= 2)
        {
            int first = 31;
            int best = 31;
            for (index = 0; index < lmapCount; ++index)
            {
                if (!used[index])
                {
                    for (other = index + 1; other < lmapCount; ++other)
                    {
                        if (!used[other] && (first == 31 || coupling[index][other] > coupling[first][best]))
                        {
                            first = index;
                            best = other;
                        }
                    }
                }
            }
            reorder[placed++] = best;
            reorder[placed++] = first;
            used[best] = 1;
            used[first] = 1;
            for (int placedInGroup = 2; placedInGroup < tileCount; ++placedInGroup)
            {
                for (index = 0; index < lmapCount; ++index)
                {
                    coupling[first][index] += coupling[best][index];
                    coupling[index][first] = coupling[first][index];
                }
                best = 31;
                for (other = 0; other < lmapCount; ++other)
                {
                    if (!used[other] && (best == 31 || coupling[first][other] > coupling[first][best]))
                        best = other;
                }
                reorder[placed++] = best;
                used[best] = 1;
            }
        }
        else
        {
            for (index = 0; index < lmapCount; ++index)
            {
                if (!used[index])
                {
                    reorder[placed++] = index;
                    used[index] = 1;
                    break;
                }
            }
        }
        groupInfo[groupCount].wideCount = wideCount;
        groupInfo[groupCount].highCount = highCount;
        ++groupCount;
    }
    Com_Printf("%i merged lightmaps from %i original lightmaps\n", groupCount, lmapCount);
    return lmapCount;
}

// Retail 10001e30: fold sun visibility into one half-res lightmap for DX7.
static void R_CombineLightmapsForDx7(int height, int width, const float *sunColor, byte **images)
{
    int pixel = 0;
    if (height > 0)
    {
        // stand-in: guarded user-local sunRow gives sunPixel smaller symbol number than images[3] reload (SIB [edx+esi*1])
        int sunRow = 0;
        int rem = height;
        do
        {
            int sunPixel = sunRow;
            for (int x = 0; x < width; ++x)
            {
                float sunVis = images[3][sunPixel];
                int r = I_fround(((images[0][pixel] + sunVis * sunColor[0]) * 0.5f));
                int g = I_fround((((*(byte * const volatile *)&images[1])[pixel] + sunVis * sunColor[1]) * 0.5f));
                int b = I_fround((((*(byte * const volatile *)&images[2])[pixel] + sunVis * sunColor[2]) * 0.5f));
                images[0][pixel + 2] = (byte)I_min(255, r);
                images[0][pixel + 1] = (byte)I_min(255, g);
                images[0][pixel] = (byte)I_min(255, b);
                images[0][pixel + 3] = 255;
                pixel += 4;
                sunPixel += 2;
            }
            sunRow += width * 4;
        }
        while (--rem);
    }
}

void Image_Generate2D(GfxImage *image, byte *pixels, int width, int height, D3DFORMAT format);
void Image_Upload2D(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);
void Image_Upload3D(GfxImage *image, D3DFORMAT format, unsigned int mipLevel, const unsigned char *src);
// Expands Image_UploadData at the sites where retail inlines it.
#define R_UPLOAD_LIGHTMAP(image, format, src) Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, src)
// Retail 10001fb0: merge the lump 1 pages into tiled lightmap images.
// stand-in: dead math, only uses up compiler symbol ids
#define DEAD_OPS_10(x, a, b) x = x * a + b * a + b * a + b * a + b * a + b;
#define DEAD_OPS_50(x, a, b) \
    DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b)

void R_LoadLightmaps(GfxBspLoad *load)
{
    int row = 0;  // stand-in: first reference
    int tileCount = 0;  // stand-in: first reference
    vec3_t sunColor;
    VectorCopy(s_world.sunLight.color, sunColor);
    load->lmapMergeInfo[31].index = 31;
    Vector2Set(load->lmapMergeInfo[31].shift, 0.0f, 0.0f);
    Vector2Set(load->lmapMergeInfo[31].scale, 1.0f, 1.0f);
    r_lightmapGroup_t groupInfo[31];
    int reorder[32];
    int lmapCount = R_BuildLightmapMergability(load, groupInfo, reorder);
    if (!lmapCount)
    {
        s_world.lightmapCount = 0;
        return;
    }
    int widths[4];
    int heights[4];
    int bytesPerPixel[4];
    byte *images[4];
    int wide0 = groupInfo[0].wideCount;
    int high0 = groupInfo[0].highCount;
    int totalImageSize = high0 * wide0 * 0x400000;
    for (int i = 0; i < 3; ++i)
    {
        widths[i] = 512;
        heights[i] = 512;
        bytesPerPixel[i] = 4;
    }
    bytesPerPixel[3] = 1;
    widths[3] = 1024;
    heights[3] = 1024;
    images[0] = (byte *)ri.Hunk_AllocateTempMemoryInternal(totalImageSize);
    // stand-in: zero terms fold after the merge pass, so retail's three multiplies stay
    images[1] = images[0] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * wide0;
    images[2] = images[1] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * (wide0 + (wide0 - groupInfo[0].wideCount));
    images[3] = images[2] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * (wide0 + (high0 ^ groupInfo[0].highCount));
    const byte *lmapData = load->fileBase + load->header->lumps[1].fileofs;
    int lmapDataSize = load->header->lumps[1].filelen;
    if (!lmapDataSize)
        memset(images[0], 0xff, totalImageSize);
    s_world.lightmaps = (GfxLightmapArray *)ri.Hunk_AllocInternal(32 * sizeof(GfxLightmapArray));
    short groupIndex = 0;
    for (int placed = 0; placed < lmapCount; ++groupIndex)
    {
        int high = groupInfo[groupIndex].highCount;
        int wide = groupInfo[groupIndex].wideCount;
        tileCount = wide * high;
        for (int tile = 0; tile < tileCount; ++tile)
        {
            float scaleX = 1.0f / wide;
            float scaleY = 1.0f / high;
            int oldIndex = reorder[placed + tile];
            row = tile / groupInfo[groupIndex].wideCount;
            int col = tile % groupInfo[groupIndex].wideCount;
            if (lmapDataSize)
            {
                const byte *src = lmapData + oldIndex * 0x400000;
                for (int k = 0; k < 4; ++k)
                {
                    R_CopyLightmap(src, widths[k], heights[k], bytesPerPixel[k], images[k], col, row, wide);
                    src += widths[k] * heights[k] * bytesPerPixel[k];
                }
            }
            load->lmapMergeInfo[oldIndex].index = groupIndex;
            load->lmapMergeInfo[oldIndex].shift[0] = col * scaleX;
            load->lmapMergeInfo[oldIndex].scale[0] = scaleX;
            load->lmapMergeInfo[oldIndex].scale[1] = scaleY;
            load->lmapMergeInfo[oldIndex].shift[1] = row * scaleY;
        }
        if (r_rendererInUse->current.integer == 2)
        {
            s_world.lightmaps[groupIndex][0] = Image_Alloc(va("*lightmap%i", groupIndex), 2, 1, 4);
            R_CombineLightmapsForDx7(high * 512, wide * 512, sunColor, images);
            Image_Generate2D(s_world.lightmaps[groupIndex][0], images[0], wide * 512, high * 512, D3DFMT_A8R8G8B8);
        }
        else
        {
            for (int k = 0; k < 4; ++k)
            {
                s_world.lightmaps[groupIndex][k] = Image_Alloc(va("*lightmap%i_%i", groupIndex, k), 2, 1, 4);
                Image_Generate2D(s_world.lightmaps[groupIndex][k], images[k], widths[k] * wide, heights[k] * high,
                    bytesPerPixel[k] == 4 ? D3DFMT_A8R8G8B8 : D3DFMT_L8);
            }
        }
        placed += tileCount;
    }
    // stand-in: 250 dead operations give the retail operand order in the inlined R_CopyLightmap
    int unused = lmapCount;
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    s_world.lightmapCount = groupIndex;
    ri.Hunk_FreeTempMemory(images[0]);
}
#undef DEAD_OPS_10
#undef DEAD_OPS_50

// Likely name: KisakCOD r_bsp_load_obj.cpp; Retail out-of-line copy 100025d0.
void R_LoadLightGridColors(GfxBspLoad *load)
{
    const lump_t *lump = &load->header->lumps[3];
    s_world.lightGrid.colorCount = R_GetLumpElemCount(load, 3, sizeof(GfxLightGridColors));
    s_world.lightGrid.colors = (GfxLightGridColors *)ri.Hunk_AllocInternal(lump->filelen);
    const byte *in = load->fileBase + lump->fileofs;
    Com_Memcpy(s_world.lightGrid.colors, in, lump->filelen);
}

// Retail 10002620: lump 2, 8-byte points copied field by field.
void R_LoadLightGridPoints(GfxBspLoad *load)
{
    const lump_t *lump = &load->header->lumps[2];
    s_world.lightGrid.pointCount = R_GetLumpElemCount(load, 2, sizeof(GfxLightGridPoint));
    s_world.lightGrid.points = (GfxLightGridPoint *)ri.Hunk_AllocInternal(lump->filelen);
    const GfxLightGridPoint *in = (const GfxLightGridPoint *)(load->fileBase + lump->fileofs);
    GfxLightGridPoint *out = s_world.lightGrid.points;
    for (int index = 0; index < s_world.lightGrid.pointCount; ++index, ++in, ++out)
    {
        out->xyzHighBits = in->xyzHighBits;
        out->xyzLowBitsAndSunVisible = in->xyzLowBitsAndSunVisible;
        out->needsTrace = in->needsTrace;
        out->colorsIndex = in->colorsIndex;
    }
}

// Likely name: KisakCOD r_bsp_load_obj.cpp; Retail out-of-line copy 10002690.
void R_LoadMaterials(GfxBspLoad *load)
{
    const lump_t *lump = &load->header->lumps[0];
    load->materialCount = R_GetLumpElemCount(load, 0, sizeof(dmaterial_t));
    load->materials = (const dmaterial_t *)(load->fileBase + lump->fileofs);
}

// Retail 100026c0: triangle bounds and merged lightmap coords per index.
static void R_SetSurfaceBoundsAndLmapCoords(srfTriangles_t *tris, GfxWorldVertex *verts,
    const DiskGfxVertex *diskVerts, const r_lightmapMerge_t *merge)
{
    VectorSet(tris->bounds[0], 131072.0f, 131072.0f, 131072.0f);
    VectorSet(tris->bounds[1], -131072.0f, -131072.0f, -131072.0f);
    for (int index = 0; index < tris->indexCount; ++index)
    {
        int vertIndex = ((const unsigned short *)tris->indices)[index] + tris->firstVertex;
        GfxWorldVertex *vert = &verts[vertIndex];
        for (int axis = 0; axis < 3; ++axis)
        {
            if (vert->xyz[axis] < tris->bounds[0][axis])
                tris->bounds[0][axis] = vert->xyz[axis];
            if (vert->xyz[axis] > tris->bounds[1][axis])
                tris->bounds[1][axis] = vert->xyz[axis];
        }
        vert->lmapCoord[0] = FloatFromBits(*(const int *)&diskVerts[vertIndex].lmapCoord[0]) * merge->scale[0] + merge->shift[0];
        vert->lmapCoord[1] = FloatFromBits(*(const int *)&diskVerts[vertIndex].lmapCoord[1]) * merge->scale[1] + merge->shift[1];
    }
}

// Retail 100027c0: reuse the sort group of an identical earlier surface.
static unsigned short R_GetSurfaceSortGroup(const Material *material, const GfxSurface *surfaces,
    int surfCount, const srfTriangles_t *tris)
{
    unsigned short sortGroup = 0;
    for (int index = 0; index < surfCount; ++index)
    {
        const GfxSurface *surface = &surfaces[index];
        if (surface->material != material)
            continue;
        if (surface->tris->firstVertex == tris->firstVertex
            && surface->tris->vertexCount == tris->vertexCount)
            return surface->sortGroup;
        if (sortGroup <= surface->sortGroup)
            sortGroup = surface->sortGroup + 1;
    }
    if (sortGroup >= 0x800)
        Com_Error(ERR_DROP, "Material %s has more than %i sort groups\n", material->info.name, 0x800);
    return sortGroup;
}

// Retail 10002840: the first surface seeds the bounds.
void ExpandBounds(const vec3_t addedmins, const vec3_t addedmaxs, vec3_t mins, vec3_t maxs);
struct R_Vec3Bits { float v[3]; };
static void R_CalculateWorldBounds(float *mins, float *maxs)
{
    bool seeded = false;
    mins[0] = 0.0f;
    mins[1] = 0.0f;
    mins[2] = 0.0f;
    maxs[0] = 0.0f;
    maxs[1] = 0.0f;
    maxs[2] = 0.0f;
    for (int index = 0; index < s_world.surfaceCount; ++index)
    {
        const srfTriangles_t *tris = s_world.surfaces[index].tris;
        if (!seeded)
        {
            *(R_Vec3Bits *)mins = *(const R_Vec3Bits *)tris->bounds[0];
            *(R_Vec3Bits *)maxs = *(const R_Vec3Bits *)tris->bounds[1];
            seeded = true;
        }
        ExpandBounds(tris->bounds[0], tris->bounds[1], mins, maxs);
    }
}

// Retail 10002940: Kisak R_SetSkyImage, name compare instead of hash.
static void R_SetSkyImage(const Material *skyMaterial)
{
    for (int index = 0; index < skyMaterial->textureCount; ++index)
    {
        const MaterialTextureDef *texdef = &skyMaterial->textures[index];
        if (stricmp(texdef->name, "colorMap"))
            continue;
        if (texdef->semantic == 5 || texdef->u.image->mapType != 5)
            R_Error(ERR_DROP, "colorMap '%s' for sky material '%s' is not a cubemap\n",
                texdef->u.image->name, skyMaterial->info.name);
        s_world.skyImage = texdef->u.image;
        s_world.skySamplerState = texdef->samplerState;
        return;
    }
}

// Retail 100029c0: lumps 7-9, vertices then triangle surfaces.
void R_LoadSurfaces(GfxBspLoad *load)
{
    int surfCount = R_GetLumpElemCount(load, 7, sizeof(DiskTriangleSoup));
    const DiskTriangleSoup *in = (const DiskTriangleSoup *)(load->fileBase + load->header->lumps[7].fileofs);
    if (!surfCount)
        R_Error(ERR_DROP, "\x15LoadMap: no surfaces in %s", s_world.name);
    int vertCount = R_GetLumpElemCount(load, 8, sizeof(DiskGfxVertex));
    if (!vertCount)
        R_Error(ERR_DROP, "\x15LoadMap: no vertices in %s", s_world.name);
    const DiskGfxVertex *diskVerts = (const DiskGfxVertex *)(load->fileBase + load->header->lumps[8].fileofs);
    s_world.vertexCount = vertCount;
    GfxWorldVertex *verts = (GfxWorldVertex *)ri.Hunk_AllocInternal(vertCount * sizeof(GfxWorldVertex));
    s_world.vd.vertices = verts;
    for (int index = 0; index < vertCount; ++index)
    {
        verts[index].xyz[0] = diskVerts[index].xyz[0];
        verts[index].xyz[1] = diskVerts[index].xyz[1];
        verts[index].xyz[2] = diskVerts[index].xyz[2];
        Byte4Copy(diskVerts[index].color, verts[index].color.array);
        verts[index].texCoord[0] = diskVerts[index].texCoord[0];
        verts[index].texCoord[1] = diskVerts[index].texCoord[1];
        verts[index].lmapCoord[0] = diskVerts[index].lmapCoord[0];
        verts[index].lmapCoord[1] = diskVerts[index].lmapCoord[1];
        VectorCopy(diskVerts[index].tangent, verts[index].tangent);
        verts[index].binormal[0] = diskVerts[index].binormal[0];
        verts[index].binormal[1] = diskVerts[index].binormal[1];
        verts[index].binormal[2] = diskVerts[index].binormal[2];
        GfxWorldVertex *out = &verts[index];
        out->normal[0] = diskVerts[index].normal[0];
        out->normal[1] = diskVerts[index].normal[1];
        out->normal[2] = diskVerts[index].normal[2];
    }
    const lump_t *indexLump = &load->header->lumps[9];
    if (LittleLong(indexLump->filelen) + LittleLong(indexLump->fileofs) > load->fileSize)
        R_Error(ERR_DROP, "LoadMap: lump extends past end of file in %s", s_world.name);
    if (indexLump->fileofs < 4)
        R_Error(ERR_DROP, "LoadMap: funny lump offset in %s", s_world.name);
    int indexLen = indexLump->filelen;
    if (indexLen < 0 || indexLen / 2 * 2 != indexLen)
        R_Error(ERR_DROP, "LoadMap: funny lump size in %s", s_world.name);
    // stand-in: volatile read keeps header a named value, for the retail registers
    const dheader_t *header = *(const dheader_t *const volatile *)&load->header;
    const byte *indexBase = load->fileBase + header->lumps[9].fileofs;
    s_world.surfaceCount = surfCount;
    s_world.surfaces = (GfxSurface *)ri.Hunk_AllocInternal(surfCount * sizeof(GfxSurface));
    int indexBytes = 0;
    for (int index = 0; index < surfCount; ++index)
        indexBytes = (indexBytes + 31 + (short)in[index].indexCount * 2) & ~31;
    byte *indexMem = (byte *)ri.Hunk_AllocInternal(indexBytes);
    srfTriangles_t *tris = (srfTriangles_t *)ri.Hunk_AllocInternal(surfCount * sizeof(srfTriangles_t));
    const Material *skyMaterial = 0;
    GfxSurface *&surfaces = s_world.surfaces;
    s_world.skySurfCount = 0;
    for (int index = 0; index < surfCount; ++index, ++tris)
    {
        tris->firstVertex = in[index].firstVertex;
        tris->vertexCount = in[index].vertexCount;
        tris->surfaceType = SF_TRIANGLES;
        tris->indexCount = in[index].indexCount;
        tris->indices = (int (*)[4])indexMem;
        Com_Memcpy(indexMem, indexBase + in[index].firstIndex * 2, tris->indexCount * 2);
        // stand-in: volatile read, for the retail merge address
        int lmapIndex = *(const volatile short *)&in[index].lightmapIndex;
        const r_lightmapMerge_t *merge = &load->lmapMergeInfo[lmapIndex];
        R_SetSurfaceBoundsAndLmapCoords(tris, verts, diskVerts, merge);
        const char *name = load->materials[(short)in[index].materialIndex].material;
        Material *material = Material_Register(name, 9);
        surfaces[index].material = material;
        surfaces[index].sortGroup = R_GetSurfaceSortGroup(surfaces[index].material, surfaces, index, tris);
        surfaces[index].tris = tris;
        surfaces[index].lightmapIndex = merge->index;
        indexMem += (tris->indexCount * 2 + 31) & ~31;
        if (material->info.gameFlags & 8)
        {
            if (skyMaterial && skyMaterial != material)
                Com_Error(ERR_DROP, "map has at least two different skies: %s and %s\nOnly one sky per map is supported\n",
                    material->info.name, skyMaterial->info.name);
            skyMaterial = material;
            ++s_world.skySurfCount;
        }
    }
    if (!s_world.skySurfCount)
    {
        s_world.skyImage = 0;
        s_world.skyStartSurfs = 0;
    }
    else
    {
        R_SetSkyImage(skyMaterial);
        int skySize = s_world.skySurfCount * sizeof(int);
        s_world.skyStartSurfs = (int *)ri.Hunk_AllocInternal(skySize);
        s_world.skySurfCount = 0;
        for (int index = 0; index < surfCount; ++index)
        {
            if (s_world.surfaces[index].material == skyMaterial)
                s_world.skyStartSurfs[s_world.skySurfCount++] = index;
        }
    }
    R_CalculateWorldBounds(s_world.mins, s_world.maxs);
    s_world.vd.worldVb = R_CreateWorldVertexBuffer(s_world.vd.vertices, s_world.vertexCount);
}

// Retail 10002db0: Kisak R_LoadSubmodels.
void R_LoadSubmodels(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 35, sizeof(DiskBrushModel));
    const DiskBrushModel *in = (const DiskBrushModel *)(load->fileBase + load->header->lumps[35].fileofs);
    GfxBrushModel *out = (GfxBrushModel *)ri.Hunk_AllocInternal(count * sizeof(GfxBrushModel));
    s_world.models = out;
    s_world.modelCount = count;
    for (int index = 0; index < count; ++index)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            out->bounds[0][axis] = in->mins[axis];
            out->bounds[1][axis] = in->maxs[axis];
        }
        out->surfaceCount = in->surfaceCount;
        out->startSurfIndex = out->surfaceCount ? in->firstSurface : -1;
        ++in;
        ++out;
    }
}

// Likely name: Mac r_bsp_load_obj.c; Retail out-of-line copy 10002e40 (inlined at every call).
const char *R_ValueForKey(const char *key, const char *(*vars)[2], int count)
{
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
            return vars[index][1];
    return 0;
}

// Retail 10002e80; descriptive name.
double R_FloatForKey(const char *key, float defaultValue,
    const char *(*vars)[2], int count)
{
    const char *value = R_ValueForKey(key, vars, count);
    if (!value)
        return defaultValue;
    return atof(value);
}

// Retail 10002ed0; descriptive name.
Bool R_VectorForKey(const char *key, const char *defaultValue,
    const char *(*vars)[2], int count, float *out)
{
    const char *value = 0;
    Bool found = 1;
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
        {
            value = vars[index][1];
            break;
        }
    if (!value)
    {
        value = defaultValue;
        found = 0;
    }
    out[0] = 0.0f;
    out[1] = 0.0f;
    out[2] = 0.0f;
    sscanf(value, "%f %f %f", &out[0], &out[1], &out[2]);
    return found;
}

// Retail 10002f50: four unsigned hex components.
Bool R_Vec4ForKeyHex(const char *key, const char *defaultValue,
    const char *(*vars)[2], int count, float *out)
{
    const char *value = 0;
    Bool found = 1;
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
        {
            value = vars[index][1];
            break;
        }
    if (!value)
    {
        value = defaultValue;
        found = 0;
    }
    unsigned int components[4];
    if (sscanf(value, "%02x%02x%02x%02x", &components[0], &components[1],
        &components[2], &components[3]) != 4)
        R_Error(ERR_DROP, "\x15R_Vec4ForKeyHex: invalid value\n");
    for (int index = 0; index != 4; ++index)
        out[index] = (float)components[index] * (1.0f / 255.0f);
    return found;
}

// Name unconfirmed; Retail out-of-line copy at 10003010, no direct callers in retail.
Bool R_IsMissingOrBadModel(const XModel *model)
{
    if (!model)
        return true;
    return ri.XModelBad(model) != 0;
}

// Retail 10003030: validation failure retries the original default static model.
Bool R_IsValidStaticModel(const char *(*vars)[2], int count,
    XModel **outModel, float *outOrigin)
{
    vec3_t origin;
    if (!R_VectorForKey("origin", "0 0 0", vars, count, origin))
        R_Error(ERR_DROP, "\x15R_LoadMiscModel: no origin specified\n");
    const char *name;
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], "model"))
        {
            name = vars[index][1];
            goto foundModel;
        }
    name = 0;
foundModel:
    if (!name)
        R_Error(ERR_DROP, "\x15R_LoadMiscModel: no model specified in misc_model at (%.0f %.0f %.0f)\n",
            origin[0], origin[1], origin[2]);
    if (!strnicmp(name, "xmodel/shadow_", 14))
        return 0;
    XModel *model = R_RegisterModel(name);
    if (!model || ri.XModelBad(model) || !R_ValidateStaticModel(model))
    {
        Com_Printf("^1bad static model '%s' at (%.0f %.0f %.0f)\n",
            name, origin[0], origin[1], origin[2]);
        model = R_RegisterModel("xmodel/default_static_model");
    }
    if (!model)
        return 0;
    if (ri.XModelBad(model))
        return 0;
    if (outModel)
        *outModel = model;
    if (outOrigin)
        VectorCopy(origin, outOrigin);
    return 1;
}

// Name unconfirmed; Retail out-of-line copy 10003180/38.
void R_GetDebugGroundLightColor(float *ground, bool hasGroundLight, Bool foundGround)
{
    if (hasGroundLight)
    {
        ground[3] = 0.0f;
        ground[2] = 0.0f;
        ground[1] = 1.0f;
        if (foundGround)
            ground[0] = 0.0f;
        else
            ground[0] = 1.0f;
    }
    else
    {
        Vector4Set(ground, 1.0f, 0.0f, 0.0f, 0.0f);
    }
}

// Retail 100031b0: use the Z component of modelscale_vec, as in the PC caller.
void R_LoadMiscModel(const char *(*vars)[2], int count)
{
    XModel *model;
    vec3_t origin;
    if (!R_IsValidStaticModel(vars, count, &model, origin))
        return;
    GfxStaticModelInstance *instance = &s_world.smodelInsts[s_world.smodelCount++];
    vec3_t angles;
    float yaw = (float)R_FloatForKey("angle", 0.0f, vars, count);
    if (yaw != 0.0f)
    {
        VectorSet(angles, 0.0f, yaw, 0.0f);
    }
    else
        R_VectorForKey("angles", "0 0 0", vars, count, angles);
    vec3_t scale;
    if (!R_VectorForKey("modelscale_vec", "1 1 1", vars, count, scale))
        scale[2] = scale[1] = scale[0] = (float)R_FloatForKey("modelscale", 1.0f, vars, count);
    R_CreateStaticModel(&s_world, model, origin, angles, scale[2], instance);
    bool hasGroundLight = (ri.XModelGetFlags(model) & 1) != 0;
    vec4_t ground;
    Bool foundGround = R_Vec4ForKeyHex("gndLt", "FF000000", vars, count, ground);
    float sunVisibility;
    vec4_t colors[6];
    if (r_showGroundLit->current.enabled)
    {
        R_GetDebugGroundLightColor(ground, hasGroundLight, foundGround);
        R_GetStaticModelLightingFromGround(ground, &sunVisibility, colors);
    }
    else
    {
        if (hasGroundLight && foundGround)
            R_GetStaticModelLightingFromGround(ground, &sunVisibility, colors);
        else
            R_GetStaticModelLightingFromGrid(&s_world, instance, &sunVisibility, colors);
        float direct = (float)R_FloatForKey("directLightScale", 1.0f, vars, count);
        if (direct < 0.0f)
            R_Error(ERR_DROP, "\x15'directLightScale' may not be negative.");
        float indirect = (float)R_FloatForKey("indirectLightScale", 1.0f, vars, count);
        if (indirect < 0.0f)
            R_Error(ERR_DROP, "\x15'indirectLightScale' may not be negative.");
        R_ScaleStaticModelLighting(direct, indirect, &sunVisibility, colors);
    }
    R_CacheStaticModelLighting(&s_world, instance, sunVisibility, colors);
}

const char *R_ParseSunLight(SunLightParseParams *params, const char *text)
{
    const char *token;
    char key[2048];
    char value[2048];

    // stand-in: dead call only sets where this function falls in the compile order.
    if (0) R_LoadLightGridColors(0);
    for (;;)
    {
        R_PARSE_TOKEN(token, &text);
        if (!token[0] || token[0] == '}')
            break;
        if (token[0] == '{')
        {
            params->ambientScale = 0.0f;
            params->sunLight = 0.0f;
            params->diffuseFraction = 0.5f;
            params->diffuseColorHasBeenSet = 0;
            params->ambientColor[0] = 0.0f;
            params->ambientColor[1] = 0.0f;
            params->ambientColor[2] = 0.0f;
            params->sunColor[0] = 0.0f;
            params->sunColor[1] = 0.0f;
            params->sunColor[2] = 0.0f;
            params->diffuseColor[0] = 0.0f;
            params->diffuseColor[1] = 0.0f;
            params->diffuseColor[2] = 0.0f;
            continue;
        }
        I_strncpyz(key, token, sizeof(key));
        R_PARSE_TOKEN(token, &text);
        if (!token[0] || token[0] == '}')
            break;
        I_strncpyz(value, token, sizeof(value));
        if (!I_stricmp(key, "ambient"))
        {
            params->ambientScale = (float)atof(value);
            if (params->ambientScale > 2.0f)
            {
                Com_Printf("^3WARNING: ambient too big, assuming it uses the old 0-255 scale instead of the proper 0-1 scale (value = '%s')\n", value);
                params->ambientScale = params->ambientScale * 0.015686275f;
            }
        }
        else if (!I_stricmp(key, "_color"))
        {
            VectorClear(params->ambientColor);
            sscanf(value, "%f %f %f", &params->ambientColor[0], &params->ambientColor[1], &params->ambientColor[2]);
            continue;
        }
        else if (!I_stricmp(key, "diffuseFraction"))
        {
            params->diffuseFraction = (float)atof(value);
        }
        else if (!I_stricmp(key, "suncolor"))
        {
            VectorClear(params->sunColor);
            sscanf(value, "%f %f %f", &params->sunColor[0], &params->sunColor[1], &params->sunColor[2]);
            Vec3ScaleToUnitMax(params->sunColor, params->sunColor);
        }
        else if (!I_stricmp(key, "sundiffusecolor"))
        {
            VectorClear(params->diffuseColor);
            sscanf(value, "%f %f %f", &params->diffuseColor[0], &params->diffuseColor[1], &params->diffuseColor[2]);
            Vec3ScaleToUnitMax(params->diffuseColor, params->diffuseColor);
            params->diffuseColorHasBeenSet = 1;
        }
        else if (!I_stricmp(key, "sunlight"))
        {
            params->sunLight = (float)atof(value);
        }
        else if (!I_stricmp(key, "sundirection"))
        {
            VectorClear(params->angles);
            sscanf(value, "%f %f %f", &params->angles[0], &params->angles[1], &params->angles[2]);
            continue;
        }
        else if (!I_stricmp(key, "name"))
        {
            I_strncpyz(params->name, value, sizeof(params->name));
        }
    }
    return text;
}

void R_InterpretSunLightParseParamsIntoLights(SunLightParseParams *sunParse, GfxLight *sunLight);

// KisakCOD name; Retail out-of-line copy 100037e0/45.
void R_LoadSunSettings(GfxBspLoad *load)
{
    R_ParseSunLight(&s_world.sunParse, (const char *)(load->fileBase + load->header->lumps[37].fileofs));
    R_InterpretSunLightParseParamsIntoLights(&s_world.sunParse, &s_world.sunLight);
}

// name unconfirmed: local BSP node layout
struct BspNodeA
{
    int childCount;
    BspNodeA *parent;
    int leafIndex;
    union
    {
        const void *plane;
        int cluster;
    };
    BspNodeA *front;
    BspNodeA *back;
};

void R_SetParentAndCell_r(BspNodeA *node, BspNodeA *parent);

// Unreferenced 8 bytes before s_world in retail; name unknown.
int r_bspLoadUnknown8[2];
GfxWorld s_world;

void R_AllocStaticModels(GfxAabbTree *tree);
void R_SortGfxAabbTree(GfxWorld *world, GfxAabbTree *tree);

// name unconfirmed: builds the static model aabb trees of every cell
void R_BuildCellAabbTrees()
{
    int cellIndex;

    for (cellIndex = 0; cellIndex < s_world.cellCount; cellIndex++)
        R_AllocStaticModels(s_world.cells[cellIndex].aabbTree);
    for (cellIndex = 0; cellIndex < s_world.cellCount; cellIndex++)
        R_SortGfxAabbTree(&s_world, s_world.cells[cellIndex].aabbTree);
}

void R_PrepareStaticModelLightingCache(GfxWorld *world, int count);
void R_FinishStaticModelLightingCache(GfxWorld *world);
void R_BuildCellAabbTrees();

// Retail 10003880: both passes inline the same entity key/value loop; a macro leaves no stray copy.
#define R_PARSE_SPAWN_VARS(textp, characters, vars, count) { \
    (vars)[0][0] = ""; \
    (count) = 1; \
    int used = 0; \
    for (;;) \
    { \
        const char *token; \
        R_PARSE_TOKEN(token, textp); \
        if (!token[0] || token[0] == '}') \
            break; \
        if (!strcmp(token, "classname")) \
            slot = 0; \
        else \
        { \
            if ((count) == 64) \
                R_Error(ERR_DROP, "\x15R_LoadEntities: MAX_SPAWN_VARS (%i) reached\n", 64); \
            slot = (count)++; \
        } \
        (vars)[slot][0] = (characters) + used; \
        int length = strlen(token) + 1; \
        used += length; \
        memcpy((char *)(vars)[slot][0], token, length); \
        R_PARSE_TOKEN(token, textp); \
        (vars)[slot][1] = (characters) + used; \
        length = strlen(token) + 1; \
        used += length; \
        memcpy((char *)(vars)[slot][1], token, length); \
    } \
    if (!(vars)[0][0][0]) \
        R_Error(ERR_DROP, "\x15R_LoadEntities: entity without a classname\n"); \
}

// Retail 10003880/1214: count valid models before allocating and loading them.
void R_LoadEntities(GfxBspLoad *load)
{
    const char *start = (const char *)load->fileBase + load->header->lumps[37].fileofs;
    char *characters = (char *)ri.Hunk_AllocateTempMemoryInternal(load->header->lumps[37].filelen);
    const char *vars[64][2];
    int slot;
    int count;
    int modelCount = 0;
    const char *text = start;
    for (;;)
    {
        const char *token;
        R_PARSE_TOKEN(token, &text);
        if (!text || token[0] != '{')
            break;
        R_PARSE_SPAWN_VARS(&text, characters, vars, count);
        if (!stricmp(vars[0][1], "misc_model") && R_IsValidStaticModel(vars, count, 0, 0))
            ++modelCount;
    }
    s_world.smodelInsts = (GfxStaticModelInstance *)ri.Hunk_AllocInternal(modelCount * sizeof(GfxStaticModelInstance));
    s_world.smodelCount = 0;
    R_PrepareStaticModelLightingCache(&s_world, modelCount);
    text = start;
    for (;;)
    {
        const char *token;
        R_PARSE_TOKEN(token, &text);
        if (token[0] != '{')
            break;
        R_PARSE_SPAWN_VARS(&text, characters, vars, count);
        if (!stricmp(vars[0][1], "misc_model"))
            R_LoadMiscModel(vars, count);
    }
    R_FinishStaticModelLightingCache(&s_world);
    R_BuildCellAabbTrees();
    ri.Hunk_ClearTempMemory();
}

// Retail 10003d40: bounds come from the surfaces or the child trees.
static int R_FinishLoadingAabbTrees_r(GfxAabbTree *tree, int totalTreesUsed)
{
    tree->mins[0] = 131072.0f;
    tree->mins[1] = 131072.0f;
    tree->mins[2] = 131072.0f;
    tree->maxs[0] = -131072.0f;
    tree->maxs[1] = -131072.0f;
    tree->maxs[2] = -131072.0f;
    if (!tree->childCount)
    {
        const GfxSurface *surf = &s_world.surfaces[tree->startSurfIndex];
        for (int surfIndex = 0; surfIndex < tree->surfaceCount; ++surfIndex, ++surf)
        {
            const srfTriangles_t *tris = surf->tris;
            for (int axis = 0; axis < 3; ++axis)
            {
                if (tree->mins[axis] > tris->bounds[0][axis])
                    tree->mins[axis] = tris->bounds[0][axis];
                if (tree->maxs[axis] < tris->bounds[1][axis])
                    tree->maxs[axis] = tris->bounds[1][axis];
            }
        }
        return totalTreesUsed;
    }
    tree->children = &rgl.aabbTrees[totalTreesUsed];
    totalTreesUsed += tree->childCount;
    for (int childIndex = 0; childIndex < tree->childCount; ++childIndex)
    {
        totalTreesUsed = R_FinishLoadingAabbTrees_r(&tree->children[childIndex], totalTreesUsed);
        ExpandBounds(tree->children[childIndex].mins, tree->children[childIndex].maxs, tree->mins, tree->maxs);
    }
    return totalTreesUsed;
}

// Retail 10003ee0: lump 22, then each root tree claims its children.
void R_LoadAabbTrees(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 22, sizeof(DiskGfxAabbTree));
    const DiskGfxAabbTree *in = (const DiskGfxAabbTree *)(load->fileBase + load->header->lumps[22].fileofs);
    GfxAabbTree *out = (GfxAabbTree *)ri.Hunk_AllocInternal(count * sizeof(GfxAabbTree));
    rgl.aabbTrees = out;
    rgl.aabbTreeCount = count;
    for (int index = 0; index < count; ++index)
    {
        int surfaceCount = in[index].surfaceCount;
        out[index].startSurfIndex = surfaceCount ? in[index].firstSurface : -1;
        out[index].surfaceCount = surfaceCount;
        out[index].childCount = in[index].childCount;
    }
    for (int index = 0; index < count; )
        index = R_FinishLoadingAabbTrees_r(&rgl.aabbTrees[index], index + 1);
}

// Retail 10003f90: lump 23; portals hold an index until R_LoadPortals.
void R_LoadCells(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 23, sizeof(DiskGfxCell));
    const DiskGfxCell *in = (const DiskGfxCell *)(load->fileBase + load->header->lumps[23].fileofs);
    GfxCell *out = (GfxCell *)ri.Hunk_AllocInternal(count * sizeof(GfxCell));
    s_world.cells = out;
    s_world.cellCount = count;
    for (int index = 0; index < count; ++index)
    {
        out[index].mins[0] = in[index].mins[0];
        out[index].mins[1] = in[index].mins[1];
        out[index].mins[2] = in[index].mins[2];
        out[index].maxs[0] = in[index].maxs[0];
        out[index].maxs[1] = in[index].maxs[1];
        out[index].maxs[2] = in[index].maxs[2];
        out[index].aabbTree = &rgl.aabbTrees[in[index].aabbTreeIndex];
        out[index].portals = (GfxPortal *)(in[index].firstPortal * sizeof(GfxPortal));
        out[index].portalCount = in[index].portalCount;
        int cullGroupCount = in[index].cullGroupCount;
        out[index].cullGroups = cullGroupCount ? &rgl.cullGroupIndices[in[index].firstCullGroup] : 0;
        out[index].cullGroupCount = cullGroupCount;
        int occluderCount = in[index].occluderCount;
        out[index].occluders = occluderCount ? &rgl.occluderIndices[in[index].firstOccluder] : 0;
        out[index].occluderCount = occluderCount;
    }
}

// Retail 10004080: lump 17, Kisak name.
void R_LoadPortalVerts(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 17, sizeof(vec3_t));
    const vec3_t *in = (const vec3_t *)(load->fileBase + load->header->lumps[17].fileofs);
    vec3_t *out = (vec3_t *)ri.Hunk_AllocInternal(count * sizeof(vec3_t));
    rgl.portalVerts = out;
    for (int index = 0; index < count; ++index)
    {
        out[index][0] = in[index][0];
        out[index][1] = in[index][1];
        out[index][2] = in[index][2];
    }
}

typedef char planeSlotCheck[offsetof(refimport_t, CM_GetPlaneNum)
    - offsetof(refimport_t, Hunk_AllocInternal) == (GFX_VERSION >= 13 ? 0x270 : 0x240) ? 1 : -1];
void PerpendicularVector(const vec3_t src, vec3_t dst);

// Retail 10004170: lump 24, then cell portal indices become pointers.
void R_LoadPortals(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 24, sizeof(DiskGfxPortal));
    const DiskGfxPortal *in = (const DiskGfxPortal *)(load->fileBase + load->header->lumps[24].fileofs);
    GfxPortal *portals = (GfxPortal *)ri.Hunk_AllocInternal(count * sizeof(GfxPortal));
    for (int index = 0; index < count; ++index)
    {
        int planeIndex = in[index].planeIndex;
        const float *plane = (const float *)ri.CM_GetPlaneNum(planeIndex);
        GfxPortal *out = &portals[index];
        // stand-in: volatile coeffs[0] store keeps R_SetDpvsPlaneSides reloading coeffs[0] from memory
        *(volatile float *)&out->plane.coeffs[0] = plane[0];
        out->plane.coeffs[1] = plane[1];
        out->plane.coeffs[2] = plane[2];
        out->plane.coeffs[3] = -plane[3];
        R_SetDpvsPlaneSides(&out->plane);
        out->cell = &s_world.cells[in[index].cellIndex];
        out->vertices = &rgl.portalVerts[in[index].firstPortalVertex];
        portals[index].vertexCount = (byte)in[index].portalVertexCount;
        out->hullPointCount = 0;
        out->hullPoints = 0;
        PerpendicularVector(plane, out->hullAxis[0]);
        float *axis0 = out->hullAxis[0];
        float *axis1 = out->hullAxis[1];
        axis1[0] = axis0[2] * plane[1] - plane[2] * axis0[1];
        axis1[1] = axis0[0] * plane[2] - plane[0] * axis0[2];
        axis1[2] = plane[0] * axis0[1] - axis0[0] * plane[1];
    }
    for (int index = 0; index < s_world.cellCount; ++index)
    {
        GfxCell *cell = &s_world.cells[index];
        cell->portals = cell->portalCount ? &portals[(int)cell->portals / (int)sizeof(GfxPortal)] : 0;
    }
}

// Retail 10004300: lump 10, Kisak R_LoadCullGroups.
void R_LoadCullGroups(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 10, sizeof(DiskGfxCullGroup));
    const DiskGfxCullGroup *in = (const DiskGfxCullGroup *)(load->fileBase + load->header->lumps[10].fileofs);
    GfxCullGroup *out = (GfxCullGroup *)ri.Hunk_AllocInternal(count * sizeof(GfxCullGroup));
    s_world.cullGroups = out;
    s_world.cullGroupCount = count;
    for (int index = 0; index < count; ++index)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            out[index].mins[axis] = in[index].mins[axis];
            out[index].maxs[axis] = in[index].maxs[axis];
        }
        int surfaceCount = in[index].surfaceCount;
        int firstSurface;
        if (surfaceCount)
            firstSurface = in[index].firstSurface;
        else
            firstSurface = -1;
        out[index].startSurfIndex = firstSurface;
        out[index].surfaceCount = surfaceCount;
    }
}

// Retail 100043d0: lump 11, Kisak name.
__declspec(noinline) void R_LoadCullGroupIndices(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 11, 4);
    const int *in = (const int *)(load->fileBase + load->header->lumps[11].fileofs);
    int *out = (int *)ri.Hunk_AllocInternal(count * 4);
    rgl.cullGroupIndices = out;
    for (int index = 0; index < count; ++index)
        out[index] = in[index];
}

// Retail 10004430: lumps 18-20, planes come from the collision map.
void R_LoadOccluders(GfxBspLoad *load)
{
    int occluderIndex;
    int planeIndex;
    int edgeIndex;
    int occluderCount;
    const DiskGfxOccluder *diskOccluders;
    GfxOccluder *occluders;
    const int *planeIndices;
    const float *plane;
    DpvsPlane *sideplanes;
    const DiskGfxOccluderEdge *diskEdges;
    GfxOccluderEdge *edges;

    occluderCount = R_GetLumpElemCount(load, 18, sizeof(DiskGfxOccluder));
    diskOccluders = (const DiskGfxOccluder *)(load->fileBase + load->header->lumps[18].fileofs);
    occluders = (GfxOccluder *)ri.Hunk_AllocInternal(occluderCount * sizeof(GfxOccluder));
    int planeCount = R_GetLumpElemCount(load, 19, 4);
    planeIndices = (const int *)(load->fileBase + load->header->lumps[19].fileofs);
    sideplanes = (DpvsPlane *)ri.Hunk_AllocInternal(planeCount * sizeof(DpvsPlane));
    int edgeCount = R_GetLumpElemCount(load, 20, sizeof(DiskGfxOccluderEdge));
    diskEdges = (const DiskGfxOccluderEdge *)(load->fileBase + load->header->lumps[20].fileofs);
    edges = (GfxOccluderEdge *)ri.Hunk_AllocInternal(edgeCount * sizeof(GfxOccluderEdge));
    rgl.occluders = occluders;
    for (occluderIndex = 0; occluderIndex < occluderCount; ++occluderIndex)
    {
        occluders[occluderIndex].planeCount = diskOccluders[occluderIndex].planeCount;
        int firstPlane = diskOccluders[occluderIndex].firstPlane;
        occluders[occluderIndex].planes = &sideplanes[firstPlane];
        for (planeIndex = 0; planeIndex < occluders[occluderIndex].planeCount; ++planeIndex)
        {
            plane = (const float *)ri.CM_GetPlaneNum(planeIndices[firstPlane + planeIndex]);
            VectorCopy(plane, occluders[occluderIndex].planes[planeIndex].coeffs);
            occluders[occluderIndex].planes[planeIndex].coeffs[3] = -plane[3];
            R_SetDpvsPlaneSides(&occluders[occluderIndex].planes[planeIndex]);
        }
        occluders[occluderIndex].vertices = &rgl.portalVerts[diskOccluders[occluderIndex].firstPortalVertex];
        occluders[occluderIndex].vertexCount = diskOccluders[occluderIndex].portalVertexCount;
        occluders[occluderIndex].edgeCount = diskOccluders[occluderIndex].edgeCount;
        occluders[occluderIndex].edges = &edges[diskOccluders[occluderIndex].firstEdge];
        for (edgeIndex = 0; edgeIndex < occluders[occluderIndex].edgeCount; ++edgeIndex)
        {
            occluders[occluderIndex].edges[edgeIndex].plane[0] = &occluders[occluderIndex].planes[diskEdges[edgeIndex].planeIndex[0]];
            occluders[occluderIndex].edges[edgeIndex].plane[1] = &occluders[occluderIndex].planes[diskEdges[edgeIndex].planeIndex[1]];
            occluders[occluderIndex].edges[edgeIndex].vertex[0] = &occluders[occluderIndex].vertices[diskEdges[edgeIndex].vertexIndex[0]];
            occluders[occluderIndex].edges[edgeIndex].vertex[1] = &occluders[occluderIndex].vertices[diskEdges[edgeIndex].vertexIndex[1]];
        }
        occluders[occluderIndex].viewPlaneCount = 0;
        occluders[occluderIndex].viewPlanes = 0;
    }
}

// Retail 10004670: lump 21 holds short occluder indices.
void R_LoadOccluderIndices(GfxBspLoad *load)
{
    int count = R_GetLumpElemCount(load, 21, 2);
    const short *in = (const short *)(load->fileBase + load->header->lumps[21].fileofs);
    GfxOccluder **out = (GfxOccluder **)ri.Hunk_AllocInternal(count * 4);
    rgl.occluderIndices = out;
    for (int index = 0; index < count; ++index)
        out[index] = &rgl.occluders[LittleShort(in[index])];
}

void R_SetParentAndCell_r(BspNodeA *node, BspNodeA *parent)
{
    node->parent = parent;
    if (node->childCount == -1)
    {
        R_SetParentAndCell_r(node->front, node);
        R_SetParentAndCell_r(node->back, node);
        node->leafIndex = -2;
        if (node->front->leafIndex == node->back->leafIndex)
            node->leafIndex = node->front->leafIndex;
    }
}

// Retail 10004730: nodes (lump 25) then leafs (lump 26), 36 bytes each.
void R_LoadNodesAndLeafs(GfxBspLoad *load)
{
    int nodeCount = R_GetLumpElemCount(load, 25, 36);
    const int *inNode = (const int *)(load->fileBase + load->header->lumps[25].fileofs);
    int leafCount = R_GetLumpElemCount(load, 26, sizeof(DiskLeaf));
    const DiskLeaf *inLeaf = (const DiskLeaf *)(load->fileBase + load->header->lumps[26].fileofs);
    s_world.nodeCount = leafCount + nodeCount;
    int size = s_world.nodeCount * sizeof(BspNodeA);
    BspNodeA *out = (BspNodeA *)ri.Hunk_AllocInternal(size);
    s_world.nodes = (mnode_t *)out;
    for (int index = 0; index < nodeCount; ++index)
    {
        int planeNum = inNode[0];
        out->plane = ri.CM_GetPlaneNum(planeNum);
        out->childCount = -1;
        int child = inNode[1];
        if (child >= 0)
            out->front = &((BspNodeA *)s_world.nodes)[child];
        else
            out->front = &((BspNodeA *)s_world.nodes)[nodeCount - 1 - child];
        child = inNode[2];
        if (child >= 0)
            out->back = &((BspNodeA *)s_world.nodes)[child];
        else
            out->back = &((BspNodeA *)s_world.nodes)[nodeCount - 1 - child];
        inNode += 9;
        ++out;
    }
    for (int index = 0; index < leafCount; ++index)
    {
        out->leafIndex = inLeaf->cellNum;
        out->cluster = inLeaf->cluster;
        ++inLeaf;
        ++out;
    }
    R_SetParentAndCell_r((BspNodeA *)s_world.nodes, 0);
}

const char *R_ParseSunLight(SunLightParseParams *params, const char *text);
void R_InterpretSunLightParseParamsIntoLights(SunLightParseParams *sunParse, GfxLight *sunLight);
void R_LoadSun(const char *name, sunflare_t *sun);
void R_RegisterOutdoorImage(GfxWorld *world);
void Com_StripExtension(const char *in, char *out);

typedef char loadWorldSlotCheck[(offsetof(refimport_t, Cbuf_ExecuteText) - offsetof(refimport_t, Printf) == (GFX_VERSION >= 13 ? 0x118 : 0x114)
    && offsetof(refimport_t, Com_GetBsp) - offsetof(refimport_t, Cbuf_ExecuteText) == 0xc
    && offsetof(refimport_t, Hunk_AllocInternal) - offsetof(refimport_t, Printf) == 0xc) ? 1 : -1];

static void R_LoadStep(const char *what)
{
    ri.Printf(0, "Loading %s...\n", what);
    ri.Cbuf_ExecuteText(0, "updatescreen\n");
}

// Retail 10004890: load every BSP lump into s_world.
GfxWorld *R_LoadWorldInternal(const char *name)
{
    GfxBspLoad load;
    char baseName[64];
    const char *skip;
    const char *p;

    memset(&s_world, 0, sizeof(s_world));
    memset(&rgl, 0, sizeof(rgl));
    load.header = ri.Com_GetBsp(&load.fileSize, &s_world.checksum);
    load.fileBase = (const byte *)load.header;

    s_world.name = (const char *)ri.Hunk_AllocInternal(strlen(name) + 1);
    strcpy((char *)s_world.name, name);
    p = s_world.name;
    skip = p;
    for (; *p; p++)
    {
        if (*p == '/')
            skip = p + 1;
    }
    I_strncpyz(baseName, skip, sizeof(baseName));
    Com_StripExtension(baseName, baseName);
    s_world.baseName = (const char *)ri.Hunk_AllocInternal(strlen(baseName) + 1);
    strcpy((char *)s_world.baseName, baseName);

    R_LoadStep("materials");
    R_LoadMaterials(&load);
    R_LoadStep("sun settings");
    R_LoadSunSettings(&load);
    R_LoadStep("lightmaps");
    R_LoadLightmaps(&load);
    R_LoadStep("lightgrid coefficients");
    {
        const lump_t *lump = &load.header->lumps[3];
        s_world.lightGrid.colorCount = R_GetLumpElemCount(&load, 3, sizeof(GfxLightGridColors));
        int size = lump->filelen;
        s_world.lightGrid.colors = (GfxLightGridColors *)ri.Hunk_AllocInternal(size);
        const byte *in = load.fileBase + lump->fileofs;
        Com_Memcpy(s_world.lightGrid.colors, in, lump->filelen);
    }
    R_LoadStep("lightgrid hash");
    R_LoadLightGridPoints(&load);
    R_LoadStep("surfaces");
    R_LoadSurfaces(&load);
    R_LoadStep("cull groups");
    R_LoadCullGroups(&load);
    R_LoadStep("cull group indices");
    R_LoadCullGroupIndices(&load);
    R_LoadStep("portal vertices");
    R_LoadPortalVerts(&load);
    R_LoadStep("occluders");
    R_LoadOccluders(&load);
    R_LoadStep("occluder indices");
    R_LoadOccluderIndices(&load);
    R_LoadStep("AABB trees");
    R_LoadAabbTrees(&load);
    R_LoadStep("cells");
    R_LoadCells(&load);
    R_LoadStep("portals");
    R_LoadPortals(&load);
    R_LoadStep("nodes and leafs");
    R_LoadNodesAndLeafs(&load);
    R_LoadStep("submodels");
    R_LoadSubmodels(&load);
    R_LoadStep("entities");
    R_LoadEntities(&load);

    memset(&rgl, 0, sizeof(rgl));
    R_LoadSun(name, &s_world.sun);
    R_RegisterOutdoorImage(&s_world);
    return &s_world;
}
// Name and param order unconfirmed; Retail out-of-line copy at 10004d80, inlined into its only caller (this order gives retail regs).
// Name unconfirmed; Retail out-of-line copy at 10004d80, inlined into its only caller.
inline void R_SetSunLightVectors(GfxLight *sunLight, const vec3_t sunColor, const vec3_t ambient, const vec3_t sunDirection)
{
    VectorCopy(sunDirection, sunLight->position);
    sunLight->position[3] = 0.0f;
    VectorCopy(sunColor, sunLight->color);
    VectorCopy(ambient, sunLight->u.dir.ambientColor);
}

void R_InterpretSunLightParseParamsIntoLights(SunLightParseParams *sunParse, GfxLight *sunLight)
{
    vec3_t sunDirection;
    vec3_t ambient;
    vec3_t sunColor;
    float sunScale;
    float scale;

    AngleVectors(sunParse->angles, sunDirection, NULL, NULL);
    if (sunParse->ambientScale != 0.0f && Vec3ScaleToUnitMax(sunParse->ambientColor, sunParse->ambientColor) != 0.0f)
        VectorScale(sunParse->ambientColor, sunParse->ambientScale, ambient);
    else
        VectorClear(ambient);
    sunScale = sunParse->sunLight - sunParse->ambientScale;
    scale = (1.0f - sunParse->diffuseFraction) * sunScale;
    VectorScale(sunParse->sunColor, scale, sunColor);
    if (sunLight)
        R_SetSunLightVectors(sunLight, sunColor, ambient, sunDirection);
}
