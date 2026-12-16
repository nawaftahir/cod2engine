#include "gfx.h"
#define LittleShort LittleShortRuntime
#define LittleLong LittleLongRuntime
float LittleFloatRead(int l); const char *Com_SkipPath(const char *pathname);
#define LITTLE_FLOAT(x) LittleFloatRead(FloatAsInt(&(x)))
#define INDEX_BUFFER_ALIGNMENT 32
void Hunk_ClearTempMemoryHigh();
short LittleShortRuntime(short l);
int LittleLongRuntime(int l);
#include "universal/parse_inline.h"
#include <stdio.h>
#include <stdlib.h>
extern GfxWorld s_world;
extern const dvar_t *r_showGroundLit;
XModel *R_RegisterModel(const char *name);
bool R_ValidateStaticModel(XModel *model);
void R_CreateStaticModel(GfxWorld *world, XModel *model, const float *origin, const float *angles, float scale, GfxStaticModelInstance *instance);
void R_GetStaticModelLightingFromGrid(const GfxWorld *world, GfxStaticModelInstance *instance, float *sunVisibility, vec4_t *colorForDir);
void R_GetStaticModelLightingFromGround(const float *groundLight, float *sunVisibility, vec4_t *colorForDir);
void R_ScaleStaticModelLighting(float directScale, float indirectScale, float *sunVisibility, vec4_t *colorForDir);
void R_CacheStaticModelLighting(const GfxWorld *world, GfxStaticModelInstance *instance, float sunVisibility, vec4_t *colorForDir);
Material *Material_Register(const char *name, int imageTrack);
IDirect3DVertexBuffer9 *R_CreateWorldVertexBuffer(GfxWorldVertex *vertices, int vertexCount);
extern "C" void Com_Memcpy(void *dest, const void *src, int count);
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);

r_globals_load_t rgl = { 0 };
inline void R_SetDpvsPlaneSides(DpvsPlane *plane)
{
    plane->side[0] = FloatAsInt(&plane->coeffs[0]) > 0 ? 12 : 0;
    plane->side[1] = FloatAsInt(&plane->coeffs[1]) > 0 ? 16 : 4;
    plane->side[2] = FloatAsInt(&plane->coeffs[2]) > 0 ? 20 : 8;
}


