/*
shadows.c — Shadow map compilation

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"

extern "C" {

/* 0x151bc28..0x151bc68; name, aabbPool, aabbCount and vertPartition from the retail assert text */
static struct
{
  int                 shadowcasterSortKey;
  int                *categoryTable;
  ShadowTri_t        *tris;
  size_t              triCount;
  ShadowAabb_t       *aabbPool;
  ShadowAabb_t       *aabbFreeList;
  int                 aabbCount;
  int                *vertHashTable;
  int                *vertPartition;
  ShadowPartition_t  *partitions;
  ShadowPartition_t **sortedMaxs;
  ShadowPartition_t **sortedMins;
  int                 splitAxis;
  size_t              partitionCount;
  int                *partitionSizes;
  ExtraShadowTri_t   *extraTris;
} shadowGlob;


static void BuildNestedShadowAabbs(void);
static void EmitSharedShadowIndices_Siblings(ShadowAabb_t *aabbList, DiskShadowAabb_t *disk);
static int EmitShadowAabbTree_r(ShadowAabb_t *aabbList);
void ShadowInit(void);
static void FreeShadowGlob(void);


static int EmitShadowAabbTree(void);


static void ComputeShadowAABBBounds(DiskTriangleSoup *ts, float *mins, float *maxs);
static void TestTriFacingLight(float *lightPlane, float *triVerts);

void AddShadowCluster(int first, int count)
{
  int idx;
  if ( shadowClusterCount == 256 )
    Error("MAX_MAP_SHADOW_CLUSTERS (%i) exceeded\n", 256);
  idx = shadowClusterCount++;
  shadowClusters[idx].firstVert = first;
  shadowClusters[idx].count = count;
}


void AddShadowSource(int first, int count)
{
  int idx;
  if ( shadowSourceCount == 256 )
    Error("MAX_MAP_SHADOW_CLUSTERS (%i) exceeded\n", 256);
  idx = shadowSourceCount++;
  shadowSources[idx].firstAabbIndex = first;
  shadowSources[idx].aabbCount = count;
}


/*
================
AllocShadowAABB

Allocates a shadow AABB node from the pool.
================
*/
ShadowAabb_t *AllocShadowAABB(void)
{
  ShadowAabb_t *aabb;

  if ( shadowGlob.aabbCount == MAX_MAP_SHADOW_AABBS )
    Error("MAX_MAP_SHADOW_AABBS (%i) exceeded\n", MAX_MAP_SHADOW_AABBS);
  aabb = &shadowGlob.aabbPool[shadowGlob.aabbCount++];
  memset(aabb, 0, sizeof(ShadowAabb_t));
  return aabb;
}


/*
================
ShadowAABB_Unlink

Removes an AABB node from its sibling list.
================
*/
static void ShadowAABB_Unlink(ShadowAabb_t *aabb)
{
#line 159
  Assert( aabb );

  /* update next sibling's prev pointer */
  if ( aabb->nextSibling )
    aabb->nextSibling->prevSibling = aabb->prevSibling;

  /* update prev sibling or parent's first child */
  if ( aabb->prevSibling )
  {
    aabb->prevSibling->nextSibling = aabb->nextSibling;
  }
  else if ( aabb->parent )
  {
    aabb->parent->firstChild = aabb->nextSibling;
  }
  else
  {
    shadowGlob.aabbFreeList = aabb->nextSibling;
  }

  aabb->parent = NULL;
  aabb->nextSibling = NULL;
  aabb->prevSibling = NULL;
}


/*
================
ShadowAABB_Insert

Inserts an AABB as child of parent, or into root list.
================
*/
static void ShadowAABB_Insert(ShadowAabb_t *parent, ShadowAabb_t *aabb)
{
  ShadowAabb_t *nextSib;

#line 179
  Assert( aabb );
#line 180
  Assert( aabb->parent == NULL );
#line 181
  Assert( aabb->nextSibling == NULL );
#line 182
  Assert( aabb->prevSibling == NULL );
  if ( parent )
  {
    aabb->nextSibling = parent->firstChild;
    parent->firstChild = aabb;
  }
  else
  {
    aabb->nextSibling = shadowGlob.aabbFreeList;
    shadowGlob.aabbFreeList = aabb;
  }
  nextSib = aabb->nextSibling;
  if ( nextSib )
    nextSib->prevSibling = aabb;
#line 197
  AssertFatal( aabb->prevSibling == NULL );
  aabb->parent = parent;
}


/*
================
GetMaterialShadowCategory

Returns shadow category for a material (1=shared, 2=unique, 3=none).
================
*/
static int GetMaterialShadowCategory(int materialIndex)
{
  shaderInfo_t *si;

#line 206
  Assert( materialIndex >= 0 );
#line 207
  Assert( materialIndex < MAX_MAP_MATERIALS );

  if ( !shadowGlob.categoryTable[materialIndex] )
  {
    /* look up material and classify */
    si = LoadMaterial(dshaders[materialIndex].material);
#line 211
    Assert( si );

    if ( si->texSortKey == shadowGlob.shadowcasterSortKey )
      shadowGlob.categoryTable[materialIndex] = 1;  /* shared shadowcaster */
    else if ( si->texSortKey != 0 )
      shadowGlob.categoryTable[materialIndex] = 2;  /* unique shadowcaster */
    else
      shadowGlob.categoryTable[materialIndex] = 3;  /* no shadow */
  }

  return shadowGlob.categoryTable[materialIndex];
}


/*
================
ClassifyShadowTriSoup

Classifies triSoup shadow category and processes tris.
================
*/
static void ClassifyShadowTriSoup(int triSoupIndex, float *lightPlane)
{
  DiskTriangleSoup *ts;
  ShadowAabb_t *aabb;
  BspDrawVert_t *vertBase;
  unsigned short *indices;
  int category, i;
  float triVerts[9];

  ts = &diskTriangleSoups[triSoupIndex];
  category = GetMaterialShadowCategory(ts->materialIndex);

  if ( category == 3 )
    return;

  if ( category == 2 )
  {
    /* unique shadow — create leaf AABB */
    aabb = AllocShadowAABB();
#line 329
    AssertFatal( aabb );
    aabb->triSoupIndex = triSoupIndex;
    aabb->category = 2;
    aabb->materialPartition = 0;
    ComputeShadowAABBBounds(ts, aabb->mins, aabb->maxs);
    ShadowAABB_Insert(NULL, aabb);
    return;
  }

  /* shared shadow — emit tris facing the light */
#line 337
  AssertFatalVar( category == OCC_CASTS_SHARED, category, "%i" );
  vertBase = &bspVertices[ts->firstVertex];
  indices = &drawIndexes[ts->firstIndex];

  for ( i = 0; i < ts->indexCount; i += 3 )
  {
    VectorCopy(vertBase[indices[i]].xyz, &triVerts[0]);
    VectorCopy(vertBase[indices[i + 1]].xyz, &triVerts[3]);
    VectorCopy(vertBase[indices[i + 2]].xyz, &triVerts[6]);
    TestTriFacingLight(lightPlane, triVerts);
  }
}


