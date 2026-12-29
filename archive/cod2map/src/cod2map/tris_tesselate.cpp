/*
tris_tesselate.c — Tesselation and triangulation

Reconstructed from cod2map.exe by Rose.

Triangulates concave windings into triangle fans using ear-clipping.
Handles split point insertion along edges, degenerate edge removal,
self-intersection detection and repair, and ear validity checking
against the winding's 2D projection.
*/

#include "cod2map.h"
#include "tris.h"
enum { TRI_CLIP_EAR_FORBIDDING_COINCIDENT, TRI_CLIP_EAR_ALLOWING_COINCIDENT };

static struct
{
  int splitCount;
  int degenerateCount;
} tessGlob;

static const struct { int command; float tolerance; } triCtrl[NUM_TESS_CLIP_EAR_PASSES] = {
  { 0, 2.0f }, { 0, 0.5f }, { 0, 0.125f }, { 0, 0.01f },
  { 1, 2.0f }, { 1, 0.5f }, { 1, 0.125f }, { 1, 0.01f },
  { 0, 0.0005f }, { 0, 0.0f }, { 1, 0.0005f }, { 1, 0.0f },
};
typedef struct TessSplitPoint_s {
    int      edgeIdx;  /* [0]  edge index in winding */
    float    position; /* [4]  position along edge */
    int      vertIdx;  /* [8]  source vertex index */
    intptr_t auxData;  /* [12] aux data pointer (freed after use) */
} tessSplitPoint_t;
typedef struct {
    double normal[2];
    double dist;
    double alongDist;
    double length;
    double height;
} triSide_t;

