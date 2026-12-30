#include "cod2map.h"

extern "C" {


const int g_gridTreeSplitAxis[GRID_TREE_AXIS_COUNT] = { 0, 1, 0, 1, 0, 1, 2, 0, 1, 0, 1, 0, 1, 2, 0, 1, 0, 1, 0, 1, 2 };

static struct
{
  GridTreeNode_t *root;
} gridTreeGlob;


static int GridTree_ChildIndex(int nodeIndex, int side) // original name unknown
{
#line 32
  Assert( side == SIDE_FRONT || side == SIDE_BACK );
  return nodeIndex * 2 + side + 1;
}

static int GridTree_ClassifyNode(const float *mins, const float *maxs, int nodeIdx, int depth) // original name unknown
{
  int splitAxis;
  GridTreeNode_t *node;

#line 75
  Assert( depth >= 0 && depth < WINDING_TREE_LEAF_DEPTH );
  splitAxis = g_gridTreeSplitAxis[depth];
  node = &gridTreeGlob.root[nodeIdx];

  if ( maxs[splitAxis] <= node->splitValue )
    return 1;
  if ( mins[splitAxis] >= node->splitValue )
    return 0;
  return 3;
}

GridTreeNode_t *GridTree_FindNode(float *mins, float *maxs) // original name unknown
{
  int nodeIdx;
  int depth;
  int side;

  Assert( mins );
  Assert( maxs );
  Assert( gridTreeGlob.root );
  nodeIdx = 0;
  for ( depth = 0; depth < WINDING_TREE_LEAF_DEPTH; ++depth )
  {
    side = GridTree_ClassifyNode(mins, maxs, nodeIdx, depth);
    if ( side == 3 )
      break;
    nodeIdx = GridTree_ChildIndex(nodeIdx, side);
  }
  return &gridTreeGlob.root[nodeIdx];
}

TriSurf_t *GridTree_Insert(TriSurf_t *ts) // original name unknown
{
  GridTreeNode_t *node;
  TriSurf_t *oldHead;

  node = GridTree_FindNode(ts->mins, ts->maxs);

  Assert( node );
  ts->gridPrev = 0;
  oldHead = node->surfListHead;
  ts->gridNext = oldHead;
  if ( oldHead )
    oldHead->gridPrev = ts;
  node->surfListHead = ts;
  return oldHead;
}

void GridTree_Remove(TriSurf_t *ts) // original name unknown
{
  GridTreeNode_t *node;

  if ( !gridTreeGlob.root )
    return;

  if ( ts->gridNext )
    ts->gridNext->gridPrev = ts->gridPrev;
  if ( ts->gridPrev )
  {
    ts->gridPrev->gridNext = ts->gridNext;
  }
  else
  {
    node = GridTree_FindNode(ts->mins, ts->maxs);
    Assert( node );
    if ( node->surfListHead == ts )
      node->surfListHead = ts->gridNext;
  }
  ts->gridPrev = 0;
  ts->gridNext = 0;
}

void GridTree_ForEach_r( float *queryMins, float *queryMaxs, int nodeIdx, int depth, void (*callback)(TriSurf_t *) ) // original name unknown
{
  GridTreeNode_t *node;
  TriSurf_t *ts, *next;
  int splitAxis;

  node = &gridTreeGlob.root[nodeIdx];
  for ( ts = node->surfListHead; ts; ts = next )
  {
    next = ts->gridNext;
    if ( BoundsOverlap(ts->mins, ts->maxs, queryMins, queryMaxs) )
      callback(ts);
  }

  if ( depth == WINDING_TREE_LEAF_DEPTH )
    return;

  splitAxis = g_gridTreeSplitAxis[depth];
  if ( queryMins[splitAxis] <= node->splitValue )
    GridTree_ForEach_r(queryMins, queryMaxs, 2 * nodeIdx + 2, depth + 1, callback);
  if ( queryMaxs[splitAxis] >= node->splitValue )
    GridTree_ForEach_r(queryMins, queryMaxs, 2 * nodeIdx + 1, depth + 1, callback);
}

void GridTree_ForEach(float *queryMins, float *queryMaxs, void (*callback)(TriSurf_t *)) // original name unknown
{
  GridTree_ForEach_r(queryMins, queryMaxs, 0, 0, callback);
}

int GridTree_CountIntersecting_r(float *queryMins, float *queryMaxs, int nodeIdx, int depth, int maxCount) // original name unknown
{
  GridTreeNode_t *node = &gridTreeGlob.root[nodeIdx];
  TriSurf_t *ts;
  int count = 0, splitAxis;

  for ( ts = node->surfListHead; ts; ts = ts->gridNext )
  {
    if ( BoundsOverlap(ts->mins, ts->maxs, queryMins, queryMaxs) )
      if ( ++count > maxCount )
        return count;
  }

  if ( depth != WINDING_TREE_LEAF_DEPTH )
  {
    splitAxis = g_gridTreeSplitAxis[depth];
    if ( queryMins[splitAxis] <= node->splitValue )
    {
      count += GridTree_CountIntersecting_r(queryMins, queryMaxs, 2 * nodeIdx + 2, depth + 1, maxCount - count);
      if ( count > maxCount )
        return count;
    }
    if ( queryMaxs[splitAxis] >= node->splitValue )
      count += GridTree_CountIntersecting_r(queryMins, queryMaxs, 2 * nodeIdx + 1, depth + 1, maxCount - count);
  }
  return count;
}

int GridTree_CountIntersecting(float *queryMins, float *queryMaxs, int maxCount) // original name unknown
{
  return GridTree_CountIntersecting_r(queryMins, queryMaxs, 0, 0, maxCount);
}

GridTreeNode_t *GridTree_Init(void) // original name unknown
{
#line 225
  Assert( gridTreeGlob.root == NULL );
  gridTreeGlob.root = (GridTreeNode_t *)operator new(sizeof(GridTreeNode_t) * GRID_TREE_MAX_NODES);
  return gridTreeGlob.root;
}

void GridTree_Shutdown(void) // original name unknown
{
  Assert( gridTreeGlob.root );
  operator delete(gridTreeGlob.root);
  gridTreeGlob.root = 0;
}

void SetGridDivisionPoints_r(int nodeIdx, float *mins, float *maxs, int depth) // original name unknown
{
  int splitAxis;
  GridTreeNode_t *nodes;
  float childMins[3], childMaxs[3];

  splitAxis = g_gridTreeSplitAxis[depth];
  nodes = gridTreeGlob.root;
  nodes[nodeIdx].splitValue = (mins[splitAxis] + maxs[splitAxis]) * 0.5f;
  nodes[nodeIdx].surfListHead = NULL;

  if ( depth != WINDING_TREE_LEAF_DEPTH )
  {
    VectorCopy(mins, childMins);
    VectorCopy(maxs, childMaxs);
    childMins[splitAxis] = nodes[nodeIdx].splitValue;
    childMaxs[splitAxis] = nodes[nodeIdx].splitValue;
    SetGridDivisionPoints_r(2 * nodeIdx + 2, mins, childMaxs, depth + 1);
    SetGridDivisionPoints_r(2 * nodeIdx + 1, childMins, maxs, depth + 1);
  }
}

void SetGridDivisionPoints(float *mins, float *maxs) // original name unknown
{
#line 65
  Assert( gridTreeGlob.root );
  SetGridDivisionPoints_r(0, mins, maxs, 0);
}

}
