/*
tris.c — Triangle surface system

Reconstructed from cod2map.exe by Rose.

Pipeline: FindTriangleWindings -> CoalesceWindings -> MergeConcaveWindings
-> FixTJunctions -> FindIndexMapping -> Triangulate -> SmoothNormals -> Emit

The tris system converts BSP face windings into triangle meshes for the
d3dbsp output. Surfaces are coalesced by material, merged into concave
windings where possible, T-junction fixed, then triangulated and emitted
as triSoup entries.
*/

#include "cod2map.h"
#include "tris.h"
#define LMAP_ALL_STYLES 0x1F

/* the function order of this file needs the do/while form of the assert */
#undef ASSERT_IMPL
#define ASSERT_IMPL( expr, msg, type ) \
    do { static char s_assertDisable = 0; \
    if ( !( expr ) && !s_assertDisable ) { \
        switch ( MyAssertHandler( msg, __FILE__, __LINE__, type, 1 ) ) { \
        case 0: DebugBreak(); break; \
        case 2: s_assertDisable = 1; break; \
        } \
    } } while ( 0 )

extern "C" void Tris_TriangulateWindings(void);
extern "C" void PartitionTriSoupRecursive(TriSoup_t *ts, char tryGroupSplit);


extern "C" {

static void EmitTriSoupRecord(TriSoup_t *soup);
static void EmitTriangleRecord( winding_t *origWinding, winding_t *windingVerts, TriSurfProps_t *material, int vertIdx0, int vertIdx1, int vertIdx2, int drawOrder, int triFlags, float *triPlane );

float brushSmoothAngle = 1.0f;
float curveSmoothAngle = 0.01f;
float terrainSmoothAngle = 0.01f;
void (*g_lerpAuxDataCallback)(float *from, float *to, double frac, float *result) = &NullLerpAuxDataCallback;

/* D3DXOptimizeFaces / D3DXOptimizeVertices imported directly from d3dx9_27.lib (__stdcall) */

/* 0x151be40..0x151be50; name, newVertIndex and remapArray from the retail assert text */
typedef struct
{
  int *newVertIndex;
  unsigned int *remapArray;
  int *indices;
  int *optimizedIndices;
} reorderGlob_t;

static reorderGlob_t reorderGlob;

/* 0x151be50..0x13d30e78; name, transientMode, tris, vertCount and indexMap from the retail assert text */
typedef struct
{
  double        timerStart;
  int           transientMode;
  CellBounds_t  cellBounds[MAX_CELL_BOUNDS];
  TriSurf_t    *cellSurfs[MAX_CELL_BOUNDS];
  void         *freeSurfs;
  int           surfCount;
  TriRecord_t   tris[MAX_MAP_TRIANGLES];
  DrawVert_t    verts[MAX_MAP_VERTEXES];
  size_t        triCount;
  int           vertCount;
  int           firstVertIndex;
  int          *indexMap;
} triGlob_t;

static triGlob_t triGlob;

/* 0x13d30e78..0x13d30e88; no code uses the third counter */
typedef struct
{
  int selfTjunctions;
  int unmergeableTexVerts;
  int unused;
  int degenerateTrisRemoved;
} trisStats_t;

static trisStats_t trisStats;


static int GetTrisCellCount(void);
static TriSurfProps_t *EmitTriSurfaceForDrawSurf(mapDrawSurface_t *ds, float *plane, float smoothAngle, float *texVecs, float *lmapVecs, float *colorVecs);
static void DeriveTextureVectors(float *planeNormal, float *triVerts, float *texVecs, float *texVecOut, float *lmapVecs, float *lmapVecOut, unsigned char *colorData, float *colorVecOut);
static void PickBestTriangle(float *normal, float *verts, int numVerts, float planeDist, float *outPositions, float *outTexCoords, float *outLmapCoords);
static char SurfacesCoplanar(winding_t *winding1, float *normal1, float dist1, winding_t *winding2, float *normal2, float dist2);
static int TexVecsMatchOnWindings(winding_t *w0, winding_t *w1, float *texVec1, float *texVec2, int scale);
void TrisResetMergeLists(void);
int TrisComputeWindingBounds(void);
void TrisSetupTJunctionKDTree(void);
void TrisGenerateAllVertices(void);
static int *Tris_BuildVertexMergeMap(void);
static void TrisSnapNearbyVertices( int *indexMap );
void TrisTimerStart(const char *msg);
static int MergeDuplicateVerts( BspDrawVert_t *verts, int numVerts, unsigned short *indices, int numIndices, TriRecord_t *triRecs, int flags );
static bool TriEdgesShareVerts( TriSoup_t *ts, int triIdx1, int triIdx2 );
void PartitionTriSoupRecursive(TriSoup_t *ts, char tryGroupSplit);
void Tris_EmitTriangles(tree_t *bspTree, int *indexMap);
static int TryMergeWindingPair( int startIdx, intptr_t *surfArray, IntWinding_t **windingArray, int count, int epsilon );
void EmitPatchSurface( int *Block, TriSurfProps_t *material, node_t *node );

int GetTrisTransientMode(void);
static void Tris_GridTreeInit(void);
static void Tris_GridTreeShutdown(void);


/*
================
TryMergeWindingPair

Tries merging winding pairs that share edges
================
*/
static int TryMergeWindingPair( int startIdx, intptr_t *surfArray, IntWinding_t **windingArray, int count, int epsilon )
{
  IntWinding_t *curWinding;
  IntWinding_t *otherWinding;
  IntWinding_t *splicedWinding;
  IntWinding_t **pw;
  intptr_t *ps;
  int j, sharedCount, edgeA, edgeB;

  curWinding = windingArray[startIdx];
  for ( j = startIdx + 1; j < count; j++ )
  {
    pw = &windingArray[j];
    otherWinding = *pw;
    ps = &surfArray[j];
    if ( !TrisCanCoalesceWindings((TriSurf_t *)surfArray[startIdx], (TriSurf_t *)*ps) )
      continue;
    sharedCount = FindSharedEdge(curWinding, otherWinding, &edgeA, &edgeB);
    if ( !sharedCount )
      continue;

    /* if current is fully contained, swap so we keep the larger one */
    if ( sharedCount == curWinding->ptCount )
    {
      intptr_t tmp = surfArray[startIdx];
      surfArray[startIdx] = *ps;
      *ps = tmp;
      windingArray[startIdx] = otherWinding;
      *pw = curWinding;
      curWinding = windingArray[startIdx];
      otherWinding = *pw;
      { int adjEdge = (edgeA + sharedCount - 1) % otherWinding->ptCount;
      edgeA = (curWinding->ptCount - sharedCount + edgeB + 1) % curWinding->ptCount;
      edgeB = adjEdge; }
    }

    if ( sharedCount == otherWinding->ptCount )
    {
      /* fully consumed: remove shared boundary */
      RemoveSharedBoundaryPoints(curWinding, epsilon, edgeA, sharedCount);
      FreeTriSurf((TriSurf_t *)*ps);
      FreeIntWinding(otherWinding);
      count--;
      memmove(ps, ps + 1, sizeof(intptr_t) * (count - j));
      memmove(pw, pw + 1, sizeof(IntWinding_t *) * (count - j));
      windingArray[count] = NULL;
    }
    else
    {
      /* partial overlap: splice */
      splicedWinding = SpliceWindingsAtSharedEdge(curWinding, otherWinding, epsilon, startIdx, j, edgeA, edgeB, sharedCount);
      ExpandBounds(((TriSurf_t *)*ps)->mins, ((TriSurf_t *)*ps)->maxs, ((TriSurf_t *)surfArray[startIdx])->mins, ((TriSurf_t *)surfArray[startIdx])->maxs);
      FreeTriSurf((TriSurf_t *)*ps);
      memmove(ps, ps + 1, sizeof(intptr_t) * (count - j - 1));
      FreeIntWinding(curWinding);
      FreeIntWinding(otherWinding);
      curWinding = splicedWinding;
      count--;
      windingArray[startIdx] = splicedWinding;
      memmove(pw, pw + 1, sizeof(IntWinding_t *) * (count - j));
      windingArray[count] = NULL;
    }
    j = startIdx;  /* restart scan after merge */
  }

  return count;
}


/*
================
ValidateTriSurfLmapCoords

Validates lightmap UVs are within [0,1] range
================
*/
void ValidateTriSurfLmapCoords(winding_t *winding, TriSurfProps_t *material)
{
  int i;
  float lmapCoord[2];

  if ( !winding || material->lightStyle == LMAP_ALL_STYLES )
    return;

  for ( i = 0; i < winding->numpoints; i++ )
  {
    lmapCoord[0] = Vec3Dot(&material->lmapVecs[0], winding->p[i]) + material->lmapVecs[3];
    lmapCoord[1] = Vec3Dot(&material->lmapVecs[4], winding->p[i]) + material->lmapVecs[7];
#line 177
    AssertVar( lmapCoord[0] >= -0.01f / LIGHTMAP_SIZE && lmapCoord[0] <= 1 + 0.01f / LIGHTMAP_SIZE, lmapCoord[0], "%g" );
#line 178
    AssertVar( lmapCoord[1] >= -0.01f / LIGHTMAP_SIZE && lmapCoord[1] <= 1 + 0.01f / LIGHTMAP_SIZE, lmapCoord[1], "%g" );
  }
}


/*
================
AllocTriSurf

Allocates and initializes a TriSurf_t struct.
================
*/
bool AuxDataOverlaps(int auxElemSize, const char *from, int fromIndex, char *to, int toIndex, int copyCount)
{
  const char *fromStart = AuxDataElem(auxElemSize, from, fromIndex);
  const char *fromEnd = fromStart + auxElemSize * copyCount;
  const char *toStart = AuxDataElem(auxElemSize, to, toIndex);
  const char *toEnd = toStart + auxElemSize * copyCount;

  if ( fromEnd <= toStart )
    return false;
  if ( toEnd <= fromStart )
    return false;
  return true;
}


static int GetTrisCellCount(void)
{
  if ( entity_num > 0 )
    return 1;
  return numCells + numCullGroups;
}


int GetTrisTransientMode(void)
{
  return triGlob.transientMode;
}


void SetTrisTransientMode(int mode, int preserveSurfaces)
{
  int i;
  TriSurf_t *ts;

#line 201
  Assert( mode == TRIS_TRANSIENT_NONE || triGlob.transientMode == TRIS_TRANSIENT_NONE );
  triGlob.transientMode = mode;
  if ( !preserveSurfaces )
  {
    for ( i = 0; i < GetTrisCellCount(); i++ )
    {
      for ( ts = triGlob.cellSurfs[i]; ts; ts = ts->visGroupNext )
        ts->transient.wOrig = NULL;
    }
  }
}


void FreeVerts(WindingAuxPair_t *verts)
{
#line 218
  Assert( verts );
  FreeWinding(verts->w);
  operator delete(verts->auxData);
  verts->w = NULL;
  verts->auxData = NULL;
}


void CopyVerts(WindingAuxPair_t *from, int auxElemSize, WindingAuxPair_t *dest)
{
  static char d0, d1, d2;

#line 229
  Assert( from );
#line 230
  Assert( from->w );
#line 231
  Assert( from->auxData || auxElemSize == 0 );

  dest->w = CopyWinding(from->w);
  if ( auxElemSize )
  {
    dest->auxData = operator new(auxElemSize * dest->w->numpoints);
    memcpy(dest->auxData, from->auxData, auxElemSize * dest->w->numpoints);
  }
  else
  {
    dest->auxData = NULL;
  }
}


void NullLerpAuxDataCallback(float *from, float *to, double frac, float *result)
{
#line 248
  AssertFailFatal( "NullLerpAuxDataCallback called" );
}


/*
================
ClipTriWinding

Clips a triangle winding by a plane into front and back
halves, interpolating vertices at the split point
================
*/
void ClipTriWinding( WindingAuxPair_t *in, int auxDataSize, float *normal, float dist, float epsilon, WindingAuxPair_t *front, WindingAuxPair_t *back )
{
  double dots[MAX_POINTS_ON_WINDING + 4];
  int sides[MAX_POINTS_ON_WINDING + 4];
  int counts[4];
  int i;
  int maxPts;
  bool exactAxialPlane;
  int axialPlaneAxis;
  float axialDist;
  winding_t *w;
  winding_t *f, *b;
  char *fAux, *bAux;
  float split[3];

#line 291
  Assert( in );
#line 292
  Assert( in->w );
#line 293
  Assert( normal );
#line 294
  Assert( Vec3LengthSq( normal ) > 0 );
#line 295
  Assert( front );
#line 296
  Assert( back );

  w = in->w;
  counts[0] = 0;
  counts[1] = 0;
  counts[2] = 0;

  for ( i = 0; i < w->numpoints; i++ )
  {
    double dot = (double)Vec3Dot(w->p[i], normal) - dist;
    dots[i] = dot;
    if ( dot > epsilon )
      sides[i] = SIDE_FRONT;
    else if ( dot < -epsilon )
      sides[i] = SIDE_BACK;
    else
      sides[i] = SIDE_ON;
    counts[sides[i]]++;
  }
  sides[i] = sides[0];
  dots[i] = dots[0];

  front->w = NULL;
  front->auxData = NULL;
  back->w = NULL;
  back->auxData = NULL;
  if ( !counts[SIDE_FRONT] ) { CopyVerts(in, auxDataSize, back);  return; }
  if ( !counts[SIDE_BACK] )  { CopyVerts(in, auxDataSize, front); return; }

  exactAxialPlane = true;
  axialPlaneAxis = -1;
  axialDist = 0.0f;
  for ( i = 0; i < 3; i++ )
  {
    if ( normal[i] == 1.0f )       { axialPlaneAxis = i; axialDist = dist; }
    else if ( normal[i] == -1.0f ) { axialPlaneAxis = i; axialDist = -dist; }
    else if ( normal[i] != 0.0f )  { exactAxialPlane = false; break; }
  }
#line 360
  AssertVar( !exactAxialPlane || (axialPlaneAxis >= 0 && axialPlaneAxis < 3), axialPlaneAxis, "%i" );

  maxPts = w->numpoints + 4;
  f = AllocWinding(maxPts);
  b = AllocWinding(maxPts);
  if ( auxDataSize )
  {
    fAux = new char[auxDataSize * maxPts];
    bAux = new char[auxDataSize * maxPts];
  }
  else
  {
    fAux = NULL;
    bAux = NULL;
  }

  for ( i = 0; i < w->numpoints; i++ )
  {
    float *p = w->p[i];

    if ( sides[i] == SIDE_ON )
    {
      VectorCopy(p, f->p[f->numpoints]);
      VectorCopy(p, b->p[b->numpoints]);
      if ( auxDataSize )
      {
        AuxDataCopy(auxDataSize, (char *)in->auxData, i, 1, fAux, f->numpoints);
        AuxDataCopy(auxDataSize, (char *)in->auxData, i, 1, bAux, b->numpoints);
      }
      f->numpoints++;
      b->numpoints++;
      continue;
    }

    if ( sides[i] == SIDE_FRONT )
    {
      VectorCopy(p, f->p[f->numpoints]);
      AuxDataCopy(auxDataSize, (char *)in->auxData, i, 1, fAux, f->numpoints);
      f->numpoints++;
    }
    if ( sides[i] == SIDE_BACK )
    {
      VectorCopy(p, b->p[b->numpoints]);
      AuxDataCopy(auxDataSize, (char *)in->auxData, i, 1, bAux, b->numpoints);
      b->numpoints++;
    }

    if ( sides[i + 1] == SIDE_ON || sides[i + 1] == sides[i] )
      continue;

    {
      int nextIdx = (i + 1) % w->numpoints;
      float *p2 = w->p[nextIdx];

      split[0] = (float)((p2[0] * dots[i] - p[0] * dots[i + 1]) / (dots[i] - dots[i + 1]));
      split[1] = (float)((p2[1] * dots[i] - p[1] * dots[i + 1]) / (dots[i] - dots[i + 1]));
      split[2] = (float)((p2[2] * dots[i] - p[2] * dots[i + 1]) / (dots[i] - dots[i + 1]));
      if ( exactAxialPlane )
        split[axialPlaneAxis] = axialDist;

      VectorCopy(split, f->p[f->numpoints]);
      VectorCopy(split, b->p[b->numpoints]);
      if ( auxDataSize )
      {
        char *auxBase = (char *)in->auxData;
        char *srcAux = auxBase + i * auxDataSize;
        char *nextAux = auxBase + ((i + 1) % w->numpoints) * auxDataSize;
        double frac = dots[i] / (dots[i] - dots[i + 1]);
        g_lerpAuxDataCallback((float *)srcAux, (float *)nextAux, frac, (float *)(fAux + f->numpoints * auxDataSize));
        g_lerpAuxDataCallback((float *)srcAux, (float *)nextAux, frac, (float *)(bAux + b->numpoints * auxDataSize));
      }
      f->numpoints++;
      b->numpoints++;
    }
  }

#line 433
  AssertMsg( f->numpoints <= maxPts, va("%i > %i", f->numpoints, maxPts) );
#line 434
  AssertMsg( b->numpoints <= maxPts, va("%i > %i", b->numpoints, maxPts) );
#line 435
  AssertVar( f->numpoints <= MAX_POINTS_ON_WINDING, f->numpoints, "%i" );
#line 436
  AssertVar( b->numpoints <= MAX_POINTS_ON_WINDING, b->numpoints, "%i" );

  front->w = f;  front->auxData = fAux;
  back->w = b;   back->auxData = bAux;
}


int GetTrisCount(void)
{
  return triGlob.surfCount;
}


int ForEachSurf(void (*callback)(TriSurf_t *, bool), TriSurf_t *targetSurf)
{
  TriSurf_t *ts;
  int i, cellCount;

  cellCount = GetTrisCellCount();
  for ( i = 0; i < cellCount; i++ )
  {
    for ( ts = triGlob.cellSurfs[i]; ts; ts = ts->visGroupNext )
      callback(ts, ts == targetSurf);
  }
  return i;
}


TriSurf_t *AllocTriSurf(winding_t *winding, void *auxData, int flags, TriSurfProps_t *material)
{
  TriSurf_t *ts;

  ValidateTriSurfLmapCoords(winding, material);
  ts = (TriSurf_t *)operator new(sizeof(*ts));
  memset(ts, 0, sizeof(*ts));
  ts->auxElemSize = flags;
  ts->verts.w = winding;
  ts->verts.auxData = auxData;
  ts->props = material;
  ++triGlob.surfCount;
  return ts;
}


/*
================
CopyTriSurf

Copies a triSurf including winding and aux data
================
*/
TriSurf_t *CopyTriSurf( TriSurf_t *surf )
{
  winding_t *windingCopy;
  void *auxCopy;
  TriSurf_t *ts;

  windingCopy = CopyWinding(surf->verts.w);

  /* copy aux data if present */
  if ( surf->auxElemSize )
  {
    int auxSize = surf->auxElemSize * surf->verts.w->numpoints;
    auxCopy = operator new(auxSize);
    memcpy(auxCopy, surf->verts.auxData, auxSize);
  }
  else
  {
    auxCopy = NULL;
  }

  ts = AllocTriSurf(windingCopy, auxCopy, surf->auxElemSize, surf->props);
  VectorCopy(surf->mins, ts->mins);
  VectorCopy(surf->maxs, ts->maxs);

#line 506
  AssertFatal( surf->holeCount == 0 );
  return ts;
}


/*
================
PrependTriSurf

Prepends a new triSurf to the head of a linked list
================
*/
TriSurf_t *PrependTriSurf( winding_t *winding, void *auxData, int flags, TriSurfProps_t *material, TriSurf_t **listHead )
{
  TriSurf_t *ts;

#line 515
  Assert( listHead );
  ValidateTriSurfLmapCoords(winding, material);

  ts = (TriSurf_t *)operator new(sizeof(*ts));
  memset(ts, 0, sizeof(*ts));
  ts->auxElemSize = flags;
  ts->verts.w = winding;
  ts->verts.auxData = auxData;
  ts->props = material;
  ++triGlob.surfCount;

  /* prepend to doubly-linked list */
  ts->visGroupPrev = NULL;
  ts->visGroupNext = *listHead;
  if ( ts->visGroupNext )
    ts->visGroupNext->visGroupPrev = ts;
  *listHead = ts;

  return ts;
}


void UnlinkAndFreeSurf(TriSurf_t *surf, TriSurf_t **listHead)
{
#line 530
  Assert( surf );
  if ( surf->visGroupPrev )
  {
    surf->visGroupPrev->visGroupNext = surf->visGroupNext;
  }
  else if ( listHead )
  {
    *listHead = surf->visGroupNext;
  }
  if ( surf->visGroupNext )
    surf->visGroupNext->visGroupPrev = surf->visGroupPrev;
  surf->visGroupPrev = NULL;
  surf->visGroupNext = NULL;
  GridTree_Remove(surf);
}


int FreeTriSurf(TriSurf_t *ts)
{
  int i;

  if ( ts->verts.w )
    FreeWinding(ts->verts.w);
  operator delete(ts->verts.auxData);
  if ( triGlob.transientMode == TRIS_TRANSIENT_WORIG && ts->transient.wOrig )
    FreeWinding(ts->transient.wOrig);
  if ( ts->holeCount )
  {
    for ( i = 0; i < ts->holeCount; i++ )
    {
      FreeWinding(ts->holes[i].w);
      operator delete(ts->holes[i].auxData);
    }
    operator delete(ts->holes);
  }
  operator delete(ts);
  return --triGlob.surfCount;
}


/*
================
InsertTriSurfAfter

Inserts a new triSurf after a given node in the linked list
================
*/
TriSurf_t *InsertTriSurfAfter( winding_t *winding, void *auxData, int flags, TriSurfProps_t *material, TriSurf_t *prev )
{
  TriSurf_t *ts;

#line 580
  Assert( prev );
  ValidateTriSurfLmapCoords(winding, material);

  ts = (TriSurf_t *)operator new(sizeof(*ts));
  memset(ts, 0, sizeof(*ts));
  ts->auxElemSize = flags;
  ts->verts.w = winding;
  ts->verts.auxData = auxData;
  ts->props = material;
  ++triGlob.surfCount;

  /* insert after prev in doubly-linked list */
  ts->visGroupPrev = prev;
  ts->visGroupNext = prev->visGroupNext;
  prev->visGroupNext = ts;
  if ( ts->visGroupNext )
    ts->visGroupNext->visGroupPrev = ts;

  return ts;
}


/*
================
EmitPatchSurface

Recursively clips a patch winding through the BSP tree
and emits triSurfs at leaf nodes
================
*/
void EmitPatchSurface( int *Block, TriSurfProps_t *material, node_t *node )
{
  float *plane;
  int side;

  if ( node->cellnum != CELLNUM_UNKNOWN )
  {
    if ( node->cellnum != CELLNUM_OPAQUE )
    {
      /* visible leaf — emit triSurf into this cell */
#line 604
      AssertFatalVar( node->cellnum >= 0, node->cellnum, "%i" );
      PrependTriSurf((winding_t *)Block, 0, 0, material, &triGlob.cellSurfs[node->cellnum]);
    }
    else
    {
      /* opaque leaf — discard winding */
      FreeWinding((winding_t *)Block);
    }
    return;
  }

  {
#line 614
    Assert( node->planenum != PLANENUM_LEAF );
  }
  plane = MAP_PLANE(node->planenum)->normal;
  side = WindingOnPlaneSide((winding_t *)Block, plane, plane[3]);

  if ( side == SIDE_ON )
  {
    if ( Vec3Dot(plane, material->plane) > 0.0f )
      side = SIDE_FRONT;
    else
      side = SIDE_BACK;
  }

  if ( side == SIDE_FRONT )
  {
    EmitPatchSurface(Block, material, node->children[0]);
    return;
  }
  if ( side == SIDE_BACK )
  {
    EmitPatchSurface(Block, material, node->children[1]);
    return;
  }

  {
    int *backWinding = (int *)CopyWinding((winding_t *)Block);
    float negPlane[3];
    VectorNegate(plane, negPlane);
    ChopWindingInPlace((winding_t **)&backWinding, negPlane, -plane[3], ON_EPSILON);
    ChopWindingInPlace((winding_t **)&Block, plane, plane[3], ON_EPSILON);
    EmitPatchSurface(Block, material, node->children[0]);
    EmitPatchSurface(backWinding, material, node->children[1]);
  }
}


/*
================
EmitTriangleRecord

Emits a single triangle with full vertex attributes including
texture coords, lightmap coords, normals, and RGBA color
================
*/


#define COLOR_CLAMP_ROUND(expr) \
  ((unsigned char)(((I_fround(expr) > 255 ? 255 : I_fround(expr)) < 0) \
    ? 0 \
    : (I_fround(expr) > 255 ? 255 : I_fround(expr))))

static void EmitTriangleRecord( winding_t *origWinding, winding_t *windingVerts, TriSurfProps_t *material, int vertIdx0, int vertIdx1, int vertIdx2, int drawOrder, int triFlags, float *triPlane )
{
  vec4_t texVecs[2];
  DrawVert_t *dv;
  int i;

  if ( (int)triGlob.triCount >= MAX_MAP_TRIANGLES )
    Error("MAX_MAP_TRIANGLES (%i) exceeded\n", MAX_MAP_TRIANGLES);
  if ( triGlob.vertCount + 3 > MAX_MAP_VERTEXES )
    Error("MAX_MAP_VERTEXES (%i) exceeded\n", MAX_MAP_VERTEXES);

  VectorCopy4(&material->texVecs[0], texVecs[0]);
  VectorCopy4(&material->texVecs[4], texVecs[1]);

  if ( !material->si->globalTexture )
  {
    texVecs[0][3] -= I_ffloor(texVecs[0][3]);
    texVecs[1][3] -= I_ffloor(texVecs[1][3]);
  }

  dv = &triGlob.verts[triGlob.vertCount];
  VectorCopy(origWinding->p[vertIdx0], dv[0].xyz);
  VectorCopy(origWinding->p[vertIdx1], dv[1].xyz);
  VectorCopy(origWinding->p[vertIdx2], dv[2].xyz);

  for ( i = 0; i < 3; i++ )
  {
    dv[i].uv[0] = Vec3Dot(dv[i].xyz, texVecs[0]) + texVecs[0][3];
    dv[i].uv[1] = Vec3Dot(dv[i].xyz, texVecs[1]) + texVecs[1][3];

    dv[i].lmUv[0] = Vec3Dot(dv[i].xyz, &material->lmapVecs[0]) + material->lmapVecs[3];
    dv[i].lmUv[1] = Vec3Dot(dv[i].xyz, &material->lmapVecs[4]) + material->lmapVecs[7];

    VectorCopy(triPlane, dv[i].normal);
    dv[i].smoothAngle = material->smoothAngle;

    ((unsigned char *)&dv[i].color)[0] = COLOR_CLAMP_ROUND(Vec3Dot(dv[i].xyz, &material->colorVecs[0])  + material->colorVecs[3]);
    ((unsigned char *)&dv[i].color)[1] = COLOR_CLAMP_ROUND(Vec3Dot(dv[i].xyz, &material->colorVecs[4])  + material->colorVecs[7]);
    ((unsigned char *)&dv[i].color)[2] = COLOR_CLAMP_ROUND(Vec3Dot(dv[i].xyz, &material->colorVecs[8])  + material->colorVecs[11]);
    ((unsigned char *)&dv[i].color)[3] = COLOR_CLAMP_ROUND(Vec3Dot(dv[i].xyz, &material->colorVecs[12]) + material->colorVecs[15]);

    if ( dv[i].lmUv[0] < 0.0f ) dv[i].lmUv[0] = 0.0f;
    else if ( dv[i].lmUv[0] > 1.0f ) dv[i].lmUv[0] = 1.0f;
    if ( dv[i].lmUv[1] < 0.0f ) dv[i].lmUv[1] = 0.0f;
    else if ( dv[i].lmUv[1] > 1.0f ) dv[i].lmUv[1] = 1.0f;
  }

  VectorCopy(windingVerts->p[vertIdx0], dv[0].xyz);
  VectorCopy(windingVerts->p[vertIdx1], dv[1].xyz);
  VectorCopy(windingVerts->p[vertIdx2], dv[2].xyz);

  triGlob.tris[triGlob.triCount].drawOrder = drawOrder;
  triGlob.tris[triGlob.triCount].cullGroupIndex = triFlags;
  triGlob.tris[triGlob.triCount].si = material->si;
  triGlob.tris[triGlob.triCount].lightStyle = material->lightStyle;
  triGlob.tris[triGlob.triCount].vertIdx[0] = triGlob.vertCount;
  triGlob.tris[triGlob.triCount].vertIdx[1] = triGlob.vertCount + 1;
  triGlob.tris[triGlob.triCount].vertIdx[2] = triGlob.vertCount + 2;
  VectorCopy4(texVecs[0], triGlob.tris[triGlob.triCount].texVecS);
  VectorCopy4(texVecs[1], triGlob.tris[triGlob.triCount].texVecT);
  VectorCopy4(&material->lmapVecs[0], triGlob.tris[triGlob.triCount].lmapVecS);
  VectorCopy4(&material->lmapVecs[4], triGlob.tris[triGlob.triCount].lmapVecT);
  VectorCopy4(&material->colorVecs[0], triGlob.tris[triGlob.triCount].colorVecR);
  VectorCopy4(&material->colorVecs[4], triGlob.tris[triGlob.triCount].colorVecG);
  VectorCopy4(&material->colorVecs[8], triGlob.tris[triGlob.triCount].colorVecB);
  VectorCopy4(&material->colorVecs[12], triGlob.tris[triGlob.triCount].colorVecA);

  ++triGlob.triCount;
  triGlob.vertCount += 3;
}


#undef COLOR_CLAMP_ROUND

/*
================
TriangulateSurf

Computes a triangle plane from three vertex indices and emits
the triangle through the material's coalesce chain
================
*/
void TriangulateSurf(TriSurf_t *surf, int vertIdx0, int vertIdx1, int vertIdx2, int drawOrder, int triFlags)
{
  winding_t *origWinding;
  winding_t *windingData;
  TriSurfProps_t *matProps;
  CoalesceNode_t *chainPtr;
  float triPlane[4];

#line 728
  Assert( surf );
#line 729
  Assert( surf->verts.w );
#line 730
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_WORIG );
#line 731
  Assert( surf->transient.wOrig );
  windingData = surf->verts.w;
  if ( !PlaneFromPoints(triPlane, windingData->p[vertIdx0], windingData->p[vertIdx1], windingData->p[vertIdx2]) )
    return;
  origWinding = surf->transient.wOrig;
  matProps = surf->props;
  if ( !matProps->coalesceChain )
  {
    EmitTriangleRecord(origWinding, windingData, matProps, vertIdx0, vertIdx1, vertIdx2, drawOrder, triFlags, triPlane);
  }
  else
  {
    for ( chainPtr = matProps->coalesceChain; chainPtr; chainPtr = chainPtr->next )
      EmitTriangleRecord(origWinding, windingData, (TriSurfProps_t *)chainPtr->value, vertIdx0, vertIdx1, vertIdx2, drawOrder, triFlags, triPlane);
  }
}


