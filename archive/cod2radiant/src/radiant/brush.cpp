#include "stdafx.h"
#include "../src/universal/linearmapping.h"
#include "PatchDialog.h"
#include "SurfaceDlg.h"
#include "PrefsDlg.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <float.h>
#include <math.h>
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../common/texturevecs.h"
#include "refexport.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/q_shared.h"
#define MAX_POINTS_ON_WINDING 64


#define CrossProduct(a,b,c) ((c)[0]=(a)[1]*(b)[2]-(a)[2]*(b)[1],(c)[1]=(a)[2]*(b)[0]-(a)[0]*(b)[2],(c)[2]=(a)[0]*(b)[1]-(a)[1]*(b)[0])


extern int Vec3CompareEpsilon(const vec3_t v1, const vec3_t v2);
struct mesh_t;




#include <malloc.h>
#define brush_assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }

#include "TextureBar.h"
extern brushdef_t *BrushDef_CloneNoWinding(const brushdef_t *b);
extern void BrushDef_Free(brushdef_t *def);
#define MAX_BRUSH_FACES 0x400

struct ContentFlag_t;
class CCamWnd;


#define BRUSH_ENT(b) ((b)->owner->def)







// snaps float values within 4 of a 0x1000 boundary of the low mantissa bits (texture scale cleanup)
static inline float SnapFloatLowBits(float v)
{
    int bits = *(int *)&v;
    int lo = bits & 0xfff;
    if (lo <= 4)
        bits -= lo;
    else if (0x1000 - lo <= 4)
        bits += 0x1000 - lo;
    return *(float *)&bits;
}
#line 37
brush_t *Brush_Alloc()
{
    brush_t *b = new brush_t;
    memset(b, 0, sizeof(brush_t));
    return b;
}

brushdef_t *BrushDef_Alloc()
{
    brushdef_t *def = new brushdef_t;
    memset(def, 0, sizeof(brushdef_t));
    return def;
}

void FaceRender_Free(faceRender_t *f)
{
    if (f->vertHandle) {
        assert(f->matHandle);
        re.R_Ed_FreeVertices(f->matHandle, f->vertCount, f->vertHandle);
        f->matHandle = NULL;
        f->vertCount = 0;
        f->vertHandle = NULL;
    }
}

void Face_FreeWinding(face_t *f)
{
    assert(f);
    if (f->w) {
        delete f->w;
        f->w = NULL;
    }
}

#line 85
void FaceRender_Build(faceRender_t *face, const face_t *def, const orientation_t *orient)
{
    assert(face);
    assert(face->vertHandle == NULL);
    assert(def);
    assert(def->texdef[g_qeglobals.activeMaterial].radMat);
    winding_t *w = def->w;
    if (!w)
        return;
    vec3_t normal;
    float texVecs[2][4];
    OrientationDirToWorld(orient, def->plane.normal, normal);
    Face_GetTextureVecs(def, texVecs);
    radMat_t *radMat = def->texdef[g_qeglobals.activeMaterial].radMat;
#line 99
    assert(radMat);
    assert(radMat->handle);
    assert(w->pointCount <= MAX_POINTS_ON_WINDING);
    unsigned char colors[MAX_POINTS_ON_WINDING][4];
    vec3_t normals[MAX_POINTS_ON_WINDING];
    vec2_t st[MAX_POINTS_ON_WINDING];
    vec3_t xyz[MAX_POINTS_ON_WINDING];
    vec3_t binormal[MAX_POINTS_ON_WINDING];
    vec3_t tangent[MAX_POINTS_ON_WINDING];
    for (int i = 0; i < w->pointCount; ++i)
    {
        OrientationPosToWorld(orient, w->points[i], xyz[i]);
        VectorCopy(normal, normals[i]);
        st[i][0] = DotProduct(w->points[i], texVecs[0]) + texVecs[0][3];
        st[i][1] = DotProduct(w->points[i], texVecs[1]) + texVecs[1][3];
        Byte4Copy(def->color, colors[i]);
    }
    face->matHandle = radMat->handle;
    face->vertCount = w->pointCount;
    face->vertHandle = re.Editor_AllocVertices((int)face->matHandle, face->vertCount, xyz[0], tangent[0], binormal[0], normals[0], st[0], (unsigned int *)colors);
}

#line 125
bool Face_WriteMaya(const faceRender_t *face, const face_t *def, const orientation_t *orient, FILE *file, bool writeUV, float scale, bool b3)
{
    assert(face);
    assert(def);
    assert(def->texdef[g_qeglobals.activeMaterial].radMat);
    winding_t *w = def->w;
    if (!w)
        return false;
    vec3_t normal;
    float texVecs[2][4];
    OrientationDirToWorld(orient, def->plane.normal, normal);
    Face_GetTextureVecs(def, texVecs);
    radMat_t *radMat = def->texdef[g_qeglobals.activeMaterial].radMat;
    assert(radMat);
    assert(w->pointCount <= MAX_POINTS_ON_WINDING);
    if (g_qeglobals.d_savedinfo.exclude & 0x2000)
    {
        if (strstr(radMat->name, "caulk") || strstr(radMat->name, "nodraw_decal"))
            return false;
    }
    unsigned char colors[MAX_POINTS_ON_WINDING][4];
    vec3_t normals[MAX_POINTS_ON_WINDING];
    vec2_t st[MAX_POINTS_ON_WINDING];
    vec3_t xyz[MAX_POINTS_ON_WINDING];
    fprintf(file, "\t\t$strPolyInfo = `polyCreateFacet -ch off -tx 1 -s 1");
    for (int i = w->pointCount - 1; i >= 0; --i)
    {
        OrientationPosToWorld(orient, w->points[i], xyz[i]);
        normals[i][0] = normal[0];
        normals[i][1] = normal[1];
        normals[i][2] = normal[2];
        st[i][0] = texVecs[0][0] * w->points[i][0] + texVecs[0][1] * w->points[i][1] + texVecs[0][2] * w->points[i][2] + texVecs[0][3];
        *(unsigned int *)colors[i] = *(unsigned int *)def->color;
        st[i][1] = texVecs[1][0] * w->points[i][0] + texVecs[1][1] * w->points[i][1] + texVecs[1][2] * w->points[i][2] + texVecs[1][3];
        fprintf(file, " -p %f %f %f", w->points[i][0] * scale, w->points[i][1] * scale, w->points[i][2] * scale);
    }
    fprintf(file, "`;\r\n");
    if (writeUV)
    {
        for (int i = w->pointCount - 1; i >= 0; --i)
            fprintf(file, "\t\tpolyEditUV -r false -u %f -v %f ($strPolyInfo[0]).map[%d];\r\n", st[i][0], st[i][1], i);
    }
    return true;
}




void Face_SetWinding(face_t *f, const winding_t *w)
{
    if (w)
        f->w = Winding_Clone(w);
    else
        f->w = NULL;
}

#line 185
face_t *Face_AllocArray(int count)
{
    assert(count > 0);
    face_t *f = new face_t[count];
    memset(f, 0, count * sizeof(face_t));
    return f;
}

// pad
// pad
// pad
// pad
// pad
void Face_FreeArray(face_t *f, int count)
{
    assert(f);
    assert(count >= 0);
    for (int i = 0; i < count; ++i)
        Face_FreeWinding(&f[i]);
    delete[] f;
}

// pad
// pad
// pad
faceRender_t *FaceRender_AllocArray(int count)
{
    assert(count > 0);
    faceRender_t *f = new faceRender_t[count];
    memset(f, 0, count * sizeof(faceRender_t));
    return f;
}

// pad
// pad
// pad
// pad
// pad
void FaceRender_FreeArray(brush_t *b, faceRender_t *f, int count)
{
    assert(b);
    assert(f);
    assert(count >= 0);
    for (int i = 0; i < count; ++i)
    {
        if (f[i].vertHandle)
        {
            assert(b->faces);
            re.R_Ed_FreeVertices(f[i].matHandle, f[i].vertCount, f[i].vertHandle);
        }
    }
    delete[] f;
}

void Face_CopyAttributes(const face_t *src, face_t *dst)
{
    memcpy(dst->texdef, src->texdef, sizeof(dst->texdef));
    memcpy(&dst->lmTexdef, &src->lmTexdef, sizeof(dst->lmTexdef));
    Byte4Copy(src->color, dst->color);
    dst->contents = src->contents;
    dst->toolFlags = src->toolFlags;
    memcpy(dst->planepts, src->planepts, sizeof(dst->planepts));
}

void Face_FullClone(const face_t *src, face_t *dst)
{
    memcpy(dst->texdef, src->texdef, sizeof(dst->texdef));
    memcpy(&dst->lmTexdef, &src->lmTexdef, sizeof(dst->lmTexdef));
    Byte4Copy(src->color, dst->color);
    dst->contents = src->contents;
    dst->toolFlags = src->toolFlags;
    memcpy(dst->planepts, src->planepts, sizeof(dst->planepts));
    memcpy(&dst->plane, &src->plane, 0x20);
    if (src->w)
        dst->w = Winding_Clone(src->w);
    else
        dst->w = NULL;
}

#line 269
void Face_GetTextureVecs(const face_t *f, float texVecs[2][4])
{
    const texdef_t *td = &f->texdef[g_qeglobals.activeMaterial];
    assert(td->radMat);
    BuildTextureVecs(f->plane.normal, td->scale, td->shift, td->rotate, td->crossterm, texVecs);
}

void Face_MakePlane(face_t *f)
{
    vec3_t d1, d2;
    VectorSubtract(f->planepts[0], f->planepts[1], d1);
    VectorSubtract(f->planepts[2], f->planepts[1], d2);
    Vec3Cross(d1, d2, f->plane.normal);
    if (Vec3CompareEpsilon(f->plane.normal, vec3_origin))
        printf("WARNING: brush plane with no normal\n");
    Vec3Normalize(f->plane.normal);
    f->plane.dist = DotProduct(f->planepts[1], f->plane.normal);
}

void Face_TexLock_Save(const face_t *f, float st[2][3][2])
{
    for (int i = 0; i < 2; i++)
    {
        float texVecs[2][4];
        const texdef_t *td = &f->texdef[i];
        BuildTextureVecs(f->plane.normal, td->scale, td->shift, td->rotate, td->crossterm, texVecs);
        for (int j = 0; j < 3; j++)
        {
            st[i][j][0] = DotProduct(f->planepts[j], texVecs[0]) + texVecs[0][3];
            st[i][j][1] = DotProduct(f->planepts[j], texVecs[1]) + texVecs[1][3];
        }
    }
}

void Face_LockTexture(face_t *f, float st[2][3][2], const bool *lock)
{
    linmap_t solver;

    Face_MakePlane(f);
    if (!LinearMapping_Setup(f->planepts[0], f->planepts[1], f->planepts[2], f->plane.normal, &solver))
        return;
    for (int i = 0; i < 2; i++)
    {
        if (!lock[i])
            continue;
        vec4_t texMat[2];
        LinearMapping_Solve(&solver, texMat[0], st[i][0][0], st[i][1][0], st[i][2][0]);
        LinearMapping_Solve(&solver, texMat[1], st[i][0][1], st[i][1][1], st[i][2][1]);
        texdef_t *td = &f->texdef[i];
        TexMatToTexdef(texMat, f->plane.normal, (float)f->plane.dist, td->scale, td->shift, &td->rotate, &td->crossterm);
    }
}


#line 320
void FacePlane_ToVec4(const plane_t *p, float out[4])
{
    out[0] = p->normal[0];
    out[1] = p->normal[1];
    out[2] = p->normal[2];
    out[3] = (float)p->dist;
}

typedef int (*BrushVertexCallback)(brushdef_t *b, const int *indices, const vec3_t xyz, int acc, void *a5, void *a6);

int Brush_ForEachVertex(brushdef_t *b, BrushVertexCallback cb, void *a5, void *a6)
{
    int faceIndex[3];
    vec3_t xyz;
    float planeVecs[3][4];
    const float *planes[3] = { planeVecs[0], planeVecs[1], planeVecs[2] };
    // pad
    // pad
    // pad
    int acc = 0;
    for (faceIndex[0] = 0; faceIndex[0] < b->faceCount - 2; ++faceIndex[0])
    {
        FacePlane_ToVec4(&b->faces[faceIndex[0]].plane, planeVecs[0]);
        for (faceIndex[1] = faceIndex[0] + 1; faceIndex[1] < b->faceCount - 1; ++faceIndex[1])
        {
            FacePlane_ToVec4(&b->faces[faceIndex[1]].plane, planeVecs[1]);
            for (faceIndex[2] = faceIndex[1] + 1; faceIndex[2] < b->faceCount; ++faceIndex[2])
            {
                FacePlane_ToVec4(&b->faces[faceIndex[2]].plane, planeVecs[2]);
                if (IntersectPlanes(planes, xyz))
                {
                    SnapPointToIntersectingPlanes(planes, xyz, 0.25f, 0.01f);
                    acc = cb(b, faceIndex, xyz, acc, a5, a6);
                }
            }
        }
    }
    return acc;
}

void Brush_MakeFacePlanes(brushdef_t *b)
{
    for (int i = 0; i < b->faceCount; ++i)
        Face_MakePlane(&b->faces[i]);
}


int PointInList(const vec3_t *pts, int count, const vec3_t p)
{
    for (int i = 0; i < count; i++)
    {
        if (VectorCompareEps(pts[i], p, 0.01f))
            return 1;
    }
    return 0;
}


int Brush_GatherFacePoints(vec3_t *xyz, const brushVertex_t *verts, int count, int faceIndex, int xyzLimit)
{
    int xyzCount = 0;
    for (int i = 0; i < count; ++i)
    {
        if (faceIndex == verts[i].faceIndex[0] || faceIndex == verts[i].faceIndex[1] || faceIndex == verts[i].faceIndex[2])
        {
            if (PointInList(xyz, xyzCount, verts[i].xyz))
                continue;
            if (xyzCount == xyzLimit)
                Error("Winding point limit (%i) exceeded on brush face", xyzLimit);
            VectorCopy(verts[i].xyz, xyz[xyzCount]);
            ++xyzCount;
        }
    }
    return xyzCount;
}


#line 410
void Winding_BestAxes(const vec3_t normal, int *axis0, int *axis1)
{
    int best = 0;
    if (fabs(normal[0]) < fabs(normal[1]))
        best = 1;
    if (fabs(normal[best]) < fabs(normal[2]))
        best = 2;
    *axis0 = (~best) & 1;
    *axis1 = (~best) & 2;
}

float Winding_TriangleArea2D(const vec3_t a, const vec3_t b, const vec3_t c, int i, int j)
{
    return (c[j] - b[j]) * a[i] + (b[j] - a[j]) * c[i] + (a[j] - c[j]) * b[i];
}

// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
// pad
void Winding_InsertEdgePoint(winding_t *w, const vec3_t point, int i, int j, int index0, int index1)
{
    assert(w->points[index0][i] != w->points[index1][i] || w->points[index0][j] != w->points[index1][j]);
    float di = w->points[index1][i] - w->points[index0][i];
    float dj = w->points[index1][j] - w->points[index0][j];
    int axis;
    float delta;
    if (fabs(di) >= fabs(dj))
    {
        axis = i;
        delta = di;
    }
    else
    {
        axis = j;
        delta = dj;
    }
    if (delta > 0.0f)
    {
        assert(w->points[index0][axis] < w->points[index1][axis]);
        if (point[axis] < w->points[index0][axis])
            VectorCopy(point, w->points[index0]);
        else if (point[axis] > w->points[index1][axis])
            VectorCopy(point, w->points[index1]);
    }
    else
    {
        assert(w->points[index0][axis] > w->points[index1][axis]);
        if (point[axis] > w->points[index0][axis])
            VectorCopy(point, w->points[index0]);
        else if (point[axis] < w->points[index1][axis])
            VectorCopy(point, w->points[index1]);
    }
}

