#include "gfx.h"
#ifdef GFX_TOOLS
extern "C" short LittleShort(short l);
extern "C" int LittleLong(int l);
extern "C" float LittleFloatRead(int l);
#define LITTLE_FLOAT(x) LittleFloatRead(FloatAsInt(&(x)))
extern "C" void Hunk_ClearTempMemoryHigh();
#else
static inline short LittleShort(short l) { return l; }
static inline int LittleLong(int l) { return l; }
static inline float FloatFromBits(int l) { int bits = l; return FloatIdentity(*(float *)&bits); } // original name unknown
#define LITTLE_FLOAT(x) FloatFromBits(FloatAsInt(&(x)))
#endif
#include "universal/parse_inline.h"
#ifdef GFX_TOOLS
#define R_PARSE_TOKEN(token, data_p) token = Com_Parse(data_p)
#else
#define R_PARSE_TOKEN(token, data_p) { ParseThreadInfo *parse = Com_GetParseThreadInfo(); parseInfo_t *pi = &parse->parseInfo[parse->parseInfoNum]; if (pi->ungetToken) { pi->ungetToken = false; *(data_p) = pi->backup_text; pi->lines = pi->backup_lines; } token = Com_ParseExt(data_p, 1); }
#endif
#include <stdio.h>
#include <stdlib.h>

#define INDEX_BUFFER_ALIGNMENT 32

extern GfxWorld s_world;
extern vidConfig_t vidConfig;
extern const dvar_t *r_showGroundLit;
extern const dvar_t *r_optimizeLightmaps;

const char *Com_SkipPath(const char *pathname);
extern "C" void Com_Memcpy(void *dest, const void *src, int count);
XModel *R_RegisterModel(const char *name);
bool R_ValidateStaticModel(XModel *model);
void R_CreateStaticModel(GfxWorld *world, XModel *model, const float *origin, const float *angles, float scale, GfxStaticModelInstance *instance);
void R_GetStaticModelLightingFromGrid(const GfxWorld *world, GfxStaticModelInstance *instance, float *sunVisibility, vec4_t *colorForDir);
void R_GetStaticModelLightingFromGround(const float *groundLight, float *sunVisibility, vec4_t *colorForDir);
void R_ScaleStaticModelLighting(float directScale, float indirectScale, float *sunVisibility, vec4_t *colorForDir);
void R_CacheStaticModelLighting(const GfxWorld *world, GfxStaticModelInstance *instance, float sunVisibility, vec4_t *colorForDir);
Material *Material_Register(const char *name, int imageTrack);
IDirect3DVertexBuffer9 *R_CreateWorldVertexBuffer(GfxWorldVertex *vertices, int vertexCount);
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);

r_globals_load_t rgl;

#ifdef GFX_TOOLS
inline
#endif
void R_SetDpvsPlaneSides(DpvsPlane *plane)
{
    plane->side[0] = FloatAsInt(&plane->coeffs[0]) > 0 ? 12 : 0;
    plane->side[1] = FloatAsInt(&plane->coeffs[1]) > 0 ? 16 : 4;
    plane->side[2] = FloatAsInt(&plane->coeffs[2]) > 0 ? 20 : 8;
}

#ifndef GFX_TOOLS
static
#endif
__declspec(noinline) int R_GetLumpElemCount(const GfxBspLoad *load, int lumpIndex, int itemSize)
{
    const lump_t *lump;
    int count;
#line 42
    assert( load );
    assert( lumpIndex >= 0 && lumpIndex < ARRAY_COUNT( load->header->lumps ) );
    assert( itemSize > 0 );
    lump = &load->header->lumps[lumpIndex];
    if (lump->filelen + lump->fileofs > load->fileSize)
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: lump extends past end of file in %s", s_world.name);
    if (lump->fileofs < 4)
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: funny lump offset in %s", s_world.name);
    count = lump->filelen / itemSize;
    if (lump->filelen < 0 || count * itemSize != lump->filelen)
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: funny lump size in %s", s_world.name);
    return count;
}
struct DiskBrushModel
{
    float mins[3];
    float maxs[3];
    int firstSurface;
    int surfaceCount;
    int unused[4];
};

