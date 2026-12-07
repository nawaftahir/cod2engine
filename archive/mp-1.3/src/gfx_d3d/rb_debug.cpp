// Debug drawing; PC instructions pinned in proof/nov02_debug_render_primary.asm.
#include "gfx.h"
#include "rb_tess.h"
#include <math.h>
#include <stddef.h>
#pragma intrinsic(sin)

extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern GfxBackEndData *backEndData;
extern const dvar_t *r_rendererInUse;
void RB_DrawLines3D(int count, int width, const GfxPointVertex *vertices, bool depthTest);
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *origin,
    const float *xStep, const float *yStep, unsigned int color);
void RB_Set3D();
void RB_EndSurface();
void RB_BeginSurface(const Material *material, int technique, int lightmap);
void RB_TessOverflow();
void R_AddDebugString(DebugGlobals *debug, const float *origin, const float *color,
    float scale, const char *text);

typedef char debugDrawLayoutCheck[(sizeof(GfxPointVertex) == 16
    && sizeof(trDebugLine_t) == 44 && offsetof(trDebugLine_t, depthTest) == 40
    && sizeof(trDebugString_t) == 128 && offsetof(trDebugString_t, text) == 32
    && sizeof(GfxDebugPlume) == 40 && offsetof(GfxBackEndData, debugGlobals) == (GFX_VERSION >= 13 ? 0x249d20 : 0x249d18)
    && sizeof(GfxVertex) == 64 && sizeof(GfxVertexDx7) == 36) ? 1 : -1];

void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);

// Retail 10034010: null means white; non-null color truncates in BGRA order.
static int RB_AddDebugLine(const float *start, const float *end, const float *color,
    bool depthTest, int count, int limit, GfxPointVertex *vertices)
{
    if (count + 2 > limit)
    {
        RB_DrawLines3D(count / 2, 1, vertices, depthTest);
        count = 0;
    }
    R_ConvertColorToBytes(color, vertices[count].color);
    memcpy(vertices[count + 1].color, vertices[count].color, 4);
    VectorCopy(start, vertices[count].xyz);
    VectorCopy(end, vertices[count + 1].xyz);
    return count + 2;
}

int RB_EndDebugLines(bool depthTest, int count, const GfxPointVertex *vertices)
{
    if (count)
        RB_DrawLines3D(count, 1, vertices, depthTest);
    return 0;
}

// Retail 100340f0: the two physical vertex formats keep the same debug frame.
static void RB_SetDebugVertex(int index, const float *xyz, GfxColor color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        VectorCopy(xyz, ((GfxVertexDx7 *)tess.vertexData)[index].xyz);
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.vertexData)[index].color = color;
        Vector2Set(((GfxVertexDx7 *)tess.vertexData)[index].texCoord, 0.0f, 0.0f);
    }
    else
    {
        VectorCopy(xyz, ((GfxVertex *)tess.vertexData)[index].xyzw);
        ((GfxVertex *)tess.vertexData)[index].xyzw[3] = 1.0f;
        VectorSet(((GfxVertex *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.vertexData)[index].color = color;
        VectorSet(((GfxVertex *)tess.vertexData)[index].binormal, 0.0f, 1.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].tangent, 1.0f, 0.0f, 0.0f);
        Vector2Set(((GfxVertex *)tess.vertexData)[index].texCoord, 0.0f, 0.0f);
    }
}

// Retail 100341d0: fan winding is first/current/previous, with live counters.
static void RB_DrawPolyInteriors()
{
    RB_BeginSurface(rgp.whiteMaterial, 3, 0);
    for (int index = 0; index < backEndData->debugGlobals.polyCount; ++index)
    {
        GfxDebugPoly *poly = &backEndData->debugGlobals.polys[index];
        vec3_t *vertices = &backEndData->debugGlobals.verts[poly->firstVert];
        GfxColor color;
        R_ConvertColorToBytes(poly->color, color.array);
        if (poly->vertCount + tess.vertexCount > 5450
            || tess.indexCount + (poly->vertCount - 2) * 3 > 0x100000)
            RB_TessOverflow();
        for (int vertex = 0; vertex < poly->vertCount; ++vertex)
            RB_SetDebugVertex(tess.vertexCount + vertex, vertices[vertex], color);
        for (int vertex = 2; vertex < poly->vertCount; ++vertex)
        {
            tess.indices[tess.indexCount] = (unsigned short)tess.vertexCount;
            tess.indices[tess.indexCount + 1] = (unsigned short)(vertex + tess.vertexCount);
            tess.indices[tess.indexCount + 2] = (unsigned short)(vertex + tess.vertexCount - 1);
            tess.indexCount += 3;
        }
        tess.vertexCount += poly->vertCount;
    }
    RB_EndSurface();
}

