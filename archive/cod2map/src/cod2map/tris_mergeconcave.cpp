/*
tris_mergeconcave.cpp - concave winding merging
*/

#include "cod2map.h"
#include "tris.h"

static const vec3_t mergeExpand = { 0.01f, 0.01f, 0.01f };
typedef struct {
  char   (*GroupableCallback)(TriSurf_t *, TriSurf_t *);
  MergeCallback_t   callbackFn;
  TriSurf_t       **visGroupListHead;
  int      checkCount;
  TriSurf_t        *checkSurf;
  TriSurf_t       **surfs;
  int      surfCapacity;
  int      surfCount;
  float  (*vertMap)[3];
  int      vertCount;
} mergeGlob_t;

extern "C" {

// 8 bytes of storage before mergeGlob, not referenced in retail, original names unknown
int UNNAMED_0x13d3132c[2];
static mergeGlob_t mergeGlob;


static int GetOrAddMergeVertex(float *v);
static void RemoveOverlappingWindings( int mode );
static void MergeConcave_FindMergeGroup(TriSurf_t *seedSurf);
static void MergeWindingsAtBridge(WindingAuxPair_t *vertsInner, WindingAuxPair_t *vertsOuter, int bridgeInner, int bridgeOuter, int auxElemSize, WindingAuxPair_t *verts);
static char FindBestBridgeEdge(float *plane, winding_t *wInner, winding_t *wOuter, WindingAuxPair_t *holeWindings, int holeCount, int *outInnerIdx, int *outOuterIdx, float *bestDistSq);
static int FindHoles(WindingAuxPair_t *verts, float *plane, intptr_t *holes, float *holeArea, int auxElemSize, int extraParam);
static bool IsValidHole(tree_t *bspHead, winding_t *w, float area, float *plane);
void Merge_ClearSurfs(void);
static char AnyWindingHasCrossingEdge( WindingAuxPair_t *windingPairs, int pairCount, float *edgeStart, float *edgeEnd, int axisU, int axisV );
static char FindWindingDiagonal(winding_t *w, int *outStart0, int *outEnd0, int *outStart1, int *outEnd1);
static int WindingCopyArc(WindingAuxPair_t *srcPair, int startIdx, WindingAuxPair_t *dstPair, int endIdx, int auxElemSize);
static int AllocWindingForArc(int extraDataSize, WindingAuxPair_t *arc, WindingAuxPair_t *verts, int startIdx, int endIdx);
static char IsEdgeConcave(winding_t *w, float *normal, float *vertA, float *vertB, float *adjVert);
char ValidateHoles(TriSurf_t *ts, float epsilon);
void MergeReturnSurfaces(TriSurf_t **visGroupList);
size_t MergeGroupSurfaces( int mode, TriSurf_t *baseSurf, MergeCallback_t mergeCallback, int mergeFlags);
int Merge_SurfCount(void);
int Merge_HasSurfs(void);
char WindingInsideBSP(int *w, float *plane, node_t *node);

/*
================
WindingEdgesIntersect

Tests if two edges intersect in 2D projection.
================
*/
bool WindingEdgesIntersect(float *p1, float *p2, float *p3, float *p4, int axisU, int axisV)
{
  float edgeDir[3];
  float sideP4;
  float sideP3;
  float sideP2;
  float sideP1;

  /* 2D cross product: classify p3 and p4 against edge p1→p2 */
  VectorSubtract(p2, p1, edgeDir);
  sideP3 = ((double)p3[axisU] - p1[axisU])*edgeDir[axisV] - ((double)p3[axisV] - p1[axisV])*edgeDir[axisU];
  sideP4 = ((double)p4[axisU] - p1[axisU])*edgeDir[axisV] - ((double)p4[axisV] - p1[axisV])*edgeDir[axisU];

  /* both points must be on opposite sides (or one on the line) */
  if ( (sideP3 <= -0.001f && sideP4 <= -0.001f) || (sideP3 >= 0.001f && sideP4 >= 0.001f) )
    return 0;

  /* classify p1 and p2 against edge p3→p4 */
  VectorSubtract(p4, p3, edgeDir);
  sideP1 = ((double)p1[axisU] - p3[axisU])*edgeDir[axisV] - ((double)p1[axisV] - p3[axisV])*edgeDir[axisU];
  sideP2 = ((double)p2[axisU] - p3[axisU])*edgeDir[axisV] - ((double)p2[axisV] - p3[axisV])*edgeDir[axisU];
  if ( (sideP1 <= -0.001f && sideP2 <= -0.001f) || (sideP1 >= 0.001f && sideP2 >= 0.001f) )
    return 0;

  if ( Vec3Equal(p1, p3) )
    return 0;
  if ( Vec3Equal(p1, p4) )
    return 0;
  if ( Vec3Equal(p2, p3) )
    return 0;
  if ( Vec3Equal(p2, p4) )
    return 0;

  if ( sideP3 * sideP3 < 0.00390625f
    && sideP4 * sideP4 < 0.00390625f
    && sideP1 * sideP1 < 0.00390625f
    && sideP2 * sideP2 < 0.00390625f )
    return 0;
  return 1;
}


/*
================
WindingHasCrossingEdge

Tests if any winding edge crosses the given test edge.
================
*/
bool WindingHasCrossingEdge( winding_t *w, float *edgeStart, float *edgeEnd, int axisU, int axisV )
{
  int prev, i;

  prev = w->numpoints - 1;
  for ( i = 0; i < w->numpoints; i++ )
  {
    if ( WindingEdgesIntersect(w->p[prev], w->p[i], edgeStart, edgeEnd, axisU, axisV) )
      return true;
    prev = i;
  }
  return false;
}


/*
================
AnyWindingHasCrossingEdge

Tests if any winding in the array has a crossing edge.
================
*/
static char AnyWindingHasCrossingEdge( WindingAuxPair_t *windingPairs, int pairCount, float *edgeStart, float *edgeEnd, int axisU, int axisV )
{
  int i;

  for ( i = 0; i < pairCount; i++ )
  {
    if ( WindingHasCrossingEdge(windingPairs[i].w, edgeStart, edgeEnd, axisU, axisV) )
      return 1;
  }
  return 0;
}


/*
================
FindWindingDiagonal

Finds a self-touching diagonal in a winding where two
non-adjacent vertices share the same position, used for
splitting the winding into two sub-windings
================
*/
static char FindWindingDiagonal(winding_t *w, int *outStart0, int *outEnd0, int *outStart1, int *outEnd1)
{
  #define DIAG_EPSILON 0.1f
  int a, b, sep, nextA, prevB;

  for ( a = 0; a < w->numpoints; a++ )
  {
    for ( sep = 3; sep < w->numpoints - 3; sep++ )
    {
      b = (a + sep) % w->numpoints;
      if ( !Vec3CompareEpsilon(w->p[a], w->p[b], DIAG_EPSILON) )
        continue;
      nextA = (a + 1) % w->numpoints;
      prevB = (b + w->numpoints - 1) % w->numpoints;
      if ( !Vec3CompareEpsilon(w->p[nextA], w->p[prevB], DIAG_EPSILON) )
        continue;

      *outStart0 = a;
      *outEnd0 = b;

      if ( !a )
      {
        a = w->numpoints - 1;
        b = (b + 1) % w->numpoints;
        while ( Vec3CompareEpsilon(w->p[a], w->p[b], DIAG_EPSILON) )
        {
          *outStart0 = a;
          *outEnd0 = b;
          a--;
          b = (b + 1) % w->numpoints;
        }
      }

      do
      {
        *outStart1 = nextA;
        *outEnd1 = prevB;
        nextA = (nextA + 1) % w->numpoints;
        prevB = (prevB + w->numpoints - 1) % w->numpoints;
      } while ( *outStart0 != *outStart1 && Vec3CompareEpsilon(w->p[nextA], w->p[prevB], DIAG_EPSILON) );

      return 1;
    }
  }
  return 0;
  #undef DIAG_EPSILON
}


/*
================
WindingCopyArc

Copies an arc of vertices from a source winding pair to a
destination winding pair, handling wrap-around when start > end
================
*/
static int WindingCopyArc(WindingAuxPair_t *srcPair, int startIdx, WindingAuxPair_t *dstPair, int endIdx, int auxElemSize)
{
  winding_t *dstW;
  winding_t *srcW;
  char *srcAux;
  char *dstAux;
  int len;

  dstW = dstPair->w;
  srcW = srcPair->w;
  srcAux = (char *)srcPair->auxData;
  dstAux = (char *)dstPair->auxData;
  if ( startIdx <= endIdx )
  {
    len = endIdx - startIdx + 1;
    memcpy(dstW->p[dstW->numpoints], srcW->p[startIdx], sizeof(vec3_t) * len);
    if ( auxElemSize )
      AuxDataCopy(auxElemSize, srcAux, startIdx, len, dstAux, dstW->numpoints);
    dstW->numpoints += len;
    return dstW->numpoints;
  }
  else
  {
    len = srcW->numpoints - startIdx;
    memcpy(dstW->p[dstW->numpoints], srcW->p[startIdx], sizeof(vec3_t) * len);
    if ( auxElemSize )
      AuxDataCopy(auxElemSize, srcAux, startIdx, len, dstAux, dstW->numpoints);
    dstW->numpoints += len;
    len = endIdx + 1;
    memcpy(dstW->p[dstW->numpoints], srcW->p[0], sizeof(vec3_t) * len);
    if ( auxElemSize )
      AuxDataCopy(auxElemSize, srcAux, 0, len, dstAux, dstW->numpoints);
    dstW->numpoints += len;
    return len;
  }
}


/*
================
AllocWindingForArc

Allocates a new winding and copies an arc of points
from the source winding into it
================
*/
static int AllocWindingForArc(int extraDataSize, WindingAuxPair_t *arc, WindingAuxPair_t *verts, int startIdx, int endIdx)
{
  int arcLen;

  arcLen = endIdx - startIdx;
  if ( arcLen < 0 )
    arcLen += verts->w->numpoints;
  arc->w = AllocWinding(arcLen);
  if ( extraDataSize )
    arc->auxData = operator new(extraDataSize * arcLen);
  else
    arc->auxData = 0;
  arc->w->numpoints = 0;
  return WindingCopyArc(verts, startIdx, arc, (verts->w->numpoints + endIdx - 1) % verts->w->numpoints, extraDataSize);
}


/*
================
IsEdgeConcave

Tests if an edge between two vertices is concave by building
clip planes and checking for violations against winding vertices
================
*/
static char IsEdgeConcave(winding_t *w, float *normal, float *vertA, float *vertB, float *adjVert)
{
  #define CONCAVE_OFFSET 0.0099999998f
  #define BRIDGE_MATCH_EPSILON 0.001f
  float planes[2][4];
  vec3_t edgeDir[2];
  int i, j, k, threshold;

  edgeDir[0][0] = vertB[0] - vertA[0];
  edgeDir[0][1] = vertB[1] - vertA[1];
  edgeDir[0][2] = vertB[2] - vertA[2];
  VectorSubtract(adjVert, vertB, edgeDir[1]);
  for ( i = 0; i < 2; i++ )
  {
    Vec3Cross(edgeDir[i], normal, planes[i]);
    Vec3Normalize(planes[i]);
    planes[i][3] = Vec3Dot(planes[i], vertB) + CONCAVE_OFFSET;
  }

  threshold = 2;
  if ( !(Vec3Dot(planes[0], adjVert) - planes[0][3] > 0) )
    threshold = 1;

  for ( i = 0, j = w->numpoints - 1, k = w->numpoints - 2; i < w->numpoints; k = j, j = i++ )
  {
    float d[2];

    if ( !Vec3Equal(w->p[j], vertB) )
      continue;

    {
      const float *vp0 = w->p[k];
      d[0] = Vec3Dot(planes[0], vp0) - planes[0][3];
    }
    {
      const float *vp0 = w->p[k];
      d[1] = Vec3Dot(planes[1], vp0) - planes[1][3];
    }
    if ( (d[0] > 0) + (d[1] > 0) >= threshold )
      return 1;

    {
      const float *vp0 = w->p[i];
      d[0] = Vec3Dot(planes[0], vp0) - planes[0][3];
    }
    {
      const float *vp0 = w->p[i];
      d[1] = Vec3Dot(planes[1], vp0) - planes[1][3];
    }
    if ( (d[0] > 0) + (d[1] > 0) >= threshold )
      return 1;
  }
  return 0;
  #undef CONCAVE_OFFSET
  #undef BRIDGE_MATCH_EPSILON
}


/*
================
MergeWindingsAtBridge

Merges inner and outer windings at a bridge point by copying
arcs from both windings into the destination winding
================
*/
static void MergeWindingsAtBridge(WindingAuxPair_t *vertsInner, WindingAuxPair_t *vertsOuter, int bridgeInner, int bridgeOuter, int auxElemSize, WindingAuxPair_t *verts)
{
  bool bridgeMatch;
  int adjustedInner;
  int numPtsInner;
  int numPtsOuter;

#line 309
  Assert( verts );
#line 310
  Assert( vertsInner );
#line 311
  Assert( vertsOuter );
#line 313
  Assert( verts->w );
#line 314
  Assert( vertsInner->w );
#line 315
  Assert( vertsOuter->w );
#line 317
  Assert( verts != vertsInner );
#line 318
  Assert( verts != vertsOuter );
#line 319
  Assert( vertsInner != vertsOuter );
#line 321
  Assert( verts->w != vertsInner->w );
#line 322
  Assert( verts->w != vertsOuter->w );
#line 323
  Assert( vertsInner->w != vertsOuter->w );
  numPtsInner = vertsInner->w->numpoints;
  numPtsOuter = vertsOuter->w->numpoints;
  adjustedInner = numPtsInner;
  {
    float *pOuter = vertsOuter->w->p[bridgeOuter];
    float *pInner = vertsInner->w->p[bridgeInner];
    bridgeMatch = (pInner[0] == pOuter[0] && pInner[1] == pOuter[1] && pInner[2] == pOuter[2]);
  }
  if ( bridgeMatch )
    adjustedInner--;
  verts->w->numpoints = 0;
  WindingCopyArc(vertsInner, (bridgeInner + 1) % numPtsInner, verts, (adjustedInner + bridgeInner) % numPtsInner, auxElemSize);
  WindingCopyArc(vertsOuter, bridgeOuter, verts, (numPtsOuter + bridgeOuter - 1) % numPtsOuter, auxElemSize);
  WindingCopyArc(vertsOuter, bridgeOuter, verts, bridgeOuter, auxElemSize);
  if ( !bridgeMatch )
    WindingCopyArc(vertsInner, bridgeInner, verts, bridgeInner, auxElemSize);
}


/*
================
FindBestBridgeEdge

Finds the shortest non-crossing non-concave bridge edge
between an inner and outer winding for hole insertion
================
*/
static char FindBestBridgeEdge(float *plane, winding_t *wInner, winding_t *wOuter, WindingAuxPair_t *holeWindings, int holeCount, int *outInnerIdx, int *outOuterIdx, float *bestDistSq)
{
  int iI, iO;
  int axisU, axisV;
  char found;

#line 366
  Assert( plane );
  Assert( wInner );
  Assert( wOuter );
  Assert( wInner != wOuter );
  Assert( WindingAreaWithKnownNormal( wOuter, plane ) >= 0 );
  Assert( WindingAreaWithKnownNormal( wInner, plane ) <= 0 );
  PickProjectionAxes(plane, &axisU, &axisV);

  found = 0;
  for ( iI = 0; iI < wInner->numpoints; iI++ )
  {
    int prevI = (iI + wInner->numpoints - 1) % wInner->numpoints;
    int nextI = (iI + 1) % wInner->numpoints;

    for ( iO = 0; iO < wOuter->numpoints; iO++ )
    {
      vec3_t delta;
      float distSq;
      int prevO, nextO;

      VectorSubtract(wInner->p[iI], wOuter->p[iO], delta);
      distSq = Vec3LengthSq(delta);

      if ( distSq >= *bestDistSq )
        continue;

      prevO = (iO + wOuter->numpoints - 1) % wOuter->numpoints;
      nextO = (iO + 1) % wOuter->numpoints;

      /* check for crossing edges */
      if ( WindingHasCrossingEdge(wInner, wInner->p[iI], wOuter->p[iO], axisU, axisV) )
        continue;
      if ( WindingHasCrossingEdge(wOuter, wInner->p[iI], wOuter->p[iO], axisU, axisV) )
        continue;

      /* check for concavity at all four edge junctions */
      if ( IsEdgeConcave(wInner, plane, wOuter->p[iO], wInner->p[iI], wInner->p[nextI]) )
        continue;
      if ( IsEdgeConcave(wInner, plane, wInner->p[prevI], wInner->p[iI], wOuter->p[iO]) )
        continue;
      if ( IsEdgeConcave(wOuter, plane, wOuter->p[prevO], wOuter->p[iO], wInner->p[iI]) )
        continue;
      if ( IsEdgeConcave(wOuter, plane, wInner->p[iI], wOuter->p[iO], wOuter->p[nextO]) )
        continue;

      /* check for crossing edges in any hole winding */
      if ( AnyWindingHasCrossingEdge(holeWindings, holeCount, wInner->p[iI], wOuter->p[iO], axisU, axisV) )
        continue;

      /* all checks passed — new best bridge */
      *bestDistSq = distSq;
      *outInnerIdx = iI;
      *outOuterIdx = iO;
      found = 1;
    }
  }
  return found;
}


/*
================
InsertHole

Recursively splits a winding at self-touching diagonals and
inserts the resulting hole windings into a sorted array by area
================
*/
static int InsertHole(WindingAuxPair_t *verts, float area, float *plane, intptr_t *holes, float *holeArea, int holeCount, int auxElemSize, int a8)
{
  int startDiag0, endDiag0, startDiag1, endDiag1;
  int i, insertIdx;

#line 436
  Assert( verts );
#line 437
  Assert( verts->w );
#line 438
  AssertVar( verts->w->numpoints >= 3, verts->w->numpoints, "%i" );
#line 439
  Assert( area < 0 );
#line 440
  Assert( plane );
#line 441
  Assert( holes );
#line 442
  Assert( holeArea );
#line 443
  AssertVar( holeCount >= 0 && holeCount + 1 < MAX_HOLES, holeCount, "%i" );

  if ( FindWindingDiagonal(verts->w, &startDiag0, &endDiag0, &startDiag1, &endDiag1) )
  {
    WindingAuxPair_t pairs[2];
    float subAreas[2];

    if ( startDiag0 == startDiag1 )
    {
      FreeVerts(verts);
      return holeCount;
    }

    AllocWindingForArc(auxElemSize, &pairs[0], verts, endDiag0, startDiag0);
    AllocWindingForArc(auxElemSize, &pairs[1], verts, startDiag1, endDiag1);
    FreeVerts(verts);

    for ( i = 0; i < 2; i++ )
    {
      subAreas[i] = (float)WindingAreaWithKnownNormal(pairs[i].w, plane);
      if ( subAreas[i] >= 0.0f )
        FreeVerts(&pairs[i]);
      else
        holeCount = InsertHole(&pairs[i], subAreas[i], plane, holes, holeArea, holeCount, auxElemSize, a8);
    }
    return holeCount;
  }

  /* no diagonal — insert this hole sorted by area (descending by magnitude) */
  {
    WindingAuxPair_t *holePairs = (WindingAuxPair_t *)holes;
    for ( insertIdx = holeCount; insertIdx > 0 && holeArea[insertIdx - 1] < -area; insertIdx-- )
    {
      holePairs[insertIdx] = holePairs[insertIdx - 1];
      holeArea[insertIdx] = holeArea[insertIdx - 1];
    }
    holePairs[insertIdx] = *verts;
    holeArea[insertIdx] = -area;
  }
  return holeCount + 1;
}


/*
================
FindHoles

Finds holes in a winding by splitting at self-touching
diagonals and collecting the resulting sub-windings
================
*/
static int FindHoles(WindingAuxPair_t *verts, float *plane, intptr_t *holes, float *holeArea, int auxElemSize, int extraParam)
{
  WindingAuxPair_t pairs[2];
  float subArea[2];
  int start0, start1, end0, end1;
  int outerIndex, innerIndex, holeCount;

  holeCount = 0;
  while ( FindWindingDiagonal(verts->w, &start0, &start1, &end0, &end1) )
  {
    if ( start0 == end0 )
      return -1;

    /* when both diagonal endpoints coincide, swap the sub-winding bounds */
    if ( start1 == end0 )
    {
#line 520
      Assert( start0 == end1 );
      end0 = start0;
      end1 = start1;
#line 523
      Assert( start1 != start0 );
    }
    else
    {
#line 527
      Assert( start0 != end1 );
    }

    /* split into two sub-windings along the diagonal */
    AllocWindingForArc(auxElemSize, &pairs[0], verts, start1, start0);
    AllocWindingForArc(auxElemSize, &pairs[1], verts, end0, end1);

    subArea[0] = (float)WindingAreaWithKnownNormal(pairs[0].w, plane);
    subArea[1] = (float)WindingAreaWithKnownNormal(pairs[1].w, plane);

    if ( (subArea[0] >= 0.0f && subArea[1] >= 0.0f) || start0 == end0 )
    {
      /* both positive or degenerate — keep the larger, discard the other */
      outerIndex = subArea[1] > subArea[0];
      innerIndex = 1 - outerIndex;
      FreeVerts(&pairs[innerIndex]);
    }
    else
    {
      /* one is a hole (negative area), one is outer (positive) */
#line 560
      AssertFatalMsg( subArea[0] >= 0 || subArea[1] >= 0, va("%g, %g", subArea[0], subArea[1]) );

      if ( subArea[0] < 0.0f )
      {
        innerIndex = 0;
        outerIndex = 1;
      }
      else
      {
        innerIndex = 1;
        outerIndex = 0;
      }

#line 571
      AssertFatalMsg( subArea[outerIndex] > -subArea[innerIndex], va("%g > %g", subArea[outerIndex], -subArea[innerIndex]) );

      holeCount = InsertHole(&pairs[innerIndex], subArea[innerIndex], plane, holes, holeArea, holeCount, auxElemSize, extraParam);
    }

    /* replace source winding with the outer sub-winding */
    FreeVerts(verts);
    verts->w = pairs[outerIndex].w;
    verts->auxData = pairs[outerIndex].auxData;
  }
  return holeCount;
}


/*
================
WindingInsideBSP

Recursively tests whether a winding is contained within
the solid space of a BSP tree
================
*/
char WindingInsideBSP(int *w, float *plane, node_t *node)
{
  #define COPLANAR_DOT  0.99900001f
  #define COPLANAR_DIST 0.001f
  float *splitPlane;
  float dot;
  winding_t *backW, *frontW;
  char result;

  if ( !w )
    return 0;

  /* leaf node — free winding and return whether cell is non-opaque */
  if ( node->cellnum != CELLNUM_UNKNOWN )
  {
    FreeWinding((winding_t *)w);
    return node->cellnum != CELLNUM_OPAQUE;
  }

  splitPlane = MAP_PLANE(node->planenum)->normal;
  dot = Vec3Dot(splitPlane, plane);

  /* coplanar with split plane — recurse into back child only */
  if ( dot > COPLANAR_DOT && fabs(plane[3] - splitPlane[3]) < COPLANAR_DIST )
    return WindingInsideBSP(w, plane, node->children[0]);

  /* coplanar with flipped split plane — recurse into front child only */
  if ( dot < -COPLANAR_DOT && fabs(splitPlane[3] + plane[3]) < COPLANAR_DIST )
    return WindingInsideBSP(w, plane, node->children[1]);

  /* split the winding and check both sides */
  ClipWindingEpsilon((winding_t *)w, splitPlane, splitPlane[3], ON_EPSILON, &backW, &frontW, 0);
  result = WindingInsideBSP((int *)backW, plane, node->children[0]);
  if ( !result )
    result = WindingInsideBSP((int *)frontW, plane, node->children[1]);
  FreeWinding((winding_t *)w);
  return result;
  #undef COPLANAR_DOT
  #undef COPLANAR_DIST
}


/*
================
IsValidHole

Validates a hole by checking area threshold and
testing BSP containment
================
*/
static bool IsValidHole(tree_t *bspHead, winding_t *w, float area, float *plane)
{
  #define MIN_HOLE_AREA     0.0625f
  #define AREA_PER_VERTEX   64.000999f

#line 623
  Assert( w );
  if ( area < MIN_HOLE_AREA )
    return false;
  if ( !bspHead )
    return true;
  else if ( w->numpoints * AREA_PER_VERTEX < area )
    return true;
  else
  {
  w = ReverseWinding(w);
  return WindingInsideBSP((int *)w, plane, bspHead->headnode);
  }

  #undef MIN_HOLE_AREA
  #undef AREA_PER_VERTEX
}


/*
================
CollectHoles

Collects and validates holes from a surface winding by
finding self-touching diagonals and checking BSP containment
================
*/
void CollectHoles(TriSurf_t *ts, tree_t *bspHead, int auxElemSize)
{
  #define MAX_HOLE_BUF 3276
  WindingAuxPair_t *src = (WindingAuxPair_t *)&ts->verts.w;
  WindingAuxPair_t copyPair;
  WindingAuxPair_t holesBuf[MAX_HOLE_BUF];
  float areasBuf[MAX_HOLE_BUF];
  int totalHoles, i;

  ts->holeCount = 0;
  ts->holes = 0;

  if ( ts->verts.w->numpoints <= 8 )
    return;

  CopyVerts(src, ts->auxElemSize, &copyPair);
  totalHoles = FindHoles(&copyPair, ts->props->plane, (intptr_t *)holesBuf, areasBuf, ts->auxElemSize, auxElemSize);

  if ( totalHoles <= 0 )
  {
    FreeVerts(&copyPair);
    return;
  }

  for ( i = 0; i < totalHoles; i++ )
  {
    if ( !IsValidHole(bspHead, holesBuf[i].w, areasBuf[i], ts->props->plane) )
    {
      FreeVerts(&holesBuf[i]);
    }
    else
    {
      holesBuf[ts->holeCount] = holesBuf[i];
      ts->holeCount++;
    }
  }

  if ( ts->holeCount )
  {
    ts->holes = (WindingAuxPair_t *)operator new(sizeof(WindingAuxPair_t) * ts->holeCount);
    memcpy(ts->holes, holesBuf, sizeof(WindingAuxPair_t) * ts->holeCount);
  }

  FreeVerts(src);
  *src = copyPair;
  #undef MAX_HOLE_BUF
}


/*
================
MergeHoles

Merges all collected holes into the surface winding by
finding bridge edges and splicing the windings together
================
*/

void MergeHoles( TriSurf_t *surf, char dbg )
{
  WindingAuxPair_t verts, baseVerts;
  int originalPointCount, bridgeInner, bridgeOuter, chosenHoleIndex, holeIndex;
  float bestDistSq;

  if ( !surf->holeCount )
    return;

  /* count total points needed: outer + all holes + 2 per bridge */
  originalPointCount = surf->verts.w->numpoints;
  for ( holeIndex = 0; holeIndex < surf->holeCount; holeIndex++ )
    originalPointCount += surf->holes[holeIndex].w->numpoints + 2;

  verts.w = AllocWinding( originalPointCount );
#line 716
  AssertFatal( verts.w->numpoints == 0 );

  verts.auxData = surf->auxElemSize ? operator new( originalPointCount * surf->auxElemSize ) : 0;
  baseVerts.w = surf->verts.w;
  baseVerts.auxData = surf->verts.auxData;

  /* repeatedly find nearest hole, bridge it into the baseVerts winding */
  while ( surf->holeCount )
  {
    bridgeInner = 0;
    bridgeOuter = 0;
    bestDistSq = FLT_MAX;
    chosenHoleIndex = -1;

    for ( holeIndex = 0; holeIndex < surf->holeCount; holeIndex++ )
    {
#line 751
      Assert( originalPointCount >= surf->holes[holeIndex].w->numpoints + baseVerts.w->numpoints + 2 );
      if ( FindBestBridgeEdge(
             surf->props->plane,
             surf->holes[holeIndex].w,
             baseVerts.w,
             surf->holes,
             surf->holeCount,
             &bridgeInner,
             &bridgeOuter,
             &bestDistSq ) )
      {
        chosenHoleIndex = holeIndex;
      }
    }
#line 755
    Assert( chosenHoleIndex >= 0 );

    /* merge chosen hole into baseVerts, output into verts */
    MergeWindingsAtBridge( &surf->holes[chosenHoleIndex], &baseVerts, bridgeInner, bridgeOuter, surf->auxElemSize, &verts );

    FreeWinding( baseVerts.w );
    FreeWinding( surf->holes[chosenHoleIndex].w );
    operator delete( baseVerts.auxData );
    operator delete( surf->holes[chosenHoleIndex].auxData );

    /* swap-remove the verts hole */
    surf->holeCount--;
    surf->holes[chosenHoleIndex] = surf->holes[surf->holeCount];

    if ( surf->holeCount )
    {
      /* copy verts result as new baseVerts for next iteration */
      baseVerts.w = CopyWinding( verts.w );
      if ( surf->auxElemSize )
      {
        baseVerts.auxData = operator new( surf->auxElemSize * verts.w->numpoints );
        memcpy( baseVerts.auxData, verts.auxData, surf->auxElemSize * verts.w->numpoints );
      }
    }
  }

  operator delete( surf->holes );
  surf->verts.w = verts.w;
  surf->holes = 0;
  surf->verts.auxData = verts.auxData;
}


/*
================
RemoveDuplicateIndices

Detects degenerate A-B-A spike patterns (indices[im2] == indices[i],
distance 2 apart) and removes the spike vertex pair.
Restarts the full scan after each removal.
================
*/
int RemoveDuplicateIndices(int ptCount, int *indices, char *auxData, int auxElemSize)
{
  int im2, prev, i;

restart:
  im2 = ptCount - 2;
  prev = ptCount - 1;

  for ( i = 0; i < ptCount; i++ )
  {
    if ( indices[im2] != indices[i] )
    {
      im2 = prev;
      prev = i;
      continue;
    }

    /* degenerate spike (A-B-A) found — remove 2 vertices */
    ptCount -= 2;
    if ( ptCount < 3 )
      return 0;

    /* if prev or im2 landed exactly at new ptCount, the removed vertices
       were at the tail — just truncate and restart */
    if ( prev == ptCount || im2 == ptCount )
      goto restart;

    if ( prev == 0 )
    {
      /* wrap case: spike spans end/start — remove first 2 elements */
      memmove(indices, &indices[2], sizeof(int) * ptCount);
      if ( auxElemSize )
        AuxDataMove(auxElemSize, auxData, 0, 2, ptCount);
    }
    else
    {
      /* normal case: shift from i to im2, removing prev and i-1 */
#line 829
      Assert( ptCount + 2 - i > 0 );
#line 830
      Assert( im2 < i );
      memmove(&indices[im2], &indices[i], sizeof(int) * (ptCount - im2));
      if ( auxElemSize )
        AuxDataMove(auxElemSize, auxData, im2, 2, ptCount);
    }

    goto restart;
  }

  return ptCount;
}


IntWinding_t *AllocIntWinding(int ptCount, int auxElemSize)
{
  IntWinding_t *w;

#line 846
  AssertVar( ptCount > 0, ptCount, "%i" );
#line 847
  AssertVar( auxElemSize >= 0, auxElemSize, "%i" );
  w = (IntWinding_t *)operator new(sizeof(IntWinding_t) + sizeof(int) * ptCount);
  if ( !w )
    Error("Out of memory on %i-point integer winding", ptCount);
  memset(w, 0, sizeof(IntWinding_t) + sizeof(int) * ptCount);
  if ( auxElemSize )
  {
    w->auxData = operator new(auxElemSize * ptCount);
    if ( !w->auxData )
      Error("Out of memory on %i bytes of aux data for %i-point integer winding", auxElemSize * ptCount, ptCount);
  }
  return w;
}


void FreeIntWinding(IntWinding_t *w)
{
#line 866
  Assert( w );
  operator delete(w->auxData);
  operator delete(w);
}


IntWinding_t *CopyIntWinding(IntWinding_t *w, int auxElemSize)
{
  IntWinding_t *c;

#line 877
  Assert( w );
#line 878
  AssertVar( auxElemSize >= 0, auxElemSize, "%i" );
  c = AllocIntWinding(w->ptCount, auxElemSize);
  memcpy(c, w, sizeof(int) * w->ptCount + 8);
  if ( auxElemSize )
    memcpy(c->auxData, w->auxData, w->ptCount * auxElemSize);
  return c;
}


void IntWindingToWinding(IntWinding_t *intWinding, WindingAuxPair_t *out)
{
  int i;

#line 893
  Assert( intWinding );
  out->w = AllocWinding(intWinding->ptCount);
  out->w->numpoints = intWinding->ptCount;
  for ( i = 0; i < intWinding->ptCount; i++ )
  {
    VectorCopy((float *)mergeGlob.vertMap + 3 * intWinding->indices[i], out->w->p[i]);
  }
  out->auxData = intWinding->auxData;
  intWinding->auxData = NULL;
}


/*
================
BuildIndexList

Converts a float winding to an integer winding by mapping
vertices through the merge vertex table and removing duplicates
================
*/
static void *BuildIndexList(WindingAuxPair_t *verts, int auxElemSize)
{
  #define MAX_INDEX_LIST_POINTS 1024
  int indices[MAX_INDEX_LIST_POINTS];
  void *auxCopy = auxElemSize ? operator new(auxElemSize * verts->w->numpoints) : 0;
  int i, dstCount;
  IntWinding_t *result;

#line 933
  Assert( verts->w->numpoints <= ARRAY_COUNT( indices ) );

  /* map each float vertex to a merge-table index, skip consecutive duplicates */
  dstCount = 0;
  for ( i = 0; i < verts->w->numpoints; i++ )
  {
    int idx = GetOrAddMergeVertex(verts->w->p[i]);
    indices[dstCount] = idx;
    if ( !dstCount || idx != indices[dstCount - 1] )
    {
      if ( auxElemSize )
        AuxDataCopy(auxElemSize, (char *)verts->auxData, i, 1, (char *)auxCopy, dstCount);
      dstCount++;
    }
  }

  /* trim trailing vertices that duplicate the first */
  while ( dstCount && indices[dstCount - 1] == indices[0] )
    dstCount--;

  if ( dstCount >= 3 )
  {
    int cleanCount = RemoveDuplicateIndices(dstCount, indices, (char *)auxCopy, auxElemSize);
    if ( cleanCount >= 3 )
    {
      result = AllocIntWinding(cleanCount, auxElemSize);
      result->ptCount = cleanCount;
      memcpy(result->indices, indices, sizeof(int) * cleanCount);
      if ( auxElemSize )
        memcpy(result->auxData, auxCopy, auxElemSize * cleanCount);
    }
    else
    {
      result = 0;
    }
  }
  else
  {
    result = 0;
  }

  operator delete(auxCopy);
  return result;
  #undef MAX_INDEX_LIST_POINTS
}


/*
================
InitVertMap

Initializes the merge vertex map and builds index lists
for all surfaces in the merge group
================
*/
static void InitVertMap(int totalVerts, void **indexLists)
{
  int i, total;

#line 974
  Assert( mergeGlob.vertMap == NULL );
#line 975
  Assert( mergeGlob.vertCount == 0 );

  total = totalVerts;
  for ( i = 0; i < (int)mergeGlob.surfCount; i++ )
    total += mergeGlob.surfs[i]->verts.w->numpoints;
  mergeGlob.vertMap = (float (*)[3])operator new(sizeof(vec3_t) * total);
  mergeGlob.vertCount = 0;

  i = 0;
  while ( i < (int)mergeGlob.surfCount )
  {
    indexLists[i] = BuildIndexList((WindingAuxPair_t *)&mergeGlob.surfs[i]->verts.w, mergeGlob.surfs[i]->auxElemSize);
    FreeVerts((WindingAuxPair_t *)&mergeGlob.surfs[i]->verts.w);
    if ( indexLists[i] )
    {
      i++;
    }
    else
    {
      /* degenerate surface — remove and shift array */
      mergeGlob.surfCount--;
      FreeTriSurf(mergeGlob.surfs[i]);
      memmove(&mergeGlob.surfs[i], &mergeGlob.surfs[i + 1], sizeof(TriSurf_t *) * (mergeGlob.surfCount - i));
    }
  }
}


static int GetOrAddMergeVertex(float *v)
{
  int i;

  for ( i = 0; i < mergeGlob.vertCount; i++ )
  {
    if ( Vec3CompareEpsilon(v, mergeGlob.vertMap[i], 0.1f) )
      return i;
  }
  VectorCopy(v, mergeGlob.vertMap[i]);
  mergeGlob.vertCount++;
  return i;
}


void FreeMergeVertMap()
{
#line 1004
  Assert( mergeGlob.vertMap );
  operator delete(mergeGlob.vertMap);
  mergeGlob.vertMap = 0;
  mergeGlob.vertCount = 0;
}


/*
================
CanRemoveVert

Tests if a vertex can be removed from the winding without
creating any crossing edges
================
*/
static char CanRemoveVert(int vertIdx, int *w, int anchorIdx, int axisU, int axisV)
{
  int next, test;

  /* intWinding: w[0]=numpoints, w[1]=auxData, w[3*k+1]=vertex k position (as float*) */
  #define IW_VERT(i) ((float *)&w[3 * (i) + 1])

  next = (vertIdx + 1) % *w;
  test = (vertIdx + 2) % *w;

  /* walk edges from the removed vertex forward, check none cross the anchor edge */
  while ( test != anchorIdx )
  {
    if ( WindingEdgesIntersect(IW_VERT(anchorIdx), IW_VERT(vertIdx), IW_VERT(next), IW_VERT(test), axisU, axisV) )
      return 0;
    next = test;
    test = (test + 1) % *w;
  }
  return 1;

  #undef IW_VERT
}


/*
================
CollapseCollinearVerts

Removes collinear vertices from a winding by checking if
adjacent vertices are coplanar and can be safely removed
================
*/
static void CollapseCollinearVerts(WindingAuxPair_t *verts, int auxElemSize, int axisU, int axisV, float epsilon)
{
  winding_t *w;
  char *auxData;
  int i;

#line 1037
  Assert( verts );
  Assert( verts->w );

  w = verts->w;
  auxData = (char *)verts->auxData;
  i = 0;

  while ( i < w->numpoints )
  {
    int next = (i + 1) % w->numpoints;
    int test = (i + 2) % w->numpoints;

    if ( (ColinearEdge(w->p[i], w->p[next], w->p[test], epsilon)
          || Vec3CompareEpsilon(w->p[next], w->p[test], epsilon))
      && CanRemoveVert(test, (int *)w, i, axisU, axisV) )
    {
      /* remove the middle vertex (next) by shifting tail left */
      w->numpoints--;
      if ( test )
      {
        memmove(w->p[next], w->p[test], sizeof(vec3_t) * (w->numpoints - next));
        if ( auxElemSize )
          AuxDataMove(auxElemSize, auxData, next, 1, w->numpoints);
      }
    }
    else
    {
      i++;
    }
  }
}


/*
================
AddWindingWithoutOverlap_r

Recursively clips a winding against existing surfaces and adds
the non-overlapping remainder as new surfaces.
================
*/
signed int AddWindingWithoutOverlap_r(int startIdx, int surfCount, int prevSurfCount, WindingAuxPair_t *windingPair, int windingBase, TriSurfProps_t *props)
{
  TriSurf_t *surfTs;
  winding_t *ow;
  int surfIdx, e;
  float *surfNormal;
  WindingAuxPair_t curWinding, backPiece, frontPiece;
  vec3_t clipNormal, edgeDir;

  curWinding = *windingPair;

  for ( surfIdx = startIdx; surfIdx < prevSurfCount; surfIdx++ )
  {
    surfTs = mergeGlob.surfs[surfIdx];
    ow = surfTs->verts.w;
    surfNormal = surfTs->props->plane;
    if ( CoplanarWindingsDisjoint(ow, curWinding.w, surfNormal, ON_EPSILON) || ow->numpoints <= 0 )
      continue;

    /* clip curWinding against each edge of the overlapping winding */
    for ( e = 0; e < ow->numpoints; e++ )
    {
      float *nextVert = ow->p[(e + 1) % ow->numpoints];

      VectorSubtract(nextVert, ow->p[e], edgeDir);
      Vec3Cross(surfNormal, edgeDir, clipNormal);
      Vec3Normalize(clipNormal);
      ClipTriWinding(&curWinding, windingBase, clipNormal, clipNormal[0] * ow->p[e][0] + clipNormal[2] * ow->p[e][2] + clipNormal[1] * ow->p[e][1], ON_EPSILON, &frontPiece, &backPiece);

      if ( backPiece.w )
      {
        if ( frontPiece.w )
          surfCount = AddWindingWithoutOverlap_r(startIdx + 1, surfCount, prevSurfCount, &frontPiece, windingBase, props);
        FreeVerts(&curWinding);
        curWinding = backPiece;
        if ( e + 1 == ow->numpoints )
        {
          FreeVerts(&curWinding);
          return surfCount;
        }
      }
      else if ( frontPiece.w )
      {
        FreeVerts(&curWinding);
        curWinding = frontPiece;
        break;
      }
      else
      {
        Error("code bug: AddWindingWithoutOverlap_r: winding disappeared\n");
      }
    }
  }
  #define MAX_WINDINGS_PER_CONCAVE_GROUP 0x8000
  if ( surfCount == MAX_WINDINGS_PER_CONCAVE_GROUP )
    Error("MAX_WINDINGS_PER_CONCAVE_GROUP (%i) exceeded\n", MAX_WINDINGS_PER_CONCAVE_GROUP);
#line 1258
  AssertMsg( surfCount >= prevSurfCount, va("%i < %i", surfCount, prevSurfCount) );
#line 1259
  AssertMsg( surfCount <= mergeGlob.surfCount, va("%i > %i", surfCount, mergeGlob.surfCount) );
  if ( surfCount != prevSurfCount )
  {
    mergeGlob.surfs[mergeGlob.surfCount] = mergeGlob.surfs[surfCount];
    mergeGlob.surfs[surfCount] = AllocTriSurf(curWinding.w, curWinding.auxData, windingBase, props);
    mergeGlob.surfCount++;
  }
  surfTs = mergeGlob.surfs[surfCount];
  surfTs->verts.w = curWinding.w;
  surfTs->verts.auxData = curWinding.auxData;
#line 1268
  AssertFatal( mergeGlob.surfs[surfCount]->props == props );

  return surfCount + 1;
}


/*
================
CompareSurfaces

qsort callback comparing surfaces by projection axis position.
================
*/
int CompareSurfaces(const void *surfA, const void *surfB)
{
  TriSurf_t *tsA = *(TriSurf_t **)surfA;
  TriSurf_t *tsB = *(TriSurf_t **)surfB;

  PickProjectionAxes(tsA->props->plane, (int *)&surfA, (int *)&surfB);

  if ( tsA->mins[(int)surfA] < tsB->mins[(int)surfA] )
    return -1;
  if ( tsA->mins[(int)surfA] > tsB->mins[(int)surfA] )
    return 1;
  if ( tsA->mins[(int)surfB] < tsB->mins[(int)surfB] )
    return -1;
  if ( tsA->mins[(int)surfB] > tsB->mins[(int)surfB] )
    return 1;
  return 0;
}


static void RemoveOverlappingWindings( int mode )
{
  int start, i, next;

  if ( !mode )
    return;

  start = (mode == 2);
  for ( i = start; i < (int)mergeGlob.surfCount; i = next )
  {
    next = AddWindingWithoutOverlap_r( start, i, i, (WindingAuxPair_t *)&mergeGlob.surfs[i]->verts.w, mergeGlob.surfs[i]->auxElemSize, mergeGlob.surfs[i]->props );
    if ( i == next )
    {
      mergeGlob.surfs[i]->verts.w = 0;
      mergeGlob.surfs[i]->verts.auxData = 0;
      FreeTriSurf( mergeGlob.surfs[i] );
      --mergeGlob.surfCount;
      mergeGlob.surfs[i] = mergeGlob.surfs[mergeGlob.surfCount];
    }
  }
}


int FindSharedEdge(IntWinding_t *windingA, IntWinding_t *windingB, int *outStartA, int *outStartB)
{
  int maxLen, a, b, len, wrapA, wrapB;

  maxLen = I_min(windingA->ptCount, windingB->ptCount);
  for ( a = 0; a < windingA->ptCount; a++ )
  {
    for ( b = 0; b < windingB->ptCount; b++ )
    {
      if ( windingA->indices[a] != windingB->indices[b] )
        continue;

      len = 1;
      if ( a == 0 )
      {
        do
        {
          wrapA = (a + windingA->ptCount - len) % windingA->ptCount;
          wrapB = (b + len) % windingB->ptCount;
          if ( windingA->indices[wrapA] != windingB->indices[wrapB] )
            break;
          len++;
        } while ( len < maxLen );
        if ( len > 1 )
        {
          a = wrapA;
          b = wrapB;
          if ( len < maxLen )
          {
            a++;
            if ( b == 0 )
              b = windingB->ptCount;
            b--;
          }
        }
      }

      while ( len < maxLen && windingA->indices[(a + len) % windingA->ptCount] == windingB->indices[(b + windingB->ptCount - len) % windingB->ptCount] )
        len++;

      if ( len != 1 )
      {
        *outStartA = a;
        *outStartB = b;
        return len;
      }
    }
  }
  return 0;
}


/*
================
ValidateHoles

Validates holes by collapsing collinear vertices and
removing holes that become degenerate or have wrong winding
================
*/
char ValidateHoles(TriSurf_t *ts, float epsilon)
{
  int axisU, axisV;
  int i;

  PickProjectionAxes(ts->props->plane, &axisU, &axisV);
  CollapseCollinearVerts(&ts->verts, ts->auxElemSize, axisU, axisV, epsilon);
  if ( ts->verts.w->numpoints < 3 )
    return 0;

  i = 0;
  while ( i < ts->holeCount )
  {
    CollapseCollinearVerts(&ts->holes[i], ts->auxElemSize, axisU, axisV, epsilon);

    /* keep valid holes (>= 3 points, negative signed area) */
    if ( ts->holes[i].w->numpoints >= 3 && (float)WindingAreaWithKnownNormal(ts->holes[i].w, ts->props->plane) < 0.0f )
    {
      i++;
      continue;
    }

    /* invalid hole — free and swap-remove from array */
    FreeWinding(ts->holes[i].w);
    operator delete(ts->holes[i].auxData);
    ts->holeCount--;
    if ( !ts->holeCount )
    {
      operator delete(ts->holes);
      ts->holes = 0;
      return 1;
    }
    ts->holes[i] = ts->holes[ts->holeCount];
  }
  return 1;
}


/*
================
RemoveSharedBoundaryPoints

Removes shared boundary points from a merged winding after
splicing, handling wrap-around and collinear vertex collapse
================
*/
void RemoveSharedBoundaryPoints(IntWinding_t *w0, int auxElemSize, int startIdx, int dupCount)
{
  int remEnd, next, prev;
  char endsMismatch = 0;

  /* if boundary endpoints don't match, shrink the removal range inward */
  if ( w0->indices[startIdx] != w0->indices[(startIdx + dupCount) % w0->ptCount] )
  {
    startIdx++;
    endsMismatch = 1;
    if ( startIdx == w0->ptCount )
      startIdx = 0;
    dupCount -= 2;
  }

#line 1433
  AssertMsg( w0->ptCount - dupCount >= 3 || w0->ptCount == dupCount,
    va("%i, %i", w0->ptCount, dupCount) );

  if ( w0->ptCount == dupCount )
    return;

  /* remove 'dupCount' indices starting at 'startIdx', handling wrap-around */
  remEnd = startIdx + dupCount;
  if ( remEnd != w0->ptCount )
  {
    if ( remEnd > w0->ptCount )
    {
      remEnd -= w0->ptCount;
      startIdx = 0;
    }
    memmove(&w0->indices[startIdx], &w0->indices[remEnd], sizeof(int) * (w0->ptCount - remEnd));
    if ( auxElemSize )
      AuxDataMove(auxElemSize, (char *)w0->auxData, startIdx, remEnd - startIdx, startIdx + w0->ptCount - remEnd);
  }
  w0->ptCount -= dupCount;

  /* if endpoints matched, iteratively collapse newly-adjacent duplicates */
  if ( !endsMismatch )
  {
    prev = (w0->ptCount + startIdx - 1) % w0->ptCount;
    next = (startIdx + 1) % w0->ptCount;

    while ( w0->indices[prev] == w0->indices[next] )
    {
      w0->ptCount -= 2;

      if ( !next )
      {
        startIdx = 0;
      }
      else if ( startIdx == w0->ptCount )
      {
        startIdx = prev;
      }
      else
      {
        memmove(&w0->indices[startIdx], &w0->indices[startIdx + 2], sizeof(int) * (w0->ptCount - startIdx));
        if ( auxElemSize )
          AuxDataMove(auxElemSize, (char *)w0->auxData, startIdx, 2, w0->ptCount);
        startIdx = (startIdx < prev) ? prev - 2 : prev;
      }

#line 1489
      Assert( w0->ptCount >= 3 );
      prev = (w0->ptCount + startIdx - 1) % w0->ptCount;
      next = (startIdx + 1) % w0->ptCount;
    }
  }
}


/*
================
SpliceWindingsAtSharedEdge

Splices two windings at a shared edge into a combined winding
================
*/
IntWinding_t *SpliceWindingsAtSharedEdge(IntWinding_t *w0, IntWinding_t *w1, int auxElemSize, int unused4, int unused5, int startA, int startB, int dupCount)
{
  IntWinding_t *w = AllocIntWinding(w0->ptCount + w1->ptCount - 2 * dupCount + 2, auxElemSize);
  int i;

  w->ptCount = 0;
#line 1507
  AssertFatal( dupCount > 1 );
#line 1508
  AssertFatal( w0->ptCount > 1 );

  for ( i = dupCount - 1; i < w0->ptCount; i++ )
  {
    int idx = (i + startA) % w0->ptCount;
    w->indices[w->ptCount] = w0->indices[idx];
    if ( auxElemSize )
      AuxDataCopy(auxElemSize, (char *)w0->auxData, idx, 1, (char *)w->auxData, w->ptCount);
    w->ptCount++;
  }

#line 1518
  AssertFatal( w->ptCount );

  for ( i = 0; i <= w1->ptCount - dupCount; i++ )
  {
    if ( w1->indices[(i + startB) % w1->ptCount] != w->indices[w->ptCount - 1] )
      break;
  }

  for ( ; i <= w1->ptCount - dupCount; i++ )
  {
    int idx = (i + startB) % w1->ptCount;
    w->indices[w->ptCount] = w1->indices[idx];
    if ( auxElemSize )
      AuxDataCopy(auxElemSize, (char *)w1->auxData, idx, 1, (char *)w->auxData, w->ptCount);
    w->ptCount++;
  }

  while ( w->indices[w->ptCount - 1] == w->indices[0] )
    w->ptCount--;

  return w;
}


/*
================
MergeGroupSurfaces

Orchestrates merge: sort, tjunc fix, vertex map, merge callback
================
*/
size_t MergeGroupSurfaces(
        int mode,
        TriSurf_t *baseSurf,
        MergeCallback_t mergeCallback,
        int mergeFlags)
{
  IntWinding_t *indexLists[MAX_CONCAVE_INDEX_LISTS];
  IntWinding_t *baseIndexList;
  int i, baseVertCount;

#line 1547
  AssertVar( mergeGlob.surfCount >= 1, mergeGlob.surfCount, "%i" );
  RemoveOverlappingWindings(mode);
  if ( mergeGlob.surfCount == 1 && !baseSurf )
    return 1;

  /* sort surfaces by projection axis position (skip first if second pass) */
  if ( mode == 2 )
    qsort(&mergeGlob.surfs[1], mergeGlob.surfCount - 1, sizeof(TriSurf_t *), CompareSurfaces);
  else
    qsort(mergeGlob.surfs, mergeGlob.surfCount, sizeof(TriSurf_t *), CompareSurfaces);

  TjuncFixFaces((intptr_t *)mergeGlob.surfs, (int)mergeGlob.surfCount, baseSurf);
  baseVertCount = baseSurf ? baseSurf->verts.w->numpoints : 0;
  InitVertMap(baseVertCount, (void **)indexLists);

  if ( baseSurf )
    baseIndexList = (IntWinding_t *)BuildIndexList((WindingAuxPair_t *)&baseSurf->verts.w, baseSurf->auxElemSize);
  else
    baseIndexList = 0;

  if ( !baseSurf || baseIndexList )
    mergeGlob.surfCount = mergeCallback(mergeGlob.surfs, indexLists, mergeGlob.surfCount, mergeGlob.surfs[0]->auxElemSize, baseSurf, baseIndexList, mergeFlags);

  /* convert intWindings back to float windings */
  for ( i = 0; i < (int)mergeGlob.surfCount; i++ )
  {
    IntWindingToWinding(indexLists[i], (WindingAuxPair_t *)&mergeGlob.surfs[i]->verts.w);
    FreeIntWinding(indexLists[i]);
  }

  if ( baseSurf && baseIndexList )
  {
    IntWindingToWinding(baseIndexList, (WindingAuxPair_t *)&baseSurf->verts.w);
    FreeIntWinding(baseIndexList);
  }

  FreeMergeVertMap();
  return mergeGlob.surfCount;
}


void MergeReturnSurfaces(TriSurf_t **visGroupList)
{
  int i;

#line 1609
  Assert( visGroupList );
  for ( i = 0; i < (int)mergeGlob.surfCount; i++ )
  {
    TriSurf_t *head = *visGroupList;
    TriSurf_t *surf = mergeGlob.surfs[i];
    surf->visGroupNext = head;
    if ( head )
      head->visGroupPrev = surf;
    *visGroupList = surf;
  }
  Merge_ClearSurfs();
}


/* empties the merge list; original name unknown */
void Merge_ClearSurfs(void)
{
  mergeGlob.surfCount = 0;
}


/* no caller in retail, original name unknown */
int Merge_HasSurfs(void)
{
  return (int)mergeGlob.surfCount > 0;
}


void MergeConcave_PushSurf( TriSurf_t *surf, TriSurf_t **listHead )
{
#line 1638
  Assert( surf );
  if ( mergeGlob.surfCount == mergeGlob.surfCapacity )
    Error("more than %i windings\n", mergeGlob.surfCapacity);

  UnlinkAndFreeSurf(surf, listHead);
  mergeGlob.surfs[mergeGlob.surfCount] = mergeGlob.surfs[0];
  mergeGlob.surfs[0] = surf;
  mergeGlob.surfCount++;
}


void MergeConcave_AddSurf( TriSurf_t *surf, TriSurf_t **listHead )
{
#line 1652
  Assert( surf );
  if ( mergeGlob.surfCount == mergeGlob.surfCapacity )
    Error("more than %i windings\n", mergeGlob.surfCapacity);

  UnlinkAndFreeSurf(surf, listHead);
  mergeGlob.surfs[mergeGlob.surfCount] = surf;
  mergeGlob.surfCount++;
}


/* no caller in retail, original name unknown */
int Merge_SurfCount(void)
{
  return mergeGlob.surfCount;
}


void MergeConcave_TruncateTo( int mark )
{
#line 1671
  AssertMsg( mark <= mergeGlob.surfCount, va("%i %i", mark, mergeGlob.surfCount) );
  while ( mergeGlob.surfCount > mark )
  {
    mergeGlob.surfCount--;
    FreeTriSurf(mergeGlob.surfs[mergeGlob.surfCount]);
  }
}


/*
================
MergeCheckGroupCallback

Grid tree callback that adds a groupable surface to the merge group.
================
*/
void MergeCheckGroupCallback(TriSurf_t *ts)
{
#line 1682
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_MERGE_CHECK_COUNT );
  if ( ts->transient.mergeCheckCount != mergeGlob.checkCount )
  {
    ts->transient.mergeCheckCount = mergeGlob.checkCount;
    if ( mergeGlob.GroupableCallback(mergeGlob.surfs[0], ts) )
      MergeConcave_AddSurf(ts, mergeGlob.visGroupListHead);
  }
}