// pad
// pad
// pad
// pad
// pad
// pad
void Winding_AddPointOrdered(winding_t *w, const vec3_t point, int i, int j)
{
    int bestIndex = -1;
    float bestArea = FLT_MAX;
    int prev = w->pointCount - 1;
    for (int k = 0; k < w->pointCount; ++k)
    {
        float area = Winding_TriangleArea2D(w->points[prev], point, w->points[k], i, j);
        if (bestArea > area)
        {
            bestArea = area;
            bestIndex = k;
        }
        prev = k;
    }
    assert(bestIndex >= 0);
    if (bestArea >= -0.001f)
    {
        if (bestArea <= 0.001f)
            Winding_InsertEdgePoint(w, point, i, j, (w->pointCount + bestIndex - 1) % w->pointCount, bestIndex);
        return;
    }
    memmove(&w->points[bestIndex + 1], &w->points[bestIndex], (w->pointCount - bestIndex) * sizeof(vec3_t));
    VectorCopy(point, w->points[bestIndex]);
    w->pointCount++;
}

float Winding_LargestTriangle(const winding_t *w, const float *normal, int *i0, int *i1, int *i2)
{
    vec3_t vb, va, vc;
    *i0 = 0;
    *i1 = 1;
    *i2 = 2;
    float areaBest = 0.0f;
    for (int k = 2; k < w->pointCount; ++k)
    {
        for (int j = 1; j < k; ++j)
        {
            VectorSubtract(w->points[k], w->points[j], vb);
            for (int i = 0; i < j; ++i)
            {
                VectorSubtract(w->points[i], w->points[j], va);
                Vec3Cross(va, vb, vc);
                float area = (float)fabs(DotProduct(vc, normal));
                if (area > areaBest)
                {
                    areaBest = area;
                    *i0 = i;
                    *i1 = j;
                    *i2 = k;
                }
            }
        }
    }
    return areaBest;
}



winding_t *Brush_WindingFromVertices(int faceIndex, const brushVertex_t *verts, int count, const brushdef_t *b)
{
    vec3_t pts[MAX_POINTS_ON_WINDING];
    vec4_t plane;
    int axis0, axis1;
    int i0, i1, i2;

    int n = Brush_GatherFacePoints(pts, verts, count, faceIndex, MAX_POINTS_ON_WINDING);
    if (n < 3)
        return NULL;
    Winding_BestAxes(b->faces[faceIndex].plane.normal, &axis0, &axis1);
    winding_t *w = Winding_Alloc(n);
    VectorCopy(pts[0], w->points[0]);
    VectorCopy(pts[1], w->points[1]);
    w->pointCount = 2;
    for (int i = 2; i < n; ++i)
        Winding_AddPointOrdered(w, pts[i], axis0, axis1);
    if (Winding_LargestTriangle(w, b->faces[faceIndex].plane.normal, &i0, &i1, &i2) < 0.001f)
    {
        delete w;
        return NULL;
    }
    PlaneFromPoints(plane, w->points[i0], w->points[i1], w->points[i2]);
    if (DotProduct(plane, b->faces[faceIndex].plane.normal) < 0.0f)
    {
        winding_t *r = Winding_Reverse(w);
        delete w;
        w = r;
    }
    return w;
}


winding_t *Brush_MakeFaceWinding(const brushdef_t *b, const face_t *face)
{
    winding_t *w = Winding_BaseForPlane(&face->plane);
    bool pastSelf = false;
    for (int i = 0; i < b->faceCount && w; ++i)
    {
        const face_t *clip = &b->faces[i];
        if (clip == face)
        {
            pastSelf = true;
            continue;
        }
        if (DotProduct(face->plane.normal, clip->plane.normal) > 0.999f && fabs(face->plane.dist - clip->plane.dist) < 0.01f)
        {
            if (pastSelf)
            {
                delete w;
                return NULL;
            }
            continue;
        }
        plane_t back;
        VectorNegate(clip->plane.normal, back.normal);
        back.dist = -clip->plane.dist;
        winding_t *next = Winding_ClipSide(w, &back, 0);
        w = next;
        if (!w)
            return NULL;
    }
    if (w->pointCount < 3)
    {
        delete w;
        w = NULL;
        printf("unused plane\n");
    }
    return w;
}


void Brush_SnapPlanepts(brushdef_t *b)
{
    if (g_PrefsDlg.m_bNoClamp != 0)
        return;
    for (int i = 0; i < b->faceCount; ++i)
    {
        face_t *f = &b->faces[i];
        for (int j = 0; j < 3; ++j)
            for (int k = 0; k < 3; ++k)
                f->planepts[j][k] = (float)floor(f->planepts[j][k] + 0.5f);
    }
}

void BrushDef_Build(brushdef_t *b, bool snap, bool markMap)
{
    Brush_BuildWindings(b, snap);
    if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 2)
        SetupVertexSelection();
    if (markMap)
        Sys_MarkMapModified();
    b->version++;
}

#line 701
face_t *Face_Alloc(brushdef_t *b, const face_t *f)
{
    assert(b);
    assert(f);
    // pad
    face_t *faceList = Face_AllocArray(b->faceCount + 1);
    brush_assert1(faceList);
    memcpy(faceList, b->faces, b->faceCount * sizeof(face_t));
    faceList[b->faceCount] = *f;
    Face_SetWinding(&faceList[b->faceCount], f->w);
    for (int i = 0; i < b->faceCount; ++i)
        b->faces[i].w = NULL;
    if (b->faces)
        Face_FreeArray(b->faces, b->faceCount);
    b->faceCount++;
    b->faces = faceList;
    return &faceList[b->faceCount - 1];
}

#line 724
void Brush_RemoveFace(brushdef_t *b, int faceIndex)
{
    assert(b);
    assert(faceIndex >= 0 && faceIndex < b->faceCount);
    Face_FreeWinding(&b->faces[faceIndex]);
    b->faceCount--;
    for (; faceIndex < b->faceCount; ++faceIndex)
        b->faces[faceIndex] = b->faces[faceIndex + 1];
}
#line 743
void Brush_RemoveEmptyFaces(brushdef_t *b)
{
    for (int i = 0; i < b->faceCount; )
    {
        if (!b->faces[i].w)
            Brush_RemoveFace(b, i);
        else
            ++i;
    }
}


void Brush_SplitBrushByFace(brushdef_t *in, const face_t *f, brushdef_t **front, brushdef_t **back)
{
    brushdef_t *b = Brush_Clone(in);
    face_t *nf = Face_Alloc(b, f);
    re.ColorToBytes(colorWhite, (unsigned int *)nf->color);
    BrushDef_Build(b, true, true);
    Brush_RemoveEmptyFaces(b);
    if (b->faceCount < 4)
    {
        BrushDef_Free(b);
        *back = NULL;
    }
    else
    {
        Entity_LinkBrush(in->owner, b);
        *back = b;
    }
    b = Brush_Clone(in);
    nf = Face_Alloc(b, f);
    vec3_t temp;
    VectorCopy(nf->planepts[0], temp);
    VectorCopy(nf->planepts[1], nf->planepts[0]);
    VectorCopy(temp, nf->planepts[1]);
    re.ColorToBytes(colorWhite, (unsigned int *)nf->color);
    BrushDef_Build(b, true, true);
    Brush_RemoveEmptyFaces(b);
    if (b->faceCount < 4)
    {
        BrushDef_Free(b);
        *front = NULL;
        return;
    }
    Entity_LinkBrush(in->owner, b);
    *front = b;
}



bool Brush_Convex(const brushdef_t *b)
{
    for (int i = 0; i < b->faceCount; i++)
    {
        face_t *face1 = &b->faces[i];
        if (!face1->w)
            continue;
        for (int j = 0; j < b->faceCount; j++)
        {
            if (i == j)
                continue;
            face_t *face2 = &b->faces[j];
            if (!face2->w)
                continue;
            if (Winding_PlanesConcave(face1->w, face2->w, face1->plane.normal, face2->plane.normal, (float)face1->plane.dist, (float)face2->plane.dist))
                return false;
        }
    }
    return true;
}