extern "C" {


static int TessSplitPointCompare(const void *va, const void *vb);
void SetupTriSide(const float *v0, const float *v1, int axisX, int axisY, triSide_t *side);
static char PointOutsideSide(const triSide_t *side, const float *v, int axisX, int axisY);
static char PointOutsideTriangle(const float *v, int axisX, int axisY, const triSide_t *sideA, const triSide_t *sideB, const triSide_t *sideC);
static char TrisCheckBothEdges(const float *v0, const float *v1, int axisX, int axisY, const triSide_t *sideA, const triSide_t *sideB, const triSide_t *sideC);
static char TrisVerticesCoincident2D(const winding_t *w, int axisX, int axisY, int idxB, int idxC, int idxD, int idxA);
static double TrisLargestAngleCosine(double lenA, double lenB, double lenC);
static char TrisSetupTrianglePlanes(const winding_t *w, int vertIdxB, int vertIdxC, int vertIdxA, int axisX, int axisY, float tolerance, triSide_t *sideBA, triSide_t *sideAC, triSide_t *sideCB);
static char TesselateCheckEarValidity(const winding_t *w, int earPrev, int earTip, int earNext, int axisX, int axisY, bool allowCoincident, const triSide_t *side0, const triSide_t *side1, const triSide_t *side2);

static void TesselateFindSplitCandidates( winding_t **wPtr, winding_t **wOrigPtr, void **auxDataPtr, int auxElemSize, float *surfNormal );
static void TesselateRemoveDegenerateEdges(winding_t *w, winding_t *wOrig, char *auxData, int auxElemSize);
static char TesselateFixIntersections(TriSurf_t *surf, int axisX, int axisY, float tolerance);
static void TesselateRemoveVertex(int index, TriSurf_t *surf);


static int TessSplitPointCompare(const void *va, const void *vb)
{
  const tessSplitPoint_t *a = (const tessSplitPoint_t *)va;
  const tessSplitPoint_t *b = (const tessSplitPoint_t *)vb;

  if ( a->edgeIdx != b->edgeIdx )
    return a->edgeIdx - b->edgeIdx;
  return a->position < b->position ? -1 : 1;
}


/*
================
TesselateInsertVertices

Inserts split vertices into winding at edge positions
================
*/
void TesselateInsertVertices( char *splitPoints, int numSplits, winding_t **w, winding_t **wOrig, void **auxData, int auxElemSize )
{
  tessSplitPoint_t *splits = (tessSplitPoint_t *)splitPoints;
  winding_t *newW, *newWOrig;
  void *newAux;
  int src, dst, si, splitVert;

#line 82
  Assert( w );
#line 83
  Assert( wOrig );
#line 84
  Assert( auxData );
#line 85
  Assert( *w );
#line 86
  Assert( *wOrig );
#line 87
  AssertVar( auxElemSize ? *auxData != 0 : *auxData == 0, auxElemSize, "%i" );

  tessGlob.splitCount += numSplits;
  if ( numSplits > 1 )
    qsort( splits, numSplits, sizeof(tessSplitPoint_t), (int (*)(const void*, const void*))TessSplitPointCompare );

  newW = AllocWinding( (*w)->numpoints + numSplits );
  newWOrig = AllocWinding( (*wOrig)->numpoints + numSplits );
  newAux = auxElemSize ? operator new( auxElemSize * ((*w)->numpoints + numSplits) ) : 0;

  /* walk source vertices, inserting split points at edge boundaries */
  dst = 0;
  si = 0;
  for ( src = 0; src < (*w)->numpoints; src++ )
  {
    /* copy source vertex */
    VectorCopy( (*w)->p[src], newW->p[dst] );
    VectorCopy( (*wOrig)->p[src], newWOrig->p[dst] );
    if ( auxElemSize )
      AuxDataCopy( auxElemSize, (char *)*auxData, src, 1, (char *)newAux, dst );
    dst++;

    /* insert any split points belonging to this edge */
    while ( si < numSplits && splits[si].edgeIdx == src )
    {
      /* skip near-duplicate splits on the same edge */
      if ( !si || splits[si - 1].edgeIdx != src || splits[si].position - splits[si - 1].position > (float)PLANESIDE_EPSILON )
      {
        splitVert = splits[si].vertIdx;
        VectorCopy( (*w)->p[splitVert], newW->p[dst] );
        VectorCopy( (*wOrig)->p[splitVert], newWOrig->p[dst] );
        if ( auxElemSize )
          AuxDataCopy( auxElemSize, (char *)splits[si].auxData, 0, 1, (char *)newAux, dst );
        dst++;
      }
      if ( auxElemSize )
        operator delete( (void *)splits[si].auxData );
      si++;
    }
  }

  newW->numpoints = dst;
  newWOrig->numpoints = dst;
  FreeWinding( *w );
  FreeWinding( *wOrig );
  operator delete( *auxData );
  *w = newW;
  *wOrig = newWOrig;
  *auxData = newAux;
}


/*
================
TesselateFindSplitCandidates

Finds vertices close to edges, generates split points for T-junction fixing
================
*/
static void TesselateFindSplitCandidates( winding_t **wPtr, winding_t **wOrigPtr, void **auxDataPtr, int auxElemSize, float *surfNormal )
{
  int axisX, axisY, edge, prev, inner, testIdx, numSplits;
  float edgeDir[2];
  float edgeLen, proj, perp;
  float edgeProjOfs, edgePerpOfs;
  tessSplitPoint_t splits[MAX_SPLIT_BUF_SIZE / sizeof(tessSplitPoint_t)];

  Vec3ProjectionCoords( surfNormal, &axisX, &axisY );
  numSplits = 0;

  prev = (*wPtr)->numpoints - 1;
  for ( edge = 0; edge < (*wPtr)->numpoints; edge++ )
  {
    edgeDir[0] = (*wPtr)->p[edge][axisX] - (*wPtr)->p[prev][axisX];
    edgeDir[1] = (*wPtr)->p[edge][axisY] - (*wPtr)->p[prev][axisY];
    edgeLen = Vec2Normalize( edgeDir );

    edgeProjOfs = edgeDir[0] * (*wPtr)->p[prev][axisX] + edgeDir[1] * (*wPtr)->p[prev][axisY];
    edgePerpOfs = edgeDir[1] * (*wPtr)->p[prev][axisX] - edgeDir[0] * (*wPtr)->p[prev][axisY];

    for ( inner = 1; inner < (*wPtr)->numpoints - 1; inner++ )
    {
      testIdx = (edge + inner) % (*wPtr)->numpoints;

      perp = edgeDir[1] * (*wPtr)->p[testIdx][axisX] - edgeDir[0] * (*wPtr)->p[testIdx][axisY] - edgePerpOfs;
      if ( perp * perp >= 0.015006251f )
        continue;

      proj = edgeDir[0] * (*wPtr)->p[testIdx][axisX] + edgeDir[1] * (*wPtr)->p[testIdx][axisY] - edgeProjOfs;
      if ( proj <= 0.061250001f || edgeLen - 0.061250001f <= proj )
        continue;

      splits[numSplits].edgeIdx = prev;
      splits[numSplits].position = proj;
      splits[numSplits].vertIdx = testIdx;
      if ( auxElemSize )
      {
        splits[numSplits].auxData = (intptr_t)operator new( auxElemSize );
        g_lerpAuxDataCallback(
            (float *)((char *)*auxDataPtr + prev * auxElemSize),
            (float *)((char *)*auxDataPtr + edge * auxElemSize),
            proj / edgeLen,
            (float *)splits[numSplits].auxData);
      }
      else
      {
        splits[numSplits].auxData = 0;
      }
      numSplits++;
    }

    prev = edge;
  }

  if ( numSplits )
    TesselateInsertVertices( (char *)splits, numSplits, wPtr, wOrigPtr, auxDataPtr, auxElemSize );
}


static void TesselateRemoveDegenerateEdges(winding_t *w, winding_t *wOrig, char *auxData, int auxElemSize)
{
  int im2;
  int im1;
  int i;

  for ( ;; )
  {
    im2 = w->numpoints - 2;
    im1 = w->numpoints - 1;

    for ( i = 0; ; i++ )
    {
      if ( i >= w->numpoints )
        return;
      const float *p = w->p[i];
      if ( w->p[im2][0] == p[0] && w->p[im2][1] == p[1] && w->p[im2][2] == p[2] )
        break;

      im2 = im1;
      im1 = i;
    }

    w->numpoints -= 2;
    wOrig->numpoints -= 2;
    tessGlob.degenerateCount++;

    if ( w->numpoints < 3 )
    {
      tessGlob.degenerateCount++;
      return;
    }

    if ( im1 == w->numpoints || im2 == w->numpoints )
      continue;

    if ( im1 == 0 )
    {
      memmove(w->p[0], w->p[2], w->numpoints * sizeof(vec3_t));
      memmove(wOrig->p[0], wOrig->p[2], wOrig->numpoints * sizeof(vec3_t));
      AuxDataMove(auxElemSize, auxData, 0, 2, w->numpoints);
    }
    else
    {
#line 250
      Assert( w->numpoints + 2 - i > 0 );
#line 251
      Assert( im2 < i );
      memmove(w->p[im2], w->p[i], (w->numpoints - im2) * sizeof(vec3_t));
      memmove(wOrig->p[im2], wOrig->p[i], (wOrig->numpoints - im2) * sizeof(vec3_t));
      AuxDataMove(auxElemSize, auxData, im2, 2, w->numpoints);
    }
  }
}


static int TesselateEdgesIntersect(const float *a0, const float *a1, const float *b0, const float *b1, int axisX, int axisY, float *hit, float *tA, float *tB)
{
  float dirA[3];
  float dirB[3];
  float hitA[3];
  float hitB[3];
  float db0;
  float db1;
  float da0;
  float da1;

  VectorSubtract(a1, a0, dirA);

  db0 = (b0[axisX] - a0[axisX]) * dirA[axisY] - (b0[axisY] - a0[axisY]) * dirA[axisX];
  db1 = (b1[axisX] - a0[axisX]) * dirA[axisY] - (b1[axisY] - a0[axisY]) * dirA[axisX];

  if ( db0 <= -0.001f && db1 <= -0.001f )
    return 0;
  if ( db0 >= 0.001f && db1 >= 0.001f )
    return 0;

  VectorSubtract(b1, b0, dirB);

  da0 = (a0[axisX] - b0[axisX]) * dirB[axisY] - (a0[axisY] - b0[axisY]) * dirB[axisX];
  da1 = (a1[axisX] - b0[axisX]) * dirB[axisY] - (a1[axisY] - b0[axisY]) * dirB[axisX];

  if ( da0 <= -0.001f && da1 <= -0.001f )
    return 0;
  if ( da0 >= 0.001f && da1 >= 0.001f )
    return 0;

  if ( db0 * db0 < 0.00390625f && db1 * db1 < 0.00390625f && da0 * da0 < 0.00390625f && da1 * da1 < 0.00390625f )
    return 2;

  *tA = da0 / (da0 - da1);
  *tB = db0 / (db0 - db1);

  Vec3Lerp(a0, a1, *tA, hitA);
  Vec3Lerp(b0, b1, *tB, hitB);
  Vec3Avg(hitA, hitB, hit);
  return 1;
}


static char TesselateFixIntersections(TriSurf_t *surf, int axisX, int axisY, float tolerance)
{
  float hit[3];
  winding_t *w;
  float toleranceSq;
  float dist[2];
  float tA;
  float tB;
  int start[2];
  int end[2];
  int j;
  int cand[2];
  int which;
  char movedAny;

#line 331
  Assert( surf );
#line 332
  Assert( surf->verts.w );
#line 333
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_WORIG );

  w = surf->verts.w;
  toleranceSq = tolerance * tolerance;
  movedAny = 0;

  start[0] = w->numpoints - 1;

  for ( end[0] = 0; end[0] < w->numpoints; end[0]++ )
  {
    for ( j = 2; j < w->numpoints - 2; j++ )
    {
      start[1] = (start[0] + j) % w->numpoints;
      end[1] = (start[1] + 1) % w->numpoints;

      if ( TesselateEdgesIntersect(w->p[start[0]], w->p[end[0]], w->p[start[1]], w->p[end[1]], axisX, axisY, hit, &tA, &tB) != 1 )
        continue;

      cand[0] = (tA < 0.5f) ? start[0] : end[0];
      dist[0] = Vec3DistanceSq(w->p[cand[0]], hit);
      if ( dist[0] < toleranceSq )
        continue;

      cand[1] = (tB < 0.5f) ? start[1] : end[1];
      dist[1] = Vec3DistanceSq(w->p[cand[1]], hit);
      if ( dist[1] < toleranceSq )
        continue;

      movedAny = 1;
      which = (dist[1] < dist[0]);
      VectorCopy(hit, w->p[cand[which]]);
    }

    start[0] = end[0];
  }

  if ( !movedAny )
    return 0;

  TesselateFindSplitCandidates(&surf->verts.w, &surf->transient.wOrig, &surf->verts.auxData, surf->auxElemSize, surf->props->plane);
  return 1;
}