/*
================
MergeConcave_FindMergeGroup

Finds a merge group by flood-filling groupable neighbors
starting from the seed surface.
================
*/
static void MergeConcave_FindMergeGroup(TriSurf_t *seedSurf)
{
  int i;

#line 1697
  Assert( mergeGlob.GroupableCallback );
#line 1698
  Assert( mergeGlob.surfs );
  ++mergeGlob.checkCount;
  *mergeGlob.surfs = seedSurf;
  mergeGlob.surfCount = 1;
  UnlinkAndFreeSurf(seedSurf, mergeGlob.visGroupListHead);
  for ( i = 0; i < mergeGlob.surfCount; i++ )
  {
    mergeGlob.checkSurf = mergeGlob.surfs[i];
#line 1708
    AssertFatal( mergeGlob.checkSurf );
    GridTree_ForEach(mergeGlob.checkSurf->mins, mergeGlob.checkSurf->maxs, MergeCheckGroupCallback);
  }
}


/*
================
MergeMarkGroupCallback

Grid tree callback that copies a groupable surface into the merge group.
================
*/
void MergeMarkGroupCallback( TriSurf_t *ts )
{
#line 1716
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_MERGE_CHECK_COUNT );

  /* skip already-visited surfaces (origWinding used as traversal stamp) */
  if ( ts->transient.mergeCheckCount == mergeGlob.checkCount )
    return;
  ts->transient.mergeCheckCount = mergeGlob.checkCount;

  if ( !mergeGlob.GroupableCallback( mergeGlob.checkSurf, ts ) )
    return;

  if ( mergeGlob.surfCount == mergeGlob.surfCapacity )
    Error( "more than %i windings\n", mergeGlob.surfCapacity );

  mergeGlob.surfs[mergeGlob.surfCount] = CopyTriSurf( ts );
  mergeGlob.surfCount++;
}