/*
================
PlaneFromPointsReversed

Computes plane from reversed winding, negates dist.
================
*/
static bool PlaneFromPointsReversed(float *p0, float *p1, float *p2, float *plane)
{
  if ( !PlaneFromPoints(plane, p1, p2, p0) )
    return 0;

  plane[3] = -plane[3];
  return 1;
}


/*
================
ComputeShadowAABBBounds

Computes bounds from a triSoup's vertices.
================
*/
static void ComputeShadowAABBBounds(DiskTriangleSoup *ts, float *mins, float *maxs)
{
  BspDrawVert_t *vertBase;
  unsigned short *indices;
  int i;

  ClearBounds(mins, maxs);
  indices = &drawIndexes[ts->firstIndex];
  vertBase = &bspVertices[ts->firstVertex];

  for ( i = 0; i < ts->indexCount; i++ )
    AddPointToBounds(vertBase[indices[i]].xyz, mins, maxs);
}


/*
================
ChooseSplitAxes

Chooses split axes sorted by AABB extent size.
================
*/
int ChooseSplitAxes(float *mins, float *maxs, int *splitAxis)
{
  int secondAxis;
  float size[3];

  /* compute AABB extent per axis */
  VectorSubtract(maxs, mins, size);

  if ( size[0] > size[1] )
  {
    splitAxis[0] = 0;
    splitAxis[1] = 1;
  }
  else
  {
    splitAxis[0] = 1;
    splitAxis[1] = 0;
  }
  secondAxis = splitAxis[1];
  if ( size[2] > size[secondAxis] )
  {
    splitAxis[2] = secondAxis;
    if ( size[2] > size[splitAxis[0]] )
    {
      splitAxis[1] = splitAxis[0];
      splitAxis[0] = 2;
    }
    else
    {
      splitAxis[1] = 2;
    }
  }
  else
  {
    splitAxis[2] = 2;
  }

  if ( size[splitAxis[2]] != 0.0f )
    return 3;
  if ( size[splitAxis[1]] != 0.0f )
    return 2;
#line 417
  Assert( size[splitAxis[0]] );
  return 1;
}


/*
================
ShadowPartitionCompareMaxs

qsort comparator: partitions by max bound on split axis.
================
*/
int ShadowPartitionCompareMaxs(ShadowPartition_t **lhs, ShadowPartition_t **rhs)
{
  float diff;
  ShadowPartition_t *a = *lhs, *b = *rhs;

  diff = a->maxs[shadowGlob.splitAxis] - b->maxs[shadowGlob.splitAxis];
  if ( diff == 0.0f )
    diff = a->mins[shadowGlob.splitAxis] - b->mins[shadowGlob.splitAxis];
  if ( diff < 0.0f )
    return -1;
  if ( diff > 0.0f )
    return 1;
  return 0;
}


/*
================
ShadowPartitionCompareMins

qsort comparator: partitions by min bound on split axis.
================
*/
int ShadowPartitionCompareMins(ShadowPartition_t **lhs, ShadowPartition_t **rhs)
{
  float diff;
  ShadowPartition_t *a = *lhs, *b = *rhs;

  diff = a->mins[shadowGlob.splitAxis] - b->mins[shadowGlob.splitAxis];
  if ( diff == 0.0f )
    diff = a->maxs[shadowGlob.splitAxis] - b->maxs[shadowGlob.splitAxis];
  if ( diff < 0.0f )
    return -1;
  if ( diff > 0.0f )
    return 1;
  return 0;
}


/*
================
SplitShadowPartition

Splits a partition into two halves along an axis.
================
*/
char SplitShadowPartition(int numPartitions, int totalVerts, int partitionId, int axis)
{
  ShadowPartition_t *part;
  int usedPartitionCount, frontVertCount, backVertCount;
  int frontPartId, backPartId;
  int frontIndex, backIndex;
  vec3_t frontMins, frontMaxs, backMins, backMaxs;
  int i;

  usedPartitionCount = 0;
  for ( i = 0; i < numPartitions; i++ )
  {
    if ( shadowGlob.partitions[i].partitionId == partitionId )
    {
      shadowGlob.sortedMaxs[usedPartitionCount] = &shadowGlob.partitions[i];
      shadowGlob.sortedMins[usedPartitionCount] = &shadowGlob.partitions[i];
      usedPartitionCount++;
    }
  }

#line 488
  AssertVar( usedPartitionCount > 1, usedPartitionCount, "%i" );

  shadowGlob.splitAxis = axis;
  qsort(shadowGlob.sortedMaxs, usedPartitionCount, sizeof(ShadowPartition_t *), (int (*)(const void*, const void*))ShadowPartitionCompareMaxs);
  qsort(shadowGlob.sortedMins, usedPartitionCount, sizeof(ShadowPartition_t *), (int (*)(const void*, const void*))ShadowPartitionCompareMins);

  frontVertCount = 0;
  backVertCount = 0;
  frontPartId = (int)shadowGlob.partitionCount;
  backPartId = (int)shadowGlob.partitionCount + 1;
  frontIndex = 0;
  backIndex = 0;
  ClearBounds(frontMins, frontMaxs);
  ClearBounds(backMins, backMaxs);

  for ( ;; )
  {
    if ( backVertCount >= frontVertCount )
    {
#line 505
      Assert( frontIndex < usedPartitionCount );
      part = shadowGlob.sortedMaxs[frontIndex++];
      if ( part->partitionId == partitionId )
      {
        ExpandBounds(part->mins, part->maxs, frontMins, frontMaxs);
        part->partitionId = frontPartId;
        frontVertCount += part->vertCount;
        if ( backVertCount + frontVertCount == totalVerts )
          goto done;
      }
    }
    else
    {
      do
      {
#line 519
        Assert( backIndex < usedPartitionCount );
        part = shadowGlob.sortedMins[backIndex++];
        if ( part->partitionId == partitionId )
        {
          ExpandBounds(part->mins, part->maxs, backMins, backMaxs);
          part->partitionId = backPartId;
          backVertCount += part->vertCount;
          if ( backVertCount + frontVertCount == totalVerts )
            goto done;
        }
      }
      while ( backVertCount <= frontVertCount );
    }
  }

done:
  shadowGlob.partitionCount += 2;
  PartitionShadowVerts(numPartitions, frontVertCount, frontPartId, frontMins, frontMaxs);
  PartitionShadowVerts(numPartitions, backVertCount, backPartId, backMins, backMaxs);
  return 1;
}