void FreeAllTriSurfs(void)
{
  TriSurfProps_t *cur = (TriSurfProps_t *)triGlob.freeSurfs;
  TriSurfProps_t *next;

  while ( cur )
  {
    next = cur->freeListNext;
    operator delete(cur);
    cur = next;
  }
  triGlob.freeSurfs = 0;
}


static bool TriSurfPlanesMatch(float *point, float *plane1, float *plane2, float tolerance)
{
  float diff;

  diff = Vec3Dot(plane1, point) + plane1[3]
       - (Vec3Dot(plane2, point) + plane2[3]);
  if ( diff * diff <= tolerance )
    return 1;
  return 0;
}


static bool TriSurfPlanesMatchScaled(float *point, float *plane1, float *plane2, int scale, float tolerance, char wrapAround)
{
  float scaledDiff;

  scaledDiff = fabsf(Vec3Dot(plane1, point) + plane1[3]
                  - (Vec3Dot(plane2, point) + plane2[3]))
             * (float)scale;
  if ( scaledDiff <= tolerance )
    return 1;
  if ( !wrapAround )
    return 0;
  if ( fabsf(scaledDiff - (float)scale) <= tolerance )
    return 1;
  return 0;
}


bool PlanesMatch(float *p0, float *p1)
{
  if ( Vec3Dot(p0, p1) < 0.999f )
    return 0;
  if ( fabsf(p0[3] - p1[3]) > 0.001f )
    return 0;
  return 1;
}


static int CoalesceChainLength(const CoalesceNode_t *chain)
{
  int count;

  for ( count = 0; chain; chain = chain->next )
    count++;
  return count;
}


static char CoalesceChainGroupable(CoalesceNode_t *chain1, CoalesceNode_t *chain2, winding_t *testPoints)
{
  char matched[64];
  unsigned int count1, count2;
  CoalesceNode_t *c1, *c2;
  int idx;

  count1 = CoalesceChainLength(chain1);
  count2 = CoalesceChainLength(chain2);
  if ( count1 != count2 )
    return 0;
  if ( count1 > 64 )
    return 0;
  memset(matched, 0, sizeof(matched));
  for ( c1 = chain1; c1; )
  {
    c2 = chain2;
    for ( idx = 0; ; ++idx )
    {
      if ( !c2 )
        return 0;
      if ( !matched[idx] && TriSurfPropsGroupable((TriSurfProps_t *)c1->value, (TriSurfProps_t *)c2->value, testPoints) )
        break;
      c2 = c2->next;
    }
    c1 = c1->next;
    matched[idx] = 1;
  }
  return 1;
}


/*
================
TriSurfPropsGroupable

Checks if two triSurfs have groupable properties
across all test points.
================
*/
char TriSurfPropsGroupable(TriSurfProps_t *s1, TriSurfProps_t *s2, winding_t *testPoints)
{
  int i;

  if ( s1 == s2 )
    return 1;

  if ( s1->coalesceChain && s2->coalesceChain )
    return CoalesceChainGroupable(s1->coalesceChain, s2->coalesceChain, testPoints);
  if ( s1->coalesceChain || s2->coalesceChain )
    return 0;

  if ( s1->si != s2->si )
    return 0;
  if ( s1->lightStyle != s2->lightStyle )
    return 0;
  if ( s1->surfFlagBit7 != s2->surfFlagBit7 )
    return 0;
  if ( s1->contentFlagBit8 != s2->contentFlagBit8 )
    return 0;
  if ( Vec3Dot(s1->plane, s2->plane) < 0.9f )
    return 0;

  for ( i = 0; i < testPoints->numpoints; i++ )
  {
    float d;

    d = Vec3Dot(testPoints->p[i], s2->plane) - s2->plane[3];
    if ( d * d > 0.0001f )
      return 0;
    d = Vec3Dot(testPoints->p[i], s1->plane) - s1->plane[3];
    if ( d * d > 0.0001f )
      return 0;

    if ( !TriSurfPlanesMatchScaled(testPoints->p[i], &s1->texVecs[0], &s2->texVecs[0], s2->si->autoTexScaleW, 0.5f, !s2->si->globalTexture) )
      return 0;
    if ( !TriSurfPlanesMatchScaled(testPoints->p[i], &s1->texVecs[4], &s2->texVecs[4], s2->si->autoTexScaleH, 0.5f, !s2->si->globalTexture) )
      return 0;

    if ( s2->lightStyle != 31 )
    {
      if ( !TriSurfPlanesMatch(testPoints->p[i], &s1->lmapVecs[0], &s2->lmapVecs[0], 1.0f / (1024.0f * 1024.0f)) )
        return 0;
      if ( !TriSurfPlanesMatch(testPoints->p[i], &s1->lmapVecs[4], &s2->lmapVecs[4], 1.0f / (1024.0f * 1024.0f)) )
        return 0;
    }

    if ( !TriSurfPlanesMatch(testPoints->p[i], &s1->colorVecs[0], &s2->colorVecs[0], 0.25f) )
      return 0;
    if ( !TriSurfPlanesMatch(testPoints->p[i], &s1->colorVecs[4], &s2->colorVecs[4], 0.25f) )
      return 0;
    if ( !TriSurfPlanesMatch(testPoints->p[i], &s1->colorVecs[8], &s2->colorVecs[8], 0.25f) )
      return 0;
    if ( !TriSurfPlanesMatch(testPoints->p[i], &s1->colorVecs[12], &s2->colorVecs[12], 0.25f) )
      return 0;
  }
  return 1;
}


/*
================
TriSurfGroupableCallback

Callback wrapper that extracts triSurfs from entries
and tests groupability.
================
*/
char TriSurfGroupableCallback(intptr_t entry1, intptr_t entry2)
{
  TriSurf_t *ts1 = (TriSurf_t *)entry1;
  TriSurf_t *ts2 = (TriSurf_t *)entry2;

  return TriSurfPropsGroupable(ts1->props, ts2->props, ts2->verts.w);
}


/*
================
EmitTriSurface

Allocates and initializes a triSurf struct with all
surface properties from the given vectors and plane.
================
*/
static TriSurfProps_t *EmitTriSurface( float *plane, shaderInfo_t *si, int lightStyle, unsigned int contentFlags, float smoothAngle, const float *texVecs, const float *lmapVecs, const float *colorVecs )
{
  TriSurfProps_t *props;

#line 930
  Assert( plane );
#line 931
  Assert( si );
#line 932
  Assert( texVecs );
#line 933
  Assert( lmapVecs );
#line 934
  Assert( colorVecs );
  props = (TriSurfProps_t *)operator new(sizeof(*props));
  props->si = si;
  props->subdivisions = si->subdivisions;
  props->contentFlagBit8 = (contentFlags >> 8) & 1;
  props->surfFlagBit7 = si->surfFlags_bit7 != 0;
  props->lightStyle = lightStyle;
  props->smoothAngle = smoothAngle;
  VectorCopy4(plane, props->plane);
  VectorCopy4(&texVecs[0], &props->texVecs[0]);
  VectorCopy4(&texVecs[4], &props->texVecs[4]);
  VectorCopy4(&lmapVecs[0], &props->lmapVecs[0]);
  VectorCopy4(&lmapVecs[4], &props->lmapVecs[4]);
  VectorCopy4(&colorVecs[0], &props->colorVecs[0]);
  VectorCopy4(&colorVecs[4], &props->colorVecs[4]);
  VectorCopy4(&colorVecs[8], &props->colorVecs[8]);
  VectorCopy4(&colorVecs[12], &props->colorVecs[12]);
  props->coalesceChain = NULL;
  props->freeListNext = (TriSurfProps_t *)triGlob.freeSurfs;
  triGlob.freeSurfs = props;
  if ( !si->globalTexture )
  {
    props->texVecs[3] -= I_ffloor(props->texVecs[3]);
    props->texVecs[7] -= I_ffloor(props->texVecs[7]);
  }
  return props;
}


/* copies props into a new entry of the free list; nothing calls it. Original name unknown */
TriSurfProps_t *CopyTriSurfProps(TriSurfProps_t *props)
{
  TriSurfProps_t *newProps;

#line 971
  Assert( props );
#line 972
  Assert( props->coalesceChain == NULL );
  newProps = (TriSurfProps_t *)operator new(sizeof(*newProps));
  if ( !newProps )
    Error("Out of memory: couldn't allocate %i bytes for surface properties\n", sizeof(*newProps));
  *newProps = *props;
  newProps->freeListNext = (TriSurfProps_t *)triGlob.freeSurfs;
  triGlob.freeSurfs = newProps;
  return newProps;
}


/*
================
EmitTriSurfaceForDrawSurf

Emits a triSurf from a draw surface's properties.
================
*/
static TriSurfProps_t *EmitTriSurfaceForDrawSurf(mapDrawSurface_t *ds, float *plane, float smoothAngle, float *texVecs, float *lmapVecs, float *colorVecs)
{
#line 988
  Assert( ds );

  return EmitTriSurface(plane, ds->mtlTex, ds->lightStyle, ds->contentFlags, smoothAngle, texVecs, lmapVecs, colorVecs);
}


/*
================
EmitShadowcasterTriSurface

Loads the shadowcaster material, computes the plane
from the winding, and emits a triSurf.
================
*/
TriSurfProps_t *EmitShadowcasterTriSurface(winding_t *winding)
{
  static const float zeroVecs[16] = { 0 };
  shaderInfo_t *shadowMaterial;
  float plane[4];

  shadowMaterial = LoadMaterial("shadowcaster");
  shadowMaterial->surfFlags_bit7 = 0;
  WindingPlaneAverage(winding->numpoints, winding->p[0], plane, &plane[3]);
  return EmitTriSurface(plane, shadowMaterial, LIGHTSTYLE_NONE, 0, 0.0f, zeroVecs, zeroVecs, zeroVecs);
}