/*
================
MergeConcave_PropagateGroup

Propagates a merge group via grid tree flood-fill with copy.
================
*/
size_t MergeConcave_PropagateGroup(TriSurf_t *seedSurf)
{
  int i;
  size_t result;

#line 1733
  Assert( mergeGlob.GroupableCallback );
#line 1734
  Assert( mergeGlob.surfs );
  ++mergeGlob.checkCount;
  mergeGlob.surfCount = 0;
  for ( i = -1; ; seedSurf = mergeGlob.surfs[i] )
  {
    mergeGlob.checkSurf = seedSurf;
#line 1743
    AssertFatal( mergeGlob.checkSurf );
    GridTree_ForEach(mergeGlob.checkSurf->mins, mergeGlob.checkSurf->maxs, MergeMarkGroupCallback);
    result = mergeGlob.surfCount;
    if ( ++i == mergeGlob.surfCount )
      break;
  }
  return result;
}


/*
================
MergeVisGroupList

Merges surfaces in vis group via grid tree flood-fill
================
*/
void MergeVisGroupList(
        TriSurf_t **visGroupList,
        float *worldMins,
        float *worldMaxs,
        tree_t *bspHead,
        MergeCallback_t mergeCallback)
{
  TriSurf_t *outputHead;
  int i;

#line 1788
  Assert( visGroupList );
  if ( !*visGroupList )
    return;

  MergeConcave_BuildGridTree(*visGroupList, worldMins, worldMaxs);
  mergeGlob.visGroupListHead = visGroupList;
  outputHead = NULL;

  for ( TriSurf_t *seed = *visGroupList; seed; seed = *mergeGlob.visGroupListHead )
  {
    MergeConcave_FindMergeGroup(seed);
    MergeGroupSurfaces((int)mergeGlob.callbackFn, 0, mergeCallback, 0);

    for ( i = 0; i < (int)mergeGlob.surfCount; i++ )
    {
      TriSurf_t *surf = mergeGlob.surfs[i];
      CollectHoles(surf, bspHead, 0);
      if ( !ValidateHoles(surf, HOLE_VALIDATE_EPSILON) )
      {
        FreeTriSurf(surf);
      }
      else
      {
        surf->visGroupNext = outputHead;
        surf->visGroupPrev = 0;
        if ( outputHead )
          outputHead->visGroupPrev = surf;
        outputHead = surf;
#line 1829
        AssertFatalVar( surf->holeCount >= 0 && surf->holeCount <= MAX_HOLES, surf->holeCount, "%i" );
#line 1830
        AssertFatalVar( (surf->holeCount == 0) == (surf->holes == 0), surf->holeCount, "%i" );
      }
    }
  }

  *visGroupList = outputHead;
  mergeGlob.visGroupListHead = NULL;
}


