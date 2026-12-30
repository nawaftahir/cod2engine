#include "gfx.h"
#include <stddef.h>
#include <universal/com_math.h>

extern const dvar_t *r_vc_makelog;
extern const dvar_t *r_vc_showlog;
extern GfxBackEndData *backEndData;
struct VcLog { byte *log; int count; };
#define s_vc_log s_vc.log
#define s_vc_logCount s_vc.count
extern __declspec(align(128)) r_backEndGlobals_t backEnd;

// some original names unknown

#ifdef GFX_TOOLS
extern const vec3_t vec3_colorintensity;
#define RB_LightIntensity(color) DotProduct(color, vec3_colorintensity)
#else
#define RB_LightIntensity(color) (color)[2] * 0.114f + (color)[0] * 0.299f + (color)[1] * 0.587f
#endif
static const vec3_t gridBasisDirs[8] = {
    {0.0f, 0.0f, -1.0f},
    {0.942809045f, 0.0f, 0.333333343f},
    {-0.471404523f, 0.816496551f, 0.333333343f},
    {0.471404523f, 0.816496551f, 0.333333343f},
    {-0.471404523f, -0.816496551f, -0.333333343f},
    {0.471404523f, -0.816496551f, -0.333333343f},
    {-0.942809045f, 0.0f, -0.333333343f},
    {0.0f, 0.0f, 1.0f}
};

void Com_StripExtension(const char *in, char *out);

#ifdef GFX_TOOLS
VcLog s_vc = { 0, 0 };
#else
VcLog s_vc;
#endif

int R_CullPointAndRadius(const vec_t *origin, float radius,
    const DpvsPlane *planes, int planeCount);
void R_AddDebugString(DebugGlobals *debug, const float *origin, const float *color,
    float scale, const char *text);
float RB_GetLightingAtPoint(const GfxLightGrid *grid, const float *sampleOrigin, vec4_t *out);
#ifdef GFX_TOOLS
static bool RB_IsGridPointVisible(const GfxLightGridPoint *point, unsigned int corner,
    const float *pointOrigin, const float *sampleOrigin);
static const GfxLightGridPoint *RB_GetValidGridPoint(const GfxLightGrid *grid,
    int x, int y, int z, unsigned int corner, const float *sampleOrigin);
static bool RB_FindGridPoint(const GfxLightGrid *grid, int x, int y, int z, int *index);
static void RB_AccumulateGridColors(vec4_t *out, const GfxLightGridColors *colors, float weight);
static void RB_ScaleGridColors(vec4_t *out, float scale);
static void RB_DefaultGridColors(vec4_t *out);
static bool RB_GetNearestGridColors(const GfxLightGrid *grid, int x, int y, int z,
    vec4_t *out, float *sunVisibility);
static bool RB_InsertGridVisLog(int index, unsigned short x, unsigned short y, unsigned short z);
static int RB_SortedHistoryEntry(int x, int y, int z, int insert);
static void RB_PackGridKey(int x, int y, int z, unsigned int *high, byte *low);
static Bool RB_MaterialUsesAmbientLighting(const Material *material);
static void RB_SetAmbientLight(D3DLIGHT9 *light, const float *color);
#else
extern const dvar_t *r_showMissingLightGrid;
extern const dvar_t *r_showLightGrid;
void R_AddDebugBox(DebugGlobals *debug, const float *mins, const float *maxs, const float *color);
#endif
void RB_SetupEntityLighting(const GfxEntity *entity, GfxEntityLighting *lighting);
static void RB_InterleaveLightColors(const float *colors, vec3_t *error);
static void RB_AverageLightColors(const float *colors, float *average);
static bool RB_FitDirectionalLight(int lightIndex, vec3_t *error, D3DLIGHT9 *lights);
static int RB_DeriveAmbientEntityLights(const float *colors, float sunVisibility,
    D3DLIGHT9 *lights, int maxLights);
static int RB_DeriveDirectionalEntityLights(const float *colors, float sunVisibility,
    D3DLIGHT9 *lights, int maxLights);
int RB_DeriveEntityLights(vec4_t *colorForDir, float sunVisibility,
    const Material *material, D3DLIGHT9 *lights, int maxLights);