static void TesselateRemoveVertex(int index, TriSurf_t *surf)
{
  winding_t *w;
  winding_t *wOrig;

#line 377
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_WORIG );

  w = surf->verts.w;
  w->numpoints--;
  wOrig = surf->transient.wOrig;
  wOrig->numpoints--;

  if ( index != w->numpoints )
  {
    memmove(w->p[index], w->p[index + 1], (w->numpoints - index) * sizeof(vec3_t));
    memmove(wOrig->p[index], wOrig->p[index + 1], (wOrig->numpoints - index) * sizeof(vec3_t));
    if ( surf->auxElemSize )
      AuxDataMove(surf->auxElemSize, (char *)surf->verts.auxData, index, 1, w->numpoints);
  }
}


double SignedDistanceAlongSide(const triSide_t *side, const float *v, int x, int y)
{
  return v[x] * side->normal[1] - v[y] * side->normal[0] - side->alongDist;
}


double SignedDistanceFromSide(const triSide_t *side, const float *v, int x, int y)
{
  return v[x] * side->normal[0] + v[y] * side->normal[1] - side->dist;
}


static char PointOutsideSide(const triSide_t *side, const float *v, int x, int y)
{
  double dist = SignedDistanceFromSide(side, v, x, y);

  if ( dist < 0.0 )
    return true;
  return dist > side->height;
}