/*
================
ShadowClusterCompareSize

qsort comparator: clusters by size descending.
================
*/
int ShadowClusterCompareSize(int *lhs, int *rhs)
{
  int sizes[2];

  sizes[0] = shadowGlob.partitionSizes[*lhs];
  sizes[1] = shadowGlob.partitionSizes[*rhs];
  return sizes[1] - sizes[0];
}


/*
================
BuildShadowClusters

Merges partitions into clusters (max 65536 verts each).
================
*/
void BuildShadowClusters(int numPartitions)
{
  int *sortedIndices, *clusterMap, *clusterIdMap;
  int i, j, k;
  int overallFirstVert, clusterIdx;

  shadowGlob.partitionSizes = (int *)operator new(shadowGlob.partitionCount * sizeof(int));
  memset(shadowGlob.partitionSizes, 0, shadowGlob.partitionCount * sizeof(int));

  for ( i = 0; i < numPartitions; i++ )
    shadowGlob.partitionSizes[shadowGlob.partitions[i].partitionId] += shadowGlob.partitions[i].vertCount;

  sortedIndices = (int *)operator new(shadowGlob.partitionCount * sizeof(int));
  for ( i = 0; i < (int)shadowGlob.partitionCount; i++ )
    sortedIndices[i] = i;

restart:
  qsort(sortedIndices, shadowGlob.partitionCount, sizeof(int), (int (*)(const void*, const void*))ShadowClusterCompareSize);
  for ( j = 0; j < (int)shadowGlob.partitionCount; j++ )
  {
    if ( !shadowGlob.partitionSizes[sortedIndices[j]] )
      break;
    for ( k = j + 1; k < (int)shadowGlob.partitionCount; k++ )
    {
      if ( !shadowGlob.partitionSizes[sortedIndices[k]] )
        break;
      if ( shadowGlob.partitionSizes[sortedIndices[j]] + shadowGlob.partitionSizes[sortedIndices[k]] <= 65536 )
      {
        for ( i = 0; i < numPartitions; i++ )
        {
          if ( shadowGlob.partitions[i].partitionId == sortedIndices[k] )
            shadowGlob.partitions[i].partitionId = sortedIndices[j];
        }
        shadowGlob.partitionSizes[sortedIndices[j]] += shadowGlob.partitionSizes[sortedIndices[k]];
        shadowGlob.partitionSizes[sortedIndices[k]] = 0;
        goto restart;
      }
    }
  }
  operator delete(sortedIndices);

  clusterMap = (int *)operator new(shadowGlob.partitionCount * sizeof(int));
  clusterIdMap = (int *)operator new(shadowGlob.partitionCount * sizeof(int));
  overallFirstVert = 0;

  for ( i = 0; i < (int)shadowGlob.partitionCount; i++ )
  {
    int count = shadowGlob.partitionSizes[i];
    if ( !count )
      continue;

    if ( shadowClusterCount == MAX_MAP_SHADOW_CLUSTERS )
      Error("MAX_MAP_SHADOW_CLUSTERS (%i) exceeded\n", MAX_MAP_SHADOW_CLUSTERS);

    clusterIdx = shadowClusterCount++;
    shadowClusters[clusterIdx].count = count;
    shadowClusters[clusterIdx].firstVert = overallFirstVert;
    clusterIdMap[i] = clusterIdx;
    clusterMap[i] = overallFirstVert;
    overallFirstVert += shadowGlob.partitionSizes[i];
  }

#line 633
  AssertFatal( overallFirstVert == shadowVertCount );

  for ( i = 0; i < numPartitions; i++ )
  {
    ShadowPartition_t *part = &shadowGlob.partitions[i];

    part->firstVert = clusterMap[part->partitionId];
    part->partitionId = clusterIdMap[part->partitionId];
  }

  operator delete(clusterMap);
  operator delete(clusterIdMap);
  operator delete(shadowGlob.partitionSizes);
}


/*
================
PartitionShadowVerts

Recursively splits partition if > MAX_SHADOW_PARTITION_VERTS verts.
================
*/
void PartitionShadowVerts(int numPartitions, int vertCount, int partitionId, float *mins, float *maxs)
{
  int axisIdx;
  int splitAxis[3];
  int numAxes;
  int axis;

  if ( vertCount > MAX_SHADOW_PARTITION_VERTS )
  {
    numAxes = ChooseSplitAxes(mins, maxs, splitAxis);
    for ( axisIdx = 0; axisIdx < numAxes; axisIdx++ )
    {
      axis = splitAxis[axisIdx];
      if ( SplitShadowPartition(numPartitions, vertCount, partitionId, axis) )
        return;
    }
    Error("Partitioning shadow verts failed\n");
  }
}