/*
================
EmitTriSurface_r

Recursively clips winding against BSP tree to place
triSurf in the correct leaf.
================
*/
int EmitTriSurface_r(winding_t *winding, TriSurfProps_t *props, node_t *node)
{
  plane_t *plane;
  int side, front, back;
  vec3_t negPlane;
  winding_t *w;

  if ( node->cellnum != CELLNUM_UNKNOWN )
    return node->cellnum;

#line 1025
  Assert( node->planenum != PLANENUM_LEAF );
  plane = &mapplanes[node->planenum];
  side = WindingOnPlaneSide(winding, plane->normal, plane->dist);

  /* on the plane: choose side based on surface normal alignment */
  if ( side == SIDE_ON )
    side = Vec3Dot(props->plane, plane->normal) > 0.0f ? SIDE_FRONT : SIDE_BACK;
  if ( side == SIDE_FRONT )
    return EmitTriSurface_r(winding, props, node->children[0]);
  if ( side == SIDE_BACK )
    return EmitTriSurface_r(winding, props, node->children[1]);

#line 1042
  Assert( side == SIDE_CROSS );

  /* clip winding and recurse both halves */
  w = CopyWinding(winding);
  ChopWindingInPlace(&w, plane->normal, plane->dist, ON_EPSILON);
  front = EmitTriSurface_r(w, props, node->children[0]);
  FreeWinding(w);
  if ( front == CELLNUM_UNKNOWN )
    return CELLNUM_UNKNOWN;

  w = CopyWinding(winding);
  negPlane[0] = -plane->normal[0];
  negPlane[1] = -plane->normal[1];
  negPlane[2] = -plane->normal[2];
  ChopWindingInPlace(&w, negPlane, -plane->dist, ON_EPSILON);
  back = EmitTriSurface_r(w, props, node->children[1]);
  FreeWinding(w);

  if ( front == back || back == CELLNUM_OPAQUE )
    return front;
  if ( front == CELLNUM_OPAQUE )
    return back;
  return CELLNUM_UNKNOWN;
}


/*
================
EmitTriSurfForProps

Emits a triangle surface for the given material properties,
handling BSP visibility and cell assignment
================
*/
static void EmitTriSurfForProps(winding_t *winding, tree_t *bspTree, TriSurfProps_t *props, int cullGroupIndex)
{
  TriSurf_t ts;
  vec3_t center;
  int i, cell;

#line 1071
  Assert( props );
  Assert( props->coalesceChain == NULL );

  /* determine cell visibility */
  if ( entity_num == 0 )
  {
    if ( cullGroupIndex >= 0 )
    {
      cell = CELLNUM_UNKNOWN;
    }
    else
    {
      cell = EmitTriSurface_r(winding, props, bspTree->headnode);
      if ( cell == CELLNUM_UNKNOWN )
      {
        /* winding center for the error message */
        VectorClear(center);
        for ( i = 0; i < winding->numpoints; i++ )
          VectorAdd(center, winding->p[i], center);
        VectorScale(center, 1.0f / winding->numpoints, center);
        Error(
          "unsplittable surface crosses a cell boundary (ref pos = %g %g %g, material = %s)\n",
          center[0], center[1], center[2], props->si->name);
      }
    }
  }
  else
  {
    cell = 0;
  }

  /* build temporary triSurf for tesselation */
  SetTrisTransientMode(TRIS_TRANSIENT_WORIG, 1);
  ts.auxElemSize = 0;
  ts.verts.w = CopyWinding(winding);
  ts.verts.auxData = NULL;
  ts.transient.wOrig = winding;
  ts.props = props;
  ClearBounds(ts.mins, ts.maxs);
  for ( i = 0; i < winding->numpoints; i++ )
    AddPointToBounds(winding->p[i], ts.mins, ts.maxs);
  ts.visGroupNext = NULL;
  ts.visGroupPrev = NULL;
  ts.gridNext = NULL;
  ts.holeCount = 0;
  ts.holes = NULL;

  TesselateWinding(&ts, cell, cullGroupIndex, (void (*)(TriSurf_t *, int, int, int, int, int))TriangulateSurf);
  SetTrisTransientMode(TRIS_TRANSIENT_NONE, 1);
}


/*
================
Tris_EmitWindingAsDrawSurf

Emits a winding as a draw surface, handling BSP cell
assignment and material coalesce chains
================
*/
static void Tris_EmitWindingAsDrawSurf(tree_t *bspTree, winding_t *w, float *plane, mapDrawSurface_t *surf, float smoothAngle,
                                      float *texVecs, float *lmapVecs, float *colorVecs)
{
  TriSurfProps_t *emittedSurf;

  emittedSurf = EmitTriSurfaceForDrawSurf(surf, plane, smoothAngle, texVecs, lmapVecs, colorVecs);

  ValidateTriSurfLmapCoords(w, emittedSurf);

  if ( surf->mtlTex->noClip )
  {
    EmitTriSurfForProps(w, bspTree, emittedSurf, surf->outputNumber);
  }
  else if ( surf->outputNumber >= 0 )
    PrependTriSurf(w, 0, 0, emittedSurf, &triGlob.cellSurfs[numCells + surf->outputNumber]);
  else if ( entity_num > 0 )
    PrependTriSurf(w, 0, 0, emittedSurf, triGlob.cellSurfs);
  else
    EmitPatchSurface((int *)w, emittedSurf, bspTree->headnode);
}


/* tris.cpp keeps its own static copy of the 3x3 solver (retail 0x42d690 has no assert) */
/* LU decomposition with row scaling and partial pivoting */
static bool LUDecompose( double ( *a )[3], int *pivot )
{
	double scale[3];
	int i, j, k, imax;
	double big, sum, tmp, inv;

	for ( i = 0; i < 3; i++ )
	{
		big = 0.0;
		for ( j = 0; j < 3; j++ )
		{
			tmp = fabs( a[i][j] );
			if ( big < tmp )
				big = tmp;
		}
		if ( big == 0.0 )
			return false;
		scale[i] = 1.0 / big;
	}

	imax = 0;
	for ( j = 0; ; j++ )
	{
		for ( i = 0; i < j; i++ )
		{
			sum = a[i][j];
			for ( k = 0; k < i; k++ )
				sum -= a[i][k] * a[k][j];
			a[i][j] = sum;
		}

		big = 0.0;
		for ( i = j; i < 3; i++ )
		{
			sum = a[i][j];
			for ( k = 0; k < j; k++ )
				sum -= a[i][k] * a[k][j];
			a[i][j] = sum;

			tmp = fabs( sum ) * scale[i];
			if ( big < tmp )
			{
				big = tmp;
				imax = i;
			}
		}

		if ( a[imax][j] == 0.0 )
			return false;

		if ( j != imax )
		{
			for ( k = 0; k < 3; k++ )
			{
				double t = a[imax][k];
				a[imax][k] = a[j][k];
				a[j][k] = t;
			}
			scale[imax] = scale[j];
		}

		pivot[j] = imax;
		if ( j == 2 )
			return true;

		inv = 1.0 / a[j][j];
		for ( i = j + 1; i < 3; i++ )
			a[i][j] *= inv;
	}
}


static void LUSolve( const double *lu, double *b, const int *pivot )
{
	int i, j, first;
	double sum;

	first = -1;
	for ( i = 0; i < 3; i++ )
	{
		sum = b[pivot[i]];
		b[pivot[i]] = b[i];
		if ( first >= 0 )
		{
			for ( j = first; j <= i - 1; j++ )
				sum -= lu[i * 3 + j] * b[j];
		}
		else if ( sum != 0.0 )
		{
			first = i;
		}
		b[i] = sum;
	}

	for ( i = 2; i >= 0; i-- )
	{
		sum = b[i];
		for ( j = i + 1; j < 3; j++ )
			sum -= lu[i * 3 + j] * b[j];
		b[i] = sum / lu[i * 3 + i];
	}
}


/* one step of iterative refinement */
static void LinearMapping_Refine( const double ( *a )[3], const double *b, double *x, const double ( *lu )[3], const int *pivot )
{
	double r[3];
	int i, j;

	for ( i = 0; i < 3; i++ )
	{
		r[i] = -b[i];
		for ( j = 0; j < 3; j++ )
			r[i] += a[i][j] * x[j];
	}

	LUSolve( lu[0], r, pivot );

	for ( i = 0; i < 3; i++ )
		x[i] -= r[i];
}


static void SolveTextureVector( const double ( *a )[3], const double ( *lu )[3], const int *pivot, float *vec, float b0, float b1, float b2, int ix, int iy, int iz )
{
  double x[3];
  double b[3];

  x[0] = b0;
  x[1] = b1;
  x[2] = b2;
  b[0] = b0;
  b[1] = b1;
  b[2] = b2;

  LUSolve( lu[0], x, pivot );
  LinearMapping_Refine( a, b, x, lu, pivot );

  vec[ix] = (float)x[0];
  vec[iy] = (float)x[1];
  vec[iz] = 0.0f;
  vec[3] = (float)x[2];
}


static void DeriveTextureVectors(float *planeNormal, float *triVerts, float *texVecs, float *texVecOut, float *lmapVecs, float *lmapVecOut, unsigned char *colorData, float *colorVecOut)
{
  int ax1, ax2, drop;
  double origMatrix[3][3], luMatrix[3][3];
  int perm[3];
  float center[3];

  drop = 0;
  if ( fabsf(planeNormal[1]) > fabsf(planeNormal[0]) )
    drop = 1;
  if ( fabsf(planeNormal[2]) > fabsf(planeNormal[drop]) )
    drop = 2;
  ax1 = ~drop & 1;
  ax2 = ~drop & 2;

  origMatrix[0][0] = triVerts[ax1];     origMatrix[0][1] = triVerts[ax2];     origMatrix[0][2] = 1.0;
  origMatrix[1][0] = triVerts[ax1 + 3]; origMatrix[1][1] = triVerts[ax2 + 3]; origMatrix[1][2] = 1.0;
  origMatrix[2][0] = triVerts[ax1 + 6]; origMatrix[2][1] = triVerts[ax2 + 6]; origMatrix[2][2] = 1.0;
  memcpy(luMatrix, origMatrix, sizeof(luMatrix));

  if ( !LUDecompose(luMatrix, perm) )
  {
    VectorAdd(triVerts, triVerts + 3, center);
    VectorAdd(center, triVerts + 6, center);
    VectorScale(center, 1.0f / 3.0f, center);
    Error("Degenerate triangle (ie, point or line) given to DeriveTextureVectors; ref pos = (%.0f %.0f %.0f)\n"
              "This is sometimes caused by improper collapsing of vertices on the boundary between terrains.  "
              "It may also be caused by a bad brush.  Sometimes using the clipping tool can cause this; hiding all "
              "brushes in the area, selecting complete tall around the point, and pressing 'delete' may fix the problem.\n",
              center[0], center[1], center[2]);
  }

  if ( texVecs )
  {
    SolveTextureVector(origMatrix, luMatrix, perm, texVecOut, texVecs[0], texVecs[2], texVecs[4], ax1, ax2, drop);
    SolveTextureVector(origMatrix, luMatrix, perm, texVecOut + 4, texVecs[1], texVecs[3], texVecs[5], ax1, ax2, drop);
  }

  if ( lmapVecs )
  {
    SolveTextureVector(origMatrix, luMatrix, perm, lmapVecOut, lmapVecs[0], lmapVecs[2], lmapVecs[4], ax1, ax2, drop);
    SolveTextureVector(origMatrix, luMatrix, perm, lmapVecOut + 4, lmapVecs[1], lmapVecs[3], lmapVecs[5], ax1, ax2, drop);
  }

  if ( colorData )
  {
    SolveTextureVector(origMatrix, luMatrix, perm, colorVecOut,
      (float)colorData[0], (float)colorData[4], (float)colorData[8], ax1, ax2, drop);
    SolveTextureVector(origMatrix, luMatrix, perm, colorVecOut + 4,
      (float)colorData[1], (float)colorData[5], (float)colorData[9], ax1, ax2, drop);
    SolveTextureVector(origMatrix, luMatrix, perm, colorVecOut + 8,
      (float)colorData[2], (float)colorData[6], (float)colorData[10], ax1, ax2, drop);
    SolveTextureVector(origMatrix, luMatrix, perm, colorVecOut + 12,
      (float)colorData[3], (float)colorData[7], (float)colorData[11], ax1, ax2, drop);
  }
}


/*
================
Tris_FindPatchWindings

Subdivides a patch surface into triangle windings,
derives texture vectors, and emits them as draw surfaces
================
*/
void Tris_FindPatchWindings(mapDrawSurface_t *drawSurf, tree_t *bspTree)
{
  mesh_t in;
  mesh_t *subdivided, *mesh;
  winding_t *w[2];
  int planeValid[2];
  float plane[2][4];
  float texVecs[2][2][4];
  float lmapVecs[2][2][4];
  float colorVecs[2][4][4];
  float st[3][2], lmSt[3][2];
  unsigned char colors[3][4];
  int row, col, k;
  int v0, v1, v2;

  in.width = drawSurf->patchWidth;
  in.height = drawSurf->patchHeight;
  in.verts = (MeshVert_t *)drawSurf->verts;
  subdivided = SubdivideMesh(in, (float)drawSurf->subdivLevel, SUBDIV_NO_MIN_LENGTH, 0, 0);
  PutMeshOnCurve(*subdivided);
  mesh = RemoveLinearMeshColumnsRows(subdivided, 0, 0);
  FreeMesh(subdivided);

  for ( row = 0; row < mesh->width - 1; row++ )
  {
    for ( col = 0; col < mesh->height - 1; col++ )
    {
      w[0] = AllocWinding(4);
      w[0]->numpoints = 3;
      v0 = (col + 1) * mesh->width + row;
      v1 = (col + 1) * mesh->width + row + 1;
      v2 = col * mesh->width + row + 1;
      VectorCopy(mesh->verts[v0].xyz, w[0]->p[0]);
      Vector2Copy(mesh->verts[v0].st, st[0]);
      Vector2Copy(mesh->verts[v0].lightmap, lmSt[0]);
      Byte4Copy(mesh->verts[v0].color, colors[0]);
      VectorCopy(mesh->verts[v1].xyz, w[0]->p[1]);
      Vector2Copy(mesh->verts[v1].st, st[1]);
      Vector2Copy(mesh->verts[v1].lightmap, lmSt[1]);
      Byte4Copy(mesh->verts[v1].color, colors[1]);
      VectorCopy(mesh->verts[v2].xyz, w[0]->p[2]);
      Vector2Copy(mesh->verts[v2].st, st[2]);
      Vector2Copy(mesh->verts[v2].lightmap, lmSt[2]);
      Byte4Copy(mesh->verts[v2].color, colors[2]);
      planeValid[0] = PlaneFromPoints(plane[0], w[0]->p[0], w[0]->p[1], w[0]->p[2]);
      if ( planeValid[0] )
        DeriveTextureVectors(plane[0], w[0]->p[0], st[0], texVecs[0][0], lmSt[0], lmapVecs[0][0], colors[0], colorVecs[0][0]);
      else
        FreeWinding(w[0]);

      w[1] = AllocWinding(3);
      w[1]->numpoints = 3;
      v0 = col * mesh->width + row + 1;
      v1 = col * mesh->width + row;
      v2 = (col + 1) * mesh->width + row;
      VectorCopy(mesh->verts[v0].xyz, w[1]->p[0]);
      Vector2Copy(mesh->verts[v0].st, st[0]);
      Vector2Copy(mesh->verts[v0].lightmap, lmSt[0]);
      Byte4Copy(mesh->verts[v0].color, colors[0]);
      VectorCopy(mesh->verts[v1].xyz, w[1]->p[1]);
      Vector2Copy(mesh->verts[v1].st, st[1]);
      Vector2Copy(mesh->verts[v1].lightmap, lmSt[1]);
      Byte4Copy(mesh->verts[v1].color, colors[1]);
      VectorCopy(mesh->verts[v2].xyz, w[1]->p[2]);
      Vector2Copy(mesh->verts[v2].st, st[2]);
      Vector2Copy(mesh->verts[v2].lightmap, lmSt[2]);
      Byte4Copy(mesh->verts[v2].color, colors[2]);
      planeValid[1] = PlaneFromPoints(plane[1], w[1]->p[0], w[1]->p[1], w[1]->p[2]);
      if ( planeValid[1] )
        DeriveTextureVectors(plane[1], w[1]->p[0], st[0], texVecs[1][0], lmSt[0], lmapVecs[1][0], colors[0], colorVecs[1][0]);
      else
        FreeWinding(w[1]);

      if ( planeValid[0] && planeValid[1]
        && SurfacesCoplanar(w[0], plane[0], plane[0][3], w[1], plane[1], plane[1][3])
        && TexVecsMatchOnWindings(w[0], w[1], texVecs[0][0], texVecs[1][0], drawSurf->mtlTex->autoTexScaleW)
        && TexVecsMatchOnWindings(w[0], w[1], texVecs[0][1], texVecs[1][1], drawSurf->mtlTex->autoTexScaleH)
        && TexVecsMatchOnWindings(w[0], w[1], lmapVecs[0][0], lmapVecs[1][0], LIGHTMAP_SIZE)
        && TexVecsMatchOnWindings(w[0], w[1], lmapVecs[0][1], lmapVecs[1][1], LIGHTMAP_SIZE) )
      {
        VectorCopy(w[1]->p[1], w[0]->p[3]);
        w[0]->numpoints = 4;
        FreeWinding(w[1]);
        planeValid[1] = 0;
      }

      for ( k = 0; k < 2; k++ )
      {
        if ( planeValid[k] )
        {
          Tris_EmitWindingAsDrawSurf(
            bspTree, w[k], plane[k], drawSurf, curveSmoothAngle,
            texVecs[k][0], lmapVecs[k][0], colorVecs[k][0]);
        }
      }
    }
  }
  FreeMesh(mesh);
}


/*
================
Tris_FindIndexedMeshWindings

Creates triangle windings from an indexed mesh and emits
them as draw surfaces with derived texture vectors
================
*/
static void Tris_FindIndexedMeshWindings( mapDrawSurface_t *surf, tree_t *bspTree )
{
  winding_t *w;
  float colorVecs[4][4], texVecs[2][4], lmapVecs[2][4], plane[4];
  float st[3][2], lmSt[3][2];
  unsigned char colors[3][4];
  int i, idx0, idx1, idx2;
  MeshVert_t *verts;

  for ( i = 0; i < surf->numIndexes; i += 3 )
  {
    w = AllocWinding(3);
    w->numpoints = 3;

    /* extract position, color, texcoord and lightmap coord for each vertex */
    idx0 = surf->indexes[i];
    VectorCopy(surf->verts[idx0].xyz, w->p[0]);
    verts = surf->verts;
    st[0][0] = verts[idx0].st[0];
    st[0][1] = verts[idx0].st[1];
    lmSt[0][0] = verts[idx0].lightmap[0];
    lmSt[0][1] = verts[idx0].lightmap[1];
    Byte4Copy(verts[idx0].color, colors[0]);
    idx1 = surf->indexes[i + 1];
    VectorCopy(surf->verts[idx1].xyz, w->p[1]);
    verts = surf->verts;
    st[1][0] = verts[idx1].st[0];
    st[1][1] = verts[idx1].st[1];
    lmSt[1][0] = verts[idx1].lightmap[0];
    lmSt[1][1] = verts[idx1].lightmap[1];
    Byte4Copy(verts[idx1].color, colors[1]);
    idx2 = surf->indexes[i + 2];
    VectorCopy(surf->verts[idx2].xyz, w->p[2]);
    st[2][0] = surf->verts[idx2].st[0];
    st[2][1] = surf->verts[idx2].st[1];
    lmSt[2][0] = surf->verts[idx2].lightmap[0];
    lmSt[2][1] = surf->verts[idx2].lightmap[1];
    Byte4Copy(surf->verts[idx2].color, colors[2]);

    /* derive texture vectors and emit */
    if ( PlaneFromPoints(plane, w->p[0], w->p[1], w->p[2]) )
    {
      DeriveTextureVectors(plane, w->p[0], st[0], texVecs[0], lmSt[0], lmapVecs[0], colors[0], colorVecs[0]);
      Tris_EmitWindingAsDrawSurf(bspTree, w, plane, surf, terrainSmoothAngle, texVecs[0], lmapVecs[0], colorVecs[0]);
    }
  }
}


/*
================
PickBestTriangle

Selects the best non-degenerate triangle from the vertex
set for texture vector derivation.
================
*/
#define VERT_STRIDE 11  /* xyz(3) + st(2) + lmSt(2) + normal(3) + color(1) */

extern "C" void Vec3Cross(const float *v0, const float *v1, float *cross);