static void R_LightVisHistoryFilename(const char *baseName, char *filename);
void RB_InitLightVisHistory(const char *bspName);
void RB_SaveLightVisHistory();

#ifndef GFX_TOOLS
void RB_DrawGridSampleBox(const float *origin) // original name unknown
{
    vec3_t mins, maxs;
    for (int axis = 0; axis < 3; ++axis)
        mins[axis] = origin[axis] - 0.5f;
    for (int axis = 0; axis < 3; ++axis)
        maxs[axis] = origin[axis] + 0.5f;
    R_AddDebugBox(&backEndData->debugGlobals, mins, maxs, colorBlue);
}

void RB_DrawGridCellBox(int x, int y, int z) // original name unknown
{
    vec3_t origin, mins, maxs;
    origin[0] = (float)(int)(((unsigned int)x - 4096U) << 5);
    origin[1] = (float)(int)(((unsigned int)y - 4096U) << 5);
    origin[2] = (float)(int)(((unsigned int)z - 2048U) << 6);
    VectorCopy(origin, mins);
    maxs[0] = origin[0] + 32.0f;
    maxs[1] = origin[1] + 32.0f;
    maxs[2] = origin[2] + 64.0f;
    R_AddDebugBox(&backEndData->debugGlobals, mins, maxs, colorWhite);
}

void RB_DrawGridPointBox(const float *origin, float radius, const float *color) // original name unknown
{
    vec3_t mins, maxs;
    for (int axis = 0; axis < 3; ++axis)
        mins[axis] = origin[axis] - radius;
    for (int axis = 0; axis < 3; ++axis)
        maxs[axis] = origin[axis] + radius;
    R_AddDebugBox(&backEndData->debugGlobals, mins, maxs, color);
}
#endif

bool RB_IsGridPointVisible(const GfxLightGridPoint *point, unsigned int corner, // original name unknown
    const float *pointOrigin, const float *sampleOrigin)
{
    vec3_t direction;
    vec3_t end;

    if (!(point->needsTrace & (1 << corner)))
    {
#ifndef GFX_TOOLS
        if (r_showLightGrid->current.enabled)
            RB_DrawGridPointBox(pointOrigin, 0.9f, colorGreen);
#endif
        return true;
    }
    VectorSubtract(sampleOrigin, pointOrigin, direction);
    Vec3Normalize(direction);
    VectorMA(pointOrigin, 0.01f, direction, end);
#ifndef GFX_TOOLS
    if (!CM_BoxSightTrace(0, sampleOrigin, end, vec3_origin, vec3_origin, 0, 0x2001))
    {
        if (r_showLightGrid->current.enabled)
            RB_DrawGridPointBox(pointOrigin, 1.0f, colorYellow);
        return true;
    }
    if (r_showLightGrid->current.enabled)
        RB_DrawGridPointBox(pointOrigin, 1.1f, colorRed);
    return false;
#else
    if (CM_BoxSightTrace(0, sampleOrigin, end, vec3_origin, vec3_origin, 0, 0x2001))
        return false;
    return true;
#endif
}

bool RB_InsertGridVisLog(int index, unsigned short x, unsigned short y, unsigned short z) // original name unknown
{
    if (s_vc_logCount >= 0x400000)
        return false;
    memmove(s_vc_log + (index + 1) * 6, s_vc_log + index * 6,
        (s_vc_logCount - index) * 6);
    byte *&log = s_vc_log;
    *(unsigned short *)&log[index * 6] = x;
    *(unsigned short *)&log[index * 6 + 2] = y;
    *(unsigned short *)&log[index * 6 + 4] = z;
    int &count = s_vc_logCount;
    ++count;
    return true;
}

int RB_SortedHistoryEntry(int x, int y, int z, int insert)
{
    const unsigned short *entry;
    int compare;
    int bot;
    int top;
    int middle;
    top = s_vc_logCount - 1;
    bot = 0;
    while (bot <= top)
    {
        middle = (bot + top) >> 1;
        entry = (const unsigned short *)(s_vc_log + middle * 6);
        compare = x - entry[0];
        if (!compare)
        {
            compare = y - entry[1];
            if (!compare)
            {
                compare = z - entry[2];
                if (!compare)
                    return middle;
            }
        }
        if (compare < 0)
            top = middle - 1;
        else
            bot = middle + 1;
    }
#line 190
    assert( bot == top + 1 );
    if (insert && RB_InsertGridVisLog(bot, x, y, z))
        return bot;
    return -1;
}