/*
================
SortAndRemapShadowVerts

Sorts verts by partition, remaps tri indices.
================
*/
void SortAndRemapShadowVerts(int numPartitions)
{
  ShadowPartition_t *part;
  ShadowTri_t *tri;
  int *vertMap, *vertSortOrder;
  int i;
  vec3_t globalMins, globalMaxs;
  BspShadowVert_t *vertCopy;

  /* allocate work buffers */
  shadowGlob.sortedMaxs = (ShadowPartition_t **)operator new(numPartitions * sizeof(ShadowPartition_t *));
  shadowGlob.sortedMins = (ShadowPartition_t **)operator new(numPartitions * sizeof(ShadowPartition_t *));
  shadowGlob.partitions = (ShadowPartition_t *)operator new(numPartitions * sizeof(ShadowPartition_t));

  /* initialize partitions */
  for ( i = 0; i < numPartitions; i++ )
  {
    part = &shadowGlob.partitions[i];
    part->partitionId = 0;
    part->vertCount = 0;
    ClearBounds(part->mins, part->maxs);
  }
  shadowGlob.partitionCount = 1;

  /* assign verts to partitions and build sort order */
  vertMap = (int *)operator new(shadowVertCount * sizeof(int));
  vertSortOrder = (int *)operator new(shadowVertCount * sizeof(int));

  for ( i = 0; i < (int)shadowVertCount; i++ )
  {
    vertSortOrder[i] = i;
    part = &shadowGlob.partitions[shadowGlob.vertPartition[i]];
    part->partitionId = (int)shadowGlob.partitionCount;
    part->vertCount++;
    AddPointToBounds(shadowVerts[i].xyz, part->mins, part->maxs);
    if ( part->vertCount > MAX_SHADOW_PARTITION_VERTS )
      Error("more than %i contiguous shadow-casting vertex positions", MAX_SHADOW_PARTITION_VERTS);
  }

  /* compute global bounds from all non-empty partitions */
  ClearBounds(globalMins, globalMaxs);
  for ( i = 0; i < numPartitions; i++ )
  {
    if ( shadowGlob.partitions[i].vertCount )
      ExpandBounds(shadowGlob.partitions[i].mins, shadowGlob.partitions[i].maxs, globalMins, globalMaxs);
  }

  /* split large partitions and build clusters */
  PartitionShadowVerts(numPartitions, shadowVertCount, ++shadowGlob.partitionCount - 1, globalMins, globalMaxs);
  BuildShadowClusters(numPartitions);

  /* sort verts by partition and build remap table */
  qsort(vertSortOrder, shadowVertCount, sizeof(int), (int (*)(const void*, const void*))ShadowTriPartitionCompare);
  for ( i = 0; i < (int)shadowVertCount; i++ )
    vertMap[vertSortOrder[i]] = i;

  /* remap tri vertex indices */
  for ( i = 0; i < (int)shadowGlob.triCount; i++ )
  {
    tri = &shadowGlob.tris[i];
    part = &shadowGlob.partitions[tri->partitionId];
    tri->clusterId = part->partitionId;
    tri->firstVertex = part->firstVert;

#line 729
    Assert( shadowGlob.vertPartition[tri->indices[0]] == tri->partitionId );
#line 730
    Assert( shadowGlob.vertPartition[tri->indices[1]] == tri->partitionId );
#line 731
    Assert( shadowGlob.vertPartition[tri->indices[2]] == tri->partitionId );
#line 732
    Assert( vertMap[tri->indices[0]] >= tri->firstVertex );
#line 733
    Assert( vertMap[tri->indices[1]] >= tri->firstVertex );
#line 734
    Assert( vertMap[tri->indices[2]] >= tri->firstVertex );

    tri->indices[0] = vertMap[tri->indices[0]];
    tri->indices[1] = vertMap[tri->indices[1]];
    tri->indices[2] = vertMap[tri->indices[2]];
  }

  /* reorder vertex data according to remap */
  vertCopy = (BspShadowVert_t *)operator new(shadowVertCount * sizeof(BspShadowVert_t));
  memcpy(vertCopy, shadowVerts, shadowVertCount * sizeof(BspShadowVert_t));
  for ( i = 0; i < (int)shadowVertCount; i++ )
    VectorCopy(vertCopy[i].xyz, shadowVerts[vertMap[i]].xyz);

  operator delete(vertMap);
  operator delete(vertSortOrder);
  operator delete(vertCopy);
  operator delete(shadowGlob.sortedMaxs);
  operator delete(shadowGlob.sortedMins);
  operator delete(shadowGlob.partitions);
}


/*
================
BuildShadowPartitions

Builds shadow vertex partitions from shadow tris.
================
*/
void BuildShadowPartitions(void)
{
  int i, j;
  int chosenPartition;
  int p[3];
  int maxPart;
  int nextPartitionId, uniquePartitionCount;

  if ( !shadowVertCount )
    return;

#line 812
  AssertFatal( shadowGlob.vertPartition == NULL );
  shadowGlob.vertPartition = (int *)operator new(shadowVertCount * sizeof(int));
  memset(shadowGlob.vertPartition, 0, shadowVertCount * sizeof(int));

  nextPartitionId = 1;
  uniquePartitionCount = 1;
  shadowGlob.tris[0].partitionId = 1;
  shadowGlob.vertPartition[shadowGlob.tris[0].indices[0]] = 1;
  shadowGlob.vertPartition[shadowGlob.tris[0].indices[1]] = 1;
  shadowGlob.vertPartition[shadowGlob.tris[0].indices[2]] = 1;

  for ( i = 1; i < (int)shadowGlob.triCount; i++ )
  {
    p[0] = shadowGlob.vertPartition[shadowGlob.tris[i].indices[0]];
    p[1] = shadowGlob.vertPartition[shadowGlob.tris[i].indices[1]];
    p[2] = shadowGlob.vertPartition[shadowGlob.tris[i].indices[2]];

    if ( p[0] == p[1] && p[1] == p[2] )
    {
      if ( p[0] )
      {
        chosenPartition = p[0];
      }
      else
      {
        chosenPartition = ++nextPartitionId;
        uniquePartitionCount++;
      }
    }
    else
    {
      maxPart = I_max(p[1], p[2]);
      chosenPartition = p[0] - maxPart >= 0 ? p[0] : maxPart;
#line 843
      AssertFatal( chosenPartition );
      for ( j = 0; j < 3; j++ )
      {
        int vert = shadowGlob.tris[i].indices[j];
        uniquePartitionCount = PartitionShadowTris_r(chosenPartition, shadowGlob.vertPartition[vert], i, uniquePartitionCount);
      }
    }

    shadowGlob.tris[i].partitionId = chosenPartition;
    shadowGlob.vertPartition[shadowGlob.tris[i].indices[0]] = chosenPartition;
    shadowGlob.vertPartition[shadowGlob.tris[i].indices[1]] = chosenPartition;
    shadowGlob.vertPartition[shadowGlob.tris[i].indices[2]] = chosenPartition;
  }

  SortAndRemapShadowVerts(nextPartitionId + 1);
  operator delete(shadowGlob.vertPartition);
  shadowGlob.vertPartition = NULL;

#line 860
  AssertFatal( uniquePartitionCount > 0 );
  if ( uniquePartitionCount != 1 )
    qsort(shadowGlob.tris, shadowGlob.triCount, sizeof(ShadowTri_t), (int (*)(const void*, const void*))ShadowTriSortCompare);
}