// pad
#line 861
int Brush_MoveVertex(brushdef_t *b, const vec3_t vertex, const vec3_t delta, vec3_t end, bool bSnap)
{
    face_t *face, *newface;
    winding_t *w, tmpw;
    vec3_t start, mid;
    plane_t plane;
    int movefaces[64];
    int movefacepoints[64];
    int originalFaceIndex[64];
    int i, j, k, faceIndex, numFaces, nummovefaces, result, done;
    float dot, front, back, frac, smallestfrac;

    result = true;
    tmpw.pointCount = 3;
    VectorCopy(vertex, start);
    VectorAdd(vertex, delta, end);
    if (bSnap)
    {
        for (i = 0; i < 3; i++)
            end[i] = floor(end[i] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
    }
    if (Point_Equal(start, end, 0.3f))
        return false;
    for (faceIndex = 0; faceIndex < b->faceCount; faceIndex++)
    {
        w = b->faces[faceIndex].w;
        originalFaceIndex[faceIndex] = faceIndex;
        if (!w)
            continue;
        for (i = 0; i < w->pointCount; i++)
        {
            if (Point_Equal(w->points[i], end, 0.3f))
            {
                VectorCopy(vertex, end);
                return false;
            }
        }
    }
    do
    {
        nummovefaces = 0;
        numFaces = b->faceCount;
        for (faceIndex = 0; faceIndex < numFaces; faceIndex++)
        {
            face = &b->faces[faceIndex];
            w = face->w;
            if (!w)
                continue;
            // pad
            // pad
            // pad
            for (i = 0; i < w->pointCount; i++)
            {
                if (Point_Equal(w->points[i], start, 0.2f))
                {
                    if (face->w->pointCount <= 3)
                    {
                        movefacepoints[nummovefaces] = i;
                        movefaces[nummovefaces++] = faceIndex;
                        break;
                    }
                    dot = DotProduct(end, face->plane.normal) - face->plane.dist;
                    if (dot > 0.1)
                    {
                        for (k = i; k < i + w->pointCount - 3; k++)
                        {
                            VectorCopy(w->points[i], tmpw.points[0]);
                            VectorCopy(w->points[(k + 1) % w->pointCount], tmpw.points[1]);
                            VectorCopy(w->points[(k + 2) % w->pointCount], tmpw.points[2]);
                            newface = Face_Alloc(b, face);
                            face = &b->faces[faceIndex];
                            brush_assert1(newface == &b->faces[b->faceCount - 1]);
                            originalFaceIndex[b->faceCount - 1] = originalFaceIndex[faceIndex];
                            Face_FreeWinding(newface);
                            newface->w = Winding_Clone(&tmpw);
                            // pad
                            // pad
                            brush_assert1(newface == &b->faces[b->faceCount - 1]);
                            movefacepoints[nummovefaces] = 0;
                            movefaces[nummovefaces++] = b->faceCount - 1;
                            brush_assert1(Point_Equal( start, b->faces[movefaces[nummovefaces - 1]].w->points[movefacepoints[nummovefaces - 1]], 0.2f ));
                        }
                        VectorCopy(w->points[(w->pointCount + i - 2) % w->pointCount], tmpw.points[0]);
                        VectorCopy(w->points[(w->pointCount + i - 1) % w->pointCount], tmpw.points[1]);
                        VectorCopy(w->points[i], tmpw.points[2]);
                        Face_FreeWinding(face);
                        face->w = Winding_Clone(&tmpw);
                        movefacepoints[nummovefaces] = 2;
                        movefaces[nummovefaces++] = faceIndex;
                        // pad
                        // pad
                        brush_assert1(Point_Equal( start, b->faces[movefaces[nummovefaces - 1]].w->points[movefacepoints[nummovefaces - 1]], 0.2f ));
                    }
                    else
                    {
                        VectorCopy(w->points[(w->pointCount + i - 1) % w->pointCount], tmpw.points[0]);
                        VectorCopy(w->points[i], tmpw.points[1]);
                        VectorCopy(w->points[(i + 1) % w->pointCount], tmpw.points[2]);
                        Winding_RemovePoint(w, i);
                        newface = Face_Alloc(b, face);
                        // pad
                        // pad
                        // pad
                        // pad
                        // pad
                        brush_assert1(newface == &b->faces[b->faceCount - 1]);
                        originalFaceIndex[b->faceCount - 1] = originalFaceIndex[faceIndex];
                        Face_FreeWinding(newface);
                        newface->w = Winding_Clone(&tmpw);
                        // pad
                        // pad
                        brush_assert1(newface == &b->faces[b->faceCount - 1]);
                        movefacepoints[nummovefaces] = 1;
                        movefaces[nummovefaces++] = b->faceCount - 1;
                        brush_assert1(Point_Equal( start, b->faces[movefaces[nummovefaces - 1]].w->points[movefacepoints[nummovefaces - 1]], 0.2f ));
                    }
                    break;
                }
            }
        }
        done = true;
        VectorCopy(end, mid);
        smallestfrac = 1;
        for (faceIndex = 0; faceIndex < b->faceCount; faceIndex++)
        {
            for (i = 0; i < nummovefaces; i++)
            {
                if (originalFaceIndex[movefaces[i]] == faceIndex)
                    break;
            }
            if (i >= nummovefaces)
                continue;
            for (j = 0; j < nummovefaces; j++)
            {
                if (faceIndex == movefaces[j])
                    break;
            }
            if (j >= nummovefaces)
            {
                memcpy(&plane, &b->faces[originalFaceIndex[faceIndex]].plane, sizeof(plane_t));
            }
            else
            {
                k = movefacepoints[j];
                w = b->faces[movefaces[j]].w;
                VectorCopy(w->points[(k + 1) % w->pointCount], tmpw.points[0]);
                VectorCopy(w->points[(k + 2) % w->pointCount], tmpw.points[1]);
                k = movefacepoints[i];
                w = b->faces[movefaces[i]].w;
                VectorCopy(w->points[(k + 1) % w->pointCount], tmpw.points[2]);
                if (!Plane_FromPoints(tmpw.points[0], tmpw.points[1], tmpw.points[2], &plane))
                {
                    VectorCopy(w->points[(k + 2) % w->pointCount], tmpw.points[2]);
                    if (!Plane_FromPoints(tmpw.points[0], tmpw.points[1], tmpw.points[2], &plane))
                        continue;
                }
            }
            front = DotProduct(start, plane.normal) - plane.dist;
            back = DotProduct(end, plane.normal) - plane.dist;
            if (front < 0.01f && back < 0.01f)
                continue;
            if (front > -0.01f && back > -0.01f)
                continue;
            // pad
            if (fabs(front - back) < 0.001f)
                continue;
            frac = front / (front - back);
            if (frac < smallestfrac)
            {
                mid[0] = start[0] + (end[0] - start[0]) * frac;
                mid[1] = start[1] + (end[1] - start[1]) * frac;
                mid[2] = start[2] + (end[2] - start[2]) * frac;
                smallestfrac = frac;
            }
            done = false;
        }
        for (i = 0; i < nummovefaces; i++)
        {
            face = &b->faces[movefaces[i]];
            w = face->w;
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            assert(Point_Equal( w->points[movefacepoints[i]], start, 0.2f ));
            VectorCopy(mid, w->points[movefacepoints[i]]);
            j = 0;
            do { VectorCopy(w->points[j], face->planepts[j]); } while (++j < 3);
            Face_MakePlane(face);
            if (VectorLength(face->plane.normal) < 0.1f)
                result = false;
        }
        if (result && Brush_Convex(b))
        {
            VectorCopy(mid, start);
        }
        else
        {
            for (i = 0; i < nummovefaces; i++)
            {
                face = &b->faces[movefaces[i]];
                w = face->w;
                VectorCopy(start, w->points[movefacepoints[i]]);
            j = 0;
            do { VectorCopy(w->points[j], face->planepts[j]); } while (++j < 3);
                Face_MakePlane(face);
            }
            result = false;
            VectorCopy(start, end);
            done = true;
        }
        for (faceIndex = 0; faceIndex < b->faceCount; faceIndex++)
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            // pad
            assert(originalFaceIndex[faceIndex] <= faceIndex);
        for (faceIndex = 0; faceIndex < b->faceCount; )
        {
            j = originalFaceIndex[faceIndex];
            if (j == faceIndex)
            {
                faceIndex++;
                continue;
            }
            newface = &b->faces[j];
            face = &b->faces[faceIndex];
            if (!Plane_Equal(&face->plane, &newface->plane, false))
            {
                faceIndex++;
                continue;
            }
            w = Winding_TryMerge(face->w, newface->w, face->plane.normal, true);
            if (!w)
            {
                faceIndex++;
                continue;
            }
            if (newface->w)
            {
                delete newface->w;
                newface->w = NULL;
            }
            newface->w = w;
            Brush_RemoveFace(b, faceIndex);
            for (i = faceIndex; i < b->faceCount; i++)
            {
                originalFaceIndex[i] = originalFaceIndex[i + 1];
                if (originalFaceIndex[i] >= faceIndex)
                    originalFaceIndex[i]--;
            }
        }
    } while (!done);
    b->version++;
    return result;
}

#line 1110
void Texdef_SetDefault(texdef_t *td, int layer, float scale)
{
    radMat_t *mat = (radMat_t *)Texture_FindRemapped(1, layer == 1 ? "lightmap_gray" : "case");
    td->radMat = mat;
    float h = (float)mat->size[1] * scale;
    float w = (float)mat->size[0] * scale;
    float *s = td->scale;
    s[0] = w;
    s[1] = h;
    td->shift[0] = 0;
    td->shift[1] = 0;
    td->rotate = 0;
    td->crossterm = 0;
}

void Face_SetDefaultTexdefs(face_t *f, int skipLayer, float scale)
{
    for (int i = 0; i < 2; ++i)
    {
        if (i != skipLayer)
            Texdef_SetDefault(&f->texdef[i], i, scale);
    }
}

void Brush_SetDefaultTexdefs(brushdef_t *b, int skipLayer, float scale)
{
    for (int i = 0; i < b->faceCount; ++i)
        Face_SetDefaultTexdefs(&b->faces[i], skipLayer, scale);
}

// 0x00456ff0 (629 B): texdef of one face layer from the brush text
bool Texdef_Parse(const char **data, texdef_t *td, int version, int layer)
{
#line 1172
    assert(td);
    char *name;
    if (version < 4)
        name = Com_ParseOnLine(data);
    else
    {
        Com_SetSpaceDelimited(1);
        name = Com_ParseOnLine(data);
        Com_SetSpaceDelimited(0);
    }
    if (strchr(name, ' '))
    {
        Warning("Material name with a space in it! '%s'\n", name);
        return false;
    }
    td->radMat = (radMat_t *)Texture_FindRemapped(version, name);
#line 1190
    assert(td->radMat);
    const char *tok = Com_ParseOnLine(data);
    if (version < 4)
    {
        td->shift[0] = (float)atoi(tok);
        td->shift[1] = (float)atoi(Com_ParseOnLine(data));
        td->rotate = (float)atoi(Com_ParseOnLine(data));
        td->scale[0] = (float)atof(Com_ParseOnLine(data));
        float s1 = (float)atof(Com_ParseOnLine(data));
        td->scale[1] = s1;
        td->crossterm = 0;
        {
            int bits = *(int *)&td->scale[0];
            int lo = bits & 0xfff;
            if (lo <= 4)
                bits -= lo;
            else if (0x1000 - lo <= 4)
                bits += 0x1000 - lo;
            *(int *)&td->scale[0] = bits;
        }
        {
            float f = td->scale[1];
            int bits = *(int *)&f;
            int lo = bits & 0xfff;
            if (lo <= 4)
                bits -= lo;
            else if (0x1000 - lo <= 4)
                bits += 0x1000 - lo;
            *(int *)&td->scale[1] = bits;
        }
    }
    else
    {
        td->scale[0] = (float)atof(tok);
        td->scale[1] = (float)atof(Com_ParseOnLine(data));
        td->shift[0] = (float)atof(Com_ParseOnLine(data));
        td->shift[1] = (float)atof(Com_ParseOnLine(data));
        td->rotate = (float)atof(Com_ParseOnLine(data));
        td->crossterm = (float)atof(Com_ParseOnLine(data));
    }
    if (td->scale[0] == 0)
        td->scale[0] = (layer == 0) ? 0.25f : 16.0f;
    if (td->scale[1] == 0)
        td->scale[1] = (layer == 0) ? 0.25f : 16.0f;
    return true;
}
// 0x00457270 (1900 B): parse one brush (or patch) from the map text
brushdef_t *Brush_Parse(const char **data, int version)
{
    face_t faces[MAX_BRUSH_FACES];
    int faceCount;
    int contents, toolFlags;
    const char *tok;
    bool isCurve, isAlt;

    g_qeglobals.d_parsed_brushes++;
    tok = Com_Parse(data);
    if (version == 0)
    {
        isCurve = stricmp(tok, "patchDef5") == 0;
        isAlt = stricmp(tok, "patchTerrainDef3") == 0;
    }
    else
    {
        isCurve = stricmp(tok, "curve") == 0;
        isAlt = stricmp(tok, "mesh") == 0;
    }
    if (isCurve || isAlt)
    {
        brushdef_t *patch = Patch_Parse(data, version, isAlt);
        if (patch)
        {
            tok = Com_Parse(data);
            if (tok[0] && !strcmp(tok, "}"))
                return patch;
        }
        Warning("parsing patch/brush");
        return NULL;
    }
    Com_UngetToken();
    if (version < 4)
    {
        contents = 0;
        toolFlags = 0;
    }
    else
    {
        contents = ParseFlags(data, "contents", contentFlagNames);
        toolFlags = ParseFlags(data, "toolFlags", toolFlagNames);
    }
    faceCount = 0;
    for (;;)
    {
        tok = Com_Parse(data);
        if (tok[0] == '}')
        {
            brushdef_t *def = BrushDef_Alloc();
            def->faceCount = faceCount;
            def->faces = Face_AllocArray(faceCount);
            memcpy(def->faces, faces, faceCount * sizeof(face_t));
            return def;
        }
        Com_UngetToken();
        if (faceCount == MAX_BRUSH_FACES)
        {
            Warning("too many faces in brush");
            return NULL;
        }
        face_t *f = &faces[faceCount++];
        f->w = NULL;
        for (int i = 0; i < 3; i++)
        {
            if (i == 0)
                tok = Com_Parse(data);
            else
                tok = Com_ParseOnLine(data);
            if (tok[0] != '(')
            {
                Warning("missing '(' parsing brush");
                return NULL;
            }
            for (int j = 0; j < 3; j++)
                f->planepts[i][j] = (float)atof(Com_ParseOnLine(data));
            tok = Com_ParseOnLine(data);
            if (tok[0] != ')')
            {
                Warning("missing ')' parsing brush");
                return NULL;
            }
        }
        if (version < 4)
        {
            re.ColorToBytes(colorWhite, (unsigned int *)f->color);
            if (!Texdef_Parse(data, &f->texdef[0], version, 0))
                return NULL;
#line 1323
            brush_assert1(f->texdef[0].radMat);
            brush_assert1(f->texdef[0].radMat->size[0]);
            brush_assert1(f->texdef[0].radMat->size[1]);
            const float *scaleS = &f->texdef[0].scale[0];
            f->texdef[0].shift[0] = -(f->texdef[0].shift[0] * *scaleS);
            const float *scaleT = &f->texdef[0].scale[1];
            f->texdef[0].shift[1] = -(f->texdef[0].shift[1] * *scaleT);
            f->texdef[0].scale[0] = (float)f->texdef[0].radMat->size[0] * f->texdef[0].scale[0];
            f->texdef[0].scale[1] = (float)f->texdef[0].radMat->size[1] * f->texdef[0].scale[1];
        }
        if (version <= 3)
            f->contents = atoi(Com_ParseOnLine(data));
        else
            f->contents = contents;
        if (version == 3)
            f->toolFlags = atoi(Com_ParseOnLine(data));
        else
            f->toolFlags = toolFlags;
        if (version <= 1)
            Com_ParseOnLine(data);
        if (version == 0)
            Com_ParseOnLine(data);
        if (version < 4)
        {
            int lmScale = atoi(Com_ParseOnLine(data));
            if (lmScale <= 0)
                lmScale = 16;
            Face_SetDefaultTexdefs(f, 0, (float)lmScale);
        }
        else
        {
            for (int layer = 0; layer < 2; layer++)
            {
                if (!Texdef_Parse(data, &f->texdef[layer], version, layer))
                    return NULL;
            }
        }
    }
}








// 0x004579e0 (488 B), stream in esi
void Brush_Write(brushdef_t *b, AbstractFileWrapper *f)
{
    if (b->patch)
    {
        Patch_Write(b->patch, f);
        return;
    }
    f->Printf("{\n");
    WriteContents(f, b->faces->contents);
    WriteToolFlags(f, b->faces->toolFlags);
    for (int i = 0; i < b->faceCount; i++)
    {
        face_t *fa = &b->faces[i];
        for (int j = 0; j < 3; j++)
        {
            f->Printf(" (");
            for (int k = 0; k < 3; k++)
                f->Printf(" %.8g", fa->planepts[j][k]);
            f->Printf(" )");
        }
        for (int t = 0; t < 2; t++)
        {
            texdef_t *td = &fa->texdef[t];
#line 1405
            assert(td);
            const char *name = td->radMat->name;
            assert(name[0]);
            f->Printf(" %s %.8g %.8g %.8g %.8g %.8g %.8g", name, td->scale[0], td->scale[1], td->shift[0], td->shift[1], td->rotate, td->crossterm);
        }
        f->Printf("\n");
    }
    f->Printf("}\n");
}

#line 1420
void Brush_UpdateEntityColor(brushdef_t *b)
{
    float color[4];
    unsigned int packed;

#line 1422
    assert(b);
    if (b->owner && b->owner->eclass && b->owner->eclass->fixedsize)
    {
        if (HasKey(b->owner, "_color", 0))
        {
            GetVectorForKey(b->owner, "_color", color);
            color[3] = 1.0f;
        }
        else
        {
            color[0] = b->owner->eclass->color[0];
            color[1] = b->owner->eclass->color[1];
            color[2] = b->owner->eclass->color[2];
            color[3] = b->owner->eclass->color[3];
        }
    }
    else
    {
        color[0] = 1.0f;
        color[1] = 1.0f;
        color[2] = 1.0f;
        color[3] = 1.0f;
    }
    re.ColorToBytes(color, &packed);
    for (int i = 0; i < b->faceCount; ++i)
        Byte4Copy((unsigned char *)&packed, b->faces[i].color);
    b->version++;
}

brushdef_t *Brush_CreateFromTexdef(eclass_t *eclass, const texdef_t *td)
{
    unsigned int color;
    re.ColorToBytes(eclass ? eclass->color : colorWhite, &color);
    brushdef_t *b = BrushDef_Alloc();
    b->faceCount = 6;
    if (eclass && (eclass->nShowFlags & 1))
        b->faceCount = 8;
    b->faces = Face_AllocArray(b->faceCount);
    for (int i = 0; i < b->faceCount; ++i)
    {
        face_t *f = &b->faces[i];
        f->texdef[0] = *td;
        Byte4Copy((unsigned char *)&color, f->color);
        f->contents &= ~0x08002084;
    }
    Brush_SetDefaultTexdefs(b, 0, 16.0f);

    return b;
}

void Brush_InitSolid(brushdef_t *b, const vec3_t mins, const vec3_t maxs, eclass_t *eclass)
{
    int i, j;
    vec3_t pts[4][2];
    face_t *f;

    for (i = 0; i < 3; i++)
        if (maxs[i] < mins[i])
            QE_Error("Brush_InitSolid: backwards");
    if (eclass && (eclass->nShowFlags & 1))
    {
        vec3_t mid;
        Vec3Avg(mins, maxs, mid);
        VectorSet(pts[0][0], mins[0], mins[1], mid[2]);
        VectorSet(pts[1][0], mins[0], maxs[1], mid[2]);
        VectorSet(pts[2][0], maxs[0], maxs[1], mid[2]);
        VectorSet(pts[3][0], maxs[0], mins[1], mid[2]);
        VectorSet(pts[0][1], mid[0], mid[1], mins[2]);
        VectorSet(pts[1][1], mid[0], mid[1], maxs[2]);
        f = b->faces;
        for (i = 0; i < 4; i++)
        {
#line 1509
            assert(f);
            VectorCopy(pts[1][1], f->planepts[0]);
            VectorCopy(pts[i][0], f->planepts[1]);
            VectorCopy(pts[(i + 1) & 3][0], f->planepts[2]);
            f++;
        }
        for (i = 0; i < 4; i++)
        {
#line 1517
            assert(f);
            VectorCopy(pts[0][1], f->planepts[0]);
            VectorCopy(pts[(i + 1) & 3][0], f->planepts[1]);
            VectorCopy(pts[i][0], f->planepts[2]);
            f++;
        }
        return;
    }
    pts[0][0][0] = mins[0];
    pts[0][0][1] = mins[1];
    pts[1][0][0] = mins[0];
    pts[1][0][1] = maxs[1];
    pts[2][0][0] = maxs[0];
    pts[2][0][1] = maxs[1];
    pts[3][0][0] = maxs[0];
    pts[3][0][1] = mins[1];
    for (i = 0; i < 4; i++)
    {
        pts[i][0][2] = mins[2];
        pts[i][1][0] = pts[i][0][0];
        pts[i][1][1] = pts[i][0][1];
        pts[i][1][2] = maxs[2];
    }
    f = b->faces;
    VectorCopy(pts[2][0], f->planepts[0]);
    VectorCopy(pts[1][0], f->planepts[1]);
    VectorCopy(pts[0][0], f->planepts[2]);
    f++;
    VectorCopy(pts[0][1], f->planepts[0]);
    VectorCopy(pts[1][1], f->planepts[1]);
    VectorCopy(pts[2][1], f->planepts[2]);
    for (i = 3; i >= 0; i--)
    {
        f++;
        j = (i + 1) & 3;
        VectorCopy(pts[j][1], f->planepts[0]);
        VectorCopy(pts[i][1], f->planepts[1]);
        VectorCopy(pts[i][0], f->planepts[2]);
    }
}

#line 1571
void Brush_RemoveFromEntity(brush_t *b, entityInst_t *owner)
{
    assert(b);
    if (b->owner)
    {
#line 1577
        assert(b->ownerNext);
        assert(b->ownerPrev);
        b->ownerNext->ownerPrev = b->ownerPrev;
        b->ownerPrev->ownerNext = b->ownerNext;
        b->ownerNext = NULL;
        b->ownerPrev = NULL;
        b->owner = NULL;
    }
    else
    {
#line 1588
        assert(!b->ownerNext);
        assert(!b->ownerPrev);
    }
#line 1592
    brush_assert1(b->owner == NULL);
    brush_assert1(b->ownerNext == NULL);
    brush_assert1(b->ownerPrev == NULL);
    if (owner)
    {
        b->owner = owner;
        b->ownerNext = owner->brushes.ownerNext;
        owner->brushes.ownerNext->ownerPrev = b;
        owner->brushes.ownerNext = b;
        b->ownerPrev = &owner->brushes;
    }
}

brush_t *Brush_AddInstance(brushdef_t *def, entityInst_t *owner)
{
#line 1610
    assert(def);
    assert(owner);
    assert(def->owner == owner->def);
    brush_t *b = Brush_Alloc();
    b->def = def;
    b->version = def->version - 1;
    def->refCount++;
    if (b->def->patch)
    {
        b->patch = Patch_AllocInstance(b->def->patch);
#line 1622
        brush_assert1(b->patch->def == b->def->patch);
    }
    Brush_RemoveFromEntity(b, owner);
#line 1626
    brush_assert1(b->owner == owner);
    brush_assert1(b->owner->def == b->def->owner);
    return b;
}

brushdef_t *BrushDef_Create(const vec3_t mins, const vec3_t maxs, eclass_t *eclass, const texdef_t *td)
{
    brushdef_t *def = Brush_CreateFromTexdef(eclass, td);
    Brush_InitSolid(def, mins, maxs, eclass);
    return def;
}


// 0x00458670 (1149 B): Q3 Brush_MakeSided, in place on the selected brush def
void Brush_MakeSided(int sides)
{
    if (sides < 3)
    {
        SendMessageA(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Bad sides number");
        return;
    }
    if (sides >= 60)
    {
        Sys_Printf("too many sides.\n");
        return;
    }
    if (!QE_SingleBrush())
    {
        SendMessageA(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Must have a single brush selected");
        return;
    }
    brush_t *b = selected_brushes.next;
    brushdef_t *def = b->def;
    vec3_t mins, maxs, mid;
    float sv, cv;
    VectorCopy(def->mins, mins);
    VectorCopy(def->maxs, maxs);
    int axis = 2;
    CXYWnd *xy = g_pParentWnd->m_pActiveXY;
    if (xy)
    {
        axis = 0;
        switch (xy->m_nViewType)
        {
        case 0:
            axis = 0;
            break;
        case 1:
            axis = 1;
            break;
        case 2:
            axis = 2;
            break;
        }
    }
    float width = 8;
    for (int i = 0; i < 3; i++)
    {
        mid[i] = (maxs[i] + mins[i]) * 0.5;
        if (i == axis)
            continue;
        if ((maxs[i] - mins[i]) * 0.5 > width)
            width = (maxs[i] - mins[i]) * 0.5;
    }
    Face_FreeArray(def->faces, def->faceCount);
    def->faceCount = sides + 2;
    def->faces = Face_AllocArray(def->faceCount);
    unsigned int color;
    re.ColorToBytes(colorWhite, &color);
    face_t *f = def->faces;
    // top face
    f->texdef[0] = g_qeglobals.d_texturewin.texdef;
    Byte4Copy((unsigned char *)&color, f->color);
    f->planepts[2][(axis + 1) % 3] = mins[(axis + 1) % 3]; f->planepts[2][(axis + 2) % 3] = mins[(axis + 2) % 3]; f->planepts[2][axis] = maxs[axis];
    f->planepts[1][(axis + 1) % 3] = maxs[(axis + 1) % 3]; f->planepts[1][(axis + 2) % 3] = mins[(axis + 2) % 3]; f->planepts[1][axis] = maxs[axis];
    f->planepts[0][(axis + 1) % 3] = maxs[(axis + 1) % 3]; f->planepts[0][(axis + 2) % 3] = maxs[(axis + 2) % 3]; f->planepts[0][axis] = maxs[axis];
    // bottom face
    f++;
    f->texdef[0] = g_qeglobals.d_texturewin.texdef;
    Byte4Copy((unsigned char *)&color, f->color);
    f->planepts[0][(axis + 1) % 3] = mins[(axis + 1) % 3]; f->planepts[0][(axis + 2) % 3] = mins[(axis + 2) % 3]; f->planepts[0][axis] = mins[axis];
    f->planepts[1][(axis + 1) % 3] = maxs[(axis + 1) % 3]; f->planepts[1][(axis + 2) % 3] = mins[(axis + 2) % 3]; f->planepts[1][axis] = mins[axis];
    f->planepts[2][(axis + 1) % 3] = maxs[(axis + 1) % 3]; f->planepts[2][(axis + 2) % 3] = maxs[(axis + 2) % 3]; f->planepts[2][axis] = mins[axis];
    // sides
    for (int i = 0; i < sides; i++)
    {
        f++;
        f->texdef[0] = g_qeglobals.d_texturewin.texdef;
        Byte4Copy((unsigned char *)&color, f->color);
        float ang = (float)i * (6.2831855f / (float)sides);
        FastSinCos(ang, &sv, &cv);
        f->planepts[0][(axis + 1) % 3] = (float)floor(mid[(axis + 1) % 3] + width * cv + 0.5f);
        f->planepts[0][(axis + 2) % 3] = (float)floor(mid[(axis + 2) % 3] + width * sv + 0.5f);
        f->planepts[0][axis] = mins[axis];
        f->planepts[1][(axis + 1) % 3] = f->planepts[0][(axis + 1) % 3];
        f->planepts[1][(axis + 2) % 3] = f->planepts[0][(axis + 2) % 3];
        f->planepts[1][axis] = maxs[axis];
        f->planepts[2][(axis + 1) % 3] = (float)floor(f->planepts[0][(axis + 1) % 3] - width * sv + 0.5f);
        f->planepts[2][(axis + 2) % 3] = (float)floor(f->planepts[0][(axis + 2) % 3] + width * cv + 0.5f);
        f->planepts[2][axis] = maxs[axis];
    }
    for (int i = 0; i < def->faceCount; i++)
        Face_SetDefaultTexdefs(&def->faces[i], 0, 16.0f);
    BrushDef_Build(def, true, true);




    g_nUpdateBits = -1;
}

void BrushDef_Free(brushdef_t *def)
{
#line 1780
    assert(def);
    assertMsg((def->refCount == 0), "(def->refCount) = %i", def->refCount);
    patchMesh_t *patch = def->patch;
    if (patch)
        Patch_Delete(patch);
    face_t *faces = def->faces;
    if (faces)
        Face_FreeArray(faces, def->faceCount);
#line 1789
    assert(def->onext == NULL);
    delete def;
}

void Brush_Free(brush_t *b)
{
    if (b->next)
        Brush_RemoveFromList(b);
    if (b->patch)
        Patch_FreeInstance(b->patch);
    if (b->faces)
        FaceRender_FreeArray(b, b->faces, b->faceCount);
    Brush_RemoveFromEntity(b, NULL);
#line 1808
    assert(b->def);
    if (b->def->owner && b->def->onext && b->def->refCount == 2)
        Entity_UnlinkBrush(b->def);
#line 1812
    assertMsg((b->def->refCount > 0), "(b->def->refCount) = %i", b->def->refCount);
    b->def->refCount--;
    if (b->def->refCount == 0)
        BrushDef_Free(b->def);
    delete b;
}

int Face_MemorySize(const face_t *f)
{
    int size = sizeof(face_t);
    if (f->w)
        size += (int)_msize(f->w);
    return size;
}

int BrushDef_MemorySize(const brushdef_t *b)
{
    int size = sizeof(brushdef_t);
    if (b->patch)
        size += (int)_msize(b->patch);
    for (int i = 0; i < b->faceCount; ++i)
        size += Face_MemorySize(&b->faces[i]);
    return size;
}

// retail takes b in eax and list in edi


brushdef_t *Brush_Clone(const brushdef_t *b)
{
    if (b->patch)
    {
        patchMesh_t *p = Patch_Duplicate(b->patch);
        Entity_UnlinkBrush(p->symbiot);
        return p->symbiot;
    }
    brushdef_t *n = new brushdef_t;
    memset(n, 0, sizeof(brushdef_t));
    n->owner = b->owner;
    n->faceCount = b->faceCount;
    n->faces = Face_AllocArray(n->faceCount);
    for (int i = 0; i < n->faceCount; i++)
        Face_CopyAttributes(&b->faces[i], &n->faces[i]);
    return n;
}


brushdef_t *Brush_FullClone(brushdef_t *b)
{
    if (b->patch)
    {
        patchMesh_t *p = Patch_Duplicate(b->patch);
        Entity_UnlinkBrush(p->symbiot);
        brushdef_t *def = p->symbiot;
        def->owner = b->owner;
        BrushDef_Build(def, true, true);




        return def;
    }
    brushdef_t *n = new brushdef_t;
    memset(n, 0, sizeof(brushdef_t));
    n->owner = b->owner;
    VectorCopy(b->mins, n->mins);
    VectorCopy(b->maxs, n->maxs);
    n->faceCount = b->faceCount;
    n->faces = Face_AllocArray(n->faceCount);
    for (int i = 0; i < n->faceCount; i++)
        Face_FullClone(&b->faces[i], &n->faces[i]);
    return n;
}

// 0x00458fa0 (610 B): Q3 Brush_Ray, ray start in eax, dir in ebx
faceRender_t *Brush_Ray(const float *origin, const float *dir, brush_t *b, float *dist, float *outNormal)
{
    vec3_t p1, p2;
    VectorCopy(origin, p1);
    VectorMA(p1, 262144.0f, dir, p2);
    Brush_SyncVersion(b);
    faceRender_t *hit = NULL;
    for (int i = 0; i < b->faceCount; i++)
    {
        const face_t *f = &b->def->faces[i];
        float d1 = (float)(p1[0] * f->plane.normal[0] + p1[2] * f->plane.normal[2] + p1[1] * f->plane.normal[1] - f->plane.dist);
        float d2 = (float)(DotProduct(p2, f->plane.normal) - f->plane.dist);
        if (d1 >= 0 && d2 >= 0)
        {
            *dist = 0;
            return NULL;
        }
        if (d1 <= 0 && d2 <= 0)
            continue;
        float frac = d1 / (d1 - d2);
        if (d1 > 0)
        {
            if (outNormal)
                VectorCopy(f->plane.normal, outNormal);
            VectorLerp3(p1, p2, p1, frac);
            hit = &b->faces[i];
        }
        else
        {
            VectorLerp3(p1, p2, p2, frac);
        }
    }
    if (hit == NULL)
    {
        *dist = 0;
        if (b->patch == NULL)
        {
            if (b->owner->prefab == NULL && (b->owner->modelInst == NULL || (g_PrefsDlg.m_nEntityShowState & 0x10000) == 0))
                return NULL;
        }
        if (outNormal)
        {
            outNormal[0] = 0;
            outNormal[1] = 0;
            outNormal[2] = 1.0f;
        }
        return b->faces;
    }
    VectorSubtract(p1, origin, p1);
    *dist = DotProduct(p1, dir);
    return hit;
}

void Brush_AddToList(brush_t *b, brush_t *list)
{
    if (b->next || b->prev)
        QE_Error("Brush_AddToList: allready linked");
    if (list == &selected_brushes)
    {
        b->prev = list->prev;
        list->prev->next = b;
        list->prev = b;
        b->next = list;
    }
    else
    {
        b->next = list->next;
        list->next->prev = b;
        list->next = b;
        b->prev = list;
    }
    if (list != &selected_brushes)
        return;
    if (b->patch)
        b->patch->selected = 1;
    UpdateSelection(-1, NULL);
    Surf_UpdateInspector();
    UpdatePatchInspector();








}

bool IsBrushSelected(brush_t *b)
{
    for (brush_t *p = selected_brushes.next; p != &selected_brushes; p = p->next)
    {
        if (p == b)
            return true;
    }
    return false;
}

void Brush_RemoveFromList(brush_t *b)
{
    if (!b->next || !b->prev)
        QE_Error("Brush_RemoveFromList: not linked");
    bool selected = IsBrushSelected(b);
    b->next->prev = b->prev;
    b->prev->next = b->next;
    b->prev = NULL;
    b->next = NULL;
    if (!selected)
        return;
    if (b->patch)
        b->patch->selected = 0;
    UpdateSelection(-1, NULL);
    Surf_UpdateInspector();
    UpdatePatchInspector();








}










void SetFaceTexdef(brushdef_t *b, face_t *face, const texdef_t *td)
{
    memcpy(&face->texdef[g_qeglobals.activeTexdef], td, sizeof(texdef_t));
    if (b->patch)
    {
        for (int i = 0; i < b->faceCount; i++)
            memcpy(&b->faces[i].texdef[g_qeglobals.activeTexdef], &face->texdef[g_qeglobals.activeTexdef], sizeof(texdef_t));
    }
    b->version++;
}


#line 2087
void Face_SetMaterial(brushdef_t *b, face_t *f, radMat_t *mat)
{
    assert(b);
    assert(f);
    assert(f - b->faces >= 0 && f - b->faces < b->faceCount && f == &b->faces[f - b->faces]);
    f->texdef[g_qeglobals.activeMaterial].radMat = mat;
    b->version++;
}


#line 2100
void Face_SetTexMapping(brushdef_t *b, face_t *f, const texdef_t *texdef)
{
    assert(b);
    assert(f);
    assert(f - b->faces >= 0 && f - b->faces < b->faceCount && f == &b->faces[f - b->faces]);
    assert(texdef);
    radMat_t *mat = f->texdef[g_qeglobals.activeTexdef].radMat;
    memcpy(&f->texdef[g_qeglobals.activeTexdef], texdef, sizeof(texdef_t));
    f->texdef[g_qeglobals.activeTexdef].radMat = mat;
    b->version++;
}


#line 2114
void Face_SetSampleSize(brushdef_t *b, face_t *f, int scale)
{
    assert(b);
    assert(f);
    assert(f - b->faces >= 0 && f - b->faces < b->faceCount && f == &b->faces[f - b->faces]);
    if (b->patch)
    {
        BrushDef_SetSampleSize(b, scale);
        return;
    }
    f->texdef[1].scale[0] = (float)(f->texdef[1].radMat->size[0] * scale);
    f->texdef[1].scale[1] = (float)(f->texdef[1].radMat->size[1] * scale);
}


void BrushDef_SetTexture(brushdef_t *b, const texdef_t *td, bool a, bool c, bool flag)
{
    for (int i = 0; i < b->faceCount; i++)
        SetFaceTexdef(b, &b->faces[i], td);
    BrushDef_Build(b, true, true);
    if (b->patch)
    {
        patchMesh_t *p = b->patch;
        if (flag)
        {
            p->radMat[g_qeglobals.activeMaterial] = td->radMat;
            p->version++;
            if (g_PatchDialog.GetSafeHwnd())
                g_PatchDialog.GetPatchInfo();
        }
        else
        {
            Patch_SetTexture(p, td, a, c);
        }
    }
    Brush_UpdateSpecialMaterialFlag(b);
}


void BrushDef_SetTexMapping(brushdef_t *b, const texdef_t *td)
{
    for (int i = 0; i < b->faceCount; i++)
        Face_SetTexMapping(b, &b->faces[i], td);
    BrushDef_Build(b, true, true);
}


void BrushDef_SetSampleSize(brushdef_t *b, int scale)
{
    for (int i = 0; i < b->faceCount; i++)
    {
        texdef_t *td = &b->faces[i].texdef[1];
        td->scale[0] = (float)(td->radMat->size[0] * scale);
        td->scale[1] = (float)(td->radMat->size[1] * scale);
    }
    BrushDef_Build(b, true, true);
    if (b->patch)
        Patch_SetSampleSize(b->patch, scale);
}


bool ClipLineToFace(vec3_t p1, vec3_t p2, face_t *f)
{
    float d1 = DotProduct(p1, f->plane.normal) - f->plane.dist;
    float d2 = DotProduct(p2, f->plane.normal) - f->plane.dist;
    if (d1 >= 0 && d2 >= 0)
        return false;
    if (d1 <= 0 && d2 <= 0)
        return true;
    float fr = d1 / (d1 - d2);
    float *v = d1 > 0 ? p1 : p2;
    for (int i = 0; i < 3; i++)
        v[i] = p1[i] + fr * (p2[i] - p1[i]);
    return true;
}


int AddPlanept(float *f)
{
    if (g_qeglobals.d_num_move_points == 4096)
        return false;
    for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
    {
        if (g_qeglobals.d_move_points[i] == f)
            return false;
    }
    g_qeglobals.d_move_points[g_qeglobals.d_num_move_points++] = f;
    return true;
}



// 0x00459ae0 (1346 B): Q3 Brush_SelectFaceForDragging, adds a face's points to the move list
void Brush_SelectFaceForDragging(brushdef_t *b, face_t *f, bool shear)
{
    int i, j;
    float d;
    face_t *f2;
    if ((b->owner)->eclass->fixedsize)
        return;
    int c = 0;
    for (i = 0; i < 3; i++)
    {
        float *pt = f->planepts[i];
        c += AddPlanept(pt);
    }
    if (c == 0)
        return;
    // select all the planes that have the same points
    for (brush_t *b2 = selected_brushes.next; b2 != &selected_brushes; b2 = b2->next)
    {
        brushdef_t *def2 = b2->def;
        if (def2 == b)
            continue;
        for (j = 0; j < def2->faceCount; j++)
        {
            f2 = &def2->faces[j];
            for (i = 0; i < 3; i++)
            {
                const float *n = f->plane.normal;
                if (fabs(DotProduct(f2->planepts[i], n) - f->plane.dist) > 0.01)
                    break;
            }
            if (i == 3)
            {
                Brush_SelectFaceForDragging(def2, f2, shear);
                break;
            }
        }
    }
    // if shearing, take all the planes adjacent to the selected faces
    if (!shear)
        return;
    for (j = 0; j < b->faceCount; j++)
    {
        f2 = &b->faces[j];
        if (f2 == f)
            continue;
        winding_t *w = Brush_MakeFaceWinding(b, f2);
        if (!w)
            continue;
        const float *n = f->plane.normal;
        for (i = 0; i < w->pointCount; i++)
        {
            d = (float)(DotProduct(w->points[i], n) - f->plane.dist);
            if (d > -0.01 && d < 0.01)
                break;
        }
        if (i != w->pointCount)
        {
            if (i == 0)
            {
                const float *p = w->points[w->pointCount - 1];
                d = (float)(DotProduct(p, n) - f->plane.dist);
                if (d > -0.01 && d < 0.01)
                    i = w->pointCount - 1;
            }
            AddPlanept(f2->planepts[0]);
            VectorCopy(w->points[i], f2->planepts[0]);
            if (++i == w->pointCount)
                i = 0;
            // see if the next point is on the plane as well
            const float *p = w->points[i];
            d = (float)(DotProduct(p, n) - f->plane.dist);
            if (d > -0.01 && d < 0.01)
                AddPlanept(f2->planepts[1]);
            VectorCopy(w->points[i], f2->planepts[1]);
            if (++i == w->pointCount)
                i = 0;
            VectorCopy(w->points[i], f2->planepts[2]);
        }
        delete w;
    }
}


// 0x0045a030: clips a ray from a drag point against every face and records the cut face
void Brush_SideSelect(brushdef_t *b, const vec3_t origin, const vec3_t dir, bool flag)
{
    for (int i = 0; i < b->faceCount; i++)
    {
        vec3_t p1, p2;
        VectorCopy(origin, p1);
        VectorMA(origin, 262144.0f, dir, p2);
        for (int j = 0; j < b->faceCount; j++)
        {
            if (j != i)
                ClipLineToFace(p1, p2, &b->faces[j]);
        }
        for (int k = 0; k < 3; k++)
        {
            if (Square(p1[k] - origin[k]) > 0.001f * 0.001f)
            {
                if (!ClipLineToFace(p1, p2, &b->faces[i]))
                    Brush_SelectFaceForDragging(b, &b->faces[i], flag);
                break;
            }
        }
    }
}

int Brush_AddVertex(brushdef_t *b, const int *indices, const vec3_t xyz, int count, void *maxPtr, void *out)
{
    int maxPoints = (int)maxPtr;
    for (int i = 0; i < b->faceCount; ++i)
    {
        if (i == indices[0] || i == indices[1] || i == indices[2])
            continue;
        const plane_t *p = &b->faces[i].plane;
        float d = p->normal[0] * xyz[0] + p->normal[1] * xyz[1] + p->normal[2] * xyz[2] - p->dist;
        if (d > 0.01)
            return count;
    }
    if (count == maxPoints)
        Error("More than %i points from plane intersections on %i-sided brush\n", count, b->faceCount);
    brushVertex_t *v = (brushVertex_t *)out + count;
    VectorCopy(xyz, v->xyz);
    v->faceIndex[0] = indices[0];
    v->faceIndex[1] = indices[1];
    v->faceIndex[2] = indices[2];
    return count + 1;
}


void Brush_BuildWindings(brushdef_t *b, bool snap)
{
    brushVertex_t verts[1024];
    if (snap)
        Brush_SnapPlanepts(b);
    Brush_MakeFacePlanes(b);
    int count = Brush_ForEachVertex(b, Brush_AddVertex, (void *)1024, verts);
    if (count < 4)
        Error("Brush_BuildWindings:  degenerate brush");
    for (int i = 0; i < b->faceCount; ++i)
    {
        face_t *face = &b->faces[i];
        Face_FreeWinding(face);
#line 2413
        assert(face->w == NULL);
        face->w = Brush_WindingFromVertices(i, verts, count, b);
    }
    ClearBounds(b->mins, b->maxs);
    for (int i = 0; i < count; ++i)
        AddPointToBounds(verts[i].xyz, b->mins, b->maxs);
}



// 0x0045a600 (548 B): rebuild a brush instance's render faces after its def changed
#line 2430
void Brush_RebuildFaces(brush_t *b)
{
    assert(b);
    assert(b->version != b->def->version);
    if (b->faceCount != b->def->faceCount)
    {
        if (b->faces)
            FaceRender_FreeArray(b, b->faces, b->faceCount);
        b->faceCount = b->def->faceCount;
        b->faces = FaceRender_AllocArray(b->faceCount);
    }
    entity_t *e = BRUSH_ENT(b);
    const orientation_t *orient;
    orientation_t combined;
    if (e->eclass->fixedsize)
    {
        orientation_t local;
        vec3_t angles;
        if (HasKey(e, "angles", 0))
            sscanf(ValueForKey(e->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
        else
        {
            angles[0] = 0;
            angles[1] = 0;
            angles[2] = 0;
        }
        AnglesToAxis(angles, local.axis);
        MatrixTransformVectorCols(BRUSH_ENT(b)->origin, local.axis, local.origin);
        VectorSubtract(BRUSH_ENT(b)->origin, local.origin, local.origin);
        OrientationConcatenate(&local, &g_qeglobals.d_orient, &combined);
        orient = &combined;
    }
    else
        orient = &g_qeglobals.d_orient;
    for (int i = 0; i < b->faceCount; i++)
    {
        FaceRender_Free(&b->faces[i]);
        FaceRender_Build(&b->faces[i], &b->def->faces[i], orient);
    }
    b->version = b->def->version;
}

#line 2481
void Brush_SyncVersion(brush_t *b)
{
    assert(b);
    assert(b->def);
    if (b->version != b->def->version)
    {
        Brush_RebuildFaces(b);
#line 2490
        assert(b->version == b->def->version);
    }
}


// 0x0045a920 (1502 B): write one brush as Maya mel
#line 2499
void ExportTo3D(brush_t *b, FILE *file, bool merge, bool writeUV, bool b3, float scale)
{
    assert(b);
    assert(b->def);
    if (FilterBrush(b))
        return;
    if (b->faceCount != b->def->faceCount)
    {
        if (b->faces)
            FaceRender_FreeArray(b, b->faces, b->faceCount);
        b->faceCount = b->def->faceCount;
        b->faces = FaceRender_AllocArray(b->faceCount);
    }
    entity_t *e = BRUSH_ENT(b);
    const orientation_t *orient;
    orientation_t combined;
    vec3_t angles;
    if (e->eclass->fixedsize)
    {
        orientation_t local;
        GetAnglesForEntity(e, angles);
        AnglesToAxis(angles, local.axis);
        MatrixTransformVectorCols(BRUSH_ENT(b)->origin, local.axis, local.origin);
        VectorSubtract(BRUSH_ENT(b)->origin, local.origin, local.origin);
        OrientationConcatenate(&local, &g_qeglobals.d_orient, &combined);
        orient = &combined;
        writeUV = false;
    }
    else
        orient = &g_qeglobals.d_orient;
    fprintf(file, "\t{\r\n");
    fprintf(file, "\t\tstring $strPolyInfo[];\r\n");
    if (merge)
    {
        fprintf(file, "\t\tstring $strPolyList[];\r\n");
        fprintf(file, "\t\tstring $strBrush[];\r\n\r\n");
    }
    int written = 0;
    for (int i = 0; i < b->faceCount; i++)
    {
        if (Face_WriteMaya(&b->faces[i], &b->def->faces[i], orient, file, writeUV, scale, b3))
        {
            if (merge)
                fprintf(file, "\t\t$strPolyList[%d] = $strPolyInfo[0];\r\n", written);
            written++;
        }
    }
    if (BRUSH_ENT(b)->eclass->fixedsize)
    {
        // a small arrow marker at the entity origin
        fprintf(file, "\t\t$strPolyInfo = `polyCreateFacet -ch off -tx 1 -s 1");
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0] + 32.0f, BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2]);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2] + 8.0f);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1] - 8.0f, BRUSH_ENT(b)->origin[2]);
        fprintf(file, "`;\r\n");
        fprintf(file, "\t$strPolyList[size($strPolyList)] = $strPolyInfo[0];\r\n");
        fprintf(file, "\t\t$strPolyInfo = `polyCreateFacet -ch off -tx 1 -s 1");
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0] + 32.0f, BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2]);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1] + 8.0f, BRUSH_ENT(b)->origin[2]);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2] + 8.0f);
        fprintf(file, "`;\r\n");
        fprintf(file, "\t$strPolyList[size($strPolyList)] = $strPolyInfo[0];\r\n");
        fprintf(file, "\t\t$strPolyInfo = `polyCreateFacet -ch off -tx 1 -s 1");
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0] + 32.0f, BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2]);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2] - 8.0f);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1] + 8.0f, BRUSH_ENT(b)->origin[2]);
        fprintf(file, "`;\r\n");
        fprintf(file, "\t$strPolyList[size($strPolyList)] = $strPolyInfo[0];\r\n");
        fprintf(file, "\t\t$strPolyInfo = `polyCreateFacet -ch off -tx 1 -s 1");
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0] + 32.0f, BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2]);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1] - 8.0f, BRUSH_ENT(b)->origin[2]);
        fprintf(file, " -p %f %f %f", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2] - 8.0f);
        fprintf(file, "`;\r\n");
        fprintf(file, "\t$strPolyList[size($strPolyList)] = $strPolyInfo[0];\r\n");
    }
    if (merge)
    {
        fprintf(file, "\t\tif (size ($strPolyList) > 1)\r\n");
        fprintf(file, "\t\t\t$strBrush = `polyUnite -ch 0 ($strPolyList)`;\r\n");
        fprintf(file, "\t\telse\r\n");
        fprintf(file, "\t\t\t$strBrush[0] = $strPolyList[0];\r\n");
        fprintf(file, "\t\tpolyMergeVertex -d 0.01 -ch 0 $strBrush[0];\r\n");
        fprintf(file, "\t\tparent $strBrush[0] $strGroups[$iCurGroup];\r\n");
        if (BRUSH_ENT(b)->eclass->fixedsize)
        {
            fprintf(file, "\t\tmove -x %f -y %f -z %f (($strBrush[0]) + \".scalePivot\") (($strBrush[0]) + \".rotatePivot\");\r\n", BRUSH_ENT(b)->origin[0], BRUSH_ENT(b)->origin[1], BRUSH_ENT(b)->origin[2]);
            if (HasKey(BRUSH_ENT(b), "angles", 0))
                fprintf(file, "\t\trotate -os %f %f %f ($strBrush[0]);\r\n", angles[2], angles[0], angles[1]);
        }
    }
    else
        fprintf(file, "\t\tparent $strPolyList $strGroups[$iCurGroup];\r\n");
    g_qeglobals.d_mayaExportCount++;
    fprintf(file, "\t}\r\n");
    fprintf(file, "\tprogressWindow -edit -s 1;\r\n");
    fprintf(file, "\tprogressWindow -edit -st \"%d of %d objects\";\r\n", g_qeglobals.d_mayaExportCount, g_qeglobals.d_mayaExportTotal);
}