TOOLS_STATIC void R_CopyLightmap(const byte *srcImage, int srcWidth, int srcHeight, int bytesPerPixel,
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

#ifndef GFX_TOOLS
static int R_DetermineLightmapCoupling(const GfxBspLoad *load, int (*coupling)[31])
#else
int R_DetermineLightmapCoupling(const GfxBspLoad *load, int (*coupling)[31])
#endif
{
    const DiskTriangleSoup *in;
    int vertCount[31];
    int surfCount, pageCount, lmapCount, materialIndex, surfIndex, lmapIndex, otherIndex;
#line 87
    assert( load );
    assert( coupling );
    const lump_t *lump = &load->header->lumps[7];
    surfCount = R_GetLumpElemCount(load, 7, sizeof(DiskTriangleSoup));
    in = (const DiskTriangleSoup *)(load->fileBase + lump->fileofs);
    pageCount = R_GetLumpElemCount(load, 1, 0x400000);
    lmapCount = 0;
    for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
    {
        lmapIndex = LittleShort(in[surfIndex].lightmapIndex);
        if (lmapIndex != 31 && lmapCount <= lmapIndex)
            lmapCount = lmapIndex + 1;
    }
    if (pageCount && pageCount != lmapCount)
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: funny lump size in %s", s_world.name);
    memset(vertCount, 0, sizeof(vertCount));
    memset(coupling, 0, sizeof(int) * 31 * 31);
    for (materialIndex = 0; materialIndex < load->materialCount; ++materialIndex)
    {
        for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
        {
            if (LittleShort(in[surfIndex].materialIndex) != materialIndex)
                continue;
            lmapIndex = LittleShort(in[surfIndex].lightmapIndex);
            if (lmapIndex != 31)
                vertCount[lmapIndex] += LittleShort(in[surfIndex].vertexCount);
        }
        for (lmapIndex = 0; lmapIndex < lmapCount; ++lmapIndex)
        {
            if (!vertCount[lmapIndex])
                continue;
            for (otherIndex = lmapIndex + 1; otherIndex < lmapCount; ++otherIndex)
            {
                if (!vertCount[otherIndex])
                    continue;
                coupling[lmapIndex][otherIndex] += vertCount[lmapIndex] + vertCount[otherIndex];
                if (coupling[lmapIndex][otherIndex] < 0)
                    coupling[lmapIndex][otherIndex] = 0x7fffffff;
                coupling[otherIndex][lmapIndex] = coupling[lmapIndex][otherIndex];
            }
            vertCount[lmapIndex] = 0;
        }
    }
    return lmapCount;
}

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
#ifndef GFX_TOOLS
    if (r_optimizeLightmaps->current.enabled)
    {
        wideCount = vidConfig.maxTextureSize / 1024;
        highCount = vidConfig.maxTextureSize / 1024;
    }
    else
    {
#endif
    wideCount = 1;
    highCount = 1;
#ifndef GFX_TOOLS
    }
#endif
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

static void R_CombineLightmapsForDx7(int height, int width, const float *sunColor, byte **images) // original name unknown
{
    int pixel = 0;
    if (height > 0)
    {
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
void Image_Generate2D(GfxImage *image, const byte *pixels, int width, int height, D3DFORMAT format);
void Image_Upload2D(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);
void Image_Upload3D(GfxImage *image, D3DFORMAT format, unsigned int mipLevel, const unsigned char *src);

#define R_UPLOAD_LIGHTMAP(image, format, src) Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, src)

#ifndef GFX_TOOLS
#define DEAD_OPS_10(x, a, b) x = x * a + b * a + b * a + b * a + b * a + b;

#define DEAD_OPS_50(x, a, b) \
    DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b) DEAD_OPS_10(x, a, b)
#endif

void R_LoadLightmaps(GfxBspLoad *load)
{
#ifndef GFX_TOOLS
    int row = 0;
    int tileCount = 0;
#else
    int row = 0, tileCount = 0, wide = 0, high = 0;
    r_lightmapGroup_t groupInfo[31];  int reorder[31];
#endif
    vec3_t sunColor;
#ifdef GFX_TOOLS
    int subImgWidth[4];
    int subImgHeight[4];
    int subImgBytes[4];
    byte *images[4];
    int lmapCount, totalImageSize, lmapDataSize, placed, tile, oldIndex, col, lmapSubIndex;
    const byte *lmapData, *src;
    short newLmapIndex;
    float scaleX, scaleY;
#endif
#line 338
    assert( load );
    assert( load->fileBase );
    VectorCopy(s_world.sunLight.color, sunColor);
    load->lmapMergeInfo[31].index = 31;
    Vector2Set(load->lmapMergeInfo[31].shift, 0.0f, 0.0f);
    Vector2Set(load->lmapMergeInfo[31].scale, 1.0f, 1.0f);
#ifndef GFX_TOOLS
    r_lightmapGroup_t groupInfo[31];
    int reorder[32];
    int lmapCount = R_BuildLightmapMergability(load, groupInfo, reorder);
#else
    lmapCount = R_BuildLightmapMergability(load, groupInfo, reorder);
#endif
    if (!lmapCount)
    {
        s_world.lightmapCount = 0;
        return;
    }
#ifndef GFX_TOOLS
    int subImgWidth[4];
    int subImgHeight[4];
    int subImgBytes[4];
    byte *images[4];
#endif
    int wide0 = groupInfo[0].wideCount;
    int high0 = groupInfo[0].highCount;
#ifndef GFX_TOOLS
    int totalImageSize = high0 * wide0 * 0x400000;
#else
    totalImageSize = high0 * wide0 * 0x400000;
#endif
#ifndef GFX_TOOLS
    for (int i = 0; i < 3; ++i)
#else
    for (lmapSubIndex = 0; lmapSubIndex < 3; ++lmapSubIndex)
#endif
    {
#ifndef GFX_TOOLS
        subImgWidth[i] = 512;
#else
        subImgWidth[lmapSubIndex] = 512;
#endif
#ifndef GFX_TOOLS
        subImgHeight[i] = 512;
#else
        subImgHeight[lmapSubIndex] = 512;
#endif
#ifndef GFX_TOOLS
        subImgBytes[i] = 4;
#else
        subImgBytes[lmapSubIndex] = 4;
#endif
    }
    subImgBytes[3] = 1;
    subImgWidth[3] = 1024;
    subImgHeight[3] = 1024;
#ifndef GFX_TOOLS
    images[0] = (byte *)ri.Hunk_AllocateTempMemoryInternal(totalImageSize);
#else
    images[0] = (byte *)RI_Hunk_AllocateTempMemory(totalImageSize);
#endif
    images[1] = images[0] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * wide0;
    images[2] = images[1] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * (wide0 + (wide0 - groupInfo[0].wideCount));
    images[3] = images[2] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * (wide0 + (high0 ^ groupInfo[0].highCount));
#ifndef GFX_TOOLS
    const byte *lmapData = load->fileBase + load->header->lumps[1].fileofs;
#else
    lmapData = load->fileBase + load->header->lumps[1].fileofs;
#endif
#ifndef GFX_TOOLS
    int lmapDataSize = load->header->lumps[1].filelen;
#else
    lmapDataSize = load->header->lumps[1].filelen;
#endif
    if (!lmapDataSize)
        memset(images[0], 0xff, totalImageSize);
#ifndef GFX_TOOLS
    s_world.lightmaps = (GfxLightmapArray *)ri.Hunk_AllocInternal(32 * sizeof(GfxLightmapArray));
#else
    s_world.lightmaps = (GfxLightmapArray *)Hunk_AllocInternal(32 * sizeof(GfxLightmapArray));
#endif
#ifndef GFX_TOOLS
    short newLmapIndex = 0;
#else
    newLmapIndex = 0;
#endif
#ifndef GFX_TOOLS
    for (int placed = 0; placed < lmapCount; ++newLmapIndex)
#else
    for (placed = 0; placed < lmapCount; ++newLmapIndex)
#endif
    {

#line 385
        assert( newLmapIndex == 0 || groupInfo[newLmapIndex].wideCount <= groupInfo[newLmapIndex - 1].wideCount );
        assert( newLmapIndex == 0 || groupInfo[newLmapIndex].highCount <= groupInfo[newLmapIndex - 1].highCount );
#ifndef GFX_TOOLS
        int high = groupInfo[newLmapIndex].highCount;
#else
        high = groupInfo[newLmapIndex].highCount;
#endif
#ifndef GFX_TOOLS
        int wide = groupInfo[newLmapIndex].wideCount;
#else
        wide = groupInfo[newLmapIndex].wideCount;
#endif
        tileCount = high * wide;
#ifndef GFX_TOOLS
        for (int tile = 0; tile < tileCount; ++tile)
#else
        for (tile = 0; tile < tileCount; ++tile)
#endif
        {
#ifndef GFX_TOOLS
            float scaleX = 1.0f / wide;
#else
            scaleX = 1.0f / wide;
#endif
#ifndef GFX_TOOLS
            float scaleY = 1.0f / high;
#else
            scaleY = 1.0f / high;
#endif
#ifndef GFX_TOOLS
            int oldIndex = reorder[placed + tile];
#else
            oldIndex = reorder[placed + tile];
#endif
            row = tile / groupInfo[newLmapIndex].wideCount;
#ifndef GFX_TOOLS
            int col = tile % groupInfo[newLmapIndex].wideCount;
#else
            col = tile % groupInfo[newLmapIndex].wideCount;
#endif
            if (lmapDataSize)
            {
#ifndef GFX_TOOLS
                const byte *src = lmapData + oldIndex * 0x400000;
#else
                src = lmapData + oldIndex * 0x400000;
#endif
#ifndef GFX_TOOLS
                for (int lmapSubIndex = 0; lmapSubIndex < 4; ++lmapSubIndex)
#else
                for (lmapSubIndex = 0; lmapSubIndex < 4; ++lmapSubIndex)
#endif
                {
                    R_CopyLightmap(src, subImgWidth[lmapSubIndex], subImgHeight[lmapSubIndex], subImgBytes[lmapSubIndex], images[lmapSubIndex], col, row, wide);
                    src += subImgWidth[lmapSubIndex] * subImgHeight[lmapSubIndex] * subImgBytes[lmapSubIndex];
                }
            }
            load->lmapMergeInfo[oldIndex].index = newLmapIndex;
            load->lmapMergeInfo[oldIndex].shift[0] = col * scaleX;
            load->lmapMergeInfo[oldIndex].scale[0] = scaleX;
            load->lmapMergeInfo[oldIndex].scale[1] = scaleY;
            load->lmapMergeInfo[oldIndex].shift[1] = row * scaleY;
        }
        if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
        {
            s_world.lightmaps[newLmapIndex][0] = Image_Alloc(va("*lightmap%i", newLmapIndex), 2, 1, 4);

#line 416
            sanity( s_world.lightmaps[newLmapIndex][0] );
            R_CombineLightmapsForDx7(high * 512, wide * 512, sunColor, images);
            Image_Generate2D(s_world.lightmaps[newLmapIndex][0], images[0], wide * 512, high * 512, D3DFMT_A8R8G8B8);
        }
        else
        {
#ifndef GFX_TOOLS
            for (int lmapSubIndex = 0; lmapSubIndex < 4; ++lmapSubIndex)
#else
            for (lmapSubIndex = 0; lmapSubIndex < 4; ++lmapSubIndex)
#endif
            {
                s_world.lightmaps[newLmapIndex][lmapSubIndex] = Image_Alloc(va("*lightmap%i_%i", newLmapIndex, lmapSubIndex), 2, 1, 4);
#ifdef GFX_TOOLS
                D3DFORMAT fmt;

#line 428
                sanity( s_world.lightmaps[newLmapIndex][lmapSubIndex] );
                assertInt( subImgBytes[lmapSubIndex] == 1 || subImgBytes[lmapSubIndex] == 4, subImgBytes[lmapSubIndex] );
                if (subImgBytes[lmapSubIndex] == 4) fmt = D3DFMT_A8R8G8B8; else fmt = D3DFMT_L8;
#endif
#ifndef GFX_TOOLS
                Image_Generate2D(s_world.lightmaps[newLmapIndex][lmapSubIndex], images[lmapSubIndex], subImgWidth[lmapSubIndex] * wide, subImgHeight[lmapSubIndex] * high,
                    subImgBytes[lmapSubIndex] == 4 ? D3DFMT_A8R8G8B8 : D3DFMT_L8);
#else
                Image_Generate2D(s_world.lightmaps[newLmapIndex][lmapSubIndex], images[lmapSubIndex], subImgWidth[lmapSubIndex] * wide, subImgHeight[lmapSubIndex] * high, fmt);
#endif
            }
        }
        placed += tileCount;
    }
#ifndef GFX_TOOLS
    int unused = lmapCount;
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
    DEAD_OPS_50(unused, lmapCount, lmapDataSize)
#endif

    s_world.lightmapCount = newLmapIndex;
#ifndef GFX_TOOLS
    ri.Hunk_FreeTempMemory(images[0]);
#else
    RI_Hunk_FreeTempMemory(images[0]);
#endif
}
#ifndef GFX_TOOLS
#undef DEAD_OPS_10

#undef DEAD_OPS_50
#endif

#ifndef GFX_TOOLS
void R_LoadLightGridColors(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadLightGridColors(GfxBspLoad *load)
#endif
{
#line 449
    assert( load );
    assert( load->fileBase );
    const lump_t *lump = &load->header->lumps[3];
    s_world.lightGrid.colorCount = R_GetLumpElemCount(load, 3, sizeof(GfxLightGridColors));
#ifndef GFX_TOOLS
    s_world.lightGrid.colors = (GfxLightGridColors *)ri.Hunk_AllocInternal(lump->filelen);
#else
    s_world.lightGrid.colors = (GfxLightGridColors *)Hunk_AllocInternal(lump->filelen);
#endif
    const byte *in = load->fileBase + lump->fileofs;
    Com_Memcpy(s_world.lightGrid.colors, in, lump->filelen);
}

#ifndef GFX_TOOLS
void R_LoadLightGridPoints(GfxBspLoad *load) // original name unknown
#else
TOOLS_STATIC void R_LoadLightGridPoints(GfxBspLoad *load)
#endif
{
#ifndef GFX_TOOLS
    const lump_t *lump = &load->header->lumps[2];
#else
    const lump_t *lump;
    const GfxLightGridPoint *in;
    GfxLightGridPoint *out;
    int pointIndex;
#line 466
    assert( load );
    assert( load->fileBase );
    lump = &load->header->lumps[2];
#endif
    s_world.lightGrid.pointCount = R_GetLumpElemCount(load, 2, sizeof(GfxLightGridPoint));
#ifndef GFX_TOOLS
    s_world.lightGrid.points = (GfxLightGridPoint *)ri.Hunk_AllocInternal(lump->filelen);
#else
    s_world.lightGrid.points = (GfxLightGridPoint *)Hunk_AllocInternal(lump->filelen);
#endif
#ifndef GFX_TOOLS
    const GfxLightGridPoint *in = (const GfxLightGridPoint *)(load->fileBase + lump->fileofs);
#else
    in = (const GfxLightGridPoint *)(load->fileBase + lump->fileofs);
#endif
#ifndef GFX_TOOLS
    GfxLightGridPoint *out = s_world.lightGrid.points;
#else
    out = s_world.lightGrid.points;
#endif
#ifndef GFX_TOOLS
    for (int pointIndex = 0; pointIndex < s_world.lightGrid.pointCount; ++pointIndex, ++in, ++out)
#else
    for (pointIndex = 0; pointIndex < s_world.lightGrid.pointCount; ++pointIndex, ++in, ++out)
#endif
    {
        out->xyzHighBits = LittleLong(in->xyzHighBits);
        out->xyzLowBitsAndSunVisible = in->xyzLowBitsAndSunVisible;
        out->needsTrace = in->needsTrace;
        out->colorsIndex = LittleShort(in->colorsIndex);
    }
}

#ifndef GFX_TOOLS
void R_LoadMaterials(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadMaterials(GfxBspLoad *load)
#endif
{
    const lump_t *lump;

#line 489
    assert( load );
    assert( load->fileBase );
    lump = &load->header->lumps[0];
    load->materialCount = R_GetLumpElemCount(load, 0, sizeof(dmaterial_t));
    load->materials = (const dmaterial_t *)(load->fileBase + lump->fileofs);
}

#ifndef GFX_TOOLS
static void R_FinalizeSurfVerts(srfTriangles_t *tris, GfxWorldVertex *verts,
    const DiskGfxVertex *vertsDisk, const r_lightmapMerge_t *m0)
#else
void R_FinalizeSurfVerts(srfTriangles_t *tris, const DiskGfxVertex *vertsDisk,
    const r_lightmapMerge_t *merge, GfxWorldVertex *vertsMem)
#endif
{
#ifndef GFX_TOOLS
    VectorSet(tris->bounds[0], 131072.0f, 131072.0f, 131072.0f);
    VectorSet(tris->bounds[1], -131072.0f, -131072.0f, -131072.0f);
#else
    int index;
    int vertIndex;

#line 503
    assert( tris );
    assert( vertsDisk );
    assert( merge );
    assert( vertsMem );
    ClearBounds(tris->bounds[0], tris->bounds[1]);
#endif
#ifndef GFX_TOOLS
    for (int index = 0; index < tris->indexCount; ++index)
#else
    for (index = 0; index < tris->indexCount; ++index)
#endif
    {
#ifndef GFX_TOOLS
        int vertIndex = ((const unsigned short *)tris->indices)[index] + tris->firstVertex;
#else
        vertIndex = ((const unsigned short *)tris->indices)[index] + tris->firstVertex;
#endif
#ifndef GFX_TOOLS
        GfxWorldVertex *vert = &verts[vertIndex];
        for (int axis = 0; axis < 3; ++axis)
        {
            if (vert->xyz[axis] < tris->bounds[0][axis])
                tris->bounds[0][axis] = vert->xyz[axis];
            if (vert->xyz[axis] > tris->bounds[1][axis])
                tris->bounds[1][axis] = vert->xyz[axis];
#else
        AddPointToBounds(vertsMem[vertIndex].xyz, tris->bounds[0], tris->bounds[1]);
#endif
#ifndef GFX_TOOLS
        }
        vert->lmapCoord[0] = FloatFromBits(*(const int *)&vertsDisk[vertIndex].lmapCoord[0]) * m0->scale[0] + m0->shift[0];
#else
        {
            float u = LITTLE_FLOAT(vertsDisk[vertIndex].lmapCoord[0]); const r_lightmapMerge_t *m0 = *(const r_lightmapMerge_t *const volatile *)&merge;
            vertsMem[vertIndex].lmapCoord[0] = u * m0->scale[0] + m0->shift[0];
#endif
#ifndef GFX_TOOLS
        vert->lmapCoord[1] = FloatFromBits(*(const int *)&vertsDisk[vertIndex].lmapCoord[1]) * m0->scale[1] + m0->shift[1];
#else
            float v = LITTLE_FLOAT(vertsDisk[vertIndex].lmapCoord[1]); const r_lightmapMerge_t *m1 = *(const r_lightmapMerge_t *const volatile *)&merge;
            vertsMem[vertIndex].lmapCoord[1] = v * m1->scale[1] + m1->shift[1];
#endif
        }
    }
#ifdef GFX_TOOLS
}
#endif

#ifndef GFX_TOOLS
static unsigned short R_GetSurfaceSortGroup(const Material *material, const GfxSurface *surfs, // original name unknown
    int surfCount, const srfTriangles_t *tris)
#else
static unsigned short R_GetSurfaceSortGroup(const GfxSurface *surfs, int surfCount,
    const Material *material, const srfTriangles_t *tris)
#endif
{
    unsigned short sortGroup;
    int surfIndex;
    const GfxSurface *surf;
    sortGroup = 0;
    for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
    {
        surf = &surfs[surfIndex];
        if (surf->material != material)
            continue;
#line 533
        assertInt( *surf->data == SF_TRIANGLES, *surf->data );
        if (surf->tris->firstVertex == tris->firstVertex && surf->tris->vertexCount == tris->vertexCount)
            return surf->sortGroup;
        if (sortGroup <= surf->sortGroup)
            sortGroup = surf->sortGroup + 1;
    }
    if (sortGroup >= 0x800)
        Com_Error(ERR_DROP, "Material %s has more than %i sort groups\n", material->info.name, 0x800);
    return sortGroup;
}
extern "C" void ExpandBounds(const vec3_t addedmins, const vec3_t addedmaxs, vec3_t mins, vec3_t maxs);

struct R_Vec3Bits { float v[3]; };

static void R_CalculateWorldBounds(float *mins, float *maxs)
{
    bool seeded;
    int surfIndex;
    const srfTriangles_t *tris;
    assert( *s_world.surfaces->data == SF_TRIANGLES );
    VectorClear(mins);
    VectorClear(maxs);
    seeded = false;
    for (surfIndex = 0; surfIndex < s_world.surfaceCount; ++surfIndex)
    {
        tris = s_world.surfaces[surfIndex].tris;
        if (!seeded)
        {
            *(R_Vec3Bits *)mins = *(const R_Vec3Bits *)tris->bounds[0];
            *(R_Vec3Bits *)maxs = *(const R_Vec3Bits *)tris->bounds[1];
            seeded = true;
        }
#ifndef GFX_TOOLS
        ExpandBounds(tris->bounds[0], tris->bounds[1], mins, maxs);
#else
        if (mins[0] > tris->bounds[0][0])
            mins[0] = tris->bounds[0][0];
        if (maxs[0] < tris->bounds[1][0])
            maxs[0] = tris->bounds[1][0];
        if (mins[1] > tris->bounds[0][1])
            mins[1] = tris->bounds[0][1];
        if (maxs[1] < tris->bounds[1][1])
            maxs[1] = tris->bounds[1][1];
        if (mins[2] > tris->bounds[0][2])
            mins[2] = tris->bounds[0][2];
        if (maxs[2] < tris->bounds[1][2])
            maxs[2] = tris->bounds[1][2];
#endif
    }
}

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

void R_LoadSurfaces(GfxBspLoad *load)
{
#ifdef GFX_TOOLS
    const DiskTriangleSoup *in;
    const DiskGfxVertex *vertsDisk;
    GfxWorldVertex *vertsMem;
    const lump_t *lump;
    const byte *indexBase;
    byte *triIndices;
    srfTriangles_t *tris;
    const Material *skyMaterial;
    Material *material;
#endif
#ifndef GFX_TOOLS
    int surfCount = R_GetLumpElemCount(load, 7, sizeof(DiskTriangleSoup));
#else
    int surfCount, vertCount, index, indexBytes, lmapIndex;
#line 665
    assert( load );
    surfCount = R_GetLumpElemCount(load, 7, sizeof(DiskTriangleSoup));
#endif
#ifndef GFX_TOOLS
    const DiskTriangleSoup *in = (const DiskTriangleSoup *)(load->fileBase + load->header->lumps[7].fileofs);
#else
    in = (const DiskTriangleSoup *)(load->fileBase + load->header->lumps[7].fileofs);
#endif
    if (!surfCount)
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: no surfaces in %s", s_world.name);
#ifndef GFX_TOOLS
    int vertCount = R_GetLumpElemCount(load, 8, sizeof(DiskGfxVertex));
#else
    vertCount = R_GetLumpElemCount(load, 8, sizeof(DiskGfxVertex));
#endif
    if (!vertCount)
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: no vertices in %s", s_world.name);
#ifndef GFX_TOOLS
    const DiskGfxVertex *vertsDisk = (const DiskGfxVertex *)(load->fileBase + load->header->lumps[8].fileofs);
#else
    vertsDisk = (const DiskGfxVertex *)(load->fileBase + load->header->lumps[8].fileofs);
#endif
    s_world.vertexCount = vertCount;
#ifndef GFX_TOOLS
    GfxWorldVertex *vertsMem = (GfxWorldVertex *)ri.Hunk_AllocInternal(vertCount * sizeof(GfxWorldVertex));
#else
    vertsMem = (GfxWorldVertex *)Hunk_AllocInternal(vertCount * sizeof(GfxWorldVertex));
#endif
    s_world.vd.vertices = vertsMem;
#ifndef GFX_TOOLS
    for (int index = 0; index < vertCount; ++index)
#else
    for (index = 0; index < vertCount; ++index)
#endif
    {
        vertsMem[index].xyz[0] = LITTLE_FLOAT(vertsDisk[index].xyz[0]);
        vertsMem[index].xyz[1] = LITTLE_FLOAT(vertsDisk[index].xyz[1]);
        vertsMem[index].xyz[2] = LITTLE_FLOAT(vertsDisk[index].xyz[2]);
        Byte4Copy(vertsDisk[index].color, vertsMem[index].color.array);
        vertsMem[index].texCoord[0] = LITTLE_FLOAT(vertsDisk[index].texCoord[0]);
        vertsMem[index].texCoord[1] = LITTLE_FLOAT(vertsDisk[index].texCoord[1]);
        vertsMem[index].lmapCoord[0] = LITTLE_FLOAT(vertsDisk[index].lmapCoord[0]);
        vertsMem[index].lmapCoord[1] = LITTLE_FLOAT(vertsDisk[index].lmapCoord[1]);
        VectorCopy(vertsDisk[index].tangent, vertsMem[index].tangent);
        VectorCopy(vertsDisk[index].binormal, vertsMem[index].binormal);
        VectorCopy(vertsDisk[index].normal, vertsMem[index].normal);
    }
#ifndef GFX_TOOLS
    const lump_t *lump = &load->header->lumps[9];
#else
    lump = &load->header->lumps[9];
#endif
#ifndef GFX_TOOLS
    if (LittleLong(lump->filelen) + LittleLong(lump->fileofs) > load->fileSize)
#else
    if (lump->filelen + lump->fileofs > load->fileSize)
#endif
#ifndef GFX_TOOLS
        R_Error(ERR_DROP, "LoadMap: lump extends past end of file in %s", s_world.name);
#else
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: lump extends past end of file in %s", s_world.name);
#endif
    if (lump->fileofs < 4)
#ifndef GFX_TOOLS
        R_Error(ERR_DROP, "LoadMap: funny lump offset in %s", s_world.name);
#else
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: funny lump offset in %s", s_world.name);
#endif
#ifndef GFX_TOOLS
    int indexLen = lump->filelen;
    if (indexLen < 0 || indexLen / 2 * 2 != indexLen)
#else
    if (lump->filelen < 0 || lump->filelen / 2 * 2 != lump->filelen)
#endif
#ifndef GFX_TOOLS
        R_Error(ERR_DROP, "LoadMap: funny lump size in %s", s_world.name);
#else
        R_Error(ERR_DROP, NO_TRANSLATE "LoadMap: funny lump size in %s", s_world.name);
#endif
#ifndef GFX_TOOLS
    const dheader_t *header = *(const dheader_t *const volatile *)&load->header;
    const byte *indexBase = load->fileBase + header->lumps[9].fileofs;
#else
    indexBase = load->fileBase + load->header->lumps[9].fileofs;
#endif
    s_world.surfaceCount = surfCount;
#ifndef GFX_TOOLS
    s_world.surfaces = (GfxSurface *)ri.Hunk_AllocInternal(surfCount * sizeof(GfxSurface));
#else
    s_world.surfaces = (GfxSurface *)Hunk_AllocInternal(surfCount * sizeof(GfxSurface));
#endif
#ifndef GFX_TOOLS
    int indexBytes = 0;
#else
    indexBytes = 0;
#endif
    for (index = 0; index < surfCount; ++index)
        indexBytes = (indexBytes + LittleShort(in[index].indexCount) * 2 + INDEX_BUFFER_ALIGNMENT - 1) & ~(INDEX_BUFFER_ALIGNMENT - 1);
#ifndef GFX_TOOLS
    byte *triIndices = (byte *)ri.Hunk_AllocInternal(indexBytes);
#else
    triIndices = (byte *)Hunk_AllocInternal(indexBytes);
#endif
#ifndef GFX_TOOLS
    srfTriangles_t *tris = (srfTriangles_t *)ri.Hunk_AllocInternal(surfCount * sizeof(srfTriangles_t));
#else
    tris = (srfTriangles_t *)Hunk_AllocInternal(surfCount * sizeof(srfTriangles_t));
#endif
#ifndef GFX_TOOLS
    const Material *skyMaterial = 0;
    GfxSurface *&surfaces = s_world.surfaces;
#else
    skyMaterial = NULL;
#endif
    s_world.skySurfCount = 0;
    for (index = 0; index < surfCount; ++index, ++tris)
    {
        tris->firstVertex = LittleLong(in[index].firstVertex);
        tris->vertexCount = LittleShort(in[index].vertexCount);
        tris->surfaceType = SF_TRIANGLES;
        tris->indexCount = LittleShort(in[index].indexCount);
        tris->indices = (int (*)[4])triIndices;
        Com_Memcpy(triIndices, indexBase + LittleLong(in[index].firstIndex) * 2, tris->indexCount * 2);
#ifndef GFX_TOOLS
        int lmapIndex = LittleShort(in[index].lightmapIndex);
#else
        lmapIndex = LittleShort(in[index].lightmapIndex);
#endif

#line 773
        assertInt( (lmapIndex >= 0 && lmapIndex < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1)))) || lmapIndex == 31, lmapIndex );
        assertInt( (load->lmapMergeInfo[lmapIndex].index >= 0 && load->lmapMergeInfo[lmapIndex].index < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1)))) || load->lmapMergeInfo[lmapIndex].index == 31, load->lmapMergeInfo[lmapIndex].index );