// Retail 100343d0: outlines use white, not the polygon fill color.
static void RB_DrawPolyOutlines()
{
    GfxPointVertex *vertices = (GfxPointVertex *)ri.Z_MallocInternal(0xaa50);
    int count = 0;
    for (int index = 0; index < backEndData->debugGlobals.polyCount; ++index)
    {
        GfxDebugPoly *poly = &backEndData->debugGlobals.polys[index];
        vec3_t *points = &backEndData->debugGlobals.verts[poly->firstVert];
        int previous = poly->vertCount - 1;
        for (int vertex = 0; vertex < poly->vertCount; ++vertex)
        {
            count = RB_AddDebugLine(points[previous], points[vertex], poly->color, false, count, 2725, vertices);
            previous = vertex;
        }
    }
    RB_EndDebugLines(false, count / 2, vertices);
    ri.Z_FreeInternal(vertices);
}

// Mac name; Retail 100344c0/58, inlined into RB_DrawDebug.
void RB_DrawDebugPolys()
{
    if (backEndData->debugGlobals.polyCount)
    {
        if (backEnd.projection2D)
            RB_Set3D();
        RB_DrawPolyInteriors();
        RB_DrawPolyOutlines();
        backEndData->debugGlobals.polyCount = 0;
    }
}

// Retail 10034500: flush whenever depth testing changes between lines.
static void RB_DrawDebugLines(trDebugLine_t *lines, int count)
{
    if (!count)
        return;
    if (backEnd.projection2D)
        RB_Set3D();
    GfxPointVertex *vertices = (GfxPointVertex *)ri.Z_MallocInternal(0xaa50);
    bool depthTest = lines[0].depthTest != 0;
    int vertexCount = 0;
    for (int index = 0; index < count; ++index)
    {
        bool nextDepthTest = lines[index].depthTest != 0;
        if (depthTest != nextDepthTest)
        {
            vertexCount = RB_EndDebugLines(depthTest, vertexCount / 2, vertices);
            depthTest = nextDepthTest;
        }
        vertexCount = RB_AddDebugLine(lines[index].start, lines[index].end,
            lines[index].color, depthTest, vertexCount, 2725, vertices);
    }
    RB_EndDebugLines(depthTest, vertexCount / 2, vertices);
    ri.Z_FreeInternal(vertices);
}

// Retail 100345e0: text uses the live backend camera, font and final counters.
static void RB_DrawDebugStrings(trDebugString_t *strings, int count)
{
    if (!count)
        return;
    if (backEnd.projection2D)
        RB_Set3D();
    for (int index = 0; index < count; ++index)
    {
        trDebugString_t *string = &strings[index];
        GfxColor color;
        R_ConvertColorToBytes(string->color, color.array);
        vec3_t xStep, yStep;
        VectorScale(backEnd.viewParms->axis[1], -string->scale, xStep);
        VectorScale(backEnd.viewParms->axis[2], -string->scale, yStep);
        RB_DrawTextInSpace(string->text, (Font_s *)backEnd.debugFont, string->xyz, xStep, yStep, color.packed);
    }
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
}

// Retail 10034700: expiration is inclusive and position oscillates sideways.
static void RB_DrawDebugPlumes(const GfxViewParms *view)
{
    for (int index = 0; index < backEndData->debugGlobals.plumeCount; ++index)
    {
        int elapsed = backEnd.sceneDef.time - backEndData->debugGlobals.plumes[index].startTime;
        if (elapsed < 0 || elapsed > backEndData->debugGlobals.plumes[index].duration)
            continue;
        backEndData->debugGlobals.plumes[index].color[3] = 1.0f;
        if (elapsed * 2 > backEndData->debugGlobals.plumes[index].duration)
            backEndData->debugGlobals.plumes[index].color[3] = 2.0f
                - (float)elapsed * 2.0f / backEndData->debugGlobals.plumes[index].duration;
        float shift = sin((float)elapsed * 0.012566371f + index) * 4.0f;
        vec3_t origin;
        VectorMA(backEndData->debugGlobals.plumes[index].origin, shift, view->axis[1], origin);
        origin[2] += (float)elapsed * 0.064f;
        R_AddDebugString(&backEndData->debugGlobals, origin,
            backEndData->debugGlobals.plumes[index].color, 0.5f,
            va("%i", backEndData->debugGlobals.plumes[index].score));
    }
}

// Retail 10034840: reload frame ownership after each callback group.
void RB_DrawDebug(const GfxViewParms *view)
{
    RB_DrawDebugPlumes(view);
    RB_DrawDebugPolys();
    RB_DrawDebugLines(backEndData->debugGlobals.lines, backEndData->debugGlobals.lineCount);
    RB_DrawDebugLines(backEndData->debugGlobals.externLines, backEndData->debugGlobals.externLineCount);
    backEndData->debugGlobals.lineCount = 0;
    RB_DrawDebugStrings(backEndData->debugGlobals.strings, backEndData->debugGlobals.stringCount);
    RB_DrawDebugStrings(backEndData->debugGlobals.externStrings, backEndData->debugGlobals.externStringCount);
}
