#include "gfx.h"

struct ClipPoint
{
    vec3_t xyz;
    vec2_t lmapCoord;
    vec3_t normal;
};
static void R_LerpMarkPoints(const ClipPoint *from, const ClipPoint *to, float fraction, ClipPoint *out);
static int R_ChopPolyBehindPlane(int inPointCount, ClipPoint *inPoints, ClipPoint *outPoints, const float *normal, float dist);
static int R_AddMarkFragment(ClipPoint (*clipPoints)[9], const vec3_t *normals, const float *dists, int maxPoints, GfxWorldVertex *verts, GfxMarkFragment *fragment);
static void R_GetMarkFragmentBounds(const vec3_t *points, const float *axis, float radius, float *mins, float *maxs);
void R_AABBTreeSurfaces_r(GfxAabbTree *tree, const float *mins, const float *maxs, GfxSurface **surfList, int surfListSize, int *surfCount);
static void R_AddSurfaceToList(GfxSurface *surf, GfxSurface **surfList, int *surfCount);
static void R_CellSurfaces(GfxCell *cell, const float *mins, const float *maxs, GfxSurface **surfList, int surfListSize, int *surfCount);
void R_BoxSurfaces_r(mnode_t *node, const float *mins, const float *maxs,
    GfxSurface **surfList, int surfListSize, int *surfCount);
int R_MarkFragments(vec3_t *points, const float *origin, vec3_t *axis, float radius,
    int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragments, MaterialHandle markMaterial);


static void R_LerpMarkPoints(const ClipPoint *from, const ClipPoint *to, float fraction, ClipPoint *out) // original name unknown
{

    Vec3Lerp(from->xyz, to->xyz, fraction, out->xyz);
    Vec2Lerp(from->lmapCoord, to->lmapCoord, fraction, out->lmapCoord);
    Vec3Lerp(from->normal, to->normal, fraction, out->normal);
}

static int R_ChopPolyBehindPlane(int inPointCount, ClipPoint *inPoints, ClipPoint *outPoints, const float *normal, float dist)
{
    int counts[3];
    int sides[10];
    float dists[10];
    int pointIndex;
    int outPointCount;

#line 54
    assertInt( inPointCount <= 3 + 6, inPointCount );
    counts[0] = 0;
    counts[1] = 0;
    counts[2] = 0;
    for (pointIndex = 0; pointIndex < inPointCount; ++pointIndex)
    {
        dists[pointIndex] = DotProduct(inPoints[pointIndex].xyz, normal) - dist;
        if (dists[pointIndex] > 0.5f)
            sides[pointIndex] = 0;
        else if (dists[pointIndex] < -0.5f)
            sides[pointIndex] = 1;
        else
            sides[pointIndex] = 2;
        ++counts[sides[pointIndex]];
    }
    sides[pointIndex] = sides[0];
    dists[pointIndex] = dists[0];
    if (!counts[0])
        return 0;
    if (!counts[1])
    {
        memcpy(outPoints, inPoints, inPointCount * sizeof(ClipPoint));
        return inPointCount;
    }
    outPointCount = 0;
    for (pointIndex = 0; pointIndex < inPointCount; ++pointIndex)
    {
        if (sides[pointIndex] == 2)
        {
#line 95
            assertInt( outPointCount < 3 + 6, outPointCount );
            outPoints[outPointCount] = inPoints[pointIndex];
            ++outPointCount;
            continue;
        }
        if (sides[pointIndex] == 0)
        {
#line 103
            assertInt( outPointCount < 3 + 6, outPointCount );
            outPoints[outPointCount] = inPoints[pointIndex];
            ++outPointCount;
        }
        if (sides[pointIndex + 1] != 2 && sides[pointIndex + 1] != sides[pointIndex])
        {
#line 112
            assertInt( outPointCount < 3 + 6, outPointCount );
            assertFloat( dists[pointIndex] != dists[pointIndex + 1], dists[pointIndex] );
            R_LerpMarkPoints(&inPoints[pointIndex], &inPoints[(pointIndex + 1) % inPointCount],
                dists[pointIndex] / (dists[pointIndex] - dists[pointIndex + 1]), &outPoints[outPointCount]);
            ++outPointCount;
        }
    }
    return outPointCount;
}