int R_GetLumpElemCount(const GfxBspLoad *load, int lumpIndex, int itemSize)
{
    const lump_t *lump;
    int count;
    assert( load );
    assert( lumpIndex >= 0 && lumpIndex < ARRAY_COUNT( load->header->lumps ) );
    assert( itemSize > 0 );
    lump = &load->header->lumps[lumpIndex];
    if (lump->filelen + lump->fileofs > load->fileSize)
        R_Error(ERR_DROP, "LoadMap: lump extends past end of file in %s", s_world.name);
    if (lump->fileofs < 4)
        R_Error(ERR_DROP, "LoadMap: funny lump offset in %s", s_world.name);
    count = lump->filelen / itemSize;
    if (lump->filelen < 0 || count * itemSize != lump->filelen)
        R_Error(ERR_DROP, "LoadMap: funny lump size in %s", s_world.name);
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
static void R_CopyLightmap(const byte *srcImage, int srcWidth, int srcHeight, int bytesPerPixel,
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






int R_DetermineLightmapCoupling(const GfxBspLoad *load, int (*coupling)[31])
{
    const DiskTriangleSoup *in;
    int vertCount[31];
    int surfCount, pageCount, lmapCount, materialIndex, surfIndex, lmapIndex, otherIndex;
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
        R_Error(ERR_DROP, "LoadMap: funny lump size in %s", s_world.name);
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
    wideCount = 1;
    highCount = 1;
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

void Image_Generate2D(GfxImage *image, const byte *pixels, int width, int height, D3DFORMAT format);
void Image_Upload2D(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);
void Image_Upload3D(GfxImage *image, D3DFORMAT format, unsigned int mipLevel, const unsigned char *src);
// Expands Image_UploadData at the sites where retail inlines it.
#define R_UPLOAD_LIGHTMAP(image, format, src) Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, src)
// Retail 10001fb0: merge the lump 1 pages into tiled lightmap images.






































































void R_LoadLightmaps(GfxBspLoad *load)
{
    int row = 0, tileCount = 0, wide = 0, high = 0;  // stand-in: first reference
    r_lightmapGroup_t groupInfo[31];  int reorder[31];
    vec3_t sunColor;
    int subImgWidth[4];
    int subImgHeight[4];
    int subImgBytes[4];
    byte *images[4];
    int lmapCount, totalImageSize, lmapDataSize, placed, tile, oldIndex, col, lmapSubIndex;
    const byte *lmapData, *src;
    short newLmapIndex;
    float scaleX, scaleY;
    assert( load );
    assert( load->fileBase );
    VectorCopy(s_world.sunLight.color, sunColor);
    load->lmapMergeInfo[31].index = 31;
    Vector2Set(load->lmapMergeInfo[31].shift, 0.0f, 0.0f);
    Vector2Set(load->lmapMergeInfo[31].scale, 1.0f, 1.0f);
    lmapCount = R_BuildLightmapMergability(load, groupInfo, reorder);
    if (!lmapCount)
    {
        s_world.lightmapCount = 0;
        return;
    }
    int wide0 = groupInfo[0].wideCount;
    int high0 = groupInfo[0].highCount;
    totalImageSize = high0 * wide0 * 0x400000;
    for (lmapSubIndex = 0; lmapSubIndex < 3; ++lmapSubIndex)
    {
        subImgWidth[lmapSubIndex] = 512;
        subImgHeight[lmapSubIndex] = 512;
        subImgBytes[lmapSubIndex] = 4;
    }
    subImgBytes[3] = 1;
    subImgWidth[3] = 1024;
    subImgHeight[3] = 1024;
    images[0] = (byte *)RI_Hunk_AllocateTempMemory(totalImageSize);
    images[1] = images[0] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * wide0;
    images[2] = images[1] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * (wide0 + (wide0 - groupInfo[0].wideCount));
    images[3] = images[2] + ((high0 << 20) + (wide0 ^ groupInfo[0].wideCount)) * (wide0 + (high0 ^ groupInfo[0].highCount));
    lmapData = load->fileBase + load->header->lumps[1].fileofs;
    lmapDataSize = load->header->lumps[1].filelen;
    if (!lmapDataSize)
        memset(images[0], 0xff, totalImageSize);
    s_world.lightmaps = (GfxLightmapArray *)Hunk_AllocInternal(32 * sizeof(GfxLightmapArray));
    newLmapIndex = 0;
    for (placed = 0; placed < lmapCount; ++newLmapIndex)
    {











        assert( newLmapIndex == 0 || groupInfo[newLmapIndex].wideCount <= groupInfo[newLmapIndex - 1].wideCount );
        assert( newLmapIndex == 0 || groupInfo[newLmapIndex].highCount <= groupInfo[newLmapIndex - 1].highCount );
        high = groupInfo[newLmapIndex].highCount;
        wide = groupInfo[newLmapIndex].wideCount;
        tileCount = high * wide;
        for (tile = 0; tile < tileCount; ++tile)
        {
            scaleX = 1.0f / wide;
            scaleY = 1.0f / high;
            oldIndex = reorder[placed + tile];
            row = tile / groupInfo[newLmapIndex].wideCount;
            col = tile % groupInfo[newLmapIndex].wideCount;
            if (lmapDataSize)
            {
                src = lmapData + oldIndex * 0x400000;
                for (lmapSubIndex = 0; lmapSubIndex < 4; ++lmapSubIndex)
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

            sanity( s_world.lightmaps[newLmapIndex][0] );
            R_CombineLightmapsForDx7(high * 512, wide * 512, sunColor, images);
            Image_Generate2D(s_world.lightmaps[newLmapIndex][0], images[0], wide * 512, high * 512, D3DFMT_A8R8G8B8);
        }
        else
        {
            for (lmapSubIndex = 0; lmapSubIndex < 4; ++lmapSubIndex)
            {
                s_world.lightmaps[newLmapIndex][lmapSubIndex] = Image_Alloc(va("*lightmap%i_%i", newLmapIndex, lmapSubIndex), 2, 1, 4);
                D3DFORMAT fmt;


                sanity( s_world.lightmaps[newLmapIndex][lmapSubIndex] );
                assertInt( subImgBytes[lmapSubIndex] == 1 || subImgBytes[lmapSubIndex] == 4, subImgBytes[lmapSubIndex] );
                if (subImgBytes[lmapSubIndex] == 4) fmt = D3DFMT_A8R8G8B8; else fmt = D3DFMT_L8;
                Image_Generate2D(s_world.lightmaps[newLmapIndex][lmapSubIndex], images[lmapSubIndex], subImgWidth[lmapSubIndex] * wide, subImgHeight[lmapSubIndex] * high, fmt);
            }
        }
        placed += tileCount;
    }






    s_world.lightmapCount = newLmapIndex;
    RI_Hunk_FreeTempMemory(images[0]);
}

// Likely name: KisakCOD r_bsp_load_obj.cpp; Retail out-of-line copy 100025d0.
static void R_LoadLightGridColors(GfxBspLoad *load)
{
    assert( load );
    assert( load->fileBase );
    const lump_t *lump = &load->header->lumps[3];
    s_world.lightGrid.colorCount = R_GetLumpElemCount(load, 3, sizeof(GfxLightGridColors));
    s_world.lightGrid.colors = (GfxLightGridColors *)Hunk_AllocInternal(lump->filelen);
    const byte *in = load->fileBase + lump->fileofs;
    Com_Memcpy(s_world.lightGrid.colors, in, lump->filelen);
}


// Retail 10002620: lump 2, 8-byte points copied field by field.
static void R_LoadLightGridPoints(GfxBspLoad *load)
{
    const lump_t *lump;
    const GfxLightGridPoint *in;
    GfxLightGridPoint *out;
    int pointIndex;
    assert( load );
    assert( load->fileBase );
    lump = &load->header->lumps[2];
    s_world.lightGrid.pointCount = R_GetLumpElemCount(load, 2, sizeof(GfxLightGridPoint));
    s_world.lightGrid.points = (GfxLightGridPoint *)Hunk_AllocInternal(lump->filelen);
    in = (const GfxLightGridPoint *)(load->fileBase + lump->fileofs);
    out = s_world.lightGrid.points;
    for (pointIndex = 0; pointIndex < s_world.lightGrid.pointCount; ++pointIndex, ++in, ++out)
    {
        *(int *)out = LittleLong(*(const int *)in);
        *((byte *)out + 4) = *((const byte *)in + 4);
        *((byte *)out + 5) = *((const byte *)in + 5);
        out->colorsIndex = LittleShort(in->colorsIndex);
    }
}



// Likely name: KisakCOD r_bsp_load_obj.cpp; Retail out-of-line copy 10002690.
static void R_LoadMaterials(GfxBspLoad *load)
{
    const lump_t *lump;

    assert( load );
    assert( load->fileBase );
    lump = &load->header->lumps[0];
    load->materialCount = R_GetLumpElemCount(load, 0, sizeof(dmaterial_t));
    load->materials = (const dmaterial_t *)(load->fileBase + lump->fileofs);
}

// Retail 100026c0: triangle bounds and merged lightmap coords per index.
void R_SetSurfaceBoundsAndLmapCoords(srfTriangles_t *tris, const DiskGfxVertex *vertsDisk,
    const r_lightmapMerge_t *merge, GfxWorldVertex *vertsMem)
{
    int index;
    int vertIndex;

    assert( tris );
    assert( vertsDisk );
    assert( merge );
    assert( vertsMem );
    ClearBounds(tris->bounds[0], tris->bounds[1]);
    for (index = 0; index < tris->indexCount; ++index)
    {
        vertIndex = ((const unsigned short *)tris->indices)[index] + tris->firstVertex;
        AddPointToBounds(vertsMem[vertIndex].xyz, tris->bounds[0], tris->bounds[1]);
        {
            float u = LITTLE_FLOAT(vertsDisk[vertIndex].lmapCoord[0]); const r_lightmapMerge_t *m0 = *(const r_lightmapMerge_t *const volatile *)&merge;
            vertsMem[vertIndex].lmapCoord[0] = u * m0->scale[0] + m0->shift[0];
            float v = LITTLE_FLOAT(vertsDisk[vertIndex].lmapCoord[1]); const r_lightmapMerge_t *m1 = *(const r_lightmapMerge_t *const volatile *)&merge;
            vertsMem[vertIndex].lmapCoord[1] = v * m1->scale[1] + m1->shift[1];
        }
    }
}

static unsigned short R_GetSurfaceSortGroup(const GfxSurface *surfs, int surfCount,
    const Material *material, const srfTriangles_t *tris)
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
void ExpandBounds(const vec3_t addedmins, const vec3_t addedmaxs, vec3_t mins, vec3_t maxs);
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
    } /* stand-in: dead statements set c2 state for the next fn */ (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial; (void)skyMaterial;
}
























































// Retail 100029c0: lumps 7-9, vertices then triangle surfaces.
void R_LoadSurfaces(GfxBspLoad *load)
{
    const DiskTriangleSoup *in;
    const DiskGfxVertex *vertsDisk;
    GfxWorldVertex *vertsMem;
    const lump_t *lump;
    const byte *indexBase;
    byte *triIndices;
    srfTriangles_t *tris;
    const Material *skyMaterial;
    Material *material;
    int surfCount, vertCount, index, indexBytes, lmapIndex;
    assert( load );
    surfCount = R_GetLumpElemCount(load, 7, sizeof(DiskTriangleSoup));
    in = (const DiskTriangleSoup *)(load->fileBase + load->header->lumps[7].fileofs);
    if (!surfCount)
        R_Error(ERR_DROP, "LoadMap: no surfaces in %s", s_world.name);
    vertCount = R_GetLumpElemCount(load, 8, sizeof(DiskGfxVertex));
    if (!vertCount)
        R_Error(ERR_DROP, "LoadMap: no vertices in %s", s_world.name);
    vertsDisk = (const DiskGfxVertex *)(load->fileBase + load->header->lumps[8].fileofs);
    s_world.vertexCount = vertCount;
    vertsMem = (GfxWorldVertex *)Hunk_AllocInternal(vertCount * sizeof(GfxWorldVertex));
    s_world.vd.vertices = vertsMem;
    for (index = 0; index < vertCount; ++index)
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
    lump = &load->header->lumps[9];
    if (lump->filelen + lump->fileofs > load->fileSize)
        R_Error(ERR_DROP, "LoadMap: lump extends past end of file in %s", s_world.name);
    if (lump->fileofs < 4)
        R_Error(ERR_DROP, "LoadMap: funny lump offset in %s", s_world.name);
    if (lump->filelen < 0 || lump->filelen / 2 * 2 != lump->filelen)
        R_Error(ERR_DROP, "LoadMap: funny lump size in %s", s_world.name);
    indexBase = load->fileBase + load->header->lumps[9].fileofs;
    s_world.surfaceCount = surfCount;
    s_world.surfaces = (GfxSurface *)Hunk_AllocInternal(surfCount * sizeof(GfxSurface));
    indexBytes = 0;
    for (index = 0; index < surfCount; ++index)
        indexBytes = (indexBytes + LittleShort(in[index].indexCount) * 2 + INDEX_BUFFER_ALIGNMENT - 1) & ~(INDEX_BUFFER_ALIGNMENT - 1);
    triIndices = (byte *)Hunk_AllocInternal(indexBytes);
    tris = (srfTriangles_t *)Hunk_AllocInternal(surfCount * sizeof(srfTriangles_t));
    skyMaterial = NULL;
    s_world.skySurfCount = 0;
    for (index = 0; index < surfCount; ++index, ++tris)
    {
        tris->firstVertex = LittleLong(in[index].firstVertex);
        tris->vertexCount = LittleShort(in[index].vertexCount);
        tris->surfaceType = SF_TRIANGLES;
        tris->indexCount = LittleShort(in[index].indexCount);
        tris->indices = (int (*)[4])triIndices;
        Com_Memcpy(triIndices, indexBase + LittleLong(in[index].firstIndex) * 2, tris->indexCount * 2);
        lmapIndex = LittleShort(in[index].lightmapIndex);
























































        assertInt( (lmapIndex >= 0 && lmapIndex < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1)))) || lmapIndex == 31, lmapIndex );
        assertInt( (load->lmapMergeInfo[lmapIndex].index >= 0 && load->lmapMergeInfo[lmapIndex].index < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1)))) || load->lmapMergeInfo[lmapIndex].index == 31, load->lmapMergeInfo[lmapIndex].index );
        R_SetSurfaceBoundsAndLmapCoords(tris, vertsDisk, &load->lmapMergeInfo[lmapIndex], vertsMem);
        int materialIndex = LittleShort(in[index].materialIndex);
        material = Material_Register(load->materials[materialIndex].material, 9);
        s_world.surfaces[index].material = material;
        s_world.surfaces[index].sortGroup = R_GetSurfaceSortGroup(s_world.surfaces, index, s_world.surfaces[index].material, tris);
        s_world.surfaces[index].tris = tris;
        s_world.surfaces[index].lightmapIndex = load->lmapMergeInfo[lmapIndex].index;
        indexBytes = (tris->indexCount * 2 + INDEX_BUFFER_ALIGNMENT - 1) & ~(INDEX_BUFFER_ALIGNMENT - 1);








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



        assert( skyMaterial == NULL );
        s_world.skyImage = 0;
        s_world.skyStartSurfs = 0;
    }
    else
    {
        assert( skyMaterial != NULL );
        R_SetSkyImage(skyMaterial);
        s_world.skyStartSurfs = (int *)Hunk_AllocInternal(s_world.skySurfCount * sizeof(int));
        s_world.skySurfCount = 0;
        for (index = 0; index < surfCount; ++index)
        {
            if (s_world.surfaces[index].material == skyMaterial)
            {
                s_world.skyStartSurfs[s_world.skySurfCount] = index;
                ++s_world.skySurfCount;
            }
        }
    }
    R_CalculateWorldBounds(s_world.mins, s_world.maxs);
    s_world.vd.worldVb = R_CreateWorldVertexBuffer(s_world.vd.vertices, s_world.vertexCount);
}

