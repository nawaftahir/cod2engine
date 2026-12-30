#ifdef COD2MAP
#include "cod2map.h"
#include "../src/universal/assertive.h"
#else
#include "aabbtree.h"
#include "../libs/cmdlib/cmdlib.h"
#endif

#if defined(COD2RAD) && !defined(_WIN64)
int Geo_CompareFloat(const void *a, const void *b);

extern "C" {
#else
extern "C" {

int Geo_CompareFloat(const void *a, const void *b)
{
  float diff = *(const float *)a - *(const float *)b;
  if ( diff < 0.0f )
    return -1;
  if ( diff > 0.0f )
    return 1;
  return 0;
}
#endif

static int aabbTreeCount;
static float *sortedMins;
static float *sortedMaxs;
static float *sortedEqual;

static qboolean AabbFindBestSplitPlane(float (*itemMins)[3], float (*itemMaxs)[3], int *indices, int count, int *outBestAxis, float *outSplitPos)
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
    ExpandBounds(itemMins[indices[i]], itemMaxs[indices[i]], overallMins, overallMaxs);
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
      if ( itemMins[indices[i]][axis] == itemMaxs[indices[i]][axis] )
      {
        sortedEqual[equalCount] = itemMins[indices[i]][axis];
        equalCount++;
      }
      else
      {
        sortedMins[sortCount] = itemMins[indices[i]][axis];
        sortedMaxs[sortCount] = itemMaxs[indices[i]][axis];
        sortCount++;
      }
    }

    qsort(sortedMins, sortCount, sizeof(*sortedMins), Geo_CompareFloat);
    qsort(sortedMaxs, sortCount, sizeof(*sortedMaxs), Geo_CompareFloat);
    qsort(sortedEqual, equalCount, sizeof(*sortedEqual), Geo_CompareFloat);

    sideFrontCount = 0;
    sideBackCount = count;
    sideSplitCount = 0;
    sideOnCount = 0;
    minsIdx = 0;
    maxsIdx = 0;
    equalIdx = 0;
    minsStep = 0;
    prevEqualStep = 0;
    nextSplitPos = I_fmin(sortedMins[0], sortedEqual[0]);

    while ( nextSplitPos < FLT_MAX )
    {
      currentSplitPos = nextSplitPos;
      sideSplitCount += minsStep;
      sideBackCount -= minsStep;
      nextSplitPos = FLT_MAX;
      minsStep = 0;

      while ( minsIdx < sortCount && sortedMins[minsIdx] == currentSplitPos )
      {
        ++minsStep;
        ++minsIdx;
      }
      if ( minsIdx < sortCount && sortedMins[minsIdx] < FLT_MAX )
        nextSplitPos = sortedMins[minsIdx];

      while ( maxsIdx < sortCount && sortedMaxs[maxsIdx] == currentSplitPos )
      {
        ++sideFrontCount;
        --sideSplitCount;
        ++maxsIdx;
      }
      if ( maxsIdx < sortCount && sortedMaxs[maxsIdx] < nextSplitPos )
        nextSplitPos = sortedMaxs[maxsIdx];

      sideFrontCount += prevEqualStep;
      sideOnCount -= prevEqualStep;
      prevEqualStep = 0;
      while ( equalIdx < equalCount && sortedEqual[equalIdx] == currentSplitPos )
      {
        ++prevEqualStep;
        ++equalIdx;
      }
      sideOnCount += prevEqualStep;
      sideBackCount -= prevEqualStep;
      if ( equalIdx < equalCount && sortedEqual[equalIdx] < nextSplitPos )
        nextSplitPos = sortedEqual[equalIdx];
#line 146
      assert( sideFrontCount + sideBackCount + sideSplitCount + sideOnCount == count );
      assert( sideFrontCount >= 0 );
      assert( sideBackCount >= 0 );
      assert( sideSplitCount >= 0 );
      assert( sideOnCount >= 0 );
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
static float AddedVolume(const float *addedMins, const float *addedMaxs, const float *mins, const float *maxs)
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
  if ( !AabbFindBestSplitPlane(mins, maxs, remap, count, &splitAxis, &splitDist) )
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
        if ( !(AddedVolume(mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1]) <= AddedVolume(mins[remap[bot]], maxs[remap[bot]], bounds[1][0], bounds[1][1])) )
          break;
        ExpandBounds(mins[remap[bot]], maxs[remap[bot]], bounds[0][0], bounds[0][1]);
        bot++;
      }
      while ( bot <= top )
      {
        if ( !(AddedVolume(mins[remap[top]], maxs[remap[top]], bounds[1][0], bounds[1][1]) <= AddedVolume(mins[remap[top]], maxs[remap[top]], bounds[0][0], bounds[0][1])) )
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

#line 370
  assert( tree->itemCount );

  tree->firstChild = aabbTreeCount;
  tree->childCount = 0;

  if ( tree->itemCount <= builder->minLeafItems )
    return;

  if ( !AabbPartitionItems(tree->itemCount, builder, indices, &frontCount, &midStart) )
    return;

  children = &builder->nodes[aabbTreeCount];
  iassert( tree->firstChild == aabbTreeCount );

  AabbBuildSubtree(tree, builder, indices, 0, frontCount);
  if ( frontCount < midStart )
    AabbBuildSubtree(tree, builder, indices, frontCount, midStart - frontCount);
  AabbBuildSubtree(tree, builder, indices, midStart, tree->itemCount - midStart);
  tree->childCount = aabbTreeCount - tree->firstChild;

  for ( childIndex = 0; childIndex < tree->childCount; childIndex++ )
  {
    AabbBuildTree_r(&children[childIndex], builder, indices + children[childIndex].firstItem - tree->firstItem);
  }
}


int AabbBuildTree(AabbTreeBuilder_t *builder)
{
  int indicesLocal[0x8000];
  float sortedBounds[3][0x8000];
  int *indices;
  int i;
  char *itemCopy;
  float (*boundsCopy)[3];

  if ( builder->itemCount <= sizeof(indicesLocal) / sizeof(indicesLocal[0]) )
  {
    indices = indicesLocal;
    sortedMins = sortedBounds[0];
    sortedMaxs = sortedBounds[1];
    sortedEqual = sortedBounds[2];
  }
  else
  {
    indices = new int[builder->itemCount];
    sortedMins = new float[builder->itemCount];
    sortedMaxs = new float[builder->itemCount];
    sortedEqual = new float[builder->itemCount];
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
    boundsCopy = new float[builder->itemCount][3];
    memcpy(boundsCopy, builder->itemMins, 3 * sizeof(float) * builder->itemCount);
    for ( i = 0; i < builder->itemCount; i++ )
      VectorCopy(boundsCopy[indices[i]], ((float (*)[3])builder->itemMins)[i]);
    memcpy(boundsCopy, builder->itemMaxs, 3 * sizeof(float) * builder->itemCount);
    for ( i = 0; i < builder->itemCount; i++ )
      VectorCopy(boundsCopy[indices[i]], ((float (*)[3])builder->itemMaxs)[i]);
    delete[] boundsCopy;
  }

  if ( indices != indicesLocal )
  {
    delete[] indices;
    delete[] sortedMins;
    delete[] sortedMaxs;
    delete[] sortedEqual;
  }
  return aabbTreeCount;
}

}