/*
================
TestTriFacingLight

Emits shadow tri if it faces the light.
================
*/
static void TestTriFacingLight(float *lightPlane, float *triVerts)
{
  float plane[4];

  if ( PlaneFromPointsReversed(&triVerts[6], triVerts, &triVerts[3], plane) )
  {
    if ( !(DotProduct4(plane, lightPlane) > 0.0f) )
      EmitShadowTriIndices(triVerts);
  }
}


/*
================
ShadowTriPartitionCompare

qsort comparator: tris by cluster then index.
================
*/
int ShadowTriPartitionCompare(int *lhs, int *rhs)
{

  int idx[2], part[2], id[2];

  idx[0] = *lhs;
  idx[1] = *rhs;
  part[0] = shadowGlob.vertPartition[idx[0]];
  part[1] = shadowGlob.vertPartition[idx[1]];
  id[0] = shadowGlob.partitions[part[0]].partitionId;
  id[1] = shadowGlob.partitions[part[1]].partitionId;
  if ( id[0] - id[1] )
    return id[0] - id[1];
  return part[0] - part[1];
}


/*
================
PartitionShadowTris_r

Recursively reassigns tris from one partition to another.
================
*/
int PartitionShadowTris_r(int targetPartition, int sourcePartition, int numTris, int uniqueCount)
{
  int i, j, matchCount;

  if ( !sourcePartition || sourcePartition == targetPartition )
    return uniqueCount;

  /* reassign all vertices from source to target partition */
  for ( i = 0; i < numTris; i++ )
  {
    for ( j = 0; j < 3; j++ )
    {
      if ( shadowGlob.vertPartition[shadowGlob.tris[i].indices[j]] == sourcePartition )
        shadowGlob.vertPartition[shadowGlob.tris[i].indices[j]] = targetPartition;
    }
  }

  /* walk tris and recursively merge connected partitions */
  for ( i = 0; i < numTris; i++ )
  {
    matchCount = 0;
    for ( j = 0; j < 3; j++ )
    {
      matchCount += shadowGlob.vertPartition[shadowGlob.tris[i].indices[j]] == targetPartition;
    }

    if ( matchCount == 0 )
      continue;

    shadowGlob.tris[i].partitionId = targetPartition;

    /* if not all 3 verts matched, recurse into neighbors */
    if ( matchCount != 3 )
    {
      for ( j = 0; j < 3; j++ )
        uniqueCount = PartitionShadowTris_r(targetPartition, shadowGlob.vertPartition[shadowGlob.tris[i].indices[j]], numTris, uniqueCount);
    }
  }

  return uniqueCount - 1;
}


/*
================
CollectShadowTris

Collects shadow tris from all triSoups and extra tri list.
================
*/
static void CollectShadowTris(float *lightPlane, int arg)
{
  int triSoupIdx;
  ExtraShadowTri_t *extra;

  /* classify all triSoups */
  for ( triSoupIdx = 0; triSoupIdx < numTriangleSurfaces; triSoupIdx++ )
    ClassifyShadowTriSoup(triSoupIdx, lightPlane);

  /* process extra shadow tris from linked list */
  for ( extra = shadowGlob.extraTris; extra; extra = extra->next )
    TestTriFacingLight(lightPlane, extra->v0);
}


/*
================
BuildShadowCluster

Builds a complete shadow cluster for a light.
================
*/
static void BuildShadowCluster(BspLight_t *light, int arg)
{
  int baseAabbIndex, treeNodeCount;
  float lightPlane[4];

  /* copy light record into global array */
  dlights[numLights] = *light;
  numLights++;

  /* extract light direction and plane W based on light type */
  if ( light->lightType == 1 )
  {
    VectorCopy(light->origin, lightPlane);
    lightPlane[3] = 0.0f;
  }
  else
  {
    VectorCopy(light->dir, lightPlane);
    lightPlane[3] = 1.0f;
  }

  /* collect, partition, and build AABB trees for shadow tris */
  CollectShadowTris(lightPlane, arg);
  printf("building AABBs for shadow tris...\n");
  BuildShadowPartitions();
  BuildNestedShadowAabbs();

  /* emit AABB tree and shared shadow indices */
  baseAabbIndex = shadowAabbCount;
  treeNodeCount = EmitShadowAabbTree();

  AddShadowSource(baseAabbIndex, treeNodeCount);
}


/*
================
ShadowTriSortCompare

qsort comparator: tris by partition ID.
================
*/
int ShadowTriSortCompare(ShadowTri_t *lhs, ShadowTri_t *rhs)
{
  return lhs->partitionId - rhs->partitionId;
}


/*
================
ComputeShadowTriBounds

Computes bounds of a shadow tri from its vertices.
================
*/
static void ComputeShadowTriBounds(ShadowTri_t *tri, float *mins, float *maxs)
{
  /* seed bounds from first vertex, expand with remaining two */
  VectorCopy(shadowVerts[tri->indices[0]].xyz, mins);
  VectorCopy(shadowVerts[tri->indices[0]].xyz, maxs);
  AddPointToBounds(shadowVerts[tri->indices[1]].xyz, mins, maxs);
  AddPointToBounds(shadowVerts[tri->indices[2]].xyz, mins, maxs);
}