// Retail 10002db0: Kisak R_LoadSubmodels.
static void R_LoadSubmodels(GfxBspLoad *load)
{
    const DiskBrushModel *in;
    GfxBrushModel *out;
    int count, modelIndex, axis;

    count = R_GetLumpElemCount(load, 35, sizeof(DiskBrushModel));
    in = (const DiskBrushModel *)(load->fileBase + load->header->lumps[35].fileofs);
    out = (GfxBrushModel *)Hunk_AllocInternal(count * sizeof(GfxBrushModel));
    s_world.models = out;
    s_world.modelCount = count;
    for (modelIndex = 0; modelIndex < count; ++modelIndex, ++in, ++out)
    {
        for (axis = 0; axis < 3; ++axis)
        {
            out->bounds[0][axis] = LITTLE_FLOAT(in->mins[axis]);
            out->bounds[1][axis] = LITTLE_FLOAT(in->maxs[axis]);
        }
        out->surfaceCount = LittleLong(in->surfaceCount);
        out->startSurfIndex = out->surfaceCount ? LittleLong(in->firstSurface) : -1;
    }
}

// Likely name: Mac r_bsp_load_obj.c; Retail out-of-line copy 10002e40 (inlined at every call).
static const char *R_ValueForKey(const char *key, const char *(*vars)[2], int count)
{
    for (int index = 1; index < count; ++index)
        if (!stricmp(vars[index][0], key))
            return vars[index][1];
    return 0;
}

