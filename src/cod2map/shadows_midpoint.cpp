/*
shadows_midpoint.c - Shadow midpoint auxiliary vertex system

By Rose.

The midpoint shadow system projects caster windings through the shadow
view-projection matrix, clips them against occluders, fixes T-junctions,
simplifies concave holes, and triangulates the results for shadow mesh
emission. Uses SmAuxVert_t for projected vertex data.
*/


#include <math.h>
#include "cod2map.h"

extern "C" void InfinitePerspectiveMatrix( float mtx[4][4], float fov_x, float fov_y, float zNear );
extern "C" void MatrixIdentity44( float out[4][4] );
extern "C" void MatrixMultiply44( const float in1[4][4], const float in2[4][4], float out[4][4] );
extern "C" void MatrixInverse44( const float *mat, float *dst );
extern "C" void MatrixTranspose44( const float in[4][4], float out[4][4] );

extern "C" {



static struct
{
  vec3_t            gridMins;
  vec3_t            gridMaxs;
  int               triCount;
  SmCasterTri_t    *tris;
  vec3_t            mins;
  vec3_t            maxs;
  TriSurf_t        *fragments;
  SmOccluderNode_t *occluderTree;
  SmCasterTri_t    *currentTri;
  SmOccluder_t     *occluders;
  int               occluderCount;
  char              perspective;
  float             lightPlane[4];
  vec3_t            lightOrigin;
  vec3_t            lightDir;
  float             viewProj[16];
  float             invViewProj[4][4];
  float             transInvViewProj[4][4];
  int               unused;
} shadowMidGlob;


void SnapWindingToPlane(winding_t *w, float *normal, float dist);
static void SM_FreeOccluderWindings(int count, SmOccluder_t *occ);
static void ShadowMid_ComputeEdgePlane(float *faceNormal, winding_t *w, int vertIdxB, int vertIdxA, unsigned char expandFlag, float *outPlane);
static char ShadowMid_ComputeCornerVertex(float *planeA, float *planeB, float *planeC, float *fallbackPos, float *outPoint);
static int ShadowMid_TryMergeConcavePair(int primaryIdx, TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxStride);
static int ShadowMid_TryMergeNotchPair(int primaryIdx, TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxStride);
static void SM_ProjectCasterTri(SmCasterTri_t *tri);
static int SM_FindOccluders_r(SmOccluderNode_t *node, SmCasterBounds_t *caster, int foundCount, int maxOccluders, SmOccluder_t *occluderBuf);


winding_t *SM_WindingFromCasterTri(SmCasterTri_t *tri);
static bool SM_BoundsOverlapZ(const float *minsA, const float *maxsA, const float *minsB, const float *maxsB);
static void SM_ProjectPoint(float *projected, float *pt);
static TriSurf_t *SM_CreateFragment(winding_t *winding, SmAuxVert_t *auxData, TriSurfProps_t *material);
static void SM_LightDirForPoint(const float *point, float *dir);
static void SM_GetProjectedBounds(float *mins, float *maxs);

static char SM_ComputeSidePlane(float *baseVert, float *edgeVert, float *outPlane, char flipFlag);

static float SM_RayPlaneIntersect(float *rayDir, float *rayOrigin, float *plane);

void ShadowMid_SnapAndMergeVerts(void);

void ChopConcaveCasterWindings(void) // original name unknown
{
  TriSurf_t *ts;
  int i;

  for ( ts = shadowMidGlob.fragments; ts; ts = ts->visGroupNext )
  {
    SnapWindingToPlane(ts->verts.w, ts->props->plane, ts->props->plane[3]);

    for ( i = 0; i < ts->holeCount; i++ )
      SnapWindingToPlane(ts->holes[i].w, ts->props->plane, ts->props->plane[3]);
  }
}


void ShadowMid_InitCasters(void) // original name unknown
{
#line 153
  AssertFatal( shadowMidGlob.triCount == 0 );
  shadowMidGlob.tris = (SmCasterTri_t *)operator new(0x2800000);

  AssertFatal( shadowMidGlob.fragments == NULL );
}


void ShadowMid_Shutdown(void) // original name unknown
{
  operator delete(shadowMidGlob.tris);
  shadowMidGlob.tris = NULL;
  shadowMidGlob.triCount = 0;

  AssertFatal( shadowMidGlob.fragments == NULL );
  operator delete(shadowMidGlob.occluderTree);
  shadowMidGlob.occluderTree = NULL;
}


static void SM_BuildLightAxis(vec3_t *axis) // original name unknown
{
  VectorNegate(shadowMidGlob.lightDir, axis[2]);
  PerpendicularVector(axis[2], axis[0]);
  Vec3Cross(axis[2], axis[0], axis[1]);
}

void SM_BuildProjectionMatrix(void) // original name unknown
{
  float perspMatrix[4][4];
  float viewMatrix[4][4];
  float axis[3][3];

  SM_BuildLightAxis(axis);
  VectorCopy(axis[0], viewMatrix[0]);
  viewMatrix[0][3] = -Vec3Dot(axis[0], shadowMidGlob.lightOrigin);
  VectorCopy(axis[1], viewMatrix[1]);
  viewMatrix[1][3] = -Vec3Dot(axis[1], shadowMidGlob.lightOrigin);
  VectorCopy(axis[2], viewMatrix[2]);
  viewMatrix[2][3] = -Vec3Dot(axis[2], shadowMidGlob.lightOrigin);
  VectorSet(viewMatrix[3], 0.0f, 0.0f, 0.0f);
  viewMatrix[3][3] = 1.0f;
  if ( shadowMidGlob.perspective )
    #define SHADOW_FOV 90.0f
    InfinitePerspectiveMatrix(perspMatrix, SHADOW_FOV, SHADOW_FOV, 1.0f);
  else
    MatrixIdentity44(perspMatrix);
  MatrixMultiply44(viewMatrix, perspMatrix, (float (*)[4])shadowMidGlob.viewProj);
  MatrixInverse44(shadowMidGlob.viewProj, shadowMidGlob.invViewProj[0]);
  MatrixTranspose44(shadowMidGlob.invViewProj, shadowMidGlob.transInvViewProj);
}


// original name unknown
void ShadowMid_SetLight(const float *lightPosition, const float *spotlightDirection)
{
#line 201
  Assert( lightPosition );
  AssertVar( lightPosition[3] == 0 || lightPosition[3] == 1, lightPosition[3], "%g" );
  Vector4Copy(lightPosition, shadowMidGlob.lightPlane);
  if ( lightPosition[3] == 0 )
  {
    shadowMidGlob.perspective = 0;
    VectorScale(lightPosition, 227016.703125f, shadowMidGlob.lightOrigin);
    VectorCopy(lightPosition, shadowMidGlob.lightDir);
  }
  else
  {
#line 213
    Assert( spotlightDirection );
    shadowMidGlob.perspective = 1;
    VectorCopy(lightPosition, shadowMidGlob.lightOrigin);
    VectorCopy(spotlightDirection, shadowMidGlob.lightDir);
  }
  SM_BuildProjectionMatrix();
  ShadowMid_InitCasters();
}

static void SM_ProjectPoint(float *projected, float *pt) // original name unknown
{
  float z;

  Assert( pt );
  Assert( projected );
  Assert( pt != projected );
  projected[0] = Vec3Dot(shadowMidGlob.viewProj, pt) + shadowMidGlob.viewProj[3];
  projected[1] = Vec3Dot(&shadowMidGlob.viewProj[4], pt) + shadowMidGlob.viewProj[7];
  z = pt[0] * shadowMidGlob.viewProj[8];
  z += pt[1] * shadowMidGlob.viewProj[9];
  projected[2] = z + pt[2] * shadowMidGlob.viewProj[10] + shadowMidGlob.viewProj[11];
  projected[3] = Vec3Dot(&shadowMidGlob.viewProj[12], pt) + shadowMidGlob.viewProj[15];
}

static void SM_ProjectTriRecord(SmCasterTri_t *rec) // original name unknown
{
  float projected[4];
  vec3_t normalized;
  float invW;
  int i;

  ClearBounds(rec->projMins, rec->projMaxs);

  for ( i = 0; i < 3; i++ )
  {
    SM_ProjectPoint(projected, rec->pts[i]);
    invW = 1.0f / projected[3];
    VectorScale(projected, invW, normalized);
    AddPointToBounds(normalized, rec->projMins, rec->projMaxs);
  }
}

void SM_AddCasterTriangle(int usage, float *corners) // original name unknown
{
  float plane[4];
  char flag;
  int count;
  SmCasterTri_t *rec;
  float dot;

#line 260
  Assert( corners );
  Assert( usage != SHADOWTRI_USE_NEVER );

  if ( !PlaneFromPoints(plane, corners, &corners[3], &corners[6]) )
    return;

  { float smDir[3] = { shadowMidGlob.lightPlane[0], shadowMidGlob.lightPlane[1], shadowMidGlob.lightPlane[2] };
  dot = Vec3Dot(smDir, plane) - shadowMidGlob.lightPlane[3] * plane[3]; }

  if ( dot < -0.001f )
  {
    flag = 1;
    if ( usage == 2 )
      return;
  }
  else if ( dot > 0.001f )
  {
    flag = 0;
  }
  else
  {
    return;
  }

  count = shadowMidGlob.triCount;
  if ( count == MAX_MAP_TRIANGLES )
  {
    Error("SHADOW_CASTER_TRIS_LIMIT (%i) exceeded\n", count);
    count = shadowMidGlob.triCount;
  }

  rec = &shadowMidGlob.tris[count];
  VectorCopy(plane, rec->plane);
  rec->plane[3] = plane[3];
  rec->flag = flag;
  memcpy(rec->pts, corners, sizeof(rec->pts));

  SM_ProjectTriRecord(rec);

  if ( rec->projMaxs[2] <= 0.0f )
    return;
  shadowMidGlob.triCount++;
}

static TriSurf_t *SM_CreateFragment(winding_t *w, SmAuxVert_t *pts, TriSurfProps_t *material) // original name unknown
{
  int ptIndex;
  float localMins[3];
  float localMaxs[3];
  TriSurf_t *casterSurf;

#line 305
  Assert( w );
  AssertVar( w->numpoints >= 3, w->numpoints, "%i" );
  if ( !material )
    material = EmitShadowcasterTriSurface(w);
  casterSurf = PrependTriSurf(w, pts, sizeof(SmAuxVert_t), material, &shadowMidGlob.fragments);
  ClearBounds(localMins, localMaxs);
  for ( ptIndex = 0; ptIndex < w->numpoints; ptIndex++ )
  {
#line 315
    AssertFatal( Vec3Compare( w->p[ptIndex], pts[ptIndex].xyz ) );
    AddPointToBounds(pts[ptIndex].xyz, shadowMidGlob.gridMins, shadowMidGlob.gridMaxs);
    AddPointToBounds(pts[ptIndex].proj, localMins, localMaxs);
  }
  ExpandBounds(localMins, localMaxs, shadowMidGlob.mins, shadowMidGlob.maxs);
  return casterSurf;
}


static int SM_ClassifyWinding(winding_t *w, int *count, float (*planes)[4], int *sides) // original name unknown
{
  int i;
  for ( i = 0; i < *count; i++ )
  {
    sides[i] = WindingOnPlaneSide(w, planes[i], planes[i][3]);
    if ( !sides[i] )
      return 0;
  }
  return 3;
}


winding_t *SM_WindingFromCasterTri(SmCasterTri_t *tri) // original name unknown
{
  winding_t *w = AllocWinding(3);
  w->numpoints = 3;
  memcpy(w->p, tri->pts, sizeof(tri->pts));
  return w;
}

void ShadowMid_ClipWindingByOccluders_r(winding_t *winding, int groupId, void (*acceptCallback)(winding_t *), void (*rejectCallback)(winding_t *), int startIndex) // original name unknown
{
  SmOccluder_t *occ;
  winding_t *occluderWinding;
  winding_t *frontOut, *backOut;
  int i;
  int side[4];

  for ( ;; startIndex++ )
  {
    while ( startIndex < shadowMidGlob.occluderCount && shadowMidGlob.occluders[startIndex].casterTri->flag != (char)groupId )
      startIndex++;
    if ( startIndex == shadowMidGlob.occluderCount )
    {
      acceptCallback(winding);
      return;
    }

    occ = &shadowMidGlob.occluders[startIndex];
    occluderWinding = occ->polygon;
    occ->active = 0;
#line 404
    AssertFatalVar( occluderWinding->numpoints >= 3 && occluderWinding->numpoints <= ARRAY_COUNT( side ), occluderWinding->numpoints, "%i" );

    if ( !SM_ClassifyWinding(winding, &occluderWinding->numpoints, occ->sidePlanes, side) )
      continue;

    for ( i = 0; i < occluderWinding->numpoints; i++ )
    {
      if ( side[i] == 1 )
        continue;
      ClipWindingEpsilon(winding, occ->sidePlanes[i], occ->sidePlanes[i][3], ON_EPSILON, &frontOut, &backOut, 0);
      FreeWinding(winding);
      if ( frontOut )
        ShadowMid_ClipWindingByOccluders_r(frontOut, groupId, acceptCallback, rejectCallback, startIndex + 1);
      winding = backOut;
      if ( !winding )
        return;
    }

    if ( rejectCallback )
    {
      rejectCallback(winding);
      return;
    }
    occ->active = 1;
  }
}


static void SM_LightDirForPoint(const float *point, float *dir) // original name unknown
{
  if ( shadowMidGlob.perspective )
    VectorSubtract(shadowMidGlob.lightOrigin, point, dir);
  else
    VectorCopy(shadowMidGlob.lightDir, dir);
}

static char SM_ComputeSidePlane(float *baseVert, float *edgeVert, float *outPlane, char flipFlag) // original name unknown
{
  vec3_t edgeDir, lightDir;

  VectorSubtract(edgeVert, baseVert, edgeDir);
  SM_LightDirForPoint(baseVert, lightDir);
  Vec3Cross(lightDir, edgeDir, outPlane);
  if ( 0.0f == (float)Vec3Normalize(outPlane) )
    return 0;

  if ( flipFlag == 1 )
    VectorNegate(outPlane, outPlane);

  outPlane[3] = Vec3Dot(outPlane, baseVert);
  return 1;
}

static float SM_RayPlaneIntersect(float *rayDir, float *rayOrigin, float *plane) // original name unknown
{
  float dot;

  dot = Vec3Dot(rayDir, plane);
#line 443
  Assert( dot != 0 );
  return (plane[3] - Vec3Dot(rayOrigin, plane)) / dot;
}

SmAuxVert_t *SM_AllocProjectedPoints(winding_t *winding) // original name unknown
{
  SmAuxVert_t *buf;
  int i;

  buf = (SmAuxVert_t *)operator new(sizeof(SmAuxVert_t) * winding->numpoints);

  for ( i = 0; i < winding->numpoints; i++ )
  {
    VectorCopy(winding->p[i], buf[i].xyz);

    SM_ProjectPoint(buf[i].proj, buf[i].xyz);

    buf[i].flagA = 1;
    buf[i].flagB = 1;
  }

  return buf;
}

int *SM_ProjectWindingThroughOccluders(winding_t *w) // original name unknown
{
  float t;
  int i, j;
  vec3_t rayDir;
  float sumDists[SM_MAX_OCCLUDERS];
  float maxDists[SM_MAX_OCCLUDERS];
  char validFlags[SM_MAX_OCCLUDERS];
  SmOccluder_t *bestOcc;
  float bestMaxDist, bestSumDist;
  SmAuxVert_t *projectedPts;

#line 484
  Assert( w );
  Assert( shadowMidGlob.occluders );

  for ( i = 0; i < shadowMidGlob.occluderCount; i++ )
  {
    maxDists[i] = 0.0f;
    sumDists[i] = 0.0f;
    validFlags[i] = !shadowMidGlob.occluders[i].casterTri->flag && shadowMidGlob.occluders[i].active ? 1 : 0;
  }

  for ( i = 0; i < w->numpoints; i++ )
  {
    if ( shadowMidGlob.perspective )
    {
      VectorSubtract(shadowMidGlob.lightOrigin, w->p[i], rayDir);
    }
    else
    {
      VectorCopy(shadowMidGlob.lightDir, rayDir);
    }
    Vec3Normalize(rayDir);

    for ( j = 0; j < shadowMidGlob.occluderCount; j++ )
    {
      if ( !validFlags[j] )
        continue;

      t = SM_RayPlaneIntersect(rayDir, w->p[i], (float *)shadowMidGlob.occluders[j].casterTri);
      if ( t < SM_RAY_NEAR_THRESHOLD )
      {
        validFlags[j] = 0;
      }
      else
      {
        sumDists[j] += t;
        if ( t > maxDists[j] )
          maxDists[j] = t;
      }
    }
  }

  bestOcc = NULL;
  bestMaxDist = 0.0f;
  bestSumDist = 0.0f;
  for ( i = 0; i < shadowMidGlob.occluderCount; i++ )
  {
    if ( !validFlags[i] )
      continue;

    if ( maxDists[i] + 0.001f < bestMaxDist )
      continue;
    if ( maxDists[i] - 0.001f < bestMaxDist && bestSumDist > sumDists[i] )
      continue;
    bestMaxDist = maxDists[i];
    bestSumDist = sumDists[i];
    bestOcc = &shadowMidGlob.occluders[i];
  }

  if ( bestOcc )
  {
    for ( i = 0; i < w->numpoints; i++ )
    {
      SM_LightDirForPoint(w->p[i], rayDir);
      Vec3Normalize(rayDir);
      t = SM_RayPlaneIntersect(rayDir, w->p[i], (float *)bestOcc->casterTri) * 0.5f;
      VectorMA(w->p[i], t, rayDir, w->p[i]);
    }
  }

  projectedPts = SM_AllocProjectedPoints(w);
  return (int *)SM_CreateFragment(w, projectedPts, 0);
}

void SM_ProjectWindingThroughOccluders_r(winding_t *winding) // original name unknown
{
  ShadowMid_ClipWindingByOccluders_r(winding, 0, (void (*)(winding_t *))SM_ProjectWindingThroughOccluders, 0, 0);
}


static void SM_ProjectCasterTri(SmCasterTri_t *tri) // original name unknown
{
  winding_t *w;

  shadowMidGlob.currentTri = tri;
  w = SM_WindingFromCasterTri(tri);
  ShadowMid_ClipWindingByOccluders_r(
    w, 1,
    (void (*)(winding_t *))SM_ProjectWindingThroughOccluders_r,
    (void (*)(winding_t *))FreeWinding, 0);
}

static char SM_InitOccluder(vec3_t *receiverPts, int receiverPtCount, SmCasterTri_t *caster, winding_t *w, SmOccluder_t *occluder) // original name unknown
{
  int i, nextIdx;
  float minDist, maxDist;

#line 591
  Assert( caster );
  Assert( receiverPts );
  AssertVar( receiverPtCount >= 3, receiverPtCount, "%i" );
  Assert( receiverPts != caster->pts );
  Assert( w );
  Assert( occluder );

  occluder->casterTri = caster;
  occluder->polygon = w;

#line 600
  Assert( w->numpoints <= ARRAY_COUNT( occluder->sidePlanes ) );

  for ( i = 0; i < w->numpoints; i++ )
  {
    nextIdx = (i + 1) % w->numpoints;
    SM_ComputeSidePlane(w->p[i], w->p[nextIdx], occluder->sidePlanes[i], caster->flag);
    WindingPlaneDistExtent(w, occluder->sidePlanes[i], occluder->sidePlanes[i][3], &minDist, &maxDist);

#line 606
    AssertMsg( maxDist <= ON_EPSILON || minDist < -maxDist, va("%g, %g", minDist, maxDist) );

    if ( CheckPointsAgainstPlane(receiverPts, receiverPtCount, occluder->sidePlanes[i], occluder->sidePlanes[i][3], ON_EPSILON) )
    {
      FreeWinding(w);
      return 0;
    }
  }

  occluder->area = WindingAreaWithKnownNormal(w, (float *)caster);
  return 1;
}

static bool SM_BoundsOverlapZ(const float *minsA, const float *maxsA, const float *minsB, const float *maxsB) // original name unknown
{
  if ( minsA[0] >= maxsB[0] || maxsA[0] <= minsB[0]
    || minsA[1] >= maxsB[1] || maxsA[1] <= minsB[1]
    || minsA[2] >= maxsB[2] )
    return false;
  return true;
}


int ShadowMid_CompareOccluderEntries(SmOccluder_t *lhs, SmOccluder_t *rhs) // original name unknown
{
  int r;
  float d;
  r = lhs->casterTri->flag != rhs->casterTri->flag;
  if ( r )
    return r;
  d = lhs->area - rhs->area;
  if ( d < 0.0f )
    return -1;
  return d > 0.0f;
}


static int SM_FindOccluders_r(SmOccluderNode_t *node, SmCasterBounds_t *caster, int foundCount, int maxOccluders, SmOccluder_t *occluderBuf) // original name unknown
{
  int i;
  SmOccluder_t *occSlot;
  winding_t *w;

  if ( !SM_BoundsOverlapZ(node->mins, node->maxs, caster->mins, caster->maxs) )
    return foundCount;

  if ( node->childCount )
  {
    for ( i = 0; i < node->childCount; i++ )
      foundCount = SM_FindOccluders_r(&node->childPtr[i], caster, foundCount, maxOccluders, occluderBuf);
    return foundCount;
  }

  for ( i = 0; i < node->triCount; i++ )
  {
    if ( SM_BoundsOverlapZ(node->triPtr[i].projMins, node->triPtr[i].projMaxs, caster->mins, caster->maxs) )
    {
      w = SM_WindingFromCasterTri(&node->triPtr[i]);
      ChopWindingInPlace(&w, caster->plane, caster->plane[3], ON_EPSILON);
      if ( w )
      {
        RemoveDuplicatePoints(w, ON_EPSILON);
        if ( w->numpoints < 3 )
        {
          FreeWinding(w);
        }
        else
        {
          if ( foundCount == maxOccluders )
            Error("More than %i potential occluders to a shadow casting poly", maxOccluders);
          if ( SM_InitOccluder((vec3_t *)caster->receiverVerts, caster->vertCount, &node->triPtr[i], w, &occluderBuf[foundCount]) )
            foundCount++;
        }
      }
    }
  }
  return foundCount;
}

static int SM_FindOccluders(SmCasterBounds_t *caster, int maxOccluders, void *occluderBuf) // original name unknown
{
  int foundCount;

  foundCount = SM_FindOccluders_r(shadowMidGlob.occluderTree, caster, 0, maxOccluders, (SmOccluder_t *)occluderBuf);
  qsort(occluderBuf, foundCount, sizeof(SmOccluder_t), (int (*)(const void*, const void*))ShadowMid_CompareOccluderEntries);
  return foundCount;
}

static int SM_FindOccludersFlipped(SmCasterTri_t *caster, void *occluderBuf, int maxOccluders) // original name unknown
{
  SmCasterBounds_t flipped;

  Vec4Negate(caster->plane, flipped.plane);
  flipped.vertCount = 3;
  flipped.receiverVerts = caster->pts[0];
  VectorCopy(caster->projMins, flipped.mins);
  VectorCopy(caster->projMaxs, flipped.maxs);

  return SM_FindOccluders(&flipped, maxOccluders, occluderBuf);
}


static void SM_FreeOccluderWindings(int count, SmOccluder_t *occ) // original name unknown
{
  int i;
  for ( i = 0; i < count; i++ )
    FreeWinding(occ[i].polygon);
}

void ShadowMid_FindMinimalCastingTris(void) // original name unknown
{
  SmOccluder_t occluderBuffer[SM_MAX_OCCLUDERS];
  SmCasterTri_t *tri;
  winding_t *w;
  int triIdx, i;

  printf("finding minimal shadow casting tris...\n");
  ClearBounds(shadowMidGlob.gridMins, shadowMidGlob.gridMaxs);
  ClearBounds(shadowMidGlob.mins, shadowMidGlob.maxs);
  shadowMidGlob.occluders = occluderBuffer;

  for ( triIdx = 0; triIdx < shadowMidGlob.triCount; triIdx++ )
  {
    tri = &shadowMidGlob.tris[triIdx];
    if ( tri->flag != 1 )
      continue;

    shadowMidGlob.occluderCount = (int)SM_FindOccludersFlipped(tri, occluderBuffer, SM_MAX_OCCLUDERS);
    SM_ProjectCasterTri(tri);

    SM_FreeOccluderWindings(shadowMidGlob.occluderCount, shadowMidGlob.occluders);
  }

  shadowMidGlob.gridMins[0] -= 1.0f;
  shadowMidGlob.gridMins[1] -= 1.0f;
  shadowMidGlob.gridMins[2] -= 1.0f;
  shadowMidGlob.gridMaxs[0] += 1.0f;
  shadowMidGlob.gridMaxs[1] += 1.0f;
  shadowMidGlob.gridMaxs[2] += 1.0f;
}

char SM_CanMergeSurfaces(TriSurf_t *tsA, TriSurf_t *tsB) // original name unknown
{
  TriSurfProps_t *propsA = tsA->props;
  TriSurfProps_t *propsB = tsB->props;
  winding_t *w;
  int i;
  float distA, distB;

  if ( propsA == propsB )
    return 1;

  float *normalB, *planeA, *planeB;

  normalB = propsB->plane;
  if ( Vec3Dot(propsA->plane, normalB) < SM_MERGE_DOT_THRESHOLD )
    return 0;

  w = tsB->verts.w;
  planeA = propsA->plane;
  for ( i = 0; i < w->numpoints; i++ )
  {
    planeB = propsB->plane;
    distB = Vec3Dot(planeB, w->p[i]) - planeB[3];
    if ( distB * distB > SM_COPLANAR_DIST_SQ )
      return 0;
    distA = Vec3Dot(planeA, w->p[i]) - planeA[3];
    if ( distA * distA > SM_COPLANAR_DIST_SQ )
      return 0;
  }

  return 1;
}

void SM_InterpolateVert(float *from, float *to, double frac, float *result) // original name unknown
{
  float f;

#line 817
  Assert( from );
  Assert( to );
  Assert( result );

  f = (float)frac;
  Vec3LerpFrom(from, to, f, result);
  Vec3LerpFrom(&from[3], &to[3], f, &result[3]);

  ((SmAuxVert_t *)result)->flagA = ((SmAuxVert_t *)to)->flagB;
  ((SmAuxVert_t *)result)->flagB = ((SmAuxVert_t *)from)->flagA;
}

static void SM_FlattenSurfToWinding(TriSurf_t *ts) // original name unknown
{
  winding_t *w;
  SmAuxVert_t *vert;
  TriSurfProps_t *props;
  int i;

  CheckWindingInPlane(ts->verts.w, ts->props->plane, ts->props->plane[3]);
  w = ts->verts.w;
#line 842
  AssertVar( w->numpoints > 0, w->numpoints, "%i" );

  vert = (SmAuxVert_t *)ts->verts.auxData;
  for ( i = 0; i < w->numpoints; i++ )
  {
    VectorSet(w->p[i], vert[i].proj[0], vert[i].proj[1], 0.0f);
  }

  props = ts->props;
  VectorCopy(props->plane, props->texVecs);
  props->texVecs[3] = props->plane[3];
  Vector4Set(ts->props->plane, 0.0f, 0.0f, 1.0f, 0.0f);
}

static void SM_RestoreSurfFromWinding(TriSurf_t *ts) // original name unknown
{
  winding_t *w;
  float *vert;
  int i;

  vert = (float *)ts->verts.auxData;
  w = ts->verts.w;
#line 860
  AssertVar( w->numpoints > 0, w->numpoints, "%i" );

  for ( i = 0; i < w->numpoints; i++ )
    VectorCopy(&vert[i * SM_AUX_VERT_STRIDE], w->p[i]);

  {
    TriSurfProps_t *props = ts->props;
    VectorCopy(props->texVecs, props->plane);
    props->plane[3] = props->texVecs[3];
  }

  Vector4Clear(ts->props->texVecs);
}


// original name unknown
static void SM_GetProjectedBounds(float *mins, float *maxs)
{
  VectorSet(mins, shadowMidGlob.mins[0], shadowMidGlob.mins[1], 0);
  VectorSet(maxs, shadowMidGlob.maxs[0], shadowMidGlob.maxs[1], 0);
}


static void SM_FlattenFragments(void) // original name unknown
{
  TriSurf_t *caster;

  for ( caster = shadowMidGlob.fragments; caster; caster = caster->visGroupNext )
    SM_FlattenSurfToWinding(caster);
}


// original name unknown
static void SM_RestoreFragments(void)
{
  TriSurf_t *caster;

  for ( caster = shadowMidGlob.fragments; caster; caster = caster->visGroupNext )
    SM_RestoreSurfFromWinding(caster);
}


int SM_SurfBoundsOverlap(TriSurf_t *a, TriSurf_t *b) // original name unknown
{
  return BoundsOverlap(a->mins, a->maxs, b->mins, b->maxs) != 0;
}

void MergeShadowCasterGroup(float *mins, float *maxs, tree_t *visGroups, MergeCallback_t cb) // original name unknown
{
  MergeSurfaces_Init(MAX_SHADOW_MERGE_SURFS, (int (*)(TriSurf_t *, TriSurf_t *))SM_CanMergeSurfaces, (MergeCallback_t)1);
  MergeVisGroupList(&shadowMidGlob.fragments, mins, maxs, visGroups, cb);
  MergeSurfaces_Shutdown();
}

static void ShadowMid_ComputeEdgePlane(float *faceNormal, winding_t *w, int vertIdxB, int vertIdxA, unsigned char expandFlag, float *outPlane) // original name unknown
{
  vec3_t edge;

  VectorSubtract(w->p[vertIdxA], w->p[vertIdxB], edge);
  Vec3Cross(edge, faceNormal, outPlane);
  Vec3Normalize(outPlane);
  outPlane[3] = Vec3Dot(outPlane, w->p[vertIdxB]);

  if ( expandFlag )
    outPlane[3] -= SHADOW_FLANGE_DIST;
}

static char ShadowMid_ComputeCornerVertex(float *planeA, float *planeB, float *planeC, float *fallbackPos, float *outPoint) // original name unknown
{
  double projDist;
  const float *planes[3];
  vec3_t bisector;

  planes[0] = planeA;
  planes[1] = planeC;
  planes[2] = planeB;

  if ( !IntersectPlanes(planes, outPoint) )
  {
    if ( !fallbackPos )
      return 0;

    VectorAdd(planeC, planeA, bisector);
    Vec3Normalize(bisector);
    VectorMA(fallbackPos, -SHADOW_FLANGE_DIST, bisector, outPoint);

    projDist = -(Vec3Dot(planeB, outPoint) - planeB[3]);
    VectorMA(outPoint, projDist, planeB, outPoint);
  }

  return 1;
}


winding_t *SM_BuildFlangeWinding(TriSurf_t *fragment, winding_t *w, SmAuxVert_t *auxVerts, int edgeStartIdx, int edgeEndIdx) // original name unknown
{
  float sidePlanes[3][4];
  int nextIdx, prevIdx;
  int axisU, axisV;
  winding_t *flange;

  nextIdx = (edgeEndIdx + 1) % w->numpoints;
  prevIdx = (w->numpoints + edgeStartIdx - 1) % w->numpoints;

  ShadowMid_ComputeEdgePlane(fragment->props->plane, w, prevIdx, edgeStartIdx, (unsigned char)auxVerts[edgeStartIdx].flagB, sidePlanes[0]);

  {
    vec3_t edge;
    VectorSubtract(w->p[edgeEndIdx], w->p[edgeStartIdx], edge);
    Vec3Cross(edge, fragment->props->plane, sidePlanes[1]);
  }
  Vec3Normalize(sidePlanes[1]);
  sidePlanes[1][3] = Vec3Dot(sidePlanes[1], w->p[edgeStartIdx]) - SHADOW_FLANGE_DIST;

  ShadowMid_ComputeEdgePlane(fragment->props->plane, w, edgeEndIdx, nextIdx, (unsigned char)auxVerts[edgeEndIdx].flagA, sidePlanes[2]);

  flange = AllocWinding(4);
  flange->numpoints = 4;
  VectorCopy(w->p[edgeEndIdx], flange->p[0]);
  VectorCopy(w->p[edgeStartIdx], flange->p[1]);
  ShadowMid_ComputeCornerVertex(sidePlanes[0], fragment->props->plane, sidePlanes[1], w->p[edgeStartIdx], flange->p[2]);
  ShadowMid_ComputeCornerVertex(sidePlanes[1], fragment->props->plane, sidePlanes[2], w->p[edgeEndIdx], flange->p[3]);

  CheckWindingInPlane(flange, fragment->props->plane, fragment->props->plane[3]);

  if ( Vec3CompareEpsilon(flange->p[2], flange->p[3]) )
  {
    flange->numpoints = 3;
    return flange;
  }

  Vec3ProjectionCoords(fragment->props->plane, &axisU, &axisV);
  if ( !WindingEdgesIntersect(flange->p[1], flange->p[2], flange->p[3], flange->p[0], axisU, axisV) )
    return flange;

  {
    const float *planes[3];
    float *isect = flange->p[2];
    planes[2] = fragment->props->plane;
    planes[0] = sidePlanes[0];
    planes[1] = sidePlanes[2];
    if ( IntersectPlanes(planes, isect) )
    {
#line 1004
      ASSERT_IMPL( fabs( Vec3Dot( isect, fragment->props->plane ) - fragment->props->plane[3] ) < EQUAL_EPSILON, "fabs( Vec3Dot( fragment->props->plane, flange->p[2] ) - fragment->props->plane[3] ) < EQUAL_EPSILON", 0 );
      Assert( fabs( Vec3Dot( sidePlanes[1], flange->p[0] ) - sidePlanes[1][3] - SHADOW_FLANGE_DIST ) < EQUAL_EPSILON );
      Assert( fabs( Vec3Dot( sidePlanes[1], flange->p[1] ) - sidePlanes[1][3] - SHADOW_FLANGE_DIST ) < EQUAL_EPSILON );
      if ( Vec3Dot(sidePlanes[1], flange->p[2]) - sidePlanes[1][3] - SHADOW_FLANGE_DIST < 0.0f )
      {
        flange->numpoints = 3;
        return flange;
      }
    }
  }

  FreeWinding(flange);
  return NULL;
}

int SM_MergeSurfacesCallback(TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxStride, TriSurf_t *baseSurf, IntWinding_t *baseWinding, int flags) // original name unknown
{
  int currentCount;
  int idx;
  int prevCount;

  currentCount = count;
  do
  {
    idx = 0;
    prevCount = currentCount;
    if ( currentCount <= 0 )
      break;
    do
      currentCount = ShadowMid_TryMergeConcavePair(idx++, surfArray, windingArray, currentCount, auxStride);
    while ( idx < currentCount );
  }
  while ( prevCount != currentCount );
  return currentCount;
}

int SM_PlugNotchesCallback(TriSurf_t **surfArray, IntWinding_t **neighbors, int count, int auxStride, TriSurf_t *baseSurf, IntWinding_t *baseWinding, int flags) // original name unknown
{
  int idx;
  int prevCount;

  do
  {
    idx = 0;
    prevCount = count;
    if ( count <= 0 )
      break;
    do
      count = ShadowMid_TryMergeNotchPair(idx++, surfArray, neighbors, count, auxStride);
    while ( idx < count );
  }
  while ( prevCount != count );
  return ShadowMid_PlugNotchesInWinding(surfArray, neighbors, count, (int *)baseSurf, baseWinding);
}


void MergeShadowCasters(tree_t *visGroups) // original name unknown
{
  printf("merging into concave shadow casters...\n");
  SetTrisTransientMode(TRIS_TRANSIENT_MERGE_CHECK_COUNT, 0);
  MergeShadowCasterGroup(shadowMidGlob.gridMins, shadowMidGlob.gridMaxs, visGroups, SM_MergeSurfacesCallback);
  ChopConcaveCasterWindings();
  SetTrisTransientMode(TRIS_TRANSIENT_NONE, 1);
}

void PlugShadowCasterNotches(void) // original name unknown
{
  TriSurf_t *caster;
  float searchMins[3], searchMaxs[3];

  printf("plugging notches in shadow casting geometry...\n");

  SM_FlattenFragments();

  MergeSurfaces_Init(MAX_SHADOW_MERGE_SURFS, (int (*)(TriSurf_t *, TriSurf_t *))ShadowMid_WindingBehindPlane, (MergeCallback_t)0);
  SetTrisTransientMode(TRIS_TRANSIENT_MERGE_CHECK_COUNT, 0);
  SM_GetProjectedBounds(searchMins, searchMaxs);
  PlugNotchesInList(
    &shadowMidGlob.fragments,
    searchMins,
    searchMaxs,
    ShadowMid_IsConvex,
    SM_PlugNotchesCallback);
  SetTrisTransientMode(TRIS_TRANSIENT_NONE, 1);
  MergeSurfaces_Shutdown();

  SM_RestoreFragments();
}

void ShadowMid_FixTJunctions(void) // original name unknown
{
  int stepCount[3];
  float stepSize[3];
  float cellMins[3], cellMaxs[3];

  printf("fixing shadow t-junctions...\n");
  SetGridDivisionPoints(shadowMidGlob.gridMins, shadowMidGlob.gridMaxs);
  TJunc_ProcessBrushList(shadowMidGlob.fragments);

  {
    float delta[3];
    int axis;

    VectorSubtract(shadowMidGlob.gridMaxs, shadowMidGlob.gridMins, delta);
    for ( axis = 0; axis < 3; axis++ )
    {
      stepCount[axis] = (int)ceil(delta[axis] / SM_GRID_CELL_SIZE + 0.001f);
#line 1385
      AssertFatalVar( stepCount[axis] > 0, stepCount, "%i" );
      stepSize[axis] = delta[axis] / stepCount[axis] + 0.001f;
    }
  }

  {
    int index[3];

    for ( index[2] = 0; index[2] < stepCount[2]; index[2]++ )
    {
      cellMins[2] = index[2] * stepSize[2] + shadowMidGlob.gridMins[2];
      cellMaxs[2] = cellMins[2] + stepSize[2];
      for ( index[1] = 0; index[1] < stepCount[1]; index[1]++ )
      {
        cellMins[1] = index[1] * stepSize[1] + shadowMidGlob.gridMins[1];
        cellMaxs[1] = cellMins[1] + stepSize[1];
        for ( index[0] = 0; index[0] < stepCount[0]; index[0]++ )
        {
          cellMins[0] = index[0] * stepSize[0] + shadowMidGlob.gridMins[0];
          cellMaxs[0] = cellMins[0] + stepSize[0];
          GridTree_ForEach(cellMins, cellMaxs, (void (*)(TriSurf_t *))TJunc_ProcessSurface);
          GridTree_ForEach(cellMins, cellMaxs, (void (*)(TriSurf_t *))TjuncFixSurfaceEdges);
          TjuncReset();
        }
      }
    }
  }
}

void ShadowMid_SimplifyConcaveHoles(void) // original name unknown
{
  TriSurf_t *caster;

  printf("simplifying holes in concave shadow casters...\n");
  for ( caster = shadowMidGlob.fragments; caster; caster = caster->visGroupNext )
    MergeHoles(caster, caster == (TriSurf_t *)0x2a89e670);
}

static char ShadowMid_IsPointInsideTriangle2D(float *testVert, float *prevVert, float *nextVert, float *tipVert) // original name unknown
{
  float planes[2][4];
  float dots[2];
  int minSide;

  planes[0][0] = tipVert[1] - prevVert[1];
  planes[0][1] = prevVert[0] - tipVert[0];
  Vec2Normalize(planes[0]);
  planes[0][2] = planes[0][0] * tipVert[0] + planes[0][1] * tipVert[1] + SM_EDGE_PLANE_EPSILON;

  planes[1][0] = nextVert[1] - tipVert[1];
  planes[1][1] = tipVert[0] - nextVert[0];
  Vec2Normalize(planes[1]);
  planes[1][2] = planes[1][0] * tipVert[0] + planes[1][1] * tipVert[1] + SM_EDGE_PLANE_EPSILON;

  minSide = planes[0][0] * nextVert[0] + planes[0][1] * nextVert[1] - planes[0][2] > 0.0f ? 2 : 1;

  dots[0] = planes[0][0] * testVert[0] + planes[0][1] * testVert[1] - planes[0][2];
  dots[1] = planes[1][0] * testVert[0] + planes[1][1] * testVert[1] - planes[1][2];
  return (dots[0] > 0.0f ? 1 : 0) + (dots[1] > 0.0f ? 1 : 0) >= minSide;
}

static bool ShadowMid_ComputeNotchArea(winding_t *windingA, winding_t *windingB, int startIdxB, int startIdxA, int notchSize, float minArea, float *outArea) // original name unknown
{
  int i;
  float *tipVert;
  float *lastVertB;
  float *prevVert;
  float *nextVertA;

  tipVert = windingB->p[startIdxB];
  lastVertB = windingB->p[(startIdxB + notchSize - 1) % windingB->numpoints];
  prevVert = windingA->p[(windingA->numpoints + startIdxA - 1) % windingA->numpoints];
  nextVertA = windingA->p[(startIdxA + 1) % windingA->numpoints];

  if ( WindingHasCrossingEdge(windingB, tipVert, lastVertB, 0, 1) )
    return false;
  if ( WindingHasCrossingEdge(windingA, tipVert, lastVertB, 0, 1) )
    return false;
  if ( !ShadowMid_IsPointInsideTriangle2D(lastVertB, prevVert, nextVertA, tipVert) )
    return false;

  *outArea = 0.0f;
  for ( i = 2; i < notchSize; i++ )
  {
    float delta0[2], delta1[2];

    Vector2Subtract(windingB->p[(startIdxB + i - 1) % windingB->numpoints], tipVert, delta0);
    Vector2Subtract(windingB->p[(startIdxB + i) % windingB->numpoints], tipVert, delta1);
    *outArea += delta0[0] * delta1[1] - delta0[1] * delta1[0];
  }

  if ( minArea >= *outArea )
    return false;
  return true;
}

static int ShadowMid_FindBestNotch(winding_t *windingA, winding_t *windingB, int startIdxA, int startIdxB, int *outStartIdx, int vertCount) // original name unknown
{
  int outerIdx, innerSize, idxA, idxB;
  int bestNotchSize;
  float notchArea, bestNotchArea;

  bestNotchArea = 0.0f;
  bestNotchSize = 0;

  for ( outerIdx = 0; outerIdx <= vertCount - 3; outerIdx++ )
  {
    idxA = (outerIdx + startIdxA) % windingA->numpoints;
    idxB = (startIdxB + windingB->numpoints - outerIdx) % windingB->numpoints;

    for ( innerSize = vertCount - outerIdx; innerSize >= 3; innerSize-- )
    {
      if ( ShadowMid_ComputeNotchArea(windingB, windingA, idxA, idxB, innerSize, bestNotchArea, &notchArea) )
      {
#line 1513
        Assert( notchArea > bestNotchArea );
        bestNotchArea = notchArea;
        bestNotchSize = innerSize;
        *outStartIdx = idxA;
      }
    }
  }

  return bestNotchSize;
}

static winding_t *ShadowMid_WindingFromAuxData(int numPoints, SmAuxVert_t *auxVerts) // original name unknown
{
  winding_t *w;
  int i;

  w = AllocWinding(numPoints);
  w->numpoints = numPoints;

  for ( i = 0; i < w->numpoints; i++ )
  {
    VectorSet(w->p[i], auxVerts[i].proj[0], auxVerts[i].proj[1], 0.0f);
  }

  return w;
}


int SM_FragmentBoundsOverlap(TriSurf_t *a, TriSurf_t *b) // original name unknown
{
  return BoundsOverlap(a->mins, a->maxs, b->mins, b->maxs) != 0;
}

int ShadowMid_PlugNotchesInWinding(TriSurf_t **_unused, IntWinding_t **neighbors, int neighborCount, int *auxStride, IntWinding_t *baseWinding) // original name unknown
{
  int i, dupCount, bestNotchSize, bestNotchStart;
  int sharedIdxA, sharedIdxB;
  winding_t *tempWinding, *neighborCopy;
  void *ptsBase;

  ptsBase = baseWinding->auxData;
  tempWinding = ShadowMid_WindingFromAuxData(baseWinding->ptCount, (SmAuxVert_t *)ptsBase);

  for ( i = 0; i < neighborCount; i++ )
  {
    for ( ;; )
    {
      dupCount = FindSharedEdge(baseWinding, neighbors[i], &sharedIdxA, &sharedIdxB);
#line 1568
      AssertFatalMsg( dupCount <= baseWinding->ptCount, va("%i > %i", dupCount, baseWinding->ptCount) );

      if ( dupCount < 3 || dupCount == baseWinding->ptCount )
        break;

      neighborCopy = ShadowMid_WindingFromAuxData(neighbors[i]->ptCount, (SmAuxVert_t *)neighbors[i]->auxData);
      bestNotchSize = ShadowMid_FindBestNotch(tempWinding, neighborCopy, sharedIdxA, sharedIdxB, &bestNotchStart, dupCount);
      if ( !bestNotchSize )
      {
        FreeWinding(neighborCopy);
        break;
      }
      FreeWinding(neighborCopy);

      FreeWinding(tempWinding);
      RemoveSharedBoundaryPoints(baseWinding, *auxStride, bestNotchStart, bestNotchSize);
#line 1591
      AssertFatal( ptsBase == baseWinding->auxData );
      tempWinding = ShadowMid_WindingFromAuxData(baseWinding->ptCount, (SmAuxVert_t *)ptsBase);
    }
  }

  FreeWinding(tempWinding);
  return neighborCount;
}

char ShadowMid_WindingBehindPlane(TriSurf_t *tsA, TriSurf_t *tsB) // original name unknown
{
  float planeA[4];
  winding_t *w;
  SmAuxVert_t *auxVerts;
  int i;

  if ( tsA == tsB )
    return 0;

  {
    float *srcPlane = tsA->props->texVecs;
    planeA[0] = srcPlane[0];
    planeA[1] = srcPlane[1];
    planeA[2] = srcPlane[2];
    planeA[3] = srcPlane[3];
  }

  w = tsB->verts.w;
  auxVerts = (SmAuxVert_t *)tsB->verts.auxData;

  AssertVar( w->numpoints > 0, w->numpoints, "%i" );

  for ( i = 0; i < w->numpoints; i++ )
  {
    if ( Vec3Dot(auxVerts[i].xyz, planeA) - planeA[3] > 0.0f )
      return 0;
  }

  return 1;
}

char ShadowMid_IsConvex(TriSurf_t *surf) // original name unknown
{
  winding_t *w;
  int nextIndex;
  int prevIndex, ptIndex;

#line 1640
  Assert( surf );
  Assert( surf->verts.w );
  AssertVar( surf->verts.w->numpoints >= 3, surf->verts.w->numpoints, "%i" );
  w = surf->verts.w;

  if ( w->numpoints == 3 )
    return 1;

  prevIndex = w->numpoints - 2;
  ptIndex = w->numpoints - 1;
  for ( nextIndex = 0; nextIndex < w->numpoints; nextIndex++ )
  {
    float v0[2], v1[2];
    float *cur = w->p[nextIndex];

#line 1650
    AssertFatalVar( w->p[ptIndex][2] == 0, w->p[ptIndex][2], "%g" );

    v0[0] = w->p[prevIndex][0] - w->p[ptIndex][0];
    v0[1] = w->p[prevIndex][1] - w->p[ptIndex][1];
    v1[0] = cur[0] - w->p[ptIndex][0];
    v1[1] = cur[1] - w->p[ptIndex][1];

    if ( v0[0] * v1[1] - v0[1] * v1[0] < -0.001f )
      return 0;

    prevIndex = ptIndex;
    ptIndex = nextIndex;
  }

  return 1;
}

static void ShadowMid_EmitTriCallback(TriSurf_t *surf, int vertIdx0, int vertIdx1, int vertIdx2, int cellIndex, int cullGroupIndex) // original name unknown
{
  winding_t *w;
  float triVerts[9];
  float plane[4];

#line 1688
  Assert( surf );
  Assert( surf->verts.w );
  Assert( surf->verts.auxData );

  w = surf->verts.w;
  VectorCopy(w->p[vertIdx0], &triVerts[0]);
  VectorCopy(w->p[vertIdx1], &triVerts[3]);
  VectorCopy(w->p[vertIdx2], &triVerts[6]);

  if ( PlaneFromPoints(plane, &triVerts[0], &triVerts[3], &triVerts[6]) )
    EmitShadowTriIndices(triVerts);
}

void ShadowMid_TriangulateConcaveCasters(void) // original name unknown
{
  TriSurf_t *ts, *nextTs;

  printf("triangulating concave shadow casters...\n");
  SetTrisTransientMode(TRIS_TRANSIENT_WORIG, 1);

  for ( ts = shadowMidGlob.fragments; ts; ts = nextTs )
  {
    nextTs = ts->visGroupNext;
    ts->transient.wOrig = CopyWinding(ts->verts.w);
    TesselateWinding(ts, TESS_CELL_SHADOW, 0, (void (*)(TriSurf_t *, int, int, int, int, int))ShadowMid_EmitTriCallback);
    FreeTriSurf(ts);
  }

  shadowMidGlob.fragments = NULL;
  SetTrisTransientMode(TRIS_TRANSIENT_NONE, 1);
}

void ShadowMid_ComputeNodeBounds(SmOccluderNode_t *node) // original name unknown
{
  int i;

  ClearBounds(node->mins, node->maxs);

  if ( !node->childCount )
  {
    for ( i = 0; i < node->triCount; i++ )
      ExpandBounds(node->triPtr[i].projMins, node->triPtr[i].projMaxs, node->mins, node->maxs);
  }
  else
  {
    for ( i = 0; i < node->childCount; i++ )
    {
      ShadowMid_ComputeNodeBounds(&node->childPtr[i]);
      ExpandBounds(node->childPtr[i].mins, node->childPtr[i].maxs, node->mins, node->maxs);
    }
  }
}

void ShadowMid_SortShadowTris(void) // original name unknown
{
  AabbTreeBuilder_t builder;
  int i, maxNodes, treeNodeCount;
  SmOccluderNode_t *occNodes;
  ShadowBuildNode_t *buildNodes;

  printf("sorting shadow tris...\n");

  builder.itemData = shadowMidGlob.tris;
  builder.itemCount = shadowMidGlob.triCount;
  builder.itemStride = sizeof(SmCasterTri_t);
  builder.hasBoundsData = 0;
  builder.itemMins = (float *)operator new(shadowMidGlob.triCount * sizeof(vec3_t));
  builder.itemMaxs = (float *)operator new(shadowMidGlob.triCount * sizeof(vec3_t));
  if ( !builder.itemMins || !builder.itemMaxs )
    Error("Out of memory in SortShadowCasters getting mins/maxs\n");

  for ( i = 0; i < shadowMidGlob.triCount; i++ )
  {
    VectorCopy(shadowMidGlob.tris[i].projMins, &builder.itemMins[i * 3]);
    VectorCopy(shadowMidGlob.tris[i].projMaxs, &builder.itemMaxs[i * 3]);
  }

  maxNodes = I_max(1, shadowMidGlob.triCount / 8);
  builder.maxNodes = 2 * maxNodes - 1;
  builder.nodes = (AabbTreeNode_t *)operator new(builder.maxNodes * sizeof(AabbTreeNode_t));
  builder.minPartitionSize = SM_CASTER_TREE_MIN_PARTITION;
  builder.minLeafItems = AABB_MIN_LEAF_ITEMS;

  treeNodeCount = AabbBuildTree(&builder);
  operator delete(builder.itemMins);
  operator delete(builder.itemMaxs);

  shadowMidGlob.occluderTree = (SmOccluderNode_t *)operator new(treeNodeCount * sizeof(SmOccluderNode_t));
  if ( !shadowMidGlob.occluderTree )
    Error("Out of memory in SortShadowCasters getting aabb nodes\n");

  for ( i = 0; i < treeNodeCount; i++ )
  {
    shadowMidGlob.occluderTree[i].triCount = ((ShadowBuildNode_t *)builder.nodes)[i].triCount;
    shadowMidGlob.occluderTree[i].triPtr = &shadowMidGlob.tris[((ShadowBuildNode_t *)builder.nodes)[i].triStartIndex];
    shadowMidGlob.occluderTree[i].childCount = ((ShadowBuildNode_t *)builder.nodes)[i].childCount;
    shadowMidGlob.occluderTree[i].childPtr = &shadowMidGlob.occluderTree[((ShadowBuildNode_t *)builder.nodes)[i].firstChildIndex];
  }

  ShadowMid_ComputeNodeBounds(shadowMidGlob.occluderTree);
  operator delete(builder.nodes);
}

void ShadowMid_SnapAndMergeVerts(void) // original name unknown
{
  TriSurf_t *ts, *nextTs;
  int totalVerts, baseIdx, newPtCount, i;
  vec3_t *vertBuf;
  int *mergeMapResult;
  int mergeMap[SM_MAX_OCCLUDERS];

  printf("snapping and merging shadow caster vertices...\n");

  totalVerts = 0;
  for ( ts = shadowMidGlob.fragments; ts; ts = ts->visGroupNext )
    totalVerts += ts->verts.w->numpoints;

  vertBuf = (vec3_t (*))operator new(totalVerts * sizeof(vec3_t));
  if ( !vertBuf )
    Error("Out of memory snapping %i shadow verts\n", totalVerts);

  baseIdx = 0;
  for ( ts = shadowMidGlob.fragments; ts; ts = ts->visGroupNext )
  {
    memcpy(&vertBuf[baseIdx], ts->verts.w->p, ts->verts.w->numpoints * sizeof(vec3_t));
    baseIdx += ts->verts.w->numpoints;
  }

  mergeMapResult = BuildMergeMap((float *)vertBuf, 3, sizeof(vec3_t), totalVerts, ON_EPSILON);
  ApplyMergeMap((float *)vertBuf, sizeof(vec3_t), totalVerts, 0, mergeMapResult);

  baseIdx = 0;
  for ( ts = shadowMidGlob.fragments; ts; ts = nextTs )
  {
    nextTs = ts->visGroupNext;
    newPtCount = SnapAndMergeWinding(baseIdx, ts->verts.w->numpoints, mergeMapResult, mergeMap, (char *)ts->verts.auxData, sizeof(SmAuxVert_t));
    baseIdx += ts->verts.w->numpoints;

    if ( newPtCount >= 3 )
    {
      for ( i = 0; i < newPtCount; i++ )
        VectorCopy(vertBuf[mergeMap[i]], ts->verts.w->p[i]);

      ts->verts.w->numpoints = newPtCount;
    }
    else
    {
      UnlinkAndFreeSurf(ts, &shadowMidGlob.fragments);
      FreeTriSurf(ts);
    }
  }

  FreeSurface(mergeMapResult);
  operator delete(vertBuf);
}

char ShadowMid_AlwaysAccept(void) // original name unknown
{
  return 1;
}


int ShadowMid_ReturnThird(int a, int b, int c) // original name unknown
{
  return c;
}


void ShadowMid_NullCallback(void) // original name unknown
{
}

static int ShadowMid_TryMergeConcavePair(int primaryIdx, TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxStride) // original name unknown
{
  IntWinding_t *primaryWinding, *secondaryWinding, *splicedWinding;
  int innerIdx, sharedEdgeCount;
  int sharedIdxA, sharedIdxB;

  primaryWinding = windingArray[primaryIdx];

  for ( innerIdx = primaryIdx + 1; innerIdx < count; innerIdx++ )
  {
    secondaryWinding = windingArray[innerIdx];

    if ( !BoundsOverlap(surfArray[primaryIdx]->mins, surfArray[primaryIdx]->maxs, surfArray[innerIdx]->mins, surfArray[innerIdx]->maxs) )
      continue;

    sharedEdgeCount = FindSharedEdge(primaryWinding, secondaryWinding, &sharedIdxA, &sharedIdxB);
    if ( !sharedEdgeCount )
      continue;

    if ( sharedEdgeCount == primaryWinding->ptCount )
    {
      TriSurf_t *tmpSurf = surfArray[primaryIdx];
      int swappedB;

      surfArray[primaryIdx] = surfArray[innerIdx];
      surfArray[innerIdx] = tmpSurf;
      windingArray[primaryIdx] = secondaryWinding;
      windingArray[innerIdx] = primaryWinding;
      primaryWinding = windingArray[primaryIdx];
      secondaryWinding = windingArray[innerIdx];

      swappedB = (sharedIdxA + sharedEdgeCount - 1) % secondaryWinding->ptCount;
      sharedIdxA = (primaryWinding->ptCount - sharedEdgeCount + sharedIdxB + 1) % primaryWinding->ptCount;
      sharedIdxB = swappedB;
    }

    if ( sharedEdgeCount == secondaryWinding->ptCount )
    {
      RemoveSharedBoundaryPoints(primaryWinding, auxStride, sharedIdxA, sharedEdgeCount);
      FreeTriSurf(surfArray[innerIdx]);
      FreeIntWinding(secondaryWinding);
      count--;
      memmove(&surfArray[innerIdx], &surfArray[innerIdx + 1], (count - innerIdx) * sizeof(TriSurf_t *));
      memmove(&windingArray[innerIdx], &windingArray[innerIdx + 1], (count - innerIdx) * sizeof(windingArray[0]));
      windingArray[count] = NULL;
    }
    else
    {
    splicedWinding = SpliceWindingsAtSharedEdge(primaryWinding, secondaryWinding, auxStride, primaryIdx, innerIdx, sharedIdxA, sharedIdxB, sharedEdgeCount);
    ExpandBounds(surfArray[innerIdx]->mins, surfArray[innerIdx]->maxs, surfArray[primaryIdx]->mins, surfArray[primaryIdx]->maxs);
    FreeTriSurf(surfArray[innerIdx]);
    memmove(&surfArray[innerIdx], &surfArray[innerIdx + 1], (count - innerIdx - 1) * sizeof(TriSurf_t *));
    FreeIntWinding(primaryWinding);
    FreeIntWinding(secondaryWinding);
    primaryWinding = splicedWinding;
    windingArray[primaryIdx] = splicedWinding;
    count--;
    memmove(&windingArray[innerIdx], &windingArray[innerIdx + 1], (count - innerIdx) * sizeof(windingArray[0]));
    windingArray[count] = NULL;
    }
    innerIdx = primaryIdx;
  }

  return count;
}

static int ShadowMid_TryMergeNotchPair(int primaryIdx, TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxStride) // original name unknown
{
  IntWinding_t *primaryWinding, *secondaryWinding, *splicedWinding;
  int innerIdx, sharedEdgeCount;
  int sharedIdxA, sharedIdxB;

  primaryWinding = windingArray[primaryIdx];

  for ( innerIdx = primaryIdx + 1; innerIdx < count; innerIdx++ )
  {
    secondaryWinding = windingArray[innerIdx];

    if ( !BoundsOverlap(surfArray[primaryIdx]->mins, surfArray[primaryIdx]->maxs, surfArray[innerIdx]->mins, surfArray[innerIdx]->maxs) )
      continue;

    sharedEdgeCount = FindSharedEdge(primaryWinding, secondaryWinding, &sharedIdxA, &sharedIdxB);
    if ( !sharedEdgeCount )
      continue;

    if ( sharedEdgeCount == primaryWinding->ptCount )
    {
      TriSurf_t *tmpSurf = surfArray[primaryIdx];
      int swappedB;

      surfArray[primaryIdx] = surfArray[innerIdx];
      surfArray[innerIdx] = tmpSurf;
      windingArray[primaryIdx] = secondaryWinding;
      windingArray[innerIdx] = primaryWinding;
      primaryWinding = windingArray[primaryIdx];
      secondaryWinding = windingArray[innerIdx];

      swappedB = (sharedIdxA + sharedEdgeCount - 1) % secondaryWinding->ptCount;
      sharedIdxA = (primaryWinding->ptCount - sharedEdgeCount + sharedIdxB + 1) % primaryWinding->ptCount;
      sharedIdxB = swappedB;
    }

    if ( sharedEdgeCount == secondaryWinding->ptCount )
    {
      RemoveSharedBoundaryPoints(primaryWinding, auxStride, sharedIdxA, sharedEdgeCount);
      FreeTriSurf(surfArray[innerIdx]);
      FreeIntWinding(secondaryWinding);
      count--;
      memmove(&surfArray[innerIdx], &surfArray[innerIdx + 1], (count - innerIdx) * sizeof(TriSurf_t *));
      memmove(&windingArray[innerIdx], &windingArray[innerIdx + 1], (count - innerIdx) * sizeof(windingArray[0]));
      windingArray[count] = NULL;
    }
    else
    {
      splicedWinding = SpliceWindingsAtSharedEdge(primaryWinding, secondaryWinding, auxStride, primaryIdx, innerIdx, sharedIdxA, sharedIdxB, sharedEdgeCount);
      ExpandBounds(surfArray[innerIdx]->mins, surfArray[innerIdx]->maxs, surfArray[primaryIdx]->mins, surfArray[primaryIdx]->maxs);
      FreeTriSurf(surfArray[innerIdx]);
      memmove(&surfArray[innerIdx], &surfArray[innerIdx + 1], (count - innerIdx - 1) * sizeof(TriSurf_t *));
      FreeIntWinding(primaryWinding);
      FreeIntWinding(secondaryWinding);
      primaryWinding = splicedWinding;
      windingArray[primaryIdx] = splicedWinding;
      count--;
      memmove(&windingArray[innerIdx], &windingArray[innerIdx + 1], (count - innerIdx) * sizeof(windingArray[0]));
      windingArray[count] = NULL;
    }
    innerIdx = primaryIdx;
  }

  return count;
}

void BuildMidpointShadowCasters(tree_t *visGroups) // original name unknown
{
  if ( shadowMidGlob.triCount )
  {
    GridTree_Init();
    TJunc_Init(sizeof(SmAuxVert_t));
    g_lerpAuxDataCallback = (void (*)(float *, float *, double, float *))SM_InterpolateVert;
    ShadowMid_SortShadowTris();
    ShadowMid_FindMinimalCastingTris();
    MergeShadowCasters(visGroups);
    ShadowMid_SimplifyConcaveHoles();
    PlugShadowCasterNotches();
    ShadowMid_FixTJunctions();
    ShadowMid_SnapAndMergeVerts();
    ShadowMid_TriangulateConcaveCasters();
    FreeAllTriSurfs();
    g_lerpAuxDataCallback = NULL;
    TJunc_Init(0);
    GridTree_Shutdown();
  }
  ShadowMid_Shutdown();
}


}
