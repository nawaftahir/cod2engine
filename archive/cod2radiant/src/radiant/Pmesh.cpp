#include "stdafx.h"
#include "Undo.h"
#include "mapparsing.h"
#include "mesh.h"
#include "CapDialog.h"
#include "PrefsDlg.h"
#include "Pmesh.h"
#include "PatchDialog.h"
#include <malloc.h>
#include <string.h>
#include "../src/universal/com_math.h"
#include "../src/universal/assertive.h"
#include <afxtempl.h>
#include "../common/texturevecs.h"
#include "../src/universal/q_shared.h"
#define iassert(expr) \
    { \
        static bool s_assertDisable = false; \
        if ( !(expr) && !s_assertDisable ) \
        { \
            switch ( MyAssertHandler( #expr, __FILE__, __LINE__, 1, 1 ) ) \
            { \
            case 0: DebugBreak(); break; \
            case 2: s_assertDisable = true; break; \
            } \
        } \
    }















//E-DECLS
// declarations for the bulk-drafted functions (addresses in the names)







class CSelectObject; 



#include "refexport.h"

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
bool g_bSameView = false;
bool g_bPatchInsertMode = false;
patchMesh_t patchSave;
bool g_bPatchBendMode = false;
int g_nBendOriginIndex = 0;
vec3_t g_vBendOrigin;
int g_nPatchAxisIndex = 0;
class CMainFrame;

class CPrefsDlg;

struct GfxPointVertex;


/* Q3 pmesh.cpp globals in retail .data order (0x5909f8): g_nPatchClickedView, g_nPatchBendState,
   g_nPatchInsertState, g_bPatchAxisOnRow, g_bPatchLowerEdge, g_pBendStateMsg, g_pInsertStateMsg */
int g_nPatchClickedView = -1;
int g_nPatchBendState = -1;
int g_nPatchInsertState = -1;
bool g_bPatchAxisOnRow = true;
bool g_bPatchLowerEdge = true;
const char *g_pBendStateMsg[] =
{
  "Use TAB to cycle through available bend axis. Press ENTER when the desired one is highlighted.",
  "Use TAB to cycle through available rotation axis. This will LOCK around that point. You may also use Shift + Middle Click to select an arbitrary point. Press ENTER when the desired one is highlighted",
  "Use TAB to choose which side to bend. Press ENTER when the desired one is highlighted.",
  "Use the MOUSE to bend the patch. It uses the same ui rules as Free Rotation. Press ENTER to accept the bend, press ESC to abandon it and exit Bend mode",
  ""
};




// cap index tables, retail .rdata 0x53d9b8..0x53db00
extern const int capEdge3x3[15][2] = { {0,0},{1,0},{2,0},{2,1},{2,2},{1,2},{0,2},{0,1} };
extern const int capEdge5x5[16][2] = { {0,0},{1,0},{2,0},{3,0},{4,0},{4,1},{4,2},{4,3},{4,4},{3,4},{2,4},{1,4},{0,4},{0,3},{0,2},{0,1} };
extern const int capInner3x3[1][2] = { {1,1} };
extern const int capInner5x5[9][2] = { {1,1},{2,1},{3,1},{1,2},{2,2},{3,2},{1,3},{2,3},{3,3} };
void Vec2Avg(const vec2_t a, const vec2_t b, vec2_t out);
int Vec3CompareEpsilon(const vec3_t v1, const vec3_t v2);





//E-DECLS-END






// Retail 0x00425770

patchMesh_t *MakeNewPatch()
{
    patchMesh_t *patch = new patchMesh_t;
    patch->width = 0;
    patch->height = 0;
    patch->contents = 0;
    patch->type = 0;
    patch->value_3834 = 0.0f;
    patch->subDivType = 8;
    patch->radMat[0] = Texture_GetHandle("case");
    patch->radMat[1] = Texture_GetHandle("lightmap_gray");

    memset(patch->ctrl, 0, sizeof(patch->ctrl));
    for (int w = 0; w < 16; ++w)
    {
        for (int h = 0; h < 16; ++h)
        {
            Byte4Set(patch->ctrl[w][h].color_28, 255, 255, 255, 255);



        }
    }
    patch->cache_3824 = NULL;
    patch->symbiot = NULL;
    patch->version = 0;
    patch->undoSaved = 0;
    return patch;
}
const char *g_pInsDelStateMsg[] =
{
  "Use TAB to cycle through available rows/columns for insertion/deletion. Press INS to insert at the highlight, DEL to remove the pair"
};

// Retail 0x00425810
int Patch_MemorySize(patchMesh_t *patch)
{
    return _msize(patch);
}

// Retail 0x00425820
// The original name is unknown.
void Patch_SetLayerScale(patchMesh_t *patch, int mode, bool enabled, float value)
{
    if (mode == 1)
    {
        patch->flag_382f = enabled;
        if (enabled)
            patch->value_3834 = value;
    }
}

void InterpolateInteriorPoints(patchMesh_t *p)
{
    int i, j, next, prev;
    for (i = 0; i < p->width; i += 2)
    {
        next = (i == p->width - 1) ? 1 : (i + 1) % p->width;
        prev = (i == 0) ? p->width - 2 : i - 1;
        for (j = 0; j < p->height; j++)
        {
            if ((p->ctrl[i][j].flags_34 & 2) == 0)
            {
                Vec3Avg(p->ctrl[prev][j].qv.xyz, p->ctrl[next][j].qv.xyz, p->ctrl[i][j].qv.xyz);
            }
        }
    }
}

int neighbors[8][2] = {
    { 0,  1 }, {  1,  1 }, {  1, 0 }, {  1, -1 },
    { 0, -1 }, { -1, -1 }, { -1, 0 }, { -1,  1 }
};

void Patch_MeshNormals(patchMesh_t *in)
{
    int i, j, k, dist;
    vec3_t normal;
    vec3_t sum;
    vec3_t base;
    vec3_t delta;
    int x, y;
    PatchControl *dv;
    vec3_t around[8], temp;
    int good[8];
    int wrapWidth, wrapHeight;
    float len;

    wrapWidth = 0;
    for (i = 0; i < in->height; i++)
    {
        VectorSubtract(in->ctrl[0][i].qv.xyz, in->ctrl[in->width - 1][i].qv.xyz, delta);
        len = VectorLength(delta);
        if (len > 1.0)
            break;
    }
    if (i == in->height)
        wrapWidth = 1;

    wrapHeight = 0;
    for (i = 0; i < in->width; i++)
    {
        VectorSubtract(in->ctrl[i][0].qv.xyz, in->ctrl[i][in->height - 1].qv.xyz, delta);
        len = VectorLength(delta);
        if (len > 1.0)
            break;
    }
    if (i == in->width)
        wrapHeight = 1;

    for (i = 0; i < in->width; i++)
    {
        for (j = 0; j < in->height; j++)
        {
            dv = &in->ctrl[i][j];
            VectorCopy(dv->qv.xyz, base);
            for (k = 0; k < 8; k++)
            {
                VectorClear(around[k]);
                good[k] = 0;

                for (dist = 1; dist <= 3; dist++)
                {
                    x = i + neighbors[k][0] * dist;
                    y = j + neighbors[k][1] * dist;
                    if (wrapWidth)
                    {
                        if (x < 0)
                            x = in->width - 1 + x;
                        else if (x >= in->width)
                            x = 1 + x - in->width;
                    }
                    if (wrapHeight)
                    {
                        if (y < 0)
                            y = in->height - 1 + y;
                        else if (y >= in->height)
                            y = 1 + y - in->height;
                    }

                    if (x < 0 || x >= in->width || y < 0 || y >= in->height)
                        break;

                    VectorSubtract(in->ctrl[x][y].qv.xyz, base, temp);
                    if (Vec3Normalize(temp) == 0.0f)
                        continue;
                    else
                    {
                        good[k] = 1;
                        VectorCopy(temp, around[k]);
                        break;
                    }
                }
            }

            VectorClear(sum);
            for (k = 0; k < 8; k++)
            {
                if (!good[k] || !good[(k + 1) & 7])
                    continue;
                int k1 = (k + 1) & 7;
                Vec3Cross(around[k1], around[k], normal);
                if (Vec3Normalize(normal) == 0.0f)
                    continue;
                VectorAdd(normal, sum, sum);
            }
            Vec3NormalizeTo(sum, dv->normal);
        }
    }
}

bool Patch_CornerTriangles(patchMesh_t *p, int outX[3], int outY[3])
{
    struct CornerPt
    {
        int x;
        int y;
    };
    int w = p->width - 1;
    int h = p->height - 1;
    CornerPt tris[8][3] = {
        { { w, 0 }, { 0, 0 }, { 0, h } },
        { { 0, 0 }, { 0, h }, { w, h } },
        { { 0, h }, { w, h }, { w, 0 } },
        { { w, h }, { w, 0 }, { 0, 0 } },
        { { 1, 0 }, { 0, 0 }, { 0, 1 } },
        { { 0, h - 1 }, { 0, h }, { 1, h } },
        { { w - 1, h }, { w, h }, { w, h - 1 } },
        { { w, 1 }, { w, 0 }, { w - 1, 0 } }
    };

    for (unsigned int i = 0; i < 8; i++)
    {
        outX[0] = tris[i][0].x;
        outY[0] = tris[i][0].y;
        outX[1] = tris[i][1].x;
        outY[1] = tris[i][1].y;
        outX[2] = tris[i][2].x;
        outY[2] = tris[i][2].y;
        vec3_t d1, d2, normal;
        VectorSubtract(p->ctrl[outX[0]][outY[0]].qv.xyz, p->ctrl[outX[1]][outY[1]].qv.xyz, d1);
        VectorSubtract(p->ctrl[outX[2]][outY[2]].qv.xyz, p->ctrl[outX[1]][outY[1]].qv.xyz, d2);
        Vec3Cross(d1, d2, normal);
        if (VectorLengthSquared(normal) > 0.001f)
            return true;
    }
    return false;
}

bool Patch_AveragePlane(patchMesh_t *p, plane_t *plane)
{
    mesh_t *m = (mesh_t *)p->cache_3824;
    vec3_t avgNorm;
    vec3_t avgPos;
    int count;
    VectorClear(avgNorm);
    VectorClear(avgPos);
    count = 0;

    for (int j = 0; j < m->height - 1; j++)
    {
        for (int i = 0; i < m->width - 1; i++)
        {
            vec3_t d1, d2, n;
            VectorSubtract(m->verts[j * m->width + i + 1].xyz, m->verts[j * m->width + i].xyz, d1);
            VectorSubtract(m->verts[(j + 1) * m->width + i].xyz, m->verts[j * m->width + i].xyz, d2);
            Vec3Cross(d1, d2, n);
            if (Vec3Normalize(n) > 0.001f)
            {
                VectorAdd(avgNorm, n, avgNorm);
                VectorAdd(avgPos, m->verts[j * m->width + i].xyz, avgPos);
                count++;
            }

            VectorSubtract(m->verts[(j + 1) * m->width + i].xyz, m->verts[(j + 1) * m->width + i + 1].xyz, d1);
            VectorSubtract(m->verts[j * m->width + i + 1].xyz, m->verts[(j + 1) * m->width + i + 1].xyz, d2);
            Vec3Cross(d1, d2, n);
            if (Vec3Normalize(n) > 0.001f)
            {
                VectorAdd(avgNorm, n, avgNorm);
                VectorAdd(avgPos, m->verts[(j + 1) * m->width + i + 1].xyz, avgPos);
                count++;
            }
        }
    }

    if (Vec3Normalize(avgNorm) < 0.001f)
        return false;

    float dist = DotProduct(avgPos, avgNorm) / (float)count;
    for (int i = 0; i < p->width - 1; i++)
    {
        for (int j = 0; j < p->height - 1; j++)
        {
            float d = DotProduct(avgNorm, p->ctrl[i][j].qv.xyz) - dist;
            if (d > 1.0f || d < -1.0f)
                return false;
        }
    }

    plane->dist = dist;
    VectorCopy(avgNorm, plane->normal);
    return true;
}

void Patch_CalcBounds(patchMesh_t *patch, vec3_t &mins, vec3_t &maxs, bool enlarge)
{
    ClearBounds(mins, maxs);
    ++patch->version;
    for (int w = 0; w < patch->width; ++w)
    {
        for (int h = 0; h < patch->height; ++h)
        {
            AddPointToBounds(patch->ctrl[w][h].qv.xyz, mins, maxs);
        }
    }
    if (enlarge)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            if (maxs[axis] - mins[axis] < 8.0f)
            {
                float minimum = (mins[axis] + maxs[axis]) * 0.5f - 4.0f;
                mins[axis] = minimum;
                maxs[axis] = minimum + 8.0f;
            }
        }
    }
}

void Face_Set(face_t *f, const texdef_t *td, int field78, int field7c,
                  const vec3_t p0, const vec3_t p1, const vec3_t p2)
{
    memcpy(f->texdef, td, sizeof(f->texdef));
    f->contents = field78;
    f->toolFlags = field7c;
    VectorCopy(p0, f->planepts[0]);
    VectorCopy(p1, f->planepts[1]);
    VectorCopy(p2, f->planepts[2]);
}

void Brush_RebuildBrush(brushdef_t *b, vec3_t vMins, vec3_t vMaxs)
{
    int i, j;
    for (i = 0; i < 3; i++)
    {
        vMins[i] = floor(vMins[i] + 0.5f);
        vMaxs[i] = floor(vMaxs[i] + 0.5f);
        if ((int)vMins[i] == (int)vMaxs[i])
        {
            vMins[i] -= 4.0f;
            vMaxs[i] += 4.0f;
        }
    }

    if (!b->faces)
        return;

    texdef_t td[2];
    memcpy(td, b->faces->texdef, sizeof(td));
    int field78, field7c;
    if (b->patch)
    {
        field78 = b->patch->contents;
        field7c = b->patch->toolFlags;
    }
    else
    {
        field78 = b->faces->contents;
        field7c = b->faces->toolFlags;
    }
    Face_FreeArray(b->faces, b->faceCount);
    b->faces = NULL;

    for (i = 0; i < 3; i++)
    {
        if (vMaxs[i] < vMins[i])
            QE_Error("Brush_RebuildBrush: backwards");
    }

    vec3_t pts[4][2];
    pts[0][0][0] = vMins[0];
    pts[0][0][1] = vMins[1];
    pts[1][0][0] = vMins[0];
    pts[1][0][1] = vMaxs[1];
    pts[2][0][0] = vMaxs[0];
    pts[2][0][1] = vMaxs[1];
    pts[3][0][0] = vMaxs[0];
    pts[3][0][1] = vMins[1];
    for (i = 0; i < 4; i++)
    {
        pts[i][0][2] = vMins[2];
        pts[i][1][0] = pts[i][0][0];
        pts[i][1][1] = pts[i][0][1];
        pts[i][1][2] = vMaxs[2];
    }

    face_t *faces = new face_t[6];
    memset(faces, 0, sizeof(face_t) * 6);
    b->faces = faces;

    face_t *f = faces;
    Face_Set(f++, td, field78, field7c, pts[0][1], pts[1][1], pts[2][1]);
    Face_Set(f++, td, field78, field7c, pts[2][0], pts[1][0], pts[0][0]);
    for (i = 0; i < 4; i++)
    {
        j = (i + 1) % 4;
        Face_Set(f++, td, field78, field7c, pts[j][1], pts[i][1], pts[i][0]);
    }

    BrushDef_Build(b, true, true);
}

void Patch_CtrlToDrawVert(drawVert_t *out, const PatchControl *in, int layer)
{
    VectorCopy(in->qv.xyz, out->xyz);
    out->st[0] = in->st[layer][0];
    out->st[1] = in->st[layer][1];
    out->lightmap[0] = 0.0f;
    out->lightmap[1] = 0.0f;
    VectorCopy(in->normal, out->normal);
    *(unsigned int *)out->color = *(const unsigned int *)in->color_28;
}

mesh_t *Patch_GenericMesh2(patchMesh_t *p, int layer, int *x, int *y)
{
    mesh_t inMesh;
    inMesh.verts = new drawVert_t[p->width * p->height];
    inMesh.width = p->width;
    inMesh.height = p->height;
    for (int j = 0; j < p->height; j++)
    {
        for (int i = 0; i < p->width; i++)
        {
            drawVert_t *v = &inMesh.verts[j * p->width + i];
            const PatchControl *in = &p->ctrl[i][j];
            VectorCopy(in->qv.xyz, v->xyz);
            Vector2Copy(in->st[layer], v->st);
            Vector2Clear(v->lightmap);
            VectorCopy(in->normal, v->normal);
            *(unsigned int *)v->color = *(const unsigned int *)in->color_28;
        }
    }

    mesh_t *result;
    if (p->type & 0x40)
    {
        result = CopyMesh(&inMesh);
        Mesh_MakeNormals(result);
    }
    else
    {
        mesh_t *sub = SubdivideMesh(inMesh, (float)p->subDivType, 999.0f, x, y);
        PutMeshOnCurve(*sub);
        Mesh_MakeNormals(sub);
        result = RemoveLinearMeshColumnsRows(sub, x, y);
        free(sub);
    }
    delete[] inMesh.verts;
    return result;
}

void Patch_BuildCurveDef(patchMesh_t *p)
{
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
}

void Patch_Rebuild(patchMesh_t *p, bool bRebuildBrush)
{
    if (bRebuildBrush)
    {
        if (p->flag_382f)
        {
            float val = p->value_3834;
            if (p->type & 0x40)
                Patch_PlanarLightmap(p, 1, val);
            else
                Patch_NaturalLightmap(p, 1, val);
            p->flag_382f = 1;
            p->value_3834 = val;
        }
        vec3_t mins, maxs;
        Patch_CalcBounds(p, mins, maxs, true);
        Brush_RebuildBrush(p->symbiot, mins, maxs);
    }
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

brushdef_t *AddBrushForPatch(patchMesh_t *pm, entity_t *owner)
{
    vec3_t vMin, vMax;
    Patch_CalcBounds(pm, vMin, vMax, true);

    texdef_t td;
    memset(&td, 0, sizeof(td));
    radMat_t *mat = pm->radMat[0];
    td.radMat = mat;
    td.scale[0] = (float)mat->size[0] * 0.25f;
    td.scale[1] = (float)mat->size[1] * 0.25f;

    brushdef_t *b = Brush_CreateFromTexdef(NULL, &td);
    Brush_InitSolid(b, vMin, vMax, NULL);
    for (int i = 0; i < b->faceCount; i++)
    {
        face_t *faces = b->faces;
        faces[i].contents = pm->contents;
        faces = b->faces;
        faces[i].toolFlags = pm->toolFlags;
    }

    b->patch = pm;
    pm->version++;
    pm->symbiot = b;

    if (owner)
    {
        Entity_LinkBrush(owner, b);
        BrushDef_Build(b, true, true);




    }
    return b;
}

float Patch_WidthDistanceTo(patchMesh_t *patch, int count)
{
    float length = 0;
    for (int i = 0; i < count; ++i)
    {
        vec3_t delta;
        VectorSubtract(patch->ctrl[i+1][0].qv.xyz, patch->ctrl[i][0].qv.xyz, delta);
        // This component order preserves the retail floating-point result.
        length += sqrt(delta[1]*delta[1] + delta[0]*delta[0] + delta[2]*delta[2]);
    }
    return length;
}

float Patch_HeightDistanceTo(patchMesh_t *patch, int count)
{
    float length = 0;
    for (int i = 0; i < count; ++i)
    {
        vec3_t delta;
        VectorSubtract(patch->ctrl[0][i+1].qv.xyz, patch->ctrl[0][i].qv.xyz, delta);
        length += sqrt(delta[1]*delta[1] + delta[0]*delta[0] + delta[2]*delta[2]);
    }
    return length;
}

void Patch_ProjectTexdef(patchMesh_t *p, const vec3_t normal, int layer, const texdef_t *td)
{
    vec4_t texVecs[2];
    BuildTextureVecs(normal, td->scale, td->shift, td->rotate, td->crossterm, texVecs);

    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            vec2_t st;
            st[0] = DotProduct(p->ctrl[i][j].qv.xyz, texVecs[0]) + texVecs[0][3];
            st[1] = DotProduct(p->ctrl[i][j].qv.xyz, texVecs[1]) + texVecs[1][3];
            // round off the last bits of each coordinate
            {
                float f = st[0];
                int bits = *(int *)&f;
                int frac = bits & 0xfff;
                if (frac <= 4)
                    bits -= frac;
                else if (0x1000 - frac <= 4)
                    bits += 0x1000 - frac;
                p->ctrl[i][j].st[layer][0] = *(float *)&bits;
            }
            {
                float f = st[1];
                int bits = *(int *)&f;
                int frac = bits & 0xfff;
                if (frac <= 4)
                    bits -= frac;
                else if (0x1000 - frac <= 4)
                    bits += 0x1000 - frac;
                p->ctrl[i][j].st[layer][1] = *(float *)&bits;
            }
        }
    }
}

void Patch_ApplyCapST(patchMesh_t *p, const vec3_t normal, const texdef_t *td)
{
    Patch_ProjectTexdef(p, normal, g_qeglobals.activeTexdef, td);
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    Patch_Rebuild(p, false);



}

void Patch_PlanarTexProject(patchMesh_t *p, int layer, float scale, const vec3_t normal)
{
    radMat_t *mat = p->radMat[layer];
    texdef_t td;
    float scaleY = (float)mat->size[1] * scale;
    td.radMat = mat;
    td.scale[0] = (float)mat->size[0] * scale;
    td.scale[1] = scaleY;
    td.shift[0] = 0.0f;
    td.shift[1] = 0.0f;
    td.rotate = 0.0f;
    td.crossterm = 0.0f;
    Patch_ProjectTexdef(p, normal, layer, &td);
}

void Patch_PlanarLightmap(patchMesh_t *p, int layer, float scale)
{
    vec3_t mins, maxs, size;
    Patch_CalcBounds(p, mins, maxs, false);
    VectorSubtract(maxs, mins, size);
    int axis = (size[1] < size[0]) ? 1 : 0;
    if (size[2] < size[axis])
        axis = 2;
    size[0] = 0.0f;
    size[1] = 0.0f;
    size[2] = 0.0f;
    size[axis] = 1.0f;
    Patch_PlanarTexProject(p, layer, scale, size);
}

void Patch_NaturalLightmap(patchMesh_t *p, int layer, float scale)
{
    int x2[512];
    int y2[512];
    int x1[512];
    int y1[512];
    float normal[4];

    mesh_t *m = Patch_GenericMesh2(p, layer, x1, y1);
    mesh_t *m2 = SubdivideMeshQuads(m, scale, 512, x2, y2, x1, y1);
    free(m);
    if (Mesh_AveragePlane(m2, normal))
    {
        free(m2);
        Patch_PlanarTexProject(p, layer, scale, normal);
        return;
    }

    for (int i = 0; i < p->width; i++)
    {
        int sx = 0;
        while (sx < m2->width - 1 && x1[sx] < i)
            sx++;
        float s = ((float)sx + 0.5f) / 512.0f;
        for (int j = 0; j < p->height; j++)
        {
            int sy = 0;
            while (sy < m2->height - 1 && y1[sy] < j)
                sy++;
            float t = ((float)sy + 0.5f) / 512.0f;
            p->ctrl[i][j].st[layer][0] = s;
            p->ctrl[i][j].st[layer][1] = t;
        }
    }
    free(m2);
}

void Patch_SetLightmap(patchMesh_t *p, int layer, float scale)
{
    if (p->type & 0x40)
        Patch_PlanarLightmap(p, layer, scale);
    else
        Patch_NaturalLightmap(p, layer, scale);
    if (layer == 1)
    {
        p->flag_382f = 1;
        p->value_3834 = scale;
    }
}

void Patch_Lightmap_Texturing_Sub(patchMesh_t *p)
{
    int layer = g_qeglobals.activeTexdef;
    if (p->type & 0x40)
        Patch_PlanarLightmap(p, g_qeglobals.activeTexdef, 16.0f);
    else
        Patch_NaturalLightmap(p, g_qeglobals.activeTexdef, 16.0f);
    if (layer == 1)
    {
        p->flag_382f = 1;
        p->value_3834 = 16.0f;
    }
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

void Patch_Naturalize2(patchMesh_t *p, int layer)
{
    radMat_t *mat = p->radMat[g_qeglobals.activeMaterial];
    float invW = 1.0f / ((float)mat->size[0] * g_qeglobals.d_texelScale);
    float invH = 1.0f / ((float)mat->size[1] * g_qeglobals.d_texelScale);
    float wDist = 0.0f;
    for (int i = 0; i < p->width; i++)
    {
        float hDist = 0.0f;
        for (int j = 0; j < p->height; j++)
        {
            p->ctrl[i][j].st[layer][0] = wDist * invW;
            p->ctrl[i][j].st[layer][1] = hDist * invH;
            hDist = Patch_HeightDistanceTo(p, j + 1);
        }
        wDist = Patch_WidthDistanceTo(p, i + 1);
    }
    if (layer == 1)
        p->flag_382f = 0;
}

void Patch_Naturalize(patchMesh_t *p)
{
    Patch_Naturalize2(p, g_qeglobals.activeTexdef);
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

face_t *Patch_GetAxisFace(patchMesh_t *p)
{
#line 1009
    assert(p);
    brushdef_t *b = p->symbiot;
#line 1011
    assert(b);
    for (int i = 0; i < b->faceCount; i++)
    {
        face_t *faces = b->faces;
        winding_t *w = faces[i].w;
#line 1015
        assert(w);
        vec3_t vTemp;
        VectorSubtract(w->points[1], w->points[0], vTemp);
        int nScore = 0;
        if (vTemp[0] > 8.0f)
            nScore++;
        if (vTemp[1] > 8.0f)
            nScore++;
        if (vTemp[2] > 8.0f)
            nScore++;
        if (nScore > 0)
            return &b->faces[i];
    }
    return &b->faces[0];
}
static int g_nFaceCycle = 0;
face_t *nextFace(patchMesh_t *p)
{
    brushdef_t *b = p->symbiot;
    g_nFaceCycle++;
    if (g_nFaceCycle >= (b->faceCount > 6 ? 6 : b->faceCount))
        g_nFaceCycle = 0;
#line 1045
    iassert(g_nFaceCycle >= 0 && g_nFaceCycle < b->faceCount);
    return &b->faces[g_nFaceCycle];
}
#line 840

void Patch_CapTexture(patchMesh_t *p, bool bCycleCap, float fScaleS, float fScaleT)
{
    Patch_MeshNormals(p);
    face_t *f;
    if (bCycleCap)
        f = nextFace(p);
    else
        f = Patch_GetAxisFace(p);
    texdef_t td = f->texdef[g_qeglobals.activeMaterial];
    td.rotate = 0.0f;
    td.scale[0] = (float)td.radMat->size[0] * fScaleS;
    td.shift[0] = 0.0f;
    td.shift[1] = 0.0f;
    td.scale[1] = (float)td.radMat->size[1] * fScaleT;
    Patch_ApplyCapST(p, f->plane.normal, &td);
}

void FillPatch(patchMesh_t *p, vec3_t v)
{
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            VectorCopy(v, p->ctrl[i][j].qv.xyz);
        }
    }
}