static void PickBestTriangle(float *normal, float *verts, int numVerts, float planeDist, float *outPositions, float *outTexCoords, float *outLmapCoords)
{
  int i, j, k, bestK, bestJ, bestI;
  float bestScore, d;
  vec3_t edge1, edge2, cross;

  /* find the vertex triple whose cross product best aligns with the plane normal */
  bestK = 0;
  bestJ = 0;
  bestI = 0;
  bestScore = 0.0f;
  for ( i = 2; i < numVerts; i++ )
  {
    for ( j = 1; j < i; j++ )
    {
      VectorSubtract(&verts[i * VERT_STRIDE], &verts[j * VERT_STRIDE], edge2);
      for ( k = 0; k < j; k++ )
      {
        VectorSubtract(&verts[k * VERT_STRIDE], &verts[j * VERT_STRIDE], edge1);
        Vec3Cross(edge1, edge2, cross);
        { float score = Vec3Dot(cross, normal);
        if ( score > bestScore )
        {
          bestScore = score;
          bestK = k;
          bestJ = j;
          bestI = i;
        } }
      }
    }
  }

  /* project the three vertices onto the plane, then copy their attributes */
  d = planeDist - Vec3Dot(&verts[bestK * VERT_STRIDE], normal);
  VectorMA(&verts[bestK * VERT_STRIDE], d, normal, &outPositions[0]);
  VectorCopy(&verts[bestK * VERT_STRIDE], &outPositions[0]);
  outTexCoords[0] = verts[bestK * VERT_STRIDE + 3];
  outTexCoords[1] = verts[bestK * VERT_STRIDE + 4];
  outLmapCoords[0] = verts[bestK * VERT_STRIDE + 5];
  outLmapCoords[1] = verts[bestK * VERT_STRIDE + 6];

  d = planeDist - Vec3Dot(&verts[bestJ * VERT_STRIDE], normal);
  VectorMA(&verts[bestJ * VERT_STRIDE], d, normal, &outPositions[3]);
  VectorCopy(&verts[bestJ * VERT_STRIDE], &outPositions[3]);
  outTexCoords[2] = verts[bestJ * VERT_STRIDE + 3];
  outTexCoords[3] = verts[bestJ * VERT_STRIDE + 4];
  outLmapCoords[2] = verts[bestJ * VERT_STRIDE + 5];
  outLmapCoords[3] = verts[bestJ * VERT_STRIDE + 6];

  d = planeDist - Vec3Dot(&verts[bestI * VERT_STRIDE], normal);
  VectorMA(&verts[bestI * VERT_STRIDE], d, normal, &outPositions[6]);
  VectorCopy(&verts[bestI * VERT_STRIDE], &outPositions[6]);
  outTexCoords[4] = verts[bestI * VERT_STRIDE + 3];
  outTexCoords[5] = verts[bestI * VERT_STRIDE + 4];
  outLmapCoords[4] = verts[bestI * VERT_STRIDE + 5];
  outLmapCoords[5] = verts[bestI * VERT_STRIDE + 6];
}


/*
================
Tris_FindBrushWindings

Creates a winding from brush vertices, derives texture
and lightmap vectors, and emits it as a draw surface
================
*/
static void Tris_FindBrushWindings(mapDrawSurface_t *surf, tree_t *bspTree)
{
  winding_t *w;
  float plane[4], texVecs[2][4], lmapVecs[2][4], colorVecs[4][4];
  float diff0, diff1;
  float *sideVec;
  int i;

  /* build winding from brush vertex positions */
  w = AllocWinding(surf->vertCount);
  w->numpoints = surf->vertCount;
  for ( i = 0; i < surf->vertCount; i++ )
    VectorCopy(surf->verts[i].xyz, w->p[i]);

  /* copy plane from brush side */
  VectorCopy(mapplanes[surf->side->planenum].normal, plane);
  plane[3] = mapplanes[surf->side->planenum].dist;

  /* copy texture vectors, snap UV offset to nearest integer */
  sideVec = surf->side->texVecs[0];
  Vector4Copy(sideVec, texVecs[0]);
  diff0 = Vec3Dot(surf->verts->xyz, texVecs[0]) + texVecs[0][3] - surf->verts->st[0];
  texVecs[0][3] -= I_fround(diff0);
  sideVec = surf->side->texVecs[1];
  Vector4Copy(sideVec, texVecs[1]);
  diff1 = Vec3Dot(surf->verts->xyz, texVecs[1]) + texVecs[1][3] - surf->verts->st[1];
  texVecs[1][3] -= I_fround(diff1);

  /* compute lightmap vectors (or zero for all-styles surfaces) */
  if ( surf->lightStyle != LMAP_ALL_STYLES )
  {
    float positions[3][3], st[3][2], lmSt[3][2];

    PickBestTriangle(plane, (float *)surf->verts, surf->vertCount, plane[3], positions[0], st[0], lmSt[0]);
    DeriveTextureVectors(plane, positions[0], 0, 0, lmSt[0], lmapVecs[0], 0, 0);
  }
  else
  {
    memset(lmapVecs[0], 0, sizeof(lmapVecs[0]));
    memset(lmapVecs[1], 0, sizeof(lmapVecs[1]));
  }

  /* flat white opaque color: each RGBA channel constant = 255 */
  for ( i = 0; i < 4; i++ )
  {
    VectorClear(colorVecs[i]);
    colorVecs[i][3] = 255.0f;
  }

  Tris_EmitWindingAsDrawSurf(bspTree, w, plane, surf, brushSmoothAngle, texVecs[0], lmapVecs[0], colorVecs[0]);
}


/*
================
Tris_FindWindings

Iterates draw surfaces for an entity and dispatches each
to the appropriate winding finder (patch, mesh, or brush)
================
*/
static void Tris_FindWindings( entity_t *entityData, tree_t *bspTree )
{
  int cellCount, i;

  cellCount = GetTrisCellCount();

  memset(triGlob.cellSurfs, 0, sizeof(TriSurf_t *) * cellCount);
  triGlob.triCount = 0;
  triGlob.vertCount = 0;

  /* dispatch each draw surface to the appropriate winding finder */
  for ( i = entityData->firstDrawSurf; i < numMapDrawSurfs; i++ )
  {
    mapDrawSurface_t *ds = &mapDrawSurfs[i];
    if ( !ds->vertCount )
      continue;

#line 1718
    Assert( ds->mtlTex );

    if ( ds->patch )
    {
      Tris_FindPatchWindings(ds, bspTree);
    }
    else if ( ds->isTerrain )
    {
      Tris_FindIndexedMeshWindings(ds, bspTree);
    }
    else
    {
      Tris_FindBrushWindings(ds, bspTree);
    }
  }

  triGlob.firstVertIndex = triGlob.vertCount;
}


#undef VERT_STRIDE

/*
================
SurfacesCoplanar

Checks if two surfaces are coplanar within tolerance
by verifying normal dot product and vertex distances.
================
*/
static char SurfacesCoplanar(winding_t *winding1, float *normal1, float dist1, winding_t *winding2, float *normal2, float dist2)
{
  int i;

  /* local thresholds — different from header's broader COPLANAR_DOT_THRESHOLD (0.999 vs 0.99) */
  #undef COPLANAR_DOT_THRESHOLD
  #define COPLANAR_DOT_THRESHOLD 0.99900001f
  #define COPLANAR_DIST_EPSILON  0.001f

  if ( Vec3Dot(normal1, normal2) < COPLANAR_DOT_THRESHOLD )
    return 0;
  if ( fabsf(dist1 - dist2) > COPLANAR_DIST_EPSILON )
    return 0;

  for ( i = 0; i < winding1->numpoints; i++ )
  {
    if ( Vec3Dot(winding1->p[i], normal2) - dist2 > COPLANAR_DIST_EPSILON )
      return 0;
  }

  for ( i = 0; i < winding2->numpoints; i++ )
  {
    if ( Vec3Dot(winding2->p[i], normal1) - dist1 > COPLANAR_DIST_EPSILON )
      return 0;
  }

  #undef COPLANAR_DOT_THRESHOLD
  #undef COPLANAR_DIST_EPSILON

  return 1;
}


/*
================
TexVecsMatch

Checks if all winding vertices produce matching UVs
from two texture vector sets within tolerance.
================
*/
static char TexVecsMatch(winding_t *winding, float *texVec1, float *texVec2, int scale)
{
  int i;
  float d[2], diff;

  for ( i = 0; i < winding->numpoints; i++ )
  {
    d[0] = Vec3Dot(winding->p[i], texVec1) + texVec1[3];
    d[1] = Vec3Dot(winding->p[i], texVec2) + texVec2[3];
    diff = d[1] - d[0];
    if ( I_fabs(diff) * (float)scale > 0.001f )
      return 0;
  }
  return 1;
}


/*
================
TexVecsMatchOnWindings

True when two sets of texture vectors match on both windings.
================
*/
static int TexVecsMatchOnWindings(winding_t *w0, winding_t *w1, float *texVec1, float *texVec2, int scale)
{
  return TexVecsMatch(w0, texVec1, texVec2, scale) && TexVecsMatch(w1, texVec1, texVec2, scale);
}


/*
================
TrisResetMergeLists

Resets merge lists by calling CoalesceVisGroup
on each cell.
================
*/
void TrisResetMergeLists(void)
{
  int cellCount;
  int i;

  cellCount = GetTrisCellCount();

  for ( i = 0; i < cellCount; i++ )
    CoalesceVisGroup(&triGlob.cellSurfs[i]);
}


/*
================
TrisCheckLightmapCellMatch

Checks if two surfaces occupy the same lightmap cell
on a given axis.
================
*/
static char TrisCheckLightmapCellMatch( TriSurf_t *ts1, TriSurf_t *ts2, int axis, float cellSize )
{
  float inv;
  int min1, min2, max1, max2;

  inv = 1.0f / cellSize;

  #define LMAP_CELL_EPSILON 0.0020000001f
  min1 = I_ffloor((inv * (ts1->mins[axis] + LMAP_CELL_EPSILON)));
  min2 = I_ffloor((inv * (ts2->mins[axis] + LMAP_CELL_EPSILON)));
  if ( min1 != min2 )
    return 0;

  max1 = I_fceil((inv * (ts1->maxs[axis] - LMAP_CELL_EPSILON)));
  max2 = I_fceil((inv * (ts2->maxs[axis] - LMAP_CELL_EPSILON)));
  return max1 == max2;
}


/*
================
TrisCanCoalesceWindings

Checks if two surfaces can be coalesced by verifying
bounds intersection and same lightmap cell.
================
*/
bool TrisCanCoalesceWindings(TriSurf_t *surf1, TriSurf_t *surf2)
{
  float cellSize;

  if ( !BoundsOverlap(surf1->mins, surf1->maxs, surf2->mins, surf2->maxs) )
    return 0;

  cellSize = surf1->props->subdivisions;
  if ( cellSize != 0.0f )
  {
    if ( !TrisCheckLightmapCellMatch(surf1, surf2, 0, cellSize) )
      return 0;
    if ( !TrisCheckLightmapCellMatch(surf1, surf2, 1, cellSize) )
      return 0;
    if ( !TrisCheckLightmapCellMatch(surf1, surf2, 2, cellSize) )
      return 0;
  }

  return 1;
}


/*
================
TrisComputeWindingBounds

Computes per-cell bounding boxes from all surface
windings, expanding by 0.2 units.
================
*/
int TrisComputeWindingBounds(void)
{
  int cellIdx;
  TriSurf_t *ts;
  int cellCount;

  cellCount = GetTrisCellCount();

  for ( cellIdx = 0; cellIdx < cellCount; cellIdx++ )
  {
    ClearBounds(triGlob.cellBounds[cellIdx].mins, triGlob.cellBounds[cellIdx].maxs);

    for ( ts = triGlob.cellSurfs[cellIdx]; ts; ts = ts->visGroupNext )
    {
      if ( !ts->props->surfFlagBit7 )
      {
        #define TJUNC_BOUNDS_EXPAND 0.2f
        float *maxs = ts->maxs;
        float *mins = ts->mins;
        WindingBounds(ts->verts.w, mins, maxs);
        mins[0] -= TJUNC_BOUNDS_EXPAND;
        mins[1] -= TJUNC_BOUNDS_EXPAND;
        mins[2] -= TJUNC_BOUNDS_EXPAND;
        maxs[0] += TJUNC_BOUNDS_EXPAND;
        maxs[1] += TJUNC_BOUNDS_EXPAND;
        maxs[2] += TJUNC_BOUNDS_EXPAND;
        ExpandBounds(mins, maxs, triGlob.cellBounds[cellIdx].mins, triGlob.cellBounds[cellIdx].maxs);
      }
    }
  }

  return cellCount;
}


/*
================
TrisSetupTJunctionKDTree

Initializes the T-junction KD tree and processes
all brushes for T-junction fixing.
================
*/
void TrisSetupTJunctionKDTree(void)
{
  int cellCount, i;
  vec3_t treeMins, treeMaxs;

  cellCount = GetTrisCellCount();

  /* compute tree bounds from all cell bounds */
  ClearBounds(treeMins, treeMaxs);
  for ( i = 0; i < cellCount; i++ )
    ExpandBounds(triGlob.cellBounds[i].mins, triGlob.cellBounds[i].maxs, treeMins, treeMaxs);

  SetGridDivisionPoints(treeMins, treeMaxs);

  for ( i = 0; i < cellCount; i++ )
    TJunc_ProcessBrushList(triGlob.cellSurfs[i]);

  TJunc_Init(0);
  #define TJUNC_SNAP_TOLERANCE_INIT  0.15000001f
  #define TJUNC_SNAP_TOLERANCE_FINAL 0.1f
  TJunc_SetSnapTolerance(TJUNC_SNAP_TOLERANCE_INIT);
  TJunc_SetCreateNonAxial(1);
  TjuncFixAll(treeMins, treeMaxs);
  TJunc_SetSnapTolerance(TJUNC_SNAP_TOLERANCE_FINAL);

}


/*
================
Tris_FixTJunctions

Initializes merge surfaces and processes all visibility
cells to fix T-junctions in triangle windings
================
*/
void Tris_FixTJunctions( tree_t *bspTree )
{
  int cellCount, i;

  #define MAX_BSP_MERGE_SURFS 0x40000
  MergeSurfaces_Init(MAX_BSP_MERGE_SURFS, (int (*)(TriSurf_t *, TriSurf_t *))TriSurfGroupableCallback, (MergeCallback_t)1);
  SetTrisTransientMode(TRIS_TRANSIENT_MERGE_CHECK_COUNT, 0);

  cellCount = GetTrisCellCount();

  /* merge and fix T-junctions for each visibility cell */
  for ( i = 0; i < cellCount; i++ )
  {
    MergeVisGroupList(&triGlob.cellSurfs[i], triGlob.cellBounds[i].mins, triGlob.cellBounds[i].maxs, bspTree, (MergeCallback_t)Tris_SortWindingsComparatorPass);
  }

  triGlob.transientMode = TRIS_TRANSIENT_NONE;
  MergeSurfaces_Shutdown();
}


/*
================
TrisGenerateVerticesFromWinding

Generates vertex data (position, UV, color, normal)
from a winding using the triSurf's texture vectors.
================
*/
static void TrisGenerateVerticesFromWinding(TriSurfProps_t *props, winding_t *winding)
{
  DrawVert_t *dv;
  int i;

  for ( i = 0; i < winding->numpoints; i++ )
  {
    dv = &triGlob.verts[triGlob.vertCount++];

    VectorCopy(winding->p[i], dv->xyz);
    VectorCopy(winding->p[i], dv->faceNormal);

    /* texture UV = dot(pos, texVecS/T) + offset */
    dv->uv[0] = Vec3Dot(dv->xyz, props->texVecs) + props->texVecs[3];
    dv->uv[1] = Vec3Dot(&props->texVecs[4], dv->xyz) + props->texVecs[7];

    /* lightmap UV = dot(pos, lmapVecS/T) + offset, clamped to [0,1] */
    dv->lmUv[0] = Vec3Dot(props->lmapVecs, dv->xyz) + props->lmapVecs[3];
    dv->lmUv[1] = Vec3Dot(&props->lmapVecs[4], dv->xyz) + props->lmapVecs[7];
    dv->lmUv[0] = ClampFloat(dv->lmUv[0], 0.0f, 1.0f);
    dv->lmUv[1] = ClampFloat(dv->lmUv[1], 0.0f, 1.0f);

    VectorCopy(props->plane, dv->normal);

    /* post-clamp: double→float cast may push boundary values slightly
       outside [0,1], so re-clamp the stored floats */
    if (dv->lmUv[0] < 0.0f) dv->lmUv[0] = 0.0f;
    else if (dv->lmUv[0] > 1.0f) dv->lmUv[0] = 1.0f;
    if (dv->lmUv[1] < 0.0f) dv->lmUv[1] = 0.0f;
    else if (dv->lmUv[1] > 1.0f) dv->lmUv[1] = 1.0f;
  }
}


/*
================
TrisGenerateAllVertices

Generates vertices for all surfaces in all cells by
iterating surfaces and calling TrisGenerateVerticesFromWinding.
================
*/
void TrisGenerateAllVertices(void)
{
  TriSurf_t *ts;
  CoalesceNode_t *propsChain;
  int i;
  int cellCount;

  cellCount = GetTrisCellCount();

  for ( i = 0; i < cellCount; i++ )
  {
    for ( ts = triGlob.cellSurfs[i]; ts; ts = ts->visGroupNext )
    {
      propsChain = ts->props->coalesceChain;
      if ( !propsChain )
      {
        TrisGenerateVerticesFromWinding(ts->props, ts->verts.w);
      }
      else
      {
        for ( ; propsChain; propsChain = propsChain->next )
        {
          TrisGenerateVerticesFromWinding((TriSurfProps_t *)propsChain->value, ts->verts.w);
        }
      }
    }
  }
}


/*
================
TrisSnapNearbyVertices

Snaps nearby vertices together using spatial proximity
checks with projection axes.
================
*/
static void MergeMapEntries(int a, int b, int *indexMap)
{
  int i, tmp;

  if ( b < a )
  {
    tmp = a;
    a = b;
    b = tmp;
  }
  for ( i = b; i < triGlob.vertCount; i++ )
  {
    if ( indexMap[i] == b )
      indexMap[i] = a;
  }
}


static int CountCoalesceProps(TriSurfProps_t *props)
{
  CoalesceNode_t *chain;
  int count;

  if ( !props->coalesceChain )
    return 1;
  count = 0;
  for ( chain = props->coalesceChain; chain; chain = chain->next )
    count++;
  return count;
}


static int *Tris_BuildVertexMergeMap(void)
{
  return BuildMergeMap((float *)triGlob.verts, 3, sizeof(DrawVert_t), triGlob.vertCount, EDGE_LENGTH);
}


static void TrisSnapNearbyVertices( int *indexMap )
{
  int cellIdx, cellCount;
  int firstVertIndex;
  TriSurf_t *ts;

  cellCount = GetTrisCellCount();

  firstVertIndex = triGlob.firstVertIndex;

  for ( cellIdx = 0; cellIdx < cellCount; cellIdx++ )
  {
    for ( ts = triGlob.cellSurfs[cellIdx]; ts; ts = ts->visGroupNext )
    {
      int propsCount, projAxis1, projAxis2;
      int outer, inner, p, offset;
      float d1, d2;

      Vec3ProjectionCoords(ts->props->plane, &projAxis1, &projAxis2);

      propsCount = CountCoalesceProps(ts->props);
#line 2021
      Assert( propsCount >= 1 );

      for ( outer = 0; outer < ts->verts.w->numpoints; outer++ )
      {
        for ( inner = outer + 1; inner < ts->verts.w->numpoints; inner++ )
        {
          if ( indexMap[firstVertIndex + outer] == indexMap[firstVertIndex + inner] )
            continue;

          d1 = triGlob.verts[firstVertIndex + outer].xyz[projAxis1] - triGlob.verts[firstVertIndex + inner].xyz[projAxis1];
          d2 = triGlob.verts[firstVertIndex + outer].xyz[projAxis2] - triGlob.verts[firstVertIndex + inner].xyz[projAxis2];

          if ( (d2*d2 + d1*d1) < 1.9083022e-06f )
          {
            offset = 0;
            for ( p = 0; p < propsCount; p++ )
            {
              MergeMapEntries(indexMap[firstVertIndex + outer + offset], indexMap[firstVertIndex + inner + offset], indexMap);
              offset += ts->verts.w->numpoints;
            }
          }
        }
      }

      firstVertIndex += propsCount * ts->verts.w->numpoints;
    }
  }
#line 2043
  Assert( firstVertIndex == triGlob.vertCount );
}