static char PointBehindSide(const triSide_t *side, const float *v, int x, int y)
{
  return SignedDistanceFromSide(side, v, x, y) < 0.0;
}


void SetupTriSide(const float *v0, const float *v1, int x, int y, triSide_t *side)
{
  double invLength;

  side->normal[0] = v0[y] - v1[y];
  side->normal[1] = v1[x] - v0[x];
  side->length = sqrt(side->normal[0] * side->normal[0] + side->normal[1] * side->normal[1]);
#line 440
  Assert( side->length > 0 );
  invLength = 1.0 / side->length;
  side->normal[0] = side->normal[0] * invLength;
  side->normal[1] = side->normal[1] * invLength;
  side->dist = v0[x] * side->normal[0] + v0[y] * side->normal[1];
  side->alongDist = v0[x] * side->normal[1] - v0[y] * side->normal[0];
#line 447
  Assert( fabs( SignedDistanceAlongSide( side, v1, x, y ) - side->length ) < EQUAL_EPSILON );
}


static char PointOutsideTriangle(const float *v, int x, int y, const triSide_t *sideA, const triSide_t *sideB, const triSide_t *sideC)
{
  if ( PointBehindSide(sideA, v, x, y) )
    return true;
  if ( PointBehindSide(sideB, v, x, y) )
    return true;
  if ( PointBehindSide(sideC, v, x, y) )
    return false;
  return true;
}