// Retail 0x004275a0: build a cap patch (3x3 or 5x5) over one edge of the patch.
brush_t *Patch_Cap(patchMesh_t *pm, bool bByColumn, bool bFirst)
{
    int count;
    int edge;
    brush_t *b;
    bool bSmall;
    if (pm->width <= 9)
    {
        b = Patch_GenericMesh(3, 3, 2, false, false);
        bSmall = true;
    }
    else
    {
        b = Patch_GenericMesh(5, 5, 2, false, false);
        bSmall = false;
    }
    if (!b)
    {
        Sys_Printf("Unable to cap. You may need to ungroup the patch.\n");
        return NULL;
    }
#line 1107
    assert( b->patch->def == b->def->patch );
    patchMesh_t *p = b->patch->def;
    vec3_t maxs;
    vec3_t mins;
    mins[0] = 131072.0f;
    mins[1] = 131072.0f;
    mins[2] = 131072.0f;
    maxs[0] = -131072.0f;
    maxs[1] = -131072.0f;
    maxs[2] = -131072.0f;
    p->type |= 0x1000;
    count = bByColumn ? pm->width : pm->height;
    if (bFirst)
        edge = 0;
    else
    {
        if (bByColumn)
            edge = pm->height - 1;
        else
            edge = pm->width - 1;
    }
    FillPatch(p, pm->ctrl[0][edge].qv.xyz);
    for (int i = 0; i < count; i++)
    {
        if (bSmall)
        {
            if (bByColumn)
                VectorCopy(pm->ctrl[i][edge].qv.xyz, p->ctrl[capEdge3x3[i][0]][capEdge3x3[i][1]].qv.xyz);
            else
                VectorCopy(pm->ctrl[edge][i].qv.xyz, p->ctrl[capEdge3x3[i][0]][capEdge3x3[i][1]].qv.xyz);
            AddPointToBounds(p->ctrl[capEdge3x3[i][0]][capEdge3x3[i][1]].qv.xyz, mins, maxs);
        }
        else
        {
            if (bByColumn)
                VectorCopy(pm->ctrl[i][edge].qv.xyz, p->ctrl[capEdge5x5[i][0]][capEdge5x5[i][1]].qv.xyz);
            else
                VectorCopy(pm->ctrl[edge][i].qv.xyz, p->ctrl[capEdge5x5[i][0]][capEdge5x5[i][1]].qv.xyz);
            AddPointToBounds(p->ctrl[capEdge5x5[i][0]][capEdge5x5[i][1]].qv.xyz, mins, maxs);
        }
    }
    vec3_t mid = {(maxs[0] + mins[0]) * 0.5f, (maxs[1] + mins[1]) * 0.5f, (maxs[2] + mins[2]) * 0.5f};
    int nInner = bSmall ? 1 : 9;
    for (int i = 0; i < nInner; i++)
    {
        if (bSmall)
            VectorCopy(mid, p->ctrl[capInner3x3[i][0]][capInner3x3[i][1]].qv.xyz);
        else
            VectorCopy(mid, p->ctrl[capInner5x5[i][0]][capInner5x5[i][1]].qv.xyz);
    }
    if (bFirst)
    {
        for (int x = 0; x < p->width; x++)
        {
            for (int r = 0; r < p->height / 2; r++)
            {
                PatchControl tmp = p->ctrl[x][p->height - 1 - r];
                p->ctrl[x][p->height - 1 - r] = p->ctrl[x][r];
                p->ctrl[x][r] = tmp;
            }
        }
    }
    Patch_Rebuild(p, true);
    Patch_CapTexture(p, false, g_qeglobals.d_texelScale, g_qeglobals.d_texelScale);
#line 1168
    assert( p->symbiot == b->def );
    assert( b->patch->def == p );
    assert( b->def->patch == p );
    return b;
}

// Retail 0x00427ef0: build a special cap (bevel, endcap or their inverses) over one edge.
brush_t *Patch_CapSpecial(patchMesh_t *pm, int nType, bool bFirst)
{
    brush_t *b;
    if (nType == 3)
        b = Patch_GenericMesh(5, 3, 2, false, false);
    else
        b = Patch_GenericMesh(3, 3, 2, false, false);
    if (!b)
    {
        Sys_Printf("Unable to cap. Make sure you ungroup before re - capping.");
        return NULL;
    }
#line 1193
    assert( b->patch->def == b->def->patch );
    patchMesh_t *p = b->patch->def;
    p->type |= 0x1000;
    int edge;
    if (bFirst)
        edge = 0;
    else
        edge = pm->height - 1;
    vec3_t mins, maxs;
    Patch_CalcBounds(pm, mins, maxs, false);
    if (nType == 2)
    {
        VectorCopy(pm->ctrl[0][edge].qv.xyz, p->ctrl[0][0].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[0][2].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[0][1].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[2][2].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[1][0].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[1][1].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[1][2].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[2][0].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[2][1].qv.xyz);
    }
    else if (nType == 0)
    {
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[0][0].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[0][1].qv.xyz);
        VectorCopy(pm->ctrl[0][edge].qv.xyz, p->ctrl[0][2].qv.xyz);
        vec3_t d;
        d[0] = pm->ctrl[0][edge].qv.xyz[0] - pm->ctrl[1][edge].qv.xyz[0];
        d[1] = pm->ctrl[0][edge].qv.xyz[1] - pm->ctrl[1][edge].qv.xyz[1];
        d[2] = pm->ctrl[0][edge].qv.xyz[2] - pm->ctrl[1][edge].qv.xyz[2];
        d[0] = d[0] + pm->ctrl[2][edge].qv.xyz[0];
        d[1] = d[1] + pm->ctrl[2][edge].qv.xyz[1];
        d[2] = d[2] + pm->ctrl[2][edge].qv.xyz[2];
        VectorCopy(d, p->ctrl[2][2].qv.xyz);
        VectorCopy(d, p->ctrl[1][0].qv.xyz);
        VectorCopy(d, p->ctrl[1][1].qv.xyz);
        VectorCopy(d, p->ctrl[1][2].qv.xyz);
        VectorCopy(d, p->ctrl[2][0].qv.xyz);
        VectorCopy(d, p->ctrl[2][1].qv.xyz);
    }
    else if (nType == 1)
    {
        vec3_t mid;
        Vec3Avg(pm->ctrl[4][edge].qv.xyz, pm->ctrl[0][edge].qv.xyz, mid);
        VectorCopy(pm->ctrl[0][edge].qv.xyz, p->ctrl[0][0].qv.xyz);
        VectorCopy(mid, p->ctrl[1][0].qv.xyz);
        VectorCopy(pm->ctrl[4][edge].qv.xyz, p->ctrl[2][0].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[0][2].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[1][2].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[2][2].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[1][1].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[0][1].qv.xyz);
        VectorCopy(pm->ctrl[3][edge].qv.xyz, p->ctrl[2][1].qv.xyz);
    }
    else
    {
        VectorCopy(pm->ctrl[0][edge].qv.xyz, p->ctrl[0][0].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[1][0].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[2][0].qv.xyz);
        VectorCopy(pm->ctrl[3][edge].qv.xyz, p->ctrl[3][0].qv.xyz);
        VectorCopy(pm->ctrl[4][edge].qv.xyz, p->ctrl[4][0].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[0][1].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[1][1].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[2][1].qv.xyz);
        VectorCopy(pm->ctrl[3][edge].qv.xyz, p->ctrl[3][1].qv.xyz);
        VectorCopy(pm->ctrl[3][edge].qv.xyz, p->ctrl[4][1].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[0][2].qv.xyz);
        VectorCopy(pm->ctrl[1][edge].qv.xyz, p->ctrl[1][2].qv.xyz);
        VectorCopy(pm->ctrl[2][edge].qv.xyz, p->ctrl[2][2].qv.xyz);
        VectorCopy(pm->ctrl[3][edge].qv.xyz, p->ctrl[3][2].qv.xyz);
        VectorCopy(pm->ctrl[3][edge].qv.xyz, p->ctrl[4][2].qv.xyz);
    }
    if (bFirst == (bool)(nType == 0 || nType == 3))
    {
        PatchControl tmp;
        for (int x = 0; x < p->width; x++)
        {
            for (int r = 0; r < p->height / 2; r++)
            {
                tmp = p->ctrl[x][p->height - 1 - r];
                p->ctrl[x][p->height - 1 - r] = p->ctrl[x][r];
                p->ctrl[x][r] = tmp;
            }
        }
    }
    Patch_Rebuild(p, true);
    Patch_CapTexture(p, false, g_qeglobals.d_texelScale, g_qeglobals.d_texelScale);
#line 1290
    assert( p->symbiot == b->def );
    assert( b->patch->def == p );
    assert( b->def->patch == p );
    return b;
}

// Retail 0x00428b80: cap the selected patch, or ask for a special cap when no edge is closed.
void Patch_CapCurrent()
{
    if (!QE_SingleBrush() || !selected_brushes.next->patch)
    {
        Sys_Printf("Cannot cap multiple selection. Please select a single patch.\n");
        return;
    }
    brush_t *pb = selected_brushes.next;
    int n = 0;
#line 1314
    assert( pb->patch->def == pb->def->patch );
    patchMesh_t *def = pb->patch->def;
    brush_t *caps[4];
    if (Vec3CompareEpsilon(def->ctrl[0][0].qv.xyz, def->ctrl[def->width - 1][0].qv.xyz))
    {
        brush_t *c = Patch_Cap(def, true, false);
        if (c)
            caps[n++] = c;
    }
    if (Vec3CompareEpsilon(def->ctrl[0][def->height - 1].qv.xyz, def->ctrl[def->width - 1][def->height - 1].qv.xyz))
    {
        brush_t *c = Patch_Cap(def, true, true);
        if (c)
            caps[n++] = c;
    }
    if (Vec3CompareEpsilon(def->ctrl[0][0].qv.xyz, def->ctrl[0][def->height - 1].qv.xyz))
    {
        brush_t *c = Patch_Cap(def, false, false);
        if (c)
            caps[n++] = c;
    }
    if (Vec3CompareEpsilon(def->ctrl[def->width - 1][0].qv.xyz, def->ctrl[def->width - 1][def->height - 1].qv.xyz))
    {
        brush_t *c = Patch_Cap(def, false, true);
        if (c)
            caps[n++] = c;
    }
    if (n == 0)
    {
        CCapDialog dlg;
        if (dlg.DoModal() == IDOK)
        {
            caps[0] = Patch_CapSpecial(def, dlg.m_nCap, false);
            caps[1] = Patch_CapSpecial(def, dlg.m_nCap, true);
            n = 2;
        }
    }
    if (n > 0)
    {
        while (n > 0)
        {
            brush_t *c = caps[--n];
            if (c)
                Select_Brush(c, 1, 1, 0);
        }
        if (pb->owner == world_entity)
        {
            eclass_t *ec = Eclass_ForName("func_group", 0);
            if (ec)
            {
                entityInst_t *e = Entity_Create(ec);
                SetKeyValue(e->def, "type", "patchCapped");
                Undo_TouchEntity(e->def);
            }
        }
    }
}

// Retail 0x00428e20 (split rows 0x428e20/0x428e70): build a patch from the selected brush.
void Patch_BrushToMesh(bool bCone, bool bBevel, bool bEndcap, bool bSquare)
{
    if (!QE_SingleBrush())
        return;
    entityInst_t *owner = selected_brushes.next->owner;
    brushdef_t *b = selected_brushes.next->def;
    patchMesh_t *p = MakeNewPatch();
    int step, z;
    p->height = 3;
    p->type = 1;
    int round = !bSquare;
    if (bBevel & round)
    {
        p->type = 2;
        p->width = 3;
        step = (int)((b->maxs[2] - b->mins[2]) / 2.0f);
        z = (int)b->mins[2];
        for (int h = 0; h < p->height; h++)
        {
            VectorSet(p->ctrl[0][h].qv.xyz, b->mins[0], b->mins[1], (float)z);
            VectorSet(p->ctrl[1][h].qv.xyz, b->maxs[0], b->mins[1], (float)z);
            VectorSet(p->ctrl[2][h].qv.xyz, b->maxs[0], b->maxs[1], (float)z);
            z += step;
        }
    }
    else if (bEndcap & round)
    {
        p->type = 4;
        p->width = 5;
        step = (int)((b->maxs[2] - b->mins[2]) / 2.0f);
        z = (int)b->mins[2];
        for (int h = 0; h < p->height; h++)
        {
            VectorSet(p->ctrl[0][h].qv.xyz, b->mins[0], b->mins[1], (float)z);
            VectorSet(p->ctrl[1][h].qv.xyz, b->mins[0], b->maxs[1], (float)z);
            VectorSet(p->ctrl[2][h].qv.xyz, (b->maxs[0] - b->mins[0]) * 0.5 + b->mins[0], b->maxs[1], (float)z);
            VectorSet(p->ctrl[3][h].qv.xyz, b->maxs[0], b->maxs[1], (float)z);
            VectorSet(p->ctrl[4][h].qv.xyz, b->maxs[0], b->mins[1], (float)z);
            z += step;
        }
    }
    else
    {
        p->width = 9;
        Vector2Set(p->ctrl[1][0].qv.xyz, b->mins[0], b->mins[1]);
        Vector2Set(p->ctrl[3][0].qv.xyz, b->maxs[0], b->mins[1]);
        Vector2Set(p->ctrl[5][0].qv.xyz, b->maxs[0], b->maxs[1]);
        Vector2Set(p->ctrl[7][0].qv.xyz, b->mins[0], b->maxs[1]);
        for (int c = 1; c < p->width - 1; c += 2)
        {
            p->ctrl[c][0].qv.xyz[2] = b->mins[2];
            Vector2Copy(p->ctrl[c][0].qv.xyz, p->ctrl[c][2].qv.xyz);
            p->ctrl[c][2].qv.xyz[2] = b->maxs[2];
            Vec3Avg(p->ctrl[c][0].qv.xyz, p->ctrl[c][2].qv.xyz, p->ctrl[c][1].qv.xyz);
        }
        InterpolateInteriorPoints(p);
        if (bSquare)
        {
            if (!bBevel && !bEndcap)
            {
                for (int c = 0; c < p->width - 1; c++)
                    for (int h = 0; h < p->height; h++)
                        VectorCopy(p->ctrl[c + 1][h].qv.xyz, p->ctrl[c][h].qv.xyz);
                for (int h = 0; h < p->height; h++)
                    VectorCopy(p->ctrl[0][h].qv.xyz, p->ctrl[8][h].qv.xyz);
            }
            else if (bBevel)
            {
                for (int h = 0; h < p->height; h++)
                {
                    VectorCopy(p->ctrl[1][h].qv.xyz, p->ctrl[2][h].qv.xyz);
                    VectorCopy(p->ctrl[7][h].qv.xyz, p->ctrl[6][h].qv.xyz);
                }
            }
            else
            {
                for (int h = 0; h < p->height; h++)
                {
                    VectorCopy(p->ctrl[5][h].qv.xyz, p->ctrl[4][h].qv.xyz);
                    VectorCopy(p->ctrl[1][h].qv.xyz, p->ctrl[2][h].qv.xyz);
                    VectorCopy(p->ctrl[7][h].qv.xyz, p->ctrl[6][h].qv.xyz);
                    VectorCopy(p->ctrl[8][h].qv.xyz, p->ctrl[7][h].qv.xyz);
                }
            }
        }
    }
    for (int i = 0; i < 2; i++)
        p->radMat[i] = b->faces->texdef[i].radMat;
    Patch_Naturalize2(p, 0);
    if (p->type & 0x40)
        Patch_PlanarLightmap(p, 1, 16.0f);
    else
        Patch_NaturalLightmap(p, 1, 16.0f);
    p->flag_382f = 1;
    p->value_3834 = 16.0f;
    void *old = p->cache_3824;
    if (old)
        free(old);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
    if (bCone)
    {
        p->type = 0x10;
        float cx = (b->maxs[0] + b->mins[0]) * 0.5;
        float cy = (b->maxs[1] + b->mins[1]) * 0.5;
        for (int i = 0; i < p->width; i++)
        {
            Vector2Set(p->ctrl[i][2].qv.xyz, cx, cy);
        }
    }
    brushdef_t *def = AddBrushForPatch(p, owner->def);
    brush_t *nb = Brush_AddInstance(def, owner);
    Brush_AddToList(nb, &active_brushes);
    Select_Delete();
    Select_Brush(nb, 1, 1, 0);
}

// Retail 0x004293f0: build a generic patch mesh over the single selected brush.
brush_t *Patch_GenericMesh(int nWidth, int nHeight, int nOrientation, bool bDeleteSource, bool bOverride)
{
    if (nHeight < 3 || nHeight > 15 || nWidth < 3 || nWidth > 15)
    {
        Sys_Printf("Invalid patch width or height.\n");
        return NULL;
    }
    if (!bOverride && !QE_SingleBrush())
    {
        Sys_Printf("Cannot generate a patch from multiple selections.\n");
        return NULL;
    }
    patchMesh_t *p = MakeNewPatch();
    p->width = nWidth;
    p->height = nHeight;
    p->type = 0;
    int nFirst = 0;
    int nSecond = 1;
    if (nOrientation == 0)
    {
        nFirst = 1;
        nSecond = 2;
    }
    else if (nOrientation == 1)
        nSecond = 2;
    brush_t *sel = selected_brushes.next;
    brushdef_t *b = sel->def;
    entityInst_t *owner = sel->owner;
    int xStep = (int)b->mins[nFirst];
    float xAdj = abs((b->maxs[nFirst] - b->mins[nFirst]) / (float)(nWidth - 1));
    float yAdj = abs((b->maxs[nSecond] - b->mins[nSecond]) / (float)(nHeight - 1));
    for (int i = 0; i < nWidth; i++)
    {
        int yStep = (int)b->mins[nSecond];
        for (int j = 0; j < nHeight; j++)
        {
            p->ctrl[i][j].qv.xyz[nFirst] = (float)xStep;
            p->ctrl[i][j].qv.xyz[nSecond] = (float)yStep;
            p->ctrl[i][j].qv.xyz[nOrientation] = b->maxs[nOrientation];
            yStep = (int)((float)yStep + yAdj);
        }
        xStep = (int)((float)xStep + xAdj);
    }
    p->radMat[g_qeglobals.activeMaterial] = g_qeglobals.d_texturewin.texdef.radMat;
    Patch_Naturalize2(p, 0);
    if (p->type & 0x40)
        Patch_PlanarLightmap(p, 1, 16.0f);
    else
        Patch_NaturalLightmap(p, 1, 16.0f);
    p->flag_382f = 1;
    p->value_3834 = 16.0f;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
    brushdef_t *def = AddBrushForPatch(p, owner->def);
    brush_t *nb = Brush_AddInstance(def, owner);
    Brush_AddToList(nb, &active_brushes);
    if (bDeleteSource)
    {
        Select_Delete();
        Select_Brush(nb, 1, 1, 0);
    }
    return nb;
}

// Retail 0x004296f0: terrain variant of 0x004293f0.
brush_t *Create_Terrain(int nWidth, int nHeight, int nOrientation, bool bDeleteSource, bool bOverride)
{
    if (nHeight < 2 || nHeight > 15 || nWidth < 2 || nWidth > 15)
    {
        Sys_Printf("Invalid terrain width or height.\n");
        return NULL;
    }
    if (!bOverride && !QE_SingleBrush())
    {
        Sys_Printf("Cannot generate a terrain from multiple selections.\n");
        return NULL;
    }
    patchMesh_t *p = MakeNewPatch();
    p->width = nWidth;
    p->height = nHeight;
    p->type = 0x40;
    int nFirst = 0;
    int nSecond = 1;
    if (nOrientation == 0)
    {
        nFirst = 1;
        nSecond = 2;
    }
    else if (nOrientation == 1)
        nSecond = 2;
    brush_t *sel = selected_brushes.next;
    brushdef_t *b = sel->def;
    entityInst_t *owner = sel->owner;
    int xStep = (int)b->mins[nFirst];
    float xAdj = abs((b->maxs[nFirst] - b->mins[nFirst]) / (float)(nWidth - 1));
    float yAdj = abs((b->maxs[nSecond] - b->mins[nSecond]) / (float)(nHeight - 1));
    for (int i = 0; i < nWidth; i++)
    {
        int yStep = (int)b->mins[nSecond];
        for (int j = 0; j < nHeight; j++)
        {
            p->ctrl[i][j].qv.xyz[nFirst] = (float)xStep;
            p->ctrl[i][j].qv.xyz[nSecond] = (float)yStep;
            p->ctrl[i][j].qv.xyz[nOrientation] = b->maxs[nOrientation];
            yStep = (int)((float)yStep + yAdj);
        }
        xStep = (int)((float)xStep + xAdj);
    }
    p->radMat[g_qeglobals.activeMaterial] = g_qeglobals.d_texturewin.texdef.radMat;

    Patch_Naturalize2(p, 0);
    if (p->type & 0x40)
        Patch_PlanarLightmap(p, 1, 16.0f);
    else
        Patch_NaturalLightmap(p, 1, 16.0f);
    p->flag_382f = 1;
    p->value_3834 = 16.0f;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
    brushdef_t *def = AddBrushForPatch(p, owner->def);
    brush_t *nb = Brush_AddInstance(def, owner);
    Brush_AddToList(nb, &active_brushes);
    if (bDeleteSource)
    {
        Select_Delete();
        Select_Brush(nb, 1, 1, 0);
    }
    return nb;
}

// Retail 0x00429a00: find the two selected control points of one patch and check they share a row or column.
bool Patch_FindVertPair(patchMesh_t *patch, PatchPair *pPair)
{
#line 1698
    assert( patch );
#line 1699
    assert( pPair );
    PatchControl *pdvFound[2];
    pdvFound[0] = NULL;
    pdvFound[1] = NULL;
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        PatchControl *c = (PatchControl *)g_qeglobals.d_move_points[i];
        if (c >= &patch->ctrl[0][0] && c <= &patch->ctrl[15][15])
        {
            if (!pdvFound[0])
                pdvFound[0] = c;
            else if (!pdvFound[1])
                pdvFound[1] = c;
            else
                return false;
        }
    }
    if (!pdvFound[1])
        return false;
    for (int i = 0; i < 2; i++)
    {
        int index = pdvFound[i] - &patch->ctrl[0][0];
        pPair->x[i] = index / 16;
        pPair->y[i] = index - pPair->x[i] * 16;
#line 1725
        assert( pdvFound[i] == &patch->ctrl[pPair->x[i]][pPair->y[i]] );
    }
    if (pPair->x[0] == pPair->x[1] || pPair->y[0] == pPair->y[1])
        return true;
    Sys_Printf("selected vertices must be on the same column or row\n");
    return false;
}





// Retail 0x00429bc0: the row or column shared by every selected control of a patch.
bool Patch_FindSelectedRowCol(patchMesh_t *patch, int *px, int *py)
{
#line 1746
    assert(patch);
    assert(px);
    assert(py);
    *px = -1;
    *py = -1;
    bool found = false;
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        PatchControl *pdv = (PatchControl *)g_qeglobals.d_move_points[i];
        if (pdv < &patch->ctrl[0][0] || pdv > &patch->ctrl[15][15])
            continue;
        int idx = (int)(pdv - &patch->ctrl[0][0]);
        int x = idx / 16;
        int y = idx - x * 16;
#line 1762
        assert(pdv == &patch->ctrl[x][y]);
        if (!found)
        {
            *px = x;
            *py = y;
            found = true;
        }
        else
        {
            if (*px != x)
                *px = -1;
            if (*py != y)
                *py = -1;
        }
    }
    if (!found)
        return false;
    if (*px >= 0 && *py >= 0)
        return false;
    if (*px < 0 && *py < 0)
    {
        Sys_Printf("selected vertices must be on the same column or row\n");
        return false;
    }
    return true;
}

int PointInMoveList(PatchControl *v)
{
    for (int i = 0; i < g_qeglobals.d_num_move_points; ++i)
    {
        if (v == (PatchControl *)g_qeglobals.d_move_points[i])
            return i;
    }
    return -1;
}

int Vec3CompareEpsilon(const vec3_t v1, const vec3_t v2);

// Retail 0x00429e20: index of the point nearest enough to v in the 0x10f8d8c table, or -1.
int PatchPoints2_Find(const float *v)
{
    for (int i = 0; i < g_qeglobals.d_numPatchPoints2; i++)
    {
        const float *t = g_qeglobals.d_patchPoints2[i];



        if (Vec3DistanceSq(v, t) < 0.01)
            return i;
    }
    return -1;
}

// Retail 0x00429e90: same search over the 0x10c8d88 table.
int PatchPoints_Find(const float *v)
{
    for (int i = 0; i < g_qeglobals.d_numPatchPoints; i++)
    {
        const float *t = g_qeglobals.d_patchPoints[i];



        if (Vec3DistanceSq(v, t) < 0.01)
            return i;
    }
    return -1;
}

// index of the selected control point at v, or -1
int PointValueInMoveList(const vec3_t v)
{
    for (int i = 0; i < g_qeglobals.d_num_move_points; ++i)
    {
        if (Vec3CompareEpsilon(v, (const float *)g_qeglobals.d_move_points[i]))
            return i;
    }
    return -1;
}


// Retail 0x00429f40: remove the control point equal to v from the selection list.
void RemovePointFromMoveList(const float *v)
{
    int i;
    while ((i = PointValueInMoveList(v)) >= 0)
    {
        for (int j = i; j < g_qeglobals.d_num_move_points - 1; j++)
            g_qeglobals.d_move_points[j] = g_qeglobals.d_move_points[j + 1];
        g_qeglobals.d_num_move_points--;
    }
}

// Retail 0x00429fe0: true if every control of column col is flagged or in the selection list.
bool ColumnSelected(patchMesh_t *p, int col)
{
    for (int i = 0; i < p->height; i++)
    {
        PatchControl *c = &p->ctrl[col][i];
        if (!(c->flags_34 & 2) && PointInMoveList(c) == -1)
            return false;
    }
    return true;
}

// Retail 0x0042a040: add a control to the selection list (front if the patch is the first selected brush's).
void Patch_AddMovePoint(patchMesh_t *p, PatchControl *c)
{
    if (g_qeglobals.d_num_move_points != 0 && p->symbiot == selected_brushes.next->def && selected_brushes.prev != selected_brushes.next)
    {
        memmove(&g_qeglobals.d_move_points[1], &g_qeglobals.d_move_points[0], g_qeglobals.d_num_move_points * 4);
        g_qeglobals.d_move_points[0] = (float *)c;
    }
    else
        g_qeglobals.d_move_points[g_qeglobals.d_num_move_points] = (float *)c;
    g_qeglobals.d_num_move_points++;
}

// Retail 0x0042a0a0: add a control point to the move list, plus every coincident point of the selected patches.
void Patch_SelectCtrlPoint(patchMesh_t *p, PatchControl *pt, bool bWeld)
{
    int viewType = g_pParentWnd->m_pActiveXY->m_nViewType;
    int axis0 = viewType == 0;
    int axis1 = (viewType != 2) + 1;
    Patch_AddMovePoint(p, pt);
    if ((!g_PrefsDlg.m_bPatchWeld && !g_PrefsDlg.m_bPatchDrillDown) || !bWeld)
        return;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 1908
        assert( b->patch->def == b->def->patch );
        patchMesh_t *pm = b->patch->def;
        for (int w = 0; w < pm->width; w++)
        {
            for (int h = 0; h < pm->height; h++)
            {
                if (g_PrefsDlg.m_bPatchWeld && Vec3CompareEpsilon(pt->qv.xyz, pm->ctrl[w][h].qv.xyz) && PointInMoveList(&pm->ctrl[w][h]) == -1)
                {
                    Patch_AddMovePoint(pm, &pm->ctrl[w][h]);
                    continue;
                }
                if (g_PrefsDlg.m_bPatchDrillDown && g_nPatchClickedView != 1)
                {
                    if (abs(pt->qv.xyz[axis0] - pm->ctrl[w][h].qv.xyz[axis0]) <= 0.001f
                        && abs(pt->qv.xyz[axis1] - pm->ctrl[w][h].qv.xyz[axis1]) <= 0.001f
                        && PointInMoveList(&pm->ctrl[w][h]) == -1)
                        Patch_AddMovePoint(pm, &pm->ctrl[w][h]);
                }
            }
        }
    }
}

// Retail 0x0042a3a0: select one row (every column's control) of a patch.
void SelectRow(patchMesh_t *p, int row, bool bMulti)
{
    if (!bMulti)
        g_qeglobals.d_num_move_points = 0;
    for (int i = 0; i < p->width; i++)
    {
        if (!(p->ctrl[i][row].flags_34 & 2))
            Patch_SelectCtrlPoint(p, &p->ctrl[i][row], 0);
    }
}

// Retail 0x0042a3f0: select one column of a patch.
void Patch_SelectColumn(patchMesh_t *p, int col, bool bMulti)
{
    if (!bMulti)
        g_qeglobals.d_num_move_points = 0;
    for (int i = 0; i < p->height; i++)
    {
        if (!(p->ctrl[col][i].flags_34 & 2))
            Patch_SelectCtrlPoint(p, &p->ctrl[col][i], 0);
    }
}

// Retail 0x0042a440: select control (x, y) when its neighbour (x + dx, y + dy) is selected.
void Patch_SelectNeighbor(patchMesh_t *p, bool bMulti, int x, int y, int dx, int dy)
{
    if (x + dx >= 0 && x + dx < p->width && y + dy >= 0 && y + dy < p->height)
    {
        if (PointInMoveList(&p->ctrl[x + dx][y + dy]) != -1 && !(p->ctrl[x][y].flags_34 & 2))
        {
            if (!bMulti)
                RemovePointFromMoveList(p->ctrl[x + dx][y + dy].qv.xyz);
            Patch_SelectCtrlPoint(p, &p->ctrl[x][y], 0);
        }
    }
}

// Retail 0x0042a4b0: spread the selection by (dx, dy), sweeping away from the direction of travel.
void Patch_ShiftCtrlSelectByDelta(patchMesh_t *p, int dx, int dy, bool bMulti)
{
    if (dx < 0)
    {
        for (int x = p->width - 1; x >= 0; x--)
            for (int y = 0; y < p->height; y++)
                Patch_SelectNeighbor(p, bMulti, x, y, dx, dy);
    }
    else if (dy < 0)
    {
        for (int x = 0; x < p->width; x++)
            for (int y = p->height - 1; y >= 0; y--)
                Patch_SelectNeighbor(p, bMulti, x, y, dx, dy);
    }
    else
    {
        for (int x = 0; x < p->width; x++)
            for (int y = 0; y < p->height; y++)
                Patch_SelectNeighbor(p, bMulti, x, y, dx, dy);
    }
    g_nUpdateBits = -1;
}

