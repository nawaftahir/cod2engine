/*
facebsp.c — Face BSP tree building

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"
#include <windows.h>
#define CLASSIFY_COPLANAR 0x80000000


int    c_faceLeafs;
char   g_bspTreeByte0;
static const float k_classifyDotThresholds[3] = { 0.96592581f, 0.99144489f, 1.0 };
static const float k_classifyDistTolerance[3] = { 0.0099999998f, 0.02f, 0.1f };
static const float k_classifyDistSqThreshold[3] = { 0.040000003f, 0.0025000002f, 0.0 };
static const float k_classifyMaxExtent[3] = { 1.0, 0.2f, 0.0 };

/* 99fb5c..99fb68; names unknown */
static struct
{
  float *minDists;
  float *maxDists;
  float *coplanarDists;
} splitGlob;


int FloatCompare(const void *va, const void *vb);
static int ClassifyWindingAgainstPlane(bspface_t *face, int axis, float *planeNormal, float planeDist);
static __inline int CheckPlaneAgainstAllWindings(const float *plane, bspface_t *list, int axis);
static void SelectSplitPlane_DirectEval(int axis, int *evalResult, bspface_t *list);


static int FaceScore(int splits, int facing);
static void SelectSplitPlane_EvaluateAxes(int *evalResult, bspface_t *windingList, int faceCount, int axis);
int FloatCompare(const void *va, const void *vb);
static int ClassifyWindingAgainstPlane(bspface_t *face, int axis, float *planeNormal, float planeDist);

int FloatCompare(const void *va, const void *vb);
static int ClassifyWindingAgainstPlane(bspface_t *face, int axis, float *planeNormal, float planeDist);
static __inline int CheckPlaneAgainstAllWindings(const float *plane, bspface_t *list, int axis);
static void SelectSplitPlane_DirectEval(int axis, int *evalResult, bspface_t *list);

static bspface_t *AllocBspFace(void)
{
  bspface_t *f;

  f = malloc(sizeof(*f));
  memset(f, 0, sizeof(*f));
  return f;
}


void FreeBspFace(bspface_t *f)
{
	if ( f->w ) {
		FreeWinding( f->w );
	}
	free( f );
}


static int FaceScore(int splits, int facing)
{
  return facing - 2 * splits;
}


static int ClassifyWindingAgainstPlane(bspface_t *face, int axis, float *planeNormal, float planeDist)
{
  float minDist, maxDist;
  float negMax;
  float *faceNormal;

  WindingPlaneDistExtent(face->w, planeNormal, planeDist, &minDist, &maxDist);
  negMax = -k_classifyMaxExtent[axis];

  /* coplanar or near-coplanar — check dot product threshold */
  if ( minDist > negMax && maxDist < k_classifyMaxExtent[axis]
    || (minDist * minDist < k_classifyDistSqThreshold[axis] || maxDist * maxDist < k_classifyDistSqThreshold[axis])
    && (faceNormal = MAP_PLANE(face->planenum)->normal, Vec3Dot(faceNormal, planeNormal)) > k_classifyDotThresholds[axis] )
    return CLASSIFY_COPLANAR;

  /* entirely in front */
  if ( -k_classifyDistTolerance[axis] < minDist )
    return 0;

  /* entirely behind */
  if ( maxDist < k_classifyDistTolerance[axis] )
    return 1;

  /* near-coplanar edge cases */
  if ( minDist > negMax || maxDist < k_classifyMaxExtent[axis] )
    return CLASSIFY_COPLANAR;
  return 3;
}


/*
================
SelectSplitPlane_EvaluateAxes

Axis-based split plane selection — sweeps sorted min/max arrays
to find optimal split distance.
================
*/
static __inline int CheckPlaneAgainstAllWindings(const float *plane, bspface_t *list, int axis)
{
  bspface_t *w;
  for ( w = list; w; w = w->next )
  {
    if ( ClassifyWindingAgainstPlane(w, axis, (float *)plane, plane[3]) == CLASSIFY_COPLANAR )
      return 0;
  }
  return 1;
}