void RB_ShowLightVisCachePoints(const GfxViewParms *viewParms, const DpvsPlane *planes, int planeCount)
{
    int count;
    int centerX;
    int centerY;
    int centerZ;
    int x;
    int y;
    int z;
    int dx;
    int dy;
    int dz;
    vec3_t origin;

    if (!s_vc_log)
        return;
    count = r_vc_showlog->current.integer;
    if (count <= 0)
        return;
    centerX = I_fround(viewParms->origin[0] - -131072.0f) >> 5;
    centerY = I_fround(viewParms->origin[1] - -131072.0f) >> 5;
    centerZ = I_ffloor(viewParms->origin[2] - -131072.0f) >> 6;
    origin[0] = (float)((centerX - 4096) << 5);
    origin[1] = (float)((centerY - 4096) << 5);
    origin[2] = (float)((centerZ - 2048) << 6);
    for (dz = -1; dz <= 1; ++dz)
    {
        z = centerZ + dz;
        if (z < 0 || z << 6 > 0x80000)
            continue;
        for (dy = -count; dy <= count; ++dy)
        {
            y = centerY + dy;
            if (y < 0 || y << 5 > 0x80000)
                continue;
            for (dx = -count; dx <= count; ++dx)
            {
                x = centerX + dx;
                if (x < 0 || x << 5 > 0x80000)
                    continue;
                if (RB_SortedHistoryEntry(x, y, z, 0) >= 0)
                    continue;
                origin[0] = (float)((x - 4096) << 5);
                origin[1] = (float)((y - 4096) << 5);
                origin[2] = (float)((z - 2048) << 6);
                if (R_CullPointAndRadius(origin, 0.0f, planes, planeCount) != 2)
                    R_AddDebugString(&backEndData->debugGlobals, origin,
                        dz ? (dz == 1 ? colorGreen : colorYellow) : colorGreen, 1.0f, ".");
            }
        }
    }
}

// original name unknown
void RB_PackGridKey(int x, int y, int z, unsigned int *high, byte *low)
{
    *high = ((((x & ~3) << 11) | y) & ~3) << 8 | (z >> 2);
    *low = (((x << 2 | (y & 3)) << 2) | (z & 3)) << 2;
}

bool RB_FindGridPoint(const GfxLightGrid *grid, int x, int y, int z, int *index) // original name unknown
{
    unsigned int high;
    byte low;
    RB_PackGridKey(x, y, z, &high, &low);
    int bottom = 0;
    int top = grid->pointCount - 1;
    while (bottom <= top)
    {
        int middle = (top + bottom) >> 1;
        const GfxLightGridPoint *point = &grid->points[middle];
        int compare = (int)(point->xyzHighBits - high);
        if (!compare)
        {
            compare = (point->xyzLowBitsAndSunVisible - low) & ~1;
            if (!compare)
            {
                *index = middle;
                return true;
            }
        }
        if (compare < 0)
            bottom = middle + 1;
        else
            top = middle - 1;
    }
    *index = top;
    return false;
}

const GfxLightGridPoint *RB_GetValidGridPoint(const GfxLightGrid *grid, // original name unknown
    int x, int y, int z, unsigned int corner, const float *sampleOrigin)
{
    if (r_vc_makelog->current.integer)
        RB_SortedHistoryEntry(x, y, z, true);
    int index;
    if (!RB_FindGridPoint(grid, x, y, z, &index))
        return 0;
    vec3_t origin;
    origin[0] = (float)(int)(((unsigned int)x - 4096U) << 5);
    origin[1] = (float)(int)(((unsigned int)y - 4096U) << 5);
    origin[2] = (float)(int)(((unsigned int)z - 2048U) << 6);
    if (!RB_IsGridPointVisible(&grid->points[index], corner, origin, sampleOrigin))
        return 0;
    return &grid->points[index];
}