/*
================
TrisSnapWindingToVertices

Snaps winding points to nearby vertices and splits edges as needed
================
*/
void TrisSnapWindingToVertices(int *indexMap)
{
  int cellCount;
  int cellIdx;
  int numSnappedVerts;
  int vertIdx;
  int propsCount;
  int snappedWinding[0x4000];
  TriSurf_t **surfLinkPtr;
  TriSurf_t *surf;
  int firstVertIndex;

  cellCount = GetTrisCellCount();

#line 2061
  Assert( GetTrisTransientMode() == TRIS_TRANSIENT_WORIG );
  firstVertIndex = triGlob.firstVertIndex;

  for ( cellIdx = 0; cellIdx < cellCount; cellIdx++ )
  {
    surfLinkPtr = &triGlob.cellSurfs[cellIdx];
    while ( (surf = *surfLinkPtr) != NULL )
    {
#line 2070
      Assert( surf->verts.w->numpoints <= ARRAY_COUNT( snappedWinding ) );
      numSnappedVerts = SnapAndMergeWinding(firstVertIndex, surf->verts.w->numpoints, indexMap, snappedWinding, (char *)surf->verts.auxData, surf->auxElemSize);
      surf->transient.wOrig = AllocWinding(numSnappedVerts);

      for ( vertIdx = 0; vertIdx < numSnappedVerts; vertIdx++ )
      {
        VectorCopy(DRAW_VERT(snappedWinding[vertIdx]).xyz, surf->verts.w->p[vertIdx]);
        VectorCopy(DRAW_VERT(snappedWinding[vertIdx]).faceNormal, surf->transient.wOrig->p[vertIdx]);
      }

      propsCount = CountCoalesceProps(surf->props);
#line 2081
      Assert( propsCount >= 1 );
      firstVertIndex += propsCount * surf->verts.w->numpoints;

      if ( numSnappedVerts < 3 )
      {
        *surfLinkPtr = surf->visGroupNext;
        FreeTriSurf(surf);
      }
      else
      {
        surf->verts.w->numpoints = numSnappedVerts;
        surf->transient.wOrig->numpoints = numSnappedVerts;
        surfLinkPtr = &surf->visGroupNext;
      }
    }
  }
#line 2099
  Assert( firstVertIndex == triGlob.vertCount );
}


/*
================
Tris_TriangulateWindings

Triangulates all windings across all cells by iterating
each cell's surface list and calling TesselateWinding
================
*/
void Tris_TriangulateWindings(void)
{
  int totalCells, cell;
  TriSurf_t *ts, *next;
  int visResult, cellOffset;

  if ( entity_num > 0 )
    totalCells = 1;
  else
    totalCells = numCells + numCullGroups;

  for ( cell = 0; cell < totalCells; cell++ )
  {
    /* determine visibility: cell index for BSP cells, cull group offset for cull groups */
    if ( cell < numCells )
    {
      visResult = cell;
      cellOffset = -1;
    }
    else
    {
      visResult = CELLNUM_UNKNOWN;
      cellOffset = cell - numCells;
    }

    /* tesselate and free all surfaces in this cell */
    for ( ts = triGlob.cellSurfs[cell]; ts; ts = next )
    {
      TesselateWinding(ts, visResult, cellOffset, (void (*)(TriSurf_t *, int, int, int, int, int))TriangulateSurf);
      next = ts->visGroupNext;
      FreeTriSurf(ts);
    }
    triGlob.cellSurfs[cell] = NULL;
  }

}


/*
================
TrisTimerCheck

Prints elapsed time if >= 5 seconds since last mark
================
*/
void TrisTimerCheck(void)
{
  double elapsed;

  if ( triGlob.timerStart != 0.0 )
  {
    elapsed = I_FloatTime() - triGlob.timerStart;
    if ( elapsed >= 5.0 )
      printf("finished in %.0lf seconds\n", elapsed);
    triGlob.timerStart = 0.0;
  }
}


void TrisTimerStart(const char *msg)
{
  if ( !entity_num )
  {
    TrisTimerCheck();
    printf("%s...\n", msg);
    triGlob.timerStart = I_FloatTime();
  }
}


// original name unknown
static void Tris_GridTreeInit(void)
{
  GridTree_Init();
}


static void Tris_GridTreeShutdown(void)
{
  GridTree_Shutdown();
}


/*
================
TriangulateEntity

Orchestrates the full triangle processing pipeline for an
entity: finds windings, coalesces, merges, fixes T-junctions,
snaps vertices, and triangulates
================
*/
static void TriangulateEntity( entity_t *entityData, tree_t *bspTree )
{
  int *mergeMap;

  Tris_GridTreeInit();

  /* step 1: find windings */
  TrisTimerStart("\nfinding triangle windings");
  Tris_FindWindings(entityData, bspTree);
  TrisComputeWindingBounds();

  /* step 2: coalesce */
  TrisTimerStart("coalescing coincident windings");
  TrisResetMergeLists();

  /* step 3: merge into concave windings */
  TrisTimerStart("merging into concave windings");
  Tris_FixTJunctions(bspTree);

  /* step 4: fix T-junctions */
  TrisTimerStart("fixing t-junctions");
  TrisSetupTJunctionKDTree();

  /* step 5: tether holes */
  TrisTimerStart("tethering holes to their concave windings");
  // retail passes this fixed address: a surface somebody was debugging
  ForEachSurf((void (*)(TriSurf_t *, bool))MergeHoles, (TriSurf_t *)0x2c152b08);
  /* step 6: snap vertices */
  TrisTimerStart("finding index mapping and snapping vertices");
  SetTrisTransientMode(TRIS_TRANSIENT_WORIG, 1);
  TrisGenerateAllVertices();
  mergeMap = Tris_BuildVertexMergeMap();
  TrisSnapNearbyVertices(mergeMap);
  ApplyMergeMap((float *)triGlob.verts, sizeof(DrawVert_t), triGlob.vertCount, triGlob.firstVertIndex, mergeMap);
  TrisSnapWindingToVertices(mergeMap);
  FreeSurface(mergeMap);

  /* step 7: triangulate */
  TrisTimerStart("triangulating all windings");
  Tris_TriangulateWindings();
  if ( !entity_num )
    printf("%i self-tjunctions fixed\n%i degenerate tris removed\n", trisStats.selfTjunctions, trisStats.degenerateTrisRemoved);

  SetTrisTransientMode(TRIS_TRANSIENT_NONE, 1);
  TrisTimerCheck();
  Tris_GridTreeShutdown();
}


/*
================
SmoothVertexNormalsForGroup

Smooths vertex normals by averaging across a sorted vertex group
================
*/
static void SmoothVertexNormalsForGroup(int *sortedVerts, int groupSize)
{
  int i, j;
  DrawVert_t *ref, *other;

  /* for each vertex pair in the group, accumulate normals bidirectionally */
  for ( i = 1; i < groupSize; i++ )
  {
    ref = &DRAW_VERT(sortedVerts[i]);

    for ( j = 0; j < i; j++ )
    {
      other = &DRAW_VERT(sortedVerts[j]);

      if ( Vec3Dot(ref->normal, other->normal) >= (ref->smoothAngle > other->smoothAngle ? ref->smoothAngle : other->smoothAngle) )
      {
        VectorAdd(ref->normal, other->smoothNormal, other->smoothNormal);
        VectorAdd(other->normal, ref->smoothNormal, ref->smoothNormal);
      }
    }
  }

  /* normalize all accumulated smooth normals */
  for ( j = 0; j < groupSize; j++ )
    Vec3Normalize(DRAW_VERT(sortedVerts[j]).smoothNormal);
}

/*
================
CompareVertsByIndexMap

Qsort comparator that orders vertices by their index map values
================
*/
int CompareVertsByIndexMap(int *a1, int *a2)
{
  int idx[2], verts[2];

  idx[0] = *a1;
  idx[1] = *a2;
  verts[0] = triGlob.indexMap[idx[0]];
  verts[1] = triGlob.indexMap[idx[1]];
  return verts[0] - verts[1];
}


/*
================
SmoothVertexNormals

Sorts vertices by map index and smooths normals per group
================
*/
void SmoothVertexNormals(int *indexMap)
{
  int numSortVerts;
  int *sortedVerts;
  int vertIndex;
  int thisIndexMap;
  int i;

  /* initialize smooth normals from face normals */
  DrawVert_t *dv = triGlob.verts;
  for ( i = 0; i < triGlob.vertCount; i++, dv++ )
    VectorCopy(dv->normal, dv->smoothNormal);

  /* build sorted vertex index array */
  numSortVerts = triGlob.vertCount - triGlob.firstVertIndex;
  sortedVerts = (int *)operator new(sizeof(*sortedVerts) * numSortVerts);
  for ( i = triGlob.firstVertIndex; i < triGlob.vertCount; i++ )
    sortedVerts[i - triGlob.firstVertIndex] = i;

  /* sort by index map value to group coincident vertices */
#line 2239
  AssertFatal( triGlob.indexMap == NULL );
  triGlob.indexMap = indexMap;
  qsort(sortedVerts, numSortVerts, sizeof(int), (int (*)(const void *, const void *))CompareVertsByIndexMap);
  triGlob.indexMap = 0;
  vertIndex = 0;
  while ( vertIndex < numSortVerts )
  {
    thisIndexMap = indexMap[sortedVerts[vertIndex]];
    Assert( vertIndex == 0 || thisIndexMap > indexMap[sortedVerts[vertIndex - 1]] );

    /* find end of group */
    for ( i = vertIndex + 1; i < numSortVerts; i++ )
    {
      if ( indexMap[sortedVerts[i]] != thisIndexMap )
        break;
    }
    SmoothVertexNormalsForGroup(&sortedVerts[vertIndex], i - vertIndex);
    vertIndex = i;
  }
  operator delete(sortedVerts);
}


/*
================
CompareTrisByMaterialAndVertexIndices

Qsort comparator that orders triangles by material index, then by vertex indices
================
*/
int CompareTrisByMaterialAndVertexIndices( int *a, int *b )
{
  TriRecord_t *tri0 = (TriRecord_t *)a;
  TriRecord_t *tri1 = (TriRecord_t *)b;
  int d;

  d = tri0->drawOrder - tri1->drawOrder;
  if ( d ) return d;
  d = tri0->cullGroupIndex - tri1->cullGroupIndex;
  if ( d ) return d;
  d = (int)((char *)tri0->si - (char *)tri1->si);
  if ( d ) return d;
  return tri0->lightStyle - tri1->lightStyle;
}


/*
================
CompareTrisByGroupId

Qsort comparator that orders triangles by group ID
================
*/
int CompareTrisByGroupId(int *a, int *b)
{
  TriRecord_t *tri0 = (TriRecord_t *)a;
  TriRecord_t *tri1 = (TriRecord_t *)b;
  return tri0->triGroupId - tri1->triGroupId;
}


/*
================
SortTriVertIndices

Sorts three triangle vertex indices into ascending order
================
*/
static void SortTriVertIndices(const int *from, int *to)
{
  static char d0, d1, d2;

#line 2295
  Assert( from );
#line 2296
  Assert( to );
#line 2297
  Assert( from != to );

  if ( from[0] < from[1] )
  {
    if ( from[0] < from[2] )
    {
      to[0] = from[0];
      if ( from[1] < from[2] )
      {
        to[1] = from[1];
        to[2] = from[2];
      }
      else
      {
        to[1] = from[2];
        to[2] = from[1];
      }
    }
    else
    {
      to[0] = from[2];
      to[1] = from[0];
      to[2] = from[1];
    }
  }
  else if ( from[1] < from[2] )
  {
    to[0] = from[1];
    if ( from[0] < from[2] )
    {
      to[1] = from[0];
      to[2] = from[2];
    }
    else
    {
      to[1] = from[2];
      to[2] = from[0];
    }
  }
  else
  {
    to[0] = from[2];
    to[1] = from[1];
    to[2] = from[0];
  }
}


/*
================
SortedTrisShareEdge

Two sorted triangles share an edge when they share two vertex indices
================
*/
static bool SortedTrisShareEdge(const int *a, const int *b)
{
  if ( a[2] == b[2] )
  {
    if ( a[0] == b[0] )
      return true;
    if ( a[1] == b[0] )
      return true;
    if ( a[0] == b[1] )
      return true;
    if ( a[1] == b[1] )
      return true;
    return false;
  }
  if ( a[2] == b[1] )
  {
    if ( a[0] == b[0] )
      return true;
    if ( a[1] == b[0] )
      return true;
    return false;
  }
  if ( a[1] == b[2] )
  {
    if ( a[0] == b[0] )
      return true;
    if ( a[0] == b[1] )
      return true;
    return false;
  }
  if ( a[1] == b[1] )
  {
    if ( a[0] == b[0] )
      return true;
    return false;
  }
  return false;
}


/*
================
CompareSortedTriIndices

Qsort comparator that compares three sorted vertex indices
================
*/
int CompareSortedTriIndices( intptr_t *tri0, intptr_t *tri1 )
{
  const int *a = (const int *)tri0;
  const int *b = (const int *)tri1;
  int d;

  d = a[0] - b[0];
  if ( d == 0 )
  {
    d = a[1] - b[1];
    if ( d == 0 )
      d = a[2] - b[2];
  }
  return d;
}


/*
================
GroupAdjacentTris

Groups triangles sharing edges by assigning groupId
================
*/
int GroupAdjacentTris(TriRecord_t *records, int numTris, int *indexMap)
{
  typedef struct { int v[3]; TriRecord_t *tri; } TriKey_t;
  TriKey_t *keys;
  int i, j, k, first, nextGroupId, groupCount, groupId, otherGroupId;
  int mapped[3];

  keys = (TriKey_t *)operator new(sizeof(TriKey_t) * numTris);

  for ( i = 0; i < numTris; i++ )
  {
    records[i].triGroupId = 0;
    mapped[0] = indexMap[records[i].vertIdx[0]];
    mapped[1] = indexMap[records[i].vertIdx[1]];
    mapped[2] = indexMap[records[i].vertIdx[2]];
    SortTriVertIndices(mapped, keys[i].v);
    keys[i].tri = &records[i];
  }
  qsort(keys, numTris, sizeof(TriKey_t), (int (*)(const void *, const void *))CompareSortedTriIndices);

  nextGroupId = 1;
  groupCount = 0;
  first = 0;

  for ( i = 0; i < numTris; i++ )
  {
    while ( keys[i].v[1] > keys[first].v[2] )
      first++;

    groupId = keys[i].tri->triGroupId;

    for ( j = first; j < i; j++ )
    {
      if ( keys[j].tri->triGroupId == groupId )
        continue;
      if ( !SortedTrisShareEdge(keys[i].v, keys[j].v) )
        continue;

      otherGroupId = keys[j].tri->triGroupId;

      if ( groupId != 0 )
      {
        for ( k = 0; k < i; k++ )
        {
          if ( keys[k].tri->triGroupId == groupId )
            keys[k].tri->triGroupId = otherGroupId;
        }
        groupCount--;
      }

      keys[i].tri->triGroupId = otherGroupId;
      groupId = otherGroupId;
    }

    if ( groupId == 0 )
    {
      keys[i].tri->triGroupId = nextGroupId;
      nextGroupId++;
      groupCount++;
    }
  }

  operator delete(keys);

#line 2472
  Assert( groupCount >= 1 );

  if ( groupCount > 1 )
    qsort(records, numTris, sizeof(TriRecord_t), (int (*)(const void *, const void *))CompareTrisByGroupId);
  return groupCount;
}


/*
================
MergeTriGroups

Merges secondGroup into firstGroup, updates group metadata
================
*/
void MergeTriGroups(TriRecord_t *tris, int triCount, int firstGroup, int secondGroup, float *mins, float *maxs, float *extents, TriGroup_t *group, int groupCount)
{
  int triIndex, groupIndex, secondCount, firstEnd;

#line 2488
  Assert( tris );
#line 2489
  Assert( firstGroup < secondGroup );
#line 2490
  Assert( secondGroup < groupCount );
#line 2491
  Assert( group[firstGroup].firstTri + group[firstGroup].triCount <= group[secondGroup].firstTri );
#line 2492
  Assert( group[secondGroup].firstTri + group[secondGroup].triCount <= triCount );
#line 2493
  Assert( mins );
#line 2494
  Assert( maxs );

  for ( triIndex = group[secondGroup].firstTri;
        triIndex < group[secondGroup].firstTri + group[secondGroup].triCount;
        triIndex++ )
  {
#line 2498
    AssertFatal( tris[triIndex].triGroupId == secondGroup );
    tris[triIndex].triGroupId = firstGroup;
  }
  for ( ; triIndex < triCount; triIndex++ )
  {
#line 2503
    AssertFatal( tris[triIndex].triGroupId > secondGroup );
    tris[triIndex].triGroupId--;
  }

  secondCount = group[secondGroup].triCount;

  if ( secondGroup - firstGroup > 1 )
  {
    firstEnd = group[firstGroup].firstTri + group[firstGroup].triCount;
    TriRecord_t *temp = new TriRecord_t[secondCount];
    memcpy(temp, &tris[group[secondGroup].firstTri], sizeof(TriRecord_t) * secondCount);
    memmove(&tris[firstEnd + secondCount], &tris[firstEnd], sizeof(TriRecord_t) * (group[secondGroup].firstTri - firstEnd));
    memcpy(&tris[firstEnd], temp, sizeof(TriRecord_t) * secondCount);
    delete [] temp;

    for ( groupIndex = firstGroup + 1; groupIndex < secondGroup; groupIndex++ )
      group[groupIndex].firstTri += secondCount;
  }

  for ( groupIndex = secondGroup; groupIndex + 1 < groupCount; groupIndex++ )
    group[groupIndex] = group[groupIndex + 1];

  group[firstGroup].triCount += secondCount;
  VectorCopy(mins, group[firstGroup].mins);
  VectorCopy(maxs, group[firstGroup].maxs);
  VectorCopy(extents, group[firstGroup].extents);
}


/*
================
GroupTriSurfsIntoSubgroups

Assigns sequential group IDs to triangles sorted by material index,
computes bounding boxes per group, and merges spatially overlapping groups.
================
*/
int GroupTriSurfsIntoSubgroups(TriRecord_t *tris, int triCount, int groupCount)
{
  TriGroup_t group[MAX_TRI_SUBGROUPS];
  int groupId;
  int triIndex;
  int end;
  int oldGroupCount;
  int i, j, k;
  float maxs[3];
  float mins[3];
  float extents[3];

  if ( groupCount > MAX_TRI_SUBGROUPS )
    Error("%i > MAX_TRI_SUBGROUPS", groupCount);

  groupId = 0;
  for ( triIndex = 0; triIndex < triCount; triIndex = end )
  {
    ClearBounds(group[groupId].mins, group[groupId].maxs);
    group[groupId].firstTri = triIndex;

    for ( end = triIndex + 1;
          end < triCount && tris[end].triGroupId == tris[triIndex].triGroupId;
          end++ )
    {
      tris[end].triGroupId = groupId;
      AddPointToBounds(DRAW_VERT(tris[end].vertIdx[0]).xyz, group[groupId].mins, group[groupId].maxs);
      AddPointToBounds(DRAW_VERT(tris[end].vertIdx[1]).xyz, group[groupId].mins, group[groupId].maxs);
      AddPointToBounds(DRAW_VERT(tris[end].vertIdx[2]).xyz, group[groupId].mins, group[groupId].maxs);
    }

    tris[triIndex].triGroupId = groupId;
    AddPointToBounds(DRAW_VERT(tris[triIndex].vertIdx[0]).xyz, group[groupId].mins, group[groupId].maxs);
    AddPointToBounds(DRAW_VERT(tris[triIndex].vertIdx[1]).xyz, group[groupId].mins, group[groupId].maxs);
    AddPointToBounds(DRAW_VERT(tris[triIndex].vertIdx[2]).xyz, group[groupId].mins, group[groupId].maxs);

    VectorSubtract(group[groupId].maxs, group[groupId].mins, group[groupId].extents);
    group[groupId].triCount = end - triIndex;
    groupId++;
  }

#line 2571
  Assert( groupId == groupCount );

  do
  {
    oldGroupCount = groupCount;
    for ( i = groupCount - 2; i >= 0; i-- )
    {
      for ( j = i + 1; j < groupCount; j++ )
      {
        if ( group[j].triCount + group[i].triCount > MAX_TRIS_PER_GROUP )
          continue;

        for ( k = 0; k < 3; k++ )
        {
          mins[k] = (group[j].mins[k] < group[i].mins[k]) ? group[j].mins[k] : group[i].mins[k];
          maxs[k] = (group[j].maxs[k] > group[i].maxs[k]) ? group[j].maxs[k] : group[i].maxs[k];
          extents[k] = maxs[k] - mins[k];
          if ( extents[k] > group[j].extents[k] + group[i].extents[k] + GROUP_OVERLAP_TOLERANCE )
            break;
        }

        if ( k < 3 )
          continue;

        MergeTriGroups(tris, triCount, i, j, mins, maxs, extents, group, groupCount);
        groupCount--;
        j = i;
      }
    }
  } while ( groupCount != oldGroupCount );

  return groupCount;
}


/*
================
GroupAndMergeTriSubgroups

Groups adjacent tris, then merges subgroups if >1 group.
Originally a naked wrapper passing EDI/ESI/EAX registers.
================
*/
static int GroupAndMergeTriSubgroups(TriRecord_t *tris, int triCount, int *indexMap)
{
  int result;

  result = GroupAdjacentTris(tris, triCount, indexMap);
  if ( result > 1 )
    return GroupTriSurfsIntoSubgroups(tris, triCount, result);
  return result;
}