#line 2610
void Brush_InvalidateVis(brush_t *b)
{
    assert(b);
    assert(b->def);
    if (b->faces)
    {
        FaceRender_FreeArray(b, b->faces, 0);
        b->faces = NULL;
        b->faceCount = 0;
    }
    if (b->patch)
        Patch_InvalidateVis(b->patch);
    b->version = b->def->version - 1;
}

void Brush_SnapToGrid(brushdef_t *b)
{
    int i, j;
    Brush_RemoveEmptyFaces(b);
    if (b->faceCount < 4)
    {
        Warning("Brush_SnapToGrid: Removing brush with no faces\n");
        BrushDef_Free(b);
        return;
    }
    if (b->owner && b->owner->eclass->fixedsize)
    {
        vec3_t snapped, move;
        for (i = 0; i < 3; i++)
            snapped[i] = floor(b->owner->origin[i] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
        VectorSubtract(snapped, b->owner->origin, move);
        Brush_Move(b, move, true);
        return;
    }
    brushdef_t *saved = Brush_Clone(b);
    for (i = 0; i < b->faceCount; i++)
    {
        face_t *f = &b->faces[i];
        const winding_t *w = f->w;
        for (j = 0; j < 3; j++)
        {
            f->planepts[j][0] = floor(w->points[j][0] / g_qeglobals.d_gridsize + 0.5f) * g_qeglobals.d_gridsize;
            f->planepts[j][1] = floor(w->points[j][1] / g_qeglobals.d_gridsize + 0.5f) * g_qeglobals.d_gridsize;
            f->planepts[j][2] = floor(w->points[j][2] / g_qeglobals.d_gridsize + 0.5f) * g_qeglobals.d_gridsize;
        }
    }
    BrushDef_Build(b, true, true);




    for (i = 0; i < 3; i++)
    {
        if (b->maxs[i] - b->mins[i] < 1.0f)
        {
            Sys_Printf("WARNING: Snapped brush is smaller than 1 unit, restoring original brush\n");
            face_t *faces = b->faces;
            b->faces = saved->faces;
            saved->faces = faces;
            BrushDef_Build(b, true, true);




            BrushDef_Free(saved);
            return;
        }
    }
    BrushDef_Free(saved);
}

// 0x0045b260 (164 B): rotate every face plane point of a def about origin by Euler angles
void Brush_RotateFacePlanepts(brushdef_t *b, const float *rot, const float *origin)
{
    for (int i = 0; i < b->faceCount; i++)
    {
        face_t *f = &b->faces[i];
        for (int j = 0; j < 3; j++)
            VectorRotateAroundOrigin(f->planepts[j], rot, origin, f->planepts[j]);
    }
}

// 0x0045b310 (260 B): build a solid brush from drag corners
#line 2712
void Brush_Build(brushdef_t *b, const vec3_t mins, const vec3_t maxs)
{
    assert(b);
    assert(b->owner);
    assert(b->owner->eclass);
    Brush_InitSolid(b, mins, maxs, b->owner->eclass);
    BrushDef_Build(b, true, false);



}

// 0x0045b420 (517 B): reload the model of a model brush; true when the brush is usable
bool Brush_LoadModel(brush_t *b)
{
    if (b->owner->version == BRUSH_ENT(b)->version && (b->owner->modelInst || b->owner->prefab))
    {
#line 2733
        assert(!b->def->modelFailed);
        return true;
    }
    if (b->def->modelFailed)
        return false;
    b->def->modelFailed = true;
    entityInst_t *owner = b->owner;
    Entity_FreePrefab(owner);
    if (owner->modelInst)
    {
        re.Editor_RemoveModelInst(owner->modelInst);
        owner->modelInst = NULL;
    }
#line 2743
    assert(b->owner->def == b->def->owner);
    entity_t *ownerDef = b->def->owner;
    eclass_t *e = ownerDef->modelClass;
    if (!e)
    {
        if (Eclass_hasModel(ownerDef->eclass))
            e = ownerDef->eclass;
        else
        {
            if (ownerDef->eclass->fixedsize)
            {
                const char *modelName = ValueForKey(ownerDef->epairs, "model");
#line 2757
                brush_assert1(modelName);
                if (modelName[0])
                    e = Eclass_ForModel(modelName, ownerDef);
            }
        }
    }
    if (e)
    {
#line 2764
        assert(ownerDef->modelClass == e);
        Entity_RebuildBounds(ownerDef);
        SetupModelInst(b->owner);
        if (b->owner->modelInst || b->owner->prefab)
            b->def->modelFailed = false;
    }
    return !b->def->modelFailed;
}

bool Brush_IsInSelectedList(brush_t *b)
{
    for (brush_t *p = selected_brushes.next; p != &selected_brushes; p = p->next)
    {
        if (p == b)
            return true;
    }
    return false;
}




// 0x0045b660 (467 B): draw a brush list of one entity under that entity's orientation
void DrawEntityBrushes(entity_t *e, brush_t *head, int viewType, int a3, int a4, const unsigned int *defaultColor, bool fixedColor)
{
    orientation_t saved = g_qeglobals.d_orient;
    orientation_t local;
    Entity_GetOrientation(e, &local);
    OrientationConcatenate(&local, &saved, &g_qeglobals.d_orient);
    CXYWnd *xyWnd;
    CCamWnd *cam;
    unsigned int color;
    if (viewType < 0)
    {
        cam = g_pParentWnd->m_pCamWnd;
        xyWnd = NULL;
        cam->Cam_SetupClipPlanes();
        color = *defaultColor;
    }
    else
    {
        cam = NULL;
        xyWnd = g_pParentWnd->m_pActiveXY;
        xyWnd->SetupCullPlanes();
        if (fixedColor)
            re.ColorToBytes(g_qeglobals.d_savedinfo.colors[10], &color);
    }
    for (brush_t *b = head->next; b != head; b = b->next)
    {
        if (cam)
        {
            if (cam->CullBrush(b))
                continue;
        }
        else
        {
#line 2826
            brush_assert1(xyWnd);
            if (xyWnd->IsBrushInView(b))
                continue;
            if (!fixedColor)
                Cam_BrushColor2d(b, &color);
        }
        if (FilterBrush(b))
            continue;
        DrawBrush(b, viewType, 0, a3, 0, a4, &color, 1, fixedColor);
    }
    g_qeglobals.d_orient = saved;
    if (cam)
        cam->Cam_SetupClipPlanes();
    else
        xyWnd->SetupCullPlanes();
}

void DrawOriginBox(brush_t *b, const vec3_t origin, const vec3_t mins, const vec3_t maxs, int width)
{
    float color[4];
    float pts[8][4];
    unsigned int packed;
    GfxPointVertex verts[256];
    int vertCount;

    color[0] = 0.0f;
    color[1] = 0.0f;
    color[2] = 1.0f;
    color[3] = 1.0f;
    Brush_GetEntityLineColor(b->def, color, color);
    re.ColorToBytes(color, &packed);

    VectorSet(pts[0], mins[0], origin[1], origin[2]);
    VectorSet(pts[1], maxs[0], origin[1], origin[2]);
    vertCount = 0;
    vertCount = R_Add3DLine(verts, pts[0], pts[1], &packed, width, vertCount, 256);
    VectorSet(pts[0], origin[0], mins[1], origin[2]);
    VectorSet(pts[1], origin[0], maxs[1], origin[2]);
    vertCount = R_Add3DLine(verts, pts[0], pts[1], &packed, width, vertCount, 256);
    VectorSet(pts[0], origin[0], origin[1], mins[2]);
    VectorSet(pts[1], origin[0], origin[1], maxs[2]);
    vertCount = R_Add3DLine(verts, pts[0], pts[1], &packed, width, vertCount, 256);

    VectorSet(pts[0], mins[0], mins[1], mins[2]);
    VectorSet(pts[1], maxs[0], mins[1], mins[2]);
    VectorSet(pts[2], mins[0], maxs[1], mins[2]);
    VectorSet(pts[3], maxs[0], maxs[1], mins[2]);
    VectorSet(pts[4], mins[0], mins[1], maxs[2]);
    VectorSet(pts[5], maxs[0], mins[1], maxs[2]);
    VectorSet(pts[6], mins[0], maxs[1], maxs[2]);
    VectorSet(pts[7], maxs[0], maxs[1], maxs[2]);
    vertCount = R_Add3DLine(verts, pts[0], pts[1], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[0], pts[2], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[0], pts[4], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[1], pts[3], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[1], pts[5], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[2], pts[3], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[2], pts[6], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[3], pts[7], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[4], pts[5], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[4], pts[6], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[5], pts[7], &packed, width, vertCount, 256);
    vertCount = R_Add3DLine(verts, pts[6], pts[7], &packed, width, vertCount, 256);

#line 2919
    brush_assert1(b->owner->def == b->def->owner);
    entity_t *e = b->owner->def;
    if ((g_PrefsDlg.m_nEntityShowState & 0x1000) && !(e->eclass->nShowFlags & 0x10))
    {
        re.ColorToBytes(e->eclass->color, &packed);
        vec3_t defMins, defMaxs;
        VectorCopy(b->def->mins, defMins);
        VectorCopy(b->def->maxs, defMaxs);
        VectorSet(pts[0], defMins[0], defMins[1], defMins[2]);
        VectorSet(pts[1], defMaxs[0], defMins[1], defMins[2]);
        VectorSet(pts[2], defMins[0], defMaxs[1], defMins[2]);
        VectorSet(pts[3], defMaxs[0], defMaxs[1], defMins[2]);
        VectorSet(pts[4], defMins[0], defMins[1], defMaxs[2]);
        VectorSet(pts[5], defMaxs[0], defMins[1], defMaxs[2]);
        VectorSet(pts[6], defMins[0], defMaxs[1], defMaxs[2]);
        VectorSet(pts[7], defMaxs[0], defMaxs[1], defMaxs[2]);
        vertCount = R_Add3DLine(verts, pts[0], pts[1], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[0], pts[2], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[0], pts[4], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[1], pts[3], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[1], pts[5], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[2], pts[3], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[2], pts[6], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[3], pts[7], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[4], pts[5], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[4], pts[6], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[5], pts[7], &packed, width, vertCount, 256);
        vertCount = R_Add3DLine(verts, pts[6], pts[7], &packed, width, vertCount, 256);
    }
    if (vertCount)
        re.AddLines(vertCount / 2, width, verts);
}





float groupColors[16][4] =
{
    { 1.0f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 1.0f, 1.0f },
    { 0.0f, 1.0f, 0.0f, 1.0f },
    { 1.0f, 1.0f, 0.0f, 1.0f },
    { 0.0f, 1.0f, 1.0f, 1.0f },
    { 1.0f, 0.0f, 1.0f, 1.0f },
    { 1.0f, 0.75f, 0.75f, 1.0f },
    { 0.3f, 0.6f, 1.0f, 1.0f },
    { 0.6f, 1.0f, 0.6f, 1.0f },
    { 0.4f, 0.0f, 0.0f, 1.0f },
    { 0.0f, 0.0f, 0.5f, 1.0f },
    { 0.0f, 0.5f, 0.0f, 1.0f },
    { 0.6f, 0.4f, 0.0f, 1.0f },
    { 0.0f, 0.5f, 0.5f, 1.0f },
    { 0.5f, 0.0f, 0.5f, 1.0f },
    { 0.65f, 0.65f, 0.65f, 1.0f }
};
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))