// Retail 0x0042a7f0: spread the control selection of every selected patch (curve edit modes 1 and 4).
bool Patch_ShiftSelection(int dx, int dy, bool bMulti)
{
    if (g_qeglobals.d_select_mode != 1 && g_qeglobals.d_select_mode != 4)
        return false;
    bool done = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->patch)
        {
#line 2041
            assert( b->patch->def == b->def->patch );
            Patch_ShiftCtrlSelectByDelta(b->patch->def, dx, dy, bMulti);
            done = true;
        }
    }
    return done;
}

// Retail 0x0042a890: click-select the control at point (a single control, a row or a column).
void Patch_ClickControlPoint(const float *point, bool bMulti, bool bColumn)
{
    if (!g_bSameView && !bMulti && !bColumn)
    {
        g_bSameView = 1;
        return;
    }
    for (brush_t *pb = selected_brushes.next; pb != &selected_brushes; pb = pb->next)
    {
        if (!pb->patch)
            continue;
#line 2068
        assert(pb->patch->def == pb->def->patch);
        patchMesh_t *p = pb->patch->def;
        for (int x = 0; x < p->width; x++)
        {
            for (int y = 0; y < p->height; y++)
            {
                if (!Vec3CompareEpsilon(point, p->ctrl[x][y].qv.xyz))
                    continue;
                if (g_qeglobals.bLockPatchVerts)
                {
                    g_qeglobals.d_num_move_points = 0;
                    p->ctrl[x][y].flags_34 |= 2;
                }
                else if (g_qeglobals.bUnlockPatchVerts)
                {
                    g_qeglobals.d_num_move_points = 0;
                    p->ctrl[x][y].flags_34 &= ~2;
                }
                else if (PointInMoveList(&p->ctrl[x][y]) == -1)
                {
                    if (bColumn)
                    {
                        Patch_SelectColumn(p, x, bMulti);
                        return;
                    }
                    if (!bMulti)
                        g_qeglobals.d_num_move_points = 0;
                    if (!(p->ctrl[x][y].flags_34 & 2))
                        Patch_SelectCtrlPoint(p, &p->ctrl[x][y], 1);
                    return;
                }
                else if (bColumn)
                {
                    if (ColumnSelected(p, x))
                        SelectRow(p, y, bMulti);
                    else
                        Patch_SelectColumn(p, x, bMulti);
                    return;
                }
                else if (g_bSameView)
                {
                    RemovePointFromMoveList(point);
                    return;
                }
            }
        }
    }
}

// Retail 0x0042ab00: 2D cross-product term of three points (eax, ecx, edx).
float TriangleArea2D(const vec2_t p0, const vec2_t p1, const vec2_t p2)
{
    return (p1[1] - p0[1]) * p2[0] + (p2[1] - p1[1]) * p0[0] + (p0[1] - p2[1]) * p1[0];
}

// Retail 0x0042ab20: move the selected controls by delta and rebuild their patches.
void Patch_UpdateSelected(const float *delta)
{
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
        VectorAdd(g_qeglobals.d_move_points[i], delta, g_qeglobals.d_move_points[i]);
    for (brush_t *pb = selected_brushes.next; pb != &selected_brushes; pb = pb->next)
    {
        if (!pb->patch)
            continue;
#line 2153
        assert(pb->patch->def == pb->def->patch);
        patchMesh_t *p = pb->patch->def;
        g_qeglobals.d_numpoints = 0;
        for (int x = 0; x < p->width; x++)
        {
            for (int y = 0; y < p->height; y++)
            {
                VectorCopy(p->ctrl[x][y].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
                if (g_qeglobals.d_numpoints < 0x7ff)
                    g_qeglobals.d_numpoints++;
            }
        }
        Patch_Rebuild(p, true);
    }
}

// Retail 0x0042ac60: soft-selection weight of a point by its distance to the nearest selected control.
float SoftSelect_PointWeight(const float *xyz)
{
    float weight = CurveEdit_GetAmplitude();
    if (weight == 0.0f)
        return 0.0f;
    float inner = CurveEdit_GetInnerRadius();
    float innerSq = inner * inner;
    float outer = CurveEdit_GetOuterRadius();
    float outerSq = outer * outer;
    float best = 3.4028235e38f;
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        const float *pt = (const float *)g_qeglobals.d_move_points[i];
        float dx = xyz[0] - pt[0];
        float dy = xyz[1] - pt[1];
        float distSq = dy * dy + dx * dx;
        if (distSq <= innerSq)
            return weight;
        if (best > distSq)
            best = distSq;
    }
    if (best >= outerSq)
        return 0.0f;
    float t = (sqrt(best) - inner) / (outer - inner);
    t = 1.0f - (3.0f - (t + t)) * t * t;
    return t * weight;
}

// Retail 0x0042ad80: soft-selection weight of a control at xy distance from point.
float SoftSelect_RadialWeight(const float *xyz, const float *point, float inner, float outer, float strength)
{
    float dx = xyz[0] - point[0];
    float dy = xyz[1] - point[1];
    float distSq = dy * dy + dx * dx;
    if (distSq <= inner * inner)
        return strength;
    if (distSq >= outer * outer)
        return 0.0f;
    float t = (sqrt(distSq) - inner) / (outer - inner);
    t = 1.0f - (3.0f - (t + t)) * t * t;
    return t * strength;
}

#include "AdvCurveDlg.h"

// Retail 0x0042ae30: raise every unlocked control point by its falloff weight times delta.
void Patch_SoftRaise(patchMesh_t *p, float delta)
{
    for (int w = 0; w < p->width; w++)
    {
        for (int h = 0; h < p->height; h++)
        {
            if (p->ctrl[w][h].flags_34 & 2)
                continue;
            float weight = SoftSelect_PointWeight(p->ctrl[w][h].qv.xyz);
            if (weight != 0.0f)
                p->ctrl[w][h].qv.xyz[2] += weight * delta;
        }
    }
    Patch_Rebuild(p, true);
}

void BrushList_SoftRaise(brush_t *list, float offset)
{
    for (brush_t *b = list->next; b != list; b = b->next)
    {
        if (b->patch)
        {
#line 2287
            assert( b->patch->def == b->def->patch );
            Patch_SoftRaise(b->patch->def, offset);
        }
    }
}

void SoftSelect_Raise(float offset)
{
    if (SendMessageA(g_curveDialog.control_0598.m_hWnd, 0xf0, 0, 0))
        BrushList_SoftRaise(&active_brushes, offset);
    BrushList_SoftRaise(&selected_brushes, offset);
}


bool SelectedPatches_Ray(const float *origin, const float *dir, unsigned char *hitInfo, float *hit)
{
    float frac;
    unsigned char info[4];
    float best = 3.4028235e38f;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->patch && !b->hiddenBrush && !BrushDef_IsFiltered(b->def)
            && Patch_Ray(origin, dir, b->patch, &frac, 0, 0, info, 0) && best > frac)
        {
            best = frac;
            if (hitInfo)
            {
                hitInfo[0] = info[0];
                hitInfo[1] = info[1];
                hitInfo[2] = info[2];
                hitInfo[3] = info[3];
            }
        }
    }
    for (brush_t *b = active_brushes.next; b && b != &active_brushes; b = b->next)
    {
        {
            if (b->patch && !b->hiddenBrush && !BrushDef_IsFiltered(b->def)
                && Patch_Ray(origin, dir, b->patch, &frac, 0, 0, info, 0) && best > frac)
            {
                best = frac;
                if (hitInfo)
                {
                    hitInfo[0] = info[0];
                    hitInfo[1] = info[1];
                    hitInfo[2] = info[2];
                    hitInfo[3] = info[3];
                }
            }
        }
    }
    if (best == 3.4028235e38f)
        return false;
    VectorMA(origin, best, dir, hit);
    return true;
}

// the first argument is the PatchControl; the two callbacks never read it
typedef float (*PatchPaintFunc)(int c, int component, float value, float delta, float weight);


// Retail 0x0042b0f0: apply a soft-selection brush stroke to one patch (height and vertex colors).
void Patch_Paint(brush_t *b, int flags, const float *point, float delta, PatchPaintFunc func)
{
    float strength = CurveEdit_GetAmplitude();
    if (strength == 0.0f)
        return;
    float inner = CurveEdit_GetInnerRadius();
    float outer = CurveEdit_GetOuterRadius();
    if (PointToBoxDistSq(point, b->def->mins, b->def->maxs) > outer * outer)
        return;
    if (FilterBrush(b))
        return;
    bool changed = false;
#line 2390
    assert( b->patch->def == b->def->patch );
    patchMesh_t *p = b->patch->def;
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            if (p->ctrl[i][j].flags_34 & 2)
                continue;
            float weight = SoftSelect_RadialWeight(p->ctrl[i][j].qv.xyz, point, inner, outer, strength);
            if (weight == 0.0f)
                continue;
            changed = true;
            if (!p->undoSaved)
            {
                p->undoSaved = 1;
                Undo_AddBrush(p->symbiot);
            }
            if (flags & 1)
                p->ctrl[i][j].qv.xyz[2] = func((int)&p->ctrl[i][j], 0, p->ctrl[i][j].qv.xyz[2], delta, weight);
            if (flags & 8)
                p->ctrl[i][j].color_28[0] = I_fround(min(255.0f, max(0.0f, func((int)&p->ctrl[i][j], 3, p->ctrl[i][j].color_28[0], delta * 0.0625f, weight))));
            if (flags & 4)
                p->ctrl[i][j].color_28[1] = I_fround(min(255.0f, max(0.0f, func((int)&p->ctrl[i][j], 2, p->ctrl[i][j].color_28[1], delta * 0.0625f, weight))));
            if (flags & 2)
                p->ctrl[i][j].color_28[2] = I_fround(min(255.0f, max(0.0f, func((int)&p->ctrl[i][j], 1, p->ctrl[i][j].color_28[2], delta * 0.0625f, weight))));
            if (flags & 0x10)
                p->ctrl[i][j].color_28[3] = I_fround(min(255.0f, max(0.0f, func((int)&p->ctrl[i][j], 4, p->ctrl[i][j].color_28[3], delta * 0.0625f, weight))));
        }
    }
    if (changed)
        Patch_Rebuild(p, true);
}

// Retail 0x0042b640
void BrushList_Paint(brush_t *list, int flags, const float *point, float delta, PatchPaintFunc func)
{
    for (brush_t *b = list->next; b != list; b = b->next)
    {
        if (b->patch)
            Patch_Paint(b, flags, point, delta, func);
    }
}

// Retail 0x0042b680
void SoftSelect_Paint(int flags, const float *point, float delta, PatchPaintFunc func)
{
    if (SendMessageA(g_curveDialog.control_0598.m_hWnd, 0xf0, 0, 0))
        BrushList_Paint(&active_brushes, flags, point, delta, func);
    BrushList_Paint(&selected_brushes, flags, point, delta, func);
}

// Retail 0x0042b6d0
float Paint_Add(int unused1, int unused2,
                    float offset, float factor, float scale)
{
    return factor * scale + offset;
}

static float paintAverage[5];
static float paintWeights[5];

// Retail 0x0042b6e0: blend a component toward its accumulated value.
float Paint_BlendToAverage(int unused1, int index, float value, float delta, float weight)
{
    float t = max(0.0f, min(1.0f, delta * weight));
    return (1.0f - t) * value + t * paintAverage[index];
}


// Retail 0x0042b760, 45 B: weighted control-point accumulator callback (5 components).
float Paint_Accumulate(int unused1, int index, float value, int unused2, float weight)
{
    paintAverage[index] += value * weight;
    paintWeights[index] += weight;
    return value;
}

// Retail 0x0042b790: twin of 0x0042b6e0.
float Paint_BlendToAverage2(int unused1, int index, float value, float delta, float weight)
{
    float t = max(0.0f, min(1.0f, delta * weight));
    return (1.0f - t) * value + t * paintAverage[index];
}


// Retail 0x0042b810: value-noise offset, seeded per component from the weights table.
float Paint_Noise(int c, int index, float value, float delta, float weight)
{
    const float *xyz = (const float *)c;
    float scale = (float)(g_qeglobals.d_gridsize << 5);
    float x = xyz[0] / scale;
    float y = xyz[1] / scale;
    float z = xyz[2] / scale;
    float w = paintWeights[index];
    return Com_NoiseGet4f(x, y, z, w) * delta * weight + value;
}



// Retail 0x0042b870: patch paint at the picked point, by the curve dialog's paint mode.
void AdvPatchEdit_ShowHeight(int buttons, const float *origin, const float *dir)
{
    // noise seed; retail 0x124a184 sits in Pmesh's initialized-static block
    static float paintNoiseTime = 0.0f;
    vec3_t hit;
    if ((buttons == 1 || buttons == 2) && SelectedPatches_Ray(origin, dir, NULL, hit))
    {
    float scale = 1.0f;
    if (buttons != 1)
        scale = -1.0f;
    int flags = 0;
    if (((CButton *)g_curveDialog.GetDlgItem(1469))->GetCheck())
        flags = 1;
    if (((CButton *)g_curveDialog.GetDlgItem(1470))->GetCheck())
        flags |= 0xe;
    else
    {
        if (((CButton *)g_curveDialog.GetDlgItem(1471))->GetCheck())
            flags |= 2;
        if (((CButton *)g_curveDialog.GetDlgItem(1472))->GetCheck())
            flags |= 4;
        if (((CButton *)g_curveDialog.GetDlgItem(1473))->GetCheck())
            flags |= 8;
    }
    if (((CButton *)g_curveDialog.GetDlgItem(1474))->GetCheck())
        flags |= 0x10;
    switch (g_curveDialog.GetPaintMode())
    {
    case 0:
        SoftSelect_Paint(flags, hit, (float)g_qeglobals.d_gridsize * scale * 0.5f, Paint_Add);
        break;
    case 1:
        break;
    case 2:
        paintAverage[0] = g_curveDialog.GetHeight();
        if (scale < 0.0f)
        {
            paintAverage[1] = 255.0f;
            paintAverage[2] = 255.0f;
            paintAverage[3] = 255.0f;
            paintAverage[4] = 255.0f;
        }
        else
        {
            COLORREF color = g_curveDialog.GetColor();
            paintAverage[1] = GetRValue(color);
            paintAverage[2] = GetGValue(color);
            paintAverage[3] = GetBValue(color);
            paintAverage[4] = g_curveDialog.GetAlpha();
        }
        SoftSelect_Paint(flags, hit, 1.0f, Paint_BlendToAverage);
        break;
    case 3:
        memset(paintAverage, 0, sizeof(paintAverage));
        memset(paintWeights, 0, sizeof(paintWeights));
        SoftSelect_Paint(flags, hit, 0.0f, (PatchPaintFunc)Paint_Accumulate);
        if (paintWeights[0] != 0.0f)
            paintAverage[0] /= paintWeights[0];
        else
            flags &= ~1;
        if (paintWeights[1] != 0.0f)
            paintAverage[1] /= paintWeights[1];
        else
            flags &= ~2;
        if (paintWeights[2] != 0.0f)
            paintAverage[2] /= paintWeights[2];
        else
            flags &= ~4;
        if (paintWeights[3] != 0.0f)
            paintAverage[3] /= paintWeights[3];
        else
            flags &= ~8;
        if (paintWeights[4] != 0.0f)
            paintAverage[4] /= paintWeights[4];
        else
            flags &= ~0x10;
        if (flags)
            SoftSelect_Paint(flags, hit, CurveEdit_GetAmplitude() * (float)g_qeglobals.d_gridsize * 0.01f, Paint_BlendToAverage2);
        break;
    case 4:
        paintWeights[0] = paintNoiseTime;
        paintWeights[1] = paintNoiseTime;
        paintWeights[2] = paintNoiseTime;
        paintWeights[3] = paintNoiseTime;
        paintWeights[4] = paintNoiseTime;
        paintNoiseTime += 1.0f;
        SoftSelect_Paint(flags, hit, CurveEdit_GetAmplitude(), Paint_Noise);
        break;
    case 5:
    {
        unsigned char info[4];
        if (!SelectedPatches_Ray(origin, dir, info, hit))
            return;
        paintAverage[0] = hit[2];
        paintAverage[1] = info[2];
        paintAverage[2] = info[1];
        paintAverage[3] = info[0];
        paintAverage[4] = info[3];
        g_curveDialog.SetHeight(hit[2]);
        g_curveDialog.SetColor(RGB(info[2], info[1], info[0]));
        g_curveDialog.SetAlpha(info[3]);
        break;
    }
    }
    }
}

void Patch_ClearUndoFlags(brush_t *list)
{
    for (brush_t *b = list->next; b != list; b = b->next)
    {
        if (b->patch)
        {
#line 2640
            assert( b->patch->def == b->def->patch );
            b->patch->def->undoSaved = 0;
        }
    }
}


bool Patch_Paint_Start()
{
    Undo_Start("patch painting");

    if (SendMessageA(g_curveDialog.control_0598.m_hWnd, 0xf0, 0, 0))
        Patch_ClearUndoFlags(&active_brushes);
    Patch_ClearUndoFlags(&selected_brushes);
    return true;
}


// Retail 0x0042bde0: clear the hit flag on every patch in a brush list and restore its undo id.
bool BrushList_EndPaint(brush_t *list)
{
    for (brush_t *b = list->next; b != list; b = b->next)
    {
        if (!b->patch)
            continue;
#line 2668
        assert( b->patch->def == b->def->patch );
        if (b->patch->def->undoSaved)
        {
            b->def->patch->undoSaved = 0;
            brushdef_t *def = b->def;
            undo_t *u = g_lastundo;
            if (u && u->done == 0)
            {
                def->undoId = u->id;
                entity_t *e = def->owner;
                if (e->eclass->fixedsize)
                    e->undoId = u->id;
            }
        }
    }
    return true;
}

void SoftSelect_EndPaint()
{
    if (g_curveDialog.GetPaintMode() == 5)
        g_curveDialog.AdvPatchEdit_SetMode(2);
    if (SendMessageA(g_curveDialog.control_0598.m_hWnd, 0xf0, 0, 0))
        BrushList_EndPaint(&active_brushes);
    BrushList_EndPaint(&selected_brushes);
    Undo_End();
}

// Retail 0x0042bf10: apply a curve-edit move: patch paint for the detail drag mode, else move the selection.
void Patch_MoveSelectedPoints(const float *v)
{
    if (g_curveDialog.IsSoftSelectActive() && g_curveDialog.GetPaintMode() == 1)
        SoftSelect_Raise(v[2]);
    else
        Patch_UpdateSelected(v);
}


void Vec4Lerp(const float *a, const float *b, float *out, float t);






// Draws the part of each ring segment inside triangle a,b,c, lifted onto its plane.
int DrawRingInTriangle(vec3_t *ring, int ringCount, const float *a, const float *b, const float *c, const unsigned int *color,
                 int vertCount, int maxVerts, GfxPointVertex *verts)
{
    float edge[3][3];
    float dist[2][3];
    float offset[3];
    float planeX;
    float planeY;
    float planeDist;
    float pts[2][3];
    bool first;
    float t;
    float d1;
    float d2;
    int i;
    int j;
    int k;

    /* stand-in: dead stores, they only make the compiler number edge[k][1] before
       edge[k][0] so the x87 operand order in the ring loop matches retail */
    edge[0][1] = 0;
    edge[1][1] = 0;
    edge[2][1] = 0;
    edge[0][0] = b[1] - a[1];
    edge[0][1] = a[0] - b[0];
    edge[0][2] = edge[0][1] * a[1] + edge[0][0] * a[0];
    edge[1][0] = c[1] - b[1];
    edge[1][1] = b[0] - c[0];
    edge[1][2] = edge[1][1] * b[1] + edge[1][0] * b[0];
    edge[2][0] = a[1] - c[1];
    edge[2][1] = c[0] - a[0];
    edge[2][2] = edge[2][0] * c[0] + edge[2][1] * c[1];
    j = ringCount - 1;
    for (k = 0; k < 3; k++)
        dist[1][k] = edge[k][1] * ring[j][1] + edge[k][0] * ring[j][0] - edge[k][2];
    first = true;
    planeX = 0;
    planeY = 0;
    planeDist = 0;
    for (i = 0; i < ringCount; j = i++)
    {
        for (k = 0; k < 3; k++)
            dist[i & 1][k] = edge[k][1] * ring[i][1] + edge[k][0] * ring[i][0] - edge[k][2];
        if (dist[0][0] > 0 && dist[1][0] > 0)
            continue;
        if (dist[0][1] > 0 && dist[1][1] > 0)
            continue;
        if (dist[0][2] > 0 && dist[1][2] > 0)
            continue;
        VectorCopy(ring[j], pts[0]);
        VectorCopy(ring[i], pts[1]);
        for (k = 0; k < 3; k++)
        {
            d1 = edge[k][1] * pts[0][1] + edge[k][0] * pts[0][0] - edge[k][2];
            d2 = edge[k][1] * pts[1][1] + edge[k][0] * pts[1][0] - edge[k][2];
            if (d1 > 0 && d2 > 0)
                goto next;
            if (d1 <= 0)
            {
                if (d2 <= 0)
                    continue;
                t = d2 - d1;
                pts[1][0] = (pts[0][0] * d2 - pts[1][0] * d1) / t;
                pts[1][1] = (pts[0][1] * d2 - pts[1][1] * d1) / t;
                pts[1][2] = (pts[0][2] * d2 - pts[1][2] * d1) / t;
            }
            else
            {
                t = d2 - d1;
                pts[0][0] = (pts[0][0] * d2 - pts[1][0] * d1) / t;
                pts[0][1] = (pts[0][1] * d2 - pts[1][1] * d1) / t;
                pts[0][2] = (pts[0][2] * d2 - pts[1][2] * d1) / t;
            }
        }
        if (first)
        {
            first = false;
            float dx = c[0] - b[0];
            float denom = (b[1] - c[1]) * a[0] + dx * a[1] + c[1] * b[0] - c[0] * b[1];
            if (denom == 0)
                continue;
            const float *vpn = g_pParentWnd->m_pCamWnd->m_Camera.vpn;
            float nx = (c[2] - b[2]) * a[1] + (b[1] - c[1]) * a[2] + c[1] * b[2] - c[2] * b[1];
            float ny = (b[2] - c[2]) * a[0] + dx * a[2] + b[0] * c[2] - c[0] * b[2];
            planeX = nx / denom;
            planeY = ny / denom;
            planeDist = a[2] - planeX * a[0] - planeY * a[1];
            VectorScale(vpn, -0.125f, offset);
        }
        pts[0][2] = planeX * pts[0][0] + planeY * pts[0][1] + planeDist;
        pts[1][2] = planeX * pts[1][0] + planeY * pts[1][1] + planeDist;
        VectorAdd(pts[0], offset, pts[0]);
        VectorAdd(pts[1], offset, pts[1]);
        vertCount = R_Add3DLine(verts, pts[0], pts[1], color, 1, vertCount, maxVerts);
next:;
    }
    return vertCount;
}

int Patch_DrawRings(patchMesh_t *p, const float *center, float radius1, float radius2, vec3_t *inner, int innerCount,
                 vec3_t *outer, int outerCount, const unsigned int *color, int vertCount, int maxVerts, GfxPointVertex *verts)
{
    mesh_t *cache = (mesh_t *)p->cache_3824;
    float radius1Sq = radius1 * radius1;
    float radius2Sq = radius2 * radius2;
#line 2877
    assert( radius1 < radius2 );
    float dist = 0;
    if (p->symbiot->mins[0] > center[0])
    {
        dist += (p->symbiot->mins[0] - center[0]) * (p->symbiot->mins[0] - center[0]);
    }
    else if (p->symbiot->maxs[0] < center[0])
    {
        dist += (p->symbiot->maxs[0] - center[0]) * (p->symbiot->maxs[0] - center[0]);
    }
    if (p->symbiot->mins[1] > center[1])
    {
        dist += (p->symbiot->mins[1] - center[1]) * (p->symbiot->mins[1] - center[1]);
    }
    else if (p->symbiot->maxs[1] < center[1])
    {
        dist += (p->symbiot->maxs[1] - center[1]) * (p->symbiot->maxs[1] - center[1]);
    }
    if (dist > radius1Sq && dist > radius2Sq)
        return vertCount;
    for (int i = 0; i < cache->height - 1; i++)
    {
        for (int j = 0; j < cache->width - 1; j++)
        {
            int idx = cache->width * i + j;
            const float *q[4];
            if (p->ctrl[j][i].flags_34 & 1)
            {
                q[0] = cache->verts[idx + 1].xyz;
                q[1] = cache->verts[idx + cache->width + 1].xyz;
                q[2] = cache->verts[idx + cache->width].xyz;
                q[3] = cache->verts[idx].xyz;
            }
            else
            {
                q[0] = cache->verts[idx].xyz;
                q[1] = cache->verts[idx + 1].xyz;
                q[2] = cache->verts[idx + cache->width + 1].xyz;
                q[3] = cache->verts[idx + cache->width].xyz;
            }
            float distSq[4];
            float maxDist = 0;
            for (int k = 0; k < 4; k++)
            {
                float dx = q[k][0] - center[0];
                float dy = q[k][1] - center[1];
                distSq[k] = dy * dy + dx * dx;
                if (maxDist < distSq[k])
                    maxDist = distSq[k];
            }
            if (maxDist > radius1Sq)
            {
                vertCount = DrawRingInTriangle(inner, innerCount, q[0], q[1], q[3], color, vertCount, maxVerts, verts);
                vertCount = DrawRingInTriangle(inner, innerCount, q[1], q[2], q[3], color, vertCount, maxVerts, verts);
            }
            if (maxDist > radius2Sq)
            {
                vertCount = DrawRingInTriangle(outer, outerCount, q[0], q[1], q[3], color, vertCount, maxVerts, verts);
                vertCount = DrawRingInTriangle(outer, outerCount, q[1], q[2], q[3], color, vertCount, maxVerts, verts);
            }
        }
    }
    return vertCount;
}


int Patch_DrawRadiusPoints(patchMesh_t *p, const float *center, float radius1, float radius2, int vertCount, int maxVerts, GfxPointVertex *verts)
{
    static const vec4_t radiusColors[2] = { { 1.0f, 1.0f, 0.0f, 1.0f }, { 1.0f, 0.25f, 0.25f, 1.0f } };
    float radius1Sq = radius1 * radius1;
    float radius2Sq = radius2 * radius2;
#line 2963
    assert( radius1 < radius2 );
    float dist = 0;
    if (p->symbiot->mins[0] > center[0])
    {
        dist += (p->symbiot->mins[0] - center[0]) * (p->symbiot->mins[0] - center[0]);
    }
    else if (p->symbiot->maxs[0] < center[0])
    {
        dist += (p->symbiot->maxs[0] - center[0]) * (p->symbiot->maxs[0] - center[0]);
    }
    if (p->symbiot->mins[1] > center[1])
    {
        dist += (p->symbiot->mins[1] - center[1]) * (p->symbiot->mins[1] - center[1]);
    }
    else if (p->symbiot->maxs[1] < center[1])
    {
        dist += (p->symbiot->maxs[1] - center[1]) * (p->symbiot->maxs[1] - center[1]);
    }
    if (dist > radius1Sq && dist > radius2Sq)
        return vertCount;
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            PatchControl *ctrl = &p->ctrl[i][j];
            float dx = ctrl->qv.xyz[0] - center[0];
            float dy = ctrl->qv.xyz[1] - center[1];
            float d = dy * dy + dx * dx;
            if (d >= radius2Sq)
                continue;
            float f;
            if (d <= radius1Sq)
                f = 1.0f;
            else
            {
                f = (sqrt(d) - radius1) / (radius2 - radius1);
                f = 1.0f - (3.0f - 2.0f * f) * f * f;
            }
            int n = (int)f;
            vec4_t color;
            Vec4Lerp(radiusColors[n], radiusColors[n + 1], color, f - (float)n);
            unsigned int packed;
            re.ColorToBytes(color, &packed);
            vertCount = Draw_AddPoint(ctrl->qv.xyz, &packed, 6, vertCount, maxVerts, verts);
        }
    }
    return vertCount;
}

#define PM_FRONT_FACE 0
#define PM_BACK_FACE 1


void Patch_Fill_FreeVisuals(patch_t *pm)
{
#line 3018
    assert( pm );
    if (!pm->vertHandle)
    {
#line 3022
        assert( !pm->indices[PM_FRONT_FACE] );
#line 3023
        assert( !pm->indices[PM_BACK_FACE] );
#line 3024
        assert( !pm->indexCount );
#line 3025
        assert( !pm->vertCount );
        return;
    }
    re.R_Ed_FreeVertices(pm->matHandle, pm->vertCount, pm->vertHandle);
    pm->matHandle = NULL;
    pm->vertHandle = NULL;
#line 3032
    assert( pm->indices[PM_BACK_FACE] == pm->indices[PM_FRONT_FACE] + pm->indexCount );
    delete[] pm->indices[PM_FRONT_FACE];
    pm->indices[PM_FRONT_FACE] = NULL;
    pm->indices[PM_BACK_FACE] = NULL;
    pm->indexCount = 0;
    pm->vertCount = 0;
}