void R_AABBTreeSurfaces_r(GfxAabbTree *tree, const float *mins, const float *maxs, GfxSurface **surfList, int surfListSize, int *surfCount)
{
    GfxSurface *surfNodes;
    GfxSurface *surf;
    srfTriangles_t *tris;
    int surfNodeIndex;
    int childIndex;

    if (tree->maxs[0] < mins[0] || tree->mins[0] > maxs[0]
        || tree->maxs[1] < mins[1] || tree->mins[1] > maxs[1]
        || tree->maxs[2] < mins[2] || tree->mins[2] > maxs[2])
    {
        return;
    }
    if (tree->childCount)
    {
        for (childIndex = 0; childIndex < tree->childCount; ++childIndex)
            R_AABBTreeSurfaces_r(&tree->children[childIndex], mins, maxs, surfList, surfListSize, surfCount);
        return;
    }
    surfNodeIndex = 0;
    surfNodes = &rgp.world->surfaces[tree->startSurfIndex];
    for (; surfNodeIndex < tree->surfaceCount; ++surfNodeIndex)
    {
        if (*surfCount >= surfListSize)
            return;
        surf = &surfNodes[surfNodeIndex];
        if (surf->material->info.gameFlags & 4)
            continue;
        tris = surf->tris;
        if (tris->bounds[1][0] < mins[0] || tris->bounds[0][0] > maxs[0]
            || tris->bounds[1][1] < mins[1] || tris->bounds[0][1] > maxs[1]
            || tris->bounds[1][2] < mins[2] || tris->bounds[0][2] > maxs[2])
        {
            continue;
        }
        surfList[(*surfCount)++] = surf;
    }
}

static void R_AddSurfaceToList(GfxSurface *surf, GfxSurface **surfList, int *surfCount)
{
    int listIndex;

    for (listIndex = 0; listIndex < *surfCount; ++listIndex)
    {
        if (surfList[listIndex] == surf)
            return;
    }
    surfList[(*surfCount)++] = surf;
}