bool DrawModels_Decorations(brush_t *b, int a2, int a3, int a4, int mode, int width, int a6, bool a7)
{
    if (b->def->modelFailed)
        return false;
    if (!((b->owner->def)->eclass->nShowFlags & 0x10))
    {
        if (g_PrefsDlg.m_nEntityShowState == 0x1000)
            return false;
        if ((g_PrefsDlg.m_nEntityShowState & 0x100) && !Brush_IsInSelectedList(b))
            return false;
    }
    if (!Brush_LoadModel(b))
    {
#line 2981
        assert(b->def->modelFailed);
        return false;
    }
    SetupModelInst(b->owner);
    if (b->owner->modelInst)
        re.Editor_SkinModelInst(b->owner->modelInst, a4, mode, mode == 0x1e ? a6 : 0);
    if (b->owner->prefab)
        DrawEntityBrushes(b->owner->def, &b->owner->prefab->brushes, a2, a3, mode, (const unsigned int *)a6, a7);
#line 2996
    brush_assert1(b->owner->def == b->def->owner);
    entity_t *e = b->owner->def;
    vec3_t mins, maxs, origin;
    if (e->eclass->nShowFlags & 8)
    {
        int size = (int)g_PrefsDlg.m_fModelOrgSize;
        mins[0] = -size;
        mins[1] = -size;
        mins[2] = -size;
        maxs[0] = size;
        maxs[1] = size;
        maxs[2] = size;
    }
    else
    {
        VectorCopy(e->eclass->mins, mins);
        VectorCopy(e->eclass->maxs, maxs);
    }
    VectorCopy(e->origin, origin);
    VectorAdd(origin, mins, mins);
    VectorAdd(origin, maxs, maxs);
    if (HasKey(e, g_PrefsDlg.m_strScriptGroup, 0))
    {
        unsigned int packed;
        float xyz[8][4];
        vec3_t normals[4];
        vec2_t st[4];
        unsigned char colors[4][4];
        unsigned short indices[6];
        int colorIndex = atoi(ValueForKey(e->epairs, g_PrefsDlg.m_strScriptGroup)) % ARRAY_COUNT(groupColors);
        if (colorIndex < 0)
            colorIndex += ARRAY_COUNT(groupColors);
#line 3023
        brush_assert1(colorIndex >= 0 && colorIndex < ARRAY_COUNT( groupColors ));
        re.ColorToBytes(groupColors[colorIndex], &packed);
        Vector4Set(xyz[0], mins[0] - 8.0f, (maxs[1] + mins[1]) * 0.5, mins[2], 1.0f);
        Vector4Set(xyz[1], (maxs[0] + mins[0]) * 0.5, maxs[1] + 8.0f, mins[2], 1.0f);
        Vector4Set(xyz[2], maxs[0] + 8.0f, (maxs[1] + mins[1]) * 0.5, mins[2], 1.0f);
        Vector4Set(xyz[3], (maxs[0] + mins[0]) * 0.5, mins[1] - 8.0f, mins[2], 1.0f);
        VectorSet(normals[0], 0.0f, 0.0f, 1.0f);
        VectorSet(normals[1], 0.0f, 0.0f, 1.0f);
        VectorSet(normals[2], 0.0f, 0.0f, 1.0f);
        VectorSet(normals[3], 0.0f, 0.0f, 1.0f);
        st[0][0] = 0.0f;
        st[0][1] = 0.0f;
        st[1][0] = 0.0f;
        st[1][1] = 0.0f;
        st[2][0] = 0.0f;
        st[2][1] = 0.0f;
        st[3][0] = 0.0f;
        st[3][1] = 0.0f;
        Byte4Copy((unsigned char *)&packed, colors[0]);
        Byte4Copy((unsigned char *)&packed, colors[1]);
        Byte4Copy((unsigned char *)&packed, colors[2]);
        Byte4Copy((unsigned char *)&packed, colors[3]);
        indices[0] = 3;
        indices[1] = 0;
        indices[2] = 2;
        indices[3] = 2;
        indices[4] = 0;
        indices[5] = 1;
        re.DrawTris(g_qeglobals.d_white, 3, 6, indices, 4, xyz, normals, (const unsigned int *)colors, st);
    }
    DrawOriginBox(b, origin, mins, maxs, width);
    return true;
}