static char TrisCheckBothEdges(const float *v0, const float *v1, int axisX, int axisY, const triSide_t *sideA, const triSide_t *sideB, const triSide_t *sideC)
{
  if ( !PointOutsideTriangle(v0, axisX, axisY, sideA, sideB, sideC) )
    return false;
  return PointOutsideTriangle(v1, axisX, axisY, sideA, sideB, sideC) != 0;
}


static char TrisVerticesCoincident2D(const winding_t *w, int axisX, int axisY, int idxB, int idxC, int idxD, int idxA)
{
  return w->p[idxB][axisX] == w->p[idxA][axisX]
      && w->p[idxB][axisY] == w->p[idxA][axisY]
      && w->p[idxC][axisX] == w->p[idxD][axisX]
      && w->p[idxC][axisY] == w->p[idxD][axisY];
}


static double TrisLargestAngleCosine(double lenA, double lenB, double lenC)
{
  if ( lenA < lenB )
  {
    if ( lenA < lenC )
      return (lenB * lenB + lenC * lenC - lenA * lenA) * 0.5 / (lenB * lenC);
  }
  else if ( lenB < lenC )
  {
    return (lenA * lenA + lenC * lenC - lenB * lenB) * 0.5 / (lenA * lenC);
  }
  return (lenA * lenA + lenB * lenB - lenC * lenC) * 0.5 / (lenA * lenB);
}


static char TrisSetupTrianglePlanes(const winding_t *w, int vertIdxB, int vertIdxC, int vertIdxA, int axisX, int axisY, float tolerance, triSide_t *sideBA, triSide_t *sideAC, triSide_t *sideCB)
{
  const float *vertA = w->p[vertIdxA];
  const float *vertB = w->p[vertIdxB];
  const float *vertC;

  SetupTriSide(vertB, vertA, axisX, axisY, sideBA);
  vertC = w->p[vertIdxC];
  sideBA->height = SignedDistanceFromSide(sideBA, vertC, axisX, axisY);
  if ( sideBA->height < tolerance )
    return 0;

  SetupTriSide(vertA, vertC, axisX, axisY, sideAC);
  sideAC->height = SignedDistanceFromSide(sideAC, vertB, axisX, axisY);
  if ( sideAC->height < tolerance )
    return 0;

  SetupTriSide(vertC, vertB, axisX, axisY, sideCB);
  sideCB->height = SignedDistanceFromSide(sideCB, vertA, axisX, axisY);
  if ( sideCB->height < tolerance )
    return 0;

  sideBA->dist -= tolerance;
  sideAC->dist -= tolerance;
  sideCB->dist -= tolerance;
  sideBA->height += tolerance + tolerance;
  sideAC->height += tolerance + tolerance;
  sideCB->height += tolerance + tolerance;
  return 1;
}