void RB_AccumulateGridColors(vec4_t *out, const GfxLightGridColors *colors, float weight) // original name unknown
{
    const unsigned char *src = &colors->rgb[0][0] + 2;
    weight = weight * (1.0f / 255.0f);
    float *dst = &out[0][0] + 2;
    for (int row = 3; row; row--)
    {
        dst[-2] = (float)src[-2] * weight + dst[-2];
        dst[-1] = (float)src[-1] * weight + dst[-1];
        dst[0] = (float)src[0] * weight + dst[0];
        dst[1] = (float)src[1] * weight + dst[1];
        dst[2] = (float)src[2] * weight + dst[2];
        dst[3] = (float)src[3] * weight + dst[3];
        dst[4] = (float)src[4] * weight + dst[4];
        dst[5] = (float)src[5] * weight + dst[5];
        dst += 8;
        src += 8;
    }
}

void RB_ScaleGridColors(vec4_t *out, float scale) // original name unknown
{
    out[0][0] *= scale; out[0][1] *= scale; out[0][2] *= scale; out[0][3] *= scale;
    out[1][0] *= scale; out[1][1] *= scale; out[1][2] *= scale; out[1][3] *= scale;
    out[2][0] *= scale; out[2][1] *= scale; out[2][2] *= scale; out[2][3] *= scale;
    out[3][0] *= scale; out[3][1] *= scale; out[3][2] *= scale; out[3][3] *= scale;
    out[4][0] *= scale; out[4][1] *= scale; out[4][2] *= scale; out[4][3] *= scale;
    out[5][0] *= scale; out[5][1] *= scale; out[5][2] *= scale; out[5][3] *= scale;
}

void RB_DefaultGridColors(vec4_t *out) // original name unknown
{
    Vector4Set(out[0], 0.0f, 1.0f, 0.0f, 1.0f);
    Vector4Set(out[1], 0.0f, 1.0f, 0.0f, 1.0f);
    Vector4Set(out[2], 0.0f, 0.0f, 1.0f, 1.0f);
    Vector4Set(out[3], 0.0f, 0.0f, 1.0f, 1.0f);
    Vector4Set(out[4], 0.0f, 0.0f, 0.0f, 0.0f);
    Vector4Set(out[5], 1.0f, 1.0f, 1.0f, 1.0f);
}

bool RB_GetNearestGridColors(const GfxLightGrid *lightGrid, int x, int y, int z, // original name unknown
    vec4_t *out, float *sunBrightness)
{
    int index;

#ifdef GFX_TOOLS
    if (!lightGrid->pointCount)
#else
    if ((rgp.world && r_showMissingLightGrid->current.enabled) || !lightGrid->pointCount)
#endif
        return false;
#line 396
    assertInt( lightGrid->pointCount > 0, lightGrid->pointCount );
    RB_FindGridPoint(lightGrid, x, y, z, &index);
    RB_AccumulateGridColors(out, &lightGrid->colors[lightGrid->points[index].colorsIndex], 1.0f);

#line 401
    assert( sunBrightness );
    if (lightGrid->points[index].xyzLowBitsAndSunVisible & 1)
        *sunBrightness = 1.0f;
    else
        *sunBrightness = 0.0f;
    return true;
}