class CMainFrame;


// Retail 0x0042cc50: drop the render data of a patch instance and mark it stale.
void Patch_InvalidateVis(patch_t *pm)
{
#line 3043
    assert( pm );
    if (!pm->vertHandle)
    {
#line 3047
        assert( !pm->indices[PM_FRONT_FACE] );
#line 3048
        assert( !pm->indices[PM_BACK_FACE] );
#line 3049
        assert( !pm->indexCount );
#line 3050
        assert( !pm->vertCount );
        return;
    }
    pm->vertHandle = NULL;
#line 3055
    assert( pm->indices[PM_BACK_FACE] == pm->indices[PM_FRONT_FACE] + pm->indexCount );
    delete[] pm->indices[PM_FRONT_FACE];
    pm->indices[PM_FRONT_FACE] = NULL;
    pm->indices[PM_BACK_FACE] = NULL;
    pm->indexCount = 0;
    pm->vertCount = 0;
    pm->version = pm->def->version - 1;
}

// Retail 0x0042ce10: build the render vertex and index data of a patch instance from its subdivided mesh.
void Patch_BuildVisuals(patch_t *pm)
{
    Patch_Fill_FreeVisuals(pm);
    mesh_t *mesh = (mesh_t *)pm->def->cache_3824;
    pm->vertCount = mesh->width * mesh->height;
    vec3_t *xyz = new vec3_t[pm->vertCount];
    vec3_t *tangent = new vec3_t[pm->vertCount];
    vec3_t *binormal = new vec3_t[pm->vertCount];
    vec3_t *normal = new vec3_t[pm->vertCount];
    vec2_t *st = new vec2_t[pm->vertCount];
    unsigned int *color = new unsigned int[pm->vertCount];
    for (int i = 0; i < pm->vertCount; i++)
    {
        OrientationPosToWorld(&g_qeglobals.d_orient, mesh->verts[i].xyz, xyz[i]);
        VectorSet(tangent[i], 1.0f, 0.0f, 0.0f);
        VectorSet(binormal[i], 0.0f, 1.0f, 0.0f);
        VectorCopy(mesh->verts[i].normal, normal[i]);
        Vector2Copy(mesh->verts[i].st, st[i]);
        color[i] = *(unsigned int *)mesh->verts[i].color;
    }
    pm->matHandle = pm->def->radMat[g_qeglobals.activeMaterial]->handle;
    pm->vertHandle = re.Editor_AllocVertices((int)pm->matHandle, pm->vertCount, xyz[0], tangent[0], binormal[0], normal[0], st[0], color);
    delete[] color;
    delete[] st;
    delete[] normal;
    delete[] binormal;
    delete[] tangent;
    delete[] xyz;
    pm->indexCount = 6 * (mesh->height - 1) * (mesh->width - 1);
    pm->indices[PM_FRONT_FACE] = new unsigned short[pm->indexCount * 2];
    pm->indices[PM_BACK_FACE] = pm->indices[PM_FRONT_FACE] + pm->indexCount;
    int indexCount = 0;
    for (int y = 0; y < mesh->height - 1; y++)
    {
        for (int x = 0; x < mesh->width - 1; x++)
        {
            if (pm->def->type == 0x40 && (pm->def->ctrl[x][y].flags_34 & 1))
            {
                pm->indices[PM_FRONT_FACE][indexCount + 0] = (unsigned short)(mesh->width * y + x);
                pm->indices[PM_FRONT_FACE][indexCount + 1] = (unsigned short)(mesh->width * (y + 1) + x + 1);
                pm->indices[PM_FRONT_FACE][indexCount + 2] = (unsigned short)(mesh->width * y + x + 1);
                pm->indices[PM_FRONT_FACE][indexCount + 3] = (unsigned short)(mesh->width * (y + 1) + x + 1);
                pm->indices[PM_FRONT_FACE][indexCount + 4] = (unsigned short)(mesh->width * y + x);
                pm->indices[PM_FRONT_FACE][indexCount + 5] = (unsigned short)(mesh->width * (y + 1) + x);
            }
            else
            {
                pm->indices[PM_FRONT_FACE][indexCount + 0] = (unsigned short)(mesh->width * y + x);
                pm->indices[PM_FRONT_FACE][indexCount + 1] = (unsigned short)(mesh->width * (y + 1) + x);
                pm->indices[PM_FRONT_FACE][indexCount + 2] = (unsigned short)(mesh->width * y + x + 1);
                pm->indices[PM_FRONT_FACE][indexCount + 3] = (unsigned short)(mesh->width * y + x + 1);
                pm->indices[PM_FRONT_FACE][indexCount + 4] = (unsigned short)(mesh->width * (y + 1) + x);
                pm->indices[PM_FRONT_FACE][indexCount + 5] = (unsigned short)(mesh->width * (y + 1) + x + 1);
            }
            indexCount += 6;
        }
    }
#line 3141
    assert( indexCount == pm->indexCount );
    for (int i = 0; i < pm->indexCount; i++)
        pm->indices[PM_BACK_FACE][i] = pm->indices[PM_FRONT_FACE][pm->indexCount - i - 1];
    pm->version = pm->def->version;
}

// Retail 0x0042d270: write one patch as Maya MEL (a polyPlane or a list of triangle facets).
void Patch_ExportToMaya(FILE *file, patch_t *pm, bool bBrush, bool bUV, bool bFacets)
{
    fprintf(file, "\t{\r\n");
    if (bBrush)
    {
        fprintf(file, "\t\tstring $strPolyList[];\r\n");
        fprintf(file, "\t\tstring $strBrush[];\r\n\r\n");
    }
    fprintf(file, "\t\tstring $strPolyInfo[];\r\n");
    mesh_t *mesh = (mesh_t *)pm->def->cache_3824;
    if (!bFacets)
    {
        int count = mesh->width * mesh->height;
        fprintf(file, "\t\t$strPolyInfo = `polyPlane -ch off -sx %d -sy %d`;\r\n", mesh->width - 1, mesh->height - 1);
        for (int i = 0; i < count; i++)
            fprintf(file, "\t\tmove -ws %f %f %f ($strPolyInfo[0] + \".vtx[%d]\");\r\n", mesh->verts[i].xyz[0], mesh->verts[i].xyz[1], mesh->verts[i].xyz[2], i);
        fprintf(file, "\t\tparent $strPolyInfo[0] $strGroups[$iCurGroup];\r\n");
    }
    else
    {
        for (int i = 0; i < pm->indexCount; i += 3)
        {
            fprintf(file, "\t\t$strPolyInfo = `polyCreateFacet -ch off -tx 1 -s 1");
            fprintf(file, " -p %f %f %f", mesh->verts[pm->indices[PM_FRONT_FACE][i + 2]].xyz[0], mesh->verts[pm->indices[PM_FRONT_FACE][i + 2]].xyz[1], mesh->verts[pm->indices[PM_FRONT_FACE][i + 2]].xyz[2]);
            fprintf(file, " -p %f %f %f", mesh->verts[pm->indices[PM_FRONT_FACE][i + 1]].xyz[0], mesh->verts[pm->indices[PM_FRONT_FACE][i + 1]].xyz[1], mesh->verts[pm->indices[PM_FRONT_FACE][i + 1]].xyz[2]);
            fprintf(file, " -p %f %f %f", mesh->verts[pm->indices[PM_FRONT_FACE][i]].xyz[0], mesh->verts[pm->indices[PM_FRONT_FACE][i]].xyz[1], mesh->verts[pm->indices[PM_FRONT_FACE][i]].xyz[2]);
            fprintf(file, "`;\r\n");
            fprintf(file, "\t$strPolyList[%d] = $strPolyInfo[0];\r\n", i / 3);
            if (bUV)
            {
                fprintf(file, "\t\tpolyEditUV -r false -u %f -v %f ($strPolyInfo[0]).map[2];\r\n", mesh->verts[pm->indices[PM_FRONT_FACE][i + 2]].st[0], mesh->verts[pm->indices[PM_FRONT_FACE][i + 2]].st[1]);
                fprintf(file, "\t\tpolyEditUV -r false -u %f -v %f ($strPolyInfo[0]).map[1];\r\n", mesh->verts[pm->indices[PM_FRONT_FACE][i + 1]].st[0], mesh->verts[pm->indices[PM_FRONT_FACE][i + 1]].st[1]);
                fprintf(file, "\t\tpolyEditUV -r false -u %f -v %f ($strPolyInfo[0]).map[0];\r\n", mesh->verts[pm->indices[PM_FRONT_FACE][i]].st[0], mesh->verts[pm->indices[PM_FRONT_FACE][i]].st[1]);
            }
        }
        if (bBrush)
        {
            fprintf(file, "\t\t$strBrush = `polyUnite -ch 0 ($strPolyList)`;\r\n");
            fprintf(file, "\t\tpolyMergeVertex -d 0.01 -ch 0 $strBrush[0];\r\n");
            fprintf(file, "\t\tpolySoftEdge -a 180 -ch 0 $strBrush[0];\r\n");
            fprintf(file, "\t\tparent $strBrush[0] $strGroups[$iCurGroup];\r\n");
        }
        else
            fprintf(file, "\t\tparent $strPolyList $strGroups[$iCurGroup];\r\n");
    }
    g_qeglobals.d_mayaExportCount++;
    fprintf(file, "\t}\r\n");
    fprintf(file, "\tprogressWindow -edit -s 1;\r\n");
    fprintf(file, "\tprogressWindow -edit -st \"%d of %d objects\";\r\n", g_qeglobals.d_mayaExportCount, g_qeglobals.d_mayaExportTotal);
}

// Retail 0x0042d560: rebuild the render data of a patch instance when it is stale.
void Patch_Fill_SyncVersion(patch_t *pm)
{
    if (!pm->vertHandle || pm->version != pm->def->version)
    {
        Patch_BuildVisuals(pm);
#line 3239
        assert( pm->version == pm->def->version );
    }
}

// Retail 0x0042d5d0: hand one face's index buffer of a patch instance to the renderer.
void Patch_DrawSide(patch_t *pm, void *mat, int face, int arg)
{
#line 3247
    assert( pm );
#line 3248
    assert( pm->version == pm->def->version );
    void *material;
    if (mat)
        material = mat;
    else
        material = pm->def->radMat[g_qeglobals.activeMaterial]->handle;
#line 3255
    assert( face == PM_FRONT_FACE || face == PM_BACK_FACE );
#line 3256
    assert( face >= 0 && face < ARRAY_COUNT( pm->indices ) );
    re.Editor_AddMesh(material, arg, pm->vertCount, pm->vertHandle, pm->indexCount, pm->indices[face]);
}















extern const float colorRed[4];
extern const float colorGreen[4];
extern const float colorBlue[4];
extern const float colorMagenta[4];

// Retail 0x0042d720: draw the control points of a selected patch (DrawPatchMesh bPoints in Q3).
void DrawPatchControls(patch_t *pm)
{
    if (!pm->selected)
        return;
    if (g_qeglobals.d_select_mode != 4 && g_qeglobals.d_select_mode != 5 && !g_bPatchBendMode && !g_bPatchInsertMode)
        return;
    int selCount = 0;
    unsigned int colorFlagged;
    unsigned int colorEven;
    unsigned int colorSelected;
    unsigned int colorOdd;
    re.ColorToBytes(colorRed, &colorFlagged);
    re.ColorToBytes(colorGreen, &colorEven);
    re.ColorToBytes(colorBlue, &colorSelected);
    re.ColorToBytes(colorMagenta, &colorOdd);
    GfxPointVertex verts[1362];
    float *selected[256];
    int count = 0;
    patchMesh_t *p = pm->def;
    int i, j;
    const unsigned int *color;
    if (!g_bPatchBendMode && !g_bPatchInsertMode)
    {
        for (i = 0; i < p->width; i++)
        {
            for (j = 0; j < p->height; j++)
            {
                if (PointValueInMoveList(p->ctrl[i][j].qv.xyz) >= 0)
                {
                    selected[selCount++] = p->ctrl[i][j].qv.xyz;
                    continue;
                }
                if (p->ctrl[i][j].flags_34 & 2)
                    color = &colorFlagged;
                else if ((j | i) & 1)
                    color = &colorOdd;
                else
                    color = &colorEven;
                count = Draw_AddPoint(p->ctrl[i][j].qv.xyz, color, 6, count, 1362, verts);
            }
        }
    }
    else if (g_bPatchAxisOnRow)
    {
        color = &colorOdd;
        for (i = 0; i < p->width; i++)
            count = Draw_AddPoint(p->ctrl[i][g_nPatchAxisIndex].qv.xyz, color, 6, count, 1362, verts);
        color = &colorSelected;
        if (g_bPatchInsertMode)
        {
            for (i = 0; i < p->width; i++)
            {
                count = Draw_AddPoint(p->ctrl[i][g_nPatchAxisIndex].qv.xyz, color, 6, count, 1362, verts);
                count = Draw_AddPoint(p->ctrl[i][g_nPatchAxisIndex + 1].qv.xyz, color, 6, count, 1362, verts);
            }
        }
        else if (g_nPatchBendState == 2 || g_nPatchBendState == 3 || g_nPatchBendState == 1)
        {
            if (g_nPatchBendState == 1)
                count = Draw_AddPoint(g_vBendOrigin, color, 6, count, 1362, verts);
            else
            {
                for (i = 0; i < p->width; i++)
                {
                    if (g_bPatchLowerEdge)
                    {
                        for (j = 0; j < g_nPatchAxisIndex; j++)
                            count = Draw_AddPoint(p->ctrl[i][j].qv.xyz, color, 6, count, 1362, verts);
                    }
                    else
                    {
                        for (j = p->height - 1; j > g_nPatchAxisIndex; j--)
                            count = Draw_AddPoint(p->ctrl[i][j].qv.xyz, color, 6, count, 1362, verts);
                    }
                }
            }
        }
    }
    else
    {
        color = &colorOdd;
        for (i = 0; i < p->height; i++)
            count = Draw_AddPoint(p->ctrl[g_nPatchAxisIndex][i].qv.xyz, color, 6, count, 1362, verts);
        color = &colorSelected;
        if (g_bPatchInsertMode)
        {
            for (i = 0; i < p->height; i++)
            {
                count = Draw_AddPoint(p->ctrl[g_nPatchAxisIndex][i].qv.xyz, color, 6, count, 1362, verts);
                count = Draw_AddPoint(p->ctrl[g_nPatchAxisIndex + 1][i].qv.xyz, color, 6, count, 1362, verts);
            }
        }
        else if (g_nPatchBendState == 2 || g_nPatchBendState == 3 || g_nPatchBendState == 1)
        {
            for (i = 0; i < p->height; i++)
            {
                if (g_nPatchBendState == 1)
                    count = Draw_AddPoint(p->ctrl[g_nBendOriginIndex][i].qv.xyz, color, 6, count, 1362, verts);
                else if (g_bPatchLowerEdge)
                {
                    for (j = 0; j < g_nPatchAxisIndex; j++)
                        count = Draw_AddPoint(p->ctrl[j][i].qv.xyz, color, 6, count, 1362, verts);
                }
                else
                {
                    for (j = p->width - 1; j > g_nPatchAxisIndex; j--)
                        count = Draw_AddPoint(p->ctrl[j][i].qv.xyz, color, 6, count, 1362, verts);
                }
            }
        }
    }
    while (selCount)
        count = Draw_AddPoint(selected[--selCount], &colorSelected, 6, count, 1362, verts);
    Draw_FlushPoints(count, 6, verts);
}

void Patch_DrawSoftSelect(const float *center)
{
    vec3_t outer[16];
    vec3_t inner[16];
    float radius1 = CurveEdit_GetInnerRadius();
    float radius2 = CurveEdit_GetOuterRadius();
    for (int i = 0; i < sizeof(inner) / sizeof(inner[0]); i++)
    {
        float angle = (float)i * 0.3926991f;
        float s = (float)sin(angle);
        float c = (float)cos(angle);
        inner[i][0] = c * radius1 + center[0];
        inner[i][1] = s * radius1 + center[1];
        outer[i][2] = inner[i][2] = center[2] + 1.0f;
        outer[i][0] = c * radius2 + center[0];
        outer[i][1] = s * radius2 + center[1];
    }
    unsigned int color;
    re.ColorToBytes(colorCyan, &color);
    GfxPointVertex verts[1362];
    int count = 0;
    brush_t *b;
    if (SendMessageA(g_curveDialog.control_0598.m_hWnd, 0xf0, 0, 0))
    {
        for (b = active_brushes.next; b && b != &active_brushes; b = b->next)
        {
            if (b->patch)
                count = Patch_DrawRings(b->patch->def, center, radius1, radius2, inner, 16, outer, 16, &color, count, 1362, verts);
        }
    }
    for (b = selected_brushes.next; b && b != &selected_brushes; b = b->next)
    {
        if (b->patch)
            count = Patch_DrawRings(b->patch->def, center, radius1, radius2, inner, 16, outer, 16, &color, count, 1362, verts);
    }
    if (count)
        re.AddLines(count / 2, 1, verts);
    count = 0;
    for (b = selected_brushes.next; b && b != &selected_brushes; b = b->next)
    {
        if (b->patch)
            count = Patch_DrawRadiusPoints(b->patch->def, center, radius1, radius2, count, 1362, verts);
    }
    if (count)
        re.DrawPoints(count, 6, verts);
}

// Retail 0x0042e550: draw a patch instance in the given mode, with an optional wireframe overlay.
void Patch_Draw(patch_t *pm, void *mat, int mode, int bFlag)
{
    Patch_Fill_SyncVersion(pm);
    bool bDrawn = g_PrefsDlg.m_bPatchWireframe == 0 || (g_PrefsDlg.m_bPatchWireframe == 2 && mode != 30);
    if (bDrawn)
        Patch_DrawSide(pm, mat, PM_FRONT_FACE, mode);
    if (bFlag)
    {
        if (!bDrawn)
            Patch_DrawSide(pm, g_qeglobals.d_white, PM_FRONT_FACE, mode);
    }
    else
    {
        Patch_DrawSide(pm, mat, PM_BACK_FACE, 30);
        if (g_PrefsDlg.m_bPatchWireframe)
        {
            unsigned int color;
            re.ColorToBytes((const float *)&g_qeglobals.d_savedinfo.colors[23], &color);
            DrawPatchesWireframeGrid(pm, &color, 2);
        }
    }
    DrawPatchControls(pm);
}

// Retail 0x0042e6c0: draw both faces of a patch instance with draw mode 29.
void Patch_Fill_Emit(patch_t *pm)
{
    Patch_Fill_SyncVersion(pm);
    Patch_DrawSide(pm, g_qeglobals.d_white, PM_FRONT_FACE, 29);
    Patch_DrawSide(pm, g_qeglobals.d_white, PM_BACK_FACE, 29);
}

// Retail 0x0042e7b0: draw the quad grid of a patch instance as 3D lines.
void DrawPatchesWireframeGrid(patch_t *pm, const unsigned int *color, int width)
{
    GfxPointVertex verts[1362];
#line 3524
    assert( pm );
    mesh_t *mesh = (mesh_t *)pm->def->cache_3824;
#line 3526
    assert( mesh );
    int count = 0;
    for (int r = 0; r < mesh->height - 1; r++)
    {
        for (int c = 0; c < mesh->width - 1; c++)
        {
            const float *q[2][2];
            q[0][0] = mesh->verts[r * mesh->width + c].xyz;
            q[0][1] = mesh->verts[r * mesh->width + c + 1].xyz;
            q[1][0] = mesh->verts[(r + 1) * mesh->width + c].xyz;
            q[1][1] = mesh->verts[(r + 1) * mesh->width + c + 1].xyz;
            if (c == 0)
                count = R_Add3DLine(verts, q[0][0], q[1][0], color, width, count, 1362);
            if (r == 0)
                count = R_Add3DLine(verts, q[0][0], q[0][1], color, width, count, 1362);
            count = R_Add3DLine(verts, q[1][1], q[0][1], color, width, count, 1362);
            count = R_Add3DLine(verts, q[1][1], q[1][0], color, width, count, 1362);
            if (pm->def->type == 0x40 && (pm->def->ctrl[c][r].flags_34 & 1))
                count = R_Add3DLine(verts, q[0][0], q[1][1], color, width, count, 1362);
            else
                count = R_Add3DLine(verts, q[1][0], q[0][1], color, width, count, 1362);
        }
    }
    if (count)
        re.AddLines(count / 2, width, verts);
    DrawPatchControls(pm);
}

void Patch_Move(patchMesh_t *p, const vec3_t v)
{
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
            VectorAdd(p->ctrl[i][j].qv.xyz, v, p->ctrl[i][j].qv.xyz);
    }
    Patch_Rebuild(p, false);



    UpdatePatchInspector();
}

// Retail 0x0042eaf0: transform the selected controls of a patch about an origin by a 3x3 matrix.
void Patch_ApplyMatrix(patchMesh_t *p, const float *origin, const float *matrix, bool bSnap)
{
    vec3_t temp;

    patchSave.width = p->width;
    patchSave.height = p->height;
    patchSave.type = p->type;
    memcpy(patchSave.ctrl, p->ctrl, sizeof(p->ctrl));
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            if ((g_qeglobals.d_select_mode == 4 || g_bPatchBendMode) && PointInMoveList(&p->ctrl[i][j]) == -1)
                continue;
            VectorSubtract(p->ctrl[i][j].qv.xyz, origin, temp);
            for (int k = 0; k < 3; k++)
            {
                p->ctrl[i][j].qv.xyz[k] = DotProduct(temp, &matrix[k * 3]) + origin[k];
                if (bSnap)
                    p->ctrl[i][j].qv.xyz[k] = (float)floor(p->ctrl[i][j].qv.xyz[k] + 0.5);
            }
        }
    }
    Patch_Rebuild(p, true);
}

// Retail 0x0042ec60: start vertex dragging: remember the position of every control of every selected patch.
void Patch_EditPatch()
{
    g_qeglobals.d_numpoints = 0;
    g_qeglobals.d_num_move_points = 0;
    g_qeglobals.d_numPatchPoints = 0;
    g_qeglobals.d_numPatchPoints2 = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 3617
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        for (int w = 0; w < p->width; w++)
        {
            for (int h = 0; h < p->height; h++)
            {
                VectorCopy(p->ctrl[w][h].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
                if (g_qeglobals.d_numpoints < 0x7ff)
                    g_qeglobals.d_numpoints++;
            }
        }
    }
    int mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 4;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
}

// Retail 0x0042edc0: rebuild the drag point lists from the selection and start the current edit mode.
void Terrain_Edit()
{
    g_qeglobals.d_numpoints = 0;
    g_qeglobals.d_num_move_points = 0;
    g_qeglobals.d_numPatchPoints = 0;
    g_qeglobals.d_numPatchPoints2 = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
        {
            if (g_qeglobals.d_numPatchPoints >= 0x4000)
                continue;
            if (b->owner->prefab)
                VertSnapTo_ModelBrushPrefab(b);
            else if (Brush_LoadModel(b) && !strcmp(b->owner->def->eclass->name, "misc_model") && g_PrefsDlg.m_bVertSnapModel)
                Model_AddPatchPoints(b);
            else if (!b->owner->def->eclass->fixedsize && g_PrefsDlg.m_bVertSnapBrush)
                VertSnap_CollectBrush(b);
        }
        else
        {
#line 3668
            assert( b->patch->def == b->def->patch );
            patchMesh_t *p = b->patch->def;
            for (int w = 0; w < p->width; w++)
            {
                for (int h = 0; h < p->height; h++)
                {
                    VectorCopy(p->ctrl[w][h].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
                    if (g_qeglobals.d_numpoints < 0x7ff)
                        g_qeglobals.d_numpoints++;
                }
            }
        }
    }
    int mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 4;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
}

// Retail 0x0042efb0: add the points of every member of an entity group to the move-point list, rotated by its angles.
int VertSnapTo_ModelBrushPrefab(brush_t *b)
{
    int added = 0;
    for (brush_t *c = b->owner->prefab->brushes.next; c != &b->owner->prefab->brushes; c = c->next)
    {
        if (g_qeglobals.d_numPatchPoints >= 0x4000)
            continue;
        if (c->owner->prefab && g_PrefsDlg.m_bVertSnapPrefab)
            added += VertSnapTo_ModelBrushPrefab(c);
        else if (c->patch)
            added += VertSnap_CollectPatch(c);
        else if (Brush_LoadModel(c) && !strcmp(c->owner->def->eclass->name, "misc_model") && g_PrefsDlg.m_bVertSnapModel)
            added += Model_AddPatchPoints(c);
        else if (!c->owner->def->eclass->fixedsize && g_PrefsDlg.m_bVertSnapBrush)
            added += VertSnap_CollectBrush(c);
    }
    entity_t *e = b->owner->def;
    vec3_t angles;
    if (HasKey(e, "angles", 0))
        sscanf(ValueForKey(e->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
    else
    {
        angles[0] = 0;
        angles[1] = 0;
        angles[2] = 0;
    }
    orientation_t orient;
    AnglesToAxis(angles, orient.axis);
    for (int i = g_qeglobals.d_numPatchPoints - added; i < g_qeglobals.d_numPatchPoints; i++)
    {
        MatrixTransformVectorCols(g_qeglobals.d_patchPoints[i], orient.axis, orient.origin);
        VectorAdd(orient.origin, b->owner->def->origin, orient.origin);
        VectorCopy(orient.origin, g_qeglobals.d_patchPoints[i]);
    }
    return added;
}

// Retail 0x0042f1b0: add the control points of a patch brush to the unique move-point list.
int VertSnap_CollectPatch(brush_t *b)
{
#line 3739
    assert( b->patch->def == b->def->patch );
    patchMesh_t *p = b->patch->def;
    int added = 0;
    for (int w = 0; w < p->width; w++)
    {
        for (int h = 0; h < p->height; h++)
        {
            if (PatchPoints_Find(p->ctrl[w][h].qv.xyz) < 0 && g_qeglobals.d_numPatchPoints < 0x4000)
            {
                VectorCopy(p->ctrl[w][h].qv.xyz, g_qeglobals.d_patchPoints[g_qeglobals.d_numPatchPoints]);
                g_qeglobals.d_numPatchPoints++;
                added++;
            }
        }
    }
    return added;
}

// Retail 0x0042f2c0: add the vertices of a model entity to the move-point list, rotated by its angles.
int Model_AddPatchPoints(brush_t *b)
{
    float verts[0x4000][3];
    unsigned short indices[0x10000];
    int count = re.Editor_GetModelTris(b->owner->def->modelClass->model->handle, verts, 0x4000, indices, 0x10000);
    if (!count)
        return 0;
    entity_t *e = b->owner->def;
    vec3_t angles;
    if (HasKey(e, "angles", 0))
        sscanf(ValueForKey(e->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
    else
    {
        angles[0] = 0;
        angles[1] = 0;
        angles[2] = 0;
    }
    orientation_t orient;
    AnglesToAxis(angles, orient.axis);
    int added = 0;
    for (int i = 0; i < count; i++)
    {
        MatrixTransformVectorCols(verts[indices[i]], orient.axis, orient.origin);
        VectorAdd(orient.origin, b->owner->def->origin, orient.origin);
        if (PatchPoints_Find(orient.origin) < 0 && g_qeglobals.d_numPatchPoints < 0x4000)
        {
            VectorCopy(orient.origin, g_qeglobals.d_patchPoints[g_qeglobals.d_numPatchPoints]);
            g_qeglobals.d_numPatchPoints++;
            added++;
        }
    }
    return added;
}

// Retail 0x0042f4f0: add the winding points of every face of a brush to the unique move-point list.
int VertSnap_CollectBrush(brush_t *b)
{
    int added = 0;
    for (int f = 0; f < b->faceCount; f++)
    {
        for (int i = 0; i < b->def->faces[f].w->pointCount; i++)
        {
            const float *pt = b->def->faces[f].w->points[i];
            if (PatchPoints_Find(pt) < 0 && g_qeglobals.d_numPatchPoints < 0x4000)
            {
                VectorCopy(pt, g_qeglobals.d_patchPoints[g_qeglobals.d_numPatchPoints]);
                g_qeglobals.d_numPatchPoints++;
                added++;
            }
        }
    }
    return added;
}

void Patch_Deselect()
{
    int mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 0xb)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 0xa)
        SoftSelect_EndPaint();
    g_qeglobals.selectObject = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->patch)
            b->patch->selected = 0;
    }
    if (g_bPatchBendMode)
        Patch_BendToggle();
    if (g_bPatchInsertMode)
        Patch_InsDelToggle();
}

void Patch_SelectInstance(patch_t *p)
{
    p->selected = 1;
}

void Patch_DeselectInstance(patch_t *p)
{
    p->selected = 0;
}


// 0x0042f660 (290 B), patch in esi
void Patch_Delete(patchMesh_t *p)
{
#line 3857
    assert(p->symbiot);
    assert(p->symbiot->patch == p);
    assertMsg((p->symbiot->refCount == 0), "(p->symbiot->refCount) = %i", p->symbiot->refCount);
    p->symbiot->patch = NULL;
    if (p->cache_3824)
        free(p->cache_3824);
    delete p;
    UpdatePatchInspector();

}