// Retail 10002e80; descriptive name.
static float R_FloatForKey(const char *key, float defaultValue,
    const char *(*vars)[2], int count)
{
    const char *value = R_ValueForKey(key, vars, count);
    if (!value)
        return defaultValue;
    return atof(value);
}

























// Retail 10002ed0; descriptive name.
static Bool R_VectorForKey(const char *key, const char *defaultString,
    const char *(*vars)[2], int count, float *out)
{
    const char *value;
    Bool found;

    assert( defaultString );
    found = 1;
    value = R_ValueForKey(key, vars, count);
    if (!value)
    {
        found = 0;
        value = defaultString;
    }
    VectorClear(out);
    sscanf(value, "%f %f %f", &out[0], &out[1], &out[2]);
    return found;
}



// Retail 10002f50: four unsigned hex components.
static Bool R_Vec4ForKeyHex(const char *key, const char *defaultString,
    const char *(*vars)[2], int count, float *out)
{
    const char *value;
    Bool found;
    unsigned int components[4];
    int index;

    assert( defaultString );
    found = 1;
    value = R_ValueForKey(key, vars, count);
    if (!value)
    {
        found = 0;
        value = defaultString;
    }
    if (sscanf(value, "%02x%02x%02x%02x", &components[0], &components[1], &components[2], &components[3]) != 4)
        R_Error(ERR_DROP, "R_Vec4ForKeyHex: invalid value\n");
    for (index = 0; index != 4; ++index)
        out[index] = components[index] * (1.0f / 255.0f);
    return found;
}

