#include "stdafx.h"
#include <math.h>
#include "../src/universal/com_math.h"




// The vertex selection storage, one block in retail.
// The shared owner/full QEGlobals layout is intentionally not reconstructed here.

int FindPoint(vec3_t point)
{
    int i, j;

    for (i = 0; i < g_qeglobals.d_numpoints; i++)
    {
        for (j = 0; j < 3; j++)
            if ((float)fabs(point[j] - g_qeglobals.d_points[i][j]) > 0.1)
                break;
        if (j == 3)
            return i;
    }

    float *dest = g_qeglobals.d_points[g_qeglobals.d_numpoints];
    dest[0] = point[0];
    dest[1] = point[1];
    dest[2] = point[2];

    if (g_qeglobals.d_numpoints < 2047)
        g_qeglobals.d_numpoints++;

    return g_qeglobals.d_numpoints - 1;
}

int FindEdge(int p1, int p2, face_t *f)
{
    int i;

    for (i = 0; i < g_qeglobals.d_numedges; i++)
        if (g_qeglobals.d_edges[i].p1 == p2 &&
            g_qeglobals.d_edges[i].p2 == p1)
        {
            g_qeglobals.d_edges[i].f2 = f;
            return i;
        }

    g_qeglobals.d_edges[g_qeglobals.d_numedges].p1 = p1;
    g_qeglobals.d_edges[g_qeglobals.d_numedges].p2 = p2;
    g_qeglobals.d_edges[g_qeglobals.d_numedges].f1 = f;

    if (g_qeglobals.d_numedges < 511)
        g_qeglobals.d_numedges++;

    return g_qeglobals.d_numedges - 1;
}


void MakeFace(brushdef_t *b, face_t *f)
{
    winding_t *w;
    int i;
    int pnum[128];

    w = Brush_MakeFaceWinding(b, f);
    if (!w)
        return;
    for (i = 0; i < w->pointCount; i++)
        pnum[i] = FindPoint(w->points[i]);
    for (i = 0; i < w->pointCount; i++)
        FindEdge(pnum[i], pnum[(i + 1) % w->pointCount], f);
    delete w;
}

void SetupVertexSelection()
{
    g_qeglobals.d_numpoints = 0;
    g_qeglobals.d_numedges = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        for (int i = 0; i < b->faceCount; i++)
            MakeFace((brushdef_t *)b->def, b->def->faces + i);
    }
}

// grid size of the editor globals












// 0x004753b0 (509 B)
void SelectFaceEdge(brushdef_t *def, face_t *f, int p1, int p2)
{
    winding_t *w;
    int i, j, k;
    int pnum[128];

    w = Brush_MakeFaceWinding(def, f);
    if (!w)
        return;
    for (i = 0; i < w->pointCount; i++)
        pnum[i] = FindPoint(w->points[i]);
    for (i = 0; i < w->pointCount; i++)
    {
        if (pnum[i] == p1 && pnum[(i + 1) % w->pointCount] == p2)
        {
            VectorCopy(g_qeglobals.d_points[pnum[i]], f->planepts[0]);
            VectorCopy(g_qeglobals.d_points[pnum[(i + 1) % w->pointCount]], f->planepts[1]);
            VectorCopy(g_qeglobals.d_points[pnum[(i + 2) % w->pointCount]], f->planepts[2]);
            for (j = 0; j < 3; j++)
            {
                for (k = 0; k < 3; k++)
                    f->planepts[j][k] = (float)floor(f->planepts[j][k] / g_qeglobals.d_gridsize + 0.5f) * g_qeglobals.d_gridsize;
            }
            AddPlanept(f->planepts[0]);
            AddPlanept(f->planepts[1]);
            delete w;
            return;
        }
    }
    Sys_Printf("SelectFaceEdge: failed\n");
    delete w;
}