/*
================
CreateShadowAabbLeaves

Creates AABB leaf nodes from build tree results.
================
*/
void CreateShadowAabbLeaves(AabbTreeBuilder_t *builder, int firstTriIndex, int nodeCount)
{
  ShadowAabb_t *aabbTree, *child;
  ShadowTri_t *tri;
  int baseAabbIndex, nodeIndex, j;

  baseAabbIndex = shadowGlob.aabbCount;
  for ( nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++ )
  {
    aabbTree = AllocShadowAABB();
#line 891
    AssertFatal( baseAabbIndex + nodeIndex == shadowGlob.aabbCount - 1 );
#line 892
    AssertFatal( aabbTree == &shadowGlob.aabbPool[baseAabbIndex + nodeIndex] );

    aabbTree->category = 1;
    aabbTree->materialPartition = shadowGlob.tris[firstTriIndex].clusterId;
    aabbTree->triSoupIndex = firstTriIndex + ((ShadowBuildNode_t *)builder->nodes)[nodeIndex].triStartIndex;
    aabbTree->triCount = ((ShadowBuildNode_t *)builder->nodes)[nodeIndex].triCount;

#line 897
    AssertFatal( aabbTree->parent == NULL );
#line 898
    AssertFatal( aabbTree->firstChild == NULL );
#line 899
    AssertFatal( aabbTree->prevSibling == NULL );
#line 900
    AssertFatal( aabbTree->nextSibling == NULL );

    ClearBounds(aabbTree->mins, aabbTree->maxs);
    for ( j = 0; j < aabbTree->triCount; j++ )
    {
      tri = &shadowGlob.tris[aabbTree->triSoupIndex + j];
      AddPointToBounds(shadowVerts[tri->indices[0]].xyz, aabbTree->mins, aabbTree->maxs);
      AddPointToBounds(shadowVerts[tri->indices[1]].xyz, aabbTree->mins, aabbTree->maxs);
      AddPointToBounds(shadowVerts[tri->indices[2]].xyz, aabbTree->mins, aabbTree->maxs);
    }
  }

  ShadowAABB_Insert(NULL, &shadowGlob.aabbPool[baseAabbIndex]);

  for ( nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++ )
  {
    aabbTree = &shadowGlob.aabbPool[baseAabbIndex + nodeIndex];
    if ( !((ShadowBuildNode_t *)builder->nodes)[nodeIndex].childCount )
    {
#line 918
      AssertFatal( aabbTree->firstChild == NULL );
    }
    else
    {
      aabbTree->firstChild = &shadowGlob.aabbPool[baseAabbIndex + ((ShadowBuildNode_t *)builder->nodes)[nodeIndex].firstChildIndex];
      for ( j = 0; j < ((ShadowBuildNode_t *)builder->nodes)[nodeIndex].childCount; j++ )
      {
        child = &shadowGlob.aabbPool[baseAabbIndex + ((ShadowBuildNode_t *)builder->nodes)[nodeIndex].firstChildIndex + j];
        child->nextSibling = (j == ((ShadowBuildNode_t *)builder->nodes)[nodeIndex].childCount - 1) ? NULL : child + 1;
        child->prevSibling = (j == 0) ? NULL : child - 1;
        child->parent = aabbTree;
      }
    }
  }
}


/*
================
BuildShadowAabbTrees

Builds AABB trees for each shadow tri partition.
================
*/
void BuildShadowAabbTrees(void)
{
  int groupEnd, nodeCount, partitionId;
  int triIdxStart;
  AabbTreeBuilder_t builder;

  builder.hasBoundsData = 0;
  builder.itemMins = (float *)operator new(shadowGlob.triCount * sizeof(vec3_t));
  builder.itemMaxs = (float *)operator new(shadowGlob.triCount * sizeof(vec3_t));
  builder.nodes = (AabbTreeNode_t *)operator new(MAX_AABB_BUILD_NODES * sizeof(AabbTreeNode_t));
  builder.maxNodes = MAX_AABB_BUILD_NODES;
  builder.minPartitionSize = AABB_MIN_PARTITION_SIZE;
  builder.minLeafItems = AABB_MIN_LEAF_ITEMS;

  triIdxStart = 0;
  while ( triIdxStart < (int)shadowGlob.triCount )
  {
    /* compute bounds for first tri in group */
    ComputeShadowTriBounds(&shadowGlob.tris[triIdxStart], builder.itemMins, builder.itemMaxs);
    partitionId = shadowGlob.tris[triIdxStart].partitionId;
    groupEnd = triIdxStart + 1;

    /* extend group while consecutive tris share the same partition */
    while ( groupEnd < (int)shadowGlob.triCount && shadowGlob.tris[groupEnd].partitionId == partitionId )
    {
      int localIdx = groupEnd - triIdxStart;
      ComputeShadowTriBounds(&shadowGlob.tris[groupEnd], &builder.itemMins[localIdx * 3], &builder.itemMaxs[localIdx * 3]);
      groupEnd++;
    }

    /* build AABB tree for this group */
    builder.itemData = &shadowGlob.tris[triIdxStart];
    builder.itemCount = groupEnd - triIdxStart;
    builder.itemStride = sizeof(ShadowTri_t);
    nodeCount = AabbBuildTree(&builder);
    CreateShadowAabbLeaves(&builder, triIdxStart, nodeCount);

    triIdxStart = groupEnd;
  }

  operator delete(builder.itemMins);
  operator delete(builder.itemMaxs);
  operator delete(builder.nodes);
}


ShadowAabb_t *FindSmallestEnclosingAabb(ShadowAabb_t *aabb, ShadowAabb_t *searchList, ShadowAabb_t *best, float *volumeMin)
{
  ShadowAabb_t *candidate, *aabbChosen;
  vec3_t size;
  float volume;

#line 986
  Assert( aabb );
#line 987
  Assert( volumeMin );

  for ( candidate = searchList; candidate; candidate = candidate->nextSibling )
  {
    /* skip self and unique leaves */
    if ( candidate == aabb || candidate->category == 2 )
      continue;

    /* check if candidate fully encloses aabb */
    if ( candidate->mins[0] > aabb->mins[0]
      || candidate->mins[1] > aabb->mins[1]
      || candidate->mins[2] > aabb->mins[2]
      || candidate->maxs[0] < aabb->maxs[0]
      || candidate->maxs[1] < aabb->maxs[1]
      || candidate->maxs[2] < aabb->maxs[2] )
      continue;

    /* compute candidate volume */
    (VectorSubtract)(candidate->maxs, candidate->mins, size);
    volume = size[0] * size[1] * size[2];
    if ( volume > *volumeMin )
      continue;

    /* candidate is smaller — recurse into its children */
    *volumeMin = volume;
    aabbChosen = FindSmallestEnclosingAabb(aabb, candidate->firstChild, candidate, volumeMin);
#line 1013
    AssertFatal( aabbChosen );

    /* only accept if combined tri count fits in index buffer */
    if ( 3 * (aabb->triCount + aabbChosen->triCount) < MAX_SHADOW_GROUP_INDEXES )
      best = aabbChosen;
  }

  return best;
}