/*
================
MergeConcave_BuildGridTree

Builds a grid tree from a surface linked list.
================
*/
char MergeConcave_BuildGridTree(TriSurf_t *surfList, float *worldMins, float *worldMaxs)
{
  TriSurf_t *ts;
  float *mins, *maxs;
  int ax;

  SetGridDivisionPoints(worldMins, worldMaxs);
  for ( ts = surfList; ts; ts = ts->visGroupNext )
  {
    maxs = ts->maxs;
    mins = ts->mins;
    WindingBounds(ts->verts.w, mins, maxs);
    (VectorSubtract)(mins, mergeExpand, mins);
    (VectorAdd)(maxs, mergeExpand, maxs);
    GridTree_Insert(ts);
  }
  TJunc_SetSnapTolerance(TJUNC_SNAP_TOLERANCE);
  return TJunc_SetCreateNonAxial(0);
}


/*
================
MergeSurfaces_Init

Initializes the merge system with callbacks and surface array.
================
*/
void MergeSurfaces_Init(int maxSurfs, int (*groupableCallback)(TriSurf_t *, TriSurf_t *), MergeCallback_t mergeCallback)
{
  void *result;

#line 1880
  Assert( mergeGlob.GroupableCallback == NULL );
#line 1881
  Assert( mergeGlob.surfs == NULL );
  mergeGlob.GroupableCallback = (char (*)(TriSurf_t *, TriSurf_t *))groupableCallback;
  mergeGlob.callbackFn = mergeCallback;
  mergeGlob.surfCapacity = maxSurfs;
  result = operator new(sizeof(TriSurf_t *) * maxSurfs);
  mergeGlob.surfs = (TriSurf_t **)result;
  if ( !result )
    Error("Couldn't allocate memory for merging up to %i windings\n", maxSurfs);
}


