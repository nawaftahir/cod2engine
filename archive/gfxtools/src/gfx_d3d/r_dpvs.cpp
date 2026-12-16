// Portal visibility (DPVS) helpers.
// counters for r_pvsStats; retail order around the header static
static int numBevelsAdded = 0, prevPlanesTested = 0;
#include "gfx.h"
static int numCellsVisited = 0, prevBevelsAdded = 0, numPlanesTested = 0, prevCellsVisited = 0;
#include <universal/com_math.h>

extern const dvar_t *r_zfar;

#include "r_dpvs_state.h"
struct centity_s;
void CG_CullIn(const centity_s *cent);
void CG_UsedDObjCalcPose(const centity_s *cent);

static DpvsState dpvsGlob = { 0 };
static DpvsConfig dpvsConfig = { 0 };
#define dpvsCullDist dpvsConfig.cullDist
#define nextFreeHullPoints dpvsGlob.freeHullPoints
#define portalViewPlane dpvsGlob.viewPlane
#define portalFogPlane dpvsGlob.fogPlane
#define dpvsViewOrg dpvsGlob.viewOrg
#define portalNearPlane dpvsGlob.nearPlane
#define portalFarPlane dpvsGlob.farPlane
#define activeOccluders dpvsGlob.occluders
#define activeOccluderPlanes dpvsGlob.occluderPlanes
#define portalViewProjectionMatrix dpvsGlob.projection.viewProjectionMatrix
#define portalInverseViewProjectionMatrix dpvsGlob.projection.inverseViewProjectionMatrix
__declspec(align(128)) DpvsScene dpvsScene;
// Retail retail passes this table from .rdata (10182948) instead of building it on the stack.
extern const vec4_t standardFrustumSidePlanes[4];
const vec4_t standardFrustumSidePlanes[4] = {{-1.0f, 0.0f, 0.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 1.0f},
    {0.0f, -1.0f, 0.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 1.0f}};
void ExpandBounds(const vec3_t mins, const vec3_t maxs, vec3_t outMins, vec3_t outMaxs);

// Name unconfirmed; Retail out-of-line copy 10005c30.
inline void R_DpvsPlaneSetDist(const float *point, float dist, DpvsPlane *plane)
{
    float *coeffs = plane->coeffs;
    plane->coeffs[3] = dist - DotProduct(plane->coeffs, point);
}
inline void R_SetDpvsPlaneSides(DpvsPlane *plane)
{
    plane->side[0] = FloatAsInt(&plane->coeffs[0]) > 0 ? 12 : 0;
    plane->side[1] = FloatAsInt(&plane->coeffs[1]) > 0 ? 16 : 4;
    plane->side[2] = FloatAsInt(&plane->coeffs[2]) > 0 ? 20 : 8;
}

// Name unconfirmed; Retail out-of-line copy 10005c50.
inline void R_DpvsPlaneSetDistAndSides(const float *point, float dist, DpvsPlane *plane)
{
    R_DpvsPlaneSetDist(point, dist, plane);
    plane->side[0] = *(const int *)&plane->coeffs[0] > 0 ? 12 : 0;
    plane->side[1] = *(const int *)&plane->coeffs[1] > 0 ? 16 : 4;
    plane->side[2] = *(const int *)&plane->coeffs[2] > 0 ? 20 : 8;
}


// Name unconfirmed; Retail out-of-line copy 10005cb0.
inline float R_DpvsPlaneDistToPoint(const DpvsPlane *plane, const float *point)
{
    return DotProduct(plane->coeffs, point) + plane->coeffs[3];
}

// CoD4 name; Retail out-of-line copy 10005cd0.
inline float R_DpvsPlaneMinSignedDistToBox(const DpvsPlane *plane, const float *bounds)
{
    float dist = *(const float *)((const byte *)bounds + plane->side[0]) * plane->coeffs[0];
    dist += *(const float *)((const byte *)bounds + plane->side[1]) * plane->coeffs[1];
    dist += *(const float *)((const byte *)bounds + plane->side[2]) * plane->coeffs[2];
    dist += plane->coeffs[3];
    return dist;
}

// CoD4 name; Retail out-of-line copy 10005d00.
inline float R_DpvsPlaneMaxSignedDistToBox(const DpvsPlane *plane, const float *bounds)
{
    float dist = *(const float *)((const byte *)bounds + 12 - plane->side[0]) * plane->coeffs[0];
    dist += *(const float *)((const byte *)bounds + 20 - plane->side[1]) * plane->coeffs[1];
    dist += *(const float *)((const byte *)bounds + 28 - plane->side[2]) * plane->coeffs[2];
    dist += plane->coeffs[3];
    return dist;
}

// Name unconfirmed; Retail out-of-line copy 10005d40.
static float R_DpvsPlaneDistToEye(const DpvsPlane *plane)
{
    return DotProduct4(plane->coeffs, dpvsViewOrg);
}

// Brush entity bounds and cell routing.
#include "r_tess_dispatch.h"

extern __declspec(align(128)) GfxScene scene;

extern const dvar_t *r_portalBevels;
extern const dvar_t *r_portalBevelsOnly;
extern const dvar_t *r_portalMinClipArea;
extern const dvar_t *r_portalFineCull;
extern const dvar_t *r_portalWalkLimit;
extern const dvar_t *r_pvsStats;
extern const dvar_t *r_showPortals;
extern const dvar_t *r_showAabbTrees;
extern const dvar_t *r_showSModelNames;
extern const dvar_t *r_showCullBModels;
extern const dvar_t *r_showCullSModels;
extern const dvar_t *r_showCullXModels;
extern const dvar_t *r_singleCell;
extern const dvar_t *r_skipPvs;
extern const dvar_t *r_drawWorld;
extern const dvar_t *r_drawBModels;
extern const dvar_t *r_drawEntities;
extern const dvar_t *r_drawSModels;
extern const dvar_t *r_drawXModels;
extern const dvar_t *r_vc_makelog;

union GfxHullPointsPool
{
    GfxHullPointsPool *nextFree;
    vec2_t points[64];
};

void R_AddBModelSurfaces(GfxSceneEntity *sceneEnt, int entIndex);
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_AddXModelSurfaces(int entIndex);
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent);
int R_CullPointAndRadius(const vec_t *origin, float radius, const DpvsPlane *planes, int planeCount);
void R_AddDrawSurfForSurface(const GfxSurface *surf, int entIndex);
int R_AddStaticModelToScene(int smodelIndex);
void R_SkinStaticModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_AddDebugString(DebugGlobals *debug, const float *origin, const float *color,
    float scale, const char *text);
void R_AddDebugBox(DebugGlobals *debug, const float *mins, const float *maxs, const float *color);
void R_AddDebugLine(DebugGlobals *debug, const float *start, const float *end, const float *color);
void R_AddDebugPolygon(DebugGlobals *debug, const float *color, int pointCount, const vec3_t *points);
int Com_ConvexHull(vec2_t *points, int pointCount, vec2_t *hull);
int WindingContainsCoplanarPoint(const vec3_t *verts, int vertCount, const vec3_t normal, const vec3_t point);
void RB_ShowLightVisCachePoints(const GfxViewParms *viewParms, const DpvsPlane *planes, int planeCount);

float R_GetFarPlaneDist();

// counters for r_pvsStats