// Name unconfirmed; Retail out-of-line copy at 10003010, no direct callers in retail.
static bool R_IsMissingOrBadModel(const XModel *model)
{
    if (!model)
        return true;
    if (XModelBad(model))
        return true;
    return false;
}

// Retail 10003030: validation failure retries the original default static model.
static Bool R_IsValidStaticModel(const char *(*vars)[2], int count,
    XModel **outModel, float *outOrigin)
{
    vec3_t origin;
    if (!R_VectorForKey("origin", "0 0 0", vars, count, origin))
        R_Error(ERR_DROP, "R_LoadMiscModel: no origin specified\n");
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
        R_Error(ERR_DROP, "R_LoadMiscModel: no model specified in misc_model at (%.0f %.0f %.0f)\n",
            origin[0], origin[1], origin[2]);
    if (!strnicmp(name, "xmodel/shadow_", 14))
        return 0;
    XModel *model = R_RegisterModel(name);
    if (R_IsMissingOrBadModel(model) || !R_ValidateStaticModel(model))
    {
        Com_Printf("^1bad static model '%s' at (%.0f %.0f %.0f)\n",
            name, origin[0], origin[1], origin[2]);
        model = R_RegisterModel("xmodel/default_static_model");
    }
    if (R_IsMissingOrBadModel(model))
        return 0;
    if (outModel)
        *outModel = model;
    if (outOrigin)
        VectorCopy(origin, outOrigin);
    return 1;
}

// Name unconfirmed; Retail out-of-line copy 10003180/38.
static void R_GetDebugGroundLightColor(float *ground, bool hasGroundLight, Bool foundGround)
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
static void R_LoadMiscModel(const char *(*vars)[2], int count)
{
    XModel *model;
    vec3_t origin;
    vec3_t angles;
    vec3_t scale;
    vec4_t ground;
    vec4_t colors[6];
    GfxStaticModelInstance *instance;
    float yaw, sunVisibility, direct, indirect;
    bool hasGroundLight;
    Bool foundGround;

    if (!R_IsValidStaticModel(vars, count, &model, origin))
        return;
    instance = &s_world.smodelInsts[s_world.smodelCount++];
    yaw = (float)R_FloatForKey("angle", 0.0f, vars, count);
    if (yaw != 0.0f)
        VectorSet(angles, 0.0f, yaw, 0.0f);
    else
        R_VectorForKey("angles", "0 0 0", vars, count, angles);
    if (!R_VectorForKey("modelscale_vec", "1 1 1", vars, count, scale))
        scale[2] = scale[1] = scale[0] = (float)R_FloatForKey("modelscale", 1.0f, vars, count);
    R_CreateStaticModel(&s_world, model, origin, angles, scale[2], instance);
    hasGroundLight = (XModelGetFlags(model) & 1) != 0;
    foundGround = R_Vec4ForKeyHex("gndLt", "FF000000", vars, count, ground);
    if (r_showGroundLit->current.enabled)
    {
        R_GetDebugGroundLightColor(ground, hasGroundLight, foundGround);
        R_GetStaticModelLightingFromGround(ground, &sunVisibility, colors);
        R_CacheStaticModelLighting(&s_world, instance, sunVisibility, colors);
        return;
    }
    if (hasGroundLight && foundGround)
        R_GetStaticModelLightingFromGround(ground, &sunVisibility, colors);
    else
        R_GetStaticModelLightingFromGrid(&s_world, instance, &sunVisibility, colors);
    direct = (float)R_FloatForKey("directLightScale", 1.0f, vars, count);
    if (direct < 0.0f)
        R_Error(ERR_DROP, "'directLightScale' may not be negative.");
    indirect = (float)R_FloatForKey("indirectLightScale", 1.0f, vars, count);
    if (indirect < 0.0f)
        R_Error(ERR_DROP, "'indirectLightScale' may not be negative.");
    R_ScaleStaticModelLighting(direct, indirect, &sunVisibility, colors);
    R_CacheStaticModelLighting(&s_world, instance, sunVisibility, colors);
}
































const char *R_ParseSunLight(SunLightParseParams *params, const char *text)
{
    const char *token;
    char key[2048];
    char value[2048];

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

// KisakCOD name; Retail out-of-line copy 100037e0/45.
static void R_LoadSunSettings(GfxBspLoad *load)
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
    BspNodeA *children[2];
};

static void R_SetParentAndCell_r(BspNodeA *node, BspNodeA *parent);



GfxWorld s_world;

void R_AllocStaticModels(GfxAabbTree *tree);
void R_SortGfxAabbTree(GfxWorld *world, GfxAabbTree *tree);

// name unconfirmed: builds the static model aabb trees of every cell
static void R_BuildCellAabbTrees()
{
    int cellIndex;

    for (cellIndex = 0; cellIndex < s_world.cellCount; cellIndex++)
        R_AllocStaticModels(s_world.cells[cellIndex].aabbTree);
    for (cellIndex = 0; cellIndex < s_world.cellCount; cellIndex++)
        R_SortGfxAabbTree(&s_world, s_world.cells[cellIndex].aabbTree);
}

