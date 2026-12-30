#include "r_local.h"
#include "gfx.h"
#include "rb_backend.h"
#include "rb_tess.h"
#include <math.h>
#include <stddef.h>
#pragma intrinsic(sin)

extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern GfxBackEndData *backEndData;
extern const dvar_t *r_rendererInUse;
#ifndef GFX_TOOLS
void RB_TessOverflow();
#endif
void RB_DrawLines3D(int count, int width, const GfxPointVertex *vertices, bool depthTest);
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *origin,
    const float *xStep, const float *yStep, unsigned int color);
void RB_Set3D();
void RB_EndSurface();
void RB_BeginSurface(const Material *material, int technique, int lightmap);
void R_AddDebugString(DebugGlobals *debug, const float *origin, const float *color,
    float scale, const char *text);

void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);

static int RB_AddDebugLine(const float *start, const float *end, const float *color,
    bool depthTest, int vertCount, int vertLimit, GfxPointVertex *verts)
{
    if (vertCount + 2 > vertLimit)
    {
        RB_DrawLines3D(vertCount / 2, 1, verts, depthTest);
        vertCount = 0;
    }
    R_ConvertColorToBytes(color, verts[vertCount].color);
    memcpy(verts[vertCount + 1].color, verts[vertCount].color, 4);
    VectorCopy(start, verts[vertCount].xyz);
    VectorCopy(end, verts[vertCount + 1].xyz);
    return vertCount + 2;
}

TOOLS_STATIC int RB_EndDebugLines(bool depthTest, int count, const GfxPointVertex *vertices)
{
    if (count)
        RB_DrawLines3D(count, 1, vertices, depthTest);
    return 0;
}

static void RB_SetDebugVertex(const float *xyz, GfxColor color, int index) // original name unknown
{
    if (r_rendererInUse->current.integer == 2)
    {
        VectorCopy(xyz, ((GfxVertexDx7 *)tess.verts)[index].xyz);
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.verts)[index].color = color;
        Vector2Set(((GfxVertexDx7 *)tess.verts)[index].texCoord, 0.0f, 0.0f);
    }
    else
    {
        VectorCopy(xyz, ((GfxVertex *)tess.verts)[index].xyzw);
        ((GfxVertex *)tess.verts)[index].xyzw[3] = 1.0f;
        VectorSet(((GfxVertex *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.verts)[index].color = color;
        VectorSet(((GfxVertex *)tess.verts)[index].binormal, 0.0f, 1.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].tangent, 1.0f, 0.0f, 0.0f);
        Vector2Set(((GfxVertex *)tess.verts)[index].texCoord, 0.0f, 0.0f);
    }
}

static void RB_DrawPolyInteriors()
{
    const GfxDebugPoly *poly;
    const vec3_t *vertices;
    GfxColor color;
    int polyIndex;
    int vertIndex;

    assert( backEndData->debugGlobals.polyCount > 0 );
    RB_BeginSurface(rgp.whiteMaterial, TECHNIQUE_UNLIT, 0);
    for (polyIndex = 0; polyIndex < backEndData->debugGlobals.polyCount; ++polyIndex)
    {
        poly = &backEndData->debugGlobals.polys[polyIndex];
        vertices = &backEndData->debugGlobals.verts[poly->firstVert];
        R_ConvertColorToBytes(poly->color, color.array);
        RB_CHECK_OVERFLOW(poly->vertCount, (poly->vertCount - 2) * 3);
        for (vertIndex = 0; vertIndex < poly->vertCount; ++vertIndex)
            RB_SetDebugVertex(vertices[vertIndex], color, tess.vertexCount + vertIndex);
        for (vertIndex = 2; vertIndex < poly->vertCount; ++vertIndex)
        {
            tess.indices[tess.indexCount] = (unsigned short)tess.vertexCount;
            tess.indices[tess.indexCount + 1] = (unsigned short)(vertIndex + tess.vertexCount);
            tess.indices[tess.indexCount + 2] = (unsigned short)(vertIndex + tess.vertexCount - 1);
            tess.indexCount += 3;
        }
        tess.vertexCount += poly->vertCount;
    }
    RB_EndSurface();
}

static void RB_DrawPolyOutlines()
{
#line 121
    assert( backEndData->debugGlobals.polyCount > 0 );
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


TOOLS_STATIC void RB_DrawDebugPolys()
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

static void RB_DrawDebugLines(trDebugLine_t *lines, int lineCount)
{
    if (!lineCount)
        return;
    if (backEnd.projection2D)
        RB_Set3D();
    GfxPointVertex *vertices = (GfxPointVertex *)ri.Z_MallocInternal(0xaa50);
    bool depthTest = lines[0].depthTest != 0;
    int vertexCount = 0;
    for (int index = 0; index < lineCount; ++index)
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

static void RB_DrawDebugStrings(trDebugString_t *strings, int stringCount)
{
    if (!stringCount)
        return;
    if (backEnd.projection2D)
        RB_Set3D();
    for (int index = 0; index < stringCount; ++index)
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

static void RB_DrawDebugPlumes(const GfxViewParms *view) // original name unknown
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

void RB_DrawDebug(const GfxViewParms *viewParms)
{
#line 254
    assert( viewParms );
    RB_DrawDebugPlumes(viewParms);
    RB_DrawDebugPolys();
    RB_DrawDebugLines(backEndData->debugGlobals.lines, backEndData->debugGlobals.lineCount);
    RB_DrawDebugLines(backEndData->debugGlobals.externLines, backEndData->debugGlobals.externLineCount);
    backEndData->debugGlobals.lineCount = 0;
    RB_DrawDebugStrings(backEndData->debugGlobals.strings, backEndData->debugGlobals.stringCount);
    RB_DrawDebugStrings(backEndData->debugGlobals.externStrings, backEndData->debugGlobals.externStringCount);
}

int marker_rb_debug;