static void R_CellSurfaces(GfxCell *cell, const float *mins, const float *maxs, GfxSurface **surfList, int surfListSize, int *surfCount)
{
    GfxCullGroup *group;
    GfxSurface *surfNodes;
    GfxSurface *surf;
    srfTriangles_t *tris;
    int cullGroupIndex;
    int surfNodeIndex;

    if (cell->writable.markCount == rg.markCount)
        return;
    cell->writable.markCount = rg.markCount;
#ifdef GFX_TOOLS
    for (cullGroupIndex = 0; cullGroupIndex < cell->cullGroupCount; ++cullGroupIndex)
    {
        GfxWorld *world = rgp.world;
#else
    for (cullGroupIndex = 0; cullGroupIndex < cell->cullGroupCount; cullGroupIndex = *(const volatile int *)&cullGroupIndex + 1)
    {
        GfxWorld *world = *(GfxWorld * const volatile *)&rgp.world;
#endif
        group = &world->cullGroups[cell->cullGroups[cullGroupIndex]];
        if (group->maxs[0] < mins[0] || group->mins[0] > maxs[0]
            || group->maxs[1] < mins[1] || group->mins[1] > maxs[1]
            || group->maxs[2] < mins[2] || group->mins[2] > maxs[2])
        {
            continue;
        }
        surfNodes = &world->surfaces[group->startSurfIndex];
        for (surfNodeIndex = 0; surfNodeIndex < group->surfaceCount; ++surfNodeIndex)
        {
            if (*surfCount >= surfListSize)
                break;
            surf = &surfNodes[surfNodeIndex];
            if (surf->material->info.gameFlags & 4)
                continue;
            tris = surf->tris;
            if (tris->bounds[1][0] < mins[0] || tris->bounds[0][0] > maxs[0]
                || tris->bounds[1][1] < mins[1] || tris->bounds[0][1] > maxs[1]
                || tris->bounds[1][2] < mins[2] || tris->bounds[0][2] > maxs[2])
            {
                continue;
            }
            R_AddSurfaceToList(surf, surfList, surfCount);
        }
    }
    R_AABBTreeSurfaces_r(cell->aabbTree, mins, maxs, surfList, surfListSize, surfCount);
}

void R_BoxSurfaces_r(mnode_t *node, const float *mins, const float *maxs,
    GfxSurface **surfList, int surfListSize, int *surfCount)
{
    int side;

    while (node->cellIndex == -2)
    {
        side = BoxOnPlaneSide(mins, maxs, node->u.node.plane);
        if (side == 1)
            node = node->u.node.children[0];
        else
        {
            if (side != 2)
                R_BoxSurfaces_r(node->u.node.children[0], mins, maxs, surfList, surfListSize, surfCount);
            node = node->u.node.children[1];
        }
    }
    if (node->cellIndex != -1)
        R_CellSurfaces(&rgp.world->cells[node->cellIndex], mins, maxs, surfList, surfListSize, surfCount);
}


TOOLS_STATIC int R_BoxSurfaces(const float *mins, const float *maxs, GfxSurface **surfList, int surfListSize)
{
    int surfCount;
    ++rg.markCount;
    surfCount = 0;
#line 257
    assert( rgp.world );
    R_BoxSurfaces_r(rgp.world->nodes, mins, maxs, surfList, surfListSize, &surfCount);
    assertMsg( surfCount <= surfListSize, va("%i > %i", surfCount, surfListSize) );
    return surfCount;
}

static int R_AddMarkFragment(ClipPoint (*clipPoints)[9], const vec3_t *normals, const float *dists, int maxPoints, GfxWorldVertex *verts, GfxMarkFragment *fragment) // original name unknown
{
    int pingPong;
    int clipPointCount;
    int planeIndex;
    int pointIndex;

    pingPong = 0;
    clipPointCount = 3;
    for (planeIndex = 0; planeIndex < 6; ++planeIndex)
    {
        clipPointCount = R_ChopPolyBehindPlane(clipPointCount, clipPoints[pingPong], clipPoints[!pingPong], normals[planeIndex], dists[planeIndex]);
#line 277
        assertInt( clipPointCount <= 3 + 6, clipPointCount );
        pingPong ^= 1;
        if (!clipPointCount)
            return -1;
    }
    if (clipPointCount > maxPoints)
        return -1;
    fragment->pointCount = (byte)clipPointCount;
    for (pointIndex = 0; pointIndex < clipPointCount; ++pointIndex)
    {
        VectorCopy(clipPoints[pingPong][pointIndex].xyz, verts[pointIndex].xyz);
        Vector2Copy(clipPoints[pingPong][pointIndex].lmapCoord, verts[pointIndex].lmapCoord);
        VectorCopy(clipPoints[pingPong][pointIndex].normal, verts[pointIndex].normal);
    }
    return pingPong;
}

static void R_GetMarkFragmentBounds(const vec3_t *points, const float *axis, float radius, float *mins, float *maxs)
{
    vec3_t scaledAxis;
    vec3_t xyz;
    int pointIndex;

    ClearBounds(mins, maxs);
    VectorScale(axis, radius, scaledAxis);
    for (pointIndex = 0; pointIndex < 4; ++pointIndex)
    {
        VectorAdd(points[pointIndex], scaledAxis, xyz);
        AddPointToBounds(xyz, mins, maxs);
        VectorSubtract(points[pointIndex], scaledAxis, xyz);
        AddPointToBounds(xyz, mins, maxs);
    }
}

int R_MarkFragments(vec3_t *points, const float *origin, vec3_t *axis, float radius,
    int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragments, MaterialHandle markMaterial)
{
    int surfCount;
    int surfIndex;
    int triIndex;
    GfxSurface *surfaces[4096];
    vec3_t mins;
    vec3_t maxs;
    int returnedFragments;
    int returnedPoints;
    vec3_t normals[6];
    float dists[6];
    int pointIndex;
    ClipPoint clipPoints[2][9];
    vec3_t scaledNormal;
    float scaledDot;
    GfxWorldVertex *triVerts;
    srfTriangles_t *tris;
    vec3_t edge01;
    vec3_t edge21;
    float texCoordScale;
    vec3_t delta;
    GfxWorldVertex *outVerts;
    GfxMarkFragment *fragment;

    R_GetMarkFragmentBounds(points, axis[0], radius, mins, maxs);
#ifndef GFX_TOOLS
    ++rg.markCount;
    surfCount = 0;
    R_BoxSurfaces_r(rgp.world->nodes, mins, maxs, surfaces, ARRAY_COUNT(surfaces), &surfCount);
#else
    surfCount = R_BoxSurfaces(mins, maxs, surfaces, ARRAY_COUNT(surfaces));
#endif
    for (pointIndex = 0; pointIndex < 4; ++pointIndex)
    {
        VectorSubtract(points[(pointIndex + 1) % 4], points[pointIndex], edge01);
        Vec3Cross(edge01, axis[0], normals[pointIndex]);
        Vec3Normalize(normals[pointIndex]);
        dists[pointIndex] = DotProduct(normals[pointIndex], points[pointIndex]);
    }
    VectorCopy(axis[0], normals[4]);
#ifdef GFX_TOOLS
    dists[4] = DotProduct(normals[4], points[0]) - radius;
#else
    dists[4] = (((*(const volatile float *)&normals[4][1]) * points[0][1] + normals[4][2] * points[0][2]) + normals[4][0] * points[0][0]) - radius;
#endif
#ifndef GFX_TOOLS
    normals[5][0] = -axis[0][0];
    normals[5][1] = -axis[0][1];
    normals[5][2] = -axis[0][2];
#else
    VectorNegate(axis[0], normals[5]);
#endif
    dists[5] = DotProduct(normals[5], points[0]) - radius;
#ifndef GFX_TOOLS
    texCoordScale = 0.5f / radius;
#else
    texCoordScale = (0.5f / radius);
#endif
    returnedPoints = 0;
    returnedFragments = 0;
#ifndef GFX_TOOLS
    int unused0 = returnedFragments, unused1 = returnedFragments, unused2 = returnedFragments, unused3 = returnedFragments;
#endif
    for (surfIndex = 0; surfIndex < surfCount; ++surfIndex)
    {
        if (surfaces[surfIndex]->material->stateBits[1] & 0x30)
            continue;
        assert( *surfaces[surfIndex]->data == SF_TRIANGLES );
        tris = surfaces[surfIndex]->tris;
        triVerts = &rgp.world->vd.vertices[tris->firstVertex];
        for (triIndex = 0; triIndex < tris->indexCount; triIndex += 3)
        {
            VectorSubtract(triVerts[((unsigned short *)tris->indices)[triIndex]].xyz, triVerts[((unsigned short *)tris->indices)[triIndex + 1]].xyz, edge01);
            VectorSubtract(triVerts[((unsigned short *)tris->indices)[triIndex + 2]].xyz, triVerts[((unsigned short *)tris->indices)[triIndex + 1]].xyz, edge21);
            Vec3Cross(edge01, edge21, scaledNormal);
            scaledDot = DotProduct(scaledNormal, axis[0]);
            if (scaledDot < 0.0f)
                continue;
#ifndef GFX_TOOLS
            if (scaledDot * scaledDot < 0.25f * (scaledNormal[0] * scaledNormal[0] + scaledNormal[1] * scaledNormal[1] + scaledNormal[2] * scaledNormal[2]))
#else
            if (scaledDot * scaledDot < Vec3LengthSq(scaledNormal) * 0.25f)
#endif
                continue;
            for (pointIndex = 0; pointIndex < 3; ++pointIndex)
            {
                VectorCopy(triVerts[((unsigned short *)tris->indices)[triIndex + pointIndex]].xyz, clipPoints[0][pointIndex].xyz);
                Vector2Copy(triVerts[((unsigned short *)tris->indices)[triIndex + pointIndex]].lmapCoord, clipPoints[0][pointIndex].lmapCoord);
                VectorCopy(triVerts[((unsigned short *)tris->indices)[triIndex + pointIndex]].normal, clipPoints[0][pointIndex].normal);
            }
            fragment = &fragments[returnedFragments];
            outVerts = &verts[returnedPoints];
            if (R_AddMarkFragment(clipPoints, normals, dists, maxPoints - returnedPoints, outVerts, fragment) < 0)
                continue;
            for (pointIndex = 0; pointIndex < fragment->pointCount; ++pointIndex, ++outVerts)
            {
                VectorSubtract(outVerts->xyz, origin, delta);
                outVerts->texCoord[0] = DotProduct(delta, axis[1]) * texCoordScale + 0.5f;
                outVerts->texCoord[1] = DotProduct(delta, axis[2]) * texCoordScale + 0.5f;
                Vec3Cross(outVerts->normal, axis[1], outVerts->binormal);
                Vec3Cross(outVerts->binormal, outVerts->normal, outVerts->tangent);
            }
            fragment->markMaterial = markMaterial;
            fragment->lmapIndex = surfaces[surfIndex]->lightmapIndex;
            fragment->firstPoint = returnedPoints;
            returnedPoints += fragment->pointCount;
            ++returnedFragments;
            if (returnedFragments == maxFragments || returnedPoints > maxPoints - 3)
                return returnedFragments;
        }
    }
    return returnedFragments;
}

int marker_r_marks;
