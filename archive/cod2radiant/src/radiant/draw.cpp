#include "stdafx.h"
#include "../src/universal/g_vehicle_path.h"

#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "refexport.h"



#line 10

int Draw_AddPoint(const float *pos, const void *color, int width, int vertCount, int maxVertCount, GfxPointVertex *verts)
{
    OrientationPosToWorld(&g_qeglobals.d_orient, pos, verts[vertCount].xyz);
    *(unsigned int *)verts[vertCount].color = *(const unsigned int *)color;
    if (++vertCount == maxVertCount)
    {
        re.DrawPoints(vertCount, width, verts);
        vertCount = 0;
    }
    return vertCount;
}
int Draw_FlushPoints(int vertCount, int width, GfxPointVertex *verts)
{
    if (vertCount) re.DrawPoints(vertCount, width, verts);
    return 0;
}

#line 31
int R_Add3DLine(GfxPointVertex *verts, const float *p1, const float *p2, const void *color, int width, int vertCount, int maxVertCount)
{
    assert(vertCount >= 0);
    assert((vertCount & 1) == 0);
    assert(maxVertCount >= 2);
    if (vertCount + 2 > maxVertCount)
    {
        re.AddLines(vertCount / 2, width, verts);
        vertCount = 0;
    }
    GfxPointVertex *out = &verts[vertCount];
    OrientationPosToWorld(&g_qeglobals.d_orient, p1, out[0].xyz);
    OrientationPosToWorld(&g_qeglobals.d_orient, p2, out[1].xyz);
    *(unsigned int *)out[0].color = *(const unsigned int *)color;
    *(unsigned int *)out[1].color = *(const unsigned int *)color;
    return vertCount + 2;
}

int Draw_AddLine2D(float p1x, float p1y, float p2x, float p2y, const void *color, int width, int vertCount, int maxVertCount, GfxPointVertex *verts)
{
    float pt1[3];
    float pt2[3];

    pt1[0] = p1x;
    pt1[1] = p1y;
    pt1[2] = 0.0f;
    pt2[0] = p2x;
    pt2[1] = p2y;
    pt2[2] = 0.0f;
    return R_Add3DLine(verts, pt1, pt2, color, width, vertCount, maxVertCount);
}

int Draw_FlushLines(int vertCount, int width, GfxPointVertex *verts)
{
    if (vertCount)
    {
        re.AddLines(vertCount / 2, width, verts);
    }
    return 0;
}




extern const float colorLtGreen[4];
extern const float colorLtBlue[4];




// 0x0040bff0 (259 B): draw the event points that are not near another point
void Patch_FindSelectedArrayPoint()
{
    GfxPointVertex verts[0x552];
    unsigned int color;
    int vertCount = 0;

    if (g_qeglobals.d_select_mode != 4 && g_qeglobals.d_select_mode != 5)
        return;
    re.ColorToBytes(colorLtGreen, &color);
    for (int i = 0; i < g_qeglobals.d_numPatchPoints; i++)
    {
        if (PatchPoints2_Find(g_qeglobals.d_patchPoints[i]) < 0)
        {
            vertCount = Draw_AddPoint(g_qeglobals.d_patchPoints[i], &color, 6, vertCount, 0x552, verts);
        }
    }
    Draw_FlushPoints(vertCount, 6, verts);
}

// 0x0040c100 (259 B): draw the event points that are near another point
void Draw_PatchSelectPointsSelected()
{
    GfxPointVertex verts[0x552];
    unsigned int color;
    int vertCount = 0;

    if (g_qeglobals.d_select_mode != 4 && g_qeglobals.d_select_mode != 5)
        return;
    re.ColorToBytes(colorLtBlue, &color);
    for (int i = 0; i < g_qeglobals.d_numPatchPoints; i++)
    {
        if (PatchPoints2_Find(g_qeglobals.d_patchPoints[i]) >= 0)
        {
            vertCount = Draw_AddPoint(g_qeglobals.d_patchPoints[i], &color, 6, vertCount, 0x552, verts);
        }
    }
    Draw_FlushPoints(vertCount, 6, verts);
}