float RB_GetLightingAtPoint(const GfxLightGrid *lightGrid, const float *samplePos, vec4_t *colorForDir)
{
    const GfxLightGridPoint *point;
    float weights[3][2];
    float curWeight;
    float maxWeight;
    float sunWeight;
    float scale;
    int cellX;
    int cellY;
    int cellZ;
    int corner;
    int x, y, z;
#line 428
    assert( lightGrid );
    cellX = (int)(samplePos[0] - -131072.0f) >> 5;
    weights[0][1] = (samplePos[0] - -131072.0f) * 0.03125f - cellX;
    weights[0][0] = 1.0f - weights[0][1];
    cellY = (int)(samplePos[1] - -131072.0f) >> 5;
    weights[1][1] = (samplePos[1] - -131072.0f) * 0.03125f - cellY;
    weights[1][0] = 1.0f - weights[1][1];
    cellZ = (int)(samplePos[2] - -131072.0f) >> 6;
    weights[2][1] = (samplePos[2] - -131072.0f) * 0.015625f - cellZ;
    weights[2][0] = 1.0f - weights[2][1];
#ifndef GFX_TOOLS
    if (r_showLightGrid->current.enabled)
    {
        RB_DrawGridCellBox(cellX, cellY, cellZ);
        RB_DrawGridSampleBox(samplePos);
    }
#endif
    memset(colorForDir, 0, 6 * sizeof(vec4_t));
    maxWeight = 0.0f;
    sunWeight = 0.0f;
    for (corner = 0; corner < 8; ++corner)
    {
        point = RB_GetValidGridPoint(lightGrid, cellX + (corner & 1), cellY + ((corner >> 1) & 1),
            cellZ + ((corner >> 2) & 1), corner, samplePos);
        if (!point)
            continue;
        curWeight = weights[0][corner & 1] * weights[1][(corner >> 1) & 1] * weights[2][(corner >> 2) & 1];

#line 468
        assertFloat( curWeight >= 0.0f, curWeight );
        maxWeight += curWeight;
        RB_AccumulateGridColors(colorForDir, &lightGrid->colors[point->colorsIndex], curWeight);
        if (point->xyzLowBitsAndSunVisible & 1)
            sunWeight += curWeight;
    }

#line 476
    assertFloat( maxWeight >= 0.0f, maxWeight );
    assertFloat( sunWeight >= 0.0f, sunWeight );
    if (maxWeight < 0.98f)
    {
        if (maxWeight == 0.0f)
        {
            x = cellX + (weights[0][1] > 0.5f);
            y = cellY + (weights[1][1] > 0.5f);
            z = cellZ + (weights[2][1] > 0.5f);
            if (!RB_GetNearestGridColors(lightGrid, x, y, z, colorForDir, &sunWeight))
                RB_DefaultGridColors(colorForDir);

#line 490
            assertFloat( sunWeight >= 0.0f, sunWeight );
        }
        else
        {
            scale = 1.0f / maxWeight;
            sunWeight *= scale;
#line 495
            assertFloat( sunWeight >= 0.0f, sunWeight );
            RB_ScaleGridColors(colorForDir, scale);
        }
    }
    return sunWeight;
}

void RB_SetupEntityLighting(const GfxEntity *ent, GfxEntityLighting *lighting)
{
    vec3_t origin;

#line 512
    assert( ent );
    assert( lighting->viewCount != backEnd.viewCount );
    lighting->viewCount = backEnd.viewCount;
    if (ent->renderFxFlags & 0x80)
    {
        VectorCopy(ent->lighting.origin, origin);
    }
    else
    {
        VectorCopy(ent->origin, origin);
        origin[2] += 4.0f;
    }
    lighting->sunVisibility = RB_GetLightingAtPoint(&rgp.world->lightGrid, origin, lighting->colorForDir);

#line 528
    assertFloat( lighting->sunVisibility >= 0.0f, lighting->sunVisibility );
}

static void RB_InterleaveLightColors(const float *colors, vec3_t *error) // original name unknown
{
    for (int i = 0; i < 8; ++i)
    {
        error[i][0] = colors[i];
        error[i][1] = colors[8 + i];
        error[i][2] = colors[16 + i];
    }
}

static void RB_AverageLightColors(const float *colors, float *average) // original name unknown
{
    VectorClear(average);
    for (int i = 0; i < 8; ++i)
    {
        average[0] += colors[i];
        average[1] += colors[8 + i];
        average[2] += colors[16 + i];
    }
    VectorScale(average, 0.125f, average);
}