#ifndef GFX_TOOLS
        const r_lightmapMerge_t *merge = &load->lmapMergeInfo[lmapIndex];
        R_FinalizeSurfVerts(tris, vertsMem, vertsDisk, merge);
#else
        R_FinalizeSurfVerts(tris, vertsDisk, &load->lmapMergeInfo[lmapIndex], vertsMem);
#endif
#ifndef GFX_TOOLS
        const char *name = load->materials[(short)in[index].materialIndex].material;
#else
        int materialIndex = LittleShort(in[index].materialIndex);
#endif
#ifndef GFX_TOOLS
        Material *material = Material_Register(name, 9);
#else
        material = Material_Register(load->materials[materialIndex].material, 9);
#endif
#ifndef GFX_TOOLS
        surfaces[index].material = material;
#else
        s_world.surfaces[index].material = material;
#endif
#ifndef GFX_TOOLS
        surfaces[index].sortGroup = R_GetSurfaceSortGroup(surfaces[index].material, surfaces, index, tris);
#else
        s_world.surfaces[index].sortGroup = R_GetSurfaceSortGroup(s_world.surfaces, index, s_world.surfaces[index].material, tris);
#endif
        s_world.surfaces[index].tris = tris;
        s_world.surfaces[index].lightmapIndex = load->lmapMergeInfo[lmapIndex].index;
        indexBytes = (tris->indexCount * 2 + INDEX_BUFFER_ALIGNMENT - 1) & ~(INDEX_BUFFER_ALIGNMENT - 1);

