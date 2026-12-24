/*
collision.c — Collision mesh generation

Reconstructed from cod2map.exe by Rose.

Builds collision data from curve/terrain surfaces: allocates collision
triangles, partitions into spatial groups, builds AABB tree, computes
barycentric planes, then emits verts/edges/tris/borders/partitions
to BSP collision lumps.
*/

#include "cod2map.h"
#define CM_EDGE_HASH_SEED  407
#define CM_EDGE_HASH_MASK  1023
typedef struct SplitPartition_s {
  float sideMins[2];
  float sideMaxs[2];
  int sideCount[2];
  int unusedCount;
} SplitPartition_t;
#include "../common/collvec.h"

extern "C" {


int   g_cmEdgeReuses;

/* 0x99da68..0x99eac4; name, tris and verts from the retail assert text */
static struct
{
  char             initialized;
  int              firstTri;
  int              maxTris;
  int              triCount;
  CollisionTri_t  *tris;
  int              firstVert;
  int              maxVerts;
  int              vertCount;
  CmVert_t        *verts;
  int              firstEdge;
  int              maxEdges;
  int              edgeCount;
  int              convexEdgeCount;
  CollisionEdge_t *edges;
  CollisionEdge_t *edgeHash[PLANE_HASH_SIZE];
  int              firstPartition;
  int              maxPartitions;
  int              partitionCount;
  CmPartition_t   *partitions;
  int              minTrisPerLeaf;
  float            maxExtent[3];
  float            overlapRatio;
} collGlob;


static int CM_HashEdge(int vertA, int vertB);
static int CM_AssignTriToPartitionSide(CollisionTri_t *tri, int sideIndex, SplitPartition_t *partition, CollisionTri_t *triArray, int axis);
static int CM_SubdivideTriArray(CollisionTri_t *triArray, int triCount, int axis, int failureMode);
static void CM_GetAxisSortOrder(float *extents, int *order);
static int CollisionAddVertex(float *xyz);
static bool CollisionEdgeIsConvex(CollisionEdge_t *edge, int matId, float *plane);


/*
================
CollisionBegin

Initializes (or resets) the collision system globals — allocates tri/vert/edge/partition pools on first call
================
*/
void CollisionBegin()
{
  if ( collGlob.initialized )
  {
    /* re-entrant call — advance start indices to current counts */
    collGlob.firstTri = collGlob.triCount;
    collGlob.firstVert = collGlob.vertCount;
    collGlob.firstEdge = collGlob.edgeCount;
    collGlob.firstPartition = collGlob.partitionCount;
    return;
  }

  /* first call — allocate all collision pools */
  collGlob.initialized = 1;

  collGlob.firstTri = 0;
  collGlob.maxTris = MAX_MAP_COLLISION_TRIS;
  collGlob.triCount = 0;
  collGlob.tris = (CollisionTri_t *)operator new(MAX_MAP_COLLISION_TRIS * sizeof(CollisionTri_t));

  collGlob.firstVert = 0;
  collGlob.maxVerts = MAX_MAP_COLLISION_VERTS;
  collGlob.vertCount = 0;
  collGlob.verts = (CmVert_t *)operator new(MAX_MAP_COLLISION_VERTS * sizeof(CmVert_t));

  collGlob.maxEdges = MAX_MAP_COLLISION_EDGES;
  collGlob.edgeCount = 0;
  collGlob.convexEdgeCount = 0;
  collGlob.edges = (CollisionEdge_t *)operator new(MAX_MAP_COLLISION_EDGES * sizeof(CollisionEdge_t));
  memset(&collGlob.edgeHash, 0, sizeof(collGlob.edgeHash));

  collGlob.firstPartition = 0;
  collGlob.maxPartitions = MAX_MAP_COLLISION_PARTS;
  collGlob.partitionCount = 0;
  collGlob.partitions = (CmPartition_t *)operator new(MAX_MAP_COLLISION_PARTS * sizeof(CmPartition_t));

  collGlob.minTrisPerLeaf = CM_MIN_LEAF_TRIS;
  VectorSet(collGlob.maxExtent, CM_MAX_EXTENT, CM_MAX_EXTENT, CM_MAX_EXTENT);
  collGlob.overlapRatio = CM_OVERLAP_RATIO;
}


/*
================
CollisionAddVertex

Adds a vertex to the collision vertex pool (deduplicates by exact position match)
================
*/
static int CollisionAddVertex(float *xyz)
{
  CmVert_t *cv;
  int i;

  /* search for existing vertex with same position */
  cv = &collGlob.verts[collGlob.firstVert];
  for ( i = collGlob.firstVert; i < collGlob.vertCount; i++, cv++ )
  {
    if ( Vec3Compare(xyz, cv->xyz) )
    {
      cv->useCount++;
      return i;
    }
  }

  /* add new vertex */
  if ( collGlob.vertCount == collGlob.maxVerts )
    Error("max collision vertices (%i) exceeded\n", collGlob.maxVerts);

  collGlob.vertCount++;
  cv->useCount = 1;
  cv->partitionId = 0;
  VectorCopy(xyz, cv->xyz);
  return i;
}


/*
================
CollisionEdgeIsConvex

Tests whether an edge is convex by checking if the opposite vertex is above the triangle plane
================
*/
static bool CollisionEdgeIsConvex(CollisionEdge_t *edge, int matId, float *plane)
{
  float dist, distSq[2];

  /* material mismatch: mark as cross-material edge */
  if ( edge->matId != matId )
  {
    edge->matId = 0;
    edge->processed = 1;
    return false;
  }
  if ( edge->processed )
    return false;

  /* check if opposite vertex is above the plane */
  dist = Vec3Dot(plane, collGlob.verts[edge->oppositeVert].xyz) - plane[3];
  if ( dist <= 0.0f )
    return false;

  /* convexity threshold: dot^2 must exceed maxDist * epsilon */
  distSq[0] = Vec3DistanceSq(collGlob.verts[edge->vertIndex[0]].xyz, collGlob.verts[edge->oppositeVert].xyz);
  distSq[1] = Vec3DistanceSq(collGlob.verts[edge->vertIndex[1]].xyz, collGlob.verts[edge->oppositeVert].xyz);
  if ( dist * dist < I_fmax(distSq[0], distSq[1]) * CM_CONVEX_EPSILON )
    return false;
  return true;
}


/*
================
CollisionAddEdge

Adds an edge to the hash table — deduplicates by vertex pair, tests convexity when 2 tris share edge
================
*/
static int CollisionAddEdge(int vertIdx0, int vertIdx1, int oppositeVert, int matId, float *plane)
{
  CollisionEdge_t *edge;
  int hashSlot;
  bool reversed, forward;

  /* hash lookup by vertex pair */
  hashSlot = CM_HashEdge(vertIdx0, vertIdx1);

  /* search hash chain for existing edge with same vertex pair */
  for ( edge = collGlob.edgeHash[hashSlot]; edge; edge = edge->hashNext )
  {
    reversed = vertIdx0 == edge->vertIndex[1] && vertIdx1 == edge->vertIndex[0];
    forward = vertIdx0 == edge->vertIndex[0] && vertIdx1 == edge->vertIndex[1];
    if ( !forward && !reversed )
      continue;

    /* existing edge found: update use count */
    edge->useCount++;
    if ( edge->useCount == 2 )
    {
      /* second tri sharing this edge: test convexity */
      edge->reverseMatch = CollisionEdgeIsConvex(edge, matId, plane);
      if ( edge->reverseMatch )
      {
        collGlob.convexEdgeCount++;
      }
      else
      {
        /* check for normal flip (concave edge) */
        if ( !edge->processed && plane[2] * edge->normalZ <= 0.0f && plane[2] != edge->normalZ )
          edge->processed = 1;
        if ( edge->processed && edge->normalZ * edge->normalZ < plane[2] * plane[2] )
          edge->oppositeVert = oppositeVert;
      }
    }
    else
    {
      /* 3+ tris sharing edge: non-manifold, disable convexity */
#line 215
      AssertFatal( edge->useCount >= 3 );
      if ( edge->reverseMatch )
        collGlob.convexEdgeCount--;
      edge->reverseMatch = 0;
      edge->processed = 1;
    }
    g_cmEdgeReuses++;
    return (int)(edge - collGlob.edges);
  }

  /* allocate new edge */
  if ( collGlob.edgeCount == collGlob.maxEdges )
    Error("max collision edges (%i) exceeded\n", collGlob.maxEdges);

  edge = &collGlob.edges[collGlob.edgeCount];
  collGlob.edgeCount++;
  edge->hashNext = collGlob.edgeHash[hashSlot];
  collGlob.edgeHash[hashSlot] = edge;
  edge->matId = matId;
  edge->useCount = 1;
  edge->processed = 0;
  edge->reverseMatch = 0;
  edge->normalZ = plane[2];
  edge->oppositeVert = oppositeVert;
  edge->vertIndex[0] = vertIdx0;
  edge->vertIndex[1] = vertIdx1;

  /* compute edge geometry */
  VectorCopy(collGlob.verts[vertIdx0].xyz, edge->origin);
  VectorSubtract(collGlob.verts[vertIdx1].xyz, collGlob.verts[vertIdx0].xyz, edge->axis[2]);
  edge->length = Vec3Normalize(edge->axis[2]);
  PerpendicularVector(edge->axis[2], edge->axis[0]);
  Vec3Cross(edge->axis[2], edge->axis[0], edge->axis[1]);
  return (int)(edge - collGlob.edges);
}


/*
================
CollisionAddTriangle

Adds a triangle to the collision system: computes plane, bounds, barycentric coords, vertices, and edges
================
*/
static void CollisionAddTriangle(float *v0, float *v1, float *v2, mapDrawSurface_t *ds)
{
  CollisionTri_t *tri;
  vec4_t plane;

  if ( !ds->surfaceFlags )
    return;

  if ( !PlaneFromPoints(plane, v0, v1, v2) )
    return;

  /* allocate and initialize tri */
  tri = CM_AllocCollisionTri();
  VectorCopy(v0, tri->mins);
  VectorCopy(v0, tri->maxs);
  AddPointToBounds(v1, tri->mins, tri->maxs);
  AddPointToBounds(v2, tri->mins, tri->maxs);
  tri->ds = ds;
  tri->partitionId = 0;
  Vector4Copy(plane, tri->plane);
  MakeCollisionVecs(v0, v1, v2, plane, tri->svec, tri->tvec);

  /* add vertices (deduplicated) */
  tri->vertIndices[0] = CollisionAddVertex(v0);
  tri->vertIndices[1] = CollisionAddVertex(v1);
  tri->vertIndices[2] = CollisionAddVertex(v2);
#line 280
  Assert( Vec3Compare( collGlob.verts[tri->vertIndices[0]].xyz, v0 ) );
  Assert( Vec3Compare( collGlob.verts[tri->vertIndices[1]].xyz, v1 ) );
  Assert( Vec3Compare( collGlob.verts[tri->vertIndices[2]].xyz, v2 ) );

  /* add edges (deduplicated, convexity tested) */
  tri->edgeIdx[0] = CollisionAddEdge(tri->vertIndices[1], tri->vertIndices[2], tri->vertIndices[0], tri->ds->surfaceFlags, plane);
  tri->edgeIdx[1] = CollisionAddEdge(tri->vertIndices[2], tri->vertIndices[0], tri->vertIndices[1], tri->ds->surfaceFlags, plane);
  tri->edgeIdx[2] = CollisionAddEdge(tri->vertIndices[0], tri->vertIndices[1], tri->vertIndices[2], tri->ds->surfaceFlags, plane);
}


/*
================
CollisionAddPatchTris

Tessellates a patch surface into triangles and adds them to the collision system
================
*/
void CollisionAddPatchTris(mapDrawSurface_t *ds)
{
  mesh_t in;
  mesh_t *mesh;
  mesh_t *stripped;
  int row, col, i0, i1, i2, i3;

  /* subdivide patch into mesh grid */
  in.width = ds->patchWidth;
  in.height = ds->patchHeight;
  in.verts = (MeshVert_t *)ds->verts;
  mesh = SubdivideMesh(in, (float)ds->subdivLevel, SUBDIV_NO_MIN_LENGTH, 0, 0);
  PutMeshOnCurve(*mesh);
  stripped = RemoveLinearMeshColumnsRows(mesh, 0, 0);
  FreeMesh(mesh);

  /* walk grid quads, emit 2 tris per quad */
  for ( row = 0; row < stripped->width - 1; row++ )
  {
    for ( col = 0; col < stripped->height - 1; col++ )
    {
      i0 = col * stripped->width + row;
      i1 = i0 + 1;
      i2 = i0 + stripped->width;
      i3 = i2 + 1;
      CollisionAddTriangle(stripped->verts[i2].xyz, stripped->verts[i3].xyz, stripped->verts[i1].xyz, ds);
      CollisionAddTriangle(stripped->verts[i1].xyz, stripped->verts[i0].xyz, stripped->verts[i2].xyz, ds);
    }
  }
  FreeMesh(stripped);
}


/*
================
CollisionAddMeshTris

Adds pre-indexed mesh triangles to the collision system
================
*/
static void CollisionAddMeshTris(mapDrawSurface_t *surf)
{
  int i;

  /* add each triangle from the index buffer */
  for ( i = 0; i < surf->numIndexes; i += 3 )
  {
    CollisionAddTriangle(
      surf->verts[surf->indexes[i]].xyz,
      surf->verts[surf->indexes[i + 1]].xyz,
      surf->verts[surf->indexes[i + 2]].xyz,
      surf);
  }
}


/*
================
CollisionAddSurfaces

Iterates model's surfaces, dispatches patch/mesh tris, then validates edge vertex use counts
================
*/
static void CollisionAddSurfaces(entity_t *model)
{
  CollisionEdge_t *edge;
  mapDrawSurface_t *surf;
  int i;

  /* add collision tris from each surface */
  for ( i = model->firstDrawSurf; i < numMapDrawSurfs; i++ )
  {
    surf = &mapDrawSurfs[i];

    /* skip empty surfaces and sky */
    if ( !surf->vertCount || (surf->surfaceFlags & SURF_SKY) )
      continue;

    if ( surf->patch )
      CollisionAddPatchTris(surf);
    else if ( surf->isTerrain )
      CollisionAddMeshTris(surf);
  }

  /* decrement vertex use counts for convex edges (shared verts) */
  for ( i = collGlob.firstEdge; i < collGlob.edgeCount; i++ )
  {
    edge = &collGlob.edges[i];
    if ( !edge->reverseMatch )
      continue;

#line 375
    Assert( collGlob.verts[edge->vertIndex[0]].useCount > 0 );
    Assert( collGlob.verts[edge->vertIndex[1]].useCount > 0 );
    collGlob.verts[edge->vertIndex[0]].useCount--;
    collGlob.verts[edge->vertIndex[1]].useCount--;
  }
}

/*
================
CM_AllocCollisionTri

Allocates a new collision triangle from the global pool, returns pointer to tri struct
================
*/
CollisionTri_t *CM_AllocCollisionTri()
{
  if ( collGlob.triCount == collGlob.maxTris )
    Error("max collision triangles (%i) exceeded\n", collGlob.maxTris);
  return &collGlob.tris[++collGlob.triCount - 1];
}


// original name unknown
static int CM_HashEdge(int vertA, int vertB)
{
  return ((vertA - CM_EDGE_HASH_SEED) * (vertB - CM_EDGE_HASH_SEED)) & CM_EDGE_HASH_MASK;
}


/*
================
CM_PartitionTris

Flood-fill assigns partition IDs to connected triangles via shared vertices
================
*/
void CM_PartitionTris()
{
  CollisionTri_t *tri;
  CmVert_t *verts[3];
  int triIndex;
  int next;
  int partitionId;
  char changed;

  next = collGlob.firstTri;
  partitionId = collGlob.partitionCount + 1;
  while ( 1 )
  {
    tri = &collGlob.tris[next];
    verts[0] = &collGlob.verts[tri->vertIndices[0]];
    verts[1] = &collGlob.verts[tri->vertIndices[1]];
    verts[2] = &collGlob.verts[tri->vertIndices[2]];
#line 401
    AssertFatal( verts[0]->partitionId == 0 );
    AssertFatal( verts[1]->partitionId == 0 );
    AssertFatal( verts[2]->partitionId == 0 );
    verts[0]->partitionId = partitionId;
    verts[1]->partitionId = partitionId;
    verts[2]->partitionId = partitionId;

    while ( 1 )
    {
      changed = 0;
      triIndex = next;
      next = -1;
#line 415
      AssertFatal( collGlob.tris[triIndex].partitionId == 0 );
      for ( tri = &collGlob.tris[triIndex]; triIndex < collGlob.triCount; triIndex++, tri++ )
      {
        if ( tri->partitionId )
          continue;
        verts[0] = &collGlob.verts[tri->vertIndices[0]];
        verts[1] = &collGlob.verts[tri->vertIndices[1]];
        verts[2] = &collGlob.verts[tri->vertIndices[2]];
#line 424
        AssertFatal( verts[0]->partitionId == 0 || verts[0]->partitionId == partitionId );
        AssertFatal( verts[1]->partitionId == 0 || verts[1]->partitionId == partitionId );
        AssertFatal( verts[2]->partitionId == 0 || verts[2]->partitionId == partitionId );
        if ( !verts[0]->partitionId && !verts[1]->partitionId && !verts[2]->partitionId )
        {
          if ( next < 0 )
            next = triIndex;
          continue;
        }
        if ( !verts[0]->partitionId )
        {
          verts[0]->partitionId = partitionId;
          changed = 1;
        }
        if ( !verts[1]->partitionId )
        {
          verts[1]->partitionId = partitionId;
          changed = 1;
        }
        if ( !verts[2]->partitionId )
        {
          verts[2]->partitionId = partitionId;
          changed = 1;
        }
        tri->partitionId = partitionId;
      }
      if ( next < 0 )
      {
        collGlob.partitionCount = partitionId;
        return;
      }
      if ( !changed )
      {
        partitionId++;
        break;
      }
    }
  }
}


/*
================
CM_CompareTrisByMaterial

qsort comparator: sorts collision tris by material index, then by texture sort key
================
*/
int CM_CompareTrisByMaterial(const void *va, const void *vb)
{
  const CollisionTri_t *tri0 = (const CollisionTri_t *)va;
  const CollisionTri_t *tri1 = (const CollisionTri_t *)vb;
  int diff;

#line 470
  Assert( tri0->ds );
  Assert( tri1->ds );

  diff = tri0->ds->surfaceFlags - tri1->ds->surfaceFlags;
  if ( diff )
    return diff;

#line 476
  Assert( tri0->ds->mtlTex );
  Assert( tri1->ds->mtlTex );
  return tri0->ds->mtlTex->surfaceFlags - tri1->ds->mtlTex->surfaceFlags;
}


/*
================
CM_SortTrisByPartition

Sorts collision triArray by material, then assigns partition IDs to groups of same-material triArray
================
*/
void CM_SortTrisByPartition(CollisionTri_t *triArray, int triCount)
{
  int partitionId;
  int i;

#line 491
  Assert( triArray );
  Assert( triCount );

  qsort(triArray, triCount, sizeof(CollisionTri_t), CM_CompareTrisByMaterial);

  partitionId = triArray[0].partitionId;
  for ( i = 0; i < triCount - 1; i++ )
  {
    if ( triArray[i].ds->surfaceFlags != triArray[i + 1].ds->surfaceFlags ||
         triArray[i].ds->mtlTex->surfaceFlags != triArray[i + 1].ds->mtlTex->surfaceFlags )
      partitionId = ++collGlob.partitionCount;
    triArray[i + 1].partitionId = partitionId;
  }
}


/*
================
CM_AssignTriToPartitionSide

Assigns a tri to one side (0=low, 1=high) of a partition split, swapping it into position
================
*/

static void SwapTris(CollisionTri_t *a, CollisionTri_t *b)
{
  CollisionTri_t temp;

  if ( a != b )
  {
    memcpy(&temp, a, sizeof(CollisionTri_t));
    memcpy(a, b, sizeof(CollisionTri_t));
    memcpy(b, &temp, sizeof(CollisionTri_t));
  }
}


static int CM_AssignTriToPartitionSide(CollisionTri_t *tri, int sideIndex, SplitPartition_t *partition, CollisionTri_t *triArray, int axis)
{

#line 540
  Assert( tri );
  Assert( triArray );
  Assert( axis >= 0 && axis < 3 );
  Assert( partition );
  Assert( partition->unusedCount > 0 );

  if ( partition->sideMins[sideIndex] > tri->mins[axis] )
    partition->sideMins[sideIndex] = tri->mins[axis];
  if ( partition->sideMaxs[sideIndex] < tri->maxs[axis] )
    partition->sideMaxs[sideIndex] = tri->maxs[axis];

#line 551
  Assert( sideIndex == 0 || sideIndex == 1 );

  SwapTris(&triArray[partition->sideCount[0] + sideIndex * (partition->unusedCount - 1)], tri);

  partition->unusedCount--;
  return ++partition->sideCount[sideIndex];
}


/*
================
CM_SubdivideTriArray

Subdivides a collision triangle array along the given axis, splitting into two groups
================
*/
static int CM_SubdivideTriArray(CollisionTri_t *triArray, int triCount, int axis, int failureMode)
{
  SplitPartition_t partition;
  CollisionTri_t *best;
  CollisionTri_t *tri;
  int triIndex;

  partition.sideMins[0] = MAX_WORLD_COORD;
  partition.sideMins[1] = MAX_WORLD_COORD;
  partition.sideMaxs[0] = MIN_WORLD_COORD;
  partition.sideMaxs[1] = MIN_WORLD_COORD;
  partition.sideCount[0] = 0;
  partition.sideCount[1] = 0;
  partition.unusedCount = triCount;

  while ( partition.unusedCount )
  {
    best = &triArray[partition.sideCount[0]];
    if ( partition.sideCount[0] <= partition.sideCount[1] &&
         !(partition.sideMaxs[0] - partition.sideMins[0] > partition.sideMaxs[1] - partition.sideMins[1]) )
    {
      tri = &triArray[partition.sideCount[0] + 1];
      for ( triIndex = 1; triIndex < partition.unusedCount; triIndex++, tri++ )
      {
        if ( best->maxs[axis] > tri->maxs[axis] )
          best = tri;
      }
      CM_AssignTriToPartitionSide(best, 0, &partition, triArray, axis);

      triIndex = 0;
      tri = &triArray[partition.sideCount[0]];
      while ( triIndex < partition.unusedCount )
      {
#line 617
        AssertFatal( partition.sideMaxs[0] <= tri->maxs[axis] );
        if ( partition.sideMaxs[0] == tri->maxs[axis] )
          CM_AssignTriToPartitionSide(tri, 0, &partition, triArray, axis);
        else
          triIndex++;
        tri++;
#line 623
        AssertFatal( tri == &triArray[partition.sideCount[0] + triIndex] );
      }
    }
    else
    {
      tri = &triArray[partition.sideCount[0] + 1];
      for ( triIndex = 1; triIndex < partition.unusedCount; triIndex++, tri++ )
      {
        if ( best->mins[axis] < tri->mins[axis] )
          best = tri;
      }
      CM_AssignTriToPartitionSide(best, 1, &partition, triArray, axis);

      triIndex = 0;
      tri = &triArray[partition.sideCount[0] + partition.unusedCount - 1];
      while ( triIndex < partition.unusedCount )
      {
#line 595
        AssertFatal( partition.sideMins[1] >= tri->mins[axis] );
        if ( partition.sideMins[1] == tri->mins[axis] )
          CM_AssignTriToPartitionSide(tri, 1, &partition, triArray, axis);
        else
          triIndex++;
        tri--;
#line 601
        AssertFatal( tri == &triArray[partition.sideCount[0] + partition.unusedCount - 1 - triIndex] );
      }
    }
  }

  if ( failureMode == 1 )
  {
    if ( !partition.sideCount[0] || !partition.sideCount[1] )
      partition.sideCount[0] = triCount / 2;
  }
  else
  {
#line 638
    Assert( failureMode == SUBDIVIDE_FAILURE_ALLOWED );
    if ( !partition.sideCount[0] || !partition.sideCount[1] )
      return 0;
    if ( partition.sideMaxs[0] - partition.sideMins[1] > 0.0f &&
         partition.sideMaxs[0] - partition.sideMins[1] > (partition.sideMaxs[1] - partition.sideMins[0]) * collGlob.overlapRatio )
      return 0;
  }

  collGlob.partitionCount++;
  tri = triArray;
  for ( triIndex = 0; triIndex < partition.sideCount[0]; triIndex++, tri++ )
    tri->partitionId = collGlob.partitionCount;
  return partition.sideCount[0];
}


/*
================
CM_GetAxisSortOrder

Determines axis sort order (largest extent first) for partition subdivision
================
*/
static void CM_GetAxisSortOrder(float *extents, int *order)
{
  int temp;

  /* start with identity order */
  order[0] = 0;
  order[1] = 1;
  order[2] = 2;

  /* sort by descending extent — largest axis first */
  if ( extents[1] > extents[0] )
  {
    order[1] = 0;
    order[0] = 1;
  }
  if ( extents[2] > extents[order[0]] )
  {
    temp = order[1];
    order[1] = order[0];
    order[2] = temp;
    order[0] = 2;
  }
  else if ( extents[2] > extents[order[1]] )
  {
    order[2] = order[1];
    order[1] = 2;
  }
}


/*
================
CollisionComputePartitionBounds

Computes the bounding box (mins/maxs) enclosing all tris in the given array
================
*/
static void CollisionComputePartitionBounds(CollisionTri_t *tris, int triCount, float *mins, float *maxs)
{
  int i;

  /* seed bounds from first tri */
  VectorCopy(tris[0].mins, mins);
  VectorCopy(tris[0].maxs, maxs);

  /* expand to enclose remaining tris */
  for ( i = 1; i < triCount; i++ )
    ExpandBounds(tris[i].mins, tris[i].maxs, mins, maxs);
}


/*
================
CollisionPartitionTris

Attempts to partition tris by splitting along the axis with largest extent
================
*/
static int CollisionPartitionTris(CollisionTri_t *triArray, int triCount)
{
  int i, result;
  int order[3];
  vec3_t mins, maxs, size, extents;
  bool tooMany;

  CollisionComputePartitionBounds(triArray, triCount, mins, maxs);

  VectorSubtract(maxs, mins, size);
  VectorSubtract(size, collGlob.maxExtent, extents);
  tooMany = triCount != (unsigned char)triCount;

  if ( !tooMany && extents[0] < 0.0f && extents[1] < 0.0f && extents[2] < 0.0f )
    return 0;

  CM_GetAxisSortOrder(extents, order);
  for ( i = 0; i < 3; i++ )
  {
    if ( !(extents[order[i]] > 0.0f) )
      break;
    result = CM_SubdivideTriArray(triArray, triCount, order[i], 0);
    if ( result )
      return result;
  }

  if ( tooMany )
    return CM_SubdivideTriArray(triArray, triCount, order[0], 1);
  return 0;
}


/*
================
CM_BuildCollisionTreeSplitRecursive

Recursively splits a tri array into partitions until each is below minTrisPerLeaf threshold
================
*/
void CM_BuildCollisionTreeSplitRecursive(CollisionTri_t *triArray, int triCount)
{
  int result;

  while ( triCount >= 2 * collGlob.minTrisPerLeaf )
  {
    result = CollisionPartitionTris(triArray, triCount);
    if ( !result )
      break;
    CM_BuildCollisionTreeSplitRecursive(triArray, result);
    triCount -= result;
    triArray += result;
  }
}


/*
================
CM_ForEachPartitionGroup

Iterates over groups of tris with the same partition ID, calling callback(triArray, triCount) for each group
================
*/
void CM_ForEachPartitionGroup(void (*callback)(CollisionTri_t *, int))
{
  CollisionTri_t *tri;
  int start, end;

  for ( start = collGlob.firstTri; start < collGlob.triCount; start = end )
  {
    tri = &collGlob.tris[start];
    for ( end = start + 1; end < collGlob.triCount && tri->partitionId == collGlob.tris[end].partitionId; end++ )
      ;
    callback(tri, end - start);
  }
}


/*
================
CM_ComparePartitionId

qsort comparator: sorts collision tris by partition ID
================
*/
int CM_ComparePartitionId(const void *va, const void *vb)
{
  const CollisionTri_t *a = (const CollisionTri_t *)va;
  const CollisionTri_t *b = (const CollisionTri_t *)vb;
  return a->partitionId - b->partitionId;
}


inline void CM_SortTrisByPartitionId()
{
  qsort(&collGlob.tris[collGlob.firstTri], collGlob.triCount - collGlob.firstTri, sizeof(CollisionTri_t), CM_ComparePartitionId);
}


/*
================
CM_BuildCollisionTreeLeaf

Creates a leaf node in the collision tree from the given tri array
================
*/
void CM_BuildCollisionTreeLeaf(CollisionTri_t *triArray, int triCount)
{
  CmPartition_t *part;

  part = &collGlob.partitions[triArray->partitionId - 1];
  part->triArray = triArray;
  part->triCount = triCount;
  CollisionComputePartitionBounds(triArray, triCount, part->sideMins, &part->sideMaxs[1]);
  part->emitIndex = part - collGlob.partitions;
}


/*
================
CM_FilterWindingIntoTree

Clips a winding against the BSP tree, distributing partition IDs to leaf nodes
================
*/
int CM_FilterWindingIntoTree(winding_t *w, int partitionId, node_t *node)
{
  drawSurfRef_t *ref;
  drawSurfRef_t *newRef;
  winding_t *front, *back;
  int count;
  plane_t *plane;

#line 798
  Assert( w );

  if ( node->planenum != -1 )
  {
    plane = MAP_PLANE(node->planenum);
    ClipWindingEpsilon(w, plane->normal, plane->dist, ON_EPSILON, &front, &back, 1);

#line 803
    Assert( front != w );
    Assert( back != w );

    FreeWinding(w);
    count = 0;
    if ( front )
      count = CM_FilterWindingIntoTree(front, partitionId, node->children[0]);
    if ( back )
      count += CM_FilterWindingIntoTree(back, partitionId, node->children[1]);
    return count;
  }

  FreeWinding(w);
  if ( node->opaque )
    return 0;

  for ( ref = node->drawSurfReferences; ref; ref = ref->nextRef )
  {
    if ( ref->outputNumber == partitionId )
      return 0;
  }

  newRef = (drawSurfRef_t *)operator new(sizeof(*newRef));
  newRef->outputNumber = partitionId;
  newRef->nextRef = node->drawSurfReferences;
  node->drawSurfReferences = newRef;
  return 1;
}


/*
================
CM_BuildCollisionTree

Builds the collision tree: partitions tris by material, subdivides by axis, creates leaf nodes
================
*/
void CM_BuildCollisionTree()
{
  CM_PartitionTris();
  CM_SortTrisByPartitionId();
  CM_ForEachPartitionGroup(CM_SortTrisByPartition);
  CM_ForEachPartitionGroup(CM_BuildCollisionTreeSplitRecursive);
  CM_ForEachPartitionGroup(CM_BuildCollisionTreeLeaf);
}


/*
================
CM_BuildTriWindings

Builds windings from collision tri vertices and filters them into the BSP tree
================
*/
void CM_BuildTriWindings(node_t *tree)
{
  CmPartition_t *part;
  CollisionTri_t *tri;
  winding_t *w;
  int i, j;

  for ( i = collGlob.firstPartition; i < collGlob.partitionCount; i++ )
  {
    part = &collGlob.partitions[i];
    tri = part->triArray;
    for ( j = 0; j < part->triCount; j++, tri++ )
    {
      w = AllocWinding(3);
      w->numpoints = 3;
      VectorCopy(collGlob.verts[tri->vertIndices[0]].xyz, w->p[0]);
      VectorCopy(collGlob.verts[tri->vertIndices[1]].xyz, w->p[1]);
      VectorCopy(collGlob.verts[tri->vertIndices[2]].xyz, w->p[2]);
      CM_FilterWindingIntoTree(w, i, tree);
    }
  }
}


static CmCollideBox_t *CM_MakeParentBox(int count, CmCollideBox_t *head)
{
  CmCollideBox_t *parent;
  CmCollideBox_t *box;

  if ( count == 1 )
    return head;
  parent = (CmCollideBox_t *)operator new(sizeof(*parent));
  parent->partition = NULL;
  parent->child = head;
  parent->next = NULL;
  ClearBounds(parent->mins, parent->maxs);
  for ( box = head; box; box = box->next )
    ExpandBounds(box->mins, box->maxs, parent->mins, parent->maxs);
  return parent;
}


static int CM_PartitionMaterialDiff(const CmPartition_t *a, const CmPartition_t *b)
{
  int diff;

  diff = a->triArray->ds->surfaceFlags - b->triArray->ds->surfaceFlags;
  if ( !diff )
    return a->triArray->ds->mtlTex->surfaceFlags - b->triArray->ds->mtlTex->surfaceFlags;
  return diff;
}


/*
================
CM_ComparePartitions

qsort comparator: sorts partitions by material index, then by texture sort key
================
*/
int CM_ComparePartitions(const void *elem1, const void *elem2)
{
  const CmPartition_t *part0 = *(const CmPartition_t *const *)elem1;
  const CmPartition_t *part1 = *(const CmPartition_t *const *)elem2;
  int diff;

  diff = part0->triArray->ds->surfaceFlags - part1->triArray->ds->surfaceFlags;
  if ( !diff )
    return part0->triArray->ds->mtlTex->surfaceFlags - part1->triArray->ds->mtlTex->surfaceFlags;
  return diff;
}


typedef struct BoxBounds_s { int v[6]; } BoxBounds_t;

static CmCollideBox_t *CM_NewCollideBox(CmPartition_t *part, CmCollideBox_t *next)
{
  CmCollideBox_t *box;

  box = (CmCollideBox_t *)operator new(sizeof(*box));
  VectorCopy((float *)part, box->mins);
  VectorCopy((float *)part + 3, box->maxs);
  box->partition = part;
  box->child = NULL;
  box->next = next;
  return box;
}


/*
================
CM_BuildLeafCollision

Builds collision box hierarchy for BSP leaf — groups partitions by material, links into leaf->collideBoxList
================
*/
void CM_BuildLeafCollision(node_t *leaf)
{
  CmPartition_t *partitions[MAX_MAP_COLLISION_PARTS];
  CmPartition_t *first;
  CmCollideBox_t *list;
  int count;
  drawSurfRef_t *ref;
  int partitionIndexFirst;
  int i;

#line 945
  Assert( leaf->planenum == PLANENUM_LEAF );
  if ( !leaf->drawSurfReferences )
    return;

  count = 0;
  for ( ref = leaf->drawSurfReferences; ref; ref = ref->nextRef )
  {
    partitions[count] = &collGlob.partitions[ref->outputNumber];
    count++;
  }

  qsort(partitions, count, sizeof(CmPartition_t *), CM_ComparePartitions);

  for ( partitionIndexFirst = 0; partitionIndexFirst < count; partitionIndexFirst = i )
  {
    first = partitions[partitionIndexFirst];
    list = CM_NewCollideBox(first, NULL);
    for ( i = partitionIndexFirst + 1; i < count; i++ )
    {
      if ( CM_PartitionMaterialDiff(partitions[i], first) )
        break;
      list = CM_NewCollideBox(partitions[i], list);
    }
#line 970
    AssertFatal( leaf->collideBoxList == NULL || partitionIndexFirst != 0 );
    list = CM_MakeParentBox(i - partitionIndexFirst, list);
    list->next = (CmCollideBox_s *)leaf->collideBoxList;
    leaf->collideBoxList = list;
  }
}


/*
================
CM_BuildNodeCollision_r

Recursively walks the BSP tree, building collision data at each leaf
================
*/
void CM_BuildNodeCollision_r(node_t *node)
{

  while ( 1 )
  {
#line 982
    Assert( node );
    if ( node->planenum == PLANENUM_LEAF )
      break;
    CM_BuildNodeCollision_r(node->children[0]);
    node = node->children[1];
  }
  CM_BuildLeafCollision(node);
}


/*
================
CM_EmitCollisionVerts

Emits collision vertices to the BSP file format
================
*/
void CM_EmitCollisionVerts()
{
  CmVert_t *cv;
  DiskCollVertex *emit;
  int i;

  for ( i = collGlob.firstVert; i < collGlob.vertCount; i++ )
  {
    cv = &collGlob.verts[i];

    /* skip unreferenced verts (convex edge optimization removed them) */
    if ( !cv->useCount )
    {
      cv->emitIndex = -1;
      continue;
    }

    if ( collisionVertCount == MAX_MAP_COLLISION_VERTS )
      Error("MAX_MAP_COLLISIONVERTS (%i) exceeded", MAX_MAP_COLLISION_VERTS);

    /* write vert to BSP lump */
    cv->emitIndex = collisionVertCount;
    emit = &collisionVerts[collisionVertCount];
    emit->checkStamp = 0;
    VectorCopy(cv->xyz, emit->xyz);
    collisionVertCount++;
  }
}


/*
================
CM_EmitCollisionEdges

Emits collision edges to the BSP file format
================
*/
void CM_EmitCollisionEdges()
{
  CollisionEdge_t *edge;
  DiskCollEdge *emit;
  int i;

  for ( i = collGlob.firstEdge; i < collGlob.edgeCount; i++ )
  {
    edge = &collGlob.edges[i];

    /* skip reverse-matched edges */
    if ( edge->reverseMatch )
    {
      edge->emitIndex = -1;
    }
    else
    {
      if ( collisionEdgeCount == MAX_MAP_COLLISION_EDGES )
        Error("MAX_MAP_COLLISIONEDGES (%i) exceeded", MAX_MAP_COLLISION_EDGES);

      edge->emitIndex = collisionEdgeCount;

      /* write edge to BSP lump */
      emit = &collisionEdges[collisionEdgeCount];
      emit->checkStamp = 0;
      VectorCopy(edge->origin, emit->origin);
      AxisCopy(edge->axis, emit->axis);
      emit->length = edge->length;
      collisionEdgeCount++;
    }
  }
}


/*
================
CM_EmitCollisionTris

Emits collision triangles to the BSP file format, resolving vertex/edge indices
================
*/
static void CM_EmitCollisionTris(CollisionTri_t *triArray, int triCount)
{
  DiskCollTriangle *emit;
  CollisionTri_t *tri;
  int i, j;

  for ( i = 0; i < triCount; i++ )
  {
    if ( collisionTriCount == MAX_MAP_COLLISION_TRIS )
      Error("MAX_MAP_COLLISIONTRIS (%i) exceeded", MAX_MAP_COLLISION_TRIS);

    emit = &collisionTris[collisionTriCount];

    /* copy plane and barycentric coords */
    tri = &triArray[i];
    VectorCopy4(tri->plane, emit->plane);
    VectorCopy4(tri->svec, emit->svec);
    VectorCopy4(tri->tvec, emit->tvec);

    /* resolve vertex and edge emit indices */
    for ( j = 0; j < 3; j++ )
      emit->vertIndices[j] = collGlob.verts[tri->vertIndices[j]].emitIndex;
    for ( j = 0; j < 3; j++ )
      emit->edgeIndices[j] = collGlob.edges[tri->edgeIdx[j]].emitIndex;

    collisionTriCount++;
  }
}


/*
================
CM_EmitCollisionBorders

Emits collision border data — computes edge normals, plane distances, and cross-product orientation
================
*/
static char CM_EmitCollisionBorders(CollisionTri_t *triArray, int triCount)
{
  CollisionEdge_t *edge;
  DiskCollBorder *border;
  float *vert;
  float normLen, planeDist, scaledDist;
  int i, j;
  CollisionTri_t *tri;
  char borderCount;

  borderCount = 0;

  tri = triArray;
  for ( i = 0; i < triCount; i++, tri++ )
  {
    for ( j = 0; j < 3; j++ )
    {
      edge = &collGlob.edges[tri->edgeIdx[j]];

      /* skip reverse-matched or unprocessed edges */
      if ( edge->reverseMatch || !edge->processed )
        continue;

      /* clear processed flag if material differs (but still emit border) */
      if ( edge->matId )
        edge->processed = 0;

      if ( collisionBorderCount == MAX_MAP_COLLISION_BORDERS )
        Error("MAX_MAP_COLLISIONBORDERS (%i) exceeded", MAX_MAP_COLLISION_BORDERS);

      /* compute 2D edge normal (perpendicular in XY plane) */
      border = &collisionBorders[collisionBorderCount];
      border->distEq[0] = -edge->axis[2][1];
      border->distEq[1] = edge->axis[2][0];
      normLen = Vec2Normalize(border->distEq);
      if ( normLen == 0.0f )
        continue;

      /* compute plane distance and orient normal away from opposite vertex */
      border->distEq[2] = Dot2Product(border->distEq, edge->origin);

      if ( Dot2Product(border->distEq, collGlob.verts[edge->oppositeVert].xyz) - border->distEq[2] < 0.0f )
      {
        vert = edge->origin;
        border->zSlope = edge->axis[2][2] / normLen;
      }
      else
      {
        /* flip normal to point away from opposite vertex */
        VectorNegate(border->distEq, border->distEq);
        vert = collGlob.verts[edge->vertIndex[1]].xyz;
        border->zSlope = -edge->axis[2][2] / normLen;
      }

      border->zBase = vert[2];
      border->start = border->distEq[1] * vert[0] - border->distEq[0] * vert[1];
      border->length = normLen * edge->length;
      collisionBorderCount++;
      borderCount++;
    }
  }
  return borderCount;
}


/*
================
CM_EmitCollisionPartitions

Emits all collision partitions to the BSP file, writing tris and borders for each
================
*/
void CM_EmitCollisionPartitions()
{
  CmPartition_t *partition;
  DiskCollPartition *diskPartition;
  int i;

  for ( i = collGlob.firstPartition; i < collGlob.partitionCount; i++ )
  {
    if ( collisionPartCount == MAX_MAP_COLLISION_PARTS )
      Error("MAX_MAP_COLLISIONPARTITIONS (%i) exceeded", MAX_MAP_COLLISION_PARTS);

    partition = &collGlob.partitions[i];
    diskPartition = &collisionParts[collisionPartCount];

    diskPartition->checkStamp = 0;
    diskPartition->triCount = partition->triCount;

    /* assert tri count fits in byte */
#line 1143
    Assert( diskPartition->triCount == partition->triCount );

    /* diskPartition tris and borders for this partition */
    diskPartition->firstTriIndex = collisionTriCount;
    diskPartition->firstBorderIndex = collisionBorderCount;
    CM_EmitCollisionTris(partition->triArray, partition->triCount);
    diskPartition->borderCount = CM_EmitCollisionBorders(partition->triArray, partition->triCount);
    collisionPartCount++;
  }
}


/*
================
CM_EmitCollision

Original name unknown. Emits the collision edge, vertex and partition lumps.
================
*/
void CM_EmitCollision()
{
  CM_EmitCollisionVerts();
  CM_EmitCollisionEdges();
  CM_EmitCollisionPartitions();
}


/*
================
EmitLeafBrushes

Entry point: builds and emits collision data for curve/terrain surfaces in a BSP model
================
*/
void EmitLeafBrushes(entity_t *model, tree_t *tree)
{

  if ( !entity_num )
    printf("\nbuilding curve/terrain collision...\n");

  /* collect collision tris from patch/terrain surfaces */
  CollisionBegin();
  CollisionAddSurfaces(model);
  /* if any tris were added, build and emit collision data */
  if ( collGlob.triCount != collGlob.firstTri )
  {
    CM_BuildCollisionTree();
    CM_BuildTriWindings(tree->headnode);
    CM_BuildNodeCollision_r(tree->headnode);
    CM_EmitCollision();
  }
}

} // extern "C"