static bool RB_FitDirectionalLight(int lightIndex, vec3_t *error, D3DLIGHT9 *lights) // original name unknown
{
    vec3_t direction;
    vec3_t diffuse;
    vec3_t ambient;
    float errorTotal;
    float remainingError;
    float totalSampleWeight;
    int i;

    VectorClear(direction);
    errorTotal = 0.0f;
    for (i = 0; i < 8; ++i)
    {
        const float *sample = error[i];
        float intensity = RB_LightIntensity(sample);
        VectorMA(direction, fabsf(intensity), gridBasisDirs[i], direction);
        errorTotal += intensity * intensity;
    }
    if (errorTotal < 0.0008f)
        return false;
    totalSampleWeight = 0.0f;
    Vec3Normalize(direction);
    VectorClear(diffuse);
    for (i = 0; i < 8; ++i)
    {
        float weight = DotProduct(gridBasisDirs[i], direction);
        if (weight <= 0.01f)
            continue;
        VectorMA(diffuse, weight, error[i], diffuse);
        totalSampleWeight += weight;
    }
#line 608
    assertFloat( totalSampleWeight >= 0.0f, totalSampleWeight );
    if (totalSampleWeight != 0.0f)
    {
        VectorScale(diffuse, 1.0f / totalSampleWeight, diffuse);
    }

    VectorClear(ambient);
    for (i = 0; i < 8; ++i)
    {
        float weight = DotProduct(gridBasisDirs[i], direction);
        if (weight > 0.0f)
            VectorMA(error[i], -weight, diffuse, error[i]);
        VectorAdd(ambient, error[i], ambient);
    }
    VectorScale(ambient, 0.125f, ambient);
    remainingError = 0.0f;
    for (i = 0; i < 8; ++i)
    {
        VectorSubtract(error[i], ambient, error[i]);
        const float *sample = error[i];
        float intensity = RB_LightIntensity(sample);
        remainingError += intensity * intensity;
    }
    if (errorTotal - remainingError < 0.020000001f)
        return false;
    lights[lightIndex].Ambient.r = ambient[0] * 0.5f;
    lights[lightIndex].Ambient.g = ambient[1] * 0.5f;
    D3DLIGHT9 *light = &lights[lightIndex];
    light->Type = D3DLIGHT_DIRECTIONAL;
    light->Ambient.b = ambient[2] * 0.5f;
    light->Diffuse.r = diffuse[0] * 0.5f;
    light->Diffuse.g = diffuse[1] * 0.5f;
    light->Diffuse.b = diffuse[2] * 0.5f;
    if (Vec3LengthSq(direction) < 0.001f * 0.001f)
    {
        sanity( Vec3LengthSq( diffuse ) < 0.01f * 0.01f );
        light->Direction.x = 0.0f;
        light->Direction.y = 0.0f;
        light->Direction.z = 1.0f;
    }
    else
    {
        light->Direction.x = -direction[0];
        light->Direction.y = -direction[1];
        light->Direction.z = -direction[2];
    }
    return true;
}

// original name unknown
Bool RB_MaterialUsesAmbientLighting(const Material *material)
{
    const MaterialTechnique *lightProbeSmodelCachedTechnique;

#line 664
    assert( material );
    assert( material->techniqueSet );
    lightProbeSmodelCachedTechnique = material->techniqueSet->techniques[15];
    if (!lightProbeSmodelCachedTechnique)
        return 0;

#line 672
    assert( lightProbeSmodelCachedTechnique->passCount > 0 );
    return lightProbeSmodelCachedTechnique->passArray.dx7[0].ambientLighting;
}

// original name unknown
void RB_SetAmbientLight(D3DLIGHT9 *light, const float *color)
{
#line 680
    assertFloat( color[0] >= 0.0f, color[0] );
    assertFloat( color[1] >= 0.0f, color[1] );
    assertFloat( color[2] >= 0.0f, color[2] );
    light->Type = D3DLIGHT_DIRECTIONAL;
    light->Ambient.r = color[0] * 0.5f;
    light->Ambient.g = color[1] * 0.5f;
    light->Ambient.b = color[2] * 0.5f;

    sanity( light->Diffuse.r == 0.0f );
    sanity( light->Diffuse.g == 0.0f );
    sanity( light->Diffuse.b == 0.0f );
    sanity( light->Direction.x == 0.0f );
    sanity( light->Direction.y == 0.0f );
    light->Direction.z = 1.0f;
}

static int RB_DeriveAmbientEntityLights(const float *colors, float sunVisibility, // original name unknown
    D3DLIGHT9 *lights, int maxLights)
{
    vec3_t average;

#line 704
    assert( rgp.world );
    memset(lights, 0, maxLights * sizeof(*lights));
    RB_AverageLightColors(colors, average);
    RB_SetAmbientLight(&lights[0], average);

#line 713
    assertFloat( sunVisibility >= 0.0f, sunVisibility );
    average[0] = sunVisibility * rgp.world->sunLight.color[0] + rgp.world->sunLight.u.dir.ambientColor[0];
    average[1] = sunVisibility * rgp.world->sunLight.color[1] + rgp.world->sunLight.u.dir.ambientColor[1];
    average[2] = sunVisibility * rgp.world->sunLight.color[2] + rgp.world->sunLight.u.dir.ambientColor[2];
    RB_SetAmbientLight(&lights[1], average);
    return 2;
}