/*
================
MarkCullGroupCells_r

Recursively clips winding through BSP tree, marks leaf visibility
================
*/
void MarkCullGroupCells_r(winding_t *winding, float *side, TriRecord_t *sideData, node_t *node)
{
  #define COPLANAR_DOT  0.99900001f
  #define COPLANAR_DIST 0.001f
  float *plane;
  float dot;
  winding_t *front, *back;

  if ( !winding )
    return;

  if ( node->cellnum != CELLNUM_UNKNOWN )
  {
    if ( node->cellnum >= 0 )
    {
      int bit = sideData->cullGroupIndex + (node->cellnum << CELL_BITMAP_SHIFT);
      cellCullGroupBits[bit >> 3] |= 1 << (bit & 7);
    }
    FreeWinding(winding);
    return;
  }

  plane = MAP_PLANE(node->planenum)->normal;
  dot = Vec3Dot(plane, side);

  if ( dot > COPLANAR_DOT && (float)fabsf(side[3] - plane[3]) < COPLANAR_DIST )
  {
    MarkCullGroupCells_r(winding, side, sideData, node->children[0]);
  }
  else if ( dot < -COPLANAR_DOT && (float)fabsf(plane[3] + side[3]) < COPLANAR_DIST )
  {
    MarkCullGroupCells_r(winding, side, sideData, node->children[1]);
  }
  else
  {
    ClipWindingEpsilon(winding, plane, plane[3], ON_EPSILON, &front, &back, 0);
    MarkCullGroupCells_r(front, side, sideData, node->children[0]);
    MarkCullGroupCells_r(back, side, sideData, node->children[1]);
    FreeWinding(winding);
  }
  #undef COPLANAR_DOT
  #undef COPLANAR_DIST
}


static void CopyVertexToDrawVert(BspDrawVert_t *dst, const DrawVert_t *src)
{
  VectorCopy(src->xyz, dst->xyz);
  VectorCopy(src->smoothNormal, dst->normal);
  dst->texCoord[0] = src->uv[0];
  dst->texCoord[1] = src->uv[1];
  dst->lmapCoord[0] = src->lmUv[0];
  dst->lmapCoord[1] = src->lmUv[1];
  *(int *)dst->color = src->color;
}


/*
================
CanMergeVerts

Checks if two vertices can be merged based on position, normal, UV, color, texvec.
Originally __usercall (ECX=current_vertex, EDI=compare_vertex, EAX=compare_tri),
now takes all params on stack. Caller (MergeDuplicateVerts) pushes the extra 3.
================
*/

static char CanMergeVerts( BspDrawVert_t *cmp, BspDrawVert_t *cur, TriRecord_t *cmpTri, TriRecord_t *curTri, int flags )
{
  unsigned char *curColor = (unsigned char *)&cur->color;
  unsigned char *cmpColor = (unsigned char *)&cmp->color;

  /* position must be within epsilon */
  if ( !Vec3Equal(cmp->xyz, cur->xyz) )
    return 0;

  /* normals must be nearly parallel */
  if ( Vec3Dot(cmp->normal, cur->normal) < MERGE_NORMAL_THRESHOLD )
    return 0;

  /* UV distance scaled by texture dimensions must be small.
     Original keeps du/dv at 80-bit FPU precision (never stores to float).
     scaledDu is stored as float (var_8), scaledDv stays at 80-bit. */
  {
    vec2_t delta;
    delta[0] = cmp->texCoord[0] - cur->texCoord[0];
    delta[1] = cmp->texCoord[1] - cur->texCoord[1];
    delta[0] *= (float)cmpTri->si->autoTexScaleW;
    delta[1] *= (float)cmpTri->si->autoTexScaleH;
    if ( Vec2Multiply(delta) > MERGE_UV_THRESHOLD )
      return 0;
  }

  if ( flags != LMAP_ALL_STYLES )
  {
    vec2_t delta;
    delta[0] = cmp->lmapCoord[0] - cur->lmapCoord[0];
    delta[1] = cmp->lmapCoord[1] - cur->lmapCoord[1];
    delta[0] *= LIGHTMAP_SIZE;
    delta[1] *= LIGHTMAP_SIZE;
    if ( Vec2Multiply(delta) > MERGE_UV_THRESHOLD )
      return 0;
  }

  /* color must be identical */
  if ( cmpColor[0] != curColor[0] ) return 0;
  if ( cmpColor[1] != curColor[1] ) return 0;
  if ( cmpColor[2] != curColor[2] ) return 0;
  if ( cmpColor[3] != curColor[3] ) return 0;

  /* texture vectors must point the same direction (skip if same triangle) */
  if ( cmpTri != curTri )
  {
    if ( Vec3Dot(cmpTri->texVecS, curTri->texVecS) <= 0.0f || Vec3Dot(cmpTri->texVecT, curTri->texVecT) <= 0.0f )
    {
      trisStats.unmergeableTexVerts++;
      return 0;
    }
  }

  return 1;
}


/*
================
EmitDrawVert

Emits a draw vertex to the global array, reorders fields.
================
*/
static int EmitDrawVert(TriSoup_t *soup, shaderInfo_t *si, DrawVert_t *src)
{
  BspDrawVert_t tmp;

  CopyVertexToDrawVert(&tmp, src);

  if ( numDrawVerts == MAX_MAP_DRAW_VERTS )
    Error("MAX_MAP_DRAW_VERTS (%i) exceeded\n", MAX_MAP_DRAW_VERTS);

  soup->vertCount++;
  bspVertices[soup->firstVert + soup->vertCount - 1] = tmp;
  return soup->vertCount - 1;
}


/*
================
MatchVertWithUVOffset

Checks vertex match within tolerances, outputs integer UV offsets
================
*/
static bool MatchVertWithUVOffset( BspDrawVert_t *dvA, BspDrawVert_t *dvB, shaderInfo_t *material, int flags, int *outUOffset, int *outVOffset )
{
  unsigned char *colA = (unsigned char *)&dvA->color;
  unsigned char *colB = (unsigned char *)&dvB->color;
  vec2_t delta;

  if ( !Vec3Equal(dvA->xyz, dvB->xyz) )
    return 0;
  if ( Vec3Dot(dvA->normal, dvB->normal) < MERGE_NORMAL_THRESHOLD )
    return 0;

  /* lightmap coordinates must be the same luxel, unless there is no lightmap */
  if ( flags != 31 )
  {
    delta[0] = dvB->lmapCoord[0] - dvA->lmapCoord[0];
    delta[1] = dvB->lmapCoord[1] - dvA->lmapCoord[1];
    delta[0] = delta[0] * LIGHTMAP_SIZE;
    delta[1] = delta[1] * LIGHTMAP_SIZE;
    if ( Vec2Multiply(delta) > MERGE_UV_THRESHOLD )
      return 0;
  }

  if ( colA[0] != colB[0] || colA[1] != colB[1] || colA[2] != colB[2] || colA[3] != colB[3] )
    return 0;

  /* texture coordinates must match after a whole number of tiles */
  *outUOffset = I_fround(dvB->texCoord[0] - dvA->texCoord[0]);
  *outVOffset = I_fround(dvB->texCoord[1] - dvA->texCoord[1]);
  delta[0] = dvB->texCoord[0] - dvA->texCoord[0];
  delta[1] = dvB->texCoord[1] - dvA->texCoord[1];
  delta[0] -= *outUOffset;
  delta[1] -= *outVOffset;
  delta[0] *= material->autoTexScaleW;
  delta[1] *= material->autoTexScaleH;
  if ( Vec2Multiply(delta) > MERGE_UV_THRESHOLD )
    return false;
  return true;
}


/*
================
CheckTriangleUVCompatibility

Checks if two triangles have consistent UV offsets at shared vertices
================
*/
static char CheckTriangleUVCompatibility( unsigned short *idx, int triOffset1, BspDrawVert_t *verts, shaderInfo_t *material, int flags, int triOffset2, int *outUOffset, int *outVOffset )
{
  int i, j;
  int tempU, tempV;
  char foundMatch = 0;

  /* for each shared vertex between tri2 and tri1, verify UV offset consistency */
  for ( i = 0; i < 3; i++ )
  {
    BspDrawVert_t *v2 = &verts[idx[triOffset2 + i]];

    for ( j = 0; j < 3; j++ )
    {
      BspDrawVert_t *v1 = &verts[idx[triOffset1 + j]];

      if ( v2->xyz[0] != v1->xyz[0] || v2->xyz[1] != v1->xyz[1] || v2->xyz[2] != v1->xyz[2] )
        continue;

      /* shared vertex — check UV offset */
      if ( !MatchVertWithUVOffset(v2, v1, material, flags, &tempU, &tempV) )
        return 0;

      if ( foundMatch )
      {
        if ( outUOffset[0] != tempU || outVOffset[0] != tempV )
          return 0;
      }
      else
      {
        outUOffset[0] = tempU;
        outVOffset[0] = tempV;
        foundMatch = 1;
      }
    }
  }
  return 1;
}


/*
================
FindTriangleNeighbors

Finds adjacent triangles sharing edges
================
*/
static void FindTriangleNeighbors( BspDrawVert_t *verts, int numVerts, unsigned short *idx, int indexCount, int *neighbors )
{
  int i, j, a, aPrev, b, bPrev;

  memset(neighbors, -1, sizeof(neighbors[0]) * indexCount);

  /* edge a runs from corner aPrev to corner a; a shared edge has opposite winding */
  for ( i = 3; i < indexCount; i += 3 )
  {
    for ( j = 0; j < i; j += 3 )
    {
      aPrev = 2;
      for ( a = 0; a < 3; a++ )
      {
        bPrev = 2;
        for ( b = 0; b < 3; b++ )
        {
          if ( Vec3Compare(verts[idx[i + aPrev]].xyz, verts[idx[j + b]].xyz)
            && Vec3Compare(verts[idx[i + a]].xyz, verts[idx[j + bPrev]].xyz) )
          {
            neighbors[i + aPrev] = j;
            neighbors[j + bPrev] = i;
            goto nextTriangle;
          }
          bPrev = b;
        }
        aPrev = a;
      }
      nextTriangle:;
    }
  }
}


/*
================
AdjustTriangleUVs_r

Recursively adjusts UVs for consistency across shared edges
================
*/
void AdjustTriangleUVs_r( BspDrawVert_t *verts, unsigned short *idx, shaderInfo_t *material, int flags, int *neighbors, int i, char *visited )
{
  int edge, corner, neighbor;
  int uOffset, vOffset;

#line 2853
  Assert( i % 3 == 0 );
  visited[i] = 1;

  for ( edge = 0; edge < 3; edge++ )
  {
    neighbor = neighbors[i + edge];
    if ( neighbor >= 0 && !visited[neighbor]
      && CheckTriangleUVCompatibility(idx, neighbor, verts, material, flags, i, &uOffset, &vOffset) )
    {
      for ( corner = 0; corner < 3; corner++ )
      {
        verts[idx[neighbor + corner]].texCoord[0] -= uOffset;
        verts[idx[neighbor + corner]].texCoord[1] -= vOffset;
      }
      AdjustTriangleUVs_r(verts, idx, material, flags, neighbors, neighbor, visited);
    }
  }
}


/*
================
StitchTriangleUVs

Finds triangle neighbors and stitches UVs across shared edges
================
*/
static void StitchTriangleUVs( BspDrawVert_t *verts, int numVerts, unsigned short *idx, int indexCount, shaderInfo_t *material, int flags )
{
  int i;
  int *neighbors = new int[indexCount];
  char *visited = new char[indexCount];

  FindTriangleNeighbors(verts, numVerts, idx, indexCount, neighbors);
  memset(visited, 0, indexCount);

  /* walk each connected component of the triangle graph */
  for ( i = 0; i < indexCount; i += 3 )
  {
    if ( !visited[i] )
      AdjustTriangleUVs_r(verts, idx, material, flags, neighbors, i, visited);
  }

  delete [] visited;
  delete [] neighbors;
}


/*
================
CenterTextureCoordinates

Centers UV coordinates around origin for numerical stability
================
*/

/* BSP vertices are 68 bytes (17 floats). UV at float offsets 7 and 8. */
#define BSP_VERT_FLOATS 17
#define BSP_UV_U 7
#define BSP_UV_V 8

static void CenterTextureCoordinates(BspDrawVert_t *verts, int numVerts)
{
  float mins[2], maxs[2];
  int i;

  /* find min/max UV bounds */
  mins[0] = maxs[0] = verts[0].texCoord[0];
  mins[1] = maxs[1] = verts[0].texCoord[1];

  for ( i = 1; i < numVerts; i++ )
  {
    if ( mins[0] > verts[i].texCoord[0] )
      mins[0] = verts[i].texCoord[0];
    else if ( maxs[0] < verts[i].texCoord[0] )
      maxs[0] = verts[i].texCoord[0];

    if ( mins[1] > verts[i].texCoord[1] )
      mins[1] = verts[i].texCoord[1];
    else if ( maxs[1] < verts[i].texCoord[1] )
      maxs[1] = verts[i].texCoord[1];
  }

  /* compute center and snap to integer boundary */
  mins[0] = (float)I_ffloor((mins[0] + maxs[0]) * 0.5f);
  mins[1] = (float)I_ffloor((mins[1] + maxs[1]) * 0.5f);

  /* shift all UVs by the offset */
  for ( i = 0; i < numVerts; i++ )
  {
    verts[i].texCoord[0] = verts[i].texCoord[0] - mins[0];
    verts[i].texCoord[1] = verts[i].texCoord[1] - mins[1];
  }
}


#undef BSP_VERT_FLOATS
#undef BSP_UV_U
#undef BSP_UV_V

/*
================
MergeDuplicateVerts

Merges duplicate vertices and remaps indices via CanMergeVerts.
Originally __usercall, converted to C in session 224.
triSurfMap[] maps each vertex slot to its triSurf index.
================
*/
#define MAX_MERGE_VERTS 0x20000

static int MergeDuplicateVerts( BspDrawVert_t *verts, int numVerts, unsigned short *indices, int numIndices, TriRecord_t *triRecs, int flags )
{
  int triMap[MAX_MERGE_VERTS];  /* triangle of each vertex */
  unsigned short cur, cmp, tri;
  int i;

  if ( (unsigned int)numVerts > MAX_MERGE_VERTS )
    Error("MergeDuplicateVerts: %i vertices > %i\n", numVerts, MAX_MERGE_VERTS);

  for ( cur = 0, tri = 0; cur < numVerts; cur += 3, tri++ )
  {
    triMap[cur] = tri;
    triMap[cur + 1] = tri;
    triMap[cur + 2] = tri;
  }

  for ( cur = 1; cur < numVerts; )
  {
    for ( cmp = 0; cmp < cur; cmp++ )
    {
      if ( CanMergeVerts(&verts[cmp], &verts[cur], &triRecs[triMap[cmp]], &triRecs[triMap[cur]], flags) )
      {
        numVerts--;
        verts[cur] = verts[numVerts];
        triMap[cur] = triMap[numVerts];
        for ( i = 0; i < numIndices; i++ )
        {
          if ( indices[i] == cur )
            indices[i] = cmp;
          else if ( indices[i] == numVerts )
            indices[i] = cur;
        }
        goto next;
      }
    }
    cur++;
    next:;
  }

  return numVerts;
}


#undef MAX_MERGE_VERTS

/*
================
TriEdgesShareVerts

Checks if two triangles share an edge (two matching vertex positions)
================
*/
/* 0x430b70 */
static int Tris_FinishGroupVerts( BspDrawVert_t *verts, int numVerts, unsigned short *indices, int numIndices, TriRecord_t *triRecs, int flags )
{
  if ( !triRecs->si->globalTexture )
  {
    StitchTriangleUVs(verts, numVerts, indices, numIndices, triRecs->si, flags);
    CenterTextureCoordinates(verts, numVerts);
  }
  return MergeDuplicateVerts(verts, numVerts, indices, numIndices, triRecs, flags);
}


static bool TriEdgesShareVerts( TriSoup_t *ts, int triIdx1, int triIdx2 )
{
  BspDrawVert_t *verts = &bspVertices[ts->firstVert];
  unsigned short *idx = &drawIndexes[ts->firstIndex];
  int a, aPrev, b, bPrev;

  aPrev = 2;
  for ( a = 0; a < 3; a++ )
  {
    bPrev = 2;
    for ( b = 0; b < 3; b++ )
    {
      if ( Vec3Compare(verts[idx[triIdx1 + aPrev]].xyz, verts[idx[triIdx2 + b]].xyz)
        && Vec3Compare(verts[idx[triIdx1 + a]].xyz, verts[idx[triIdx2 + bPrev]].xyz) )
        return true;
      bPrev = b;
    }
    aPrev = a;
  }
  return false;
}


/* 0x430cf0 */
static void Tris_RenumberTriGroup( short *groupIds, int count, short from, short to )
{
  int i;

  for ( i = 0; i < count; i++ )
  {
    if ( groupIds[i] == from )
      groupIds[i] = to;
  }
}


/*
================
CountTriGroups

Assigns group IDs to triangles based on shared edges
================
*/
static int CountTriGroups( TriSoup_t *ts, short *groupIds )
{
  int i, j, nextGroupId, numGroups;

  nextGroupId = 1;
  numGroups = 0;

  for ( i = 0; i < ts->indexCount / 3; i++ )
  {
    groupIds[i] = 0;

    for ( j = 0; j < i; j++ )
    {
      if ( groupIds[i] != groupIds[j] && TriEdgesShareVerts(ts, i * 3, j * 3) )
      {
        if ( groupIds[i] )
        {
          Tris_RenumberTriGroup(groupIds, i, groupIds[i], groupIds[j]);
          numGroups--;
        }
        groupIds[i] = groupIds[j];
      }
    }

    if ( !groupIds[i] )
    {
      groupIds[i] = nextGroupId++;
      numGroups++;
    }
  }
  return numGroups;
}


/*
================
GroupTriangles

Partitions triangles into groups by shared edges, emits sub-soups
================
*/
char GroupTriangles( TriSoup_t *soup )
{
  short *groupIds;
  BspDrawVert_t *savedVerts;
  unsigned short *savedIndices;
  unsigned short *indexMap;
  TriSoup_t subSoup;
  int groupCount, indexCount, groupId, tri, corner, vertIndex;

  groupIds = new short[soup->indexCount / 3];
  groupCount = CountTriGroups(soup, groupIds);
#line 3084
  Assert( groupCount >= 1 );

  if ( groupCount == 1 )
  {
    delete [] groupIds;
    return 0;
  }

  savedVerts = new BspDrawVert_t[soup->vertCount];
  memcpy(savedVerts, &bspVertices[soup->firstVert], sizeof(BspDrawVert_t) * soup->vertCount);
  savedIndices = new unsigned short[soup->indexCount];
  memcpy(savedIndices, &drawIndexes[soup->firstIndex], sizeof(unsigned short) * soup->indexCount);
  indexMap = new unsigned short[soup->indexCount];

  indexCount = soup->indexCount;
  groupId = 0;
  while ( groupCount )
  {
    subSoup.materialSort = soup->materialSort;
    subSoup.lightmapSort = soup->lightmapSort;
    subSoup.firstIndex = numDrawIndexes;
    subSoup.indexCount = 0;
    subSoup.firstVert = numDrawVerts;
    subSoup.vertCount = 0;
    memset(indexMap, -1, sizeof(unsigned short) * indexCount);

    while ( !subSoup.indexCount )
    {
      groupId++;
      for ( tri = 0; tri < indexCount / 3; tri++ )
      {
        if ( groupIds[tri] != groupId )
          continue;

        for ( corner = 0; corner < 3; corner++ )
        {
          vertIndex = savedIndices[tri * 3 + corner];
          if ( indexMap[vertIndex] >= subSoup.indexCount )
          {
            bspVertices[subSoup.firstVert + subSoup.vertCount] = savedVerts[vertIndex];
            indexMap[vertIndex] = subSoup.vertCount;
#line 3125
            AssertVar( indexMap[vertIndex] == subSoup.vertCount, subSoup.vertCount, "%i" );
            subSoup.vertCount++;
          }
          drawIndexes[subSoup.firstIndex + subSoup.indexCount] = indexMap[vertIndex];
          subSoup.indexCount++;
        }
      }
    }

    groupCount--;
    PartitionTriSoupRecursive(&subSoup, 0);
  }

  delete [] indexMap;
  delete [] savedIndices;
  delete [] savedVerts;
  delete [] groupIds;
  return 1;
}