/*
================
MergeSurfaces_Shutdown

Frees the merge surface array and clears callbacks.
================
*/
void MergeSurfaces_Shutdown(void)
{
#line 1896
  Assert( mergeGlob.surfs != NULL );
  operator delete(mergeGlob.surfs);
  mergeGlob.surfs = NULL;
  mergeGlob.GroupableCallback = NULL;
}


/*
================
PlugNotchesInList

Plugs notch surfaces by merging with neighbors
================
*/
void PlugNotchesInList(
        TriSurf_t **surfList,
        float *worldMins,
        float *worldMaxs,
        char (*isNotchCallback)(TriSurf_t *),
        MergeCallback_t mergeCallback)
{
  TriSurf_t *cur, *next;
  int i;

  MergeConcave_BuildGridTree(*surfList, worldMins, worldMaxs);

  for ( cur = *surfList; cur; cur = next )
  {
    next = cur->visGroupNext;
    if ( isNotchCallback(cur) )
      continue;

    MergeConcave_PropagateGroup(cur);
    if ( !mergeGlob.surfCount )
      continue;

    { int prevPts = cur->verts.w->numpoints;
    MergeGroupSurfaces((int)mergeGlob.callbackFn, cur, mergeCallback, 0);
    if ( cur->verts.w->numpoints != prevPts && !ValidateHoles(cur, HOLE_VALIDATE_EPSILON) )
    {
      UnlinkAndFreeSurf(cur, surfList);
      FreeTriSurf(cur);
    } }

    for ( i = 0; i < (int)mergeGlob.surfCount; i++ )
      FreeTriSurf(mergeGlob.surfs[i]);
  }
}

} // extern "C"