void R_PrepareStaticModelLightingCache(GfxWorld *world, int count);
void R_FinishStaticModelLightingCache(GfxWorld *world);
static void R_BuildCellAabbTrees();

// Retail 10003880: both passes inline the same entity key/value loop; a macro leaves no stray copy.
#define R_PARSE_SPAWN_VARS(textp, characters, vars, count) { \
    (vars)[0][0] = ""; \
    (count) = 1; \
    used = 0; \
    for (;;) \
    { \
        const char *token; \
        token = Com_Parse(textp); \
        if (!token[0] || token[0] == '}') \
            break; \
        if (!strcmp(token, "classname")) \
            slot = 0; \
        else \
        { \
            if ((count) == 64) \
                R_Error(ERR_DROP, "R_LoadEntities: MAX_SPAWN_VARS (%i) reached\n", 64); \
            slot = (count)++; \
        } \
        (vars)[slot][0] = (characters) + used; \
        int length = strlen(token) + 1; \
        used += length; \
        memcpy((char *)(vars)[slot][0], token, length); \
        token = Com_Parse(textp); \
        (vars)[slot][1] = (characters) + used; \
        length = strlen(token) + 1; \
        used += length; \
        memcpy((char *)(vars)[slot][1], token, length); \
    } \
    if (!(vars)[0][0][0]) \
        R_Error(ERR_DROP, "R_LoadEntities: entity without a classname\n"); \
}




















// Retail 10003880/1214: count valid models before allocating and loading them.
static void R_LoadEntities(GfxBspLoad *load)
{
    const char *start, *text, *token;
    char *characters;
    const char *vars[64][2];
    int slot, count, used, smodelCount;
    start = (const char *)load->fileBase + load->header->lumps[37].fileofs;
    Hunk_ClearTempMemoryHigh();
    characters = (char *)RI_Hunk_AllocateTempMemory(load->header->lumps[37].filelen);
    smodelCount = 0;
    text = start;
    for (;;)
    {
        token = Com_Parse(&text);
        if (!text || token[0] != '{')
            break;
        R_PARSE_SPAWN_VARS(&text, characters, vars, count);
        if (!stricmp(vars[0][1], "misc_model") && R_IsValidStaticModel(vars, count, 0, 0))
            ++smodelCount;
    }
    s_world.smodelInsts = (GfxStaticModelInstance *)Hunk_AllocInternal(smodelCount * sizeof(GfxStaticModelInstance));
    s_world.smodelCount = 0;
    R_PrepareStaticModelLightingCache(&s_world, smodelCount);
    text = start;
    assert( s_world.cells );
    for (;;)
    {
        token = Com_Parse(&text);
        if (token[0] != '{')
            break;
        R_PARSE_SPAWN_VARS(&text, characters, vars, count);
        if (!stricmp(vars[0][1], "misc_model"))
            R_LoadMiscModel(vars, count);
    }







































    assert( s_world.smodelCount == smodelCount );
    R_FinishStaticModelLightingCache(&s_world);
    R_BuildCellAabbTrees();
    Hunk_ClearTempMemory();
}




// Retail 10003d40: bounds come from the surfaces or the child trees.
int R_FinishLoadingAabbTrees_r(GfxAabbTree *tree, int totalTreesUsed)
{
    const GfxSurface *surf;
    int surfIndex;
    int childIndex;

    childIndex = totalTreesUsed; // stand-in: an early copy makes c2 reuse totalTreesUsed's stack home for childIndex, as retail
    assert( tree );
    assert( rgl.aabbTrees );
    ClearBounds(tree->mins, tree->maxs);
    if (!tree->childCount)
    {
        surf = &s_world.surfaces[tree->startSurfIndex];
        for (surfIndex = 0; surfIndex < tree->surfaceCount; ++surfIndex, ++surf)
            ExpandBounds(surf->tris->bounds[0], surf->tris->bounds[1], tree->mins, tree->maxs);
        return totalTreesUsed;
    }
    tree->children = &rgl.aabbTrees[totalTreesUsed];




    assert( tree->children[0].startSurfIndex == tree->startSurfIndex );
    totalTreesUsed += tree->childCount;
    for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
    {
        totalTreesUsed = R_FinishLoadingAabbTrees_r(&tree->children[childIndex], totalTreesUsed);
        ExpandBounds(tree->children[childIndex].mins, tree->children[childIndex].maxs, tree->mins, tree->maxs);
    }
    return totalTreesUsed;
}






static void R_LoadAabbTrees(GfxBspLoad *load)
{
    const DiskGfxAabbTree *in;
    GfxAabbTree *out;
    int count, index, surfaceCount;

    assert( load );
    count = R_GetLumpElemCount(load, 22, sizeof(DiskGfxAabbTree));
    in = (const DiskGfxAabbTree *)(load->fileBase + load->header->lumps[22].fileofs);
    out = (GfxAabbTree *)Hunk_AllocInternal(count * sizeof(GfxAabbTree));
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








// Retail 10003f90: lump 23; portals hold an index until R_LoadPortals.
static void R_LoadCells(GfxBspLoad *load)
{
    const DiskGfxCell *in;
    GfxCell *out;
    int count, cellIndex, elemCount;

    assert( load );
    count = R_GetLumpElemCount(load, 23, sizeof(DiskGfxCell));
    in = (const DiskGfxCell *)(load->fileBase + load->header->lumps[23].fileofs);
    out = (GfxCell *)Hunk_AllocInternal(count * sizeof(GfxCell));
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








        sanity( out[cellIndex].modelRefs == NULL );
    }
}