// 0x0042f790 (169 B), patch in eax
void Patch_FreeInstance(patch_t *p)
{
#line 3872
    assert( p );
    assert( p->def );
    Patch_Fill_FreeVisuals(p);
    delete p;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}





class CMainFrame;

void Vec2Avg(const vec2_t a, const vec2_t b, vec2_t out);






// Retail 0x0042f840: scale the (unselected-skipped) controls of a patch about a centre, per axis.
void Patch_Scale(patchMesh_t *p, const float *center, const float *scale, bool bRebuild)
{
    for (int w = 0; w < p->width; w++)
    {
        for (int h = 0; h < p->height; h++)
        {
            if (g_qeglobals.d_select_mode == 4 && PointInMoveList(&p->ctrl[w][h]) == -1)
                continue;
            for (int k = 0; k < 3; k++)
            {
                p->ctrl[w][h].qv.xyz[k] -= center[k];
                p->ctrl[w][h].qv.xyz[k] *= scale[k];
                p->ctrl[w][h].qv.xyz[k] += center[k];
            }
        }
    }
    if (bRebuild)
        Patch_Rebuild(p, true);
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

void Patch_SetView(int value)
{
    g_bSameView = (value == g_nPatchClickedView);
    g_nPatchClickedView = value;
}




// Retail 0x0042f970: set one texture layer on a patch and refresh its coordinates.
void Patch_SetTexture(patchMesh_t *p, const texdef_t *td, bool bApply, bool bKeepLayout)
{
    p->radMat[g_qeglobals.activeMaterial] = td->radMat;
    p->version++;
    if (bKeepLayout && g_qeglobals.patchCopied)
    {
        if (p->width == g_qeglobals.patchWidth && p->height == g_qeglobals.patchHeight)
        {
            for (int x = 0; x < p->width; x++)
            {
                for (int y = 0; y < p->height; y++)
                {
                    p->ctrl[x][y].st[g_qeglobals.activeTexdef][0] = g_qeglobals.patchSt[x][y][0];
                    p->ctrl[x][y].st[g_qeglobals.activeTexdef][1] = g_qeglobals.patchSt[x][y][1];
                }
            }
            if (g_qeglobals.activeTexdef == 1)
                p->flag_382f = 0;
            if (p->cache_3824)
                free(p->cache_3824);
            p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
            p->version++;
        }
    }
    else if (bApply)
    {
        plane_t pl;
        if (Patch_AveragePlane(p, &pl))
            Patch_ApplyCapST(p, pl.normal, td);
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

void Patch_SetSampleSize(patchMesh_t *p, int amount)
{
    Patch_SetLightmap(p, 1, (float)amount);
    if (g_qeglobals.activeMaterial == 1)
    {
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
    }
}

// Retail 0x0042fb50: scale a patch by a drag delta, then shift it so the opposite corner stays put.
bool Patch_DragScale(const float *vAmt, patchMesh_t *p, const float *vMove)
{
    vec3_t vMin, vMax, vScale, vTemp, vMid;
    int i;

    Patch_CalcBounds(p, vMin, vMax, false);
    VectorSubtract(vMax, vMin, vTemp);

    // no depth along the scaled axis
    for (i = 0; i < 3; i++)
        if (vTemp[i] == 0 && vMove[i] != 0)
            return false;

    for (i = 0; i < 3; i++)
        vMid[i] = vMin[i] + (vMax[i] - vMin[i]) / 2;

    for (i = 0; i < 3; i++)
    {
        if (vAmt[i] != 0)
            vScale[i] = 1.0 + vAmt[i] / vTemp[i];
        else
            vScale[i] = 1.0;
    }

    Patch_Scale(p, vMid, vScale, false);
    VectorSubtract(vMax, vMin, vTemp);
    Patch_CalcBounds(p, vMin, vMax, false);
    VectorSubtract(vMax, vMin, vMid);
    VectorSubtract(vMid, vTemp, vTemp);
    VectorScale(vTemp, 0.5f, vTemp);

    if (!Vec3CompareEpsilon(vMove, vAmt))
        for (i = 0; i < 3; i++)
            if (vMove[i] != vAmt[i])
                vTemp[i] = -vTemp[i];

    Patch_Move(p, vTemp);
    return true;
}

// 0x0042fda0 (609 B): add one extrapolated control column at the nearer end
void Terrain_ExtrudeColumn(patchMesh_t *p, int index)
{
    int i, j;
    int w = p->width;
    if (w + 1 >= 16)
        return;
    float half = (float)w * 0.5f;
    if (!((float)index > half) && index != w - 1)
    {
        for (i = w; i > 0; i--)
        {
            for (j = 0; j < p->height; j++)
            {
                p->ctrl[i][j] = p->ctrl[i - 1][j];
                for (int k = 0; k < 3; k++)
                    p->ctrl[i][j].qv.xyz[k] = p->ctrl[i - 1][j].qv.xyz[k];
            }
        }
        for (j = 0; j < p->height; j++)
        {
            p->ctrl[0][j] = p->ctrl[1][j];
            for (int k = 0; k < 3; k++)
                p->ctrl[0][j].qv.xyz[k] = p->ctrl[1][j].qv.xyz[k] - p->ctrl[2][j].qv.xyz[k] + p->ctrl[1][j].qv.xyz[k];
            VectorCopy(p->ctrl[0][j].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
            if (g_qeglobals.d_numpoints < 0x7ff)
                g_qeglobals.d_numpoints++;
        }
        p->width++;
    }
    else
    {
        for (j = 0; j < p->height; j++)
        {
            p->ctrl[w][j] = p->ctrl[w - 1][j];
            for (int k = 0; k < 3; k++)
                p->ctrl[w][j].qv.xyz[k] = p->ctrl[w - 1][j].qv.xyz[k] - p->ctrl[w - 2][j].qv.xyz[k] + p->ctrl[w - 1][j].qv.xyz[k];
            VectorCopy(p->ctrl[w][j].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
            if (g_qeglobals.d_numpoints < 0x7ff)
                g_qeglobals.d_numpoints++;
        }
        p->width++;
    }
}

// 0x00430010 (526 B): add one extrapolated control row at the nearer end
void Terrain_ExtrudeRow(patchMesh_t *p, int index)
{
    int i, j;
    int w = p->height;
    if (w + 1 >= 16)
        return;
    float half = (float)w * 0.5f;
    if (!((float)index > half) && index != w - 1)
    {
        for (i = w; i > 0; i--)
        {
            for (j = 0; j < p->width; j++)
            {
                p->ctrl[j][i] = p->ctrl[j][i - 1];
                for (int k = 0; k < 3; k++)
                    p->ctrl[j][i].qv.xyz[k] = p->ctrl[j][i - 1].qv.xyz[k];
            }
        }
        for (j = 0; j < p->width; j++)
        {
            p->ctrl[j][0] = p->ctrl[j][1];
            for (int k = 0; k < 3; k++)
                p->ctrl[j][0].qv.xyz[k] = p->ctrl[j][1].qv.xyz[k] - p->ctrl[j][2].qv.xyz[k] + p->ctrl[j][1].qv.xyz[k];
            VectorCopy(p->ctrl[j][0].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
            if (g_qeglobals.d_numpoints < 0x7ff)
                g_qeglobals.d_numpoints++;
        }
        p->height++;
    }
    else
    {
        for (j = 0; j < p->width; j++)
        {
            p->ctrl[j][w] = p->ctrl[j][w - 1];
            for (int k = 0; k < 3; k++)
                p->ctrl[j][w].qv.xyz[k] = p->ctrl[j][w - 1].qv.xyz[k] - p->ctrl[j][w - 2].qv.xyz[k] + p->ctrl[j][w - 1].qv.xyz[k];
            VectorCopy(p->ctrl[j][w].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
            if (g_qeglobals.d_numpoints < 0x7ff)
                g_qeglobals.d_numpoints++;
        }
        p->height++;
    }
}

// Retail 0x00430220: insert a control column at index, halfway between its neighbours.
void Terrain_InsertColumn(patchMesh_t *p, int index)
{
    if (p->width + 1 >= 16)
        return;
    for (int h = 0; h < p->height; h++)
    {
        for (int w = p->width - 1; w >= index; w--)
            p->ctrl[w + 1][h] = p->ctrl[w][h];
        Vec3Avg(p->ctrl[index][h].qv.xyz, p->ctrl[index - 1][h].qv.xyz, p->ctrl[index][h].qv.xyz);
        for (int k = 0; k < 2; k++)
            Vec2Avg(p->ctrl[index - 1][h].st[k], p->ctrl[index][h].st[k], p->ctrl[index][h].st[k]);
        VectorCopy(p->ctrl[index][h].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
        if (g_qeglobals.d_numpoints < 0x7ff)
            g_qeglobals.d_numpoints++;
    }
    p->width++;
}

// Retail 0x00430370: insert two control columns at the start (bAdd false) or end (bAdd true) of a patch.
void Patch_InsertColumn(patchMesh_t *p, bool bAdd)
{
    vec3_t d;

    if (p->type & 0x40)
    {
        if (bAdd)
            Terrain_InsertColumn(p, p->width - 1);
        else
            Terrain_InsertColumn(p, 1);
    }
    else
    {
        if (p->width + 2 >= 16)
            return;
        if (bAdd)
        {
            int w = p->width - 1;
            for (int h = 0; h < p->height; h++)
            {
                VectorSubtract(p->ctrl[w][h].qv.xyz, p->ctrl[w - 1][h].qv.xyz, d);
                d[0] *= 0.33333334f;
                d[1] *= 0.33333334f;
                d[2] *= 0.33333334f;
                p->ctrl[w + 2][h] = p->ctrl[w][h];
                p->ctrl[w][h] = p->ctrl[w - 1][h];
                VectorAdd(d, p->ctrl[w][h].qv.xyz, p->ctrl[w][h].qv.xyz);
                p->ctrl[w + 1][h] = p->ctrl[w][h];
                VectorAdd(d, p->ctrl[w + 1][h].qv.xyz, p->ctrl[w + 1][h].qv.xyz);
            }
        }
        else
        {
            for (int h = 0; h < p->height; h++)
            {
                for (int w = p->width - 1; w >= 0; w--)
                    p->ctrl[w + 2][h] = p->ctrl[w][h];
                VectorSubtract(p->ctrl[1][h].qv.xyz, p->ctrl[0][h].qv.xyz, d);
                d[0] *= 0.33333334f;
                d[1] *= 0.33333334f;
                d[2] *= 0.33333334f;
                VectorCopy(p->ctrl[0][h].qv.xyz, p->ctrl[1][h].qv.xyz);
                VectorAdd(d, p->ctrl[1][h].qv.xyz, p->ctrl[1][h].qv.xyz);
                VectorCopy(p->ctrl[1][h].qv.xyz, p->ctrl[2][h].qv.xyz);
                VectorAdd(d, p->ctrl[2][h].qv.xyz, p->ctrl[2][h].qv.xyz);
            }
        }
        p->width += 2;
    }
    UpdatePatchInspector();

}

// Retail 0x00430610: insert a control row at index, halfway between its neighbours.
void Terrain_InsertRow(patchMesh_t *p, int index)
{
    if (p->height + 1 >= 16)
        return;
    for (int w = 0; w < p->width; w++)
    {
        for (int h = p->height - 1; h >= index; h--)
            p->ctrl[w][h + 1] = p->ctrl[w][h];
        Vec3Avg(p->ctrl[w][index].qv.xyz, p->ctrl[w][index - 1].qv.xyz, p->ctrl[w][index].qv.xyz);
        for (int k = 0; k < 2; k++)
            Vec2Avg(p->ctrl[w][index - 1].st[k], p->ctrl[w][index].st[k], p->ctrl[w][index].st[k]);
        VectorCopy(p->ctrl[w][index].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
        if (g_qeglobals.d_numpoints < 0x7ff)
            g_qeglobals.d_numpoints++;
    }
    p->height++;
}

// Retail 0x00430760: insert two control rows at the start (bAdd false) or end (bAdd true) of a patch.
void Patch_InsertRow(patchMesh_t *p, bool bAdd)
{
    vec3_t d;
    int w;

    if (p->type & 0x40)
    {
        if (p->height + 1 >= 16)
            return;
        if (bAdd)
            Terrain_InsertRow(p, p->height - 1);
        else
            Terrain_InsertRow(p, 1);
    }
    else
    {
        if (p->height + 2 >= 16)
            return;
        if (bAdd)
        {
            for (w = 0; w < p->width; w++)
            {
                int h = p->height - 1;
                VectorSubtract(p->ctrl[w][h].qv.xyz, p->ctrl[w][h - 1].qv.xyz, d);
                for (int k = 0; k < 3; k++)
                    d[k] /= 3.0f;
                p->ctrl[w][h + 2] = p->ctrl[w][h];
                p->ctrl[w][h] = p->ctrl[w][h - 1];
                VectorAdd(d, p->ctrl[w][h].qv.xyz, p->ctrl[w][h].qv.xyz);
                p->ctrl[w][h + 1] = p->ctrl[w][h];
                VectorAdd(d, p->ctrl[w][h + 1].qv.xyz, p->ctrl[w][h + 1].qv.xyz);
            }
        }
        else
        {
            for (w = 0; w < p->width; w++)
            {
                for (int h = p->height - 1; h >= 0; h--)
                    p->ctrl[w][h + 2] = p->ctrl[w][h];
                VectorSubtract(p->ctrl[w][1].qv.xyz, p->ctrl[w][0].qv.xyz, d);
                for (int k = 0; k < 3; k++)
                    d[k] /= 3.0f;
                VectorCopy(p->ctrl[w][0].qv.xyz, p->ctrl[w][1].qv.xyz);
                VectorAdd(d, p->ctrl[w][1].qv.xyz, p->ctrl[w][1].qv.xyz);
                VectorCopy(p->ctrl[w][1].qv.xyz, p->ctrl[w][2].qv.xyz);
                VectorAdd(d, p->ctrl[w][2].qv.xyz, p->ctrl[w][2].qv.xyz);
            }
        }
        p->height += 2;
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x004309e0: remove the control row at index from a terrain patch.
void Terrain_RemoveRow(patchMesh_t *p, int index)
{
    if (p->height > 2)
    {
        p->height--;
        if (index != p->height)
        {
            for (int w = 0; w < p->width; w++)
                for (int h = index; h < p->height; h++)
                    p->ctrl[w][h] = p->ctrl[w][h + 1];
        }
    }
}

// Retail 0x00430a60: remove two control rows from the start (bFirst) or end of a patch.
void Patch_RemoveRow(patchMesh_t *p, bool bFirst)
{
    if (p->type & 0x40)
    {
        if (bFirst)
            Terrain_RemoveRow(p, 0);
        else
            Terrain_RemoveRow(p, p->height - 1);
    }
    else
    {
        if (p->height <= 3)
            return;
        p->height -= 2;
        if (bFirst)
        {
            for (int w = 0; w < p->width; w++)
                for (int h = 0; h < p->height; h++)
                    p->ctrl[w][h] = p->ctrl[w][h + 2];
        }
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00430b10: remove the control column at index from a terrain patch.
void Terrain_RemoveColumn(patchMesh_t *p, int index)
{
    if (p->width > 2)
    {
        p->width--;
        if (index != p->width)
        {
            for (int w = index; w < p->width; w++)
                for (int h = 0; h < p->height; h++)
                    p->ctrl[w][h] = p->ctrl[w + 1][h];
        }
    }
}

// Retail 0x00430b90: remove two control columns from the start (bFirst) or end of a patch.
void Patch_RemoveColumn(patchMesh_t *p, bool bFirst)
{
    if (p->type & 0x40)
    {
        if (bFirst)
            Terrain_RemoveColumn(p, 0);
        else
            Terrain_RemoveColumn(p, p->width - 1);
    }
    else
    {
        if (p->width <= 3)
            return;
        p->width -= 2;
        if (bFirst)
        {
            for (int h = 0; h < p->height; h++)
                for (int w = 0; w < p->width; w++)
                    p->ctrl[w][h] = p->ctrl[w + 2][h];
        }
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00430c40: add nCols columns to a patch, spreading the controls evenly over the old extent.
void Patch_AdjustColumns(patchMesh_t *p, int nCols)
{
    if (p->type & 0x40)
    {
        Sys_Printf("********* Patch_AdjustColumns not  implemented for terrain brushes, since it looked like dead code\n");
        return;
    }
    if (nCols & 1 || p->width + nCols < 3 || p->width + nCols > 16)
        return;
    p->width += nCols;
    for (int h = 0; h < p->height; h++)
    {
        vec3_t d;
        VectorSubtract(p->ctrl[p->width - 1 - nCols][h].qv.xyz, p->ctrl[0][h].qv.xyz, d);
        float d0 = d[0];
        float inv = 1.0f / (float)(p->width - 1);
        vec3_t step;
        step[0] = inv * d0;
        step[1] = inv * d[1];
        step[2] = inv * d[2];
        for (int w = 0; w < p->width - 1; w++)
            VectorAdd(p->ctrl[w][h].qv.xyz, step, p->ctrl[w + 1][h].qv.xyz);
    }
    for (int w = 0; w < p->width; w++)
    {
        for (int h = 0; h < p->height; h++)
        {
            p->ctrl[w][h].st[g_qeglobals.activeTexdef][0] = (float)w / ((float)(p->width - 1) * g_qeglobals.d_texelScale);
            p->ctrl[w][h].st[g_qeglobals.activeTexdef][1] = (float)h / ((float)(p->height - 1) * g_qeglobals.d_texelScale);
        }
    }
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00430e20: add nRows rows to a patch, spreading the controls evenly over the old extent.
void Patch_AdjustRows(patchMesh_t *p, int nRows)
{
    if (p->type & 0x40)
    {
        Sys_Printf("********* Patch_AdjustRows not implemented for terrain brushes, since it looked like dead code\n");
        return;
    }
    if (nRows & 1 || p->height + nRows < 3 || p->height + nRows > 16)
        return;
    p->height += nRows;
    int w;
    for (w = 0; w < p->width; w++)
    {
        vec3_t d;
        VectorSubtract(p->ctrl[w][p->height - 1 - nRows].qv.xyz, p->ctrl[w][0].qv.xyz, d);
        float d0 = d[0];
        float inv = 1.0f / (float)(p->height - 1);
        vec3_t step;
        step[0] = inv * d0;
        step[1] = inv * d[1];
        step[2] = inv * d[2];
        for (int h = 0; h < p->height - 1; h++)
            VectorAdd(p->ctrl[w][h].qv.xyz, step, p->ctrl[w][h + 1].qv.xyz);
    }
    for (w = 0; w < p->width; w++)
    {
        for (int h = 0; h < p->height; h++)
        {
            p->ctrl[w][h].st[g_qeglobals.activeTexdef][0] = (float)w / ((float)(p->width - 1) * g_qeglobals.d_texelScale);
            p->ctrl[w][h].st[g_qeglobals.activeTexdef][1] = (float)h / ((float)(p->height - 1) * g_qeglobals.d_texelScale);
        }
    }
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00430ff0: spread the controls of every selected patch evenly along its rows.
void Patch_DisperseRows()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 4537
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        Patch_Rebuild(p, true);
        for (int w = 0; w < p->width; w++)
        {
            vec3_t d;
            VectorSubtract(p->ctrl[w][p->height - 1].qv.xyz, p->ctrl[w][0].qv.xyz, d);
            float d0 = d[0];
            float inv = 1.0f / (float)(p->height - 1);
            vec3_t step;
            step[0] = inv * d0;
            step[1] = inv * d[1];
            step[2] = inv * d[2];
            for (int h = 0; h < p->height - 1; h++)
                VectorAdd(p->ctrl[w][h].qv.xyz, step, p->ctrl[w][h + 1].qv.xyz);
            Patch_Naturalize2(p, g_qeglobals.activeTexdef);
            if (p->cache_3824)
                free(p->cache_3824);
            p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
            p->version++;
        }
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x004311a0: spread the controls of every selected patch evenly along its columns.
void Patch_DisperseColumns()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 4572
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        Patch_Rebuild(p, true);
        for (int h = 0; h < p->height; h++)
        {
            vec3_t d;
            VectorSubtract(p->ctrl[p->width - 1][h].qv.xyz, p->ctrl[0][h].qv.xyz, d);
            float d0 = d[0];
            float inv = 1.0f / (float)(p->width - 1);
            vec3_t step;
            step[0] = inv * d0;
            step[1] = inv * d[1];
            step[2] = inv * d[2];
            for (int w = 0; w < p->width - 1; w++)
                VectorAdd(p->ctrl[w][h].qv.xyz, step, p->ctrl[w + 1][h].qv.xyz);
        }
        Patch_Naturalize2(p, g_qeglobals.activeTexdef);
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00431360: insert or remove rows or columns at the start or end of every selected patch.
void Patch_AdjustSelected(bool bInsert, bool bColumn, bool bFirst)
{
    bool bUpdate = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 4605
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (bInsert)
        {
            if (bColumn)
                Patch_InsertColumn(p, bFirst);
            else
                Patch_InsertRow(p, bFirst);
        }
        else
        {
            if (bColumn)
                Patch_RemoveColumn(p, bFirst);
            else
                Patch_RemoveRow(p, bFirst);
        }
        bUpdate = true;
#line 4622
        assert( p == b->patch->def );
        Patch_Rebuild(p, true);
    }
    if (bUpdate)
        g_nUpdateBits = -1;
}

// Retail 0x00431490: grow every selected patch by whole rows and columns.
void Patch_AdjustSelectedRowCols(int nCols, int nRows)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 4641
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (p->type & 0x40)
            Sys_Printf("********* Patch_AdjustSelectedRowCols not implemented for terrain brushes, since it looked like dead code\n");
        else
        {
            Patch_InsertColumn(p, false);
            if (nRows != 0)
                Patch_AdjustRows(p, nRows);
            if (nCols != 0)
                Patch_AdjustColumns(p, nCols);
        }
    }
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00431570: parse one patch vertex "v x y z [c r g b a] t s t ... [f flags]".
bool Patch_ParseVert(const char **data_p, PatchControl *patchVert, int nTexPairs)
{
#line 4664
    assert( patchVert );
    const char *t0 = Com_Parse(data_p);
    if (strcmp(t0, "v"))
        return false;
    patchVert->qv.xyz[0] = (float)atof(Com_ParseOnLine(data_p));
    patchVert->qv.xyz[1] = (float)atof(Com_ParseOnLine(data_p));
    patchVert->qv.xyz[2] = (float)atof(Com_ParseOnLine(data_p));
    const char *tok = Com_Parse(data_p);
    if (!strcmp(tok, "c"))
    {
        patchVert->color_28[2] = atoi(Com_ParseOnLine(data_p));
        patchVert->color_28[1] = atoi(Com_ParseOnLine(data_p));
        patchVert->color_28[0] = atoi(Com_ParseOnLine(data_p));
        patchVert->color_28[3] = atoi(Com_ParseOnLine(data_p));
        tok = Com_Parse(data_p);
    }
    else
    {
        patchVert->color_28[2] = 0xff;
        patchVert->color_28[1] = 0xff;
        patchVert->color_28[0] = 0xff;
        patchVert->color_28[3] = 0xff;
    }
    if (strcmp(tok, "t"))
        return false;
    for (int i = 0; i < nTexPairs; i++)
    {
        patchVert->st[i][0] = (float)atof(Com_ParseOnLine(data_p)) * 0.0009765625f;
        patchVert->st[i][1] = (float)atof(Com_ParseOnLine(data_p)) * 0.0009765625f;
    }
    const char *t1 = Com_Parse(data_p);
    if (!strcmp(t1, "f"))
    {
        patchVert->flags_34 = atoi(Com_ParseOnLine(data_p));
        return true;
    }
    patchVert->flags_34 = 0;
    Com_UngetToken();
    return true;
}

// Retail 0x00431890: parse a patch brush ("{ material ... }") from the map text.
brushdef_t *Patch_Parse(const char **data_p, int version, bool bTerrain)
{
    int x, y;

    if (Com_Parse(data_p)[0] != '{')
        return NULL;
    patchMesh_t *p = MakeNewPatch();
    if (version >= 4)
    {
        p->contents = ParseFlags(data_p, "contents", contentFlagNames);
        p->toolFlags = ParseFlags(data_p, "toolFlags", toolFlagNames);
    }
    Com_SetSpaceDelimited(1);
    p->radMat[0] = Texture_FindRemapped(version, Com_Parse(data_p));
    if (version >= 4)
    {
        p->radMat[1] = Texture_FindRemapped(version, Com_Parse(data_p));
        Com_SetSpaceDelimited(0);
    }
    if (version < 4)
        Com_MatchToken(data_p, "(", 0);
    if (version >= 4)
        p->width = Com_ParseInt(data_p);
    else
        p->width = atoi(Com_ParseOnLine(data_p));
    p->height = atoi(Com_ParseOnLine(data_p));
    if (version <= 3)
    {
        p->contents = atoi(Com_ParseOnLine(data_p));
        if (version == 3)
            p->toolFlags = atoi(Com_ParseOnLine(data_p));
    }
    if (version <= 1)
        Com_ParseOnLine(data_p);
    if (version == 0)
        Com_ParseOnLine(data_p);
    if (bTerrain)
        p->type = 0x40;
    if (version <= 3)
    {
        p->value_3834 = (float)atoi(Com_ParseOnLine(data_p));
        if (p->value_3834 <= 0.0f)
            p->value_3834 = 16.0f;
        p->flag_382f = 1;
    }
    else
    {
        p->value_3834 = (float)atof(Com_ParseOnLine(data_p));
        p->flag_382f = p->value_3834 != 0.0f ? 1 : 0;
    }
    p->subDivType = atoi(Com_ParseOnLine(data_p));
    if (p->subDivType < 1)
        p->subDivType = 1;
    if (version < 4)
    {
        Com_MatchToken(data_p, ")", 0);
        Com_MatchToken(data_p, "(", 0);
        for (x = 0; x < p->width; x++)
        {
            Com_MatchToken(data_p, "(", 0);
            for (y = 0; y < p->height; y++)
            {
                Com_MatchToken(data_p, "(", 0);
                p->ctrl[x][y].qv.xyz[0] = (float)atof(Com_ParseOnLine(data_p));
                p->ctrl[x][y].qv.xyz[1] = (float)atof(Com_ParseOnLine(data_p));
                p->ctrl[x][y].qv.xyz[2] = (float)atof(Com_ParseOnLine(data_p));
                p->ctrl[x][y].st[0][0] = (float)atof(Com_ParseOnLine(data_p));
                p->ctrl[x][y].st[0][1] = (float)atof(Com_ParseOnLine(data_p));
                p->ctrl[x][y].st[1][0] = 0.0f;
                p->ctrl[x][y].st[1][1] = 0.0f;
                p->ctrl[x][y].color_28[0] = atoi(Com_ParseOnLine(data_p));
                p->ctrl[x][y].color_28[1] = atoi(Com_ParseOnLine(data_p));
                p->ctrl[x][y].color_28[2] = atoi(Com_ParseOnLine(data_p));
                p->ctrl[x][y].color_28[3] = atoi(Com_ParseOnLine(data_p));
                p->ctrl[x][y].flags_34 = atoi(Com_ParseOnLine(data_p));
                Com_MatchToken(data_p, ")", 0);
            }
            Com_MatchToken(data_p, ")", 0);
        }
        Com_MatchToken(data_p, ")", 0);
        p->radMat[1] = Texture_GetHandle("lightmap_gray");
        float scale = p->value_3834;
        if (p->type & 0x40)
            Patch_PlanarLightmap(p, 1, scale);
        else
            Patch_NaturalLightmap(p, 1, scale);
        p->flag_382f = 1;
        p->value_3834 = scale;
    }
    else
    {
        for (x = 0; x < p->width; x++)
        {
            Com_MatchToken(data_p, "(", 0);
            for (y = 0; y < p->height; y++)
                Patch_ParseVert(data_p, &p->ctrl[x][y], 2);
            Com_MatchToken(data_p, ")", 0);
        }
    }
    Com_MatchToken(data_p, "}", 0);
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    return AddBrushForPatch(p, NULL);
}








// 0x004321c0 (282 B), vert in eax, stream in esi
void Patch_WriteVert(PatchControl *patchVert, AbstractFileWrapper *f, int stCount)
{
#line 4834
    assert( patchVert );
    f->Printf("\tv %.8g %.8g %.8g", patchVert->qv.xyz[0], patchVert->qv.xyz[1], patchVert->qv.xyz[2]);
    if (patchVert->color_28[0] != 0xff || patchVert->color_28[1] != 0xff || patchVert->color_28[2] != 0xff || patchVert->color_28[3] != 0xff)
        f->Printf(" c %i %i %i %i", patchVert->color_28[2], patchVert->color_28[1], patchVert->color_28[0], patchVert->color_28[3]);
    f->Printf(" t");
    for (int i = 0; i < stCount; i++)
        f->Printf(" %.8g %.8g", patchVert->st[i][0] * 1024.0f, patchVert->st[i][1] * 1024.0f);
    if (patchVert->flags_34)
        f->Printf(" f %i", patchVert->flags_34);
    f->Printf("\n");
}

// 0x004322e0 (324 B), patch in edi, stream in eax
void Patch_Write(patchMesh_t *p, AbstractFileWrapper *f)
{
    if (p->type & 0x40)
        f->Printf(" {\n  mesh\n  {\n");
    else
        f->Printf(" {\n  curve\n  {\n");
    WriteContents(f, p->contents);
    WriteToolFlags(f, p->toolFlags);
    f->Printf("   %s\n", p->radMat[0]->name);
    f->Printf("   %s\n", ((radMat_t *)p->radMat[1])->name);
    f->Printf("   %i %i %g %i\n", p->width, p->height, p->flag_382f ? p->value_3834 : 0.0f, p->subDivType);
    for (int i = 0; i < p->width; i++)
    {
        f->Printf("   (\n");
        for (int j = 0; j < p->height; j++)
            Patch_WriteVert(&p->ctrl[i][j], f, 2);
        f->Printf("   )\n");
    }
    f->Printf("  }\n }\n");
}

// Retail 0x00432430: rotate the texture coordinates of a patch (selected points only in vertex mode).
void Patch_RotateTexture(patchMesh_t *p, float fAngle)
{
    vec3_t vMin, vMax;
    Patch_CalcBounds(p, vMin, vMax, false);
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            if (g_qeglobals.d_select_mode == 4 && PointInMoveList(&p->ctrl[i][j]) == -1)
                continue;
            float x = p->ctrl[i][j].st[g_qeglobals.activeTexdef][0];
            float y = p->ctrl[i][j].st[g_qeglobals.activeTexdef][1];
            float a = fAngle * 3.1415927f / 180.0f;
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][0] = (float)cos(a) * x - (float)sin(a) * y;
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][1] = (float)cos(a) * y + (float)sin(a) * x;
        }
    }
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

void Patch_FlipTexCoord(patchMesh_t *p, int c)
{
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            if (g_qeglobals.d_select_mode == 4 && PointInMoveList(&p->ctrl[i][j]) == -1)
                continue;
            float *st = &p->ctrl[i][j].st[g_qeglobals.activeTexdef][c];
            *st = 1.0f - *st;
        }
    }
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

void Patch_ScaleTexture(patchMesh_t *p, float scaleS, float scaleT)
{
    if (scaleS == 0.0f)
        scaleS = 1.0f;
    if (scaleT == 0.0f)
        scaleT = 1.0f;
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            if (g_qeglobals.d_select_mode == 4 && PointInMoveList(&p->ctrl[i][j]) == -1)
                continue;
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][0] *= scaleS;
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][1] *= scaleT;
        }
    }
    if (scaleS == scaleT)
    {
        scaleS *= p->value_3834;
        if (g_qeglobals.activeTexdef == 1)
        {
            p->flag_382f = 1;
            p->value_3834 = scaleS;
        }
    }
    else if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

// Retail 0x00432800: shift the texture coordinates of a patch (selected points only in vertex mode).
void Patch_ShiftTexture(patchMesh_t *p, float fx, float fy)
{
    if (abs(fx) >= 1.0f)
        fx /= 10.0f;
    if (abs(fy) >= 1.0f)
        fy /= 10.0f;
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            if (g_qeglobals.d_select_mode == 4 && PointInMoveList(&p->ctrl[i][j]) == -1)
                continue;
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][0] += fx;
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][1] += fy;
        }
    }
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

// same flip across the rows
void patchInvert(patchMesh_t *p)
{
    PatchControl tmp;
    for (int j = 0; j < p->height; j++)
    {
        for (int i = 0; i < p->width / 2; i++)
        {
            tmp = p->ctrl[p->width - 1 - i][j];
            p->ctrl[p->width - 1 - i][j] = p->ctrl[i][j];
            p->ctrl[i][j] = tmp;
        }
        if (p->type & 0x40)
        {
            for (int i = 1; i < p->width; i++)
                p->ctrl[i - 1][j].flags_34 = (p->ctrl[i - 1][j].flags_34 & ~1) | (p->ctrl[i][j].flags_34 & 1);
        }
    }
}

// Q3 Patch_InvertTexture shape: flip each column, keep the seam bit with it
void patchInvertRows(patchMesh_t *p)
{
    PatchControl tmp;
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height / 2; j++)
        {
            tmp = p->ctrl[i][p->height - 1 - j];
            p->ctrl[i][p->height - 1 - j] = p->ctrl[i][j];
            p->ctrl[i][j] = tmp;
        }
        if (p->type & 0x40)
        {
            for (int j = 1; j < p->height; j++)
                p->ctrl[i][j - 1].flags_34 = (p->ctrl[i][j - 1].flags_34 & ~1) | (p->ctrl[i][j].flags_34 & 1);
        }
    }
}

void Patch_InvertRowsAndRebuild(patchMesh_t *p)
{
    patchInvertRows(p);
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

// Retail 0x00432bb0: invert (flip) every selected patch. Out of line: retail 0x41af00 calls it.
void Patch_ToggleInverted()
{
    bool bUpdate = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5049
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        patchInvertRows(p);
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
        bUpdate = true;
    }
    if (bUpdate)
        g_nUpdateBits = -1;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Retail 0x00432ca0: mirror the texture coordinates of every selected patch along one axis.
void Patch_InvertTexture(bool bFlipWidth)
{
    vec2_t temp;
    int i, j;
    bool bUpdate = false;

    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5076
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        bUpdate = true;
        if (bFlipWidth)
        {
            for (j = 0; j < p->height; j++)
            {
                for (i = 0; i < p->width / 2; i++)
                {
                    Vector2Copy(p->ctrl[p->width - 1 - i][j].st[g_qeglobals.activeTexdef], temp);
                    Vector2Copy(p->ctrl[i][j].st[g_qeglobals.activeTexdef], p->ctrl[p->width - 1 - i][j].st[g_qeglobals.activeTexdef]);
                    Vector2Copy(temp, p->ctrl[i][j].st[g_qeglobals.activeTexdef]);
                }
            }
        }
        else
        {
            for (i = 0; i < p->width; i++)
            {
                for (j = 0; j < p->height / 2; j++)
                {
                    Vector2Copy(p->ctrl[i][p->height - 1 - j].st[g_qeglobals.activeTexdef], temp);
                    Vector2Copy(p->ctrl[i][j].st[g_qeglobals.activeTexdef], p->ctrl[i][p->height - 1 - j].st[g_qeglobals.activeTexdef]);
                    Vector2Copy(temp, p->ctrl[i][j].st[g_qeglobals.activeTexdef]);
                }
            }
        }
        if (g_qeglobals.activeTexdef == 1)
            p->flag_382f = 0;
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
    }
    if (bUpdate)
        g_nUpdateBits = -1;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

void Patch_Save(patchMesh_t *p)
{
    patchSave.width = p->width;
    patchSave.height = p->height;
    patchSave.type = p->type;
    memcpy(patchSave.ctrl, p->ctrl, sizeof(p->ctrl));
}

void Patch_Restore(patchMesh_t *p)
{
    p->width = patchSave.width;
    p->height = patchSave.height;
    p->type = patchSave.type;
    memcpy(p->ctrl, patchSave.ctrl, sizeof(p->ctrl));
}

// Length of one grid step between two controls: along two chosen axes, or all three when ax < 0.
static float PatchStepLen(const PatchControl *a, const PatchControl *b, int ax, int ay)
{
    if (ax < 0)
    {
        float dx = b->qv.xyz[0] - a->qv.xyz[0];
        float dy = b->qv.xyz[1] - a->qv.xyz[1];
        float dz = b->qv.xyz[2] - a->qv.xyz[2];
        return (float)sqrt(dy * dy + dx * dx + dz * dz);
    }
    float d0 = b->qv.xyz[ax] - a->qv.xyz[ax];
    float d1 = b->qv.xyz[ay] - a->qv.xyz[ay];
    return (float)sqrt(d1 * d1 + d0 * d0);
}

// Retail 0x00432f60: set texture coordinates of every selected patch (mode 1 = by length, 2 = even grid).
void Patch_ResetTexturing(float scaleS, float scaleT, int mode)
{
    int x, y;
    float total, scale;
    vec3_t delta;

    if (!AnyPatchesSelected())
        return;
    Undo_Start("Patch set texturing");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5156
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (mode != 2 && (p->type & 0x40))
        {
            if (mode == 1)
            {
                for (y = 0; y < p->height; y++)
                {
                    total = 0.0f;
                    for (x = 1; x < p->width; x++)
                    {
                        VectorSubtract(p->ctrl[x][y].qv.xyz, p->ctrl[x - 1][y].qv.xyz, delta);
                        total += VectorLength(delta);
                    }
                    if (total == 0.0f)
                        total = 1.0f;
                    scale = scaleS / total;
                    p->ctrl[0][y].st[g_qeglobals.activeTexdef][0] = 0.0f;
                    total = 0.0f;
                    for (x = 1; x < p->width; x++)
                    {
                        VectorSubtract(p->ctrl[x][y].qv.xyz, p->ctrl[x - 1][y].qv.xyz, delta);
                        total += VectorLength(delta);
                        p->ctrl[x][y].st[g_qeglobals.activeTexdef][0] = scale * total;
                    }
                }
                for (x = 0; x < p->width; x++)
                {
                    total = 0.0f;
                    for (y = 1; y < p->height; y++)
                    {
                        VectorSubtract(p->ctrl[x][y].qv.xyz, p->ctrl[x][y - 1].qv.xyz, delta);
                        total += VectorLength(delta);
                    }
                    if (total == 0.0f)
                        total = 1.0f;
                    scale = scaleT / total;
                    p->ctrl[x][0].st[g_qeglobals.activeTexdef][1] = 0.0f;
                    total = 0.0f;
                    for (y = 1; y < p->height; y++)
                    {
                        VectorSubtract(p->ctrl[x][y].qv.xyz, p->ctrl[x][y - 1].qv.xyz, delta);
                        total += VectorLength(delta);
                        p->ctrl[x][y].st[g_qeglobals.activeTexdef][1] = scale * total;
                    }
                }
            }
            else
            {
                VectorSubtract(b->def->maxs, b->def->mins, delta);
                delta[2] *= 0.5f;
                int axis0, axis1;
                if (delta[2] < delta[0] && delta[2] < delta[1])
                {
                    axis0 = 0;
                    axis1 = 1;
                }
                else if (delta[1] < delta[0])
                {
                    axis0 = 0;
                    axis1 = 2;
                }
                else
                {
                    axis0 = 1;
                    axis1 = 2;
                }
                for (y = 0; y < p->height; y++)
                {
                    total = 0.0f;
                    for (x = 1; x < p->width; x++)
                    {
                        float d0 = p->ctrl[x][y].qv.xyz[axis0] - p->ctrl[x - 1][y].qv.xyz[axis0];
                        float d1 = p->ctrl[x][y].qv.xyz[axis1] - p->ctrl[x - 1][y].qv.xyz[axis1];
                        total += (float)sqrt(d0 * d0 + d1 * d1);
                    }
                    if (total == 0.0f)
                        total = 1.0f;
                    scale = scaleS / total;
                    p->ctrl[0][y].st[g_qeglobals.activeTexdef][0] = 0.0f;
                    total = 0.0f;
                    for (x = 1; x < p->width; x++)
                    {
                        float d0 = p->ctrl[x][y].qv.xyz[axis0] - p->ctrl[x - 1][y].qv.xyz[axis0];
                        float d1 = p->ctrl[x][y].qv.xyz[axis1] - p->ctrl[x - 1][y].qv.xyz[axis1];
                        total += (float)sqrt(d0 * d0 + d1 * d1);
                        p->ctrl[x][y].st[g_qeglobals.activeTexdef][0] = scale * total;
                    }
                }
                for (x = 0; x < p->width; x++)
                {
                    total = 0.0f;
                    for (y = 1; y < p->height; y++)
                    {
                        float d0 = p->ctrl[x][y].qv.xyz[axis0] - p->ctrl[x][y - 1].qv.xyz[axis0];
                        float d1 = p->ctrl[x][y].qv.xyz[axis1] - p->ctrl[x][y - 1].qv.xyz[axis1];
                        total += (float)sqrt(d0 * d0 + d1 * d1);
                    }
                    if (total == 0.0f)
                        total = 1.0f;
                    scale = scaleT / total;
                    p->ctrl[x][0].st[g_qeglobals.activeTexdef][1] = 0.0f;
                    total = 0.0f;
                    for (y = 1; y < p->height; y++)
                    {
                        float d0 = p->ctrl[x][y].qv.xyz[axis0] - p->ctrl[x][y - 1].qv.xyz[axis0];
                        float d1 = p->ctrl[x][y].qv.xyz[axis1] - p->ctrl[x][y - 1].qv.xyz[axis1];
                        total += (float)sqrt(d0 * d0 + d1 * d1);
                        p->ctrl[x][y].st[g_qeglobals.activeTexdef][1] = scale * total;
                    }
                }
            }
        }
        else
        {
            for (x = 0; x < p->width; x++)
            {
                for (y = 0; y < p->height; y++)
                {
                    p->ctrl[x][y].st[g_qeglobals.activeTexdef][0] = (float)x * scaleS / (float)(p->width - 1);
                    p->ctrl[x][y].st[g_qeglobals.activeTexdef][1] = (float)y * scaleT / (float)(p->height - 1);
                }
            }
        }
        if (g_qeglobals.activeTexdef == 1)
            p->flag_382f = 0;
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
}

void Patch_FitTexturing(patchMesh_t *p)
{
    for (int i = 0; i < p->width; i++)
    {
        for (int j = 0; j < p->height; j++)
        {
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][0] = (float)i / (float)(p->width - 1);
            p->ctrl[i][j].st[g_qeglobals.activeTexdef][1] = (float)j / (float)(p->height - 1);
        }
    }
    if (g_qeglobals.activeTexdef == 1)
        p->flag_382f = 0;
    if (p->cache_3824)
        free(p->cache_3824);
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    p->version++;
}

// Retail 0x00433910: apply a texture rotate, shift and scale to every selected patch.
void Patch_SetTextureInfo(texdef_t *info)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5336
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (info->rotate != 0.0f)
            Patch_RotateTexture(p, info->rotate);
        if (info->shift[0] != 0.0f || info->shift[1] != 0.0f)
            Patch_ShiftTexture(p, info->shift[0], info->shift[1]);
        if (info->scale[0] != 0.0f || info->scale[1] != 0.0f)
            Patch_ScaleTexture(p, info->scale[0], info->scale[1]);
    }
}

bool OnlyPatchesSelected()
{
    if (g_SelectedFaces.GetSize() > 0 || selected_brushes.next == &selected_brushes)
        return false;
    for (brush_t *pb = selected_brushes.next; pb != &selected_brushes; pb = pb->next)
    {
        if (!pb->patch)
            return false;
    }
    return true;
}

bool AnyPatchesSelected()
{
    for (brush_t *pb = selected_brushes.next; pb != &selected_brushes; pb = pb->next)
    {
        if (pb->patch)
            return true;
    }
    return false;
}

patchMesh_t *SinglePatchSelected()
{
    if (QE_SingleBrush(false))
    {
        brush_t *b = selected_brushes.next;
        if (b->patch)
            return b->patch->def;
    }
    return NULL;
}

// Retail 0x00433ad0: toggle the patch bend tool on or off.
void Patch_BendToggle()
{
    if (g_bPatchBendMode)
    {
        g_bPatchBendMode = false;
        HideInfoDialog();
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
        return;
    }
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Sys_Printf("Must bend a single patch");
        return;
    }
    if (p->type & 0x40)
    {
        Sys_Printf("Patch_BendToggle: Bending of terrain curves not implemented\n");
        return;
    }
    Patch_Save(p);
    g_bPatchBendMode = true;
    g_nPatchBendState = 0;
    g_bPatchAxisOnRow = true;
    g_nPatchAxisIndex = 1;
    ShowInfoDialog(g_pBendStateMsg[0]);
}