static char TesselateCheckEarValidity(const winding_t *w, int earPrev, int earTip, int earNext, int axisX, int axisY, bool allowCoincident, const triSide_t *side0, const triSide_t *side1, const triSide_t *side2)
{
  int firstScan;
  int prev;
  int cur;
  int next;

  firstScan = (earNext + 1) % w->numpoints;
  for ( prev = earNext, cur = firstScan, next = (earNext + 2) % w->numpoints; cur != earPrev; prev = cur, cur = next, next = (next + 1) % w->numpoints )
  {
    if ( !PointOutsideSide(side0, w->p[cur], axisX, axisY)
      && !PointOutsideSide(side1, w->p[cur], axisX, axisY)
      && !PointOutsideSide(side2, w->p[cur], axisX, axisY) )
    {
      if ( w->p[cur][axisX] != w->p[earPrev][axisX] || w->p[cur][axisY] != w->p[earPrev][axisY] )
      {
        if ( w->p[cur][axisX] != w->p[earTip][axisX] || w->p[cur][axisY] != w->p[earTip][axisY] )
        {
          if ( w->p[cur][axisX] != w->p[earNext][axisX] )
            return 0;
          if ( w->p[cur][axisY] != w->p[earNext][axisY] )
            return 0;
          if ( !TrisCheckBothEdges(w->p[prev], w->p[next], axisX, axisY, side1, side0, side2) )
            return 0;
          if ( !allowCoincident && TrisVerticesCoincident2D(w, axisX, axisY, prev, next, earTip, (earNext + 1) % w->numpoints) )
            return 0;
        }
        else
        {
          if ( !TrisCheckBothEdges(w->p[prev], w->p[next], axisX, axisY, side2, side1, side0) )
            return 0;
          if ( !allowCoincident && TrisVerticesCoincident2D(w, axisX, axisY, prev, next, earPrev, earNext) )
            return 0;
        }
      }
      else
      {
        if ( !TrisCheckBothEdges(w->p[prev], w->p[next], axisX, axisY, side0, side2, side1) )
          return 0;
        if ( !allowCoincident && TrisVerticesCoincident2D(w, axisX, axisY, prev, next, (w->numpoints + earPrev - 1) % w->numpoints, earTip) )
          return 0;
      }
    }

  }
  return 1;
}


/*
================
TesselateClipEar

Clips best ear from polygon: scan all control passes, emit triangle, remove vertex
================
*/
void TesselateClipEar( TriSurf_t *ts, int cellIndex, int cullGroupIndex, int axisX, int axisY, void (*triCallback)(TriSurf_t *, int, int, int, int, int) )
{
  winding_t *w;
  winding_t *origW;
  int bestEar, prev, ear, after, prevClip, checkIdx;
  unsigned int ctrlIndex;
  triSide_t sideBA, sideAC, sideCB;
  double earCos, bestCos;
  float tolerance;
  bool allowCoinc;

  /* find best ear across all control passes; retry after fixing intersections */
  for ( ;; )
  {
#line 609
    Assert( GetTrisTransientMode() == TRIS_TRANSIENT_WORIG );
    w = ts->verts.w;
    bestCos = FLT_MAX;
    origW = ts->transient.wOrig;
    bestEar = -1;

    for ( ctrlIndex = 0; bestEar == -1 && ctrlIndex < sizeof(triCtrl) / sizeof(triCtrl[0]); ctrlIndex++ )
    {
#line 620
      AssertFatal( triCtrl[ctrlIndex].command == TRI_CLIP_EAR_FORBIDDING_COINCIDENT || triCtrl[ctrlIndex].command == TRI_CLIP_EAR_ALLOWING_COINCIDENT );
      allowCoinc = triCtrl[ctrlIndex].command == TRI_CLIP_EAR_ALLOWING_COINCIDENT;
      tolerance = triCtrl[ctrlIndex].tolerance;

      /* scan all vertices as ear candidates */
      prev = w->numpoints - 2;
      ear = prev + 1;
      for ( after = 0; after < w->numpoints; prev = ear, ear = after, after++ )
      {
        if ( !TrisSetupTrianglePlanes( w, prev, ear, after, axisX, axisY, tolerance, &sideBA, &sideAC, &sideCB ) )
          continue;
        earCos = TrisLargestAngleCosine( sideBA.length, sideAC.length, sideCB.length );
        if ( earCos >= bestCos )
          continue;
        if ( !TesselateCheckEarValidity( w, prev, ear, after, axisX, axisY, allowCoinc, &sideBA, &sideAC, &sideCB ) )
          continue;
        bestCos = earCos;
        bestEar = ear;
      }
    }

    if ( bestEar >= 0 )
      break;
    if ( !TesselateFixIntersections( ts, axisX, axisY, TESS_INTERSECT_EPSILON )
      && !TesselateFixIntersections( ts, axisX, axisY, TESS_INTERSECT_EPSILON_FINE )
      && !TesselateFixIntersections( ts, axisX, axisY, PLANESIDE_EPSILON ) )
    {
      Error( "code bug: triangulation failed! %08x\n", ts );
      break;
    }
  }

  /* emit the ear triangle and remove the ear vertex */
  after = (bestEar + 1) % w->numpoints;
  prev = (w->numpoints + bestEar - 1) % w->numpoints;
  triCallback( ts, prev, bestEar, after, cellIndex, cullGroupIndex );
  TesselateRemoveVertex( bestEar, ts );

  /* adjust indices after vertex removal */
  if ( bestEar != w->numpoints )
  {
    after--;
    if ( !bestEar )
      prev--;
  }

  /* check if clipping created degenerate edges */
  prevClip = (w->numpoints + prev - 1) % w->numpoints;
  checkIdx = (after + 1) % w->numpoints;
  if ( Vec3Compare( w->p[prev], w->p[checkIdx] )
    || Vec3Compare( w->p[prevClip], w->p[after] ) )
  {
    TesselateRemoveDegenerateEdges( w, origW, (char *)ts->verts.auxData, ts->auxElemSize );
  }
}