// ---- 0x45d7f0




// 0x0045c420 (647 B): arrow marking the direction of an entity with "angles"; a2 = view type, a3 = packed color pointer
// owner is never read; the compiler drops the argument, but the caller's registers still depend on it
void Brush_DrawFacingAngle(brush_t *b, int viewType, const unsigned int *colorArg, entityInst_t *owner)
{
    if (b->owner == NULL || b->owner == world_entity)
        return;
#line 3087
    assert(b->owner->def == b->def->owner);
    entity_t *e = BRUSH_ENT(b);
    if (!HasKey(e, "angles", 0))
        return;
    // the first brush def of the entity at +0xc (list head view not named yet)
    if (!(e->eclass->fixedsize != 0 || b->def == e->brushes.onext) || (e->eclass->nShowFlags & 0x10) != 0)
        return;
    vec3_t angles;
    GetAnglesForEntity(e, angles);
    orientation_t orient;
    AnglesToAxis(angles, orient.axis);
    Vec3Avg(BRUSH_ENT(b)->eclass->mins, BRUSH_ENT(b)->eclass->maxs, orient.origin);
    VectorAdd(orient.origin, BRUSH_ENT(b)->origin, orient.origin);
    vec3_t base, tip, p3, p4, pos;
    VectorClear(pos);
    float len = (b->def->maxs[0] - b->def->mins[0]) * 0.5f;
    OrientationPosToWorld(&orient, pos, base);
    pos[0] = len * 1.624f;
    pos[1] = 0;
    pos[2] = 0;
    OrientationPosToWorld(&orient, pos, tip);
    float x = len * 1.278f;
    pos[0] = x;
    pos[1] = len * 0.346f;
    pos[2] = 0;
    OrientationPosToWorld(&orient, pos, p3);
    pos[0] = x;
    pos[1] = len * -0.346f;
    pos[2] = 0;
    OrientationPosToWorld(&orient, pos, p4);
    unsigned int color;
    if (viewType == -1)
        re.ColorToBytes(colorMdGrey, &color);
    else
        color = *colorArg;
    GfxPointVertex verts[6];
    int n = R_Add3DLine(verts, base, tip, &color, 2, 0, 6);
    n = R_Add3DLine(verts, tip, p3, &color, 2, n, 6);
    if (viewType == -1)
        re.ColorToBytes(colorWhite, &color);
    n = R_Add3DLine(verts, tip, p4, &color, 2, n, 6);
    if (n)
        re.AddLines(n / 2, 2, verts);
}

void ScriptGroup_AssignNextNumber()
{
    char buf[16];
    int maxGroup = -1;
    for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    {
        if (!b->owner || b->owner == world_entity)
            continue;
#line 3153
        assert(b->owner->def == b->def->owner);
        entity_t *e = b->owner->def;
        if (!HasKey(e, g_PrefsDlg.m_strScriptGroup, 0))
            continue;
        char *group = ValueForKey(e->epairs, g_PrefsDlg.m_strScriptGroup);
#line 3158
        brush_assert1(group);
        if (*group)
        {
            int n = atoi(group);
            if (maxGroup < n)
                maxGroup = n;
        }
    }
    itoa(maxGroup + 1, buf, 10);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->owner || b->owner == world_entity)
            continue;
#line 3173
        assert(b->owner->def == b->def->owner);
        SetKeyValue(b->owner->def, g_PrefsDlg.m_strScriptGroup, buf);
    }
}




void Select_ClearScriptGroup()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->owner || b->owner == world_entity)
            continue;
#line 3189
        assert(b->owner->def == b->def->owner);
        entity_t *e = b->owner->def;
        const char *key = g_PrefsDlg.m_strScriptGroup;
        if (HasKey(e, key, 0))
        {
            DeleteKey(e, key);


        }
    }
}



// 0x0045c950: prints the 2D distance between consecutive selected entities
void Get_DistanceBetweenEnts()
{
    bool first = true;
    vec3_t last;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->owner || b->owner == world_entity)
            continue;
        entity_t *e = b->def->owner;
        float *org = e->origin;
        vec3_t cur;
        cur[0] = org[0];
        cur[1] = org[1];
        if (!first)
        {
            float d[2];
            d[0] = cur[0] - last[0];
            d[1] = cur[1] - last[1];
            float len = d[1] * d[1] + d[0] * d[0];
            Sys_Printf("Distance between entities: %f\n", (float)sqrt(len));
        }
        else
            first = false;
        last[0] = cur[0];
        last[1] = cur[1];
    }
}