void Patch_BendHandleTAB()
{
    if (!g_bPatchBendMode)
        return;
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Patch_BendToggle();
        Sys_Printf("No patch to bend!");
        return;
    }
    if (p->type & 0x40)
    {
        Sys_Printf("Patch_BendHandleTAB: Bending of terrain curves not implemented\n");
        return;
    }
    bool bShift = ((unsigned)GetKeyState(VK_SHIFT) >> 15) & 1;
    if (g_nPatchBendState == 0)
    {
        g_nPatchAxisIndex += bShift ? -2 : 2;
        if (g_bPatchAxisOnRow)
        {
            if (bShift ? g_nPatchAxisIndex <= 0 : g_nPatchAxisIndex >= p->height)
            {
                g_bPatchAxisOnRow = false;
                g_nPatchAxisIndex = bShift ? p->width - 1 : 1;
            }
        }
        else if (bShift ? g_nPatchAxisIndex <= 0 : g_nPatchAxisIndex >= p->width)
        {
            g_bPatchAxisOnRow = true;
            g_nPatchAxisIndex = bShift ? p->height - 1 : 1;
        }
    }
    else if (g_nPatchBendState == 1)
    {
        g_nBendOriginIndex += bShift ? -1 : 1;
        if (g_bPatchAxisOnRow)
        {
            if (bShift)
            {
                if (g_nBendOriginIndex < 0)
                    g_nBendOriginIndex = p->width - 1;
            }
            else if (g_nBendOriginIndex > p->width - 1)
                g_nBendOriginIndex = 0;
            const float *xyz = p->ctrl[g_nBendOriginIndex][g_nPatchAxisIndex].qv.xyz;
            g_vBendOrigin[0] = xyz[0];
            g_vBendOrigin[1] = xyz[1];
            g_vBendOrigin[2] = xyz[2];
        }
        else
        {
            if (bShift)
            {
                if (g_nBendOriginIndex < 0)
                    g_nBendOriginIndex = p->height - 1;
            }
            else if (g_nBendOriginIndex > p->height - 1)
                g_nBendOriginIndex = 0;
            const float *xyz = p->ctrl[g_nPatchAxisIndex][g_nBendOriginIndex].qv.xyz;
            g_vBendOrigin[0] = xyz[0];
            g_vBendOrigin[1] = xyz[1];
            g_vBendOrigin[2] = xyz[2];
        }
    }
    else if (g_nPatchBendState == 2)
        g_bPatchLowerEdge ^= 1;
    g_nUpdateBits = -1;
}

// Retail 0x00433da0: step the bend tool to its next state.
void Patch_BendHandleEnter()
{
    if (!g_bPatchBendMode)
        return;
    if (g_nPatchBendState < 3)
    {
        g_nPatchBendState++;
        ShowInfoDialog(g_pBendStateMsg[g_nPatchBendState]);
        if (g_nPatchBendState == 1)
        {
            g_vBendOrigin[2] = 0;
            g_vBendOrigin[1] = 0;
            g_vBendOrigin[0] = 0;
            g_nBendOriginIndex = 0;
            Patch_BendHandleTAB();
            g_nUpdateBits = -1;
            return;
        }
        if (g_nPatchBendState == 2)
        {
            g_bPatchLowerEdge = 1;
            g_nUpdateBits = -1;
            return;
        }
    }
    else
        Patch_BendToggle();
    g_nUpdateBits = -1;
}

void Patch_BendHandleESC()
{
    if (g_bPatchBendMode)
    {
        Patch_BendToggle();
        patchMesh_t *p = SinglePatchSelected();
        if (p)
        {
            p->width = patchSave.width;
            p->height = patchSave.height;
            p->type = patchSave.type;
            memcpy(p->ctrl, patchSave.ctrl, sizeof(p->ctrl));
        }
        g_nUpdateBits = -1;
    }
}

void Patch_SetBendRotateOrigin()
{
    int nType = g_pParentWnd->m_pActiveXY->m_nViewType;
    int nDim3 = (nType == 2) ? 2 : (nType == 0) ? 0 : 1;
    g_vBendOrigin[nDim3] = 0.0f;
    VectorCopy(g_vBendOrigin, g_vRotateOrigin);
}

// Retail 0x00433ed0: select the bend axis row or column of the single selected patch.
void Patch_SelectBendAxis()
{
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Patch_BendToggle();
        return;
    }
    if (p->type & 0x40)
    {
        Sys_Printf("Patch_SelectBendAxis: Bending of terrain curves not implemented\n");
        return;
    }
    if (g_bPatchAxisOnRow)
        SelectRow(p, g_nPatchAxisIndex, false);
    else
        Patch_SelectColumn(p, g_nPatchAxisIndex, false);
    Patch_SetBendRotateOrigin();
}

// Retail 0x00433f20: select the bend-normal side (rows or columns) of the single selected patch.
void Patch_SelectBendNormal()
{
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Patch_BendToggle();
        return;
    }
    if (p->type & 0x40)
    {
        Sys_Printf("Patch_SelectBendNormal: Bending of terrain curves not implemented\n");
        return;
    }
    g_qeglobals.d_num_move_points = 0;
    if (g_bPatchAxisOnRow)
    {
        if (g_bPatchLowerEdge)
        {
            for (int i = 0; i < g_nPatchAxisIndex; i++)
                SelectRow(p, i, true);
        }
        else
        {
            for (int i = p->height - 1; i > g_nPatchAxisIndex; i--)
                SelectRow(p, i, true);
        }
    }
    else if (g_bPatchLowerEdge)
    {
        for (int i = 0; i < g_nPatchAxisIndex; i++)
            Patch_SelectColumn(p, i, true);
    }
    else
    {
        for (int i = p->width - 1; i > g_nPatchAxisIndex; i--)
            Patch_SelectColumn(p, i, true);
    }
    int nType = g_pParentWnd->m_pActiveXY->m_nViewType;
    int nDim3 = (nType == 2) ? 2 : (nType == 0) ? 0 : 1;
    g_vBendOrigin[nDim3] = 0.0f;
    VectorCopy(g_vBendOrigin, g_vRotateOrigin);
}

// Retail 0x00434040: toggle the insert/delete patch tool on or off.
void Patch_InsDelToggle()
{
    if (g_bPatchInsertMode)
    {
        g_bPatchInsertMode = false;
        HideInfoDialog();
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
        return;
    }
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Sys_Printf("Must work with a single patch");
        return;
    }
    Patch_Save(p);
    g_bPatchInsertMode = true;
    g_nPatchInsertState = 0;
    g_bPatchAxisOnRow = true;
    g_nPatchAxisIndex = 0;
    ShowInfoDialog(g_pInsDelStateMsg[0]);
}

void Patch_InsDelESC()
{
    if (g_bPatchInsertMode)
    {
        Patch_InsDelToggle();
        g_nUpdateBits = -1;
    }
}

// Empty in retail; the original name is unknown.
extern "C" void Patch_InsDelHandleENTER() {}

void Patch_InsDelHandleTAB()
{
    if (!g_bPatchInsertMode)
    {
        Patch_InsDelToggle();
        return;
    }
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Patch_BendToggle();
        Sys_Printf("No patch to bend!");
        return;
    }
    g_nPatchAxisIndex += 2;
    if (g_bPatchAxisOnRow)
    {
        if (g_nPatchAxisIndex >= p->height - 1)
        {
            g_bPatchAxisOnRow = false;
            g_nPatchAxisIndex = 0;
        }
    }
    else if (g_nPatchAxisIndex >= p->width - 1)
    {
        g_bPatchAxisOnRow = true;
        g_nPatchAxisIndex = 0;
    }
    g_nUpdateBits = -1;
}

// Retail 0x00434190: natural or cap texturing on every selected patch, as one undo step.
void Patch_NaturalizeSelected(bool bCap, bool bCycle, float fScaleS, float fScaleT)
{
    if (!AnyPatchesSelected())
        return;
    char *operation = bCycle ? "Patch cap texturing" : "Patch natural texturing";
    Undo_Start(operation);

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5747
        assert( b->patch->def == b->def->patch );
        if (bCap)
            Patch_CapTexture(b->patch->def, bCycle, fScaleS, fScaleT);
        else
            Patch_Naturalize(b->patch->def);
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
}

// Retail 0x00434290: lightmap texturing on every selected patch, as one undo step.
void Patch_Lightmap_Texturing()
{
    brush_t *b; bool any = false;
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        if (b->patch) { any = true; break; }
    if (!any)
        return;
    Undo_Start("Patch lightmap texturing");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5773
        assert( b->patch->def == b->def->patch );
        Patch_Lightmap_Texturing_Sub(b->patch->def);
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
}

// Retail 0x00434360: add (or remove) the control points inside a drag quad in the move list.
int Terrain_SelectPointsInQuad(const float *planes, bool bRemove)
{
    const plane_t *pl = (const plane_t *)planes;
    bool bChanged = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 5796
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        for (int x = 0; x < p->width; x++)
        {
            for (int y = 0; y < p->height; y++)
            {
                PatchControl *c = &p->ctrl[x][y];
                int k;
                for (k = 0; k < 4; k++)
                    if (DotProduct(p->ctrl[x][y].qv.xyz, pl[k].normal) >= pl[k].dist)
                        break;
                if (k != 4)
                    continue;
                if (bRemove)
                {
#line 5812
                    assert( !g_qeglobals.bLockPatchVerts && !g_qeglobals.bUnlockPatchVerts );
                    int idx = PointInMoveList(&p->ctrl[x][y]);
                    if (idx >= 0)
                    {
                        int n = g_qeglobals.d_num_move_points - idx;
                        if (n - 1 > 0)
                            memmove(&g_qeglobals.d_move_points[idx], &g_qeglobals.d_move_points[idx + 1], (n - 1) * 4);
                        g_qeglobals.d_num_move_points--;
                    }
                }
                else if (g_qeglobals.bLockPatchVerts)
                {
                    p->ctrl[x][y].flags_34 |= 2;
                    bChanged = true;
                }
                else if (g_qeglobals.bUnlockPatchVerts)
                {
                    p->ctrl[x][y].flags_34 &= ~2;
                    bChanged = true;
                }
                else if (!(p->ctrl[x][y].flags_34 & 2) && PointInMoveList(&p->ctrl[x][y]) < 0)
                {
                    bChanged = true;
                    Patch_AddMovePoint(p, c);
                }
            }
        }
    }
    return bChanged;
}

// Retail 0x00434630: apply a drag quad to the selected patch points, retrying in add mode.
void Terrain_SelectAreaPoints(const float *planes, bool bAdd)
{
    int bRetry = 1;
    if (!bAdd || g_qeglobals.bLockPatchVerts || g_qeglobals.bUnlockPatchVerts)
    {
        g_qeglobals.d_num_move_points = 0;
        bRetry = 0;
    }
    g_nPatchClickedView = -1;
    if (!Terrain_SelectPointsInQuad(planes, false) && bRetry)
        Terrain_SelectPointsInQuad(planes, true);
}

// Retail 0x00434690: add or remove the unique points that lie inside four planes (selection quad).
int Patch_SelectPointsInQuad(const plane_t *pl, bool bRemove)
{
    bool bChanged = false;
    if (g_qeglobals.bLockPatchVerts || g_qeglobals.bUnlockPatchVerts)
        return false;
    for (int i = 0; i < g_qeglobals.d_numPatchPoints; i++)
    {
        int k;
        for (k = 0; k < 4; k++)
            if (DotProduct(g_qeglobals.d_patchPoints[i], pl[k].normal) >= pl[k].dist)
                break;
        if (k != 4)
            continue;
        if (bRemove)
        {
#line 5891
            assert( !g_qeglobals.bLockPatchVerts && !g_qeglobals.bUnlockPatchVerts );
            int idx = PatchPoints2_Find(g_qeglobals.d_patchPoints[i]);
            if (idx >= 0)
            {
                int n = g_qeglobals.d_numPatchPoints2 - idx;
                if (n - 1 > 0)
                    memmove(g_qeglobals.d_patchPoints2[idx], g_qeglobals.d_patchPoints2[idx + 1], (n - 1) * sizeof(vec3_t));
                g_qeglobals.d_numPatchPoints2--;
            }
        }
        else if (PatchPoints2_Find(g_qeglobals.d_patchPoints[i]) < 0)
        {
            VectorCopy(g_qeglobals.d_patchPoints[i], g_qeglobals.d_patchPoints2[g_qeglobals.d_numPatchPoints2]);
            bChanged = true;
            g_qeglobals.d_numPatchPoints2++;
        }
    }
    return bChanged;
}

// Retail 0x00434810: apply a drag quad to the unique point list, retrying in add mode.
void Patch_SelectAreaPoints(const plane_t *planes, bool bAdd)
{
    int bRetry = 1;
    if (!bAdd)
    {
        g_qeglobals.d_numPatchPoints2 = 0;
        bRetry = 0;
    }
    g_nPatchClickedView = -1;
    if (!Patch_SelectPointsInQuad(planes, false) && bRetry)
        Patch_SelectPointsInQuad(planes, true);
}