/*
================
SelectSplitPlane_DirectEval

Evaluates all winding planes directly — score = facing - 2*splits.
================
*/
static void SelectSplitPlane_DirectEval(int axis, int *evalResult, bspface_t *list)
{
  bspface_t *split, *check;
  plane_t *plane;
  int side, facing, splits, front, back, value;

  for ( split = list; split; split = split->next )
  {
    plane = MAP_PLANE(split->planenum);
    facing = 0;
    splits = 0;
    front = 0;
    back = 0;
    for ( check = list; check; check = check->next )
    {
      if ( split->planenum == check->planenum )
      {
        facing++;
        continue;
      }
      side = ClassifyWindingAgainstPlane(check, axis, plane->normal, plane->dist);
      switch ( side )
      {
      case 0:
        front++;
        break;
      case 1:
        back++;
        break;
      case 3:
        splits++;
        break;
      case CLASSIFY_COPLANAR:
        goto next_split;
      default:
#line 193
        AssertFailFatal( "unhandled side" );
        break;
      }
    }

    value = FaceScore(splits, facing);
    if ( value > evalResult[1] || (value == evalResult[1] && splits < evalResult[2]) )
    {
      evalResult[0] = split->planenum;
      evalResult[1] = value;
      evalResult[2] = splits;
    }
  next_split: ;
  }
}


static void SelectSplitPlane_EvaluateAxes(int *evalResult, bspface_t *windingList, int faceCount, int axis)
{
  bspface_t *w;
  int axialMinMaxCount, axialCoplanarCount;
  int minIdx, maxIdx, copIdx;
  int frontCount, backCount, splitCount, coplanarCount;
  int minsConsumed, coplanarConsumed;
  float curDist, nextDist;
  float lo, hi;
  int score;
  int found;
  float testPlane[4];
  float bestPlane[4];
  int i, j;

  #define SPLIT_MIN_EXTENT 0.001f

  found = 0;
  for ( i = 0; i < 3; ++i )
  {
    axialCoplanarCount = 0;
    axialMinMaxCount = 0;
    for ( w = windingList; w; w = w->next )
    {
      lo = w->w->p[0][i];
      hi = w->w->p[0][i];
      for ( j = 0; j < w->w->numpoints; j++ )
      {
        if ( lo > w->w->p[j][i] )
          lo = w->w->p[j][i];
        else if ( hi < w->w->p[j][i] )
          hi = w->w->p[j][i];
      }
      if ( hi - lo < SPLIT_MIN_EXTENT )
      {
        splitGlob.coplanarDists[axialCoplanarCount++] = (hi + lo) * 0.5f;
      }
      else
      {
        splitGlob.minDists[axialMinMaxCount] = lo;
        splitGlob.maxDists[axialMinMaxCount] = hi;
        axialMinMaxCount++;
      }
    }
#line 284
    Assert( axialMinMaxCount <= faceCount );
#line 285
    Assert( axialCoplanarCount <= faceCount );
#line 286
    Assert( axialMinMaxCount + axialCoplanarCount == faceCount );

    qsort(splitGlob.minDists, axialMinMaxCount, sizeof(float), FloatCompare);
    qsort(splitGlob.maxDists, axialMinMaxCount, sizeof(float), FloatCompare);
    qsort(splitGlob.coplanarDists, axialCoplanarCount, sizeof(float), FloatCompare);

    coplanarCount = 0;
    frontCount = 0;
    backCount = faceCount;
    splitCount = 0;
    minIdx = 0;
    maxIdx = 0;
    copIdx = 0;
    minsConsumed = 0;
    coplanarConsumed = 0;

    nextDist = (splitGlob.minDists[0] < splitGlob.coplanarDists[0]) ? splitGlob.minDists[0] : splitGlob.coplanarDists[0];

    while ( nextDist < FLT_MAX )
    {
      curDist = nextDist;
      nextDist = FLT_MAX;

      splitCount += minsConsumed;
      backCount -= minsConsumed;

      minsConsumed = 0;
      for ( ; minIdx < axialMinMaxCount && splitGlob.minDists[minIdx] == curDist; minIdx++ )
        minsConsumed++;
      if ( minIdx < axialMinMaxCount && splitGlob.minDists[minIdx] < FLT_MAX )
        nextDist = splitGlob.minDists[minIdx];

      while ( maxIdx < axialMinMaxCount && splitGlob.maxDists[maxIdx] == curDist )
      {
        frontCount++;
        splitCount--;
        maxIdx++;
      }
      if ( maxIdx < axialMinMaxCount && splitGlob.maxDists[maxIdx] < nextDist )
        nextDist = splitGlob.maxDists[maxIdx];

      frontCount += coplanarConsumed;
      coplanarCount -= coplanarConsumed;

      coplanarConsumed = 0;
      for ( ; copIdx < axialCoplanarCount && splitGlob.coplanarDists[copIdx] == curDist; copIdx++ )
        coplanarConsumed++;
      coplanarCount += coplanarConsumed;
      backCount -= coplanarConsumed;
      if ( copIdx < axialCoplanarCount && splitGlob.coplanarDists[copIdx] < nextDist )
        nextDist = splitGlob.coplanarDists[copIdx];

#line 356
      Assert( coplanarCount + frontCount + backCount + splitCount == faceCount );
#line 357
      Assert( coplanarCount >= 0 );
#line 358
      Assert( frontCount >= 0 );
#line 359
      Assert( backCount >= 0 );
#line 360
      Assert( splitCount >= 0 );

      if ( frontCount && backCount && abs(frontCount - backCount) >= faceCount / 2 )
      {
        score = FaceScore(splitCount, coplanarCount);
        if ( score > evalResult[1] || (score == evalResult[1] && splitCount < evalResult[2]) )
        {
          VectorClear(testPlane);
          testPlane[i] = 1.0f;
          testPlane[3] = curDist;

          if ( CheckPlaneAgainstAllWindings(testPlane, windingList, axis) )
          {
            evalResult[1] = score;
            evalResult[2] = splitCount;
            VectorCopy4(testPlane, bestPlane);
            found = 1;
          }
        }
      }

    }
  }

  if ( found )
    *evalResult = FindFloatPlane(bestPlane, bestPlane[3]);
}


