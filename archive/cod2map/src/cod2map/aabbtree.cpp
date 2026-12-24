#include "cod2map.h"
#include "../src/universal/assertive.h"

#define MIDF(a, b) (((a) + (b)) * 0.5f)
#undef Assert
#undef AssertFatal
#define ABT_ASSERT(cond, flag, fatal) \
	if ( 1 ) { static char s_assertDisable = 0; \
		if ( !(cond) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( #cond, __FILE__, __LINE__, fatal, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = 1; \
				break; \
			} \
		} \
	} else (void)0
#define Assert(cond, flag) ABT_ASSERT(cond, flag, 0)
#define AssertFatal(cond, flag) ABT_ASSERT(cond, flag, 1)

extern "C" {

int CompareFunction(const void *a, const void *b)
{
  float diff = *(const float *)a - *(const float *)b;
  if ( diff < 0.0f )
    return -1;
  if ( diff > 0.0f )
    return 1;
  return 0;
}


// retail .bss order (0x461780..0x461799)
static int aabbTreeCount = 0;
static float *g_aabbSortMaxs = NULL;
static float *g_aabbSortMins = NULL;
static float *g_aabbSortEqual = NULL;

static qboolean AabbFindBestSplitPlane(float *itemMins, float *itemMaxs, int *indices, int count, int *outBestAxis, float *outSplitPos)
{
  int equalCount;
  float nextSplitPos;
  int sideSplitCount, sideOnCount, sideFrontCount, sideBackCount, minsStep;
  float currentSplitPos;
  int prevEqualStep, minsIdx, maxsIdx, equalIdx, bestScore;
  int axisScale[3];
  float overallMins[3], overallMaxs[3];
  int i, j, axis, longestAxis, sortCount, equalStep, score;
  float candidateRange, splitDist;

  ClearBounds(overallMins, overallMaxs);
  for ( i = 0; i < count; ++i )
    ExpandBounds(&itemMins[indices[i] * 3], &itemMaxs[indices[i] * 3], overallMins, overallMaxs);
  longestAxis = 0;
  if ( (overallMaxs[1] - overallMins[1]) < (overallMaxs[0] - overallMins[0]) )
    longestAxis = 1;
  if ( (overallMaxs[2] - overallMins[2]) < (overallMaxs[longestAxis] - overallMins[longestAxis]) )
    longestAxis = 2;
  for ( j = 0; j < 3; ++j )
  {
    candidateRange = (overallMaxs[j] - overallMins[j] + 1.0f) * 10.0f / (overallMaxs[longestAxis] - overallMins[longestAxis] + 1.0f);
    axisScale[j] = I_fceil(candidateRange);
  }

  bestScore = INT_MIN;
  for ( axis = 0; axis < 3; ++axis )
  {
    sortCount = 0;
    equalCount = 0;
    for ( i = 0; i < count; ++i )
    {
      if ( itemMins[3 * indices[i] + axis] == itemMaxs[3 * indices[i] + axis] )
      {
        g_aabbSortEqual[equalCount] = itemMins[3 * indices[i] + axis];
        equalCount++;
      }
      else
      {
        g_aabbSortMins[sortCount] = itemMins[3 * indices[i] + axis];
        g_aabbSortMaxs[sortCount] = itemMaxs[3 * indices[i] + axis];
        sortCount++;
      }
    }

    qsort(g_aabbSortMins, sortCount, sizeof(*g_aabbSortMins), CompareFunction);
    qsort(g_aabbSortMaxs, sortCount, sizeof(*g_aabbSortMaxs), CompareFunction);
    qsort(g_aabbSortEqual, equalCount, sizeof(*g_aabbSortEqual), CompareFunction);

    sideFrontCount = 0;
    sideBackCount = count;
    sideSplitCount = 0;
    sideOnCount = 0;
    minsIdx = 0;
    maxsIdx = 0;
    equalIdx = 0;
    minsStep = 0;
    prevEqualStep = 0;
    nextSplitPos = I_fmin(g_aabbSortMins[0], g_aabbSortEqual[0]);

    while ( nextSplitPos < FLT_MAX )
    {
      currentSplitPos = nextSplitPos;
      sideSplitCount += minsStep;
      sideBackCount -= minsStep;
      nextSplitPos = FLT_MAX;
      minsStep = 0;

      if ( minsIdx < sortCount )
      {
        while ( minsIdx < sortCount && g_aabbSortMins[minsIdx] == currentSplitPos )
        {
          ++minsStep;
          ++minsIdx;
        }
        if ( minsIdx < sortCount && g_aabbSortMins[minsIdx] < FLT_MAX )
          nextSplitPos = g_aabbSortMins[minsIdx];
      }

      if ( maxsIdx < sortCount )
      {
        while ( maxsIdx < sortCount && g_aabbSortMaxs[maxsIdx] == currentSplitPos )
        {
          ++sideFrontCount;
          --sideSplitCount;
          ++maxsIdx;
        }
        if ( maxsIdx < sortCount && g_aabbSortMaxs[maxsIdx] < nextSplitPos )
          nextSplitPos = g_aabbSortMaxs[maxsIdx];
      }

      sideFrontCount += prevEqualStep;
      sideOnCount -= prevEqualStep;
      prevEqualStep = 0;
      while ( equalIdx < equalCount && g_aabbSortEqual[equalIdx] == currentSplitPos )
      {
        ++prevEqualStep;
        ++equalIdx;
      }
      sideOnCount += prevEqualStep;
      sideBackCount -= prevEqualStep;
      if ( equalIdx < equalCount && g_aabbSortEqual[equalIdx] < nextSplitPos )
        nextSplitPos = g_aabbSortEqual[equalIdx];
#line 146
      Assert(sideFrontCount + sideBackCount + sideSplitCount + sideOnCount == count, g_aabbAssert_sideAll);
#line 147
      Assert(sideFrontCount >= 0, g_aabbAssert_sideFront);
#line 148
      Assert(sideBackCount >= 0, g_aabbAssert_sideBack);
#line 149
      Assert(sideSplitCount >= 0, g_aabbAssert_sideSplit);
#line 150
      Assert(sideOnCount >= 0, g_aabbAssert_sideOn);
      if ( sideFrontCount > 1 && sideBackCount > 1 )
      {
        score = axisScale[axis] - 4 * sideSplitCount - sideOnCount + count - abs(sideFrontCount - sideBackCount);
        if ( !sideOnCount && !sideSplitCount && !minsStep )
        {
          splitDist = nextSplitPos - currentSplitPos;
          score += I_fround(splitDist);
        }
        if ( score > bestScore )
        {
          bestScore = score;
          *outBestAxis = axis;
          if ( sideOnCount || sideSplitCount || minsStep )
            *outSplitPos = currentSplitPos;
          else
            *outSplitPos = (currentSplitPos + nextSplitPos) * 0.5f;
        }
      }
    }
  }
  return bestScore != INT_MIN;
}
static float AabbAddedVolume(const float *addedMins, const float *addedMaxs, const float *mins, const float *maxs)
{
  float expandedMins[3], expandedMaxs[3];
  float expandedVolume, baseVolume;

  VectorCopy(mins, expandedMins);
  VectorCopy(maxs, expandedMaxs);
  ExpandBounds(addedMins, addedMaxs, expandedMins, expandedMaxs);
  expandedVolume = (expandedMaxs[0] - expandedMins[0]) * (expandedMaxs[1] - expandedMins[1]) * (expandedMaxs[2] - expandedMins[2]);
  baseVolume = (maxs[0] - mins[0]) * (maxs[1] - mins[1]) * (maxs[2] - mins[2]);
  return expandedVolume - baseVolume;
}
static qboolean AabbPartitionItems(int count, AabbTreeBuilder_t *options, int *remap, int *midStart, int *lastStart)
{
  float (*mins)[3];
  float (*maxs)[3];
  int splitAxis;
  float splitDist;
  float bounds[2][2][3];
  int bot;
  int top;
  int mid;
  int swapCache;

  mins = (float (*)[3])options->itemMins;
  maxs = (float (*)[3])options->itemMaxs;
  if ( !AabbFindBestSplitPlane(mins[0], maxs[0], remap, count, &splitAxis, &splitDist) )
    return 0;
  ClearBounds(bounds[0][0], bounds[0][1]);
  ClearBounds(bounds[1][0], bounds[1][1]);
  bot = 0;
  top = count - 1;
  while ( bot <= top )
  {
    while ( bot <= top && maxs[remap[bot]][splitAxis] <= splitDist && mins[remap[bot]][splitAxis] < splitDist )
    {
      ExpandBounds(mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1]);
      bot++;
    }
    while ( bot <= top && mins[remap[top]][splitAxis] >= splitDist && maxs[remap[top]][splitAxis] > splitDist )
    {
      ExpandBounds(mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1]);
      top--;
    }
    if ( bot > top )
      break;
    if ( (mins[remap[bot]][splitAxis] >= splitDist && maxs[remap[bot]][splitAxis] > splitDist)
      || (maxs[remap[top]][splitAxis] <= splitDist && mins[remap[top]][splitAxis] < splitDist) )
    {
      swapCache = remap[bot];
      remap[bot] = remap[top];
      remap[top] = swapCache;
    }
    else
    {
      for ( mid = bot; mid < top; mid++ )
      {
        if ( mins[remap[mid]][splitAxis] >= splitDist && maxs[remap[mid]][splitAxis] > splitDist )
        {
          swapCache = remap[mid];
          remap[mid] = remap[top];
          remap[top] = swapCache;
          break;
        }
        if ( maxs[remap[mid]][splitAxis] <= splitDist && mins[remap[mid]][splitAxis] < splitDist )
        {
          swapCache = remap[mid];
          remap[mid] = remap[bot];
          remap[bot] = swapCache;
          break;
        }
      }
      if ( mid == top )
        break;
    }
  }
  if ( bot <= top && (bot < options->minPartitionSize || top - bot + 1 < options->minPartitionSize || count - top - 1 < options->minPartitionSize) )
  {
    while ( bot <= top )
    {
      while ( bot <= top )
      {
        if ( !(AabbAddedVolume(mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1]) <= AabbAddedVolume(mins[remap[bot]], maxs[remap[bot]], bounds[1][0], bounds[1][1])) )
          break;
        ExpandBounds(mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1]);
        bot++;
      }
      while ( bot <= top )
      {
        if ( !(AabbAddedVolume(mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1]) <= AabbAddedVolume(mins[remap[top]], maxs[remap[top]], bounds[0][0], bounds[0][1])) )
          break;
        ExpandBounds(mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1]);
        top--;
      }
      if ( bot < top )
      {
        swapCache = remap[bot];
        remap[bot] = remap[top];
        remap[top] = swapCache;
        bot++;
        top--;
      }
      else if ( bot == top )
      {
        if ( 2 * bot < count )
          bot++;
        else
          top--;
      }
    }
  }
  if ( !bot || bot == count )
    return 0;
  *midStart = bot;
  *lastStart = top + 1;
  return 1;
}
static AabbTreeNode_t *AabbAllocNode(AabbTreeBuilder_t *builder)
{
  if ( aabbTreeCount == builder->maxNodes )
    Error("More than %i AABB nodes needed\n", builder->maxNodes);

  return &builder->nodes[++aabbTreeCount - 1];
}