static int RB_DeriveDirectionalEntityLights(const float *colors, float sunVisibility, // original name unknown
    D3DLIGHT9 *lights, int maxLights)
{
    vec3_t error[8];
    int lightCount;

#line 728
    assert( rgp.world );
    memset(lights, 0, maxLights * sizeof(*lights));
    lightCount = 0;
    RB_InterleaveLightColors(colors, error);
    for (; lightCount + 1 < maxLights; ++lightCount)
        if (!RB_FitDirectionalLight(lightCount, error, lights))
            break;

#line 737
    assertFloat( sunVisibility >= 0.0f, sunVisibility );
    lights[lightCount].Type = D3DLIGHT_DIRECTIONAL;
    D3DLIGHT9 *light = &lights[lightCount];
    light->Ambient.r = rgp.world->sunLight.u.dir.ambientColor[0] * 0.5f;
    light->Ambient.g = rgp.world->sunLight.u.dir.ambientColor[1] * 0.5f;
    light->Ambient.b = rgp.world->sunLight.u.dir.ambientColor[2] * 0.5f;
    light->Diffuse.r = sunVisibility * rgp.world->sunLight.color[0] * 0.5f;
    light->Diffuse.g = sunVisibility * rgp.world->sunLight.color[1] * 0.5f;
    light->Diffuse.b = sunVisibility * rgp.world->sunLight.color[2] * 0.5f;
    light->Direction.x = -rgp.world->sunLight.position[0];
    light->Direction.y = -rgp.world->sunLight.position[1];
    light->Direction.z = -rgp.world->sunLight.position[2];
    return lightCount + 1;
}

int RB_DeriveEntityLights(vec4_t *colorForDir, float sunVisibility,
    const Material *material, D3DLIGHT9 *lights, int maxLights)
{
#ifndef GFX_TOOLS
    const MaterialTechnique *technique = material->techniqueSet->techniques[15];
    if (technique && technique->passArray.dx7[0].ambientLighting)
#else
    if (RB_MaterialUsesAmbientLighting(material))
#endif
        return RB_DeriveAmbientEntityLights((float *)colorForDir, sunVisibility, lights, maxLights);
    return RB_DeriveDirectionalEntityLights((float *)colorForDir, sunVisibility, lights, maxLights);
}

#ifdef GFX_TOOLS
#define LIGHT_LOG_ERROR ""
#else
#define LIGHT_LOG_ERROR "\x15"
#endif

static void R_LightVisHistoryFilename(const char *bspName, char *filename)
{
#line 768
    assert( bspName );
    Com_StripExtension(bspName, filename);
    if (strlen(filename) + 5 >= 64)
        Com_Error(ERR_DROP, LIGHT_LOG_ERROR "light grid log filename '%s.grid' is too long\n", filename);
    strcat(filename, ".grid");
}

void RB_InitLightVisHistory(const char *bspName)
{
    char filename[64];
    void *buffer;
    s_vc_log = NULL;
    s_vc_logCount = 0;
    if (!r_vc_makelog->current.integer)
        return;
    s_vc_log = (byte *)Z_MallocInternal(0x1800000);
    if (r_vc_makelog->current.integer != 2)
        return;
    R_LightVisHistoryFilename(bspName, filename);
    int fileLength = FS_ReadFile(filename, &buffer);
    if (fileLength < 0)
        return;
    if ((unsigned int)fileLength % 6 == 0)
    {
        if ((unsigned int)fileLength > 0x1800000)
            fileLength = 0x1800000;
        memcpy(s_vc_log, buffer, fileLength);
        s_vc_logCount = (unsigned int)fileLength / 6;
    }
    FS_FreeFile(buffer);
}

void RB_SaveLightVisHistory()
{
    char filename[64];
    if (!s_vc_log || !rgp.world)
        return;
    R_LightVisHistoryFilename(rgp.world->name, filename);
    FS_WriteFile(filename, s_vc_log, s_vc_logCount * 6);
    Z_FreeInternal(s_vc_log);
    memset(&s_vc, 0, sizeof(s_vc));
}

int marker_rb_light;