#line 791
        assert( !(reinterpret_cast< int >( triIndices ) & (INDEX_BUFFER_ALIGNMENT - 1)) );
        triIndices += indexBytes;
        if (material->info.gameFlags & 8)
        {
            if (skyMaterial && skyMaterial != material)
                Com_Error(ERR_DROP, "map has at least two different skies: %s and %s\nOnly one sky per map is supported\n", material->info.name, skyMaterial->info.name);
            skyMaterial = material;
            ++s_world.skySurfCount;
        }
    }
    if (!s_world.skySurfCount)
    {


#line 806
        assert( skyMaterial == NULL );
        s_world.skyImage = 0;
        s_world.skyStartSurfs = 0;
    }
    else
    {
        assert( skyMaterial != NULL );
        R_SetSkyImage(skyMaterial);
#ifndef GFX_TOOLS
        int skySize = s_world.skySurfCount * sizeof(int);
#endif
#ifndef GFX_TOOLS
        s_world.skyStartSurfs = (int *)ri.Hunk_AllocInternal(skySize);
#else
        s_world.skyStartSurfs = (int *)Hunk_AllocInternal(s_world.skySurfCount * sizeof(int));
#endif
        s_world.skySurfCount = 0;
#ifndef GFX_TOOLS
        for (int index = 0; index < surfCount; ++index)
#else
        for (index = 0; index < surfCount; ++index)
#endif
        {
            if (s_world.surfaces[index].material == skyMaterial)
#ifdef GFX_TOOLS
            {
#endif
#ifndef GFX_TOOLS
                s_world.skyStartSurfs[s_world.skySurfCount++] = index;
#else
                s_world.skyStartSurfs[s_world.skySurfCount] = index;
#endif
#ifdef GFX_TOOLS
                ++s_world.skySurfCount;
            }
#endif
        }
    }
    R_CalculateWorldBounds(s_world.mins, s_world.maxs);
    s_world.vd.worldVb = R_CreateWorldVertexBuffer(s_world.vd.vertices, s_world.vertexCount);
}

TOOLS_STATIC void R_LoadSubmodels(GfxBspLoad *load)
{
#ifdef GFX_TOOLS
    const DiskBrushModel *in;
    GfxBrushModel *out;
#endif
    int count, modelIndex, axis;

    count = R_GetLumpElemCount(load, 35, sizeof(DiskBrushModel));
#ifndef GFX_TOOLS
    const DiskBrushModel *in = (const DiskBrushModel *)(load->fileBase + load->header->lumps[35].fileofs);
#else
    in = (const DiskBrushModel *)(load->fileBase + load->header->lumps[35].fileofs);
#endif
#ifndef GFX_TOOLS
    GfxBrushModel *out = (GfxBrushModel *)ri.Hunk_AllocInternal(count * sizeof(GfxBrushModel));
#else
    out = (GfxBrushModel *)Hunk_AllocInternal(count * sizeof(GfxBrushModel));
#endif
    s_world.models = out;
    s_world.modelCount = count;
    for (modelIndex = 0; modelIndex < count; ++modelIndex, ++in, ++out)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            out->bounds[0][axis] = LITTLE_FLOAT(in->mins[axis]);
            out->bounds[1][axis] = LITTLE_FLOAT(in->maxs[axis]);
        }
        out->surfaceCount = LittleLong(in->surfaceCount);
        out->startSurfIndex = out->surfaceCount ? LittleLong(in->firstSurface) : -1;
    }
}

TOOLS_STATIC const char *R_ValueForKey(const char *key, const char *(*vars)[2], int count)
{
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
            return vars[index][1];
    return 0;
}

#ifdef GFX_TOOLS
static float
#else
double
#endif
R_FloatForKey(const char *key, float defaultValue,
    const char *(*vars)[2], int count)
{
    const char *value = R_ValueForKey(key, vars, count);
    if (!value)
        return defaultValue;
    return atof(value);
}