extern const float colorGreen[4];
extern const float colorBlue[4];


// 0x0040c210 (644 B): draw the selected event vertices or edge midpoints, then refresh the views
void Draw_SelectedPoints()
{
    GfxPointVertex verts[0x552];
    int vertCount;
    int i;
    unsigned int color;

    Draw_PatchSelectPointsSelected();
    if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 0x10 || g_qeglobals.d_select_mode == 0x11)
    {
        re.ColorToBytes(colorGreen, &color);
        vertCount = 0;
        for (i = 0; i < g_qeglobals.d_numpoints; i++)
        {
            vertCount = Draw_AddPoint(g_qeglobals.d_points[i], &color, 4, vertCount, 0x552, verts);
        }
        Draw_FlushPoints(vertCount, 4, verts);
    }
    else if (g_qeglobals.d_select_mode == 2)
    {
        re.ColorToBytes(colorBlue, &color);
        vertCount = 0;
        for (i = 0; i < g_qeglobals.d_numedges; i++)
        {
            float mid[3];
            const float *b = NULL;
            const float *a = g_qeglobals.d_points[g_qeglobals.d_edges[i].p2];
            b = g_qeglobals.d_points[g_qeglobals.d_edges[i].p1];
            mid[0] = (a[0] + b[0]) * 0.5f;
            mid[1] = (a[1] + b[1]) * 0.5f;
            mid[2] = (a[2] + b[2]) * 0.5f;
            vertCount = Draw_AddPoint(mid, &color, 4, vertCount, 0x552, verts);
        }
        Draw_FlushPoints(vertCount, 4, verts);
    }
    g_splineList->draw(static_cast<qboolean>(g_qeglobals.d_select_mode == 9 || g_qeglobals.d_select_mode == 8));
    ConnectEntitiesByTargetname();
    ConnectEntitiesByScriptLinkName();
    G_DrawVehiclePaths();
    Pointfile_Draw();
}





// 0x0040c4a0 (226 B): draw a quad of the given corners in translucent blue
void Draw_SelectionQuad(float (*xyzw)[4])
{
    unsigned short indices[6];
    float st[4][2];
    float normals[4][3];
    GfxColor colors[4];
    GfxColor packed;
    float rgba[4];

    st[0][0] = 0.0f;
    st[0][1] = 0.0f;
    st[1][0] = 0.0f;
    st[1][1] = 1.0f;
    st[2][0] = 1.0f;
    st[2][1] = 1.0f;
    st[3][0] = 1.0f;
    st[3][1] = 0.0f;
    indices[0] = 3;
    indices[1] = 0;
    indices[2] = 2;
    indices[3] = 2;
    indices[4] = 0;
    indices[5] = 1;
    Vector4Set(rgba, 0.0f, 0.0f, 1.0f, 0.25f);



    re.ColorToBytes(rgba, &packed.packed);
    colors[0] = packed;
    colors[1] = packed;
    colors[2] = packed;
    colors[3] = packed;
    for (int i = 0; i < 4; i++)
    {
        normals[i][0] = 0.0f;
        normals[i][1] = 0.0f;
        normals[i][2] = 1.0f;
    }
    re.DrawTris(g_qeglobals.d_white, 3, 6, indices, 4, xyzw, normals, &colors[0].packed, st);
}

// 0x0040c590 (107 B): offset a point by half a pixel on two axes when the view size is even
const float *Draw_PixelCenter(float scale, int width, int height, int nDim1, int nDim2, int nDim3, const float *in, float *out)
{
    float xOffset = (width & 1) ? 0.0 : 0.5 / scale;
    float yOffset = (height & 1) ? 0.0 : 0.5 / scale;
    out[nDim1] = xOffset + in[nDim1];
    out[nDim2] = yOffset + in[nDim2];
    out[nDim3] = in[nDim3];
    return out;
}