/*
================
ClassifyTriVertsByAxis

Classifies tri vertices as below/above split plane on given axis
================
*/
static void ClassifyTriVertsByAxis( TriSoup_t *soup, int axis, float splitValue, unsigned char *isLess, unsigned char *isGreater )
{
  int i, corner, vertIndex;
  int count[2];
  BspDrawVert_t *vert;
  unsigned char areAnyLess, areAnyGreater;

  memset(isLess, 0, soup->vertCount);
  memset(isGreater, 0, soup->vertCount);
  count[0] = 0;
  count[1] = 0;

  for ( i = 0; i < soup->indexCount; i += 3 )
  {
    areAnyLess = 0;
    areAnyGreater = 0;
    for ( corner = 0; corner < 3; corner++ )
    {
      vertIndex = drawIndexes[soup->firstIndex + i + corner];
#line 3168
      AssertVar( vertIndex >= 0 && vertIndex < soup->vertCount, vertIndex, "%i" );
      vert = &bspVertices[soup->firstVert + vertIndex];
      if ( vert->xyz[axis] < splitValue - 0.001f )
        areAnyLess = 1;
      else if ( vert->xyz[axis] > splitValue + 0.001f )
        areAnyGreater = 1;
    }

    if ( !areAnyLess && !areAnyGreater )
    {
      if ( count[0] < count[1] )
      {
        areAnyLess = 1;
        areAnyGreater = 0;
      }
      else
      {
        areAnyLess = 0;
        areAnyGreater = 1;
      }
    }

    count[0] += areAnyLess;
    count[1] += areAnyGreater;

    for ( corner = 0; corner < 3; corner++ )
    {
      isLess[drawIndexes[soup->firstIndex + i + corner]] |= areAnyLess;
      isGreater[drawIndexes[soup->firstIndex + i + corner]] |= areAnyGreater;
    }
  }
}


/* 0x431310 */
static unsigned short Tris_MapSplitVert( unsigned short vertIndex, int side, unsigned short **vertMap, BspDrawVert_t *srcVerts, BspDrawVert_t **dstVerts, int *vertCounts )
{
  if ( vertMap[side][vertIndex] >= vertCounts[side] )
  {
    vertMap[side][vertIndex] = vertCounts[side];
    dstVerts[side][vertCounts[side]] = srcVerts[vertIndex];
    vertCounts[side]++;
  }
  return vertMap[side][vertIndex];
}


/*
================
SplitTrisByClassification

Splits tris into below/above sets by vertex classification
================
*/
static void SplitTrisByClassification( int *vertCounts, TriSoup_t *ts, unsigned char *isLess, unsigned char *isGreater, unsigned short **vertMap, unsigned short **indexBufs, int *indexCounts, BspDrawVert_t **dstVerts )
{
  BspDrawVert_t *srcVerts;
  int i, corner;
  unsigned char areAllLess, areAllGreater;
  unsigned short newIndex;

  srcVerts = &bspVertices[ts->firstVert];
  if ( !dstVerts )
  {
    vertCounts[0] = ts->vertCount;
    vertCounts[1] = ts->vertCount;
  }
  indexCounts[0] = 0;
  indexCounts[1] = 0;

  for ( i = 0; i < ts->indexCount; i += 3 )
  {
    areAllLess = 1;
    areAllGreater = 1;
    for ( corner = 0; corner < 3; corner++ )
    {
      if ( !isLess[drawIndexes[ts->firstIndex + i + corner]] )
        areAllLess = 0;
      if ( !isGreater[drawIndexes[ts->firstIndex + i + corner]] )
        areAllGreater = 0;
    }

#line 3245
    Assert( areAllLess || areAllGreater );
    if ( areAllLess && areAllGreater && indexCounts[0] < indexCounts[1] )
      areAllGreater = 0;

    for ( corner = 0; corner < 3; corner++ )
    {
      newIndex = drawIndexes[ts->firstIndex + i + corner];
      if ( dstVerts )
        newIndex = Tris_MapSplitVert(newIndex, areAllGreater, vertMap, srcVerts, dstVerts, vertCounts);
      indexBufs[areAllGreater][indexCounts[areAllGreater]] = newIndex;
      indexCounts[areAllGreater]++;
    }
  }
}


/*
================
SplitSoupOnAxis

Splits triangle soup along an axis at splitValue,
partitions each half recursively
================
*/
char SplitSoupOnAxis( TriSoup_t *soup, int axis, float splitValue )
{
  int i;
  bool shouldCopyVerts;
  char result;

  TriSoup_t subSoup;

  /* per-side buffers: [0]=below, [1]=above */
  BspDrawVert_t *vertBufs[2];
  unsigned short *indexBufs[2], *vertRemaps[2];
  int indexCounts[2], vertCount[2];
  unsigned char *belowFlags, *aboveFlags;

  memset(indexCounts, 0, sizeof(indexCounts));
  memset(vertCount, 0, sizeof(vertCount));

  /* allocate per-side buffers */
  for ( i = 0; i < 2; i++ )
  {
    vertBufs[i] = (BspDrawVert_t *)operator new(sizeof(BspDrawVert_t) * soup->vertCount);
    indexBufs[i] = (unsigned short *)operator new(sizeof(unsigned short) * soup->indexCount);
    vertRemaps[i] = (unsigned short *)operator new(sizeof(unsigned short) * soup->vertCount);
  }
  belowFlags = (unsigned char *)operator new(soup->vertCount);
  aboveFlags = (unsigned char *)operator new(soup->vertCount);

  /* classify and split */
  ClassifyTriVertsByAxis(soup, axis, splitValue, belowFlags, aboveFlags);
  memset(vertRemaps[0], 0xFF, sizeof(unsigned short) * soup->vertCount);
  memset(vertRemaps[1], 0xFF, sizeof(unsigned short) * soup->vertCount);
  vertCount[0] = 0;
  vertCount[1] = 0;
  #define SPLIT_COPY_VERT_THRESHOLD 5450
  shouldCopyVerts = soup->vertCount > SPLIT_COPY_VERT_THRESHOLD;
  SplitTrisByClassification(vertCount, soup, belowFlags, aboveFlags, vertRemaps, indexBufs, indexCounts, shouldCopyVerts ? vertBufs : NULL);

  result = indexCounts[0] && indexCounts[1];
  if ( result )
  {
#line 3301
    Assert( vertCount[0] );
    Assert( vertCount[1] );
    Assert( vertCount[0] + vertCount[1] >= soup->vertCount );

    subSoup.materialSort = soup->materialSort;
    subSoup.lightmapSort = soup->lightmapSort;

    /* emit each half as a sub-soup */
    for ( i = 0; i < 2; i++ )
    {
      if ( shouldCopyVerts )
      {
        subSoup.firstVert = numDrawVerts;
        subSoup.vertCount = vertCount[i];
        memcpy(&bspVertices[numDrawVerts], vertBufs[i], sizeof(BspDrawVert_t) * subSoup.vertCount);
      }
      else
      {
        subSoup.firstVert = soup->firstVert;
        subSoup.vertCount = soup->vertCount;
      }
      subSoup.firstIndex = numDrawIndexes;
      subSoup.indexCount = indexCounts[i];
      memcpy(&drawIndexes[subSoup.firstIndex], indexBufs[i], sizeof(unsigned short) * subSoup.indexCount);
      PartitionTriSoupRecursive(&subSoup, 0);
#line 3324
      AssertFatal( numDrawVerts >= subSoup.firstVert + subSoup.vertCount );
      AssertFatal( numDrawIndexes == subSoup.firstIndex + subSoup.indexCount );
    }
  }

  /* free all buffers */
  operator delete(aboveFlags);
  operator delete(belowFlags);
  for ( i = 1; i >= 0; i-- )
  {
    operator delete(vertRemaps[i]);
    operator delete(indexBufs[i]);
    operator delete(vertBufs[i]);
  }
  return result;
  #undef SPLIT_COPY_VERT_THRESHOLD
}


/*
================
EmitTriSoupRecord

Emits a triangle soup record to BSP arrays,
validates vertex and index counts
================
*/
static void EmitTriSoupRecord(TriSoup_t *soup)
{
  DiskTriangleSoup *tris;

#line 3346
  Assert( soup->vertCount );
#line 3347
  Assert( soup->indexCount );
  if ( numTriangleSurfaces == MAX_MAP_TRISOUPS )
    Error("MAX_MAP_TRIANGLE_SURFS");
  if ( numDrawIndexes + soup->indexCount > MAX_MAP_DRAW_INDEXES )
    Error("MAX_MAP_DRAW_INDICES");

  tris = &diskTriangleSoups[numTriangleSurfaces++];
  tris->materialIndex = soup->materialSort;
  tris->lightmapIndex = soup->lightmapSort;
  tris->firstVertex = soup->firstVert;
  tris->vertexCount = (unsigned short)soup->vertCount;
  tris->indexCount = (unsigned short)soup->indexCount;

#line 3361
  AssertVar( tris->vertexCount == soup->vertCount, soup->vertCount, "%i" );
#line 3362
  AssertVar( tris->indexCount == soup->indexCount, soup->indexCount, "%i" );

  tris->firstIndex = soup->firstIndex;

#line 3365
  Assert( tris->vertexCount == soup->vertCount );
#line 3366
  Assert( tris->indexCount == soup->indexCount );

  numDrawIndexes += tris->indexCount;
#line 3369
  AssertFatal( numDrawVerts == tris->firstVertex || numDrawVerts == tris->firstVertex + tris->vertexCount );
  numDrawVerts = tris->firstVertex + tris->vertexCount;

  if ( numDrawVerts > MAX_MAP_DRAW_VERTS )
    Error("MAX_MAP_DRAW_VERTS (%i) exceeded\n", MAX_MAP_DRAW_VERTS);
}


/*
================
PartitionTriSoupRecursive

Recursively partitions triangle soup by longest axis,
emits record when small enough
================
*/
void PartitionTriSoupRecursive(TriSoup_t *ts, char tryGroupSplit)
{
  #define MAX_SOUP_VERTS   5450
  #define MAX_SOUP_INDICES 384
  #define MAX_SOUP_INDICES_HARD 32704
  int i, axis0, axis1, axis2;
  vec3_t mins, maxs, extents;

  if ( ts->vertCount <= MAX_SOUP_VERTS && ts->indexCount <= MAX_SOUP_INDICES )
  { EmitTriSoupRecord(ts); return; }

  if ( tryGroupSplit && GroupTriangles(ts) )
    return;

  /* compute bounds and extents */
  ClearBounds(mins, maxs);
  for ( i = 0; i < ts->indexCount; i++ )
    AddPointToBounds(bspVertices[ts->firstVert + (unsigned short)drawIndexes[i + ts->firstIndex]].xyz, mins, maxs);
  VectorSubtract(maxs, mins, extents);

  /* find longest axis and try splitting on it first */
  axis0 = 0;
  if ( extents[0] < extents[1] )
    axis0 = 1;
  if ( extents[axis0] < extents[2] )
    axis0 = 2;
  if ( SplitSoupOnAxis(ts, axis0, (mins[axis0] + maxs[axis0]) * 0.5f) )
    return;

  /* order remaining two axes by extent and try splitting */
  axis1 = (~axis0) & 1;
  axis2 = (~axis0) & 2;
  if ( extents[axis1] < extents[axis2] )
  {
    axis1 ^= axis2;
    axis2 ^= axis1;
    axis1 ^= axis2;
  }
  if ( SplitSoupOnAxis(ts, axis1, (mins[axis1] + maxs[axis1]) * 0.5f) )
    return;
  if ( SplitSoupOnAxis(ts, axis2, (mins[axis2] + maxs[axis2]) * 0.5f) )
    return;

  if ( ts->vertCount > MAX_SOUP_VERTS || ts->indexCount > MAX_SOUP_INDICES_HARD )
    Error("couldn't partition large draw surface on any axis");
  EmitTriSoupRecord(ts);
  #undef MAX_SOUP_VERTS
  #undef MAX_SOUP_INDICES
  #undef MAX_SOUP_INDICES_HARD
}


/*
================
EmitTriangleSoup

Emits triangles as draw verts, stitches UVs,
merges duplicates, generates tangents, then partitions
================
*/
void EmitTriangleSoup(TriRecord_t *triRecs, int triCount, tree_t *bspTree)
{
  int i, j;
  TriRecord_t *firstRec;
  TangentSources_t tangentData;
  TriSoup_t soup;
  float plane[4];

  tangentData.posStride = sizeof(BspDrawVert_t);
  tangentData.normalStride = sizeof(BspDrawVert_t);
  tangentData.uvStride = sizeof(BspDrawVert_t);
  tangentData.tangentStride = sizeof(BspDrawVert_t);
  tangentData.bitangentStride = sizeof(BspDrawVert_t);

  for ( i = 0; i < triCount; i = j )
  {
    firstRec = &triRecs[i];
    soup.materialSort = EmitMaterial(firstRec->si->name, firstRec->si->contentFlags);
    soup.lightmapSort = (unsigned short)firstRec->lightStyle;
    soup.firstVert = numDrawVerts;
    soup.vertCount = 0;
    soup.firstIndex = numDrawIndexes;
    soup.indexCount = 0;

    for ( j = i; j < triCount && triRecs[j].triGroupId == firstRec->triGroupId; j++ )
    {
      drawIndexes[soup.firstIndex + soup.indexCount] = EmitDrawVert(&soup, triRecs[j].si, &DRAW_VERT(triRecs[j].vertIdx[0]));
      soup.indexCount++;
      drawIndexes[soup.firstIndex + soup.indexCount] = EmitDrawVert(&soup, triRecs[j].si, &DRAW_VERT(triRecs[j].vertIdx[1]));
      soup.indexCount++;
      drawIndexes[soup.firstIndex + soup.indexCount] = EmitDrawVert(&soup, triRecs[j].si, &DRAW_VERT(triRecs[j].vertIdx[2]));
      soup.indexCount++;

      if ( !entity_num && firstRec->cullGroupIndex >= 0 )
      {
        winding_t *w = AllocWinding(3);
        w->numpoints = 3;
        VectorCopy(DRAW_VERT(triRecs[j].vertIdx[0]).xyz, w->p[0]);
        VectorCopy(DRAW_VERT(triRecs[j].vertIdx[1]).xyz, w->p[1]);
        VectorCopy(DRAW_VERT(triRecs[j].vertIdx[2]).xyz, w->p[2]);
        AddPointToBounds(w->p[0], cullGroups[firstRec->cullGroupIndex].mins, cullGroups[firstRec->cullGroupIndex].maxs);
        AddPointToBounds(w->p[1], cullGroups[firstRec->cullGroupIndex].mins, cullGroups[firstRec->cullGroupIndex].maxs);
        AddPointToBounds(w->p[2], cullGroups[firstRec->cullGroupIndex].mins, cullGroups[firstRec->cullGroupIndex].maxs);
        PlaneFromPoints(plane, w->p[0], w->p[1], w->p[2]);
        MarkCullGroupCells_r(w, plane, &triRecs[j], bspTree->headnode);
      }
    }
#line 3490
    Assert( soup.vertCount > 0 );

    soup.vertCount = Tris_FinishGroupVerts(&bspVertices[soup.firstVert], soup.vertCount, &drawIndexes[soup.firstIndex], soup.indexCount, firstRec, firstRec->lightStyle);
#line 3492
    Assert( soup.vertCount > 0 );

    tangentData.pos       = (char *)bspVertices[soup.firstVert].xyz;
    tangentData.normal    = (char *)bspVertices[soup.firstVert].normal;
    tangentData.uv        = (char *)bspVertices[soup.firstVert].texCoord;
    tangentData.tangent   = (char *)bspVertices[soup.firstVert].tangent;
    tangentData.bitangent = (char *)bspVertices[soup.firstVert].binormal;
    TangentSpaceGenerate(&tangentData, soup.vertCount, &drawIndexes[soup.firstIndex], soup.indexCount);

    PartitionTriSoupRecursive(&soup, 1);
  }
}


/*
================
BuildTriSoupAABBTree

Builds AABB tree for triangle soups,
copies tree nodes to global array
================
*/
void BuildTriSoupAABBTree(DiskGfxAabbTree *tree)
{
  /* aabbBuilderNode_t */
  typedef struct aabbBuilderNode_s {
      int firstTriSoup; /* [0]  first trisoup index */
      int triSoupCount; /* [4]  number of trisoups */
      int _pad;         /* [8]  padding */
      int childIndex;   /* [12] child node index */
  } aabbBuilderNode_t;
  int i, j, treeNodeCount;
  vec3_t boundsBuf[2][MAX_MAP_TRISOUPS];
  AabbTreeBuilder_t tb;

  if ( tree->surfaceCount <= 16 )
  {
    tree->childCount = 0;
#line 3521
    Assert( tree == &daabbtrees[numAABBTrees] );
    numAABBTrees++;
    return;
  }

  /* set up tree builder */
  tb.itemData = &diskTriangleSoups[tree->firstSurface];
  tb.itemCount = tree->surfaceCount;
  tb.itemStride = sizeof(diskTriangleSoups[0]);
  tb.hasBoundsData = 0;
  if ( (unsigned int)tree->surfaceCount <= MAX_MAP_TRISOUPS )
  {
    tb.itemMins = (float *)boundsBuf[0];
    tb.itemMaxs = (float *)boundsBuf[1];
  }
  else
  {
    tb.itemMins = (float *)operator new(sizeof(vec3_t) * tree->surfaceCount);
    tb.itemMaxs = (float *)operator new(sizeof(vec3_t) * tree->surfaceCount);
  }
  tb.nodes = (AabbTreeNode_t *)operator new(sizeof(aabbBuilderNode_t) * MAX_MAP_AABBTREES);
  tb.maxNodes = MAX_MAP_AABBTREES;
  tb.minPartitionSize = TRISOUP_AABB_MIN_PARTITION;
  tb.minLeafItems = TRISOUP_AABB_MIN_LEAF;

  /* compute per-soup bounding boxes */
  for ( i = 0; i < tree->surfaceCount; i++ )
  {
    DiskTriangleSoup *soup = &diskTriangleSoups[tree->firstSurface + i];
    ClearBounds(tb.itemMins + i * 3, tb.itemMaxs + i * 3);
    for ( j = 0; j < soup->vertexCount; j++ )
      AddPointToBounds(bspVertices[soup->firstVertex + j].xyz, tb.itemMins + i * 3, tb.itemMaxs + i * 3);
  }

  treeNodeCount = AabbBuildTree(&tb);
  if ( numAABBTrees + treeNodeCount > MAX_MAP_AABBTREES )
    Error("MAX_MAP_AABB_TREES (%i) exceeded\n", MAX_MAP_AABBTREES);

  /* copy tree nodes to global array */
  { aabbBuilderNode_t *src = (aabbBuilderNode_t *)tb.nodes;
  for ( i = 0; i < treeNodeCount; i++, src++ )
  {
    daabbtrees[numAABBTrees].firstSurface = tree->firstSurface + src->firstTriSoup;
    daabbtrees[numAABBTrees].surfaceCount = src->triSoupCount;
    daabbtrees[numAABBTrees].childCount = src->childIndex;
    numAABBTrees++;
  } }

  operator delete(tb.nodes);
  if ( tb.itemMins != (float *)boundsBuf[0] )
  {
    operator delete(tb.itemMins);
    operator delete(tb.itemMaxs);
  }
}


/*
================
Tris_AddNoDrawShadowTris

Adds shadow triangles for nodraw surfaces
that cast shadows
================
*/
static void Tris_AddNoDrawShadowTris( TriRecord_t *triData, int triCount )
{
  int shadowType, i;

  shadowType = ShouldCastShadow(triData->si);
  if ( !shadowType )
    return;

  for ( i = 0; i < triCount; i++ )
  {
    float *v[3];
    v[0] = DRAW_VERT(triData->vertIdx[0]).xyz;
    v[1] = DRAW_VERT(triData->vertIdx[1]).xyz;
    v[2] = DRAW_VERT(triData->vertIdx[2]).xyz;
    AddShadowTri(shadowType, v[0], v[1], v[2]);
    triData++;
  }
}