// 0x004755b0 (474 B)
void SelectEdgeByRay(vec3_t org, vec3_t dir)
{
    int i, j, besti;
    float d, bestd;
    vec3_t mid, temp;

    besti = -1;
    bestd = 8;
    for (i = 0; i < g_qeglobals.d_numedges; i++)
    {
        for (j = 0; j < 3; j++)
            mid[j] = 0.5 * (g_qeglobals.d_points[g_qeglobals.d_edges[i].p1][j] + g_qeglobals.d_points[g_qeglobals.d_edges[i].p2][j]);
        VectorSubtract(mid, org, temp);
        d = DotProduct(temp, dir);
        VectorMA(org, d, dir, temp);
        VectorSubtract(mid, temp, temp);
        d = VectorLength(temp);
        if (d < bestd)
        {
            bestd = d;
            besti = i;
        }
    }
    if (besti == -1)
    {
        Sys_Printf("Click didn't hit an edge\n");
        return;
    }
    Sys_Printf("hit edge\n");
    g_qeglobals.d_num_move_points = 0;
    pedge_t *e = &g_qeglobals.d_edges[besti];
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        SelectFaceEdge((brushdef_t *)b->def, e->f1, e->p1, e->p2);
        SelectFaceEdge((brushdef_t *)b->def, e->f2, e->p2, e->p1);
    }
}

// 0x00475790 (335 B)
void SelectVertexByRay(vec3_t org, vec3_t dir)
{
    int i, besti;
    float d, bestd;
    vec3_t temp;

    besti = -1;
    bestd = 8;
    for (i = 0; i < g_qeglobals.d_numpoints; i++)
    {
        VectorSubtract(g_qeglobals.d_points[i], org, temp);
        d = DotProduct(temp, dir);
        VectorMA(org, d, dir, temp);
        VectorSubtract(g_qeglobals.d_points[i], temp, temp);
        d = VectorLength(temp);
        if (d < bestd)
        {
            bestd = d;
            besti = i;
        }
    }
    if (besti == -1)
    {
        Sys_Printf("Click didn't hit a vertex\n");
        return;
    }
    Sys_Printf("hit vertex\n");
    g_qeglobals.d_move_points[g_qeglobals.d_num_move_points++] = g_qeglobals.d_points[besti];
}



// 0x004758e0 (435 B): pick the nearest curve control point to the ray (Q3 SelectCurvePointByRay)
void Patch_ClickControlPoint_C(const float *org, const float *dir, unsigned int buttons)
{
    int i, besti;
    float d, bestd;
    vec3_t temp;

    besti = -1;
    bestd = 2;
    if (buttons & 4)
    {
        bestd = 28;
        if (g_activeXYScale > 0)
            bestd = 28 / g_activeXYScale;
    }
    for (i = 0; i < g_qeglobals.d_numpoints; i++)
    {
        const float *p = g_qeglobals.d_points[i];
        temp[0] = p[0] - org[0];
        temp[1] = p[1] - org[1];
        temp[2] = p[2] - org[2];
        d = temp[2] * dir[2] + temp[1] * dir[1] + temp[0] * dir[0];
        temp[0] = d * dir[0] + org[0];
        temp[1] = d * dir[1] + org[1];
        temp[2] = d * dir[2] + org[2];
        temp[0] = p[0] - temp[0];
        temp[1] = p[1] - temp[1];
        temp[2] = p[2] - temp[2];
        d = temp[2] * temp[2] + temp[0] * temp[0] + temp[1] * temp[1];
        d = (float)sqrt(d);
        if (d <= bestd)
        {
            bestd = d;
            besti = i;
        }
    }
    if (besti == -1)
    {
        if ((char)g_pParentWnd->m_pActiveXY->AreaSelectOK())
        {
            int mode = g_qeglobals.d_select_mode;
            g_qeglobals.d_select_mode = 5;
            if (mode == 11)
                CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
            else if (mode == 10)
                SoftSelect_EndPaint();
        }
    }
    else
        Patch_ClickControlPoint(g_qeglobals.d_points[besti], (buttons >> 3) & 1, (buttons >> 2) & 1);
}