// Retail 10004080: lump 17, Kisak name.
static void R_LoadPortalVerts(GfxBspLoad *load)
{
    const vec3_t *in;
    vec3_t *out;
    int count, index;

    assert( load );
    count = R_GetLumpElemCount(load, 17, sizeof(vec3_t));
    in = (const vec3_t *)(load->fileBase + load->header->lumps[17].fileofs);
    out = (vec3_t *)Hunk_AllocInternal(count * sizeof(vec3_t));
    rgl.portalVerts = out;
    for (index = 0; index < count; ++index)
    {
        out[index][0] = LITTLE_FLOAT(in[index][0]);
        out[index][1] = LITTLE_FLOAT(in[index][1]);
        out[index][2] = LITTLE_FLOAT(in[index][2]);
    }
}

void PerpendicularVector(const vec3_t src, vec3_t dst);





// Retail 10004170: lump 24, then cell portal indices become pointers.
static void R_LoadPortals(GfxBspLoad *load)
{
    const DiskGfxPortal *in;
    GfxPortal *out;
    const float *plane;
    int count, index;
    assert( load );
    count = R_GetLumpElemCount(load, 24, sizeof(DiskGfxPortal));
    in = (const DiskGfxPortal *)(load->fileBase + load->header->lumps[24].fileofs);
    out = (GfxPortal *)Hunk_AllocInternal(count * sizeof(GfxPortal));


    assert( s_world.cells );
    for (index = 0; index < count; ++index)
    {
        plane = (const float *)CM_GetPlaneNum(LittleLong(in[index].planeIndex));
        VectorCopy(plane, out[index].plane.coeffs); out[index].plane.coeffs[3] = -plane[3];
        R_SetDpvsPlaneSides(&out[index].plane);
        out[index].cell = &s_world.cells[LittleLong(in[index].cellIndex)];


        assert( rgl.portalVerts );
        out[index].vertices = &rgl.portalVerts[LittleLong(in[index].firstPortalVertex)];
        out[index].vertexCount = (byte)LittleLong(in[index].portalVertexCount);
        out[index].hullPointCount = 0;
        out[index].hullPoints = 0;
        PerpendicularVector(plane, out[index].hullAxis[0]);
        Vec3Cross(plane, out[index].hullAxis[0], out[index].hullAxis[1]);
    }
    for (index = 0; index < s_world.cellCount; ++index)
        s_world.cells[index].portals = s_world.cells[index].portalCount ? &out[(int)s_world.cells[index].portals / (int)sizeof(GfxPortal)] : NULL;
}