/* FloatCompare: qsort callback */
int FloatCompare(const void *va, const void *vb)
{
  float diff;

  diff = *(const float *)va - *(const float *)vb;
  if ( diff < 0.0f )
    return -1;
  return diff > 0.0f;
}


/*
================
SelectSplitPlane_Optimized

Optimized BSP split plane selection. Used when useOptimizedSplit is non-zero.
Algorithm: 0 windings → leaf (-1), 1 winding → that plane,
small sets (<=64) or small bounds → direct evaluation,
otherwise sweep each axis (X/Y/Z) to find optimal split.
================
*/
static int SelectSplitPlane_Optimized(node_t *node, int windingCount, bspface_t *windingList)
{
  int axis;
  int bestPlane;
  int evalResult[3];
  int useDirectEval;

  if ( !windingCount )
    return -1;
  if ( windingCount == 1 )
    return windingList->planenum;

  bestPlane = -1;
  evalResult[0] = bestPlane;
  evalResult[1] = INT_MIN;
  evalResult[2] = INT_MAX;

  /* use direct eval for small counts or small spatial bounds */
  useDirectEval = 0;
  if ( windingCount <= 64 ||
    (node->maxs[0] - node->mins[0] < blockSize && node->maxs[1] - node->mins[1] < blockSize) )
    useDirectEval = 1;

  /* try each axis */
  for ( axis = 0; axis < 3 && evalResult[0] < 0; axis++ )
  {
    if ( useDirectEval )
      SelectSplitPlane_DirectEval(axis, evalResult, windingList);
    SelectSplitPlane_EvaluateAxes(evalResult, windingList, windingCount, axis);

    if ( evalResult[0] < 0 && !useDirectEval )
      SelectSplitPlane_DirectEval(axis, evalResult, windingList);
  }

  return evalResult[0];
}