// 0x0045ca10 (631 B): add every active brush whose entity has the same value of the selection key
void SelectedAssociated()
{
    CString value;
    if (selected_brushes.next == &selected_brushes)
        return;
    Select_ResetMode();
    bool found;
    do
    {
        found = false;
        for (brush_t *brush = selected_brushes.next; brush != &selected_brushes; brush = brush->next)
        {
#line 3247
            assert(brush->def->owner == brush->owner->def);
            entity_t *def = brush->def->owner;
            if (!HasKey(def, g_PrefsDlg.m_strScriptGroup, (int)def->eclass)) // stand-in: HasKey never reads the last argument, retail still loads it
                continue;
            value = ValueForKey(def->epairs, g_PrefsDlg.m_strScriptGroup);
            brush_t *next;
            for (brush_t *match = active_brushes.next; match != &active_brushes; match = next)
            {
                next = match->next;
                if (match->owner == NULL || match->owner == world_entity || match->hiddenBrush != 0)
                    continue;
                if (BrushDef_IsFiltered(match->def))
                    continue;
#line 3262
                assert(match->def->owner == match->owner->def);
                entityInst_t *owner = match->owner;
                if (KeyValueEquals(owner->def, g_PrefsDlg.m_strScriptGroup, value))
                {
                    Brush_RemoveFromList(match);
                    Brush_AddToList(match, &selected_brushes);
                    found = true;
                }
            }
        }
    } while (found);
    g_nUpdateBits = -1;
}

void OverbrightShift(float delta)
{
    char buf[32];
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
#line 3294
        assert(b->owner->def == b->def->owner);
        entity_t *e = b->owner->def;
        if (e->eclass->fixedsize && !stricmp(e->eclass->name, "light"))
        {
            float v = atof(ValueForKey(e->epairs, "overbrightShift"));
            v += delta;
            if (v > 1.0f)
                v = 1.0f;
            else if (v < 0.0f)
                v = 0.0f;
            sprintf(buf, "%f", v);
            SetKeyValue(e, "overbrightShift", buf);
        }
    }
}

void Select_ScaleLights(float scale)
{
    char buf[32];
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
#line 3323
        assert(b->owner->def == b->def->owner);
        entity_t *e = b->owner->def;
        if (e->eclass->fixedsize)
        {
            if (!stricmp(e->eclass->name, "light"))
            {
                float v = atof(ValueForKey(e->epairs, "light"));
                if (v == 0.0f)
                    v = 300.0f;
                v *= scale;
                if (v < 0.0f)
                    v = 0.0f;
                sprintf(buf, "%f", v);
                SetKeyValue(e, "light", buf);
            }
            else
            {
                float v = atof(ValueForKey(e->epairs, "radius"));
                if (v == 0.0f)
                    v = 256.0f;
                v *= scale;
                if (v < 0.0f)
                    v = 0.0f;
                sprintf(buf, "%f", v);
                SetKeyValue(e, "radius", buf);
            }
        }
    }
}

void Light_Height(float scale)
{
    char buf[32];
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
#line 3362
        assert(b->owner->def == b->def->owner);
        entity_t *e = b->owner->def;
        if (e->eclass->fixedsize && (e->eclass->nShowFlags & 0x40))
        {
            float v = atof(ValueForKey(e->epairs, "height"));
            if (v == 0.0f)
                v = 128.0f;
            v *= scale;
            if (v < 0.0f)
                v = 0.0f;
            sprintf(buf, "%f", v);
            SetKeyValue(e, "height", buf);
        }
    }
}

bool Brush_GetEntityLineColor(const brushdef_t *b, float *color, const float *defaultColor)
{
    if (!stricmp(b->owner->eclass->name, "worldspawn"))
        return false;
    char *colorString = ValueForKey(b->owner->epairs, "_color");
#line 3399
    assert(colorString);
    vec3_t c;
    if (sscanf(colorString, "%f %f %f", &c[0], &c[1], &c[2]) == 3)
    {
        color[0] = c[0];
        color[1] = c[1];
        color[2] = c[2];
        color[3] = defaultColor[3];
        return true;
    }
    if (!strncmp(b->owner->eclass->name, "actor", 5))
    {
        if (atoi(ValueForKey(b->owner->epairs, "spawnflags")))
        {
            color[0] = b->owner->eclass->color[0];
            color[1] = 0.8f;
        }
        else
        {
            color[0] = b->owner->eclass->color[0];
            color[1] = b->owner->eclass->color[1];
        }
        color[2] = b->owner->eclass->color[2];
        color[3] = b->owner->eclass->color[3];
        return true;
    }
    if ((b->owner->eclass->nShowFlags & 0x20) && !strncmp(b->owner->eclass->name, "node_path", 9))
    {
        entity_t *e = b->owner;
        if (HasKey(e, "targetname", 0))
        {
            const char *targetname = ValueForKey(e->epairs, "targetname");
            if (strncmp(targetname, "auto", 4))
            {
                color[1] = 1.0f;
                color[3] = 1.0f;
                color[0] = 0.0f;
                color[2] = 0.0f;
                return true;
            }
        }
    }
    return false;
}

void Brush_AccumulateWorldBounds(const brushdef_t *b, const orientation_t *or, vec3_t mins, vec3_t maxs)
{
    vec3_t xyz;
#line 3457
    assert(b);
    assert(or);
    assert(mins);
    assert(maxs);
    for (int i = 0; i < b->faceCount; i++)
    {
        winding_t *w = b->faces[i].w;
        if (!w)
            continue;
        for (int j = 0; j < w->pointCount; j++)
        {
            OrientationPosToWorld(or, w->points[j], xyz);
            if (xyz[0] < mins[0])
                mins[0] = xyz[0];
            if (xyz[0] > maxs[0])
                maxs[0] = xyz[0];
            if (xyz[1] < mins[1])
                mins[1] = xyz[1];
            if (xyz[1] > maxs[1])
                maxs[1] = xyz[1];
            if (xyz[2] < mins[2])
                mins[2] = xyz[2];
            if (xyz[2] > maxs[2])
                maxs[2] = xyz[2];
        }
    }
}








// Q3 Brush_Move shape

// 0x0045d450 (928 B): draw the faces of one brush in the 2D views or as surfaces; a3 = view type
void Brush_DrawFaces(brush_t *b, const vec3_t offset, int a3, int a4, int a5, int a6, int a7)
{
    GfxPointVertex verts[0x154a];
#line 3489
    assert(b->owner->def == b->def->owner);
    entity_t *e = b->owner->def;
    int vertCount = 0;
    for (int i = 0; i < b->def->faceCount; i++)
    {
        face_t *f = &b->def->faces[i];
        if (f->w == NULL)
            continue;
        faceRender_t *fr = &b->faces[i];
        const char *name = f->texdef[g_qeglobals.activeMaterial].radMat->name;
        if ((g_qeglobals.d_savedinfo.exclude & 0x2000) && (strstr(name, "caulk") || strstr(name, "nodraw_decal")))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude & 0x8000000) && strstr(name, "sky"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude & 0x80000000) && strstr(name, "mantle"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x200) && strstr(name, "bcs"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x800) && strstr(name, "escort"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x1000) && strstr(name, "kill"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x2000) && strstr(name, "spawner_trigger"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x4000) && strstr(name, "stopspawn"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x8000) && strstr(name, "aitrig"))
            continue;
        if ((g_qeglobals.d_savedinfo.exclude2 & 0x10000) && strstr(name, "ambient"))
            continue;
        if (g_PrefsDlg.m_bDrawToggle && (f->texdef[g_qeglobals.activeMaterial].radMat->materialFlags & 2))
            continue;
        if (a5 == 0x1e)
        {
            if (e->eclass->fixedsize)
                vertCount = DrawShadedWireframe(f, (const orientation_t *)offset, b->def->hasSurfFlag2 ? -1 : a3, (const unsigned int *)a6, a7, vertCount, 0x154a, verts);
            else
                vertCount = Face_AddOutline(f, b->def->hasSurfFlag2 ? -1 : a3, (const unsigned int *)a6, a7, vertCount, 0x154a, verts);
        }
        else
        {
            void *matHandle = (void *)a4;
            if (!matHandle)
                matHandle = fr->matHandle;
            re.Editor_AddGeoFace(matHandle, a5, fr->vertCount, fr->vertHandle);
            if (b->def->hasSurfFlag2)
                re.Editor_AddGeoBackFace(matHandle, a5, fr->vertCount, fr->vertHandle);
        }
    }
    if (vertCount)
        re.AddLines(vertCount / 2, a7, verts);
}

void DrawBrush(brush_t *b, int viewType, int a3, int a4, int a5, int a6, const unsigned int *color, int a8, bool a9)
{
    orientation_t orient;
    vec3_t angles;

    if (b->hiddenBrush)
        return;
    if (b->patch)
    {
        if (a6 == 0x1e)
        {
            if (viewType == 2 || viewType == 1 || viewType == 0)
                DrawPatchesWireframeGrid(b->patch, color, a8);
            else
                Patch_Fill_Emit(b->patch);
        }
        else
        {
            Patch_Draw(b->patch, (void *)a5, a6, a9);
        }
        return;
    }
    Brush_SyncVersion(b);
#line 3617
    assert(b->owner->def == b->def->owner);
    entity_t *e = b->owner->def;
    if (e->eclass->fixedsize)
    {
        if (a9 || (!(g_qeglobals.d_savedinfo.exclude & 0x4000) && (e->eclass->nShowFlags & 2)))
            Brush_DrawFacingAngle(b, viewType, color, b->owner);
        if (!b->def->modelFailed)
        {
            if (DrawModels_Decorations(b, viewType, (g_PrefsDlg.m_nEntityShowState & 1) ? 0x1e : a4, a5, a6, a8, (int)color, a9))
                return;
        }
        GetAnglesForEntity(e, angles);
        AnglesToAxis(angles, orient.axis);
        MatrixTransformVectorCols(e->origin, orient.axis, orient.origin);
        VectorSubtract(e->origin, orient.origin, orient.origin);
    }
    Brush_DrawFaces(b, orient.origin, viewType, a3, a4, (int)color, a8);
}

// 0x0045e070: refreshes every brush def of every entity in the list

// 0x0045d9a0 (709 B): outline of one face as line vertices, skipping faces turned away from the view
int Face_AddOutline(face_t *face, int viewType, const unsigned int *lineColor, int width, int vertCount, int vertLimit, GfxPointVertex *verts)
{
#line 3648
    assert(face);
    assert(face->w);
    assert(lineColor);
    assert(verts);
    assertMsg((vertLimit > 0), "(vertLimit) = %i", vertLimit);
    assertMsg((vertCount >= 0 && vertCount <= vertLimit), "(vertCount) = %i", vertCount);
    vec3_t dir;
    if (viewType == 2)
    {
        OrientationDirToWorld(&g_qeglobals.d_orient, face->plane.normal, dir);
        if (dir[2] <= 0.0f)
            return vertCount;
    }
    else if (viewType == 1)
    {
        OrientationDirToWorld(&g_qeglobals.d_orient, face->plane.normal, dir);
        if (dir[1] <= 0.0f)
            return vertCount;
    }
    else if (viewType == 0)
    {
        OrientationDirToWorld(&g_qeglobals.d_orient, face->plane.normal, dir);
        if (dir[0] <= 0.0f)
            return vertCount;
    }
    winding_t *w = face->w;
    int prev = w->pointCount - 1;
    for (int i = 0; i < w->pointCount; i++)
    {
        vertCount = R_Add3DLine(verts, w->points[prev], w->points[i], lineColor, width, vertCount, vertLimit);
        prev = i;
    }
    return vertCount;
}

// 0x0045dc70 (~700 B): like the outline above but moves each point by the entity orientation first
int DrawShadedWireframe(face_t *face, const orientation_t *orient, int viewType, const unsigned int *lineColor, int width, int vertCount, int vertLimit, GfxPointVertex *verts)
{
#line 3689
    assert(face);
    assert(lineColor);
    assert(verts);
    assert(vertLimit > 0);
    assertMsg((vertCount >= 0 && vertCount <= vertLimit), "(vertCount) = %i", vertCount);
    vec3_t dir;
    if (viewType == 2)
    {
        OrientationDirToWorld(orient, face->plane.normal, dir);
        if (dir[2] <= 0.0f)
            return vertCount;
    }
    else if (viewType == 1)
    {
        OrientationDirToWorld(orient, face->plane.normal, dir);
        if (dir[1] <= 0.0f)
            return vertCount;
    }
    else if (viewType == 0)
    {
        OrientationDirToWorld(orient, face->plane.normal, dir);
        if (dir[0] <= 0.0f)
            return vertCount;
    }
    winding_t *w = face->w;
    vec3_t prev, cur;
    OrientationPosToWorld(orient, w->points[w->pointCount - 1], cur);
    for (int i = 0; i < w->pointCount; i++)
    {
        prev[0] = cur[0];
        prev[1] = cur[1];
        prev[2] = cur[2];
        OrientationPosToWorld(orient, w->points[i], cur);
        vertCount = R_Add3DLine(verts, prev, cur, lineColor, width, vertCount, vertLimit);
    }
    return vertCount;
}

void Face_AddTriangles(int *vertCount, face_t *face, const unsigned int *color, int *indexCount, int maxIndices, unsigned short *indices,
                  int maxVerts, float (*xyzw)[4], float (*normal)[3], unsigned int *colors, float (*st)[2])
{
    winding_t *w = face->w;
    if (!w)
        return;
    if (*vertCount + w->pointCount > maxVerts || w->pointCount * 3 - 6 + *indexCount > maxIndices)
    {
        re.DrawTris(g_qeglobals.d_white, 3, *indexCount, indices, *vertCount, xyzw, normal, colors, st);
        *indexCount = 0;
        *vertCount = 0;
    }
    int i;
    for (i = 0; i < w->pointCount; i++)
    {
        VectorCopy(w->points[i], xyzw[*vertCount + i]);
        xyzw[*vertCount + i][3] = 1.0f;
        VectorCopy(face->plane.normal, normal[*vertCount + i]);
        colors[*vertCount + i] = *color;
        float *uv = st[*vertCount + i];
        uv[0] = 0.0f;
        uv[1] = 0.0f;
    }
    for (i = 2; i < w->pointCount; i++)
    {
        indices[*indexCount] = (unsigned short)*vertCount;
        indices[*indexCount + 1] = (unsigned short)(*vertCount + i - 1);
        indices[*indexCount + 2] = (unsigned short)(*vertCount + i);
        *indexCount += 3;
    }
    *vertCount += w->pointCount;
}

void Brush_UpdateSpecialMaterialFlag_Recurse(entity_t *head)
{
    for (entity_t *e = head->next; e != head; e = e->next)
    {
        for (brushdef_t *b = e->brushes.onext; b != &e->brushes; b = b->onext)
            Brush_UpdateSpecialMaterialFlag(b);
    }
}

// 0x0045e0b0 (222 B): refresh the "has a transparent face" flag of a brush def, or of the entities inside a model
void Brush_UpdateSpecialMaterialFlag(brushdef_t *b)
{
    if (b->patch)
        return;
    if (b->owner->eclass->fixedsize)
    {
        if (b->owner->modelClass)
        {
#line 3787
            assert(b->owner->modelClass->model);
            if (b->owner->modelClass->model->entities.next)
                Brush_UpdateSpecialMaterialFlag_Recurse((entity_t *)&b->owner->modelClass->model->entities);
        }
    }
    else
    {
        b->hasSurfFlag2 = 0;
        if (g_PrefsDlg.m_bDrawToggle)
        {
            for (int i = 0; i < b->faceCount; i++)
            {
                if (b->faces[i].texdef[g_qeglobals.activeMaterial].radMat->materialFlags & 2)
                {
                    b->hasSurfFlag2 = 1;
                    return;
                }
            }
        }
    }
}

void Brush_Move(brushdef_t *b, const vec3_t move, bool bSnap)
{
    int i, j;
    face_t *f;
    bool lock[2];
    float st[2][3][2];
    lock[0] = g_PrefsDlg.m_bTextureLock != 0;
    lock[1] = g_PrefsDlg.m_bLightmapLock != 0;
    for (i = 0; i < b->faceCount; i++)
    {
        f = &b->faces[i];
        Face_TexLock_Save(f, st);
        for (j = 0; j < 3; j++)
            VectorAdd(f->planepts[j], move, f->planepts[j]);
        Face_LockTexture(f, st, lock);
    }
    BrushDef_Build(b, bSnap, true);




    if (b->patch)
        Patch_Move(b->patch, move);
    entity_t *owner = b->owner;
    if (owner->eclass->fixedsize)
    {
        VectorAdd(owner->origin, move, owner->origin);
        b->owner->version++;
    }
}