/* retail name unknown: smallest enclosing AABB in the root list */
static ShadowAabb_t *FindEnclosingAabb(ShadowAabb_t *aabb)
{
  float volume = FLT_MAX;

  return FindSmallestEnclosingAabb(aabb, shadowGlob.aabbFreeList, NULL, &volume);
}


/*
================
NestShadowAabbs

Nests smaller AABBs inside larger enclosing ones.
================
*/
static void NestShadowAabbs(void)
{
  ShadowAabb_t *aabb, *nextAabb, *aabbContainer;

  for ( aabb = shadowGlob.aabbPool; aabb; aabb = nextAabb )
  {
    nextAabb = aabb->nextSibling;
    if ( aabb->category == 2 )
      continue;

    /* find the smallest AABB that fully contains this one */
    aabbContainer = FindEnclosingAabb(aabb);
    if ( aabbContainer )
    {
#line 1046
      AssertFatal( aabb != aabbContainer );
      ShadowAABB_Unlink(aabb);
      ShadowAABB_Insert(aabbContainer, aabb);
    }
  }
}


static void BuildNestedShadowAabbs(void)
{
  BuildShadowAabbTrees();
  NestShadowAabbs();
}


/* retail name unknown: tells if a tri belongs to one of the sibling AABBs */
static char AabbListContainsTri(ShadowAabb_t *aabb, int triIdx)
{
  int offset;

  for ( ; aabb; aabb = aabb->nextSibling )
  {
    offset = triIdx - aabb->triSoupIndex;
    if ( offset >= 0 && offset < aabb->triCount )
      return 1;
  }
  return 0;
}


/*
================
EmitSharedShadowIndices

Emits shadow indices for shared-shadow AABB nodes.
================
*/
void EmitSharedShadowIndices(ShadowAabb_t *bspAabb, DiskShadowAabb_t *diskAabb)
{
  int triIdx;

#line 1082
  Assert( bspAabb );
  AssertVar( bspAabb->category == OCC_CASTS_SHARED, bspAabb->category, "%i" );

  diskAabb->u.shared.firstShadowIndex = shadowIndexCount;

  if ( bspAabb->triCount + shadowIndexCount + 2 * bspAabb->triCount > MAX_MAP_SHADOW_INDEXES )
  {
    Error("MAX_MAP_SHADOW_INDICES (%i) exceeded\n", MAX_MAP_SHADOW_INDEXES);
  }

  /* emit indices for tris not covered by child nodes */
  for ( triIdx = bspAabb->triSoupIndex; triIdx < bspAabb->triSoupIndex + bspAabb->triCount; triIdx++ )
  {
    if ( !AabbListContainsTri(bspAabb->firstChild, triIdx) )
    {
      /* tri not in any child — emit its indices */
      shadowIndices[shadowIndexCount] = (unsigned short)shadowGlob.tris[triIdx].indices[0] - (unsigned short)shadowGlob.tris[triIdx].firstVertex;
      shadowIndices[shadowIndexCount + 1] = (unsigned short)shadowGlob.tris[triIdx].indices[1] - (unsigned short)shadowGlob.tris[triIdx].firstVertex;
      shadowIndices[shadowIndexCount + 2] = (unsigned short)shadowGlob.tris[triIdx].indices[2] - (unsigned short)shadowGlob.tris[triIdx].firstVertex;
      shadowIndexCount += 3;
    }
  }

  if ( bspAabb->firstChild )
    EmitSharedShadowIndices_Siblings(bspAabb->firstChild, &shadowAabbTrees[diskAabb->firstChildIndex]);
  diskAabb->u.shared.shadowIndexCount = shadowIndexCount - diskAabb->u.shared.firstShadowIndex;
#line 1105
  Assert( diskAabb->u.shared.shadowIndexCount );
}


/*
================
EmitSharedShadowIndices_Siblings

Emits shared indices for each sibling AABB.
================
*/
static void EmitSharedShadowIndices_Siblings(ShadowAabb_t *aabbList, DiskShadowAabb_t *disk)
{
  for ( ; aabbList; aabbList = aabbList->nextSibling, disk++ )
  {
    if ( aabbList->category == 1 )
      EmitSharedShadowIndices(aabbList, disk);
  }
}


/*
================
EmitShadowAabb

Emits one AABB node to BSP shadow data.
================
*/

static void EmitShadowAabb(ShadowAabb_t *aabb)
{
  DiskShadowAabb_t *disk;

#line 1125
  Assert( aabb );
#line 1126
  Assert( shadowAabbCount < MAX_MAP_SHADOW_AABBS );
  disk = shadowAabbTrees + shadowAabbCount++;
  disk->materialPartition = (char)aabb->materialPartition;
  if ( aabb->category == 2 )
  {
    disk->isLeaf = 1;
    disk->u.triSoupIndex = aabb->triSoupIndex;
  }
  else
  {
    disk->isLeaf = 0;
  }
  VectorCopy(aabb->mins, disk->mins);
  VectorCopy(aabb->maxs, disk->maxs);
}


/*
================
EmitShadowAabbTree_r

Recursively emits AABB tree to BSP data.
================
*/
static int EmitShadowAabbTree_r(ShadowAabb_t *aabbList)
{
  ShadowAabb_t *aabb;
  int baseIndex, idx;

  baseIndex = shadowAabbCount;

  /* first pass: emit all sibling nodes at this level */
  for ( aabb = aabbList; aabb; aabb = aabb->nextSibling )
    EmitShadowAabb(aabb);

  /* second pass: recurse into children and link disk nodes */
  for ( aabb = aabbList, idx = baseIndex; aabb; aabb = aabb->nextSibling, idx++ )
  {
    shadowAabbTrees[idx].firstChildIndex = shadowAabbCount;
    shadowAabbTrees[idx].childCount = EmitShadowAabbTree_r(aabb->firstChild);
  }

  return idx - baseIndex;
}