/*
================
SelectSplitPlaneNum

Block-based BSP plane selection. Two modes:
1. blockSize == 0: scores all winding planes directly
2. blockSize != 0: creates axis-aligned planes at block boundaries
================
*/
int SelectSplitPlaneNum(node_t *node, bspface_t *windingList, int axis)
{
  bspface_t *check, *split;
  plane_t *plane;
  float normal[3];
  int bestValue, facing, splits, value;
  bspface_t *bestSplit;
  float dist;
  int planenum;
  int i;

  if ( blockSize != 0.0f )
  {
    for ( i = 0; i < 2; i++ )
    {
      dist = blockSize * ((float)floor(node->mins[i] / blockSize) + 1.0f);
      if ( dist < node->maxs[i] )
      {
        VectorClear(normal);
        normal[i] = 1.0f;
        dist = I_fround((node->maxs[i] + node->mins[i]) / blockSize * 0.5f) * blockSize;
#line 455
        AssertFatal( dist > node->mins[i] );
#line 456
        AssertFatal( dist < node->maxs[i] );
        planenum = FindFloatPlane(normal, dist);
#line 458
        Assert( (planenum & 1) == 0 );
        return planenum;
      }
    }
  }

  bestValue = INT_MIN;
  bestSplit = windingList;
  for ( check = windingList; check; check = check->next )
    check->checked = 0;

  for ( split = windingList; split; split = split->next )
  {
    if ( split->checked )
      continue;

    plane = MAP_PLANE(split->planenum);
    splits = 0;
    facing = 0;

    for ( check = windingList; check; check = check->next )
    {
      if ( check->planenum == split->planenum )
      {
        facing++;
        check->checked = 1;
      }
      else
      {
        int side = ClassifyWindingAgainstPlane(check, axis, plane->normal, plane->dist);
        if ( side == CLASSIFY_COPLANAR )
          goto next_split;
        if ( side == 3 )
          splits++;
      }
    }

    value = FaceScore(splits, facing);
    if ( plane->type < PLANE_NON_AXIAL )
      value += AXIAL_PLANE_BONUS;
    value += split->priority;
    if ( value > bestValue )
    {
      bestValue = value;
      bestSplit = split;
    }

  next_split: ;
  }

  if ( !bestSplit )
    return -1;
  return bestSplit->planenum;
}


int CountFaceList(bspface_t *list)
{
	int		c;
	c = 0;
	for ( ; list ; list = list->next ) {
		c++;
	}
	return c;
}


/*
================
BuildFaceTree_r

Recursively partitions face list to build BSP tree.
Selects a split plane, partitions the face list into front/back/coplanar,
allocates child nodes, copies parent bounds, tightens axis-aligned splits,
and recurses into both children.
================
*/
void BuildFaceTree_r(node_t *node, bspface_t *list, int faceCount)
{
  #define SPLIT_CLIP_EPSILON 0.2f
  bspface_t *lists[2];
  int counts[2];
  bspface_t *cur, *next, *f;
  winding_t *fw, *bw;
  plane_t *plane;
  int splitPlane, ax, i, side;

  if ( useOptimizedSplit )
  {
    splitPlane = SelectSplitPlane_Optimized(node, faceCount, list);
  }
  else
  {
    for ( ax = 0; ax < 3; ax++ )
    {
      splitPlane = SelectSplitPlaneNum(node, list, ax);
      if ( splitPlane >= 0 )
        break;
    }
  }

  if ( splitPlane == -1 )
  {
    node->planenum = -1;
    c_faceLeafs++;
    return;
  }
  node->planenum = splitPlane;
  plane = MAP_PLANE(splitPlane);

  lists[0] = NULL;
  lists[1] = NULL;
  counts[0] = 0;
  counts[1] = 0;

  for ( cur = list; cur; cur = next )
  {
    next = cur->next;

    if ( cur->planenum == node->planenum )
    {
      FreeBspFace(cur);
      continue;
    }

    side = WindingOnPlaneSide(cur->w, plane->normal, plane->dist);
    if ( side == 3 )
    {
      ClipWindingEpsilon(cur->w, plane->normal, plane->dist, SPLIT_CLIP_EPSILON, &fw, &bw, 0);
      if ( fw )
      {
        f = AllocBspFace();
        f->w = fw;
        f->next = lists[0];
        f->planenum = cur->planenum;
        f->priority = cur->priority;
        lists[0] = f;
        counts[0]++;
      }
      if ( bw )
      {
        f = AllocBspFace();
        f->w = bw;
        f->next = lists[1];
        f->planenum = cur->planenum;
        f->priority = cur->priority;
        lists[1] = f;
        counts[1]++;
      }
      FreeBspFace(cur);
    }
    else if ( side == 0 )
    {
      cur->next = lists[0];
      lists[0] = cur;
      counts[0]++;
    }
    else if ( side == 1 )
    {
      cur->next = lists[1];
      lists[1] = cur;
      counts[1]++;
    }
  }

  for ( i = 0; i < 2; i++ )
  {
    node->children[i] = AllocNode();
    node->children[i]->parent = node;
    VectorCopy(node->mins, node->children[i]->mins);
    VectorCopy(node->maxs, node->children[i]->maxs);
  }

  for ( i = 0; i < 3; i++ )
  {
    if ( plane->normal[i] == 1.0f )
    {
      node->children[0]->mins[i] = plane->dist;
      node->children[1]->maxs[i] = plane->dist;
      break;
    }
  }

  for ( i = 0; i < 2; i++ )
    BuildFaceTree_r(node->children[i], lists[i], counts[i]);
  #undef SPLIT_CLIP_EPSILON
}