void Brush_Print(brushdef_t *b)
{
    for (int i = 0; i < b->faceCount; i += 2)
    {
        face_t *f = &b->faces[i];
        Sys_Printf("Face %i\n", i);
        Sys_Printf("%g %g %g\n", f->planepts[0][0], f->planepts[0][1], f->planepts[0][2]);
        Sys_Printf("%g %g %g\n", f->planepts[1][0], f->planepts[1][1], f->planepts[1][2]);
        Sys_Printf("%g %g %g\n", f->planepts[2][0], f->planepts[2][1], f->planepts[2][2]);
    }
}


// 0x0045e370 (~640 B): Q3 Brush_MakeSidedCone, in place on the selected brush def
void Brush_MakeSidedCone(int sides)
{
    if (sides < 3)
    {
        SendMessageA(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Bad sideCount number");
        return;
    }
    if (!QE_SingleBrush())
    {
        SendMessageA(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Must have a single brush selected");
        return;
    }
    brush_t *b = selected_brushes.next;
    brushdef_t *def = b->def;
    vec3_t mins, maxs, mid;
    float sv, cv;
    VectorCopy(def->mins, mins);
    VectorCopy(def->maxs, maxs);
    float width = 8;
    for (int i = 0; i < 2; i++)
    {
        mid[i] = (maxs[i] + mins[i]) * 0.5f;
        if (maxs[i] - mins[i] > width)
            width = maxs[i] - mins[i];
    }
    width = width / 2;
    Face_FreeArray(def->faces, def->faceCount);
    def->faceCount = sides + 1;
    def->faces = Face_AllocArray(def->faceCount);
    face_t *f = def->faces;
    f->texdef[0] = g_qeglobals.d_texturewin.texdef;
    f->planepts[0][0] = mins[0]; f->planepts[0][1] = mins[1]; f->planepts[0][2] = mins[2];
    f->planepts[1][0] = maxs[0]; f->planepts[1][1] = mins[1]; f->planepts[1][2] = mins[2];
    f->planepts[2][0] = maxs[0]; f->planepts[2][1] = maxs[1]; f->planepts[2][2] = mins[2];
    for (int i = 0; i < sides; i++)
    {
        f++;
        f->texdef[0] = g_qeglobals.d_texturewin.texdef;
        float ang = (float)i * (6.2831855f / (float)sides);
        FastSinCos(ang, &sv, &cv);
        f->planepts[0][0] = (float)floor(cv * width + mid[0] + 0.5f);
        f->planepts[0][1] = (float)floor(sv * width + mid[1] + 0.5f);
        f->planepts[0][2] = mins[2];
        f->planepts[1][0] = mid[0];
        f->planepts[1][1] = mid[1];
        f->planepts[1][2] = maxs[2];
        f->planepts[2][0] = (float)floor(f->planepts[0][0] - sv * width + 0.5f);
        f->planepts[2][1] = (float)floor(cv * width + f->planepts[0][1] + 0.5f);
        f->planepts[2][2] = maxs[2];
    }
    for (int i = 0; i < def->faceCount; i++)
        Face_SetDefaultTexdefs(&def->faces[i], 0, 16.0f);
    BrushDef_Build(def, true, true);




    g_nUpdateBits = -1;
}

// 0x0045e670 (1360 B): Q3 Brush_MakeSidedSphere shape, in place on the selected brush def
// com_math.cpp 0x4893a0, inlined here by the linker









void Brush_MakeSidedSphere(int sides)
{
    int i, j, k;
    vec3_t mins, maxs;
    brush_t *b;
    brushdef_t *def;
    face_t *f;
    vec3_t mid;
    if (sides < 4)
    {
        SendMessageA(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Bad sideCount number");
        return;
    }
    if (!QE_SingleBrush())
    {
        SendMessageA(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Must have a single brush selected");
        return;
    }
    b = selected_brushes.next;
    def = b->def;
    VectorCopy(def->mins, mins);
    VectorCopy(def->maxs, maxs);
    float radius = 8;
    // retail centres only x and y; mid[2] stays unset like the original
    for (i = 0; i < 2; i++)
    {
        mid[i] = (maxs[i] + mins[i]) * 0.5;
        if (maxs[i] - mins[i] > radius)
            radius = maxs[i] - mins[i];
    }
    radius = radius / 2;
    Face_FreeArray(def->faces, def->faceCount);
    def->faceCount = sides * sides;
    def->faces = Face_AllocArray(def->faceCount);
    f = def->faces;
    float t;
    float dt = 6.2831855f / (float)sides;
    for (i = 0; i <= sides - 1; i++)
    {
        for (j = 0; j <= sides - 2; j++)
        {
            t = (float)i * dt;
            f->texdef[0] = g_qeglobals.d_texturewin.texdef;
            SphericalToCartesian(f->planepts[0], radius, t);
            SphericalToCartesian(f->planepts[1], radius, t);
            SphericalToCartesian(f->planepts[2], radius, t + dt);
            for (k = 0; k < 3; k++)
                VectorAdd(f->planepts[k], mid, f->planepts[k]);
            f++;
        }
    }
    for (i = 0; i <= sides - 1; i++)
    {
        t = (float)i * dt;
        f->texdef[0] = g_qeglobals.d_texturewin.texdef;
        SphericalToCartesian(f->planepts[0], radius, t);
        SphericalToCartesian(f->planepts[1], radius, t + dt);
        SphericalToCartesian(f->planepts[2], radius, t + dt);
        for (k = 0; k < 3; k++)
            VectorAdd(f->planepts[k], mid, f->planepts[k]);
        f++;
    }
    for (i = 0; i < def->faceCount; i++)
        Face_SetDefaultTexdefs(&def->faces[i], 0, 16.0f);
    BrushDef_Build(def, true, true);




    g_nUpdateBits = -1;
}

float FloatMod(float a, float b)
{
    return a - (float)floor(a / b) * b;
}


// 0x0045ebf0 (~900 B): Q3 Face_FitTexture; fits the face texture to the bounds of the winding or of the selection
void Texture_Fit(brushdef_t *b, face_t *face, float nHeight, float nWidth, bool useSelection)
{
    winding_t *w;
    vec3_t mins, maxs;
    int i;
    float width, height;
    float rot_width, rot_height;
    float cosv, sinv;
    float min_t, min_s, max_t, max_s;
    float s, t;
    vec3_t vecs[2];
    float coords[4][2];
    texdef_t *td;

    if (nHeight < 1.0f)
        nHeight = 1.0f;
    if (nWidth < 1.0f)
        nWidth = 1.0f;
    ClearBounds(mins, maxs);
    if (useSelection)
        Select_GetFaceBounds(mins, maxs);
    else
    {
        w = face->w;
        if (!w)
            return;
        for (int i = 0; i < w->pointCount; i++)
            AddPointToBounds(w->points[i], mins, maxs);
    }
    td = &face->texdef[g_qeglobals.activeTexdef];
    FastSinCos((float)(td->rotate * 0.017453292f), &sinv, &cosv);
    TextureAxisFromPlane(face->plane.normal, vecs[0], vecs[1]);
    min_s = DotProduct(mins, vecs[0]);
    min_t = DotProduct(mins, vecs[1]);
    max_s = DotProduct(maxs, vecs[0]);
    max_t = DotProduct(maxs, vecs[1]);
    width = max_s - min_s;
    height = max_t - min_t;
    coords[0][0] = min_s;
    coords[0][1] = min_t;
    coords[1][0] = max_s;
    coords[1][1] = min_t;
    coords[2][0] = min_s;
    coords[2][1] = max_t;
    coords[3][0] = max_s;
    coords[3][1] = max_t;
    min_s = min_t = 131072.0f;
    max_s = max_t = -131072.0f;
    for (i = 0; i < 4; i++)
    {
        s = cosv * coords[i][0] - sinv * coords[i][1];
        t = sinv * coords[i][0] + cosv * coords[i][1];
        if (i & 1)
        {
            if (s > max_s)
                max_s = s;
        }
        else if (s < min_s)
            min_s = s;
        if (i < 2)
        {
            if (t < min_t)
                min_t = t;
        }
        else if (t > max_t)
            max_t = t;
    }
    rot_width = max_s - min_s;
    rot_height = max_t - min_t;
    if (rot_width == 0.0f || rot_height == 0.0f)
    {
        Sys_Printf("Cannot fit texture - scale would be 0\n");
        return;
    }
    td->scale[0] = -rot_width / nWidth;
    td->scale[1] = -rot_height / nHeight;
    float ws = nWidth * td->scale[0];
    td->shift[0] = min_s - (float)floor(min_s / ws) * ws;
    float hs = nHeight * td->scale[1];
    td->shift[1] = min_t - (float)floor(min_t / hs) * hs;
}

void BrushDef_FitTexture(brushdef_t *b, float h, float w)
{
    if (b->patch)
    {
        Patch_FitTexturing(b->patch);
        return;
    }
    for (int i = 0; i < b->faceCount; i++)
        Texture_Fit(b, &b->faces[i], h, w, false);
}


void Face_SaveTexdef(face_t *f)
{
#line 4163
    assert(f);
    f->lmTexdef = f->texdef[g_qeglobals.activeTexdef];
}

void Face_RestoreTexdef(face_t *f, brushdef_t *b)
{
#line 4170
    assert(f);
    f->texdef[g_qeglobals.activeTexdef] = f->lmTexdef;
    b->version++;
}

// 0x0045f070 (219 B), b in ebx
void BrushDef_SaveTexdefs(brushdef_t *b)
{
#line 4180
    assert(b);
    for (int i = 0; i < b->faceCount; i++)
        Face_SaveTexdef(&b->faces[i]);
    if (b->patch)
        Patch_SaveTexCoords(b->patch);
}


// 0x0045f150 (229 B), b in eax: undo of 0x45f070
void Brush_RestoreTexdefs(brushdef_t *b)
{
#line 4194
    assert(b);
    for (int i = 0; i < b->faceCount; i++)
        Face_RestoreTexdef(&b->faces[i], b);
    if (b->patch)
        Patch_RestoreTexCoords(b->patch);
}





// 0x0045f240 (251 B): rotate one brush around an axis (0/1/2) by a number of degrees
void Brush_RotateAxis(brush_t *b, int axis, float angle, bool markDirty, bool useCached)
{
    if (angle == 0.0f)
        return;
    vec3_t origin;
    if (useCached)
    {
        origin[0] = g_vRotateOrigin[0];
        origin[1] = g_vRotateOrigin[1];
        origin[2] = g_vRotateOrigin[2];
    }
    else
        Brush_GetSnappedCenter(b, origin);
    angle = -angle;
    float sinv, cosv;
    SinCosDegrees(angle, &sinv, &cosv);
    float m[3][3];
    AxisClear(m);
    switch (axis)
    {
    case 0:
        m[1][1] = cosv;
        m[1][2] = -sinv;
        m[2][1] = sinv;
        m[2][2] = cosv;
        break;
    case 1:
        m[0][0] = cosv;
        m[0][2] = sinv;
        m[2][0] = -sinv;
        m[2][2] = cosv;
        break;
    case 2:
        m[0][0] = cosv;
        m[0][1] = -sinv;
        m[1][0] = sinv;
        m[1][1] = cosv;
        break;
    }
    Brush_ApplyMatrix(b, m, !useCached, axis, angle, false, origin);
    if (markDirty)
        g_nUpdateBits = -1;
}

// 0x0045f340 (855 B): rotate a brush by a matrix about origin; fixed-size entities turn their angles key
void Brush_ApplyMatrix(brush_t *b, vec3_t matrix[3], bool bSnap, int axis, float angle, bool flip, float *origin)
{
    int i, j, k;
    if (b->patch)
    {
#line 4268
        assert(b->def->patch == b->patch->def);
        Patch_ApplyMatrix(b->def->patch, origin, matrix[0], bSnap);
        return;
    }
    bool lock[2];
    lock[0] = g_PrefsDlg.m_bRotateLock != 0;
    lock[1] = g_PrefsDlg.m_bLightmapLock != 0;
#line 4277
    assert(b->owner->def == b->def->owner);
    entity_t *e = b->owner->def;
    if (e->eclass->fixedsize)
    {
        if (angle == 0.0f)
            return;
        vec3_t angles, delta;
        delta[0] = e->origin[0] - origin[0];
        VectorClear(angles);
        angles[axis] = angle;
        delta[1] = e->origin[1] - origin[1];
        delta[2] = e->origin[2] - origin[2];
        if (VectorLengthSquared(delta) != 0.0f)
        {
            vec3_t rotated;
            VectorRotate(delta, angles, rotated);
            VectorSubtract(rotated, delta, delta);
            Brush_Move(b->def, delta, true);
        }
        vec3_t axis1[3], axis2[3];
        GetAnglesForEntity(e, angles);
        AnglesToAxis(angles, axis1);
        for (i = 0; i < 3; i++)
            Vec3Rotate(axis1[i], matrix, axis2[i]);
        AxisToAngles(axis2, angles);
        SetKeyValue(e, "angles", va("%g %g %g", angles[0], angles[1], angles[2]));
        BrushDef_Build(b->def, true, true);
    }
    else
    {
        face_t *f = b->def->faces;
        for (i = 0; i < b->faceCount; i++, f++)
        {
            if (flip)
            {
                vec3_t temp;
                VectorCopy(f->planepts[0], temp);
                VectorCopy(f->planepts[2], f->planepts[0]);
                VectorCopy(temp, f->planepts[2]);
            }
            float st[2][3][2];
            Face_TexLock_Save(f, st);
            for (j = 0; j < 3; j++)
            {
                vec3_t d;
                VectorSubtract(f->planepts[j], origin, d);
                for (k = 0; k < 3; k++)
                    f->planepts[j][k] = DotProduct(d, matrix[k]) + origin[k];
            }
            Face_LockTexture(f, st, lock);
        }
        BrushDef_Build(b->def, bSnap, true);
    }
}


void Brush_GetSnappedCenter(brush_t *b, float *out)
{
    for (int i = 0; i < 3; i++)
    {
        if (g_PrefsDlg.m_bNoClamp)
            out[i] = (b->def->maxs[i] - b->def->mins[i]) / 2.0f + b->def->mins[i];
        else
            out[i] = (float)(floor((b->def->maxs[i] + b->def->mins[i]) * 0.5 / g_qeglobals.d_gridsize) * g_qeglobals.d_gridsize);
    }
}


void BrushList_Rebuild(brush_t *head)
{
    for (brush_t *b = head->next; b != head; b = b->next)
    {
        b->def->version++;
        if (b->patch)
        {
            patchMesh_t *pm = b->patch->def;
            void **cache = &pm->cache_3824;
            if (*cache)
                free(*cache);
            mesh_t *mesh = Patch_GenericMesh2(pm, g_qeglobals.activeTexdef, NULL, NULL);
            pm->version++;
            *cache = mesh;
        }
        if (b->owner)
        {
            entityInst_t *group = b->owner->prefab;
            if (group)
                BrushList_Rebuild(&group->brushes);
            (b->owner->def)->version++;
        }
    }
}


void Map_RebuildAllBrushes()
{
    BrushList_Rebuild(&active_brushes);
    BrushList_Rebuild(&selected_brushes);
    BrushList_Rebuild(&filtered_brushes);
}


void SelectedFaces_SyncVersions()
{
    int n = g_SelectedFaces.GetSize();
    for (int i = 0; i != n; i++)
    {


        Brush_SyncVersion(g_SelectedFaces.GetAt(i).brush);
    }
}


void VectorLerp3(const vec3_t a, const vec3_t b, vec3_t out, float t)
{
    out[0] = (b[0] - a[0]) * t + a[0];
    out[1] = (b[1] - a[1]) * t + a[1];
    out[2] = (b[2] - a[2]) * t + a[2];
}



int VectorCompareEps(const vec3_t a, const vec3_t b, float eps)
{
    for (int i = 0; i < 3; i++)
        if ((a[i] - b[i]) * (a[i] - b[i]) > eps * eps)
            return 0;
    return 1;
}