/* split plane search over item bounds */
static void AabbBuildSubtree(AabbTreeNode_t *parent, AabbTreeBuilder_t *builder, int *indices, int offset, int count)
{
  int frontCount, midStart;
  AabbTreeNode_t *node;

  if ( count > builder->minLeafItems && AabbPartitionItems(count, builder, &indices[offset], &frontCount, &midStart) )
  {
    node = AabbAllocNode(builder);
    node->firstItem = parent->firstItem + offset;
    node->itemCount = frontCount;
    if ( frontCount < midStart )
    {
      node = AabbAllocNode(builder);
      node->firstItem = parent->firstItem + frontCount + offset;
      node->itemCount = midStart - frontCount;
    }
    node = AabbAllocNode(builder);
    node->firstItem = parent->firstItem + midStart + offset;
    node->itemCount = count - midStart;
  }
  else
  {
    node = AabbAllocNode(builder);
    node->firstItem = parent->firstItem + offset;
    node->itemCount = count;
  }
}


void AabbBuildTree_r(AabbTreeNode_t *tree, AabbTreeBuilder_t *builder, int *indices)
{
  int frontCount, midStart;
  int childIndex;
  AabbTreeNode_t *children;
  AabbTreeNode_t *child;

#line 370
  Assert(tree->itemCount, g_aabbAssert_itemCount);

  tree->firstChild = aabbTreeCount;
  tree->childCount = 0;

  if ( tree->itemCount <= builder->minLeafItems )
    return;

  if ( !AabbPartitionItems(tree->itemCount, builder, indices, &frontCount, &midStart) )
    return;

  children = &builder->nodes[aabbTreeCount];
#line 382
  AssertFatal(tree->firstChild == aabbTreeCount, g_aabbAssert_firstChild);

  AabbBuildSubtree(tree, builder, indices, 0, frontCount);
  if ( frontCount < midStart )
    AabbBuildSubtree(tree, builder, indices, frontCount, midStart - frontCount);
  AabbBuildSubtree(tree, builder, indices, midStart, tree->itemCount - midStart);
  tree->childCount = aabbTreeCount - tree->firstChild;

  for ( childIndex = 0; childIndex < tree->childCount; childIndex++ )
  {
    child = &children[childIndex];
    AabbBuildTree_r(child, builder, indices + child->firstItem - tree->firstItem);
  }
}


