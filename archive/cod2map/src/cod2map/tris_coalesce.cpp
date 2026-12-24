/*
tris_coalesce.c — Winding coalescing

Reconstructed from cod2map.exe by Rose.

Groups triangle surfaces by shared properties (material, plane, lightmap)
using a spatial BSP tree for fast neighbor lookup. Coplanar surfaces with
matching properties are merged into larger windings to reduce triangle count.
Hash buckets track unique property combinations.
*/

#include "cod2map.h"

extern "C" {

static struct
{
  TriSurfProps_t     *propsHash[WINDING_HASH_BUCKETS];
  CoalesceBspNode_t  *tree;
  TriSurf_t         **listHead;
} coalesceGlob;


static WindingAuxPair_t ClipSurfToWinding(TriSurf_t *ts, winding_t *chopWinding, float *planeNormal, char dbg);
static void InitBspLeafNode(CoalesceBspNode_t *bspNode, CoalesceSurfListNode_t *surfList);
static void InsertCoalescedSurf(WindingAuxPair_t *pair, int auxElemSize, TriSurf_t *tsAfter, TriSurfProps_t *props);
static TriSurfProps_t *FindOrCreateCoalescedSurfProps(winding_t *testPoints, TriSurfProps_t *props0, TriSurfProps_t *props1);
static char BuildBspSplitNode(CoalesceSurfListNode_t *surfList, int splitAxis, CoalesceBspNode_t *outNode, float *parentMins, float *parentMaxs, int surfCount);
static char SurfsAreMergeable(TriSurf_t *ts1, TriSurf_t *ts0);


/*
================
SurfsAreMergeable

Checks if two surfaces are coplanar and geometrically mergeable.
================
*/


/*
================
ClipSurfToWinding

Clips surface by winding edges, splits into fragments.
Returns clipped winding in EAX and auxiliary vert data via outAuxVerts (EDX in original).
================
*/


static int CoalesceSurfSide( float min, float max, float dist );
static int CoalesceChainMatchesArray(CoalesceNode_t *chain, int count, intptr_t *array);
static int CoalescePropsHash(intptr_t *array, int count);


/*
================
FindOrCreateCoalescedSurfProps

Finds or creates merged surface properties.
================
*/
static TriSurfProps_t *FindOrCreateCoalescedSurfProps(winding_t *testPoints, TriSurfProps_t *props0, TriSurfProps_t *props1)
{
  TriSurfProps_t *coalescedSurfProps;
  intptr_t coalesceArray[8];
  int coalesceCount, bucket, hasContent, allSurf;
  CoalesceNode_t *chain;

  if ( TriSurfPropsGroupable(props0, props1, testPoints) )
    return props0;

  coalesceCount = CollectCoalesceLeaves((uintptr_t)props0, coalesceArray, 0, testPoints);
  coalesceCount = CollectCoalesceLeaves((uintptr_t)props1, coalesceArray, coalesceCount, testPoints);
#line 225
  Assert( coalesceCount >= 2 );

  bucket = CoalescePropsHash(coalesceArray, coalesceCount);

  for ( coalescedSurfProps = coalesceGlob.propsHash[bucket]; coalescedSurfProps; coalescedSurfProps = coalescedSurfProps->freeListNext )
  {
#line 231
    Assert( coalescedSurfProps->coalesceChain );
    if ( CoalesceChainMatchesArray(coalescedSurfProps->coalesceChain, coalesceCount, coalesceArray) )
      return coalescedSurfProps;
  }

  coalescedSurfProps = (TriSurfProps_t *)malloc(sizeof(TriSurfProps_t));
  memset(coalescedSurfProps, 0, sizeof(TriSurfProps_t));
  Vector4Copy(props0->plane, coalescedSurfProps->plane);
  hasContent = props0->contentFlagBit8 || props1->contentFlagBit8;
  coalescedSurfProps->contentFlagBit8 = hasContent;
  allSurf = props0->surfFlagBit7 && props1->surfFlagBit7;
  coalescedSurfProps->surfFlagBit7 = allSurf;

  if ( props0->subdivisions != 0.0f && props1->subdivisions != 0.0f )
    coalescedSurfProps->subdivisions = I_fmin(props0->subdivisions, props1->subdivisions);
  else
    coalescedSurfProps->subdivisions = props1->subdivisions + props0->subdivisions;

  chain = BuildCoalesceChain(coalesceArray, coalesceCount);
  coalescedSurfProps->coalesceChain = chain;
  coalescedSurfProps->freeListNext = coalesceGlob.propsHash[bucket];
  coalesceGlob.propsHash[bucket] = coalescedSurfProps;
  return coalescedSurfProps;
}


static char BuildBspSplitNode(CoalesceSurfListNode_t *surfList, int splitAxis, CoalesceBspNode_t *outNode, float *parentMins, float *parentMaxs, int surfCount)
{
  CoalesceSurfListNode_t *node, *next, *leftList, *rightList, *dup;
  float mid = (parentMins[splitAxis] + parentMaxs[splitAxis]) * 0.5f;
  vec3_t leftMins, rightMaxs;
  int frontCount, backCount;
  int side;

  frontCount = 0;
  backCount = 0;
  for ( node = surfList; node; node = node->next )
  {
    side = CoalesceSurfSide(node->surf->mins[splitAxis], node->surf->maxs[splitAxis], mid);
    if ( side != 0 )
      backCount++;
    if ( side != 1 )
      frontCount++;
  }
  if ( frontCount == surfCount || backCount == surfCount )
    return 0;

  leftList = NULL;
  rightList = NULL;
  for ( node = surfList; node; node = next )
  {
    next = node->next;
    side = CoalesceSurfSide(node->surf->mins[splitAxis], node->surf->maxs[splitAxis], mid);
    if ( side == 1 )
    {
      node->next = leftList;
      leftList = node;
    }
    else
    {
      if ( side == 3 )
      {
        dup = (CoalesceSurfListNode_t *)operator new(sizeof(CoalesceSurfListNode_t));
        dup->surf = node->surf;
        dup->next = leftList;
        leftList = dup;
      }
      node->next = rightList;
      rightList = node;
    }
  }

  leftMins[0] = parentMins[0];
  leftMins[1] = parentMins[1];
  leftMins[2] = parentMins[2];
  leftMins[splitAxis] = mid;
  rightMaxs[0] = parentMaxs[0];
  rightMaxs[1] = parentMaxs[1];
  rightMaxs[2] = parentMaxs[2];
  rightMaxs[splitAxis] = mid;

  outNode->splitDist = mid;
  outNode->splitAxis = splitAxis;
  outNode->back = BuildCoalesceBspNode(parentMins, rightMaxs, leftList, backCount);
  outNode->front = BuildCoalesceBspNode(leftMins, parentMaxs, rightList, frontCount);
  return 1;
}


CoalesceBspNode_t *BuildCoalesceBspNode(float *mins, float *maxs, CoalesceSurfListNode_t *surfList, int surfCount)
{
  CoalesceBspNode_t *newNode;
  CoalesceBspNode_t *bspNode;
  int axisIdx;
  int splitAxes[3];

  newNode = (CoalesceBspNode_t *)operator new(sizeof(*newNode));
  if ( surfCount <= COALESCE_MIN_SPLIT_SURFS )
  {
    InitBspLeafNode(newNode, surfList);
    return newNode;
  }
  ChooseSplitAxes(mins, maxs, splitAxes);
  for ( axisIdx = 0; axisIdx < 3; axisIdx++ )
  {
    if ( BuildBspSplitNode(surfList, splitAxes[axisIdx], newNode, mins, maxs, surfCount) )
      return newNode;
  }
  InitBspLeafNode(newNode, surfList);
  return newNode;
}


/*
================
BuildCoalesceBspTree

Builds coalesce BSP tree from vis group list.
================
*/
CoalesceBspNode_t *BuildCoalesceBspTree(TriSurf_t **listHead)
{
  TriSurf_t *curSurf;
  CoalesceSurfListNode_t *listNode;
  CoalesceBspNode_t *result;
  float treeMins[3];
  float treeMaxs[3];
  CoalesceSurfListNode_t *surfList;
  int surfCount;

  ClearBounds(treeMins, treeMaxs);
  surfCount = 0;
  surfList = NULL;
  for ( curSurf = *listHead; curSurf; curSurf = curSurf->visGroupNext )
  {
    if ( curSurf->props->si->surfaceFlags & 0x80 )
      continue;
    WindingBounds(curSurf->verts.w, curSurf->mins, curSurf->maxs);
    ExpandBounds(curSurf->mins, curSurf->maxs, treeMins, treeMaxs);
    surfCount++;
    listNode = (CoalesceSurfListNode_t *)operator new(sizeof(CoalesceSurfListNode_t));
    listNode->surf = curSurf;
    listNode->next = surfList;
    surfList = listNode;
  }
  result = BuildCoalesceBspNode(treeMins, treeMaxs, surfList, surfCount);
  coalesceGlob.tree = result;
  coalesceGlob.listHead = listHead;
  return result;
}


/*
================
BuildBspSplitNode

Attempts BSP split of surface list along chosen axis.
================
*/
static int CoalesceSurfSide( float min, float max, float dist )
{
  if ( min > dist )
    return 0;
  if ( max < dist )
    return 1;
  return 3;
}


/*
================
CoalesceTreeSearch

Recursively searches coalesce BSP tree, invokes callback on overlapping leaves.
================
*/
int CoalesceTreeSearch(CoalesceBspNode_t *node, float *mins, float *maxs, int (*callback)(CoalesceBspNode_t *, TriSurf_t *), TriSurf_t *userData)
{
  float dist;
  int axis;
  int side;

  while ( (axis = node->splitAxis) != -1 )
  {
    dist = node->splitDist;
    if ( dist < mins[axis] )
      side = 0;
    else if ( dist > maxs[axis] )
      side = 1;
    else
    {
      if ( CoalesceTreeSearch(node->back, mins, maxs, callback, userData) == 1 )
        return 1;
      node = node->front;
      continue;
    }
    node = (&node->front)[side];
  }
  return callback(node, userData);
}


/*
================
CoalesceLeafRemove

Removes surface from coalesce leaf linked list.
================
*/
int CoalesceLeafRemove(CoalesceBspNode_t *leafNode, TriSurf_t *surfPtr)
{
  CoalesceSurfListNode_t **listPtr;
  CoalesceSurfListNode_t *freeNode;

  listPtr = (CoalesceSurfListNode_t **)&leafNode->surfList;
  while ( *listPtr )
  {
    if ( (*listPtr)->surf == surfPtr )
    {
      freeNode = *listPtr;
      *listPtr = freeNode->next;
      operator delete(freeNode);
    }
    else
    {
      listPtr = &(*listPtr)->next;
    }
  }
  return 0;
}


/*
================
CoalesceLeafInsert

Inserts surface into coalesce leaf linked list.
================
*/
int CoalesceLeafInsert(CoalesceBspNode_t *leafNode, TriSurf_t *surfPtr)
{
  CoalesceSurfListNode_t *newNode;

  newNode = (CoalesceSurfListNode_t *)operator new(sizeof(CoalesceSurfListNode_t));
  newNode->surf = surfPtr;
  newNode->next = (CoalesceSurfListNode_t *)leafNode->surfList;
  leafNode->surfList = newNode;
  return 0;
}


/*
================
CollectCoalesceLeaves

Collects groupable surface props into sorted array.
================
*/
int CollectCoalesceLeaves(uintptr_t surfProps, intptr_t *outArray, int propsCount, winding_t *testPoints)
{
  CoalesceNode_t *chainPtr;
  int propsIndex;
  uintptr_t *sortPtr;
  float errorPos[3];

  chainPtr = ((TriSurfProps_t *)surfProps)->coalesceChain;
  if ( chainPtr )
  {
    do
    {
      propsCount = CollectCoalesceLeaves(chainPtr->value, outArray, propsCount, testPoints);
      chainPtr = chainPtr->next;
    }
    while ( chainPtr );
    return propsCount;
  }

  propsIndex = 0;
  while ( propsIndex < propsCount )
  {
    if ( TriSurfPropsGroupable((TriSurfProps_t *)outArray[propsIndex], (TriSurfProps_t *)surfProps, testPoints) )
      return propsCount;
    ++propsIndex;
  }

  #define MAX_COINCIDENT_WINDINGS 8
  if ( propsCount == MAX_COINCIDENT_WINDINGS )
  {
    WindingCenter(testPoints, errorPos);
    Error(
      "MAX_COINCIDENT_WINDINGS (%i) exceeded.  Too many polys overlap at %g %g %g.\n",
      MAX_COINCIDENT_WINDINGS,
      errorPos[0],
      errorPos[1],
      errorPos[2]);
  }
#line 152
  AssertFatal( propsIndex == propsCount );
  if ( propsIndex > 0 )
  {
    sortPtr = (uintptr_t *)&outArray[propsIndex - 1];

    do
    {
      if ( *sortPtr <= (uintptr_t)surfProps )
        break;
      sortPtr[1] = *sortPtr;
      --propsIndex;
      --sortPtr;
    }
    while ( propsIndex > 0 );
  }
  outArray[propsIndex] = surfProps;
  return propsCount + 1;
}


/*
================
CoalesceChainMatchesArray

Checks if coalesce coalesceChain matches sorted coalesceArray.
================
*/
static int CoalesceChainMatchesArray(CoalesceNode_t *coalesceChain, int coalesceCount, intptr_t *coalesceArray)
{
  int matchIdx;

#line 167
  Assert( coalesceChain );
  Assert( coalesceArray );
  Assert( coalesceCount >= 2 );
  for ( matchIdx = 0; matchIdx < coalesceCount; matchIdx++ )
  {
    if ( !coalesceChain || coalesceArray[matchIdx] != coalesceChain->value )
      return 0;
    coalesceChain = coalesceChain->next;
  }
  return coalesceChain == 0;
}


/*
================
BuildCoalesceChain

Builds coalesce chain linked list from sorted array.
================
*/
CoalesceNode_t *BuildCoalesceChain(intptr_t *array, int count)
{
  CoalesceNode_t *newNode;

  if ( !count )
    return 0;
  newNode = (CoalesceNode_t *)operator new(sizeof(*newNode));
  newNode->value = array[0];
  newNode->next = BuildCoalesceChain(array + 1, count - 1);
  return newNode;
}


/*
================
InitBspLeafNode

Initializes BSP node as leaf with surface list.
================
*/
// hash of a property list, original name unknown
static int CoalescePropsHash(intptr_t *array, int count)
{
  unsigned int i, numBytes;
  unsigned int hash;
  unsigned char *bytes;

  hash = 0;
  bytes = (unsigned char *)array;
  numBytes = sizeof(intptr_t) * count;
  for ( i = 0; i < numBytes; i++ )
    hash = bytes[i] + (COALESCE_HASH_PRIME + i) * hash;
  return hash & 0xff;
}


static void InitBspLeafNode(CoalesceBspNode_t *bspNode, CoalesceSurfListNode_t *surfList)
{
#line 255
  Assert( bspNode );
  bspNode->splitAxis = -1;
  bspNode->surfList = surfList;
}


/*
================
FreeCoalesceTree

Recursively frees coalesce BSP tree.
================
*/
void FreeCoalesceTree(CoalesceBspNode_t *node)
{
  drawSurfRef_t *freeNode;

#line 390
  Assert( node );
  if ( node->splitAxis == -1 )
  {
    while ( node->surfList )
    {
      freeNode = (drawSurfRef_t *)node->surfList;
      node->surfList = freeNode->nextRef;
      operator delete(freeNode);
    }
  }
  else
  {
    FreeCoalesceTree(node->front);
    FreeCoalesceTree(node->back);
  }
  operator delete(node);
}


// original name unknown
static void CoalesceFreeTree(void)
{
  FreeCoalesceTree(coalesceGlob.tree);
  coalesceGlob.tree = 0;
  coalesceGlob.listHead = NULL;
}


static void InsertCoalescedSurf(WindingAuxPair_t *pair, int auxElemSize, TriSurf_t *tsAfter, TriSurfProps_t *props)
{
  TriSurf_t *newSurf;

  newSurf = InsertTriSurfAfter(pair->w, pair->auxData, auxElemSize, props, tsAfter);
  WindingBounds(newSurf->verts.w, newSurf->mins, newSurf->maxs);
  CoalesceTreeSearch(coalesceGlob.tree, newSurf->mins, newSurf->maxs, CoalesceLeafInsert, newSurf);
}


/*
================
ValidateVisGroupList

Validates vis group doubly-linked list integrity.
================
*/
static void ValidateVisGroupList(TriSurf_t **listHead)
{
  TriSurf_t *surf;
  TriSurf_t *nextSurf;

#line 654
  Assert( listHead );
  surf = *listHead;
  if ( surf )
  {
#line 658
    Assert( surf->visGroupPrev == NULL );
    for ( nextSurf = surf->visGroupNext; nextSurf; nextSurf = surf->visGroupNext )
    {
#line 661
      Assert( surf->visGroupNext->visGroupPrev == surf );
      surf = surf->visGroupNext;
    }
  }
}


static char SurfsAreMergeable(TriSurf_t *ts1, TriSurf_t *ts0)
{
  if ( Vec3Dot(ts0->props->plane, ts1->props->plane) < COPLANAR_DOT_THRESHOLD
    || !BoundsOverlapEpsilon(ts0->mins, ts0->maxs, ts1->mins, ts1->maxs, COINCIDENT_EPSILON)
    || !WindingIsOnPlane(ts0->verts.w, ts1->props->plane, ts1->props->plane[3], COINCIDENT_EPSILON)
    || !WindingIsOnPlane(ts1->verts.w, ts0->props->plane, ts0->props->plane[3], COINCIDENT_EPSILON) )
  {
    return 0;
  }
  if ( ts0->props->contentFlagBit8 || ts1->props->contentFlagBit8 )
  {
    if ( CheckWindingSeparation(ts0->verts.w, ts1->verts.w, ts0->props->plane, COINCIDENT_EPSILON)
      || CheckWindingSeparation(ts1->verts.w, ts0->verts.w, ts1->props->plane, COINCIDENT_EPSILON) )
    {
      return 0;
    }
  }
  else if ( !CheckWindingContainment(ts0->verts.w, ts1->verts.w, ts0->props->plane, COINCIDENT_EPSILON)
         || !CheckWindingContainment(ts1->verts.w, ts0->verts.w, ts1->props->plane, COINCIDENT_EPSILON) )
  {
    return 0;
  }
  return 1;
}


static WindingAuxPair_t ClipSurfToWinding(TriSurf_t *surf, winding_t *chop, float *normal, char dbg)
{
  int edgeIdx, prevIdx;
  float *curVert;
  float *prevVert;
  TriSurf_t *newSurf;
  vec3_t edgeDir;
  vec4_t edgePlane;
  WindingAuxPair_t remainPair, frontWinding, backWinding;

#line 469
  Assert( surf );
  Assert( chop );
  Assert( normal );
  remainPair.w = surf->verts.w;
  remainPair.auxData = surf->verts.auxData;
  surf->verts.w = NULL;
  surf->verts.auxData = NULL;

  prevIdx = chop->numpoints - 1;
  for ( edgeIdx = 0; edgeIdx < chop->numpoints && remainPair.w; edgeIdx++ )
  {
    VectorSubtract(chop->p[edgeIdx], chop->p[prevIdx], edgeDir);
    Vec3Cross(normal, edgeDir, edgePlane);
    if ( Vec3Normalize(edgePlane) == 0.0f )
    {
      FreeVerts(&remainPair);
      return remainPair;
    }
    edgePlane[3] = Vec3Dot(edgePlane, chop->p[prevIdx]);

    ClipTriWinding(&remainPair, surf->auxElemSize, edgePlane, edgePlane[3], COINCIDENT_EPSILON, &frontWinding, &backWinding);
    if ( frontWinding.w )
    {
      InsertCoalescedSurf(&frontWinding, surf->auxElemSize, surf, surf->props);
    }
    FreeVerts(&remainPair);
    remainPair = backWinding;
    prevIdx = edgeIdx;
  }
  return remainPair;
}


/*
================
MergeCoplanarSurfs

Merges two coplanar surfaces into one.
================
*/
static void MergeCoplanarSurfs(TriSurf_t *surf0, TriSurf_t *surf1, char dbg)
{
  TriSurfProps_t *mergedProps;
  WindingAuxPair_t copy;
  WindingAuxPair_t clipPair;

#line 525
  Assert( surf0 );
  Assert( surf1 );
  AssertFatal( surf0->verts.w );
  AssertFatal( surf1->verts.w );
  AssertFatal( surf0->verts.w != surf1->verts.w );
  AssertFatal( surf0->props );
  AssertFatal( surf1->props );
#line 548
  Assert( !CoplanarWindingsDisjoint( surf0->verts.w, surf1->verts.w, surf0->props->plane, -COINCIDENT_EPSILON ) );
  Assert( !CoplanarWindingsDisjoint( surf0->verts.w, surf1->verts.w, surf1->props->plane, -COINCIDENT_EPSILON ) );
  CoalesceTreeSearch(coalesceGlob.tree, surf0->mins, surf0->maxs, CoalesceLeafRemove, surf0);
  CoalesceTreeSearch(coalesceGlob.tree, surf1->mins, surf1->maxs, CoalesceLeafRemove, surf1);
  copy.w = CopyWinding(surf0->verts.w);
  clipPair = ClipSurfToWinding(surf0, surf1->verts.w, surf1->props->plane, dbg);
  if ( clipPair.w )
    FreeVerts(&clipPair);
  clipPair = ClipSurfToWinding(surf1, copy.w, surf0->props->plane, dbg);
  if ( clipPair.w )
  {
    mergedProps = FindOrCreateCoalescedSurfProps(clipPair.w, surf0->props, surf1->props);
    InsertCoalescedSurf(&clipPair, surf0->auxElemSize, surf0, mergedProps);
  }
  FreeWinding(copy.w);
  surf0->verts.w = 0;
  surf1->verts.w = 0;
  UnlinkAndFreeSurf(surf0, coalesceGlob.listHead);
  UnlinkAndFreeSurf(surf1, coalesceGlob.listHead);
  FreeTriSurf(surf0);
  FreeTriSurf(surf1);
}


/*
================
FindAndMergeSurfInLeaf

BSP callback: finds mergeable surface in leaf and merges it.
================
*/
int FindAndMergeSurfInLeaf(CoalesceBspNode_t *leafNode, TriSurf_t *targetSurf)
{
  CoalesceSurfListNode_t *listPtr;
  CoalesceSurfListNode_t *nextNode;
  TriSurf_t *candidateSurf;

  for ( listPtr = (CoalesceSurfListNode_t *)leafNode->surfList; listPtr; listPtr = nextNode )
  {
    candidateSurf = listPtr->surf;
    nextNode = listPtr->next;
    if ( targetSurf != candidateSurf && SurfsAreMergeable(candidateSurf, targetSurf) )
    {
      MergeCoplanarSurfs(targetSurf, listPtr->surf, targetSurf == (TriSurf_t *)0x512d0700 && listPtr->surf == (TriSurf_t *)0x5383ffa8);
      return 1;
    }
  }
  return 0;
}


/*
================
CoalesceVisGroup

Merges coplanar surfaces within a vis group.
================
*/
void CoalesceVisGroup( TriSurf_t **listHead )
{
  TriSurf_t **curSurfPtr;

  ValidateVisGroupList(listHead);
  BuildCoalesceBspTree(listHead);

  /* walk the linked list, merging coplanar surfaces via BSP tree search */
  curSurfPtr = listHead;
  while ( *curSurfPtr )
  {
    if ( CoalesceTreeSearch(coalesceGlob.tree, (*curSurfPtr)->mins, (*curSurfPtr)->maxs, FindAndMergeSurfInLeaf, *curSurfPtr) != 1 )
      curSurfPtr = &(*curSurfPtr)->visGroupNext;
  }

  CoalesceFreeTree();
}

} // extern "C"