// Q3 Patch_GetTextureName
const char *Patch_GetTextureName()
{
    patch_t *pp = selected_brushes.next->patch;
    if (pp)
        return pp->def->radMat[g_qeglobals.activeMaterial]->name;
    return "";
}

// Retail 0x00434880: duplicate a patch mesh with a fresh cache.
patchMesh_t *Patch_Duplicate(const patchMesh_t *src)
{
    patchMesh_t *p = MakeNewPatch();
    *p = *src;
    p->cache_3824 = NULL;
    p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
    AddBrushForPatch(p, src->symbiot->owner);
    return p;
}

// Retail 0x004348e0: thicken the selected patch with an offset copy and optional seam strips.
void Patch_Thicken(int thickness, bool bSeam)
{
    int i, j, h, w;
    brush_t *b;
    patchMesh_t *pSeam;
    vec3_t vMin, vMax;

    thickness = -thickness;
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Sys_Printf("Cannot thicken multiple patches. Please select a single patch.\n");
        return;
    }
    if (p->type & 0x40)
    {
        Sys_Printf("Thickening of terrain patches not yet implemented.  Tell the coders if you need this feature.\n");
        return;
    }
    Undo_Start("Patch thicken");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    Patch_MeshNormals(p);
    patchMesh_t *dup = Patch_Duplicate(p);
    for (i = 0; i < p->width; i++)
    {
        for (j = 0; j < p->height; j++)
        {
            VectorMA(p->ctrl[i][j].qv.xyz, (float)thickness, p->ctrl[i][j].normal, dup->ctrl[i][j].qv.xyz);
        }
    }
    Patch_Rebuild(dup, true);
    dup->type |= 0x4000;
    b = Brush_AddInstance(dup->symbiot, selected_brushes.next->owner);
    Brush_AddToList(b, &selected_brushes);
    if (bSeam)
    {
        if (!(p->type & 1))
        {
            b = Patch_GenericMesh(3, p->height, 2, false, true);
#line 6006
            assert( b->patch->def == b->def->patch );
            pSeam = b->patch->def;
            pSeam->type |= 0x2000;
            for (j = 0; j < p->height; j++)
            {
                VectorCopy(p->ctrl[0][j].qv.xyz, pSeam->ctrl[0][j].qv.xyz);
                VectorCopy(dup->ctrl[0][j].qv.xyz, pSeam->ctrl[2][j].qv.xyz);
                VectorAdd(pSeam->ctrl[0][j].qv.xyz, pSeam->ctrl[2][j].qv.xyz, pSeam->ctrl[1][j].qv.xyz);
                VectorScale(pSeam->ctrl[1][j].qv.xyz, 0.5f, pSeam->ctrl[1][j].qv.xyz);
            }
            Patch_CalcBounds(pSeam, vMin, vMax, true);
            Brush_RebuildBrush(pSeam->symbiot, vMin, vMax);
            Patch_Naturalize(pSeam);
            patchInvertRows(pSeam);
            void *old = pSeam->cache_3824;
            if (old)
                free(old);
            pSeam->cache_3824 = Patch_GenericMesh2(pSeam, g_qeglobals.activeTexdef, NULL, NULL);
            pSeam->version++;
            Select_Brush(b, 1, 1, 0);

            w = p->width - 1;
            b = Patch_GenericMesh(3, p->height, 2, false, true);
#line 6025
            assert( b->patch->def == b->def->patch );
            pSeam = b->patch->def;
            pSeam->type |= 0x2000;
            for (j = 0; j < p->height; j++)
            {
                VectorCopy(p->ctrl[w][j].qv.xyz, pSeam->ctrl[0][j].qv.xyz);
                VectorCopy(dup->ctrl[w][j].qv.xyz, pSeam->ctrl[2][j].qv.xyz);
                VectorAdd(pSeam->ctrl[0][j].qv.xyz, pSeam->ctrl[2][j].qv.xyz, pSeam->ctrl[1][j].qv.xyz);
                VectorScale(pSeam->ctrl[1][j].qv.xyz, 0.5f, pSeam->ctrl[1][j].qv.xyz);
            }
            Patch_CalcBounds(pSeam, vMin, vMax, true);
            Brush_RebuildBrush(pSeam->symbiot, vMin, vMax);
            Patch_Naturalize(pSeam);
            Select_Brush(b, 1, 1, 0);
        }

        b = Patch_GenericMesh(p->width, 3, 2, false, true);
#line 6043
        assert( b->patch->def == b->def->patch );
        pSeam = b->patch->def;
        pSeam->type |= 0x2000;
        for (i = 0; i < p->width; i++)
        {
            VectorCopy(p->ctrl[i][0].qv.xyz, pSeam->ctrl[i][0].qv.xyz);
            VectorCopy(dup->ctrl[i][0].qv.xyz, pSeam->ctrl[i][2].qv.xyz);
            VectorAdd(pSeam->ctrl[i][0].qv.xyz, pSeam->ctrl[i][2].qv.xyz, pSeam->ctrl[i][1].qv.xyz);
            VectorScale(pSeam->ctrl[i][1].qv.xyz, 0.5f, pSeam->ctrl[i][1].qv.xyz);
        }
        Patch_CalcBounds(pSeam, vMin, vMax, true);
        Brush_RebuildBrush(pSeam->symbiot, vMin, vMax);
        Patch_Naturalize(pSeam);
        patchInvertRows(pSeam);
        void *old = pSeam->cache_3824;
        if (old)
            free(old);
        pSeam->cache_3824 = Patch_GenericMesh2(pSeam, g_qeglobals.activeTexdef, NULL, NULL);
        pSeam->version++;
        Select_Brush(b, 1, 1, 0);

        h = p->height - 1;
        b = Patch_GenericMesh(p->width, 3, 2, false, true);
#line 6062
        assert( b->patch->def == b->def->patch );
        pSeam = b->patch->def;
        pSeam->type |= 0x2000;
        for (i = 0; i < p->width; i++)
        {
            VectorCopy(p->ctrl[i][h].qv.xyz, pSeam->ctrl[i][0].qv.xyz);
            VectorCopy(dup->ctrl[i][h].qv.xyz, pSeam->ctrl[i][2].qv.xyz);
            VectorAdd(pSeam->ctrl[i][0].qv.xyz, pSeam->ctrl[i][2].qv.xyz, pSeam->ctrl[i][1].qv.xyz);
            VectorScale(pSeam->ctrl[i][1].qv.xyz, 0.5f, pSeam->ctrl[i][1].qv.xyz);
        }
        Patch_CalcBounds(pSeam, vMin, vMax, true);
        Brush_RebuildBrush(pSeam->symbiot, vMin, vMax);
        Patch_Naturalize(pSeam);
        Select_Brush(b, 1, 1, 0);
    }
    patchInvertRows(dup);
    void *old = dup->cache_3824;
    if (old)
        free(old);
    dup->cache_3824 = Patch_GenericMesh2(dup, g_qeglobals.activeTexdef, NULL, NULL);
    dup->version++;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
}

// Q3 Patch_Transpose
void Patch_TransposeMesh(patchMesh_t *p)
{
    int i, j, w;
    PatchControl tmp;

    if (p->type & 0x40)
    {
        for (i = 0; i < p->width; i++)
        {
            for (j = 0; j < p->height; j++)
                p->ctrl[i][j].flags_34 ^= 1;
        }
    }

    if (p->width > p->height)
    {
        for (i = 0; i < p->height; i++)
        {
            for (j = i + 1; j < p->width; j++)
            {
                if (j < p->height)
                {
                    tmp = p->ctrl[j][i];
                    p->ctrl[j][i] = p->ctrl[i][j];
                    p->ctrl[i][j] = tmp;
                }
                else
                {
                    p->ctrl[i][j] = p->ctrl[j][i];
                }
            }
        }
    }
    else
    {
        for (i = 0; i < p->width; i++)
        {
            for (j = i + 1; j < p->height; j++)
            {
                if (j < p->width)
                {
                    tmp = p->ctrl[i][j];
                    p->ctrl[i][j] = p->ctrl[j][i];
                    p->ctrl[j][i] = tmp;
                }
                else
                {
                    p->ctrl[j][i] = p->ctrl[i][j];
                }
            }
        }
    }

    w = p->width;
    p->width = p->height;
    p->height = w;
}

// Retail 0x004353d0: transpose every selected patch (swap rows and columns, flip winding).
void Patch_Transpose()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 6161
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        Patch_TransposeMesh(p);
        patchInvertRows(p);
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
        Patch_Rebuild(p, true);
    }
}

// Retail 0x004354b0: snap the selected control points, or the whole selection, to the grid.
void Patch_SnapVertToGrid()
{
    vec3_t oldPos[0x400];
    brush_t *b;
    int i, j, k;

    bool patchesOnly = false;
    if (g_qeglobals.d_num_move_points > 0)
    {
        brush_t *scan = selected_brushes.next;
        if (scan != &selected_brushes)
        {
            patchesOnly = true;
            for (; scan != &selected_brushes; scan = scan->next)
            {
                if (!scan->patch)
                {
                    patchesOnly = false;
                    break;
                }
            }
        }
    }
    if (patchesOnly)
    {
        if (g_qeglobals.d_num_move_points > sizeof(oldPos) / sizeof(oldPos[0]) + 1)
        {
            Sys_Printf("Can only grid snap selected vertices if less than %i selected\n", sizeof(oldPos) / sizeof(oldPos[0]) + 1);
            return;
        }
        for (i = 0; i < g_qeglobals.d_num_move_points; i++)
        {
            VectorCopy(g_qeglobals.d_move_points[i], oldPos[i]);
            for (int n = 0; n < 3; n++)
                g_qeglobals.d_move_points[i][n] = floor(g_qeglobals.d_move_points[i][n] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
        }
        for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            if (b->patch)
            {
#line 6215
                assert( b->patch->def == b->def->patch );
                Patch_Rebuild(b->patch->def, true);
            }
        }
        g_nUpdateBits = -1;
        return;
    }
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
        {
            Brush_SnapToGrid(b->def);
            continue;
        }
#line 6232
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        for (i = 0; i < p->width; i++)
        {
            for (j = 0; j < p->height; j++)
            {
                for (k = 0; k < 3; k++)
                    p->ctrl[i][j].qv.xyz[k] = floor(p->ctrl[i][j].qv.xyz[k] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
            }
        }
        Patch_Rebuild(p, true);
    }
}

// Retail 0x00435760: swap the current layer material on a patch brush when its name matches (or when forced).
bool Patch_FindReplaceTexture(brushdef_t *b, const char *oldName, char *newName, bool bForce)
{
#line 6256
    assert( b );
#line 6257
    assert( b->patch );
    bool bReplaced = false;
    patchMesh_t *p = b->patch;
    if (bForce || !stricmp(p->radMat[g_qeglobals.activeMaterial]->name, oldName))
    {
        p->radMat[g_qeglobals.activeMaterial] = Texture_GetHandle(newName);
        p->version++;
        bReplaced = true;
    }
    return bReplaced;
}

void Patch_RebuildAll()
{
    for (brush_t *b = active_brushes.next; b && b != &active_brushes; b = b->next)
    {
        if (b->patch)
        {
#line 6282
            assert( b->patch->def == b->def->patch );
            patchMesh_t *p = b->patch->def;
            if (p->cache_3824)
                free(p->cache_3824);
            p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
            p->version++;
        }
    }
}

// Retail 0x00435900: spread the selected control points of one row evenly between the first two selected points.
void Patch_RedistributeRow(patchMesh_t *p, int row)
{
    vec3_t first, second;
    bool bFirst = false, bSecond = false;
    int iFirst = 0, iSecond = 0;
    int i;

    for (i = 0; i < p->height; i++)
    {
        if (PointInMoveList(&p->ctrl[row][i]) == -1)
            continue;
        if (!bFirst)
        {
            bFirst = true;
            VectorCopy(p->ctrl[row][i].qv.xyz, first);
            iFirst = i;
        }
        else
        {
            bSecond = true;
            iSecond = i;
            VectorCopy(p->ctrl[row][i].qv.xyz, second);
        }
    }
    if (!bFirst || !bSecond)
        return;
    int steps = iSecond - iFirst;
    for (i = 0; i < p->height; i++)
    {
        if (PointInMoveList(&p->ctrl[row][i]) == -1)
            continue;
        if (p->ctrl[row][i].flags_34 & 2)
            continue;
        float t = (float)(i - iFirst) / (float)steps;
        for (int k = 0; k < 3; k++)
            p->ctrl[row][i].qv.xyz[k] = first[k] * (1.0f - t) + second[k] * t;
    }
}

// Retail 0x00435a80: spread the selected control points of one column evenly between the first two selected points.
void Patch_RedistributeColumn(patchMesh_t *p, int col)
{
    vec3_t first, second;
    bool bFirst = false, bSecond = false;
    int iFirst = 0, iSecond = 0;
    int i;

    for (i = 0; i < p->width; i++)
    {
        if (PointInMoveList(&p->ctrl[i][col]) == -1)
            continue;
        if (!bFirst)
        {
            bFirst = true;
            VectorCopy(p->ctrl[i][col].qv.xyz, first);
            iFirst = i;
        }
        else
        {
            bSecond = true;
            iSecond = i;
            VectorCopy(p->ctrl[i][col].qv.xyz, second);
        }
    }
    if (!bFirst || !bSecond)
        return;
    int steps = iSecond - iFirst;
    for (i = 0; i < p->width; i++)
    {
        if (PointInMoveList(&p->ctrl[i][col]) == -1)
            continue;
        if (p->ctrl[i][col].flags_34 & 2)
            continue;
        float t = (float)(i - iFirst) / (float)steps;
        for (int k = 0; k < 3; k++)
            p->ctrl[i][col].qv.xyz[k] = first[k] * (1.0f - t) + second[k] * t;
    }
}

// Retail 0x00435c00: nudge each selected control point down onto the nearest surface.
void Patch_RedistributeVerts()
{
    if (g_qeglobals.d_select_mode != 1 && g_qeglobals.d_select_mode != 4)
        return;
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Sys_Printf("must have a single patch selected to redistribute");
        return;
    }
    vec3_t dir;
    VectorSet(dir, 0.0f, 0.0f, -1.0f);
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        vec3_t org, end;
        VectorCopy(g_qeglobals.d_move_points[i], org);
        edTrace_t tr = Trace_AllDirectionsIfFailed(org, dir, 0x200);
        if (tr.brush)
        {
            VectorMA(org, tr.dist, dir, end);
            VectorCopy(end, g_qeglobals.d_move_points[i]);
        }
    }
    Patch_Rebuild(p, true);
    g_nUpdateBits = -1;
}

// Retail 0x00435d20: redistribute the selected control points between selected ends of each row and column.
void DoRedistPatchPts()
{
    if (g_qeglobals.d_select_mode != 1 && g_qeglobals.d_select_mode != 4)
        return;
    patchMesh_t *p = SinglePatchSelected();
    if (!p)
    {
        Sys_Printf("must have a single patch selected to redistribute");
        return;
    }
    bool bAny = false;
    for (int i = 0; i < p->width; i++)
        for (int j = 0; j < p->height; j++)
            if (PointInMoveList(&p->ctrl[i][j]) != -1)
            {
                bAny = true;
                break;
            }
    if (!bAny)
    {
        Sys_Printf("No vertices selected, can't redistribute.\n");
        return;
    }
    for (int j = 0; j < p->height; j++)
        Patch_RedistributeColumn(p, j);
    for (int i = 0; i < p->width; i++)
        Patch_RedistributeRow(p, i);
    Sys_Printf("Redistributing patch points.\n");
    g_nUpdateBits = -1;
    Patch_Rebuild(p, true);
}