int AabbBuildTree(AabbTreeBuilder_t *builder)
{
  int indicesLocal[0x8000];
  float sortedBounds[3][0x8000];
  int *indices;
  int i;
  char *itemCopy;
  float *boundsCopy;

  if ( builder->itemCount <= sizeof(indicesLocal) / sizeof(indicesLocal[0]) )
  {
    indices = indicesLocal;
    g_aabbSortMins = sortedBounds[0];
    g_aabbSortMaxs = sortedBounds[1];
    g_aabbSortEqual = sortedBounds[2];
  }
  else
  {
    indices = new int[builder->itemCount];
    g_aabbSortMins = new float[builder->itemCount];
    g_aabbSortMaxs = new float[builder->itemCount];
    g_aabbSortEqual = new float[builder->itemCount];
  }

  for ( i = 0; i < builder->itemCount; i++ )
    indices[i] = i;

  builder->nodes[0].firstItem = 0;
  builder->nodes[0].itemCount = builder->itemCount;
  aabbTreeCount = 1;
  AabbBuildTree_r(builder->nodes, builder, indices);

  itemCopy = new char[builder->itemStride * builder->itemCount];
  memcpy(itemCopy, builder->itemData, builder->itemStride * builder->itemCount);
  for ( i = 0; i < builder->itemCount; i++ )
    memcpy((char *)builder->itemData + builder->itemStride * i, itemCopy + builder->itemStride * indices[i], builder->itemStride);
  delete[] itemCopy;

  if ( builder->hasBoundsData )
  {
    boundsCopy = new float[3 * builder->itemCount];
    memcpy(boundsCopy, builder->itemMins, 3 * sizeof(float) * builder->itemCount);
    for ( i = 0; i < builder->itemCount; i++ )
      VectorCopy(&boundsCopy[3 * indices[i]], &builder->itemMins[3 * i]);
    memcpy(boundsCopy, builder->itemMaxs, 3 * sizeof(float) * builder->itemCount);
    for ( i = 0; i < builder->itemCount; i++ )
      VectorCopy(&boundsCopy[3 * indices[i]], &builder->itemMaxs[3 * i]);
    delete[] boundsCopy;
  }

  if ( indices != indicesLocal )
  {
    delete[] indices;
    delete[] g_aabbSortMins;
    delete[] g_aabbSortMaxs;
    delete[] g_aabbSortEqual;
  }
  return aabbTreeCount;
}

} // extern "C"