/*
================
FaceBSP

Creates initial BSP tree structure from winding list.
Iterates through collected windings, computes overall bounds, creates
the root node, and kicks off recursive BSP construction.
================
*/
tree_t *FaceBSP(bspface_t *windingList)
{
  bspface_t *f;
  int windingCount;
  tree_t *tree;
  int i;

  qprintf("--- FaceBSP---\n");
  tree = AllocTree();

  windingCount = 0;
  for ( f = windingList; f; f = f->next )
  {
    windingCount++;
    for ( i = 0; i < f->w->numpoints; i++ )
      AddPointToBounds(f->w->p[i], tree->mins, tree->maxs);
  }

  qprintf("%5i faces\n", windingCount);

  tree->headnode = AllocNode();
  VectorCopy(tree->mins, tree->headnode->mins);
  VectorCopy(tree->maxs, tree->headnode->maxs);

  c_faceLeafs = 0;

  if ( useOptimizedSplit )
  {
    splitGlob.coplanarDists = (float *)malloc(windingCount * sizeof(float));
    splitGlob.minDists = (float *)malloc(windingCount * sizeof(float));
    splitGlob.maxDists = (float *)malloc(windingCount * sizeof(float));
    BuildFaceTree_r(tree->headnode, windingList, windingCount);
    free(splitGlob.maxDists);
    free(splitGlob.minDists);
    free(splitGlob.coplanarDists);
  }
  else
  {
    BuildFaceTree_r(tree->headnode, windingList, windingCount);
  }

  qprintf("%5i leafs\n", c_faceLeafs);
  return tree;
}


bspface_t *BspFaceForPortal(portal_t *p)
{
  bspface_t *f;

  f = malloc(sizeof(*f));
  memset(f, 0, sizeof(*f));
  f->w = CopyWinding(p->winding);
  f->planenum = p->hint->planenum & ~1;
  return f;
}


/* MakeStructuralBspFaceList */
bspface_t *MakeStructuralBspFaceList(bspbrush_t *list)
{
  bspbrush_t *b;
  int i;
  bspface_t *f, *flist;

  flist = NULL;
  for ( b = list; b; b = b->next )
  {
    if ( b->opaque )
      continue;
    for ( i = 0; i < b->sideCount; i++ )
    {
      winding_t *w = b->sides[i].winding;
      if ( !w )
        continue;
      f = malloc(sizeof(*f));
      memset(f, 0, sizeof(*f));
      f->w = CopyWinding(w);
      f->planenum = b->sides[i].planenum & ~1;
      f->next = flist;
      flist = f;
    }
  }
  return flist;
}


/* MakeVisibleBspFaceList */
bspface_t *MakeVisibleBspFaceList(bspbrush_t *list)
{
  bspbrush_t *b;
  int i;
  bspface_t *f, *flist;

  flist = NULL;
  for ( b = list; b; b = b->next )
  {
    if ( b->opaque && !b->forceVisible )
      continue;
    for ( i = 0; i < b->sideCount; i++ )
    {
      winding_t *w = b->sides[i].visibleHull;
      if ( !w )
        continue;
      if ( b->opaque && !(b->sides[i].shaderInfo->surfaceFlags & CONTENTS_NODROP) )
        continue;
      f = malloc(sizeof(*f));
      memset(f, 0, sizeof(*f));
      f->w = CopyWinding(w);
      f->planenum = b->sides[i].planenum & ~1;
      f->next = flist;
      flist = f;
    }
  }
  return flist;
}


/*
================
ClassifyWindingAgainstPlane

Determines how a winding relates to a split plane.
Returns: 0=FRONT, 1=BACK, 3=SPLIT, CLASSIFY_COPLANAR=skip
================
*/