static void R_LoadCullGroups(GfxBspLoad *load)
{
    const DiskGfxCullGroup *in;
    GfxCullGroup *out;
    int count, groupIndex, axis, surfaceCount;

    assert( load );
    count = R_GetLumpElemCount(load, 10, sizeof(DiskGfxCullGroup));
    in = (const DiskGfxCullGroup *)(load->fileBase + load->header->lumps[10].fileofs);
    out = (GfxCullGroup *)Hunk_AllocInternal(count * sizeof(GfxCullGroup));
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





// Retail 100043d0: lump 11, Kisak name.
static void R_LoadCullGroupIndices(GfxBspLoad *load)
{
    const int *in;
    int *out;
    int indexCount, index;

    assert( load );
    indexCount = R_GetLumpElemCount(load, 11, 4);
    in = (const int *)(load->fileBase + load->header->lumps[11].fileofs);
    out = (int *)Hunk_AllocInternal(indexCount * 4);
    rgl.cullGroupIndices = out;



    assert( !indexCount || s_world.cullGroups );
    for (index = 0; index < indexCount; ++index)
        out[index] = LittleLong(in[index]);
}















// Retail 10004430: lumps 18-20, planes come from the collision map.
static void R_LoadOccluders(GfxBspLoad *load)
{
    const DiskGfxOccluder *in;
    const int *planeIndices;
    const DiskGfxOccluderEdge *inEdges;
    GfxOccluder *occluders;
    DpvsPlane *planes;
    GfxOccluderEdge *edges;
    const float *plane;
    int occluderCount, planeIndexCount, edgeCount, occluderIndex, planeIndex, edgeIndex, firstPlane;
    assert( load );
    occluderCount = R_GetLumpElemCount(load, 18, sizeof(DiskGfxOccluder));
    in = (const DiskGfxOccluder *)(load->fileBase + load->header->lumps[18].fileofs);
    occluders = (GfxOccluder *)Hunk_AllocInternal(occluderCount * sizeof(GfxOccluder));
    planeIndexCount = R_GetLumpElemCount(load, 19, 4);
    planeIndices = (const int *)(load->fileBase + load->header->lumps[19].fileofs);
    planes = (DpvsPlane *)Hunk_AllocInternal(planeIndexCount * sizeof(DpvsPlane));
    edgeCount = R_GetLumpElemCount(load, 20, sizeof(DiskGfxOccluderEdge));
    inEdges = (const DiskGfxOccluderEdge *)(load->fileBase + load->header->lumps[20].fileofs);
    edges = (GfxOccluderEdge *)Hunk_AllocInternal(edgeCount * sizeof(GfxOccluderEdge));
    rgl.occluders = occluders;
    for (occluderIndex = 0; occluderIndex < occluderCount; ++occluderIndex)
    {
        occluders[occluderIndex].planeCount = LittleShort(in[occluderIndex].planeCount);
        firstPlane = LittleLong(in[occluderIndex].firstPlane);
        occluders[occluderIndex].planes = &planes[firstPlane];










        assert( firstPlane + occluders[occluderIndex].planeCount <= planeIndexCount );
        for (planeIndex = 0; planeIndex < occluders[occluderIndex].planeCount; ++planeIndex)
        {
            plane = (const float *)CM_GetPlaneNum(LittleLong(planeIndices[firstPlane + planeIndex]));
            VectorCopy(plane, occluders[occluderIndex].planes[planeIndex].coeffs);
            occluders[occluderIndex].planes[planeIndex].coeffs[3] = -plane[3];
            R_SetDpvsPlaneSides(&occluders[occluderIndex].planes[planeIndex]);
        }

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






// Retail 10004670: lump 21 holds short occluder indices.
static void R_LoadOccluderIndices(GfxBspLoad *load)
{
    const unsigned short *in;
    GfxOccluder **out;
    int count, index;
    assert( load );
    count = R_GetLumpElemCount(load, 21, 2);
    in = (const unsigned short *)(load->fileBase + load->header->lumps[21].fileofs);
    out = (GfxOccluder **)Hunk_AllocInternal(count * 4);
    rgl.occluderIndices = out;



    assert( !count || rgl.occluders );
    for (index = 0; index < count; ++index)
        out[index] = &rgl.occluders[LittleShort(in[index])];
}

static void R_SetParentAndCell_r(BspNodeA *node, BspNodeA *parent)
{
    node->parent = parent;
    if (node->childCount != -1)
        return;
    R_SetParentAndCell_r(node->children[0], node);
    R_SetParentAndCell_r(node->children[1], node);
    node->leafIndex = -2;
    if (node->children[0]->leafIndex == node->children[1]->leafIndex)
        node->leafIndex = node->children[0]->leafIndex;
}









// Retail 10004730: nodes (lump 25) then leafs (lump 26), 36 bytes each.
static void R_LoadNodesAndLeafs(GfxBspLoad *load)
{
    const int *inNode;
    const DiskLeaf *inLeaf;
    BspNodeA *out;
    int nodeCount, leafCount, index, side, child;

    assert( load );
    nodeCount = R_GetLumpElemCount(load, 25, 36);
    inNode = (const int *)(load->fileBase + load->header->lumps[25].fileofs);
    leafCount = R_GetLumpElemCount(load, 26, sizeof(DiskLeaf));
    inLeaf = (const DiskLeaf *)(load->fileBase + load->header->lumps[26].fileofs);
    s_world.nodeCount = nodeCount + leafCount;
    out = (BspNodeA *)Hunk_AllocInternal((nodeCount + leafCount) * sizeof(BspNodeA));
    s_world.nodes = (mnode_t *)out;
    for (index = 0; index < nodeCount; ++index, inNode += 9, ++out)
    {
        out->plane = CM_GetPlaneNum(LittleLong(inNode[0]));
        out->childCount = -1;
        for (side = 0; side < 2; ++side)
        {
            child = LittleLong(inNode[1 + side]);
            if (child >= 0)
                out->children[side] = &((BspNodeA *)s_world.nodes)[child];
            else
                out->children[side] = &((BspNodeA *)s_world.nodes)[nodeCount - 1 - child];
        }
    }
    for (index = 0; index < leafCount; ++index, ++inLeaf, ++out)
    {
        out->leafIndex = LittleLong(inLeaf->cellNum);
        out->cluster = LittleLong(inLeaf->cluster);
    }
    R_SetParentAndCell_r((BspNodeA *)s_world.nodes, 0);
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









// Retail 10004890: load every BSP lump into s_world.
GfxWorld *R_LoadWorldInternal(const char *name)
{
    GfxBspLoad load;
    char baseName[64];
    const char *skip;
    const char *p;
    memset(&s_world, 0, sizeof(s_world));
    memset(&rgl, 0, sizeof(rgl));
    load.header = Com_GetBsp(&load.fileSize, &s_world.checksum);
    sanity( load.header );
    load.fileBase = (const byte *)load.header;

    s_world.name = (const char *)Hunk_AllocInternal(strlen(name) + 1);
    strcpy((char *)s_world.name, name);
    I_strncpyz(baseName, Com_SkipPath(s_world.name), sizeof(baseName));







    Com_StripExtension(baseName, baseName);
    s_world.baseName = (const char *)Hunk_AllocInternal(strlen(baseName) + 1);
    strcpy((char *)s_world.baseName, baseName);

    R_LoadStep("materials");
    R_LoadMaterials(&load);
    R_LoadStep("sun settings");
    R_LoadSunSettings(&load);
    R_LoadStep("lightmaps");
    R_LoadLightmaps(&load);
    R_LoadStep("lightgrid coefficients");
    R_LoadLightGridColors(&load);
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
static void R_SetSunLightVectors(GfxLight *light, const vec3_t sunColor, const vec3_t ambient, const vec3_t sunDirection)
{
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