static int EmitShadowAabbTree(void)
{
  DiskShadowAabb_t *disk;
  int count;

  disk = &shadowAabbTrees[shadowAabbCount];
  count = (unsigned short)EmitShadowAabbTree_r(shadowGlob.aabbFreeList);
  EmitSharedShadowIndices_Siblings(shadowGlob.aabbFreeList, disk);
  return count;
}


/*
================
ShadowInit

Initializes shadow system pools and shadowcaster material.
================
*/
void ShadowInit(void)
{
  /* allocate shadow category lookup table */
  shadowGlob.categoryTable = (int *)operator new(MAX_MAP_MATERIALS * sizeof(int));
  memset(shadowGlob.categoryTable, 0, MAX_MAP_MATERIALS * sizeof(int));
  shadowGlob.shadowcasterSortKey = LoadMaterial("shadowcaster")->texSortKey;

  /* allocate shadow pools */
  #define MAX_SHADOW_TRIS       (0x1800000 / sizeof(ShadowTri_t))
  #define SHADOW_VERT_HASH_SIZE  0x100000  /* 1M entries */
  shadowGlob.tris = (ShadowTri_t *)operator new(MAX_SHADOW_TRIS * sizeof(ShadowTri_t));
  shadowGlob.aabbPool = (ShadowAabb_t *)operator new(MAX_MAP_SHADOW_AABBS * sizeof(ShadowAabb_t));
  shadowGlob.aabbFreeList = NULL;
  shadowGlob.aabbCount = 0;

  /* allocate and clear vertex hash table (0xFF = empty) */
  shadowGlob.vertHashTable = (int *)operator new(SHADOW_VERT_HASH_SIZE * sizeof(int));
  memset(shadowGlob.vertHashTable, 0xFF, SHADOW_VERT_HASH_SIZE * sizeof(int));
}


static void FreeShadowGlob(void)
{
  operator delete(shadowGlob.categoryTable);
  operator delete(shadowGlob.tris);
  operator delete(shadowGlob.aabbPool);
  operator delete(shadowGlob.vertHashTable);
}


/*
================
ShouldCastShadow

Returns true if surface should cast shadows.
================
*/
int ShouldCastShadow(shaderInfo_t *si)
{
#line 1271
  AssertMsg( si->surfaceFlags & SURF_NODRAW, si->name );

  return (si->surfaceFlags & SURF_NOCASTSHADOW) == 0;
}


/*
================
AddShadowTri

Adds a shadow tri to the extra tri linked list.
================
*/
void AddShadowTri(int usage, float *v0, float *v1, float *v2)
{
  ExtraShadowTri_t *tri;

#line 1289
  Assert( usage != SHADOWTRI_USE_NEVER );
  tri = (ExtraShadowTri_t *)operator new(sizeof(*tri));
  if ( !tri )
    Error("Out of memory");

  tri->next = shadowGlob.extraTris;
  shadowGlob.extraTris = tri;
  tri->usage = usage;
  VectorCopy(v0, tri->v0);
  VectorCopy(v1, tri->v1);
  VectorCopy(v2, tri->v2);
}


/*
================
ShadowVertHash

Computes hash index for a shadow vertex position.
================
*/
static int ShadowVertHash(float *pos)
{
  return (SHADOW_HASH_PRIME_X * I_fround(pos[0])
        + SHADOW_HASH_PRIME_Y * I_fround(pos[1])
        + SHADOW_HASH_PRIME_Z * I_fround(pos[2])) & SHADOW_VERT_HASH_MASK;
}


/*
================
FindOrAddShadowVert

Finds or adds a shadow vertex by position.
================
*/
static size_t FindOrAddShadowVert(float *pos)
{
  int slot, existingIdx;
  size_t newIdx;

  /* open-address hash lookup */
  slot = ShadowVertHash(pos);
  existingIdx = shadowGlob.vertHashTable[slot];

  while ( existingIdx >= 0 )
  {
    const float *v = shadowVerts[existingIdx].xyz;
    if ( pos[0] == v[0] && pos[1] == v[1] && pos[2] == v[2] )
      return existingIdx;

    slot = (slot + 1) & SHADOW_VERT_HASH_MASK;
    existingIdx = shadowGlob.vertHashTable[slot];
  }

  /* not found — add new vertex */
  if ( shadowVertCount == MAX_MAP_SHADOW_VERTS )
    Error("MAX_MAP_SHADOW_VERTS (%i) exceeded\n", MAX_MAP_SHADOW_VERTS);

  newIdx = shadowVertCount++;
  shadowGlob.vertHashTable[slot] = (int)newIdx;
  VectorCopy(pos, shadowVerts[newIdx].xyz);
  return newIdx;
}


/*
================
EmitShadowTriIndices

Emits 3 vertex indices for a shadow triangle.
================
*/
void EmitShadowTriIndices(float *triVerts)
{
  if ( (int)(3 * shadowGlob.triCount) > MAX_MAP_SHADOW_INDEXES )
    Error("MAX_MAP_SHADOW_INDICES (%i) exceeded\n", MAX_MAP_SHADOW_INDEXES);

  shadowGlob.tris[shadowGlob.triCount].indices[0] = (int)FindOrAddShadowVert(&triVerts[0]);
  shadowGlob.tris[shadowGlob.triCount].indices[1] = (int)FindOrAddShadowVert(&triVerts[3]);
  shadowGlob.tris[shadowGlob.triCount].indices[2] = (int)FindOrAddShadowVert(&triVerts[6]);
  shadowGlob.triCount++;
}


void FindShadowCasters(int arg)
{
  BspLight_t light;
  float angles[3];

  printf("\nFinding shadow casters...\n");
#line 1251
  Assert( entity_num == 0 );
  ShadowInit();
  memset(&light, 0, sizeof(light));
  light.lightType = 1;
  GetVectorForKey(&entities[0], "suncolor", light.color);
  if ( light.color[0] != vec3_origin[0] || light.color[1] != vec3_origin[1] || light.color[2] != vec3_origin[2] )
  {
    GetVectorForKey(&entities[0], "sundirection", angles);
    AngleVectors(angles, light.origin, NULL, NULL);
    BuildShadowCluster(&light, arg);
  }
  FreeShadowGlob();
}


/*
================
FindSmallestEnclosingAabb

Finds smallest enclosing AABB for nesting.
================
*/
extern "C++" void (VectorSubtract)(const float * const a, const float * const b, float * const out);


} // extern "C"