// Retail 0x00435e40: weld the selected control points onto the nearest unique point within the tolerance.
void Patch_ConnectVerts()
{
    vec3_t oldPos[0x1000];

    if (g_qeglobals.d_num_move_points < 1)
    {
        Sys_Printf("can only connect patch vertices if at least 1 vertices are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points > sizeof(oldPos) / sizeof(oldPos[0]) + 1)
    {
        Sys_Printf("can only connect patch vertices if at most %i vertices are selected\n", sizeof(oldPos) / sizeof(oldPos[0]) + 1);
        return;
    }
    float tolSq = (float)(g_PrefsDlg.m_nTolerantWeldThreshold * g_PrefsDlg.m_nTolerantWeldThreshold);
    int nMerged = 0;
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        float best = tolSq + 1.0f;
        int idx = -1;
        for (int k = 0; k < g_qeglobals.d_numPatchPoints2; k++)
        {
            vec2_t delta;
            Vector2Subtract(g_qeglobals.d_patchPoints2[k], g_qeglobals.d_move_points[i], delta);
            float distSq = delta[0] * delta[0] + delta[1] * delta[1];
            if (distSq > tolSq)
                continue;
            if (distSq >= best)
                continue;
            best = distSq;
            idx = k;
        }
        if (best > tolSq)
            continue;
        VectorCopy(g_qeglobals.d_move_points[i], oldPos[i]);
        VectorCopy(g_qeglobals.d_patchPoints2[idx], g_qeglobals.d_move_points[i]);
        nMerged++;
    }
    if (nMerged)
    {
        if (nMerged == 1)
            Sys_Printf("Merged 1 vertex\n");
        else
            Sys_Printf("Merged %i vertices\n", nMerged);
    }
    else
        Sys_Printf("No vertices are close enough to do Tolerant Weld\n");
    g_qeglobals.d_num_move_points = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        if (b->patch)
            Patch_Rebuild(b->patch->def, true);
    g_nUpdateBits = -1;
}

// Retail 0x00436000: snap the selected control points onto the first unique point, per unlocked axis.
void Patch_SnapPointsToFirst()
{
    vec3_t oldPos[0x400];

    if (g_qeglobals.d_num_move_points < 1)
    {
        Sys_Printf("can only connect patch vertices if at least 1 patch vertices are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points > sizeof(oldPos) / sizeof(oldPos[0]) + 1)
    {
        Sys_Printf("can only connect patch vertices if at most %i vertices are selected\n", sizeof(oldPos) / sizeof(oldPos[0]) + 1);
        return;
    }
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        if (!(g_nScaleHow & 1) && !(g_nScaleHow & 2) && !(g_nScaleHow & 4))
        {
            VectorCopy(g_qeglobals.d_move_points[i], oldPos[i]);
            VectorCopy(g_qeglobals.d_patchPoints2[0], g_qeglobals.d_move_points[i]);
        }
        else
        {
            VectorCopy(g_qeglobals.d_move_points[i], oldPos[i]);
            if (!(g_nScaleHow & 1))
            {
                oldPos[i][0] = g_qeglobals.d_move_points[i][0];
                g_qeglobals.d_move_points[i][0] = g_qeglobals.d_patchPoints2[0][0];
            }
            if (!(g_nScaleHow & 2))
            {
                oldPos[i][1] = g_qeglobals.d_move_points[i][1];
                g_qeglobals.d_move_points[i][1] = g_qeglobals.d_patchPoints2[0][1];
            }
            if (!(g_nScaleHow & 4))
            {
                oldPos[i][2] = g_qeglobals.d_move_points[i][2];
                g_qeglobals.d_move_points[i][2] = g_qeglobals.d_patchPoints2[0][2];
            }
        }
    }
    g_qeglobals.d_num_move_points = 0;
    g_qeglobals.d_numPatchPoints2 = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        if (b->patch)
            Patch_Rebuild(b->patch->def, true);
    g_nUpdateBits = -1;
}

// Retail 0x00436170: tolerant weld of the selected control points onto each other.
void Patch_WeldPoints()
{
    vec3_t oldPos[0x1000];

    if (!OnlyPatchesSelected())
    {
        Sys_Printf("can only connect patch vertices if only patches are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points < 2)
    {
        Sys_Printf("can only connect patch vertices if at least 2 vertices are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points > sizeof(oldPos) / sizeof(oldPos[0]) + 1)
    {
        Sys_Printf("can only connect patch vertices if at most %i vertices are selected\n", sizeof(oldPos) / sizeof(oldPos[0]) + 1);
        return;
    }
    float tolSq = (float)(g_PrefsDlg.m_nTolerantWeldThreshold * g_PrefsDlg.m_nTolerantWeldThreshold);
    int nMerged = 0;
    for (int i = g_qeglobals.d_num_move_points - 1; i > 0; i--)
    {
        for (int k = i - 1; k >= 0; k--)
        {
            vec2_t delta;
            Vector2Subtract(g_qeglobals.d_move_points[k], g_qeglobals.d_move_points[i], delta);
            float distSq = delta[0] * delta[0] + delta[1] * delta[1];
            if (distSq <= tolSq)
            {
                VectorCopy(g_qeglobals.d_move_points[i], oldPos[i - 1]);
                VectorCopy(g_qeglobals.d_move_points[k], g_qeglobals.d_move_points[i]);
                nMerged++;
            }
        }
    }
    if (nMerged)
    {
        if (nMerged == 1)
            Sys_Printf("Merged 1 vertex\n");
        else
            Sys_Printf("Merged %i vertices\n", nMerged);
    }
    else
        Sys_Printf("No vertices are close enough to do Tolerant Weld\n");
    g_qeglobals.d_num_move_points = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        if (b->patch)
            Patch_Rebuild(b->patch->def, true);
    g_nUpdateBits = -1;
}

// Retail 0x004364b0: push the selected patch points out to a circle around their centre.
void Patch_SplayPoints()
{
    vec3_t oldPos[0x400];
    vec2_t center, mins, maxs;
    int i;

    if (!OnlyPatchesSelected())
    {
        Sys_Printf("can only connect patch vertices if only patches are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points < 2)
    {
        Sys_Printf("can only splay patch vertices if at least 2 vertices are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points > sizeof(oldPos) / sizeof(oldPos[0]) + 1)
    {
        Sys_Printf("can only splay patch vertices if at most %i vertices are selected\n", sizeof(oldPos) / sizeof(oldPos[0]) + 1);
        return;
    }
    Vector2Copy(g_qeglobals.d_move_points[0], mins);
    Vector2Copy(g_qeglobals.d_move_points[0], maxs);
    i = g_qeglobals.d_num_move_points - 1;
    if (i > 0)
    {
        do
        {
            AddPointToBounds2D(g_qeglobals.d_move_points[i], mins, maxs);
            i--;
        } while (i > 0);
    }
    center[0] = (mins[0] + maxs[0]) * 0.5f;
    center[1] = (mins[1] + maxs[1]) * 0.5f;
    float radius = (float)g_PrefsDlg.m_nSplayDistance;
    for (i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        vec2_t delta;
        VectorCopy(g_qeglobals.d_move_points[i], oldPos[i]);
        Vector2Subtract(g_qeglobals.d_move_points[i], center, delta);
        Vec2Normalize(delta);
        float *pt = g_qeglobals.d_move_points[i];
        pt[0] = center[0] + radius * delta[0];
        pt[1] = center[1] + radius * delta[1];
    }
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        if (b->patch)
            Patch_Rebuild(b->patch->def, true);
    g_nUpdateBits = -1;
}

// Retail 0x00436690: draw lines between selected-patch control points that are close together.
void Patch_DrawPointLinks()
{
    GfxPointVertex verts[1362];
    vec4_t color = {0.3f, 0.8f, 0.6f, 1.0f};
    unsigned int packed;
    brush_t *b;
    int i, j;

    if (!OnlyPatchesSelected())
        return;
    if (g_qeglobals.d_numpoints < 2)
        return;
    g_qeglobals.d_numpoints = 0;
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 6859
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        for (i = 0; i < p->width; i++)
        {
            for (j = 0; j < p->height; j++)
            {
                VectorCopy(p->ctrl[i][j].qv.xyz, g_qeglobals.d_points[g_qeglobals.d_numpoints]);
                if (g_qeglobals.d_numpoints < 0x7ff)
                    g_qeglobals.d_numpoints++;
            }
        }
    }
    float radiusSq = (float)(g_PrefsDlg.m_nTolerantWeldThreshold * g_PrefsDlg.m_nTolerantWeldThreshold);
    re.ColorToBytes(color, &packed);
    int lines = 0;
    bool bAny = false;
    int count = 0;
    for (i = g_qeglobals.d_numpoints - 1; i > 0; i--)
    {
        for (j = i - 1; j >= 0; j--)
        {
            vec2_t delta;
            Vector2Subtract(g_qeglobals.d_points[j], g_qeglobals.d_points[i], delta);
            float d = delta[0] * delta[0] + delta[1] * delta[1];
            if (d <= radiusSq && d > 0.1f)
            {
                count = R_Add3DLine(verts, g_qeglobals.d_points[j], g_qeglobals.d_points[i], &packed, 1, count, 1362);
                lines++;
                bAny = true;
                if (lines > 400)
                    break;
            }
        }
    }
    if (count)
        re.AddLines(count / 2, 1, verts);
    if (bAny)
        g_nUpdateBits |= 2;
}

// Retail 0x004369b0: connect the selected patch points or vertices depending on the selection.
void ConnectVertices()
{
    vec3_t oldPos[0x400];

    if (g_PrefsDlg.m_bTolerantWeld == 1)
    {
        if (OnlyPatchesSelected())
            Patch_WeldPoints();
        else
            Patch_ConnectVerts();
        return;
    }
    if (!AnyPatchesSelected())
    {
        Sys_Printf("can only connect patch vertices if a patch selected\n");
        return;
    }
    if (g_qeglobals.d_numPatchPoints2 > 0)
    {
        Patch_SnapPointsToFirst();
        return;
    }
    if (g_qeglobals.d_num_move_points < 2)
    {
        Sys_Printf("can only connect patch vertices if at least 2 vertices are selected\n");
        return;
    }
    if (g_qeglobals.d_num_move_points > sizeof(oldPos) / sizeof(oldPos[0]) + 1)
    {
        Sys_Printf("can only connect patch vertices if at most %i vertices are selected\n", sizeof(oldPos) / sizeof(oldPos[0]) + 1);
        return;
    }
    for (int i = 1; i < g_qeglobals.d_num_move_points; i++)
    {
        if (!(g_nScaleHow & 1) && !(g_nScaleHow & 2) && !(g_nScaleHow & 4))
        {
            VectorCopy(g_qeglobals.d_move_points[i], oldPos[i - 1]);
            VectorCopy(g_qeglobals.d_move_points[0], g_qeglobals.d_move_points[i]);
        }
        else
        {
            VectorCopy(g_qeglobals.d_move_points[i], oldPos[i - 1]);
            if (!(g_nScaleHow & 1))
            {
                oldPos[i - 1][0] = g_qeglobals.d_move_points[i][0];
                g_qeglobals.d_move_points[i][0] = g_qeglobals.d_move_points[0][0];
            }
            if (!(g_nScaleHow & 2))
            {
                oldPos[i - 1][1] = g_qeglobals.d_move_points[i][1];
                g_qeglobals.d_move_points[i][1] = g_qeglobals.d_move_points[0][1];
            }
            if (!(g_nScaleHow & 4))
            {
                oldPos[i - 1][2] = g_qeglobals.d_move_points[i][2];
                g_qeglobals.d_move_points[i][2] = g_qeglobals.d_move_points[0][2];
            }
        }
    }
    g_qeglobals.d_num_move_points = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        if (b->patch)
            Patch_Rebuild(b->patch->def, true);
    g_nUpdateBits = -1;
}

// Retail 0x00436bc0: ray/triangle test against a plane normal; mode 1 flips the triangle winding.
bool RayTriangle(const float *pt, const float *nrm, const float *tri1, const float *org, const float *tri0, int mode, float *outT, float *outU, float *outV)
{
    vec3_t tvec, edge1, edge2, pvec, qvec;
    float det, sign, u, v;
    const float *base;

    base = mode == 1 ? tri0 : tri1;
    tri0 = mode == 1 ? tri1 : tri0;
    VectorSubtract(org, base, edge1);
    VectorSubtract(tri0, base, edge2);
    Vec3Cross(nrm, edge2, pvec);
    det = DotProduct(edge1, pvec);
    if (det < 0.0001)
    {
        if (mode != 0 || det > -0.0001)
            return false;
        sign = -1.0f;
        det = -det;
    }
    else
    {
        sign = 1.0f;
    }
    VectorSubtract(pt, base, tvec);
    u = DotProduct(tvec, pvec) * sign;
    if (u < 0.0f || u > det)
        return false;
    Vec3Cross(tvec, edge1, qvec);
    v = sign * DotProduct(nrm, qvec);
    if (v < 0.0f || v + u > det)
        return false;
    *outT = DotProduct(edge2, qvec) * sign / det;
    if (outU)
        *outU = u / det;
    if (outV)
        *outV = v / det;
    return true;
}

// Retail 0x00436dc0: ray against a patch's drawn triangles; nearest hit past 2 units.
#line 7080
bool Patch_Ray(const float *origin, const float *dir, patch_t *pm, float *dist, int *row, int *col, unsigned char *hitInfo, float *normal)
{
    bool hit = false;
    float best = 3.402823466e+38f;
    float t, u, v, w;
    float plane[4];
    float color[4];
    mesh_t *mesh;
    int bestRow, bestCol, i, j;
    drawVert_t *a, *b, *c, *d;

#line 7087
    assert(pm);
    assert(pm->def);
    mesh = (mesh_t *)pm->def->cache_3824;
    if (!mesh)
        return false;
    bestRow = 0;
    bestCol = 0;
    for (j = 0; j < mesh->height - 1; j++)
    {
        for (i = 0; i < mesh->width - 1; i++)
        {
            int idx = j * mesh->width + i;
            if ((pm->def->type & 0x40) && (pm->def->ctrl[i][j].flags_34 & 1))
            {
                a = &mesh->verts[idx];
                b = &mesh->verts[idx + 1];
                c = &mesh->verts[idx + mesh->width + 1];
                d = &mesh->verts[idx + mesh->width];
            }
            else
            {
                b = &mesh->verts[idx];
                c = &mesh->verts[idx + 1];
                d = &mesh->verts[idx + mesh->width + 1];
                a = &mesh->verts[idx + mesh->width];
            }
            if ((RayTriangle(origin, dir, a->xyz, b->xyz, c->xyz, 0, &t, &u, &v)
                 || RayTriangle(origin, dir, a->xyz, c->xyz, b->xyz, 0, &t, &v, &u))
                && t > 2.0f)
            {
                hit = true;
                if (best > t)
                {
                    if (normal)
                    {
                        PlaneFromPoints(plane, b->xyz, a->xyz, c->xyz);
                        normal[0] = plane[0];
                        normal[1] = plane[1];
                        normal[2] = plane[2];
                    }
                    w = 1.0f - u - v;
                    best = t;
                    bestRow = i;
                    bestCol = j;
                    color[0] = a->color[0] * w + b->color[0] * u + c->color[0] * v;
                    color[1] = a->color[1] * w + b->color[1] * u + c->color[1] * v;
                    color[2] = a->color[2] * w + b->color[2] * u + c->color[2] * v;
                    color[3] = a->color[3] * w + b->color[3] * u + c->color[3] * v;
                }
            }
            if ((RayTriangle(origin, dir, a->xyz, c->xyz, d->xyz, 0, &t, &u, &v)
                 || RayTriangle(origin, dir, a->xyz, d->xyz, c->xyz, 0, &t, &v, &u))
                && t > 2.0f)
            {
                hit = true;
                if (best > t)
                {
                    if (normal)
                    {
                        PlaneFromPoints(plane, c->xyz, a->xyz, d->xyz);
                        normal[0] = plane[0];
                        normal[1] = plane[1];
                        normal[2] = plane[2];
                    }
                    w = 1.0f - u - v;
                    best = t;
                    bestRow = i;
                    bestCol = j;
                    color[0] = a->color[0] * w + c->color[0] * u + d->color[0] * v;
                    color[1] = a->color[1] * w + c->color[1] * u + d->color[1] * v;
                    color[2] = a->color[2] * w + c->color[2] * u + d->color[2] * v;
                    color[3] = a->color[3] * w + c->color[3] * u + d->color[3] * v;
                }
            }
        }
    }
    if (hit)
    {
        *dist = best;
        if (row)
            *row = bestRow;
        if (col)
            *col = bestCol;
        if (hitInfo)
        {
            hitInfo[0] = I_fround(color[0]);
            hitInfo[1] = I_fround(color[1]);
            hitInfo[2] = I_fround(color[2]);
            hitInfo[3] = I_fround(color[3]);
        }
    }
    return hit;
}

// Retail 0x00437390: distance between the positions of two control points (passed by value).
float PatchControl_Distance(PatchControl a, PatchControl b)
{
    vec3_t v;
    for (int i = 0; i < 3; i++)
    {
        v[i] = a.qv.xyz[i] - b.qv.xyz[i];
        v[i] *= v[i];
    }
    return sqrtf(v[0] + v[1] + v[2]);
}

// Retail 0x00437400: flip every terrain quad diagonal that is longer than the other one.
void Terrain_TurnLongEdges()
{
    int nFaces = 0;
    int nBrushes = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch || b->patch->def->type != 0x40)
            continue;
        int width = b->patch->def->width;
        int height = b->patch->def->height;
        bool bFlipped = false;
        for (int x = 0; x < width - 1; x++)
        {
            for (int y = 0; y < height - 1; y++)
            {
                float d1 = PatchControl_Distance(b->patch->def->ctrl[x][y], b->patch->def->ctrl[x + 1][y + 1]);
                float d2 = PatchControl_Distance(b->patch->def->ctrl[x + 1][y], b->patch->def->ctrl[x][y + 1]);
                if (d1 == d2)
                    continue;
                if (b->patch->def->ctrl[x][y].flags_34 & 1)
                {
                    if (d1 < d2)
                        continue;
                }
                else if (d1 > d2)
                    continue;
                if (!bFlipped)
                {
                    Undo_Start("Turn terrain edge");

                    Undo_AddBrush((brushdef_t *)b->patch->def->symbiot);
                }
                b->patch->def->ctrl[x][y].flags_34 ^= 1;
                bFlipped = true;
                nFaces++;
            }
        }
        if (bFlipped)
        {
            nBrushes++;
            Patch_Rebuild(b->patch->def, true);
        }
        Undo_TouchBrush((brushdef_t *)b->patch->def->symbiot);
        Undo_End();
    }
    Sys_Printf("Autofliped %i faces in %i brushes.\n", nFaces, nBrushes);
    g_nUpdateBits = -1;
}



#line 7119
// Retail 0x00437730: pick the terrain patch edge under a ray and flip its diagonal.
void Patch_TurnEdge(const float *origin, const float *dir)
{
    float t, bestT = 3.402823466e+38f;
    int x, y;
    patchMesh_t *best = NULL;
    int bestX = 0;
    int bestY = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch || b->patch->def->type != 0x40)
            continue;
        if (Patch_Ray(origin, dir, b->patch, &t, &x, &y, 0, 0) && bestT > t)
        {
            bestT = t;
            bestX = x;
            bestY = y;
            best = b->patch->def;
        }
    }
    if (!best)
        return;
    Undo_Start("Turn terrain edge");

    Undo_AddBrush(best->symbiot);
    best->ctrl[bestX][bestY].flags_34 ^= 1;
    Patch_Rebuild(best, true);
    g_nUpdateBits = -1;
    Undo_TouchBrush(best->symbiot);
    Undo_End();
}

// Retail 0x00437890: build a 2x3 inverse basis matrix from two vectors and two axes (false when degenerate).
bool TexBasis_Solve(const float *b, const float *a, const float *t, const float *s, float *out)
{
    float det = (a[1] - a[2]) * b[0] + (b[2] - b[1]) * a[0] + a[2] * b[1] - b[2] * a[1];
    if (det > -0.001f && det < 0.001f)
        return false;
    {
        det = 1.0f / det;
        out[0] = ((a[1] - a[2]) * t[0] + (a[2] - a[0]) * t[1] + (a[0] - a[1]) * t[2]) * det;
        out[3] = ((a[0] - a[1]) * s[2] + (a[2] - a[0]) * s[1] + (a[1] - a[2]) * s[0]) * det;
        out[1] = ((b[1] - b[0]) * t[2] + (b[2] - b[1]) * t[0] + (b[0] - b[2]) * t[1]) * det;
        out[4] = ((b[2] - b[1]) * s[0] + (b[1] - b[0]) * s[2] + (b[0] - b[2]) * s[1]) * det;
        out[2] = ((a[2] * b[1] - b[2] * a[1]) * t[0] + (b[0] * a[1] - a[0] * b[1]) * t[2] + (b[2] * a[0] - b[0] * a[2]) * t[1]) * det;
        out[5] = ((b[0] * a[1] - a[0] * b[1]) * s[2] + (a[2] * b[1] - b[2] * a[1]) * s[0] + (b[2] * a[0] - b[0] * a[2]) * s[1]) * det;
        return true;
    }
}

// Retail 0x004379f0: derive scale, shift and rotation of a terrain patch texture mapping (false if not uniform).
bool Terrain_GetTexdef(patchMesh_t *p, float *out)
{
    plane_t plane;
    int ix[3], iy[3];
    float xv[3], yv[3];
    float pa[3], pb[3], ps[3], pt[3];
    float m[2][3];
    float len[2];

    if (!Patch_AveragePlane(p, &plane))
        return false;
    if (!Patch_CornerTriangles(p, ix, iy))
        return false;
    TextureAxisFromPlane(plane.normal, xv, yv);
    for (int k = 0; k < 3; k++)
    {
        pb[k] = DotProduct(p->ctrl[ix[k]][iy[k]].qv.xyz, xv);
        pa[k] = DotProduct(p->ctrl[ix[k]][iy[k]].qv.xyz, yv);
        pt[k] = p->ctrl[ix[k]][iy[k]].st[g_qeglobals.activeTexdef][0];
        ps[k] = p->ctrl[ix[k]][iy[k]].st[g_qeglobals.activeTexdef][1];
    }
    if (!TexBasis_Solve(pb, pa, pt, ps, m[0]))
        return false;
    if (m[0][0] == 0.0f && m[0][1] == 0.0f)
        return false;
    if (m[1][0] == 0.0f && m[1][1] == 0.0f)
        return false;
    const int *image = (const int *)p->radMat[g_qeglobals.activeMaterial];
    for (int x = 0; x < p->width; x++)
    {
        for (int y = 0; y < p->height; y++)
        {
            float v1 = DotProduct(p->ctrl[x][y].qv.xyz, xv);
            float v2 = DotProduct(p->ctrl[x][y].qv.xyz, yv);
            float ds = abs(v1 * m[0][0] + v2 * m[0][1] + m[0][2] - p->ctrl[x][y].st[g_qeglobals.activeTexdef][0]);
            float dt = abs(v1 * m[1][0] + v2 * m[1][1] + m[1][2] - p->ctrl[x][y].st[g_qeglobals.activeTexdef][1]);
            if ((float)image[5] * ds > 0.001f)
                return false;
            if ((float)image[6] * dt > 0.001f)
                return false;
        }
    }
    for (int i = 0; i < 2; i++)
    {
        out[3 + i] = m[i][2];
        len[i] = sqrt(m[i][0] * m[i][0] + m[i][1] * m[i][1]);
        if (len[i] == 0.0f)
            return false;
        m[i][0] /= len[i];
        m[i][1] /= len[i];
        out[1 + i] = 1.0f / len[i];
    }
    out[5] = atan2(m[1][0], m[1][1]) * 57.295776f;
    float rounded = floor(out[5] + 0.5f);
    if (abs(rounded - out[5]) < 0.001f)
        out[5] = rounded;
    return false;
}

// Retail 0x00437e50: insert a row or column in a terrain patch between two adjacent selected points.
void Patch_InsertRemoveFromVertPair()
{
    PatchPair pair;
    bool bUpdate = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 7449
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (!(p->type & 0x40))
            continue;
        if (!Patch_FindVertPair(p, &pair))
            continue;
        if (pair.x[0] == pair.x[1])
        {
            if (pair.y[0] == pair.y[1] + 1)
                Terrain_InsertRow(p, pair.y[0]);
            else if (pair.y[1] == pair.y[0] + 1)
                Terrain_InsertRow(p, pair.y[1]);
            else
                Sys_Printf("vertices must be adjacent to insert a row or column\n");
        }
        else
        {
#line 7467
            assert( pair.y[0] == pair.y[1] );
            if (pair.x[0] == pair.x[1] + 1)
                Terrain_InsertColumn(p, pair.x[0]);
            else if (pair.x[1] == pair.x[0] + 1)
                Terrain_InsertColumn(p, pair.x[1]);
            else
                Sys_Printf("vertices must be adjacent to insert a row or column\n");
        }
        bUpdate = true;
        if (p->cache_3824)
            free(p->cache_3824);
        p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
        p->version++;
    }
    if (!bUpdate)
        return;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
    g_nUpdateBits = -1;
}

// 0x00438020 (241 B): add a control row or column next to the selected terrain vertices
void ExtrudeTerrainRow()
{
    bool bChanged = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 7505
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (!(p->type & 0x40))
            continue;
        int x, y;
        if (!Patch_FindSelectedRowCol(p, &x, &y))
            continue;
        if (x >= 0)
            Terrain_ExtrudeColumn(p, x);
        else
            Terrain_ExtrudeRow(p, y);
        bChanged = true;
        Patch_Rebuild(p, bChanged);
    }
    if (bChanged)
    {
        if (g_PatchDialog.GetSafeHwnd())
            g_PatchDialog.GetPatchInfo();
        g_nUpdateBits = -1;
    }
}



// Retail 0x00438120: delete the selection; patch rows/columns first, else the brush with its entity links.
static inline bool SelectByTargetname(const char *name)
{
    for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    {
        if (KeyValueEquals(b->owner->def, "targetname", name))
        {
            Select_Brush(b, 1, 1, 0);
            return true;
        }
    }
    return false;
}

void RemoveTerrainRowCol()
{
    int x, y;
    bool bRemoved = false;

    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch && selected_brushes.next->next == &selected_brushes && HasKey(b->owner->def, "targetname", 0))
        {
            entity_t *e = b->owner->def;
            const char *name = ValueForKey(e->epairs, "targetname");
            const char *newTarget;
            brush_t *n;

            if (HasKey(e, "target", 0))
            {
                newTarget = ValueForKey(e->epairs, "target");
                for (n = active_brushes.next; n != &active_brushes; n = n->next)
                {
                    entity_t *o = n->owner->def;
                    if (KeyValueEquals(o, "target", name))
                        SetKeyValue(o, "target", newTarget);
                }
            }
            else
            {
                for (n = active_brushes.next; n != &active_brushes; n = n->next)
                {
                    entity_t *o = n->owner->def;
                    if (KeyValueEquals(o, "target", name))
                    {
                        DeleteKey(o, "target");


                    }
                }
                newTarget = NULL;
            }

            Undo_Start("delete");

            Undo_AddBrushList((brush_t *)&selected_brushes);
            for (n = selected_brushes.next; n != &selected_brushes; n = n->next)
                Undo_AddEntity(n->owner->def);
            Select_Delete();
            Undo_TouchBrushList((brush_t *)&selected_brushes);
            Undo_End();
            if (g_PatchDialog.GetSafeHwnd())
                g_PatchDialog.GetPatchInfo();

            if (newTarget)
            {
                bool bFound;
                do
                {
                    bFound = false;
                    for (n = active_brushes.next; n != &active_brushes; n = n->next)
                    {
                        if (KeyValueEquals(n->owner->def, "targetname", newTarget))
                        {
                            Select_Brush(n, 1, 1, 0);
                            bFound = true;
                            break;
                        }
                    }
                } while (bFound);
            }
            g_nUpdateBits = -1;
            return;
        }
#line 7604
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if ((p->type & 0x40) && Patch_FindSelectedRowCol(p, &x, &y))
        {
            if (x >= 0)
                Terrain_RemoveColumn(p, x);
            else
                Terrain_RemoveRow(p, y);
            bRemoved = true;
            Patch_Rebuild(p, bRemoved);
        }
    }
    if (bRemoved)
    {
        if (g_PatchDialog.GetSafeHwnd())
            g_PatchDialog.GetPatchInfo();
        g_nUpdateBits = -1;
    }
}

// Retail 0x00438430: start index and step of a walk over the control grid (regs: eax, edx, ecx, edi).
void Patch_EdgeWalk(const patchMesh_t *p, int edge, int side, int reverse, int *col, int *colStep, int *row, int *rowStep)
{
    if (edge == 0)
    {
        if (reverse == 0)
        {
            *col = 0;
            *colStep = 1;
        }
        else
        {
            *col = p->width - 1;
            *colStep = -1;
        }
        if (side == 0)
            *row = 0;
        else
            *row = p->height - 1;
        *rowStep = 0;
    }
    else
    {
        if (side == 0)
            *col = 0;
        else
            *col = p->width - 1;
        *colStep = 0;
        if (reverse == 0)
        {
            *row = 0;
            *rowStep = 1;
        }
        else
        {
            *row = p->height - 1;
            *rowStep = -1;
        }
    }
}

// 0x004392a0 (275 B), def in esi
void Patch_OrientForWeld(patchMesh_t *p, bool *transposed, bool *inverted, int a, int b, int c)
{
    *transposed = false;
    *inverted = false;
    if (a != 1)
    {
        *transposed = true;
        Patch_TransposeMesh(p);
    }
    if (b != 1)
    {
        *inverted = !*inverted;
        patchInvert(p);
    }
    if (c)
    {
        *inverted = !*inverted;
        patchInvertRows(p);
    }
}

// Retail 0x00438510: stitch brush pb0's patch onto the end of pb1's patch, then free pb0.
void Patch_Stitch(brush_t *pb1, brush_t *pb0, int size, const int *a3, const int *a4, const int *a5)
{
#line 7721
    assert( pb0->patch->def == pb0->def->patch );
#line 7722
    assert( pb1->patch->def == pb1->def->patch );
    patchMesh_t *pm0 = pb0->patch->def;
    patchMesh_t *pm1 = pb1->patch->def;
    int swapped = a5[0];
    int inv0 = 1 - a4[0];
    if (a3[0] != 1)
        Patch_TransposeMesh(pm0);
    if (inv0 != 1)
        patchInvert(pm0);
    if (swapped != 0)
        patchInvertRows(pm0);
    int swapped1 = a5[1];
    int inv1 = a4[1];
    bool bToggled = false;
    bool bFlipped = false;
    if (a3[1] != 1)
    {
        bToggled = true;
        Patch_TransposeMesh(pm1);
    }
    if (inv1 != 1)
    {
        bFlipped = true;
        patchInvert(pm1);
    }
    if (swapped1 != 0)
    {
        bFlipped = !bFlipped;
        patchInvertRows(pm1);
    }
#line 7729
    assert( pm0->height == pm1->height );
    for (int j = 0; j < pm0->height; j++)
    {
#line 7731
        assert( Vec3CompareEpsilon(pm1->ctrl[pm1->width - 1][j].qv.xyz, pm0->ctrl[0][j].qv.xyz) );
    }
    for (int j = 0; j < pm0->height; j++)
    {
        pm1->ctrl[pm1->width - 1][j].flags_34 &= ~1;
        pm1->ctrl[pm1->width - 1][j].flags_34 |= pm0->ctrl[0][j].flags_34 & 1;
        for (int i = 1; i < pm0->width; i++)
            memcpy(&pm1->ctrl[pm1->width - 1 + i][j], &pm0->ctrl[i][j], sizeof(PatchControl));
    }
    pm1->width += pm0->width - 1;
    if (bToggled)
        Patch_TransposeMesh(pm1);
    if (bFlipped)
    {
        patchInvertRows(pm1);
        if (pm1->cache_3824)
            free(pm1->cache_3824);
        pm1->cache_3824 = Patch_GenericMesh2(pm1, g_qeglobals.activeTexdef, NULL, NULL);
        pm1->version++;
    }
    Patch_Rebuild(pm1, true);
    entityInst_t *owner = pb0->owner;
    if (owner == world_entity || owner->brushes.ownerNext != pb0 || owner->brushes.ownerPrev != pb0)
    {
        Brush_Free(pb0);
        return;
    }
    Undo_AddEntity(owner->def);
    Entity_Free((entityInst_t *)pb0->owner);
}

// Retail 0x004388b0: weld two selected patches that share one edge. Returns true when welded.
bool Patch_Weld(brush_t *pb0, brush_t *pb1)
{
#line 7767
    assert( pb0 );
#line 7768
    assert( pb1 );
#line 7769
    assert( pb0 != pb1 );
#line 7797
    assert( pb0->patch->def == pb0->def->patch );
#line 7798
    assert( pb1->patch->def == pb1->def->patch );
    int side[2], edge[2];
    patchMesh_t *pm[2];
    int startRow[2], startCol[2], colStep[2], rowStep[2], reverse[2], row[2], col[2];
    int matchReverse[2], matchSide[2], matchEdge[2];
    int size, matchSize, i;
    bool found;

    pm[0] = pb0->patch->def;
    pm[1] = pb1->patch->def;
    found = false;
    matchSize = 0;
    reverse[0] = 0;
    for (edge[0] = 0; edge[0] < 2; edge[0]++)
    {
        size = edge[0] ? pm[0]->height : pm[0]->width;
        for (edge[1] = 0; edge[1] < 2; edge[1]++)
        {
            if (size != (edge[1] ? pm[1]->height : pm[1]->width))
                continue;
            for (side[0] = 0; side[0] < 2; side[0]++)
            {
                Patch_EdgeWalk(pm[0], edge[0], side[0], reverse[0], &startCol[0], &colStep[0], &startRow[0], &rowStep[0]);
                for (side[1] = 0; side[1] < 2; side[1]++)
                {
                    for (reverse[1] = 0; reverse[1] < 2; reverse[1]++)
                    {
                        Patch_EdgeWalk(pm[1], edge[1], side[1], reverse[1], &startCol[1], &colStep[1], &startRow[1], &rowStep[1]);
                        i = 0;
                        col[0] = startCol[0];
                        row[0] = startRow[0];
                        col[1] = startCol[1];
                        row[1] = startRow[1];
                        for (; i < size; i++, col[0] += colStep[0], col[1] += colStep[1], row[0] += rowStep[0], row[1] += rowStep[1])
                        {
                            if (!Vec3CompareEpsilon(pm[0]->ctrl[col[0]][row[0]].qv.xyz, pm[1]->ctrl[col[1]][row[1]].qv.xyz))
                                goto nextEdge;
                        }
                        if (found)
                        {
                            Sys_Printf("Cannot weld patches; more than one edge matches\n");
                            return false;
                        }
                        {
                            int newSize = pm[0]->width + pm[0]->height + pm[1]->width + pm[1]->height - size * 2 - 1;
                            if (newSize > 16)
                            {
                                Sys_Printf("Cannot weld patches; new edge size of %i is bigger than %i\n", newSize, 16);
                                return false;
                            }
                        }
                        found = true;
                        matchSize = size;
                        matchEdge[0] = edge[0];
                        matchEdge[1] = edge[1];
                        matchSide[0] = side[0];
                        matchSide[1] = side[1];
                        matchReverse[0] = reverse[0];
                        matchReverse[1] = reverse[1];
nextEdge:;
                    }
                }
            }
        }
    }
    if (!found)
        return false;
    Patch_Stitch(pb1, pb0, matchSize, matchEdge, matchSide, matchReverse);
    return true;
}

// Retail 0x00438ca0: weld the selected patches that share an entity, as one undo step.
bool Patch_WeldSelected()
{
    entityInst_t *prev = NULL;
    bool bWorld = false;
    bool bOther = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            return false;
        entityInst_t *owner = b->owner;
        if (PMESH_IsWeldContainer(ValueForKey(owner->def->epairs, "classname")))
        {
            if (bOther)
                return false;
            bWorld = true;
        }
        else
        {
            if (bWorld)
                return false;
            if (prev && prev != owner)
                return false;
            bOther = true;
        }
        prev = owner;
    }
    Undo_Start("weld meshes");

    Undo_AddBrushList((brush_t *)&selected_brushes);
restart:
    for (brush_t *a = selected_brushes.next; a != &selected_brushes; a = a->next)
    {
        for (brush_t *b = a->next; b != &selected_brushes; b = b->next)
        {
            if (!((b->def->patch->type ^ a->def->patch->type) & 0x40) && Patch_Weld(b, a))
                goto restart;
        }
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
    g_nUpdateBits = -1;
    return true;
}

// Retail 0x00438de0: copy the part of a patch past a row or column into a new patch brush and trim the original.
void Patch_SplitOff(patchMesh_t *p, int col, int row, entityInst_t *owner)
{
#line 7942
    assert( col == 0 || row == 0 );
    patchMesh_t *np = MakeNewPatch();
    np->radMat[0] = p->radMat[0];
    np->radMat[1] = p->radMat[1];
    np->width = p->width - col;
    np->height = p->height - row;
    np->contents = p->contents;
    np->type = p->type;
    np->subDivType = p->subDivType;
    np->value_3834 = p->value_3834;
    np->flag_382f = p->flag_382f;
    for (int i = col; i < p->width; i++)
        for (int j = row; j < p->height; j++)
            memcpy(&np->ctrl[i - col][j - row], &p->ctrl[i][j], sizeof(PatchControl));
    brushdef_t *pNewBrush = AddBrushForPatch(np, owner->def);
    Patch_Rebuild(np, true);
    patchMesh_t *pm = p;
#line 7961
    assert( pNewBrush->owner == pm->symbiot->owner );
#line 7962
    assert( pNewBrush->owner == owner->def );
    Brush_AddToList(Brush_AddInstance((brushdef_t *)pNewBrush, owner), &selected_brushes);
    if (col)
        p->width = col + 1;
    else
        p->height = row + 1;
    Patch_Rebuild(p, true);
}

// Retail 0x00438ff0: split each selected patch at the selected control row or column.
void SplitPatch()
{
    int x, y;
    volatile bool bSplit;

    Undo_Start("split patches");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    bSplit = false;
    while (1)
    {
        for (brush_t *pb = selected_brushes.next;; pb = pb->next)
        {
            if (pb == &selected_brushes)
            {
                Undo_TouchBrushList((brush_t *)&selected_brushes);
                Undo_End();
                if (bSplit)
                {
                    if (g_PatchDialog.GetSafeHwnd())
                        g_PatchDialog.GetPatchInfo();
                    g_nUpdateBits = -1;
                }
                return;
            }
            if (!pb->patch)
                continue;
#line 7995
            assert(pb->patch->def == pb->def->patch);
            patchMesh_t *p = pb->patch->def;
            if (!Patch_FindSelectedRowCol(p, &x, &y))
                continue;
            if (x >= 0)
            {
            if (x == 0 || x == p->width - 1)
                continue;
            if (!(p->type & 0x40) && (x & 1))
            {
                Sys_Printf("can only split curves on odd rows and columns");
                continue;
            }
            Patch_SplitOff(p, x, 0, pb->owner);
            bSplit = true;
            break;
            }
            else
            {
            if (y == 0 || y == p->height - 1)
                continue;
            if (!(p->type & 0x40) && (y & 1))
            {
                Sys_Printf("can only split curves on odd rows and columns");
                continue;
            }
            Patch_SplitOff(p, 0, y, pb->owner);
            bSplit = true;
            break;
            }
        }
    }
}

void Patch_Subdivide(int amount)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
        if (b->patch->def->type & 0x40)
            continue;
#line 8062
        assert( b->patch->def == b->def->patch );
        patchMesh_t *p = b->patch->def;
        if (amount < 0 && p->subDivType == 1)
            continue;
        if (amount > 0)
        {
            mesh_t *m = (mesh_t *)p->cache_3824;
            if (m->width <= p->width && m->height <= p->height)
                continue;
        }
        mesh_t *m = (mesh_t *)p->cache_3824;
        int oldCount = m->height * m->width;
        p->subDivType += amount;
        for (;;)
        {
            if (p->subDivType < 1)
            {
                p->subDivType = 1;
                break;
            }
            if (p->cache_3824)
                free(p->cache_3824);
            p->cache_3824 = Patch_GenericMesh2(p, g_qeglobals.activeTexdef, NULL, NULL);
            p->version++;
            m = (mesh_t *)p->cache_3824;
            if (m->height * m->width != oldCount)
                break;
            p->subDivType += amount;
        }
    }
    g_nUpdateBits = -1;
}

patch_t *Patch_AllocInstance(patchMesh_t *def)
{
#line 8097
    assert( def );
    assert(def->symbiot);
    assertMsg((def->symbiot->refCount >= 0), "(def->symbiot->refCount) = %i", def->symbiot->refCount);
    patch_t *p = new patch_t;
    memset(p, 0, sizeof(patch_t));
    p->def = def;
    p->version = def->version - 1;
    return p;
}

// 0x004393c0 (142 B), p in edx
void Patch_SaveTexCoords(patchMesh_t *p)
{
    p->savedRadMat = p->radMat[g_qeglobals.activeMaterial];
    p->saved_382f[0] = p->flag_382f;
    const int *pLayer = &g_qeglobals.activeTexdef;
    for (int j = 0; j < p->height; j++)
    {
        for (int i = 0; i < p->width; i++)
        {
            int *dst = (int *)p->ctrl[i][j].savedSt;
            const int *src = (const int *)p->ctrl[i][j].st[*pLayer];
            dst[0] = src[0];
            dst[1] = src[1];
        }
    }
}

// 0x00439450 (147 B), p in ecx: undo of 0x4393c0
void Patch_RestoreTexCoords(patchMesh_t *p)
{
    p->radMat[g_qeglobals.activeMaterial] = p->savedRadMat;
    p->flag_382f = p->saved_382f[0];
    for (int j = 0; j < p->height; j++)
    {
        for (int i = 0; i < p->width; i++)
        {
            int *dst = (int *)p->ctrl[i][j].st[g_qeglobals.activeTexdef];
            const int *src = (const int *)p->ctrl[i][j].savedSt;
            dst[0] = src[0];
            dst[1] = src[1];
        }
    }
    Patch_Rebuild(p, true);
}































