/*
================
Tris_EmitTriangles

Sorts triangles by material, groups adjacent tris,
emits triangle soups, and builds AABB trees
================
*/
void Tris_EmitTriangles(tree_t *bspTree, int *indexMap)
{
  int i, j, batchSize, numGroups;
  int curBrushModel, curCullGroup;
  bool hasAABBTree;

  /* init cull group bounds and cell AABB indices */
  if ( !entity_num )
  {
    memset(cellCullGroupBits, 0, sizeof(cellCullGroupBits));
    for ( i = 0; i < numCullGroups; i++ )
      ClearBounds(cullGroups[i].mins, cullGroups[i].maxs);
    for ( i = 0; i < numCells; i++ )
      dcells[i].aabbTreeIndex = -1;
  }

  qsort(triGlob.tris, triGlob.triCount, sizeof(TriRecord_t), (int (*)(const void *, const void *))CompareTrisByMaterialAndVertexIndices);

  curBrushModel = -1;
  curCullGroup = -1;
  hasAABBTree = false;

  for ( i = 0; i < (int)triGlob.triCount; i = j )
  {
    /* find end of batch: same drawOrder, cullGroup, material, lightStyle */
    for ( j = i + 1; j < (int)triGlob.triCount && j - i < 0x5555; j++ )
    {
      if ( triGlob.tris[j].drawOrder != triGlob.tris[i].drawOrder || triGlob.tris[j].cullGroupIndex != triGlob.tris[i].cullGroupIndex
        || triGlob.tris[j].si != triGlob.tris[i].si || triGlob.tris[j].lightStyle != triGlob.tris[i].lightStyle )
        break;
    }

    /* nodraw surfaces only emit shadows */
    if ( (triGlob.tris[i].si->surfaceFlags & SURF_NODRAW) != 0 )
    {
      if ( !entity_num )
        Tris_AddNoDrawShadowTris(&triGlob.tris[i], j - i);
      continue;
    }

    batchSize = j - i;
#line 3651
    Assert( j - i >= 1 );

    if ( !entity_num )
    {
      if ( triGlob.tris[i].drawOrder >= 0 )
      {
        if ( curBrushModel != triGlob.tris[i].drawOrder )
        {
          curBrushModel = triGlob.tris[i].drawOrder;
          curCullGroup = -1;
          if ( hasAABBTree )
            BuildTriSoupAABBTree(&daabbtrees[numAABBTrees]);
          dcells[curBrushModel].aabbTreeIndex = numAABBTrees;
          daabbtrees[numAABBTrees].firstSurface = numTriangleSurfaces;
          daabbtrees[numAABBTrees].surfaceCount = 0;
          daabbtrees[numAABBTrees].childCount = 0;
          hasAABBTree = true;
        }
      }
      else
      {
#line 3671
        Assert( triGlob.tris[i].cullGroupIndex >= 0 );
        if ( curCullGroup != triGlob.tris[i].cullGroupIndex )
        {
          curCullGroup = triGlob.tris[i].cullGroupIndex;
          curBrushModel = -1;
          cullGroups[curCullGroup].firstSurface = numTriangleSurfaces;
          cullGroups[curCullGroup].surfaceCount = 0;
        }
      }
    }

    /* group, merge subgroups, emit */
    GroupAndMergeTriSubgroups(&triGlob.tris[i], batchSize, indexMap);
    EmitTriangleSoup(&triGlob.tris[i], batchSize, bspTree);

    /* update soup counts */
    if ( !entity_num )
    {
      if ( triGlob.tris[i].drawOrder >= 0 )
      {
        DiskGfxAabbTree *tree = &daabbtrees[dcells[triGlob.tris[i].drawOrder].aabbTreeIndex];
        tree->surfaceCount = numTriangleSurfaces - tree->firstSurface;
      }
      else
      {
        DiskGfxCullGroup *group = &cullGroups[triGlob.tris[i].cullGroupIndex];
        group->surfaceCount = numTriangleSurfaces - group->firstSurface;
      }
    }
  }

  if ( curBrushModel >= 0 && hasAABBTree )
    BuildTriSoupAABBTree(&daabbtrees[numAABBTrees]);

  /* assign empty AABB trees to cells with no soups */
  if ( !entity_num )
  {
    for ( i = 0; i < numCells; i++ )
    {
      if ( dcells[i].aabbTreeIndex < 0 )
      {
        dcells[i].aabbTreeIndex = numAABBTrees;
        daabbtrees[numAABBTrees].firstSurface = 0;
        daabbtrees[numAABBTrees].surfaceCount = 0;
        daabbtrees[numAABBTrees].childCount = 0;
        BuildTriSoupAABBTree(&daabbtrees[numAABBTrees]);
      }
    }
  }
}


/*
================
Tris_BuildMaterialRemapTable

Maps duplicate material names to first occurrence slot
================
*/
static int Tris_BuildMaterialRemapTable(int materialIdx, int *remapTable, int nextSlot)
{
  int i;

  /* check if this material already appeared under a different slot */
  i = 0;
  if ( materialIdx > 0 )
  {
    for ( ; i < materialIdx; ++i )
    {
      if ( !stricmp(dshaders[i].material, dshaders[materialIdx].material) )
      {
        remapTable[materialIdx] = remapTable[i];
        return nextSlot;
      }
    }
  }
  remapTable[materialIdx] = nextSlot;
  return nextSlot + 1;
}


/*
================
Tris_CopyVertexToDrawVerts

Copies a vertex to draw verts output array,
validates normal/binormal/tangent normalization
================
*/
static void Tris_CopyVertexToDrawVerts(int sourceIndex, int dstIndex)
{
  static char d0, d1, d2;

#line 3820
  AssertMsg( Vec3IsNormalized( bspVertices[sourceIndex].normal ), va("%g %g %g", bspVertices[sourceIndex].normal[0], bspVertices[sourceIndex].normal[1], bspVertices[sourceIndex].normal[2]) );
#line 3821
  AssertMsg( Vec3IsNormalized( bspVertices[sourceIndex].binormal ), va("%g %g %g", bspVertices[sourceIndex].binormal[0], bspVertices[sourceIndex].binormal[1], bspVertices[sourceIndex].binormal[2]) );
#line 3822
  AssertMsg( Vec3IsNormalized( bspVertices[sourceIndex].tangent ), va("%g %g %g", bspVertices[sourceIndex].tangent[0], bspVertices[sourceIndex].tangent[1], bspVertices[sourceIndex].tangent[2]) );

  VectorCopy(bspVertices[sourceIndex].xyz, diskGfxVertices[dstIndex].xyz);
  VectorCopy(bspVertices[sourceIndex].normal, diskGfxVertices[dstIndex].normal);
  *(int *)diskGfxVertices[dstIndex].color = *(int *)bspVertices[sourceIndex].color;
  diskGfxVertices[dstIndex].texCoord[0] = bspVertices[sourceIndex].texCoord[0];
  diskGfxVertices[dstIndex].texCoord[1] = bspVertices[sourceIndex].texCoord[1];
  diskGfxVertices[dstIndex].lmapCoord[0] = bspVertices[sourceIndex].lmapCoord[0];
  diskGfxVertices[dstIndex].lmapCoord[1] = bspVertices[sourceIndex].lmapCoord[1];
  VectorCopy(bspVertices[sourceIndex].binormal, diskGfxVertices[dstIndex].binormal);
  VectorCopy(bspVertices[sourceIndex].tangent, diskGfxVertices[dstIndex].tangent);
}


/*
================
Tris_ReorderAddSurfaceVerts

Adds surface verts to reorder map,
returns 0 if vertex limit exceeded
================
*/
static char Tris_ReorderAddSurfaceVerts(intptr_t triSurf, int *indexBuf, int *indexCountPtr, int *vertCountPtr)
{
  DiskTriangleSoup *soup = (DiskTriangleSoup *)triSurf;
  int curIndexCount;
  int idxOffset;
  int vertIndex;
  int i;
  int totalVertCount;

  curIndexCount = indexCountPtr[0];
  totalVertCount = vertCountPtr[0];

  /* remap each index to the reordered vertex array */
  for ( idxOffset = 0; idxOffset < soup->indexCount; idxOffset++ )
  {
    vertIndex = soup->firstVertex + (unsigned short)drawIndexes[idxOffset + soup->firstIndex];
#line 3850
    Assert( vertIndex >= 0 );

    if ( reorderGlob.newVertIndex[vertIndex] < 0 )
    {
      if ( totalVertCount >= MAX_DRAW_SURF_VERTS )
      {
        /* roll back the remap when the vertex limit is exceeded */
        for ( i = 0; i < numDrawVerts; ++i )
        {
          if ( reorderGlob.newVertIndex[i] >= vertCountPtr[0] )
            reorderGlob.newVertIndex[i] = -1;
        }
        return 0;
      }
      reorderGlob.newVertIndex[vertIndex] = (unsigned short)totalVertCount;
#line 3863
      Assert( reorderGlob.newVertIndex[vertIndex] == totalVertCount );
      ++totalVertCount;
    }
    indexBuf[curIndexCount] = reorderGlob.newVertIndex[vertIndex];
    ++curIndexCount;
  }

  indexCountPtr[0] = curIndexCount;
  vertCountPtr[0] = totalVertCount;
  return 1;
}


/*
================
Tris_ReorderAndOptimizeVerts

Reorders and optionally D3DX-optimizes vertices
for triangle surfaces
================
*/
static int Tris_ReorderAndOptimizeVerts(intptr_t *reorderList, int reorderCount)
{
  DiskTriangleSoup *triSurf;
  int i, indexOffset, vertIndex, t, numProcessed, newVertCount, totalIndices;
  int firstIndex, surfIndexCount, newFirstVertex, oldVertIndex;

#line 3891
  Assert( reorderList );
#line 3892
  Assert( reorderCount > 0 );
  memset(reorderGlob.newVertIndex, -1, sizeof(int) * numDrawVerts);

  newVertCount = 0;
  totalIndices = 0;
  for ( i = 0; i < reorderCount; i++ )
  {
    triSurf = (DiskTriangleSoup *)reorderList[i * 3];
#line 3901
    Assert( triSurf );
    if ( totalIndices + triSurf->indexCount > MAX_MAP_DRAW_VERTS )
      break;
    if ( !Tris_ReorderAddSurfaceVerts((intptr_t)triSurf, reorderGlob.indices, &totalIndices, &newVertCount) )
      break;
  }
  numProcessed = i;
  if ( !numProcessed )
    Error("No valid vertex groups.  This is a code bug.\n");

  if ( reorderTris )
  {
    firstIndex = 0;
    for ( i = 0; i < numProcessed; i++ )
    {
      triSurf = (DiskTriangleSoup *)reorderList[i * 3];
      surfIndexCount = triSurf->indexCount;
#line 3917
      AssertMsg( firstIndex + surfIndexCount <= REORDER_INDEX_LIMIT, va("%i + %i", firstIndex, surfIndexCount) );

      D3DXOptimizeFaces(&reorderGlob.indices[firstIndex], surfIndexCount / 3, newVertCount, 1, (unsigned int *)reorderGlob.remapArray);
      { unsigned short *optBuf = (unsigned short *)reorderGlob.optimizedIndices;
      for ( t = 0; 3 * t < surfIndexCount; t++ )
      {
        optBuf[firstIndex + 3 * reorderGlob.remapArray[t]]     = (unsigned short)reorderGlob.indices[firstIndex + 3 * t];
        optBuf[firstIndex + 3 * reorderGlob.remapArray[t] + 1] = (unsigned short)reorderGlob.indices[firstIndex + 3 * t + 1];
        optBuf[firstIndex + 3 * reorderGlob.remapArray[t] + 2] = (unsigned short)reorderGlob.indices[firstIndex + 3 * t + 2];
      } }
      firstIndex += surfIndexCount;
    }
    D3DXOptimizeVertices((unsigned short *)reorderGlob.optimizedIndices, totalIndices / 3, newVertCount, 0, (unsigned int *)reorderGlob.remapArray);
  }
  else
  {
    for ( vertIndex = 0; vertIndex < totalIndices; vertIndex++ )
      reorderGlob.remapArray[vertIndex] = (unsigned short)vertIndex;
  }

  newFirstVertex = diskVertCount;
  for ( vertIndex = 0; vertIndex < numDrawVerts; vertIndex++ )
  {
    if ( reorderGlob.newVertIndex[vertIndex] >= 0 )
    {
#line 3943
      AssertFatal( reorderGlob.newVertIndex[vertIndex] >= 0 && reorderGlob.newVertIndex[vertIndex] < newVertCount );
#line 3944
      AssertFatal( reorderGlob.remapArray[reorderGlob.newVertIndex[vertIndex]] >= 0 && reorderGlob.remapArray[reorderGlob.newVertIndex[vertIndex]] < newVertCount );
      Tris_CopyVertexToDrawVerts(vertIndex, newFirstVertex + reorderGlob.remapArray[reorderGlob.newVertIndex[vertIndex]]);
      diskVertCount++;
    }
  }
#line 3948
  AssertFatal( diskVertCount == newFirstVertex + newVertCount );

  for ( i = 0; i < numProcessed; i++ )
  {
    triSurf = (DiskTriangleSoup *)reorderList[i * 3];
    for ( indexOffset = 0; indexOffset < triSurf->indexCount; indexOffset++ )
    {
      oldVertIndex = triSurf->firstVertex + drawIndexes[triSurf->firstIndex + indexOffset];
#line 3956
      AssertFatal( Vec3Compare( bspVertices[oldVertIndex].xyz, diskGfxVertices[newFirstVertex + reorderGlob.remapArray[reorderGlob.newVertIndex[oldVertIndex]]].xyz ) );
      drawIndexes[triSurf->firstIndex + indexOffset] = (unsigned short)reorderGlob.remapArray[reorderGlob.newVertIndex[oldVertIndex]];
#line 3958
      AssertFatal( drawIndexes[triSurf->firstIndex + indexOffset] == reorderGlob.remapArray[reorderGlob.newVertIndex[oldVertIndex]] );
    }
    triSurf->firstVertex = newFirstVertex;
    triSurf->vertexCount = (unsigned short)newVertCount;
  }
  return numProcessed;
}


/*
================
Tris_ReorderSortCompare

Qsort comparator: by material ascending,
then index count descending
================
*/
int Tris_ReorderSortCompare( intptr_t *entry0, intptr_t *entry1 )
{
  int d;

  d = (int)(entry0[1] - entry1[1]);    /* minVert ascending */
  if ( d ) return d;
  return (int)(entry1[2] - entry0[2]); /* maxVert descending */
}


/*
================
Tris_ReorderTriSurfaces

Sorts and batches surfaces for vertex reordering
================
*/
static void Tris_ReorderTriSurfaces(signed int reorderCount, int entityIndex, unsigned short **reorderList)
{
  int reorderIndex, usedCount;

#line 3994
  Assert( reorderList );
#line 3995
  Assert( reorderCount > 0 );
  qsort(reorderList, reorderCount, 3 * sizeof(reorderList[0]), (int (*)(const void *, const void *))Tris_ReorderSortCompare);

  for ( reorderIndex = 0; reorderIndex < reorderCount; reorderIndex += usedCount )
  {
    usedCount = Tris_ReorderAndOptimizeVerts((intptr_t *)&reorderList[3 * reorderIndex], reorderCount - reorderIndex);
#line 4002
    Assert( usedCount > 0 );
#line 4003
    Assert( reorderIndex + usedCount <= reorderCount );
    if ( entityIndex && usedCount != reorderCount )
      Error("brush model entity %i uses more than 65536 vertices of material '%s'",
        entityIndex, dshaders[reorderList[0][0]].material);
  }
}


/*
================
Tris_FindNextEntity

Finds entityIndexNext entity with non-zero firstTriSurf
================
*/
static int Tris_FindNextEntity( int entityIndex )
{
  int entityIndexNext;

  /* scan forward for the entityIndexNext entity that has triangle soups */
  for ( entityIndexNext = entityIndex + 1; entityIndexNext != num_entities; entityIndexNext++ )
  {
    if ( entities[entityIndexNext].firstTriSurf )
      break;
  }

#line 4018
  Assert( entityIndexNext == num_entities || entities[entityIndexNext].firstTriSurf > entities[entityIndex].firstTriSurf );
  return entityIndexNext;
}


/*
================
Tris_ReorderDrawVerts

Top-level function that reorders draw verts
by material and entity
================
*/
void Tris_ReorderDrawVerts(void)
{
  struct {
    DiskTriangleSoup *triSurf;
    int minVert;
    int maxVert;
  } surfReorderList[MAX_MAP_TRISOUPS];
  int materialRemapTable[MAX_MAP_MATERIALS];
  int mat, nextSlot, remapSlot;
  int reorderCount, curEntity, nextEntity;
  int s, k;
  DiskTriangleSoup *triSurf;

#line 4038
  AssertVar( numTriangleSurfaces <= MAX_MAP_TRISOUPS, numTriangleSurfaces, "%i" );

  reorderGlob.newVertIndex = new int[numDrawVerts];
  reorderGlob.remapArray = (unsigned int *)new unsigned char[MAX_MAP_DRAW_VERTS * sizeof(int)];
  reorderGlob.indices = (int *)new unsigned char[MAX_MAP_DRAW_VERTS * sizeof(int)];
  reorderGlob.optimizedIndices = (int *)new unsigned char[MAX_MAP_DRAW_VERTS * sizeof(unsigned short)];

  remapSlot = 0;
  for ( mat = 0; mat < numShaders; mat++ )
    remapSlot = Tris_BuildMaterialRemapTable(mat, materialRemapTable, remapSlot);

  nextSlot = 0;
  for ( mat = 0; mat < numShaders; mat++ )
  {
    if ( materialRemapTable[mat] != nextSlot )
      continue;
    ++nextSlot;

    curEntity = 0;
    nextEntity = Tris_FindNextEntity(0);
    reorderCount = 0;
    triSurf = diskTriangleSoups;

    for ( s = 0; s < numTriangleSurfaces; s++, triSurf++ )
    {
      if ( nextEntity != num_entities && entities[nextEntity].firstTriSurf == s )
      {
        if ( reorderCount )
        {
          Tris_ReorderTriSurfaces(reorderCount, curEntity, (unsigned short **)surfReorderList);
          reorderCount = 0;
        }
        curEntity = nextEntity;
        nextEntity = Tris_FindNextEntity(nextEntity);
      }

      if ( materialRemapTable[triSurf->materialIndex] != materialRemapTable[mat] )
        continue;

#line 4075
      Assert( triSurf->indexCount > 0 );

      surfReorderList[reorderCount].triSurf = triSurf;
      surfReorderList[reorderCount].minVert = drawIndexes[triSurf->firstIndex];
      surfReorderList[reorderCount].maxVert = drawIndexes[triSurf->firstIndex];
      for ( k = 1; k < triSurf->indexCount; k++ )
      {
        if ( surfReorderList[reorderCount].minVert > drawIndexes[triSurf->firstIndex + k] )
          surfReorderList[reorderCount].minVert = drawIndexes[triSurf->firstIndex + k];
        else if ( surfReorderList[reorderCount].maxVert < drawIndexes[triSurf->firstIndex + k] )
          surfReorderList[reorderCount].maxVert = drawIndexes[triSurf->firstIndex + k];
      }

      surfReorderList[reorderCount].minVert += triSurf->firstVertex;
      surfReorderList[reorderCount].maxVert += triSurf->firstVertex;
      ++reorderCount;
    }

    if ( reorderCount )
      Tris_ReorderTriSurfaces(reorderCount, curEntity, (unsigned short **)surfReorderList);
  }

  delete [] reorderGlob.newVertIndex;
  delete [] (unsigned char *)reorderGlob.remapArray;
  delete [] (unsigned char *)reorderGlob.indices;
  delete [] (unsigned char *)reorderGlob.optimizedIndices;
}


/*
================
Tris_SortWindingsComparatorPass

Repeatedly merges winding pairs until no more merges occur
================
*/
int Tris_SortWindingsComparatorPass( TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int epsilon )
{
  int prev, i;

  /* repeat merge passes until no more merges occur */
  do
  {
    prev = count;
    for ( i = 0; i < count; i++ )
      count = TryMergeWindingPair(i, (intptr_t *)surfArray, windingArray, count, epsilon);
  }
  while ( prev != count );

  return count;
}


/*
================
EmitDrawSurfaces

Emits all draw surfaces for an entity by triangulating,
smoothing normals, and emitting triangle data to BSP
================
*/
void EmitDrawSurfaces(entity_t *entity, tree_t *tree)
{
  int *mergeMap;

  if ( entity->firstDrawSurf == numMapDrawSurfs )
  {
    entity->firstTriSurf = numTriangleSurfaces;
  }
  else
  {
    entity->firstTriSurf = numTriangleSurfaces;
    TJunc_SetBounds(tree->mins, tree->maxs);
    TriangulateEntity(entity, tree);
    if ( !entity_num )
      printf("smoothing normals...\n");
    mergeMap = BuildMergeMap((float *)triGlob.verts, 3, sizeof(DrawVert_t), triGlob.vertCount, EDGE_LENGTH);
    SmoothVertexNormals(mergeMap);
    if ( !entity_num )
      printf("emitting triangles...\n");
    Tris_EmitTriangles(tree, mergeMap);
    if ( !entity_num )
    {
      printf("%i vertices couldn't be merged because the textures point different ways\n", trisStats.unmergeableTexVerts);
      EmitCellPortalsAndOccluders(entity, tree->headnode);
    }
    if ( entity->firstTriSurf == numTriangleSurfaces )
      entity->firstTriSurf = 0;
    FreeSurface(mergeMap);
    FreeAllTriSurfs();
  }
}


} // extern "C"