/*
================
TrisLoadWindingBin

Loads test winding from winding.bin for tessellation debugging
================
*/
TriSurf_t *TrisLoadWindingBin()
{
  FILE *binFile;
  winding_t *winding;
  winding_t *origWinding;
  TriSurf_t *surf;
  void *vertData;
  size_t numPoints;

  binFile = fopen("winding.bin", "rb");
  if ( !binFile )
    return NULL;
  vertData = operator new(sizeof(TriSurfProps_t));
  fread(vertData, sizeof(TriSurfProps_t), 1, binFile);
  fread(&numPoints, sizeof(int), 1, binFile);
  winding = AllocWinding((int)numPoints);
  winding->numpoints = (int)numPoints;
  origWinding = AllocWinding((int)numPoints);
  origWinding->numpoints = (int)numPoints;
  fread(winding->p, sizeof(vec3_t), numPoints, binFile);
  fread(origWinding->p, sizeof(vec3_t), numPoints, binFile);
  fclose(binFile);
  surf = (TriSurf_t *)operator new(sizeof(TriSurf_t));
  memset(surf, 0, sizeof(TriSurf_t));
  surf->verts.w = winding;
  surf->props = (TriSurfProps_t *)vertData;
  surf->transient.wOrig = origWinding;
  return surf;
}


void TesselateWinding(TriSurf_t *surf, int cellIndex, int cullGroupIndex, void (*triCallback)(TriSurf_t *, int, int, int, int, int))
{
  winding_t **verts;
  winding_t *w;
  float normal[3];
  float dist;
  int axisX;
  int axisY;

#line 760
  Assert( (cellIndex == CELLNUM_UNKNOWN && cullGroupIndex >= 0) || (cellIndex >= 0 && cullGroupIndex == -1) );
#line 761
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_WORIG );

  verts = &surf->verts.w;
  if ( (*verts)->numpoints == 3 )
  {
    triCallback(surf, 0, 1, 2, cellIndex, cullGroupIndex);
    return;
  }

  TesselateFindSplitCandidates(verts, &surf->transient.wOrig, &surf->verts.auxData, surf->auxElemSize, surf->props->plane);
  TesselateRemoveDegenerateEdges(*verts, surf->transient.wOrig, (char *)surf->verts.auxData, surf->auxElemSize);

  if ( surf->verts.w->numpoints < 3 )
    return;
  w = *verts;
  if ( !WindingPlaneAverage(w->numpoints, w->p[0], normal, &dist) )
    return;

  Vec3ProjectionCoords(normal, &axisX, &axisY);

  while ( (*verts)->numpoints > 3 )
    TesselateClipEar(surf, cellIndex, cullGroupIndex, axisX, axisY, triCallback);

  if ( (*verts)->numpoints == 3 )
    triCallback(surf, 0, 1, 2, cellIndex, cullGroupIndex);
}


static void TesselateNoopCallback(TriSurf_t *ts, int v0, int v1, int v2, int cellIndex, int cullGroupIndex) {}


void TrisTestWindingBin()
{
  TriSurf_t *surf;

  surf = TrisLoadWindingBin();
  if ( surf )
  {
    SetTrisTransientMode(TRIS_TRANSIENT_WORIG, 1);
    TesselateWinding(surf, TESS_CELL_SHADOW, 0, TesselateNoopCallback);
    SetTrisTransientMode(TRIS_TRANSIENT_NONE, 1);
  }
}


} // extern "C"