#ifndef GFX_TOOLS
Bool R_VectorForKey(const char *key, const char *defaultString,
#else
TOOLS_STATIC Bool R_VectorForKey(const char *key, const char *defaultString,
#endif
    const char *(*vars)[2], int count, float *out)
{
#ifndef GFX_TOOLS
    const char *value = 0;
#else
    const char *value;
#endif
    Bool found;

#line 903
    assert( defaultString );
    found = 1;
#ifndef GFX_TOOLS
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
        {
#endif
#ifndef GFX_TOOLS
            value = vars[index][1];
#else
    value = R_ValueForKey(key, vars, count);
#endif
#ifndef GFX_TOOLS
            break;
        }
#endif
    if (!value)
    {
        found = 0;
        value = defaultString;
    }
    VectorClear(out);
    sscanf(value, "%f %f %f", &out[0], &out[1], &out[2]);
    return found;
}

#ifndef GFX_TOOLS
Bool R_Vec4ForKeyHex(const char *key, const char *defaultString, // original name unknown
#else
TOOLS_STATIC Bool R_Vec4ForKeyHex(const char *key, const char *defaultString,
#endif
    const char *(*vars)[2], int count, float *out)
{
#ifndef GFX_TOOLS
    const char *value = 0;
#else
    const char *value;
#endif
#ifndef GFX_TOOLS
    Bool found = 1;
#else
    Bool found;
#endif
#ifndef GFX_TOOLS
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
        {
            value = vars[index][1];
            break;
        }
    if (!value)
    {
        value = defaultString;
        found = 0;
    }
#endif
    unsigned int components[4];
#ifdef GFX_TOOLS
    int index;

#line 927
    assert( defaultString );
    found = 1;
    value = R_ValueForKey(key, vars, count);
    if (!value)
    {
        found = 0;
        value = defaultString;
    }
#endif
    if (sscanf(value, "%02x%02x%02x%02x", &components[0], &components[1], &components[2], &components[3]) != 4)
        R_Error(ERR_DROP, NO_TRANSLATE "R_Vec4ForKeyHex: invalid value\n");
    for (index = 0; index != 4; ++index)
        out[index] = components[index] * (1.0f / 255.0f);
    return found;
}

#ifdef GFX_TOOLS
static bool
#else
Bool
#endif
R_IsMissingOrBadModel(const XModel *model) // original name unknown
{
    if (!model)
        return true;
#ifndef GFX_TOOLS
    return ri.XModelBad(model) != 0;
#else
    if (XModelBad(model))
        return true;
    return false;
#endif
}

TOOLS_STATIC Bool R_IsValidStaticModel(const char *(*spawnVars)[2], int spawnVarCount,
    XModel **outModel, float *outOrigin)
{
    vec3_t origin;
    if (!R_VectorForKey("origin", "0 0 0", spawnVars, spawnVarCount, origin))
        R_Error(ERR_DROP, NO_TRANSLATE "R_LoadMiscModel: no origin specified\n");
    const char *name;
    for (int index = 1; index < spawnVarCount; ++index)
        if (!stricmp(spawnVars[index][0], "model"))
        {
            name = spawnVars[index][1];
            goto foundModel;
        }
    name = 0;
foundModel:
    if (!name)
        R_Error(ERR_DROP, NO_TRANSLATE "R_LoadMiscModel: no model specified in misc_model at (%.0f %.0f %.0f)\n",
            origin[0], origin[1], origin[2]);
    if (!strnicmp(name, "xmodel/shadow_", 14))
        return 0;
    XModel *model = R_RegisterModel(name);
#ifndef GFX_TOOLS
    if (!model || ri.XModelBad(model) || !R_ValidateStaticModel(model))
#else
    if (R_IsMissingOrBadModel(model) || !R_ValidateStaticModel(model))
#endif
    {
        Com_Printf("^1bad static model '%s' at (%.0f %.0f %.0f)\n",
            name, origin[0], origin[1], origin[2]);
        model = R_RegisterModel("xmodel/default_static_model");
    }
#ifndef GFX_TOOLS
    if (!model)
        return 0;
    if (ri.XModelBad(model))
#else
    if (R_IsMissingOrBadModel(model))
#endif
        return 0;
    if (outModel)
        *outModel = model;
    if (outOrigin)
        VectorCopy(origin, outOrigin);
    return 1;
}

TOOLS_STATIC void R_GetDebugGroundLightColor(float *ground, bool hasGroundLight, Bool foundGround) // original name unknown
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

#ifndef GFX_TOOLS
void R_LoadMiscModel(const char *(*vars)[2], int count)
#else
TOOLS_STATIC void R_LoadMiscModel(const char *(*vars)[2], int count)
#endif
{
    XModel *model;
    vec3_t origin;
#ifdef GFX_TOOLS
    vec3_t angles;
    vec3_t scale;
    vec4_t ground;
    vec4_t colors[6];
    GfxStaticModelInstance *instance;
    float yaw, sunVisibility, direct, indirect;
    bool hasGroundLight;
    Bool foundGround;
#endif

    if (!R_IsValidStaticModel(vars, count, &model, origin))
        return;
#ifndef GFX_TOOLS
    GfxStaticModelInstance *instance = &s_world.smodelInsts[s_world.smodelCount++];
#else
    instance = &s_world.smodelInsts[s_world.smodelCount++];
#endif
#ifndef GFX_TOOLS
    vec3_t angles;
    float yaw = (float)R_FloatForKey("angle", 0.0f, vars, count);
#else
    yaw = (float)R_FloatForKey("angle", 0.0f, vars, count);
#endif
    if (yaw != 0.0f)
    {
        VectorSet(angles, 0.0f, yaw, 0.0f);
    }
    else
        R_VectorForKey("angles", "0 0 0", vars, count, angles);
#ifndef GFX_TOOLS
    vec3_t scale;
#endif
    if (!R_VectorForKey("modelscale_vec", "1 1 1", vars, count, scale))
        scale[2] = scale[1] = scale[0] = (float)R_FloatForKey("modelscale", 1.0f, vars, count);
    R_CreateStaticModel(&s_world, model, origin, angles, scale[2], instance);
#ifndef GFX_TOOLS
    bool hasGroundLight = (ri.XModelGetFlags(model) & 1) != 0;
#else
    hasGroundLight = (XModelGetFlags(model) & 1) != 0;
#endif
#ifndef GFX_TOOLS
    vec4_t ground;
    Bool foundGround = R_Vec4ForKeyHex("gndLt", "FF000000", vars, count, ground);
    float sunVisibility;
    vec4_t colors[6];
#else
    foundGround = R_Vec4ForKeyHex("gndLt", "FF000000", vars, count, ground);
#endif
    if (r_showGroundLit->current.enabled)
    {
        R_GetDebugGroundLightColor(ground, hasGroundLight, foundGround);
        R_GetStaticModelLightingFromGround(ground, &sunVisibility, colors);
#ifdef GFX_TOOLS
        R_CacheStaticModelLighting(&s_world, instance, sunVisibility, colors);
        return;
#endif
    }
#ifndef GFX_TOOLS
    else
    {
#endif
    if (hasGroundLight && foundGround)
        R_GetStaticModelLightingFromGround(ground, &sunVisibility, colors);
    else
        R_GetStaticModelLightingFromGrid(&s_world, instance, &sunVisibility, colors);
#ifndef GFX_TOOLS
        float direct = (float)R_FloatForKey("directLightScale", 1.0f, vars, count);
#else
    direct = (float)R_FloatForKey("directLightScale", 1.0f, vars, count);
#endif
    if (direct < 0.0f)
        R_Error(ERR_DROP, NO_TRANSLATE "'directLightScale' may not be negative.");
#ifndef GFX_TOOLS
        float indirect = (float)R_FloatForKey("indirectLightScale", 1.0f, vars, count);
#else
    indirect = (float)R_FloatForKey("indirectLightScale", 1.0f, vars, count);
#endif
    if (indirect < 0.0f)
        R_Error(ERR_DROP, NO_TRANSLATE "'indirectLightScale' may not be negative.");
    R_ScaleStaticModelLighting(direct, indirect, &sunVisibility, colors);
#ifndef GFX_TOOLS
    }
#endif
    R_CacheStaticModelLighting(&s_world, instance, sunVisibility, colors);
}

const char *R_ParseSunLight(SunLightParseParams *params, const char *text)
{
    const char *token;
    char key[2048];
    char value[2048];

#line 1093
    assert( params );
    for (;;)
    {
        token = Com_Parse(&text);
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
        token = Com_Parse(&text);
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

TOOLS_STATIC void R_LoadSunSettings(GfxBspLoad *load)
{
    R_ParseSunLight(&s_world.sunParse, (const char *)(load->fileBase + load->header->lumps[37].fileofs));
    R_InterpretSunLightParseParamsIntoLights(&s_world.sunParse, &s_world.sunLight);
}
TOOLS_STATIC void R_SetParentAndCell_r(mnode_t *node, mnode_t *parent);

GfxWorld s_world;

void R_AllocStaticModels(GfxAabbTree *tree);
void R_SortGfxAabbTree(GfxWorld *world, GfxAabbTree *tree);

TOOLS_STATIC void R_BuildCellAabbTrees() // original name unknown
{
    int cellIndex;

    for (cellIndex = 0; cellIndex < s_world.cellCount; cellIndex++)
        R_AllocStaticModels(s_world.cells[cellIndex].aabbTree);
    for (cellIndex = 0; cellIndex < s_world.cellCount; cellIndex++)
        R_SortGfxAabbTree(&s_world, s_world.cells[cellIndex].aabbTree);
}
void R_PrepareStaticModelLightingCache(GfxWorld *world, int count);
void R_FinishStaticModelLightingCache(GfxWorld *world);

#ifdef GFX_TOOLS
#define R_RESET_USED() used = 0
#else
#define R_RESET_USED() int used = 0
#endif
#define R_PARSE_SPAWN_VARS(textp, characters, vars, count) { \
    (vars)[0][0] = ""; \
    (count) = 1; \
    R_RESET_USED(); \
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
                R_Error(ERR_DROP, NO_TRANSLATE "R_LoadEntities: MAX_SPAWN_VARS (%i) reached\n", 64); \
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
        R_Error(ERR_DROP, NO_TRANSLATE "R_LoadEntities: entity without a classname\n"); \
}

#ifndef GFX_TOOLS
void R_LoadEntities(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadEntities(GfxBspLoad *load)
#endif
{
#ifndef GFX_TOOLS
    const char *start = (const char *)load->fileBase + load->header->lumps[37].fileofs;
#else
    const char *start, *text, *token;
    char *characters;
    const char *vars[64][2];
    int slot, count, used, smodelCount;
    start = (const char *)load->fileBase + load->header->lumps[37].fileofs;
#endif
#ifndef GFX_TOOLS
    char *characters = (char *)ri.Hunk_AllocateTempMemoryInternal(load->header->lumps[37].filelen);
#else
    Hunk_ClearTempMemoryHigh();
    characters = (char *)RI_Hunk_AllocateTempMemory(load->header->lumps[37].filelen);
#endif
#ifndef GFX_TOOLS
    const char *vars[64][2];
    int slot;
    int count;
    int modelCount = 0;
#else
    smodelCount = 0;
#endif
#ifndef GFX_TOOLS
    const char *text = start;
#else
    text = start;
#endif
    for (;;)
    {
#ifndef GFX_TOOLS
        const char *token;
#endif
        R_PARSE_TOKEN(token, &text);
        if (!text || token[0] != '{')
            break;
        R_PARSE_SPAWN_VARS(&text, characters, vars, count);
        if (!stricmp(vars[0][1], "misc_model") && R_IsValidStaticModel(vars, count, 0, 0))
#ifndef GFX_TOOLS
            ++modelCount;
#else
            ++smodelCount;
#endif
    }
#ifndef GFX_TOOLS
    s_world.smodelInsts = (GfxStaticModelInstance *)ri.Hunk_AllocInternal(modelCount * sizeof(GfxStaticModelInstance));
#else
    s_world.smodelInsts = (GfxStaticModelInstance *)Hunk_AllocInternal(smodelCount * sizeof(GfxStaticModelInstance));
#endif
    s_world.smodelCount = 0;
#ifndef GFX_TOOLS
    R_PrepareStaticModelLightingCache(&s_world, modelCount);
#else
    R_PrepareStaticModelLightingCache(&s_world, smodelCount);
#endif
    text = start;
    assert( s_world.cells );
    for (;;)
    {
#ifndef GFX_TOOLS
        const char *token;
#endif
        R_PARSE_TOKEN(token, &text);
        if (token[0] != '{')
            break;
        R_PARSE_SPAWN_VARS(&text, characters, vars, count);
        if (!stricmp(vars[0][1], "misc_model"))
            R_LoadMiscModel(vars, count);
    }

#line 1344
    assert( s_world.smodelCount == smodelCount );
    R_FinishStaticModelLightingCache(&s_world);
    R_BuildCellAabbTrees();
#ifndef GFX_TOOLS
    ri.Hunk_ClearTempMemory();
#else
    Hunk_ClearTempMemory();
#endif
}

#ifndef GFX_TOOLS
static int R_FinishLoadingAabbTrees_r(GfxAabbTree *tree, int totalTreesUsed)
#else
int R_FinishLoadingAabbTrees_r(GfxAabbTree *tree, int totalTreesUsed)
#endif
{
#ifndef GFX_TOOLS
    tree->mins[0] = 131072.0f;
    tree->mins[1] = 131072.0f;
    tree->mins[2] = 131072.0f;
    tree->maxs[0] = -131072.0f;
    tree->maxs[1] = -131072.0f;
    tree->maxs[2] = -131072.0f;
#else
    const GfxSurface *surf;
    int surfIndex;
    int childIndex;

    childIndex = totalTreesUsed;
#line 1361
    assert( tree );
    assert( rgl.aabbTrees );
    ClearBounds(tree->mins, tree->maxs);
#endif
    if (!tree->childCount)
    {
#ifndef GFX_TOOLS
        const GfxSurface *surf = &s_world.surfaces[tree->startSurfIndex];
#else
        surf = &s_world.surfaces[tree->startSurfIndex];
#endif
#ifndef GFX_TOOLS
        for (int surfIndex = 0; surfIndex < tree->surfaceCount; ++surfIndex, ++surf)
#else
        for (surfIndex = 0; surfIndex < tree->surfaceCount; ++surfIndex, ++surf)
#endif
#ifndef GFX_TOOLS
        {
            const srfTriangles_t *tris = surf->tris;
            for (int axis = 0; axis < 3; ++axis)
            {
                if (tree->mins[axis] > tris->bounds[0][axis])
                    tree->mins[axis] = tris->bounds[0][axis];
                if (tree->maxs[axis] < tris->bounds[1][axis])
                    tree->maxs[axis] = tris->bounds[1][axis];
#else
            ExpandBounds(surf->tris->bounds[0], surf->tris->bounds[1], tree->mins, tree->maxs);
#endif
#ifndef GFX_TOOLS
            }
        }
#endif
        return totalTreesUsed;
    }
    tree->children = &rgl.aabbTrees[totalTreesUsed];

#line 1376
    assert( tree->children[0].startSurfIndex == tree->startSurfIndex );
    totalTreesUsed += tree->childCount;
#ifndef GFX_TOOLS
    for (int childIndex = 0; childIndex < tree->childCount; ++childIndex)
#else
    for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
#endif
    {
        totalTreesUsed = R_FinishLoadingAabbTrees_r(&tree->children[childIndex], totalTreesUsed);
        ExpandBounds(tree->children[childIndex].mins, tree->children[childIndex].maxs, tree->mins, tree->maxs);
    }
    return totalTreesUsed;
}

#ifndef GFX_TOOLS
void R_LoadAabbTrees(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadAabbTrees(GfxBspLoad *load)
#endif
{
#ifdef GFX_TOOLS
    const DiskGfxAabbTree *in;
    GfxAabbTree *out;
#endif
    int count, index, surfaceCount;

#line 1397
    assert( load );
    count = R_GetLumpElemCount(load, 22, sizeof(DiskGfxAabbTree));
#ifndef GFX_TOOLS
    const DiskGfxAabbTree *in = (const DiskGfxAabbTree *)(load->fileBase + load->header->lumps[22].fileofs);
#else
    in = (const DiskGfxAabbTree *)(load->fileBase + load->header->lumps[22].fileofs);
#endif
#ifndef GFX_TOOLS
    GfxAabbTree *out = (GfxAabbTree *)ri.Hunk_AllocInternal(count * sizeof(GfxAabbTree));
#else
    out = (GfxAabbTree *)Hunk_AllocInternal(count * sizeof(GfxAabbTree));
#endif
    rgl.aabbTrees = out;
    rgl.aabbTreeCount = count;
    for (index = 0; index < count; ++index)
    {
        surfaceCount = LittleLong(in[index].surfaceCount);
        out[index].startSurfIndex = surfaceCount ? LittleLong(in[index].firstSurface) : -1;
        out[index].surfaceCount = surfaceCount;
        out[index].childCount = LittleLong(in[index].childCount);
    }
    for (index = 0; index < count; )
        index = R_FinishLoadingAabbTrees_r(&rgl.aabbTrees[index], index + 1);
}

#ifndef GFX_TOOLS
void R_LoadCells(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadCells(GfxBspLoad *load)
#endif
{
#ifdef GFX_TOOLS
    const DiskGfxCell *in;
    GfxCell *out;
#endif
    int count, cellIndex, elemCount;

#line 1428
    assert( load );
    count = R_GetLumpElemCount(load, 23, sizeof(DiskGfxCell));
#ifndef GFX_TOOLS
    const DiskGfxCell *in = (const DiskGfxCell *)(load->fileBase + load->header->lumps[23].fileofs);
#else
    in = (const DiskGfxCell *)(load->fileBase + load->header->lumps[23].fileofs);
#endif
#ifndef GFX_TOOLS
    GfxCell *out = (GfxCell *)ri.Hunk_AllocInternal(count * sizeof(GfxCell));
#else
    out = (GfxCell *)Hunk_AllocInternal(count * sizeof(GfxCell));
#endif
    s_world.cells = out;
    s_world.cellCount = count;
    for (cellIndex = 0; cellIndex < count; ++cellIndex)
    {
        out[cellIndex].mins[0] = LITTLE_FLOAT(in[cellIndex].mins[0]);
        out[cellIndex].mins[1] = LITTLE_FLOAT(in[cellIndex].mins[1]);
        out[cellIndex].mins[2] = LITTLE_FLOAT(in[cellIndex].mins[2]);
        out[cellIndex].maxs[0] = LITTLE_FLOAT(in[cellIndex].maxs[0]);
        out[cellIndex].maxs[1] = LITTLE_FLOAT(in[cellIndex].maxs[1]);
        out[cellIndex].maxs[2] = LITTLE_FLOAT(in[cellIndex].maxs[2]);
        out[cellIndex].aabbTree = &rgl.aabbTrees[LittleLong(in[cellIndex].aabbTreeIndex)];
        out[cellIndex].portals = (GfxPortal *)(LittleLong(in[cellIndex].firstPortal) * sizeof(GfxPortal));
        out[cellIndex].portalCount = LittleLong(in[cellIndex].portalCount);
        elemCount = LittleLong(in[cellIndex].cullGroupCount);
        out[cellIndex].cullGroups = elemCount ? &rgl.cullGroupIndices[LittleLong(in[cellIndex].firstCullGroup)] : NULL;
        out[cellIndex].cullGroupCount = elemCount;
        elemCount = LittleLong(in[cellIndex].occluderCount);
        out[cellIndex].occluders = elemCount ? &rgl.occluderIndices[LittleLong(in[cellIndex].firstOccluder)] : NULL;
        out[cellIndex].occluderCount = elemCount;

#line 1459
        sanity( out[cellIndex].modelRefs == NULL );
    }
}

#ifndef GFX_TOOLS
void R_LoadPortalVerts(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadPortalVerts(GfxBspLoad *load)
#endif
{
#ifdef GFX_TOOLS
    const vec3_t *in;
    vec3_t *out;
#endif
    int count, index;

#line 1471
    assert( load );
    count = R_GetLumpElemCount(load, 17, sizeof(vec3_t));
#ifndef GFX_TOOLS
    const vec3_t *in = (const vec3_t *)(load->fileBase + load->header->lumps[17].fileofs);
#else
    in = (const vec3_t *)(load->fileBase + load->header->lumps[17].fileofs);
#endif
#ifndef GFX_TOOLS
    vec3_t *out = (vec3_t *)ri.Hunk_AllocInternal(count * sizeof(vec3_t));
#else
    out = (vec3_t *)Hunk_AllocInternal(count * sizeof(vec3_t));
#endif
    rgl.portalVerts = out;
    for (index = 0; index < count; ++index)
    {
        out[index][0] = LITTLE_FLOAT(in[index][0]);
        out[index][1] = LITTLE_FLOAT(in[index][1]);
        out[index][2] = LITTLE_FLOAT(in[index][2]);
    }
}
extern "C" void PerpendicularVector(const vec3_t src, vec3_t dst);

#ifndef GFX_TOOLS
void R_LoadPortals(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadPortals(GfxBspLoad *load)
#endif
{
    const DiskGfxPortal *in;
    GfxPortal *out;
    const float *plane;
    int count, index;
#line 1497
    assert( load );
    count = R_GetLumpElemCount(load, 24, sizeof(DiskGfxPortal));
    in = (const DiskGfxPortal *)(load->fileBase + load->header->lumps[24].fileofs);
#ifndef GFX_TOOLS
    GfxPortal *portals = (GfxPortal *)ri.Hunk_AllocInternal(count * sizeof(GfxPortal));
#else
    out = (GfxPortal *)Hunk_AllocInternal(count * sizeof(GfxPortal));
#endif

#line 1503
    assert( s_world.cells );
    for (index = 0; index < count; ++index)
    {
#ifndef GFX_TOOLS
        int planeIndex = in[index].planeIndex;
        const float *plane = (const float *)ri.CM_GetPlaneNum(planeIndex);
        GfxPortal *out = &portals[index];
        *(volatile float *)&out->plane.coeffs[0] = plane[0];
        out->plane.coeffs[1] = plane[1];
        out->plane.coeffs[2] = plane[2];
        out->plane.coeffs[3] = -plane[3];
#else
        plane = (const float *)CM_GetPlaneNum(LittleLong(in[index].planeIndex));
        VectorCopy(plane, out[index].plane.coeffs); out[index].plane.coeffs[3] = -plane[3];
#endif
#ifndef GFX_TOOLS
        R_SetDpvsPlaneSides(&out->plane);
#else
        R_SetDpvsPlaneSides(&out[index].plane);
#endif
#ifndef GFX_TOOLS
        out->cell = &s_world.cells[in[index].cellIndex];
#else
        out[index].cell = &s_world.cells[LittleLong(in[index].cellIndex)];
#endif

#line 1512
        assert( rgl.portalVerts );
#ifndef GFX_TOOLS
        out->vertices = &rgl.portalVerts[in[index].firstPortalVertex];
#else
        out[index].vertices = &rgl.portalVerts[LittleLong(in[index].firstPortalVertex)];
#endif
#ifndef GFX_TOOLS
        portals[index].vertexCount = (byte)in[index].portalVertexCount;
#else
        out[index].vertexCount = (byte)LittleLong(in[index].portalVertexCount);
#endif
#ifndef GFX_TOOLS
        out->hullPointCount = 0;
#else
        out[index].hullPointCount = 0;
#endif
#ifndef GFX_TOOLS
        out->hullPoints = 0;
#else
        out[index].hullPoints = 0;
#endif
#ifndef GFX_TOOLS
        PerpendicularVector(plane, out->hullAxis[0]);
#else
        PerpendicularVector(plane, out[index].hullAxis[0]);
#endif
#ifndef GFX_TOOLS
        float *axis0 = out->hullAxis[0];
        float *axis1 = out->hullAxis[1];
        axis1[0] = axis0[2] * plane[1] - plane[2] * axis0[1];
        axis1[1] = axis0[0] * plane[2] - plane[0] * axis0[2];
        axis1[2] = plane[0] * axis0[1] - axis0[0] * plane[1];
#else
        Vec3Cross(plane, out[index].hullAxis[0], out[index].hullAxis[1]);
#endif
    }
#ifndef GFX_TOOLS
    for (int index = 0; index < s_world.cellCount; ++index)
#else
    for (index = 0; index < s_world.cellCount; ++index)
#endif
#ifndef GFX_TOOLS
    {
        GfxCell *cell = &s_world.cells[index];
        cell->portals = cell->portalCount ? &portals[(int)cell->portals / (int)sizeof(GfxPortal)] : 0;
#else
        s_world.cells[index].portals = s_world.cells[index].portalCount ? &out[(int)s_world.cells[index].portals / (int)sizeof(GfxPortal)] : NULL;
#endif
}
#ifndef GFX_TOOLS
}
#endif

#ifndef GFX_TOOLS
void R_LoadCullGroups(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadCullGroups(GfxBspLoad *load)
#endif
{
#ifdef GFX_TOOLS
    const DiskGfxCullGroup *in;
    GfxCullGroup *out;
#endif
    int count, groupIndex, axis, surfaceCount;

#line 1535
    assert( load );
    count = R_GetLumpElemCount(load, 10, sizeof(DiskGfxCullGroup));
#ifndef GFX_TOOLS
    const DiskGfxCullGroup *in = (const DiskGfxCullGroup *)(load->fileBase + load->header->lumps[10].fileofs);
#else
    in = (const DiskGfxCullGroup *)(load->fileBase + load->header->lumps[10].fileofs);
#endif
#ifndef GFX_TOOLS
    GfxCullGroup *out = (GfxCullGroup *)ri.Hunk_AllocInternal(count * sizeof(GfxCullGroup));
#else
    out = (GfxCullGroup *)Hunk_AllocInternal(count * sizeof(GfxCullGroup));
#endif
    s_world.cullGroups = out;
    s_world.cullGroupCount = count;
    for (groupIndex = 0; groupIndex < count; ++groupIndex)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            out[groupIndex].mins[axis] = LITTLE_FLOAT(in[groupIndex].mins[axis]);
            out[groupIndex].maxs[axis] = LITTLE_FLOAT(in[groupIndex].maxs[axis]);
        }
        surfaceCount = LittleLong(in[groupIndex].surfaceCount);
        out[groupIndex].startSurfIndex = surfaceCount ? LittleLong(in[groupIndex].firstSurface) : -1;
        out[groupIndex].surfaceCount = surfaceCount;
    }
}

#ifndef GFX_TOOLS
__declspec(noinline) void R_LoadCullGroupIndices(GfxBspLoad *load)
#else
static __declspec(noinline) void R_LoadCullGroupIndices(GfxBspLoad *load)
#endif
{
#ifndef GFX_TOOLS
    int indexCount = R_GetLumpElemCount(load, 11, 4);
#else
    const int *in;
    int *out;
    int indexCount, index;

#line 1565
    assert( load );
    indexCount = R_GetLumpElemCount(load, 11, 4);
#endif
#ifndef GFX_TOOLS
    const int *in = (const int *)(load->fileBase + load->header->lumps[11].fileofs);
#else
    in = (const int *)(load->fileBase + load->header->lumps[11].fileofs);
#endif
#ifndef GFX_TOOLS
    int *out = (int *)ri.Hunk_AllocInternal(indexCount * 4);
#else
    out = (int *)Hunk_AllocInternal(indexCount * 4);
#endif
    rgl.cullGroupIndices = out;

#line 1573
    assert( !indexCount || s_world.cullGroups );
#ifndef GFX_TOOLS
    for (int index = 0; index < indexCount; ++index)
#else
    for (index = 0; index < indexCount; ++index)
#endif
        out[index] = LittleLong(in[index]);
}

#ifndef GFX_TOOLS
void R_LoadOccluders(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadOccluders(GfxBspLoad *load)
#endif
{
#ifndef GFX_TOOLS
    int occluderIndex;
    int planeIndex;
    int edgeIndex;
    int occluderCount;
#endif
    const DiskGfxOccluder *in;
    const int *planeIndices;
#ifndef GFX_TOOLS
    const float *plane;
    DpvsPlane *sideplanes;
#endif
    const DiskGfxOccluderEdge *inEdges;
    GfxOccluder *occluders;
    DpvsPlane *planes;
    GfxOccluderEdge *edges;
#ifdef GFX_TOOLS
    const float *plane;
    int occluderCount, planeIndexCount, edgeCount, occluderIndex, planeIndex, edgeIndex, firstPlane;
#endif
#line 1603
    assert( load );
    occluderCount = R_GetLumpElemCount(load, 18, sizeof(DiskGfxOccluder));
    in = (const DiskGfxOccluder *)(load->fileBase + load->header->lumps[18].fileofs);
#ifndef GFX_TOOLS
    occluders = (GfxOccluder *)ri.Hunk_AllocInternal(occluderCount * sizeof(GfxOccluder));
#else
    occluders = (GfxOccluder *)Hunk_AllocInternal(occluderCount * sizeof(GfxOccluder));
#endif
#ifndef GFX_TOOLS
    int planeIndexCount = R_GetLumpElemCount(load, 19, 4);
#else
    planeIndexCount = R_GetLumpElemCount(load, 19, 4);
#endif
    planeIndices = (const int *)(load->fileBase + load->header->lumps[19].fileofs);
#ifndef GFX_TOOLS
    sideplanes = (DpvsPlane *)ri.Hunk_AllocInternal(planeIndexCount * sizeof(DpvsPlane));
#else
    planes = (DpvsPlane *)Hunk_AllocInternal(planeIndexCount * sizeof(DpvsPlane));
#endif
#ifndef GFX_TOOLS
    int edgeCount = R_GetLumpElemCount(load, 20, sizeof(DiskGfxOccluderEdge));
#else
    edgeCount = R_GetLumpElemCount(load, 20, sizeof(DiskGfxOccluderEdge));
#endif
    inEdges = (const DiskGfxOccluderEdge *)(load->fileBase + load->header->lumps[20].fileofs);
#ifndef GFX_TOOLS
    edges = (GfxOccluderEdge *)ri.Hunk_AllocInternal(edgeCount * sizeof(GfxOccluderEdge));
#else
    edges = (GfxOccluderEdge *)Hunk_AllocInternal(edgeCount * sizeof(GfxOccluderEdge));
#endif
    rgl.occluders = occluders;
    for (occluderIndex = 0; occluderIndex < occluderCount; ++occluderIndex)
    {
        occluders[occluderIndex].planeCount = LittleShort(in[occluderIndex].planeCount);
#ifndef GFX_TOOLS
        int firstPlane = in[occluderIndex].firstPlane;
#else
        firstPlane = LittleLong(in[occluderIndex].firstPlane);
#endif
#ifndef GFX_TOOLS
        occluders[occluderIndex].planes = &sideplanes[firstPlane];
#else
        occluders[occluderIndex].planes = &planes[firstPlane];
#endif

#line 1629
        assert( firstPlane + occluders[occluderIndex].planeCount <= planeIndexCount );
        for (planeIndex = 0; planeIndex < occluders[occluderIndex].planeCount; ++planeIndex)
        {
#ifndef GFX_TOOLS
            plane = (const float *)ri.CM_GetPlaneNum(planeIndices[firstPlane + planeIndex]);
#else
            plane = (const float *)CM_GetPlaneNum(LittleLong(planeIndices[firstPlane + planeIndex]));
#endif
            VectorCopy(plane, occluders[occluderIndex].planes[planeIndex].coeffs);
            occluders[occluderIndex].planes[planeIndex].coeffs[3] = -plane[3];
            R_SetDpvsPlaneSides(&occluders[occluderIndex].planes[planeIndex]);
        }

#line 1638
        assert( rgl.portalVerts );
        occluders[occluderIndex].vertices = &rgl.portalVerts[LittleLong(in[occluderIndex].firstPortalVertex)];
        occluders[occluderIndex].vertexCount = LittleShort(in[occluderIndex].portalVertexCount);

        assert( occluders[occluderIndex].vertexCount );
        occluders[occluderIndex].edgeCount = LittleShort(in[occluderIndex].edgeCount);

        assert( occluders[occluderIndex].edgeCount );
        occluders[occluderIndex].edges = &edges[LittleLong(in[occluderIndex].firstEdge)];
        for (edgeIndex = 0; edgeIndex < occluders[occluderIndex].edgeCount; ++edgeIndex)
        {
            occluders[occluderIndex].edges[edgeIndex].plane[0] = &occluders[occluderIndex].planes[inEdges[edgeIndex].planeIndex[0]];
            occluders[occluderIndex].edges[edgeIndex].plane[1] = &occluders[occluderIndex].planes[inEdges[edgeIndex].planeIndex[1]];
            occluders[occluderIndex].edges[edgeIndex].vertex[0] = &occluders[occluderIndex].vertices[inEdges[edgeIndex].vertexIndex[0]];
            occluders[occluderIndex].edges[edgeIndex].vertex[1] = &occluders[occluderIndex].vertices[inEdges[edgeIndex].vertexIndex[1]];
        }
        occluders[occluderIndex].viewPlaneCount = 0;
        occluders[occluderIndex].viewPlanes = 0;
    }
}

#ifndef GFX_TOOLS
void R_LoadOccluderIndices(GfxBspLoad *load) // original name unknown
#else
TOOLS_STATIC void R_LoadOccluderIndices(GfxBspLoad *load)
#endif
{
#ifdef GFX_TOOLS
    const unsigned short *in;
    GfxOccluder **out;
#endif
    int count, index;
    assert( load );
    count = R_GetLumpElemCount(load, 21, 2);
#ifndef GFX_TOOLS
    const short *in = (const short *)(load->fileBase + load->header->lumps[21].fileofs);
#else
    in = (const unsigned short *)(load->fileBase + load->header->lumps[21].fileofs);
#endif
#ifndef GFX_TOOLS
    GfxOccluder **out = (GfxOccluder **)ri.Hunk_AllocInternal(count * 4);
#else
    out = (GfxOccluder **)Hunk_AllocInternal(count * 4);
#endif
    rgl.occluderIndices = out;

#line 1678
    assert( !count || rgl.occluders );
    for (index = 0; index < count; ++index)
        out[index] = &rgl.occluders[LittleShort(in[index])];
}

void R_SetParentAndCell_r(mnode_t *node, mnode_t *parent)
{
    node->parent = parent;
    if (node->contents == -1)
    {
    R_SetParentAndCell_r(node->u.node.children[0], node);
    R_SetParentAndCell_r(node->u.node.children[1], node);
    node->cellIndex = -2;
    if (node->u.node.children[0]->cellIndex == node->u.node.children[1]->cellIndex)
        node->cellIndex = node->u.node.children[0]->cellIndex;
}
}

#ifndef GFX_TOOLS
void R_LoadNodesAndLeafs(GfxBspLoad *load)
#else
TOOLS_STATIC void R_LoadNodesAndLeafs(GfxBspLoad *load)
#endif
{
#ifndef GFX_TOOLS
    int nodeCount = R_GetLumpElemCount(load, 25, 36);
#else
    const int *inNode;
    const DiskLeaf *inLeaf;
    mnode_t *out;
    int nodeCount, leafCount, index, side, child;

#line 1711
    assert( load );
    nodeCount = R_GetLumpElemCount(load, 25, 36);
#endif
#ifndef GFX_TOOLS
    const int *inNode = (const int *)(load->fileBase + load->header->lumps[25].fileofs);
#else
    inNode = (const int *)(load->fileBase + load->header->lumps[25].fileofs);
#endif
#ifndef GFX_TOOLS
    int leafCount = R_GetLumpElemCount(load, 26, sizeof(DiskLeaf));
#else
    leafCount = R_GetLumpElemCount(load, 26, sizeof(DiskLeaf));
#endif
#ifndef GFX_TOOLS
    const DiskLeaf *inLeaf = (const DiskLeaf *)(load->fileBase + load->header->lumps[26].fileofs);
#else
    inLeaf = (const DiskLeaf *)(load->fileBase + load->header->lumps[26].fileofs);
#endif
    s_world.nodeCount = nodeCount + leafCount;
#ifndef GFX_TOOLS
    int size = s_world.nodeCount * sizeof(mnode_t);
    mnode_t *out = (mnode_t *)ri.Hunk_AllocInternal(size);
#else
    out = (mnode_t *)Hunk_AllocInternal((nodeCount + leafCount) * sizeof(mnode_t));
#endif
    s_world.nodes = out;
#ifndef GFX_TOOLS
    for (int index = 0; index < nodeCount; ++index)
#else
    for (index = 0; index < nodeCount; ++index, inNode += 9, ++out)
#endif
    {
#ifndef GFX_TOOLS
        int planeNum = inNode[0];
#endif
#ifndef GFX_TOOLS
        out->u.node.plane = (cplane_t *)ri.CM_GetPlaneNum(planeNum);
#else
        out->u.node.plane = (cplane_t *)CM_GetPlaneNum(LittleLong(inNode[0]));
#endif
        out->contents = -1;
#ifndef GFX_TOOLS
        int child = inNode[1];
#else
        for (side = 0; side < 2; ++side)
        {
            child = LittleLong(inNode[1 + side]);
#endif
            if (child >= 0)
#ifndef GFX_TOOLS
            out->u.node.children[0] = &s_world.nodes[child];
#else
                out->u.node.children[side] = &s_world.nodes[child];
#endif
            else
#ifndef GFX_TOOLS
            out->u.node.children[0] = &s_world.nodes[nodeCount - 1 - child];
#else
                out->u.node.children[side] = &s_world.nodes[nodeCount - 1 - child];
#endif
#ifndef GFX_TOOLS
        child = inNode[2];
        if (child >= 0)
            out->u.node.children[1] = &s_world.nodes[child];
        else
            out->u.node.children[1] = &s_world.nodes[nodeCount - 1 - child];
        inNode += 9;
        ++out;
#else
        }
#endif
    }
    for (index = 0; index < leafCount; ++index, ++inLeaf, ++out)
    {
        out->cellIndex = LittleLong(inLeaf->cellNum);
        out->u.leaf.cluster = LittleLong(inLeaf->cluster);
    }
    R_SetParentAndCell_r(s_world.nodes, 0);
}
const char *R_ParseSunLight(SunLightParseParams *params, const char *text);
void R_InterpretSunLightParseParamsIntoLights(SunLightParseParams *sunParse, GfxLight *sunLight);
void R_LoadSun(const char *name, sunflare_t *sun);
void R_RegisterOutdoorImage(GfxWorld *world);
void Com_StripExtension(const char *in, char *out);

static void R_LoadStep(const char *what)
{
    ri.Printf(0, "Loading %s...\n", what);
    ri.Cbuf_ExecuteText(0, "updatescreen\n");
}

GfxWorld *R_LoadWorldInternal(const char *name)
{
    GfxBspLoad load;
    char baseName[64];
    const char *skip;
    const char *p;
    memset(&s_world, 0, sizeof(s_world));
    memset(&rgl, 0, sizeof(rgl));
#ifndef GFX_TOOLS
    load.header = ri.Com_GetBsp(&load.fileSize, &s_world.checksum);
#else
    load.header = Com_GetBsp(&load.fileSize, &s_world.checksum);
#endif
#line 1771
    sanity( load.header );
    load.fileBase = (const byte *)load.header;

#ifndef GFX_TOOLS
    s_world.name = (const char *)ri.Hunk_AllocInternal(strlen(name) + 1);
#else
    s_world.name = (const char *)Hunk_AllocInternal(strlen(name) + 1);
#endif
    strcpy((char *)s_world.name, name);
#ifndef GFX_TOOLS
    p = s_world.name;
    skip = p;
    for (; *p; p++)
    {
        if (*p == '/')
            skip = p + 1;
    }
#endif
#ifndef GFX_TOOLS
    I_strncpyz(baseName, skip, sizeof(baseName));
#else
    I_strncpyz(baseName, Com_SkipPath(s_world.name), sizeof(baseName));
#endif

    Com_StripExtension(baseName, baseName);
#ifndef GFX_TOOLS
    s_world.baseName = (const char *)ri.Hunk_AllocInternal(strlen(baseName) + 1);
#else
    s_world.baseName = (const char *)Hunk_AllocInternal(strlen(baseName) + 1);
#endif
    strcpy((char *)s_world.baseName, baseName);

    R_LoadStep("materials");
    R_LoadMaterials(&load);
    R_LoadStep("sun settings");
    R_LoadSunSettings(&load);
    R_LoadStep("lightmaps");
    R_LoadLightmaps(&load);
    R_LoadStep("lightgrid coefficients");
#ifndef GFX_TOOLS
    {
        const lump_t *lump = &load.header->lumps[3];
        s_world.lightGrid.colorCount = R_GetLumpElemCount(&load, 3, sizeof(GfxLightGridColors));
#else
    R_LoadLightGridColors(&load);
#endif
#ifndef GFX_TOOLS
        int size = lump->filelen;
        s_world.lightGrid.colors = (GfxLightGridColors *)ri.Hunk_AllocInternal(size);
        const byte *in = load.fileBase + lump->fileofs;
        Com_Memcpy(s_world.lightGrid.colors, in, lump->filelen);
    }
#endif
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

#ifndef GFX_TOOLS
inline void R_SetSunLightVectors(GfxLight *light, const vec3_t sunColor, const vec3_t ambient, const vec3_t sunDirection) // original name unknown
#else
static void R_SetSunLightVectors(GfxLight *light, const vec3_t sunColor, const vec3_t ambient, const vec3_t sunDirection)
#endif
{
#line 1861
    assert( light );
    VectorCopy(sunDirection, light->position);
    light->position[3] = 0.0f;
    VectorCopy(sunColor, light->color);
    VectorCopy(ambient, light->u.dir.ambientColor);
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

int marker_r_bsp_load_obj;