static void R_CreateOccluderEdgePlane(const float *v0, const float *v1, DpvsPlane *plane)
{
    vec3_t delta[2];

    if (dpvsViewOrg[3] != 0.0f)
    {
        VectorSubtract(v0, dpvsViewOrg, delta[0]);
        VectorSubtract(v1, dpvsViewOrg, delta[1]);
        Vec3Cross(delta[1], delta[0], plane->coeffs);
    }
    else
    {
        VectorSubtract(v1, v0, delta[0]);
        Vec3Cross(dpvsViewOrg, delta[0], plane->coeffs);
    }
    Vec3Normalize(plane->coeffs);
    R_DpvsPlaneSetDistAndSides(v0, 0.0f, plane);
    plane->u.frontal = 255;
    /* stand-in: retail compiled more statements before R_GetSidePlaneNormals (source unknown);
       dead statements give c2 the same state, so its loop-exit reloads come out in retail order */
    (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane; (void)plane;
}











































































static void R_GetSidePlaneNormals(const vec3_t *winding, int vertexCount, vec3_t *normals)
{
    vec3_t delta[129];
    int index, next;

    assert( vertexCount < ARRAY_COUNT( delta ) );
    if (dpvsViewOrg[3] != 0.0f)
    {
        for (index = 0; index < vertexCount; ++index)
            VectorSubtract(winding[index], dpvsViewOrg, delta[index]);
        VectorCopy(delta[0], delta[vertexCount]);
        for (index = 0; index < vertexCount; ++index)
        {
            Vec3Cross(delta[index + 1], delta[index], normals[index]);
            Vec3Normalize(normals[index]);
        }
    }
    else
    {
        index = vertexCount - 1;
        for (next = 0; next < vertexCount; ++next)
        {
            VectorSubtract(winding[next], winding[index], delta[0]);
            Vec3Cross(dpvsViewOrg, delta[0], normals[index]);
            Vec3Normalize(normals[index]);
            index = next;
        }
    }
}

// Names unconfirmed; Retail out-of-line copies 100061d0, 10006210, 10006260 (NearCornerBehind not inline: no caller left, copy stays).
static int R_DpvsPlaneNearCornerBehind(const DpvsPlane *plane, const float *bounds)
{
    ++numPlanesTested;
    return R_DpvsPlaneMinSignedDistToBox(plane, bounds) <= 0.0f;
}

static int R_DpvsPlaneFarCornerNotBehind(const DpvsPlane *plane, const float *bounds)
{
    ++numPlanesTested;
    return R_DpvsPlaneMaxSignedDistToBox(plane, bounds) >= 0.0f;
}

static int R_DpvsPlaneNearCornerInFront(const DpvsPlane *plane, const float *bounds)
{
    ++numPlanesTested;
    return R_DpvsPlaneMinSignedDistToBox(plane, bounds) > 0.0f;
}

// Retail 100062a0/95: near then far; input count is preserved when both absent.
static int R_AddNearAndFarClipPlanes(DpvsPlane *planes, int planeCount)
{
    if (portalNearPlane)
        planes[planeCount++] = *portalNearPlane;
    if (portalFarPlane)
        planes[planeCount++] = *portalFarPlane;
    return planeCount;
}

// Retail 10006300/214: stack stamps skip planes proved inside by an ancestor.
static bool R_CullBoxLeaf(const float *bounds, DpvsPlane *planes, int planeCount, int stackLevel)
{
    int planeIndex, occluderIndex;
    DpvsPlane *plane;
    GfxOccluder *occluder;

    plane = planes;
    for (planeIndex = 0; planeIndex < planeCount; ++planeIndex, ++plane)
    {
        if (stackLevel > plane->u.frontal)
            continue;
        plane->u.frontal = 255;
        if (R_DpvsPlaneNearCornerBehind(plane, bounds))
            return true;
    }
    for (occluderIndex = 0; occluderIndex < activeOccluders.count; ++occluderIndex)
    {
        occluder = activeOccluders.list[occluderIndex];
        if (stackLevel > occluder->ignoreStackLevel)
            continue;
        plane = occluder->viewPlanes;
        for (planeIndex = 0; ; ++planeIndex, ++plane)
        {
            if (planeIndex >= occluder->viewPlaneCount)
                return true;
            if (stackLevel > plane->u.frontal)
                continue;
            plane->u.frontal = 255;
            if (R_DpvsPlaneNearCornerInFront(plane, bounds))
                break;
        }
    }
    return false;
}

// Retail adjacent count/pointer at 101ce5c8/101ce5cc.

// Retail 100063e0/205: this path does not inspect ignoreStackLevel.
static bool R_IsBoundsOutsideViewNoStack(DpvsPlane *planes, int planeCount, const float *bounds)
{
    int planeIndex, occluderIndex;
    DpvsPlane *plane;
    float dist;
    GfxOccluder *occluder;

    plane = planes;
    for (planeIndex = 0; planeIndex < planeCount; ++planeIndex, ++plane)
    {
        plane->u.frontal = 255;
        if (R_DpvsPlaneNearCornerBehind(plane, bounds))
            return true;
    }
    for (occluderIndex = 0; occluderIndex < activeOccluders.count; ++occluderIndex)
    {
        occluder = activeOccluders.list[occluderIndex];
        plane = occluder->viewPlanes;
        for (planeIndex = 0; ; ++planeIndex, ++plane)
        {
            if (planeIndex >= occluder->viewPlaneCount)
                return true;
            plane->u.frontal = 255;
            if (R_DpvsPlaneNearCornerInFront(plane, bounds))
                break;
        }
    }
    return false;
}

// Retail 100064b0/264: rejected occluder planes keep their parent stack stamp.
static bool R_IsAabbOutsideView(const float *bounds, DpvsPlane *planes, int planeCount, int stackLevel)
{
    int planeIndex, occluderIndex;
    DpvsPlane *plane;
    float dist;
    GfxOccluder *occluder;
    bool occluded;

    plane = planes;
    for (planeIndex = 0; planeIndex < planeCount; ++planeIndex, ++plane)
    {
        if (stackLevel > plane->u.frontal)
            continue;
        plane->u.frontal = 255;
        if (R_DpvsPlaneNearCornerBehind(plane, bounds))
            return true;
    }
    for (occluderIndex = 0; occluderIndex < activeOccluders.count; ++occluderIndex)
    {
        occluder = activeOccluders.list[occluderIndex];
        if (stackLevel > occluder->ignoreStackLevel)
            continue;
        occluded = true;
        plane = occluder->viewPlanes;
        for (planeIndex = 0; planeIndex < occluder->viewPlaneCount; ++planeIndex, ++plane)
        {
            if (stackLevel > plane->u.frontal)
                continue;
            plane->u.frontal = 255;
            if (R_DpvsPlaneNearCornerInFront(plane, bounds))
                occluded = false;
            else
                plane->u.frontal = (byte)stackLevel;
        }
        if (occluded)
            return true;
    }
    return false;
}

// Retail 100065c0/157: unordered near-corner distances require child clipping.
static bool R_AabbNeedsChildClipping(const float *bounds, DpvsPlane *planes, int planeCount, int stackLevel)
{
    int planeIndex, occluderIndex;
    bool partial;

    partial = false;
    for (planeIndex = 0; planeIndex < planeCount; ++planeIndex)
    {
        if (stackLevel > planes[planeIndex].u.frontal)
            continue;
        if (R_DpvsPlaneFarCornerNotBehind(&planes[planeIndex], bounds))
            planes[planeIndex].u.frontal = (byte)stackLevel;
        else
            partial = true;
    }
    if (partial)
        return true;
    for (occluderIndex = 0; occluderIndex < activeOccluders.count; ++occluderIndex)
        if (stackLevel <= activeOccluders.list[occluderIndex]->ignoreStackLevel)
            return true;
    return false;
}

// Convex winding extrema.
/* Retail 1.0 convex-winding search and plane coefficients at offsets 0..12. */
static float R_FurthestPointOnWinding(const vec3_t *points, int pointCount, const DpvsPlane *plane)
{
    int index;
    float furthest, first, last, distance;
    numPlanesTested += 2;
    first = DotProduct(plane->coeffs, points[0]) + plane->coeffs[3];
    last = DotProduct(plane->coeffs, points[pointCount - 1]) + plane->coeffs[3];
    if (first > last)
    {
        furthest = first;
        for (index = 1; index < pointCount - 1; ++index)
        {
            ++numPlanesTested;
            distance = DotProduct(plane->coeffs, points[index]) + plane->coeffs[3];
            if (furthest > distance)
                break;
            furthest = distance;
        }
    }
    else
    {
        furthest = last;
        for (index = pointCount - 2; index > 0; --index)
        {
            ++numPlanesTested;
            distance = DotProduct(plane->coeffs, points[index]) + plane->coeffs[3];
            if (furthest > distance)
                break;
            furthest = distance;
        }
    }
    return furthest;
}

static float R_NearestPointOnWinding(const vec3_t *points, int pointCount, const DpvsPlane *plane)
{
    int index;
    float nearest, first, last, distance;
    numPlanesTested += 2;
    first = DotProduct(plane->coeffs, points[0]) + plane->coeffs[3];
    last = DotProduct(plane->coeffs, points[pointCount - 1]) + plane->coeffs[3];
    if (first < last)
    {
        nearest = first;
        for (index = 1; index < pointCount - 1; ++index)
        {
            ++numPlanesTested;
            distance = DotProduct(plane->coeffs, points[index]) + plane->coeffs[3];
            if (nearest < distance)
                break;
            nearest = distance;
        }
    }
    else
    {
        nearest = last;
        for (index = pointCount - 2; index > 0; --index)
        {
            ++numPlanesTested;
            distance = DotProduct(plane->coeffs, points[index]) + plane->coeffs[3];
            if (nearest < distance)
                break;
            nearest = distance;
        }
    }
    return nearest;
}

























































static void R_AddWorldSurfaceDirect(int surfIndex)
{
    const GfxSurface *surf;
    assertInt( surfIndex >= 0 && surfIndex < rgp.world->surfaceCount, surfIndex );
    rg.surfaces[surfIndex].viewCount = scene.viewCount;
    surf = &rgp.world->surfaces[surfIndex];


    assertMsg( *surf->data > SF_BAD && *surf->data < SF_NUM_SURFACE_TYPES, va("%d %d", *surf->data, surfIndex) );
    R_AddDrawSurfForSurface(surf, surf->sortGroup + 2048);
}
















// Retail 10006be0/446: transform homogeneous clipping planes and normalize XYZ.
void R_FrustumClipPlanes(const D3DMATRIX *viewProjection, const vec4_t *sides,
    int sideCount, DpvsPlane *planes)
{
    DpvsPlane axisPlanes[8];
    int planeIndex, term, axis;
    float axisSign, length;

    for (planeIndex = 0; planeIndex < sideCount; ++planeIndex)
    {
        axisSign = (planeIndex & 1) ? 1.0f : -1.0f;
        axis = ((unsigned int)planeIndex >> 1) & 1;
        for (term = 0; term < 4; ++term)
        {
            axisPlanes[planeIndex].coeffs[term] = axisSign * viewProjection->m[term][axis] + viewProjection->m[term][3];
            planes[planeIndex].coeffs[term] = DotProduct4(sides[planeIndex], viewProjection->m[term]);


        }
        length = VectorLength(planes[planeIndex].coeffs);
        assert( length > 0 );
        VectorScale4(planes[planeIndex].coeffs, 1.0f / length, planes[planeIndex].coeffs);
        R_SetDpvsPlaneSides(&planes[planeIndex]);


        planes[planeIndex].u.frontal = 255;
    }
}

// Original name unknown: prints the view state for the asserts below.
static const char *R_DpvsViewStateString()
{
    const char *text;

    text = va("\torg %.8gf, %.8gf, %.8gf\n", dpvsViewOrg[0], dpvsViewOrg[1], dpvsViewOrg[2]);
    text = va("%s\tplane %.8gf, %.8gf, %.8gf, %.8gf\n", text, portalViewPlane.coeffs[0], portalViewPlane.coeffs[1],
        portalViewPlane.coeffs[2], portalViewPlane.coeffs[3]);
    text = va("%s\t%.8gf, %.8gf, %.8gf, %.8gf\n", text, portalViewProjectionMatrix->m[0][0], portalViewProjectionMatrix->m[0][1], portalViewProjectionMatrix->m[0][2], portalViewProjectionMatrix->m[0][3]);
    text = va("%s\t%.8gf, %.8gf, %.8gf, %.8gf\n", text, portalViewProjectionMatrix->m[1][0], portalViewProjectionMatrix->m[1][1], portalViewProjectionMatrix->m[1][2], portalViewProjectionMatrix->m[1][3]);
    text = va("%s\t%.8gf, %.8gf, %.8gf, %.8gf\n", text, portalViewProjectionMatrix->m[2][0], portalViewProjectionMatrix->m[2][1], portalViewProjectionMatrix->m[2][2], portalViewProjectionMatrix->m[2][3]);
    text = va("%s\t%.8gf, %.8gf, %.8gf, %.8gf\n", text, portalViewProjectionMatrix->m[3][0], portalViewProjectionMatrix->m[3][1], portalViewProjectionMatrix->m[3][2], portalViewProjectionMatrix->m[3][3]);
    return text;
}




// Retail 10006da0/595: NaN W does not take the near-clipped return.
static void R_ProjectPortal(int vertexCount, const vec3_t *winding, float *mins,
    float *maxs, DpvsClipChildren *clipChildren)
{
    vec2_t screenSpaceWinding[132];
    DpvsClipChildren clip;
    int index;
    float area, w, invW, x, y;
    const float *xyz, *point;
    assertInt( vertexCount >= 3, vertexCount );
    Vector2Set(mins, 1.0f, 1.0f);
    Vector2Set(maxs, -1.0f, -1.0f);
    for (index = 0; index < vertexCount; ++index)
    {
        xyz = winding[index];
        w = portalViewProjectionMatrix->m[0][3] * xyz[0];
        w += portalViewProjectionMatrix->m[2][3] * xyz[2];
        w += portalViewProjectionMatrix->m[1][3] * xyz[1];
        w += portalViewProjectionMatrix->m[3][3];
        if (w < 0.125f)
        {
            Vector2Set(mins, -1.0f, -1.0f);
            Vector2Set(maxs, 1.0f, 1.0f);
            *clipChildren = DPVS_CLIP_CHILDREN;
            return;
        }
        invW = 1.0f / w;
        x = portalViewProjectionMatrix->m[2][0] * xyz[2] + portalViewProjectionMatrix->m[1][0] * xyz[1] + portalViewProjectionMatrix->m[0][0] * xyz[0] + portalViewProjectionMatrix->m[3][0];
        screenSpaceWinding[index][0] = x * invW;
        y = portalViewProjectionMatrix->m[0][1] * xyz[0] + portalViewProjectionMatrix->m[2][1] * xyz[2];
        y += portalViewProjectionMatrix->m[1][1] * xyz[1] + portalViewProjectionMatrix->m[3][1];
        screenSpaceWinding[index][1] = y * invW;
        point = screenSpaceWinding[index];
        if (mins[0] > point[0]) mins[0] = point[0];
        if (maxs[0] < point[0]) maxs[0] = point[0];
        if (mins[1] > point[1]) mins[1] = point[1];
        if (maxs[1] < point[1]) maxs[1] = point[1];
    }
    area = (maxs[0] - mins[0]) * (maxs[1] - mins[1]) * 0.25f;



    assertMsg( area >= 0, va("area %g bounds [%g,%g]-[%g,%g]\n%s", area, mins[0], mins[1], maxs[0], maxs[1], R_DpvsViewStateString()) );
    if (area < r_portalMinClipArea->current.value)
    {
        *clipChildren = DPVS_DONT_CLIP_CHILDREN;
        return;
    }
    Vector2Copy(screenSpaceWinding[0], screenSpaceWinding[vertexCount]);
    Vector2Copy(screenSpaceWinding[1], screenSpaceWinding[vertexCount + 1]);
    area = 0.0f;
    for (index = 1; index <= vertexCount; ++index)
        area += (screenSpaceWinding[index + 1][1] - screenSpaceWinding[index - 1][1]) * screenSpaceWinding[index][0];
    area *= 0.125f;

    assertMsg( area >= 0, va("area %g bounds [%g,%g]-[%g,%g]\n%s", area, mins[0], mins[1], maxs[0], maxs[1], R_DpvsViewStateString()) );
    if (area < r_portalMinClipArea->current.value)
        clip = DPVS_DONT_CLIP_CHILDREN;
    else
        clip = DPVS_CLIP_CHILDREN;
    *clipChildren = clip;
}

#define R_UnprojectPoint(clipX, clipY, out) \
    do { \
        const D3DMATRIX *matrix = portalInverseViewProjectionMatrix; \
        float x = (clipX); \
        float y = (clipY); \
        unprojected[0] = y * matrix->m[1][0] + x * matrix->m[0][0] + matrix->m[3][0]; \
        unprojected[1] = y * matrix->m[1][1] + x * matrix->m[0][1] + matrix->m[3][1]; \
        unprojected[2] = y * matrix->m[1][2] + x * matrix->m[0][2] + matrix->m[3][2]; \
        unprojected[3] = y * matrix->m[1][3] + x * matrix->m[0][3] + matrix->m[3][3]; \
        invW = 1.0f / unprojected[3]; \
        (out)[0] = unprojected[0] * invW; \
        (out)[1] = unprojected[1] * invW; \
        (out)[2] = unprojected[2] * invW; \
    } while (0)

static int R_AddBevelPlanes(DpvsPlane *planes, int vertexCount, const vec3_t *windingNormals,
    const float *mins, const float *maxs, DpvsForceBevels forceBevels)
{
    vec3_t bevelVerts[5];
    vec3_t bevelNormals[4];
    vec4_t unprojected;
    float invW;
    int bevelIndex, vertexIndex, planeCount;
    R_UnprojectPoint(mins[0], maxs[1], bevelVerts[0]);
    R_UnprojectPoint(mins[0], mins[1], bevelVerts[1]);
    R_UnprojectPoint(maxs[0], mins[1], bevelVerts[2]);
    R_UnprojectPoint(maxs[0], maxs[1], bevelVerts[3]);
    VectorCopy(bevelVerts[0], bevelVerts[4]);
    R_GetSidePlaneNormals(bevelVerts, 4, bevelNormals);
    planeCount = 0;
    for (bevelIndex = 0; bevelIndex < 4; ++bevelIndex)
    {
        VectorCopy(bevelNormals[bevelIndex], planes[planeCount].coeffs);
        if (forceBevels == DPVS_DONT_FORCE_BEVELS)
        {
            for (vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
            {
                if ((((windingNormals[vertexIndex][2] * planes[planeCount].coeffs[2])) + windingNormals[vertexIndex][0] * planes[planeCount].coeffs[0]) + windingNormals[vertexIndex][1] * planes[planeCount].coeffs[1] > r_portalBevels->current.value)

                {
                    if (r_showPortals->current.integer & 2)
                        R_AddDebugLine(&frontEndDataOut->debugGlobals, bevelVerts[bevelIndex], bevelVerts[bevelIndex + 1], colorMdCyan);
                    goto nextBevel;
                }
            }
        }
        if (r_showPortals->current.integer)
            R_AddDebugLine(&frontEndDataOut->debugGlobals, bevelVerts[bevelIndex], bevelVerts[bevelIndex + 1], colorLtCyan);
        ++numBevelsAdded;
        DpvsPlane *plane = &planes[planeCount];
        R_DpvsPlaneSetDistAndSides(bevelVerts[bevelIndex], 0.001f, plane);
        planes[planeCount].u.frontal = 255;
        ++planeCount;
    nextBevel:;
    }
    return planeCount;
}



// Retail 10007430/1439. PC has no unused cell parameter found in the CoD4 reference.
int R_PortalClipPlanes(DpvsPlane *planes, int vertexCount, const vec3_t *winding,
    DpvsClipChildren *clipChildren)
{
    vec3_t normals[128];
    vec2_t clipSpaceMins, clipSpaceMaxs;
    DpvsForceBevels forceBevels;
    DpvsPlane *plane;
    bool useNormalPlanes, useBevelPlanes;
    int planeCount, index;
    float nearest;
    assertInt( vertexCount >= 3, vertexCount );
    useNormalPlanes = vertexCount <= 10;
    forceBevels = (DpvsForceBevels)(!useNormalPlanes || r_portalBevelsOnly->current.enabled);
    useBevelPlanes = forceBevels == DPVS_FORCE_BEVELS || r_portalBevels->current.value > 0.0f;
    R_GetSidePlaneNormals(winding, vertexCount, normals);
    planeCount = 0;
    if (useBevelPlanes || r_portalMinClipArea->current.value > 0.0f)
    {
        R_ProjectPortal(vertexCount, winding, clipSpaceMins, clipSpaceMaxs, clipChildren);
        if (useBevelPlanes)
            planeCount = R_AddBevelPlanes(planes, vertexCount, normals, clipSpaceMins, clipSpaceMaxs, forceBevels);
    }
    else
    {
        *clipChildren = DPVS_CLIP_CHILDREN;
    }
    if (useNormalPlanes)
    {
        for (index = 0; index < vertexCount; ++index)
        {
            if (VectorLengthSquared(normals[index]) != 0.0f)
            {
                VectorCopy(normals[index], planes[planeCount].coeffs);
                plane = &planes[planeCount];
                R_DpvsPlaneSetDistAndSides(winding[index], 0.001f, plane);
                planes[planeCount].u.frontal = 255;
                ++planeCount;
            }
        }
    }
    if (portalNearPlane)
    {
        plane = &planes[planeCount];
        *plane = *portalNearPlane;
        nearest = R_NearestPointOnWinding(winding, vertexCount, plane);
        if (nearest > 0.0f)
            plane->coeffs[3] = (plane->coeffs[3] - nearest);
        if (vertexCount < 3) ++planeCount; else ++planeCount; // stand-in: same both ways; keeps vertexCount in a register as retail
    }
    if (portalFarPlane)
        planes[planeCount++] = *portalFarPlane;
    return planeCount;
}


static bool R_OccluderBehindPlane(const GfxOccluder *occluder, const DpvsPlane *plane)
{
    for (int vertexIndex = 0; vertexIndex < occluder->vertexCount; ++vertexIndex)
        if ((DotProduct(plane->coeffs, occluder->vertices[vertexIndex]) + plane->coeffs[3]) > 0.0f)
            return false;
    return true;
}

static bool R_IsOccluderOutsideView(const GfxOccluder *occluder,
    const DpvsPlane *planes, int planeCount)
{
    if (portalNearPlane && R_OccluderBehindPlane(occluder, portalNearPlane))
        return true;
    while (planeCount)
    {
        if (R_OccluderBehindPlane(occluder, planes))
            return true;
        ++planes;
        --planeCount;
    }
    return false;
}


static void R_SetupOccludersForCell(const GfxCell *cell, const DpvsPlane *planes, int planeCount)
{
    int occluderIndex = 0;
    activeOccluders.count = occluderIndex;
    activeOccluderPlanes.count = occluderIndex;
    for (; occluderIndex < cell->occluderCount; ++occluderIndex)
    {
        GfxOccluder *occluder = cell->occluders[occluderIndex];
        if (R_IsOccluderOutsideView(occluder, planes, planeCount))
            continue;
        if (activeOccluders.count == 1024)
            R_Error(ERR_DROP, "Too many active occluder brushes");
        activeOccluders.list[activeOccluders.count++] = occluder;
        occluder->ignoreStackLevel = 0x7fffffff;
        occluder->viewPlaneCount = activeOccluderPlanes.count;
        occluder->viewPlanes = &activeOccluderPlanes.planes[activeOccluderPlanes.count];
        for (int planeIndex = 0; planeIndex < occluder->planeCount; ++planeIndex)
        {
            occluder->planes[planeIndex].u.frontal = 0;
            if (R_DpvsPlaneDistToEye(&occluder->planes[planeIndex]) > 0.0f)
            {
                occluder->planes[planeIndex].u.frontal = 1;
                if (activeOccluderPlanes.count == 6144)
                    R_Error(ERR_DROP, "Too many active occluder faces");
                activeOccluderPlanes.planes[activeOccluderPlanes.count] = occluder->planes[planeIndex];
                ++activeOccluderPlanes.count;
            }
        }
        for (int edgeIndex = 0; edgeIndex < occluder->edgeCount; ++edgeIndex)
        {
            if (occluder->edges[edgeIndex].plane[0]->u.frontal == occluder->edges[edgeIndex].plane[1]->u.frontal)
                continue;
            if (r_showPortals->current.integer)
                R_AddDebugLine(&frontEndDataOut->debugGlobals, *occluder->edges[edgeIndex].vertex[0], *occluder->edges[edgeIndex].vertex[1], colorMagenta);
            int side = occluder->edges[edgeIndex].plane[0]->u.frontal;
            R_CreateOccluderEdgePlane(*occluder->edges[edgeIndex].vertex[!side], *occluder->edges[edgeIndex].vertex[side],
                &activeOccluderPlanes.planes[activeOccluderPlanes.count]);
            ++activeOccluderPlanes.count;
        }
        occluder->viewPlaneCount = activeOccluderPlanes.count - occluder->viewPlaneCount;
    }
}

// Retail 10007d60/93: equality and unordered plane distances take child1.
int R_CellForPoint(const vec_t *origin)
{
    if (!rgp.world)
        R_Error(ERR_DROP, "R_CellForCamera: bad model");
    mnode_t *node = rgp.world->nodes;
    while (node->contents == -1)
    {
        const cplane_t *plane = node->u.node.plane;
        float distance = origin[2] * plane->normal[2]
            + origin[1] * plane->normal[1] + origin[0] * plane->normal[0]
            - plane->dist;
        if (distance > 0.0f)
            node = node->u.node.children[0];
        else
            node = node->u.node.children[1];
    }
    return node->cellIndex;
}

// Retail 10007dc0/66; name Likely by KisakCOD.
static bool R_PortalBehindPlane(const GfxPortal *portal, const DpvsPlane *plane)
{
    const float *v = portal->vertices[0];
    int count = portal->vertexCount;
    while (count)
    {
        if (R_DpvsPlaneDistToPoint(plane, v) > 0.0f)
            return false;
        --count;
        v += 3;
    }
    return true;
}

// Retail 10007e10/98: each plane must have a strictly front vertex.
static bool R_PortalBehindAnyPlane(const GfxPortal *portal, const DpvsPlane *planes, int planeCount)
{
    while (planeCount)
    {
        if (R_PortalBehindPlane(portal, planes))
            return true;
        --planeCount;
        ++planes;
    }
    return false;
}

// Retail 10007e80/98: an occluder contains the portal only behind all planes.
static bool R_PortalBehindAllPlanes(const GfxPortal *portal, const DpvsPlane *planes, int planeCount)
{
    while (planeCount)
    {
        if (!R_PortalBehindPlane(portal, planes))
            return false;
        --planeCount;
        ++planes;
    }
    return true;
}

// Retail adjacent active count/list at 101ce5c0/101ce5c4.











































// Retail 10007ef0; side and distance arrays include the closing vertex.
static const vec3_t *R_ChopPortalWinding(const vec3_t *vertsIn, int *vertexCount,
    const DpvsPlane *plane, vec3_t *vertsOut)
{
    byte sideForVert[129];
    float distForVert[129];
    float lerpFactor;
    int frontCount = 0, backCount = 0;
    int vertexIndex, newVertCount;
    const float *v;
    for (vertexIndex = 0; vertexIndex < *vertexCount; ++vertexIndex)
    {
        distForVert[vertexIndex] = vertsIn[vertexIndex][2] * plane->coeffs[2]
            + vertsIn[vertexIndex][0] * plane->coeffs[0]
            + plane->coeffs[1] * vertsIn[vertexIndex][1] + plane->coeffs[3] - 0.001f;
        sideForVert[vertexIndex] = 2;
        if (distForVert[vertexIndex] < -0.001f)
        {
            sideForVert[vertexIndex] = 1;
            ++backCount;
        }
        else if (distForVert[vertexIndex] > 0.001f)
        {
            sideForVert[vertexIndex] = 0;
            ++frontCount;
        }
    }
    if (!frontCount)
    {
        *vertexCount = 0;
        return 0;
    }
    if (!backCount)
        return vertsIn;
    sideForVert[vertexIndex] = sideForVert[0];
    distForVert[vertexIndex] = distForVert[0];
    newVertCount = 0;
    for (vertexIndex = 0; vertexIndex < *vertexCount && newVertCount < 128; ++vertexIndex)
    {
        if (sideForVert[vertexIndex] == 2)
        {
            VectorCopy(vertsIn[vertexIndex], vertsOut[newVertCount]);
            ++newVertCount;
        }
        else
        {
            if (sideForVert[vertexIndex] == 0)
            {
                VectorCopy(vertsIn[vertexIndex], vertsOut[newVertCount]);
                ++newVertCount;
            }
            if (sideForVert[vertexIndex + 1] != 2 && sideForVert[vertexIndex + 1] != sideForVert[vertexIndex])
            {
                lerpFactor = distForVert[vertexIndex] / (distForVert[vertexIndex] - distForVert[vertexIndex + 1]);
                v = vertsIn[(vertexIndex + 1) % *vertexCount];
                vertsOut[newVertCount][0] = (v[0] - vertsIn[vertexIndex][0]) * lerpFactor + vertsIn[vertexIndex][0];
                vertsOut[newVertCount][1] = (v[1] - vertsIn[vertexIndex][1]) * lerpFactor + vertsIn[vertexIndex][1];
                vertsOut[newVertCount][2] = (v[2] - vertsIn[vertexIndex][2]) * lerpFactor + vertsIn[vertexIndex][2];
                ++newVertCount;
            }
        }
    }
    assert( newVertCount >= 3 );
    *vertexCount = newVertCount;
    return vertsOut;
}

// Retail 100080d0/130: rejection leaves the surface unmarked for other portals.
static void R_AddWorldSurfaceWithCull(int surfIndex, DpvsPlane *planes,
    int planeCount, int stackLevel)
{
    const srfTriangles_t *tris;

    if (rg.surfaces[surfIndex].viewCount == scene.viewCount)
        return;
    tris = rgp.world->surfaces[surfIndex].tris;
    if (r_portalFineCull->current.enabled && R_CullBoxLeaf((const float *)tris->bounds, planes, planeCount, stackLevel))
        return;
    if (r_showAabbTrees->current.integer & 2)
        R_AddDebugBox(&frontEndDataOut->debugGlobals, tris->bounds[0], tris->bounds[1], colorGreen);
    R_AddWorldSurfaceDirect(surfIndex);
}

// Retail 10008160/451: only intersecting nodes recurse; contained nodes draw flat.
static void R_AddStaticModelDirect(int smodelIndex);
static void R_AddStaticModelWithCull(int smodelIndex, DpvsPlane *planes, int planeCount, int stackLevel);




static void R_AddAabbTreeSurfaces_r(GfxAabbTree *tree, DpvsPlane *planes,
    int planeCount, int stackLevel)
{
    int childIndex, smodelIndex, surfNodeIndex, surfIndex;

    assertInt( stackLevel < 0xff, stackLevel );
    if (R_IsAabbOutsideView(tree->mins, planes, planeCount, stackLevel))
        return;
    if (!R_AabbNeedsChildClipping(tree->mins, planes, planeCount, stackLevel))
    {
        if (r_showAabbTrees->current.integer)
            R_AddDebugBox(&frontEndDataOut->debugGlobals, tree->mins, tree->maxs, colorYellow);
        if (dpvsGlob.debug.drawSModels)
        {
            for (smodelIndex = 0; smodelIndex < tree->staticModelCount; ++smodelIndex)
                R_AddStaticModelDirect(tree->staticModels[smodelIndex]);
        }
        surfIndex = tree->startSurfIndex;
        for (surfNodeIndex = 0; surfNodeIndex < tree->surfaceCount; ++surfNodeIndex, ++surfIndex)
        {
            if (rg.surfaces[surfIndex].viewCount != scene.viewCount)
                R_AddWorldSurfaceDirect(surfIndex);
        }
    }
    else if (tree->childCount)
    {
        for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
            R_AddAabbTreeSurfaces_r(&tree->children[childIndex], planes, planeCount, stackLevel + 1);
    }
    else
    {
        if (r_showAabbTrees->current.integer)
            R_AddDebugBox(&frontEndDataOut->debugGlobals, tree->mins, tree->maxs, colorOrange);
        if (dpvsGlob.debug.drawSModels)
        {
            for (smodelIndex = 0; smodelIndex < tree->staticModelCount; ++smodelIndex)
                R_AddStaticModelWithCull(tree->staticModels[smodelIndex], planes, planeCount, stackLevel + 1);
        }
        surfIndex = tree->startSurfIndex;
        for (surfNodeIndex = 0; surfNodeIndex < tree->surfaceCount; ++surfNodeIndex, ++surfIndex)
            R_AddWorldSurfaceWithCull(surfIndex, planes, planeCount, stackLevel + 1);
    }
}













void R_DrawModel(int entIndex)
{
    GfxSceneEntity *sceneEnt;
    GfxEntity *ent;

    if (!dpvsGlob.debug.drawXModels)
        return;
    sceneEnt = &scene.sceneEnts[entIndex];
    assert( sceneEnt );
    ent = &scene.def.entities[entIndex];

    assert( ent );

    assert( sceneEnt->cullState == CULL_STATE_OUT );
    R_UpdateXModelBounds(sceneEnt, ent);
    R_SkinSceneEnt(sceneEnt, ent);
    sceneEnt->cullState = CULL_STATE_IN;
    R_AddXModelSurfaces(entIndex);
}







// Retail 100083a0/288: pose hints and visibility are client callbacks, not DObj calls.
static void R_DrawCellEntities(const GfxCell *cell, DpvsPlane *planes, int planeCount)
{
    for (const GfxSceneModelCellRef *ref = cell->modelRefs; ref;
            ref = (const GfxSceneModelCellRef *)ref->next)
    {
        GfxSceneEntity *sceneEnt = &scene.sceneEnts[ref->entIndex];
        assert( sceneEnt );
        if (sceneEnt->cullState == 5)
            continue;
        GfxEntity *ent = &scene.def.entities[ref->entIndex];
        if (ent->reType <= 1)
        {
            if (!dpvsGlob.debug.drawXModels)
                continue;
            if (sceneEnt->cullState < 2)
            {
                if (R_IsBoundsOutsideViewNoStack(planes, planeCount, ref->mins))
                    continue;
                CG_UsedDObjCalcPose(sceneEnt->cent);
                R_UpdateXModelBounds(sceneEnt, ent);
            }
            if (R_IsBoundsOutsideViewNoStack(planes, planeCount, sceneEnt->curMins))
                continue;
            CG_CullIn(sceneEnt->cent);
            R_SkinSceneEnt(sceneEnt, ent);
            sceneEnt->cullState = 5;
            R_AddXModelSurfaces(ref->entIndex);
        }
        else if (ent->reType == 3 && dpvsGlob.debug.drawBModels &&
            !R_IsBoundsOutsideViewNoStack(planes, planeCount, ref->mins))
            R_AddBModelSurfaces(sceneEnt, ref->entIndex);
    }
}












// Retail 100084c0/161: broad model bounds are scaled and translated, not rotated.
void R_GetModelEntityBounds(int entIndex, float *mins, float *maxs)
{
    const GfxSceneEntity *sceneEnt;
    const GfxEntity *ent;
    const DObj *obj;
    vec3_t localmins, localmaxs;

    sceneEnt = &scene.sceneEnts[entIndex];
    assert( sceneEnt );
    ent = &scene.def.entities[entIndex];

    assert( ent );
    obj = R_GetGfxEntityDObj(sceneEnt, ent);

    assert( obj );
    ri.DObjGetBounds(obj, localmins, localmaxs);
    VectorMA(ent->origin, ent->scale, localmins, mins);
    VectorMA(ent->origin, ent->scale, localmaxs, maxs);
}

// Retail 10008570/139; the limit test is equality, not >=.

static void R_LinkEntityToCell(GfxCell *cell, int entIndex, const vec_t *mins, const vec_t *maxs)
{
    if (dpvsScene.modelRefCount == 4096)
    {
        ri.Printf(1, "^1Max xmodel refs (%i) exceeded\n", 4096);
        return;
    }
    GfxSceneModelCellRef *ref = cell->modelRefs;
    while (ref)
    {
        if (ref->entIndex == entIndex)
        {
            ExpandBounds(mins, maxs, ref->mins, ref->maxs);
            return;
        }
        ref = (GfxSceneModelCellRef *)ref->next;
    }
    ref = &dpvsScene.modelRefs[dpvsScene.modelRefCount++];
    ref->entIndex = entIndex;
    VectorCopy(mins, ref->mins);
    VectorCopy(maxs, ref->maxs);
    ref->next = (intptr_t)cell->modelRefs;
    cell->modelRefs = ref;
}




















// Retail 10008600/335; Mac name agrees with the BSP/cell behavior.
static int R_FilterEntityIntoCells_r(mnode_t *node, int entIndex, const vec_t *mins, const vec_t *maxs)
{
    int side;
    for (;;)
    {
        if (node->cellIndex != -2)
        {
            if (node->cellIndex >= 0)
                R_LinkEntityToCell(&rgp.world->cells[node->cellIndex], entIndex, mins, maxs);
            return node->cellIndex;
        }
        side = BoxOnPlaneSide(mins, maxs, node->u.node.plane);
        if (side == 3)
        {
            int childCell[2]; // front, back; one array: c2 packs it into localmins' slot as retail
            if (node->u.node.plane->type < 3)
            {
                vec3_t localmins, localmaxs;
                VectorCopy(mins, localmins);
                localmins[node->u.node.plane->type] = node->u.node.plane->dist;
                VectorCopy(maxs, localmaxs);
                localmaxs[node->u.node.plane->type] = node->u.node.plane->dist;
                assert( BoxOnPlaneSide( localmins, maxs, node->u.node.plane ) == 1 );
                childCell[1] = R_FilterEntityIntoCells_r(node->u.node.children[1], entIndex, mins, localmaxs);
                childCell[0] = childCell[1];
                if (localmins[node->u.node.plane->type] < maxs[node->u.node.plane->type])
                    childCell[0] = R_FilterEntityIntoCells_r(node->u.node.children[0], entIndex, localmins, maxs);
            }
            else
            {
                childCell[0] = R_FilterEntityIntoCells_r(node->u.node.children[0], entIndex, mins, maxs);
                childCell[1] = R_FilterEntityIntoCells_r(node->u.node.children[1], entIndex, mins, maxs);
            }
            return childCell[0] == childCell[1] ? childCell[0] : -2;
        }








        assert( side == 1 || side == 2 );
        node = node->u.node.children[side - 1];
    }
}

// Name unconfirmed; Retail out-of-line copy at 10008750, no direct callers in retail.
static bool R_BoundsTooLargeForCellSplit(const vec_t *mins, const vec_t *maxs)
{
    if (maxs[0] - mins[0] > 1536.0f)
    {
        if (maxs[1] - mins[1] > 1536.0f || maxs[2] - mins[2] > 1536.0f)
            return true;
    }
    else if (maxs[1] - mins[1] > 1536.0f && maxs[2] - mins[2] > 1536.0f)
        return true;
    return false;
}





// Retail 100087a0/283: bypass cell splitting only for two oversized dimensions.
static void R_CullModelEntity(int entIndex, DpvsPlane *planes, int planeCount)
{
    GfxSceneEntity *sceneEnt;
    GfxEntity *ent;
    vec3_t bounds[2];
    sceneEnt = &scene.sceneEnts[entIndex];
    assert( sceneEnt );
    assert( sceneEnt->cullState != CULL_STATE_IN );
    ent = &scene.def.entities[entIndex];

    assert( ent );
    assert( ent->reType <= RT_LAST_DYNAMIC_XMODEL );
    R_GetModelEntityBounds(entIndex, bounds[0], bounds[1]);
    if (!R_IsBoundsOutsideViewNoStack(planes, planeCount, bounds[0]))
    {
        if (R_BoundsTooLargeForCellSplit(bounds[0], bounds[1])
            || R_FilterEntityIntoCells_r(rgp.world->nodes, entIndex, bounds[0], bounds[1]) == -1)
        {
            R_UpdateXModelBounds(sceneEnt, ent);
            CG_CullIn(sceneEnt->cent);
            R_SkinSceneEnt(sceneEnt, ent);
            sceneEnt->cullState = CULL_STATE_IN;
            R_AddXModelSurfaces(entIndex);
        }
    }
    if (r_showCullXModels->current.enabled)
        R_AddDebugBox(&frontEndDataOut->debugGlobals, bounds[0], bounds[1], colorCyan);
}
























/* Target 0x100088c0; descriptive name, historical symbol unconfirmed. */
// Original name unknown: world bounds of a rotated brush model.
static void R_GetBModelWorldBounds(const GfxEntity *re, const GfxBrushModel *bmodel, float *mins, float *maxs)
{
    vec3_t corner, transformed;
    int cornerIndex;

    assert( re->reType == RT_BRUSHMODEL );

    assert( bmodel );
    ClearBounds(mins, maxs);
    for (cornerIndex = 0; cornerIndex < 8; ++cornerIndex)
    {
        corner[0] = bmodel->bounds[cornerIndex & 1][0];
        corner[1] = bmodel->bounds[(cornerIndex >> 1) & 1][1];
        corner[2] = bmodel->bounds[(cornerIndex >> 2) & 1][2];
        VectorCopy(re->origin, transformed);
        VectorMA(transformed, corner[0], re->axis[0], transformed);
        VectorMA(transformed, corner[1], re->axis[1], transformed);
        VectorMA(transformed, corner[2], re->axis[2], transformed);
        AddPointToBounds(transformed, mins, maxs);
    }
}











// Retail 100091d0/117; descriptive name, historical symbol unconfirmed.
static void R_CullBrushEntity(int entIndex, DpvsPlane *planes, int planeCount)
{
    GfxSceneEntity *sceneEnt;
    vec3_t bounds[2];

    sceneEnt = &scene.sceneEnts[entIndex];
    assert( sceneEnt->cullState != CULL_STATE_IN );
    R_GetBModelWorldBounds(&scene.def.entities[entIndex], sceneEnt->u.bmodel, bounds[0], bounds[1]);
    if (R_IsBoundsOutsideViewNoStack(planes, planeCount, bounds[0]))
        return;
    if (R_FilterEntityIntoCells_r(rgp.world->nodes, entIndex, bounds[0], bounds[1]) == -1)
        R_AddBModelSurfaces(sceneEnt, entIndex);
    if (r_showCullBModels->current.integer == 1)
        R_AddDebugBox(&frontEndDataOut->debugGlobals, bounds[0], bounds[1], colorCyan);
}









// Retail 10009250/88: only model and brush entities participate in cell routing.
static void R_CullSceneEntities(DpvsPlane *planes, int planeCount)
{
    const GfxEntity *ent;
    int entIndex, entityCount;

    entityCount = scene.def.entityCount;
    for (entIndex = 0; entIndex < entityCount; ++entIndex)
    {
        ent = &scene.def.entities[entIndex];
        assert( ent );
        if (ent->reType <= RT_LAST_DYNAMIC_XMODEL)
            R_CullModelEntity(entIndex, planes, planeCount);
        else if (ent->reType == RT_BRUSHMODEL)
            R_CullBrushEntity(entIndex, planes, planeCount);
    }
}

// Retail 100092b0/234: the cell's root AABB chooses recursive or flat culling.
static void R_AddVisibleSurfacesInCell(const GfxCell *cell, DpvsPlane *planes, int planeCount)
{
    GfxAabbTree *tree;
    int childIndex, smodelIndex, surfNodeIndex, surfIndex;

    if (dpvsGlob.debug.drawWorld)
    {
        tree = cell->aabbTree;
        if (tree->childCount && r_portalFineCull->current.enabled)
        {
            for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
                R_AddAabbTreeSurfaces_r(&tree->children[childIndex], planes, planeCount, 0);
        }
        else
        {
            if (dpvsGlob.debug.drawSModels)
            {
                for (smodelIndex = 0; smodelIndex < tree->staticModelCount; ++smodelIndex)
                    R_AddStaticModelWithCull(tree->staticModels[smodelIndex], planes, planeCount, 0);
            }
            surfIndex = tree->startSurfIndex;
            for (surfNodeIndex = 0; surfNodeIndex < tree->surfaceCount; ++surfNodeIndex, ++surfIndex)
                R_AddWorldSurfaceWithCull(surfIndex, planes, planeCount, 0);
        }
    }
    if (dpvsGlob.debug.drawEntities)
        R_DrawCellEntities(cell, planes, planeCount);
}








// Retail 100093a0/217: a visible cull group publishes all of its surfaces.
static void R_AddCullGroup(int cullGroupIndex, DpvsPlane *planes, int planeCount)
{
    const GfxCullGroup *group;
    int surfIndex, surfNodeIndex;

    assert( rg.cullGroups[cullGroupIndex].viewCount != scene.viewCount );
    group = &rgp.world->cullGroups[cullGroupIndex];
    if (R_IsBoundsOutsideViewNoStack(planes, planeCount, group->mins))
        return;
    if (r_showPortals->current.integer & 1)
        R_AddDebugBox(&frontEndDataOut->debugGlobals, group->mins, group->maxs, colorLtYellow);
    rg.cullGroups[cullGroupIndex].viewCount = scene.viewCount;
    surfIndex = group->startSurfIndex;
    for (surfNodeIndex = 0; surfNodeIndex < group->surfaceCount; ++surfNodeIndex, ++surfIndex)
        R_AddWorldSurfaceDirect(surfIndex);
}











static void R_AddStaticModelDirect(int smodelIndex)
{
    const GfxStaticModelInstance *smodelInst;
    GfxSceneEntity *sceneEnt;
    int entIndex;
    if (rg.smodelDyncs[smodelIndex].viewCount == scene.viewCount)
        return;
    rg.smodelDyncs[smodelIndex].viewCount = scene.viewCount;
    smodelInst = &rgp.world->smodelInsts[smodelIndex];
    if (smodelInst->cullDist != 0.0f)
    {
        assert( rg.lodParmsValid );
        if (Vec3Distance(smodelInst->origin, rg.lodParms.origin) * rg.lodParms.scale + rg.lodParms.bias > smodelInst->cullDist)
            return;
    }
    if (r_showCullSModels->current.enabled)
        R_AddDebugBox(&frontEndDataOut->debugGlobals, smodelInst->mins, smodelInst->maxs, colorLtGrey);
    if (r_showSModelNames->current.enabled)
        R_AddDebugString(&frontEndDataOut->debugGlobals, smodelInst->origin, colorWhite, 0.3f, XModelGetName(smodelInst->model));
    entIndex = R_AddStaticModelToScene(smodelIndex);
    if (entIndex >= 0)
    {
        sceneEnt = &scene.sceneEnts[entIndex];
        R_SkinStaticModel(sceneEnt, &scene.def.entities[entIndex], smodelIndex);
        sceneEnt->cullState = CULL_STATE_IN;
        R_AddXModelSurfaces(entIndex);
    }
}









static void R_AddStaticModelWithCull(int smodelIndex, DpvsPlane *planes,
    int planeCount, int stackLevel)
{
    const GfxStaticModelInstance *smodelInst;
    GfxSceneEntity *sceneEnt;
    int entIndex;
    GfxStaticModelDynamic *smodelDync;
    float dist;
    smodelDync = &rg.smodelDyncs[smodelIndex];
    if (smodelDync->viewCount == scene.viewCount)
        return;
    smodelInst = &rgp.world->smodelInsts[smodelIndex];
    if (smodelInst->cullDist != 0.0f)
    {
        assert( rg.lodParmsValid );
        dist = Vec3Distance(smodelInst->origin, rg.lodParms.origin) * rg.lodParms.scale + rg.lodParms.bias;
        assert( smodelInst->scale );
        if (dist > smodelInst->cullDist)
        {
            smodelDync->viewCount = scene.viewCount;
            return;
        }
    }
    if (R_CullBoxLeaf(smodelInst->mins, planes, planeCount, stackLevel))
        return;
    smodelDync->viewCount = scene.viewCount;
    if (r_showCullSModels->current.enabled)
        R_AddDebugBox(&frontEndDataOut->debugGlobals, smodelInst->mins, smodelInst->maxs, colorLtGrey);
    if (r_showSModelNames->current.enabled)
        R_AddDebugString(&frontEndDataOut->debugGlobals, smodelInst->origin, colorWhite, 0.3f, XModelGetName(smodelInst->model));
    entIndex = R_AddStaticModelToScene(smodelIndex);
    if (entIndex >= 0)
    {
        sceneEnt = &scene.sceneEnts[entIndex];
        R_SkinStaticModel(sceneEnt, &scene.def.entities[entIndex], smodelIndex);
        sceneEnt->cullState = CULL_STATE_IN;
        R_AddXModelSurfaces(entIndex);
    }
}

// Retail 10009690/55.
static void R_AddCellCullGroups(const GfxCell *cell, DpvsPlane *planes, int planeCount)
{
    int count = cell->cullGroupCount;
    const int *groups = cell->cullGroups;
    for (; count != 0; --count, ++groups)
    {
        int groupIndex = *groups;
        if (rg.cullGroups[groupIndex].viewCount != scene.viewCount)
            R_AddCullGroup(groupIndex, planes, planeCount);
    }
}

// Name unconfirmed; Retail uncalled copy 100096d0/38.
static void R_AddCellSurfacesAndCullGroups(const GfxCell *cell, DpvsPlane *planes, int planeCount)
{
    R_AddVisibleSurfacesInCell(cell, planes, planeCount);
    if (dpvsGlob.debug.drawWorld)
        R_AddCellCullGroups(cell, planes, planeCount);
}

// Retail 10009700/58; descriptive name, not recovered debug information.
static __declspec(noinline) bool R_IsPortalOccluded(const GfxPortal *portal)
{
    for (int index = 0; index < activeOccluders.count; ++index)
        if (R_PortalBehindAllPlanes(portal, activeOccluders.list[index]->viewPlanes,
                activeOccluders.list[index]->viewPlaneCount))
            return true;
    return false;
}

// Names unconfirmed; Retail out-of-line copies 10009740, 10009750, 10009760, no direct callers in retail.
static int R_PortalQueueParent(int index)
{
    return (index - 1) >> 1;
}

static int R_PortalQueueFirstChild(int index)
{
    return index * 2 + 1;
}




















static void R_AssertValidQueue()
{
    int queueIndex, parentIndex;
    for (queueIndex = 1; queueIndex < dpvsGlob.queuedCount; ++queueIndex)
    {
        parentIndex = R_PortalQueueParent(queueIndex);
        assert( dpvsGlob.portalQueue[parentIndex].dist <= dpvsGlob.portalQueue[queueIndex].dist );
    }
}



// Retail 10009770/161.
static void R_EnqueuePortal(GfxPortal *portal)
{
    int heapIndex, parentIndex;
    float dist;

    assert( portal );
    assert( !portal->writable.isQueued );
    assert( portal->hullPoints );
    assert( portal->hullPointCount >= 3 );
    if (dpvsGlob.queuedCount >= 256)
        R_Error(ERR_DROP, "More than %i queued portals", 256);
    portal->writable.isQueued = 1;
    dist = R_FurthestPointOnWinding(portal->vertices, portal->vertexCount, &portalViewPlane);
    heapIndex = dpvsGlob.queuedCount;
    for (;;)
    {
        parentIndex = R_PortalQueueParent(heapIndex);
        if (parentIndex < 0 || dpvsGlob.portalQueue[parentIndex].dist <= dist)
            break;
        dpvsGlob.portalQueue[heapIndex] = dpvsGlob.portalQueue[parentIndex];
        heapIndex = parentIndex;
    }



    sanityInt( heapIndex >= 0 && heapIndex <= dpvsGlob.queuedCount, heapIndex );
    dpvsGlob.portalQueue[heapIndex].portal = portal;
    dpvsGlob.portalQueue[heapIndex].dist = dist;
    ++dpvsGlob.queuedCount;
    R_AssertValidQueue();
}



// Retail 10009820/156.
static GfxPortal *R_NextQueuedPortal()
{
    GfxPortal *portal;
    int hole, child;

    assertInt( dpvsGlob.queuedCount > 0, dpvsGlob.queuedCount );
    portal = dpvsGlob.portalQueue[0].portal;
    portal->writable.isQueued = 0;
    --dpvsGlob.queuedCount;
    hole = 0;
    for (child = 1; child <= dpvsGlob.queuedCount; child = R_PortalQueueFirstChild(child))
    {
        if (child < dpvsGlob.queuedCount && dpvsGlob.portalQueue[child + 1].dist < dpvsGlob.portalQueue[child].dist)
            ++child;
        if (dpvsGlob.portalQueue[dpvsGlob.queuedCount].dist <= dpvsGlob.portalQueue[child].dist)
            break;
        dpvsGlob.portalQueue[hole] = dpvsGlob.portalQueue[child];
        hole = child;
    }
    dpvsGlob.portalQueue[hole] = dpvsGlob.portalQueue[dpvsGlob.queuedCount];
    R_AssertValidQueue();
    return portal;
}

// CoD4 names; Retail out-of-line copies 100098c0 and 10009900, no direct callers in retail.
static GfxHullPointsPool *R_AllocHullPoints()
{
    GfxHullPointsPool *pool;

    pool = nextFreeHullPoints;
    if (!pool)
        R_Error(ERR_DROP, "more than %i queued portals", 256);
    nextFreeHullPoints = nextFreeHullPoints->nextFree;
    return pool;
}

static void R_FreeHullPoints(GfxHullPointsPool *pool)
{
    pool->nextFree = nextFreeHullPoints;
    nextFreeHullPoints = pool;
}

// Retail: 10009910; descriptive name Likely by KisakCOD.
static void R_AddVertToPortalHullPoints(GfxPortal *portal, const float *v)
{
    vec2_t hull[64];
    int hullPointCount;
    GfxHullPointsPool *pool;
    if (!portal->hullPoints)
    {
        pool = R_AllocHullPoints();
        portal->hullPoints = pool->points;
        portal->hullPointCount = 0;
    }
    else if (portal->hullPointCount == 64)
    {
        hullPointCount = Com_ConvexHull(portal->hullPoints, 64, hull);
        if (hullPointCount == 64)
            R_Error(ERR_DROP, "More than %i points on a clipped portal's convex hull\n", 64);
        portal->hullPointCount = (byte)hullPointCount;
        memcpy(portal->hullPoints, hull, portal->hullPointCount * sizeof(vec2_t));
    }
    portal->hullPoints[portal->hullPointCount][0] = DotProduct(portal->hullAxis[0], v);
    portal->hullPoints[portal->hullPointCount][1] = DotProduct(v, portal->hullAxis[1]);
    ++portal->hullPointCount;
}

// CoD4 name; Retail out-of-line copy at 10009a10, no direct callers in retail.
static bool R_ShouldSkipPortal(const GfxPortal *portal, const DpvsPlane *planes, int planeCount)
{
    if (portal->writable.isAncestor)
        return true;
    if (R_DpvsPlaneDistToEye(&portal->plane) > 0.0f)
        return true;
    if (R_PortalBehindAnyPlane(portal, planes, planeCount))
        return true;
    if (R_IsPortalOccluded(portal))
        return true;
    return false;
}














static int R_ChopPortal(const GfxPortal *portal, const DpvsPlane *parentPlane,
    const DpvsPlane *planes, int planeCount, vec3_t v[2][128], const vec3_t **finalVerts)
{
    int vertexCount;
    const vec3_t *w;
    int planeIndex;
    assert( portal );
    assert( parentPlane );
    assert( planes || planeCount == 0 );
    vertexCount = portal->vertexCount;
    w = portal->vertices;
    w = R_ChopPortalWinding(w, &vertexCount, parentPlane, v[0]);
    if (!vertexCount)
        return 0;
    if (portalFarPlane)
    {
        w = R_ChopPortalWinding(w, &vertexCount, portalFarPlane, v[w == v[0]]);
        if (!vertexCount)
            return 0;
    }
    for (planeIndex = 0; planeIndex < planeCount; ++planeIndex)
    {
        w = R_ChopPortalWinding(w, &vertexCount, &planes[planeIndex], v[w == v[0]]);
        if (!vertexCount)
            return 0;
    }
    if (finalVerts)
        *finalVerts = w;
    return vertexCount;
}

// Retail 10009b30: this variant always clips to its parent plane.
static bool R_ChopPortalAndAddHullPoints(GfxPortal *portal, const DpvsPlane *parentPlane,
    const DpvsPlane *planes, int planeCount)
{
    vec3_t v[2][128];
    const vec3_t *w;
    int vertexCount = R_ChopPortal(portal, parentPlane, planes, planeCount, v, &w);
    if (!vertexCount)
        return false;
    for (int vertexIndex = 0; vertexIndex < vertexCount; ++vertexIndex)
        R_AddVertToPortalHullPoints(portal, w[vertexIndex]);
    return true;
}

// Retail 10009bc0/301. Shared clipping buffers are reused down the traversal.
static bool R_IsCellInList(const GfxCell *cell, const GfxCell **list, int count)
{
    for (int index = 0; index < count; ++index)
        if (cell == list[index])
            return true;
    return false;
}

// Name and param order unconfirmed; Retail out-of-line copy at 10009bb0 (cell first gives retail regs), no direct callers.
static int R_AddCellToList(const GfxCell *cell, const GfxCell **list, int count)
{
    list[count] = cell;
    return count + 1;
}

int R_GetFurtherCellList_r(const GfxCell *cell, const DpvsPlane *parentPlane,
    const DpvsPlane *planes, int planeCount, vec3_t v[2][128], const GfxCell **list, int count)
{
    for (int portalIndex = 0; portalIndex < cell->portalCount; ++portalIndex)
    {
        const GfxPortal *portal = &cell->portals[portalIndex];
        if (R_IsCellInList(portal->cell, list, count) || portal->writable.isAncestor)
            continue;
        if (DotProduct4(portal->plane.coeffs, dpvsViewOrg) > 0.0f)
            continue;
        if (R_PortalBehindAnyPlane(portal, planes, planeCount) || R_IsPortalOccluded(portal))
            continue;
        if (R_ChopPortal(portal, parentPlane, planes, planeCount, v, 0))
        {
            count = R_AddCellToList(portal->cell, list, count);
            count = R_GetFurtherCellList_r(portal->cell, parentPlane, planes, planeCount, v, list, count);
        }
    }
    return count;
}

// Retail 10009cf0/167: cells beyond an unclipped opening reuse the current frustum.
static void R_VisitAllFurtherCells(const GfxCell *cell, const DpvsPlane *parentPlane,
    DpvsPlane *planes, int planeCount)
{
    const GfxCell *cells[1024];
    vec3_t winding[2][128];
    int count = R_GetFurtherCellList_r(cell, parentPlane, planes, planeCount, winding, cells, 0);
    for (int i = 0; i < count; ++i)
    {
        R_AddCellSurfacesAndCullGroups(cells[i], planes, planeCount);
    }
}





















// Names unconfirmed; Retail out-of-line copies 10009da0, 10009db0, 10009dd0, no direct callers in retail.
static void R_SetAncestorListStatus(GfxPortal *portal, bool isAncestor)
{
    while (portal)
    {
        assert( portal->writable.isAncestor != isAncestor );
        portal->writable.isAncestor = isAncestor;
        portal = portal->writable.queuedParent;
    }
}

static void R_MarkPortalAncestors(GfxPortal *portal)
{
    R_SetAncestorListStatus(portal, true);
}

static void R_ClearPortalAncestors(GfxPortal *portal)
{
    R_SetAncestorListStatus(portal, false);
}





// Retail 10009df0/547: ancestors are marked only while visiting this cell.
static void R_VisitPortalsForCell(const GfxCell *cell, GfxPortal *parentPortal,
    const DpvsPlane *parentPlane, DpvsPlane *planes, int planeCount,
    DpvsClipChildren clipChildren)
{
    GfxPortal *portal;
    int portalIndex;

    ++numCellsVisited;
    R_SetupOccludersForCell(cell, planes, planeCount);
    R_AddCellSurfacesAndCullGroups(cell, planes, planeCount);
    R_MarkPortalAncestors(parentPortal);
    if (clipChildren == DPVS_DONT_CLIP_CHILDREN)
    {
        R_VisitAllFurtherCells(cell, parentPlane, planes, planeCount);
        R_ClearPortalAncestors(parentPortal);
        return;
    }
    assertInt( clipChildren == DPVS_CLIP_CHILDREN, clipChildren );
    for (portalIndex = 0; portalIndex < cell->portalCount; ++portalIndex)
    {
        portal = &cell->portals[portalIndex];
        if (R_ShouldSkipPortal(portal, planes, planeCount))
            continue;
        if (dpvsViewOrg[3] != 0.0f && R_DpvsPlaneDistToEye(&portal->plane) > -0.125f)
        {



            sanity( !portal->writable.isQueued );
            if (WindingContainsCoplanarPoint(portal->vertices, portal->vertexCount, portal->plane.coeffs, dpvsViewOrg))
            {
                portal->writable.queuedParent = NULL;
                R_VisitPortalsForCell(portal->cell, portal, &portal->plane, planes, planeCount, clipChildren);
            }


            sanity( !portal->writable.isAncestor );
            sanity( parentPortal == NULL || parentPortal->writable.isAncestor );
        }
        else if (R_ChopPortalAndAddHullPoints(portal, parentPlane, planes, planeCount))
        {
            if (!portal->writable.isQueued)
            {
                portal->writable.queuedParent = parentPortal;
                R_EnqueuePortal(portal);
            }
            else if (portal->writable.queuedParent != parentPortal)
            {
                portal->writable.queuedParent = NULL;
            }
        }
    }
    R_ClearPortalAncestors(parentPortal);
}









// Retail 1000a020/919: arena owns hulls; stack owns the queue and clipped planes.
static void R_VisitPortals(const GfxCell *cell, const DpvsPlane *parentPlane,
    DpvsPlane *planes, int planeCount)
{
    static const float color[4] = {0.0f, 1.0f, 1.0f, 0.25f};
    GfxHullPointsPool pool[256];
    PortalHeapNode queue[256];
    vec3_t winding[64];
    vec2_t hull[64];
    DpvsClipChildren clipChildren;
    vec3_t base;
    DpvsPlane clipPlanes[16];
    GfxPortal *portal;
    int poolIndex, walkCount, hullPointCount, vertexIndex, clipPlaneCount;

    for (poolIndex = 0; poolIndex < 255; ++poolIndex)
        pool[poolIndex].nextFree = &pool[poolIndex + 1];
    pool[255].nextFree = NULL;
    nextFreeHullPoints = pool;
    dpvsGlob.portalQueue = queue;
    dpvsGlob.queuedCount = 0;
    R_VisitPortalsForCell(cell, NULL, parentPlane, planes, planeCount, DPVS_CLIP_CHILDREN);
    walkCount = 0;
    while (dpvsGlob.queuedCount)
    {
        portal = R_NextQueuedPortal();
        assert( portal );
        hullPointCount = Com_ConvexHull(portal->hullPoints, portal->hullPointCount, hull);
        R_FreeHullPoints((GfxHullPointsPool *)portal->hullPoints);
        portal->hullPoints = NULL;
        if (!hullPointCount)
            continue;
        if (++walkCount == r_portalWalkLimit->current.integer)
        {
            while (dpvsGlob.queuedCount)
            {
                portal = R_NextQueuedPortal();
                R_FreeHullPoints((GfxHullPointsPool *)portal->hullPoints);
                portal->hullPoints = NULL;
            }
            return;
        }









        assertFloat( R_DpvsPlaneDistToEye( &portal->plane ) <= 0.125f * 0.999f, R_DpvsPlaneDistToEye( &portal->plane ) );
        VectorScale(portal->plane.coeffs, -portal->plane.coeffs[3], base);
        for (vertexIndex = 0; vertexIndex < hullPointCount; ++vertexIndex)
        {
            VectorMA(base, hull[vertexIndex][0], portal->hullAxis[0], winding[vertexIndex]);
            VectorMA(winding[vertexIndex], hull[vertexIndex][1], portal->hullAxis[1], winding[vertexIndex]);
        }
        if (r_showPortals->current.integer && !r_portalBevelsOnly->current.enabled)
            R_AddDebugPolygon(&frontEndDataOut->debugGlobals, color, hullPointCount, winding);
        clipPlaneCount = R_PortalClipPlanes(clipPlanes, hullPointCount, winding, &clipChildren);
        R_VisitPortalsForCell(portal->cell, portal, &portal->plane, clipPlanes, clipPlaneCount, clipChildren);
    }
}

// Retail 1000a3c0/389; name Likely by KisakCOD.
static void R_SetupDpvsForPoint(const GfxViewParms *viewParms)
{
    float zfar;

    VectorCopy(viewParms->origin, dpvsViewOrg);
    dpvsViewOrg[3] = 1.0f;
    VectorCopy(viewParms->axis[0], portalViewPlane.coeffs);
    R_DpvsPlaneSetDistAndSides(dpvsViewOrg, 0.1f, &portalViewPlane);
    portalViewPlane.u.frontal = 255;
    portalNearPlane = &portalViewPlane;
    zfar = R_GetFarPlaneDist();
    if (zfar <= 0.0f)
    {
        portalFarPlane = NULL;
    }
    else
    {
        VectorNegate(viewParms->axis[0], portalFogPlane.coeffs);
        R_DpvsPlaneSetDistAndSides(dpvsViewOrg, zfar, &portalFogPlane);
        portalFogPlane.u.frontal = 255;
        portalFarPlane = &portalFogPlane;
    }
}

// Retail 1000a550/194: directional visibility has no near/far clipping planes.
static void R_SetupDpvsForDir(const GfxViewParms *viewParms)
{
    VectorNegate(viewParms->axis[0], dpvsViewOrg);
    dpvsViewOrg[3] = 0.0f;
    VectorCopy(viewParms->axis[0], portalViewPlane.coeffs);
    R_DpvsPlaneSetDistAndSides(dpvsViewOrg, 262144.0f, &portalViewPlane);
    portalNearPlane = NULL;
    portalFarPlane = NULL;
}

// Name unconfirmed; Retail out-of-line copy at 1000a620, no direct callers in retail.
static void R_SetupViewPlanes(const GfxViewParms *viewParms, const vec4_t *sides, int sideCount, DpvsPlane *planes)
{
    activeOccluders.count = 0;
    portalViewProjectionMatrix = &viewParms->viewProjectionMatrix;
    portalInverseViewProjectionMatrix = &viewParms->inverseViewProjectionMatrix;
    R_FrustumClipPlanes(&viewParms->viewProjectionMatrix, sides, sideCount, planes);
    if (viewParms->projectionMatrix.m[3][3] == 0.0f)
        R_SetupDpvsForPoint(viewParms);
    else
        R_SetupDpvsForDir(viewParms);
}

// Retail 1000a680/248: route entities before walking all/single/connected cells.
static void R_AddWorldSurfacesByCell(int cameraCell, DpvsPlane *planes, int planeCount)
{
    const GfxSceneModelCellRef *ref;
    const GfxCell *cell;
    const GfxEntity *ent;
    const GfxSceneEntity *sceneEnt;
    int cellIndex;

    R_CullSceneEntities(planes, planeCount);
    if (r_skipPvs->current.enabled)
        return;
    if (cameraCell >= 0)
    {
        cell = &rgp.world->cells[cameraCell];
        if (r_singleCell->current.enabled)
        {
            portalFarPlane = NULL;
            R_AddCellSurfacesAndCullGroups(cell, planes, planeCount);
        }
        else
        {
            R_VisitPortals(cell, &portalViewPlane, planes, planeCount);
        }
    }
    else
    {
        for (cellIndex = 0; cellIndex < rgp.world->cellCount; ++cellIndex)
            R_AddCellSurfacesAndCullGroups(&rgp.world->cells[cellIndex], planes, planeCount);
    }
    if (r_showCullXModels->current.enabled || r_showCullBModels->current.integer)
    {
        for (cellIndex = 0; cellIndex < rgp.world->cellCount; ++cellIndex)
        {
            for (ref = rgp.world->cells[cellIndex].modelRefs; ref; ref = (const GfxSceneModelCellRef *)ref->next)
            {
                ent = &scene.def.entities[ref->entIndex];
                if (ent->reType <= RT_LAST_DYNAMIC_XMODEL && !r_showCullXModels->current.enabled)
                    continue;
                if (ent->reType == RT_BRUSHMODEL && !r_showCullBModels->current.enabled)
                    continue;
                sceneEnt = &scene.sceneEnts[ref->entIndex];
                R_AddDebugBox(&frontEndDataOut->debugGlobals, sceneEnt->curMins, sceneEnt->curMaxs,
                    sceneEnt->cullState == CULL_STATE_IN ? colorGreen : colorRed);
            }
        }
    }
}
































// Retail 1000a780: sky surfaces omit the final fog/far clip plane.
static void R_AddSkySurfaces(DpvsPlane *clipPlanes, int clipPlaneCount)
{
    int skySurfIndex;
    if (!dpvsGlob.farPlane)
        return;
    assert( Vec4Compare( clipPlanes[clipPlaneCount - 1].coeffs, dpvsGlob.farPlane->coeffs ) );
    for (skySurfIndex = 0; skySurfIndex < rgp.world->skySurfCount; ++skySurfIndex)
        R_AddWorldSurfaceWithCull(rgp.world->skyStartSurfs[skySurfIndex], clipPlanes, clipPlaneCount - 1, 0);
}

// Name unconfirmed; Retail out-of-line copy at 1000a7d0, inlined into R_AddWorldSurfacesDpvs (its push ecx pad needs that edge).
static void R_AddWorldSurfacesAndSky(int cameraCell, DpvsPlane *planes, int planeCount)
{
    numBevelsAdded = 0;
    numPlanesTested = 0;
    numCellsVisited = 0;
    R_AddWorldSurfacesByCell(cameraCell, planes, planeCount);
    R_AddSkySurfaces(planes, planeCount);
    if (r_pvsStats->current.enabled)
    {
        if (prevBevelsAdded != numBevelsAdded || prevPlanesTested != numPlanesTested || prevCellsVisited != numCellsVisited)
        {
            ri.Printf(0, "%5i planes tested %3i cells visited %2i bevels added\n", numPlanesTested, numCellsVisited, numBevelsAdded);
            prevBevelsAdded = numBevelsAdded;
            prevPlanesTested = numPlanesTested;
            prevCellsVisited = numCellsVisited;
        }
    }
}

void R_ClearDpvsScene()
{
    int cellIndex;

    dpvsScene.modelRefCount = 0;
    if (rgp.world)
    {
        for (cellIndex = 0; cellIndex < rgp.world->cellCount; cellIndex++)
            rgp.world->cells[cellIndex].modelRefs = 0;
    }
}

void R_CullSceneLights(const DpvsPlane *planes, int planeCount)
{
    for (int i = 0; i < scene.dlightCount; ++i)
    {
        const GfxLight *light = &scene.dlights[i];
        scene.dlightCulled[i] = R_CullPointAndRadius(light->position,
            light->position[3], planes, planeCount) == 2;
    }
}




















// Retail 1000a8d0/399: arena buffers outlive portal walking and all light culling.
void R_AddWorldSurfacesDpvs(const GfxViewParms *viewParms, int cameraCell)
{
    GfxOccluder *occluders[1024];
    DpvsPlane occluderPlanes[0x1e000 / sizeof(DpvsPlane)];
    DpvsPlane planes[6];
    int planeCount;
    memset(&dpvsGlob, 0xb0, sizeof(dpvsGlob));
    assert( rgp.world );
    assert( viewParms );
    activeOccluders.list = occluders;
    activeOccluderPlanes.planes = occluderPlanes;
    dpvsGlob.debug.drawWorld = r_drawWorld->current.enabled;
    dpvsGlob.debug.drawEntities = r_drawEntities->current.enabled;
    dpvsGlob.debug.drawBModels = r_drawBModels->current.enabled && dpvsGlob.debug.drawEntities;
    dpvsGlob.debug.drawSModels = r_drawSModels->current.enabled && dpvsGlob.debug.drawEntities;
    dpvsGlob.debug.drawXModels = r_drawXModels->current.enabled && dpvsGlob.debug.drawEntities;
    R_SetupViewPlanes(viewParms, standardFrustumSidePlanes, 4, planes);
    planeCount = R_AddNearAndFarClipPlanes(planes, 4);
    rg.debugViewParms = viewParms;
    R_AddWorldSurfacesAndSky(cameraCell, planes, planeCount);
    R_CullSceneLights(planes, planeCount);
    if (r_vc_makelog->current.integer)
        RB_ShowLightVisCachePoints(viewParms, planes, planeCount);
    memset(&dpvsGlob, 0xb0, sizeof(dpvsGlob));
}

float R_GetFarPlaneDist()
{
    float farDist;

    farDist = r_zfar->current.value;
    if (farDist == 0.0f && rg.fogIndex && rg.fogSettings[2].registered && rg.fogSettings[2].techniqueOffset == 1)
        farDist = rg.fogSettings[2].fogEnd;
    if (farDist < dpvsCullDist)
        farDist = dpvsCullDist;
    return farDist;
}

void R_SetCullDist(float dist)
{
    if (dist <= 0.0f)
        dpvsCullDist = 0.0f;
    else
        dpvsCullDist = dist;
}
