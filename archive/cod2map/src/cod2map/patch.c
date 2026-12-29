/*
patch.c — Patch and terrain surface processing

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"
#define MAX_PATCH_SIZE 32


static void ExpandPatchBounds(float amount, float *mins, float *maxs);
static void CenterPatchLightmapCoords(mapDrawSurface_t *surf);
mapDrawSurface_t *DrawSurfaceForMesh(Patch_t *pt);
static void MeshToTriangles(Patch_t *mesh, unsigned int *numIndexes, int *numVerts, MeshVert_t *drawVerts, unsigned short *indexes);
void PackColor(unsigned char *out, unsigned char r, unsigned char g, unsigned char b, unsigned char a);

/*
================
PrintCtrl

Debug print of a 3x3 control grid (Quake III q3map), never called
================
*/
void PrintCtrl(vec3_t ctrl[9])
{
  int i, j;

  for ( i = 0; i < 3; i++ )
  {
    for ( j = 0; j < 3; j++ )
      _printf("(%5.2f %5.2f %5.2f) ", ctrl[i * 3 + j][0], ctrl[i * 3 + j][1], ctrl[i * 3 + j][2]);
    _printf("\n");
  }
}


static void *AllocOrUseStack(int count, void *stackBuf, int stackCapacity, int elemSize)
{
  if ( count <= stackCapacity )
    return stackBuf;
  return malloc(count * elemSize);
}


static void FreeIfNotStack(void *ptr, void *stackBuf)
{
  if ( ptr != stackBuf )
    free(ptr);
}


/*
================
ParsePatchVertex

Parses a single vertex from map file (position, color, texcoords)
================
*/
static int ParsePatchVertex(const char **parsePtr, const orientation_t *orient, float scale, MeshVert_t *patchVert)
{
  unsigned char *color;
  const char *token;
  float pos[3];
  int flags;

#line 152
  Assert( patchVert );
  Com_MatchToken(parsePtr, "v", 0);
  pos[0] = Com_ParseFloatOnLine(parsePtr);
  pos[1] = Com_ParseFloatOnLine(parsePtr);
  pos[2] = Com_ParseFloatOnLine(parsePtr);
  ScaledOrientationPosToWorldPos(orient, scale, pos, patchVert->xyz);
  color = (unsigned char *)&patchVert->color;
  token = Com_Parse(parsePtr);
  if ( !strcmp(token, "c") )
  {
    color[2] = Com_ParseIntOnLine(parsePtr);  /* B */
    color[1] = Com_ParseIntOnLine(parsePtr);  /* G */
    color[0] = Com_ParseIntOnLine(parsePtr);  /* R */
    color[3] = Com_ParseIntOnLine(parsePtr);  /* A */
  }
  else
  {
    /* no color token — use white defaults */
    Com_UngetToken();
    PackColor(color, 0xFF, 0xFF, 0xFF, 0xFF);
  }
  Com_MatchToken(parsePtr, "t", 0);
  patchVert->st[0] = Com_ParseFloatOnLine(parsePtr) * (1.0f / 1024.0f);
  patchVert->st[1] = Com_ParseFloatOnLine(parsePtr) * (1.0f / 1024.0f);
  patchVert->lightmap[0] = Com_ParseFloatOnLine(parsePtr) * sampleScale * (1.0f / 1024.0f);
  patchVert->lightmap[1] = Com_ParseFloatOnLine(parsePtr) * sampleScale * (1.0f / 1024.0f);

  token = Com_Parse(parsePtr);
  if ( !strcmp(token, "f") )
  {
    flags = Com_ParseIntOnLine(parsePtr);
  }
  else
  {
    flags = 0;
    Com_UngetToken();
  }
  return flags;
}


/*
================
ParsePatch

Parses a mesh/curve from the map file
================
*/

void ParsePatch(const char **parsePtr, int patchType, const orientation_t *orient, float brushScale, const char *mapName)
{
  Patch_t *patch;
  struct { int width, height, subdivLevel; MeshVert_t *verts; int *indices; } mesh;
  int col, row;
  short brushFlags;
  int toolFlags;
  char matName[MAX_QPATH], lmMatName[MAX_QPATH];

  Com_MatchToken(parsePtr, "{", 0);

  brushFlags = ParseContentsFlags(parsePtr);
  toolFlags = ParseToolFlags(parsePtr);
  Com_SetSpaceDelimited(1);
  strcpy(matName, Com_Parse(parsePtr));
  strcpy(lmMatName, Com_Parse(parsePtr));
  Com_SetSpaceDelimited(0);

  mesh.width = Com_ParseInt(parsePtr);
  mesh.height = Com_ParseInt(parsePtr);
  Com_ParseInt(parsePtr);
  mesh.subdivLevel = Com_ParseInt(parsePtr);

  if ( mesh.width < 0 || mesh.width > MAX_PATCH_SIZE || mesh.height < 0 || mesh.height > MAX_PATCH_SIZE )
    Error("ParsePatch: bad size %i x %i", mesh.width, mesh.height);

  mesh.verts = malloc(sizeof(MeshVert_t) * mesh.width * mesh.height);
  mesh.indices = malloc(sizeof(int) * mesh.width * mesh.height);

  /* parse vertices in column-major order */
  for ( col = 0; col < mesh.width; col++ )
  {
    Com_MatchToken(parsePtr, "(", 0);
    for ( row = 0; row < mesh.height; row++ )
    {
      mesh.indices[row * mesh.width + col] = ParsePatchVertex(parsePtr, orient, brushScale, &mesh.verts[row * mesh.width + col]);
    }
    Com_MatchToken(parsePtr, ")", 0);
  }

  Com_MatchToken(parsePtr, "}", 0);
  Com_MatchToken(parsePtr, "}", 0);

  if ( !noCurveBrushes )
  {
    /* create patch structure */
    patch = malloc(sizeof(Patch_t));
    memset(patch, 0, sizeof(Patch_t));
    patch->outputNumber = -1;
    patch->material = LoadMaterial(matName);
    patch->lmMaterial = LoadMaterial(lmMatName);
    memcpy(&patch->width, &mesh, sizeof(mesh));
    patch->patchType = patchType;
    patch->entityNum = map_entity_num - 1;
    patch->brushNum = entitySourceBrushes;
    patch->mapName = mapName;

    /* set surface flags from material, apply brush flags */
    patch->surfaceFlags = patch->material->contentFlags;
    if ( brushFlags & (CONTENTS_CLIPSHOT | CONTENTS_MISSILECLIP) )
      patch->surfaceFlags &= ~(CONTENTS_DETAIL | CONTENTS_SOLID);
    if ( brushFlags & CONTENTS_CLIPSHOT )
      patch->surfaceFlags |= CONTENTS_CLIPSHOT;
    if ( brushFlags & CONTENTS_MISSILECLIP )
      patch->surfaceFlags |= CONTENTS_MISSILECLIP;
    if ( brushFlags & CONTENTS_NONCOLLIDING )
      patch->surfaceFlags |= CONTENTS_NONCOLLIDING;
    patch->contentFlags = toolFlags | (unsigned short)patch->material->toolFlagsWord;

    /* link into entity's patch list */
    patch->next = mapent->patches;
    mapent->patches = patch;
  }
}


/*
================
FindSharedVertex

Finds existing vertex in pool or adds new one (vertex dedup)
================
*/
static int FindSharedVertex(int *vertCount, MeshVert_t *srcVert, MeshVert_t *pool)
{
  int i;

  /* search for matching vertex */
  for ( i = 0; i < *vertCount; i++ )
  {
    if ( Vec3Equal(pool[i].xyz, srcVert->xyz)
      && !(fabs(pool[i].st[0] - srcVert->st[0]) > 0.01f * 0.001f)
      && !(fabs(pool[i].st[1] - srcVert->st[1]) > 0.01f * 0.001f) )
      return i;
  }

  /* not found — add new vertex */
#line 325
  Assert( i == *vertCount );
  (*vertCount)++;
  memcpy(&pool[i], srcVert, sizeof(MeshVert_t));
  pool[i].normal[0] = 0.0f;
  pool[i].normal[1] = 0.0f;
  pool[i].normal[2] = 0.0f;
  return i;
}


/*
================
EmitTriangle

Emits one triangle, accumulates face normal onto vertex normals
================
*/
static void EmitTriangle(MeshVert_t *verts, unsigned short *indexes, unsigned int *numTris, unsigned short idx0, unsigned short idx1, unsigned short idx2)
{
  MeshVert_t *v0, *v1, *v2;
  float plane[4];
  int triBase;

  if ( idx0 == idx1 || idx1 == idx2 || idx2 == idx0 )
    return;

  if ( !PlaneFromPoints(plane, verts[idx0].xyz, verts[idx1].xyz, verts[idx2].xyz) )
    return;

  VectorAdd(verts[idx0].normal, plane, verts[idx0].normal);
  VectorAdd(verts[idx1].normal, plane, verts[idx1].normal);
  VectorAdd(verts[idx2].normal, plane, verts[idx2].normal);

  triBase = 3 * *numTris;
  indexes[triBase] = idx0;
  indexes[triBase + 1] = idx1;
  indexes[triBase + 2] = idx2;
  ++*numTris;
}


/*
================
MeshToTriangles

Converts mesh grid into indexed triangles with vertex dedup
================
*/
static void MeshToTriangles(Patch_t *mesh, unsigned int *numIndexes, int *numVerts, MeshVert_t *drawVerts, unsigned short *indexes)
{
  unsigned short vertexMap[0x40000];
  int base, nextBase;
  int i, row, col, count;

  *numIndexes = 0;
  *numVerts = 0;

  count = mesh->width * mesh->height;
  for ( i = 0; i < count; i++ )
    vertexMap[i] = FindSharedVertex(numVerts, &mesh->vertexData[i], drawVerts);

  for ( row = 0; row < mesh->height - 1; row++ )
  {
    for ( col = 0; col < mesh->width - 1; col++ )
    {
      base = row * mesh->width + col;
      nextBase = base + mesh->width;

      if ( ((unsigned char *)mesh->indexData)[base * 4] & 1 )
      {
        EmitTriangle(drawVerts, indexes, numIndexes, vertexMap[base], vertexMap[nextBase + 1], vertexMap[base + 1]);
        EmitTriangle(drawVerts, indexes, numIndexes, vertexMap[nextBase + 1], vertexMap[base], vertexMap[nextBase]);
      }
      else
      {
        EmitTriangle(drawVerts, indexes, numIndexes, vertexMap[base], vertexMap[nextBase], vertexMap[base + 1]);
        EmitTriangle(drawVerts, indexes, numIndexes, vertexMap[base + 1], vertexMap[nextBase], vertexMap[nextBase + 1]);
      }
    }
  }

  for ( i = 0; i < *numVerts; i++ )
    Vec3Normalize(drawVerts[i].normal);
}


/*
================
DrawSurfaceForTerrain

Creates a draw surface from terrain subdivision data
================
*/
mapDrawSurface_t *DrawSurfaceForTerrain(TerrainNode_t *terrain)
{
  mapDrawSurface_t *surf;
  int i;

  surf = AllocDrawSurf();
  surf->entityNum = -1;
  surf->brushNum = -1;
  surf->mapName = "";
  surf->mtlTex = terrain->shaderInfo;
  surf->materialName = terrain->materialName;
  surf->surfaceFlags = terrain->surfaceFlags;
  surf->contentFlags = terrain->contentFlags;
  surf->mapBrush = 0;
  surf->side = 0;
  surf->isTerrain = 1;

  /* copy index data */
  surf->numIndexes = terrain->numIndexes;
  surf->indexes = malloc(sizeof(int) * surf->numIndexes);
  for ( i = 0; i < surf->numIndexes; i++ )
    surf->indexes[i] = terrain->indexes[i];

  /* copy vertex data */
  surf->vertCount = terrain->numVerts;
  surf->verts = malloc(sizeof(MeshVert_t) * surf->vertCount);
  memcpy(surf->verts, terrain->verts, sizeof(MeshVert_t) * surf->vertCount);

  CenterPatchLightmapCoords(surf);
  surf->lightStyle = LIGHTSTYLE_NONE;
  surf->fogNum = -1;
  surf->outputNumber = terrain->outputNumber;

  return surf;
}


/*
================
SubdivideTerrain

Recursively splits terrain into lightmap-sized chunks (max 512x512)
================
*/

static void SubdivideTerrain(entity_t *entity, MeshVert_t *verts, int vertCount, unsigned short *indexes, int triCount, Patch_t *mesh)
{
  float mins[3], maxs[3], size[3];
  float lmMins[2], lmMaxs[2];
  unsigned short *splitIndexes[32];
  MeshVert_t *splitVerts[32];
  unsigned short *splitVertMap[32];
  unsigned short splitVertCount[32];
  unsigned short splitTriCount[32];
  TerrainNode_t *terrain;
  int splitCount;
  int axis;
  int lmapWidth, lmapHeight;
  int usedGrids;
  float splitStep;
  float center;
  unsigned short i0, i1, i2;
  int grid;
  int i;

  ClearBounds(mins, maxs);
  ClearBounds2D(lmMins, lmMaxs);

  for ( i = 0; i < vertCount; i++ )
  {
    AddPointToBounds(verts[i].xyz, mins, maxs);
    AddPointToBounds2D(verts[i].lightmap, lmMins, lmMaxs);
  }

  ExpandPatchBounds(0.1f, mins, maxs);
  size[0] = maxs[0] - mins[0];
  size[1] = maxs[1] - mins[1];
  size[2] = maxs[2] - mins[2];

  lmapWidth = LightmapTexelSize(lmMins[0], lmMaxs[0]);
  lmapHeight = LightmapTexelSize(lmMins[1], lmMaxs[1]);

  splitCount = 0;
  axis = 0;

  if ( lmapWidth > 512 || lmapHeight > 512 )
  {
    axis = Vec3MajorAxis(size);
    splitCount = (int)ceil((lmapWidth > lmapHeight ? lmapWidth : lmapHeight) * 0.0021186441f);
  }

  if ( splitCount )
  {
#line 517
    Assert( splitCount >= 2 );

    splitStep = (float)splitCount / size[axis];
#line 519
    Assert( splitStep > 0 );

    if ( splitCount > 32u )
      Error("terrain mesh exceeded maximum lightmap splits (%i > %i)\n", splitCount, 32);

    for ( i = 0; i < splitCount; i++ )
    {
      splitIndexes[i] = (unsigned short *)malloc(triCount * 3 * 2);
      splitVerts[i] = (MeshVert_t *)malloc(vertCount * sizeof(MeshVert_t));
      splitVertMap[i] = (unsigned short *)malloc(vertCount * 2);
      memset(splitVertMap[i], -1, vertCount * 2);
      splitVertCount[i] = 0;
      splitTriCount[i] = 0;
    }

    usedGrids = 0;

    for ( i = 0; i < triCount; i++ )
    {
      i0 = indexes[i * 3 + 0];
      i1 = indexes[i * 3 + 1];
      i2 = indexes[i * 3 + 2];

      center = (verts[i0].xyz[axis] + verts[i1].xyz[axis] + verts[i2].xyz[axis]) * 0.33333334f;

      grid = (int)floor((center - mins[axis]) * splitStep);

#line 546
      AssertMsg( grid >= 0 && grid < splitCount, va("%g %g %g -> %i", center, mins[axis], splitStep, grid) );

#line 548
      Assert( i0 < vertCount );
      Assert( i1 < vertCount );
      Assert( i2 < vertCount );

      if ( splitVertMap[grid][i0] == 0xFFFF )
      {
        splitVertMap[grid][i0] = splitVertCount[grid];
        splitVerts[grid][splitVertMap[grid][i0]] = verts[i0];
        splitVertCount[grid]++;
      }

      if ( splitVertMap[grid][i1] == 0xFFFF )
      {
        splitVertMap[grid][i1] = splitVertCount[grid];
        splitVerts[grid][splitVertMap[grid][i1]] = verts[i1];
        splitVertCount[grid]++;
      }

      if ( splitVertMap[grid][i2] == 0xFFFF )
      {
        splitVertMap[grid][i2] = splitVertCount[grid];
        splitVerts[grid][splitVertMap[grid][i2]] = verts[i2];
        splitVertCount[grid]++;
      }

#line 573
      Assert( splitVertCount[grid] <= vertCount );

      splitIndexes[grid][splitTriCount[grid] * 3 + 0] = splitVertMap[grid][i0];
      splitIndexes[grid][splitTriCount[grid] * 3 + 1] = splitVertMap[grid][i1];
      splitIndexes[grid][splitTriCount[grid] * 3 + 2] = splitVertMap[grid][i2];

      if ( splitTriCount[grid] == 0 )
        usedGrids++;

      splitTriCount[grid]++;
    }

    for ( i = 0; i < splitCount; i++ )
    {
      if ( usedGrids > 1 )
        SubdivideTerrain(entity, splitVerts[i], splitVertCount[i], splitIndexes[i], splitTriCount[i], mesh);

      free(splitIndexes[i]);
      free(splitVerts[i]);
      free(splitVertMap[i]);
    }

    if ( usedGrids > 1 )
      return;
  }

  terrain = (TerrainNode_t *)malloc(sizeof(TerrainNode_t));

  terrain->next = entity->terrainList;
  entity->terrainList = terrain;

  terrain->shaderInfo = mesh->material;
  terrain->materialName = (const char *)mesh->lmMaterial;
  terrain->surfaceFlags = mesh->surfaceFlags;
  terrain->contentFlags = mesh->contentFlags;
  terrain->outputNumber = mesh->outputNumber;

  terrain->numVerts = vertCount;
  terrain->verts = (MeshVert_t *)malloc(terrain->numVerts * sizeof(MeshVert_t));
  memcpy(terrain->verts, verts, terrain->numVerts * sizeof(MeshVert_t));

  terrain->numIndexes = triCount * 3;
  terrain->indexes = (unsigned short *)malloc(terrain->numIndexes * 2);
  memcpy(terrain->indexes, indexes, terrain->numIndexes * 2);

  if ( (terrain->shaderInfo->surfaceFlags & 0x80) && !(terrain->shaderInfo->surfaceFlags & 0x40000) )
    WriteDebugSurfaceToFile(terrain);

  DrawSurfaceForTerrain(terrain);
}


/*
================
EmitTerrainGroup

Converts terrain mesh group to triangles and subdivides for lightmaps
================
*/
void EmitTerrainGroup(entity_t *entity, Patch_t **meshList, int meshCount)
{
  unsigned char vertBuf[0x1000 * sizeof(MeshVert_t)];
  unsigned short indexBuf[0x4000];
  unsigned short indexScratchBuf[0x4000];
  unsigned short *indexScratch;
  unsigned short *indexes;
  MeshVert_t *verts;
  int triCount;
  int vertCount;
  int i;

  triCount = 0;
  vertCount = 0;
  for ( i = 0; i < meshCount; i++ )
  {
    triCount += (meshList[i]->width - 1) * (2 * meshList[i]->height - 2);
    vertCount += meshList[i]->width * meshList[i]->height;
  }

  indexScratch = (unsigned short *)AllocOrUseStack(triCount, indexScratchBuf, 0x4000, 2);
  indexes = (unsigned short *)AllocOrUseStack(triCount * 3, indexBuf, 0x4000, 2);
  verts = (MeshVert_t *)AllocOrUseStack(vertCount, vertBuf, 0x1000, sizeof(MeshVert_t));

  for ( i = 0; i < meshCount; i++ )
  {
    MeshToTriangles(meshList[i], &triCount, &vertCount, verts, indexes);
    SubdivideTerrain(entity, verts, vertCount, indexes, triCount, meshList[i]);
  }

  FreeIfNotStack(indexes, indexBuf);
  FreeIfNotStack(verts, (MeshVert_t *)vertBuf);
}


/*
================
ProcessEntityPatches

Groups terrain patches by material and emits each group
================
*/
void ProcessEntityPatches(entity_t *entity)
{
  Patch_t *stackList[1024];
  Patch_t **list;
  Patch_t *pm;
  int terrainCount;
  int first;
  int runLength;
  int i;

  terrainCount = 0;
  for ( pm = entity->patches; pm; pm = pm->next )
  {
    if ( pm->patchType )
      terrainCount++;
  }

#line 724
  Assert( terrainCount >= 0 );

  if ( !terrainCount )
    return;

  if ( terrainCount <= 1024 )
    list = stackList;
  else
    list = malloc(terrainCount * sizeof(Patch_t *));

  terrainCount = 0;
  for ( pm = entity->patches; pm; pm = pm->next )
  {
    if ( pm->patchType )
    {
      list[terrainCount] = pm;
      terrainCount++;
    }
  }

  qsort(list, terrainCount, sizeof(list[0]), ComparePatchSurfaces);

  first = 0;
  runLength = 1;
  for ( i = 1; i < terrainCount; i++ )
  {
    if ( ComparePatchSurfaces(&list[i - 1], &list[i]) != 0 )
    {
      EmitTerrainGroup(entity, &list[first], runLength);
      first = i;
      runLength = 1;
    }
    else
    {
      runLength++;
    }
  }

  EmitTerrainGroup(entity, &list[first], runLength);

  if ( list != stackList )
    free(list);
}


/*
================
PatchMapDrawSurfs

Process patches/terrain for an entity.
Creates terrain draw surfaces that trigger collision processing.
================
*/
void PatchMapDrawSurfs(entity_t *entity)
{
  Patch_t *patch;
  Patch_t *p1, *p2, *pp;
  unsigned char *connMatrix;
  int groupCount;
  int i, j, k;
  int numVerts1, numVerts2;
  MeshVert_t *verts1, *verts2;
  char connectedFlags[MAX_MAP_PATCHES];
  int processedFlags[MAX_MAP_PATCHES];
  Patch_t *patchArray[MAX_MAP_PATCHES];
  mapDrawSurface_t *surf;
  int v1Idx;
  vec3_t groupBounds[2];
  int numPatches;

  qprintf("----- PatchMapDrawSurfs -----\n");

  numPatches = 0;
  for ( patch = entity->patches; patch; patch = patch->next )
  {
      if ( patch->patchType == 0 )
          patchArray[numPatches++] = patch;
  }

  if (numPatches == 0)
      return;

  connMatrix = (unsigned char *)malloc(numPatches * numPatches);
  memset(connMatrix, 0, numPatches * numPatches);

  for (i = 0; i < numPatches; i++) {
      connMatrix[i * numPatches + i] = 1;

      for (j = i + 1; j < numPatches; j++) {
          p1 = patchArray[i];
          p2 = patchArray[j];
          numVerts2 = p2->height * p2->width;
          verts2 = p2->vertexData;

          for (k = 0; k < numVerts2; k++, verts2++) {
              numVerts1 = p1->height * p1->width;
              verts1 = p1->vertexData;
              for ( v1Idx = 0; v1Idx < numVerts1; v1Idx++, verts1++ )
              {
                  if ( fabs(verts2->xyz[0] - verts1->xyz[0]) < 1.0 &&
                       fabs(verts2->xyz[1] - verts1->xyz[1]) < 1.0 &&
                       fabs(verts2->xyz[2] - verts1->xyz[2]) < 1.0 )
                      break;
              }

              if (v1Idx != numVerts1)
                  break;
          }

          if (k != numVerts2) {
              connMatrix[j * numPatches + i] = 1;
              connMatrix[i * numPatches + j] = 1;
          } else {
              connMatrix[j * numPatches + i] = 0;
              connMatrix[i * numPatches + j] = 0;
          }
      }
  }

  memset(processedFlags, 0, sizeof(processedFlags));

  groupCount = 0;
  for (k = 0; k < numPatches; k++) {
      if (!processedFlags[k])
          groupCount++;

      memset(connectedFlags, 0, numPatches);
      GrowGroup_r(k, numPatches, connMatrix, connectedFlags);

      ClearBounds(groupBounds[0], groupBounds[1]);
      for (j = 0; j < numPatches; j++) {
          if (connectedFlags[j] != 0) {
              processedFlags[j] = 1;
              p1 = patchArray[j];
              numVerts1 = p1->height * p1->width;
              verts1 = p1->vertexData;
              for (i = 0; i < numVerts1; i++, verts1++)
                  AddPointToBounds(verts1->xyz, groupBounds[0], groupBounds[1]);
          }
      }

      pp = patchArray[k];
      pp->reserved60 = 1;

      surf = DrawSurfaceForMesh(pp);
      surf->mtlTex = pp->material;
      surf->materialName = (const char *)pp->lmMaterial;
      surf->surfaceFlags = pp->surfaceFlags;
      surf->contentFlags = pp->contentFlags;

      CenterPatchLightmapCoords(surf);
  }

  qprintf("%5i patches\n", numPatches);
  qprintf("%5i patch LOD groups\n", groupCount);
}


/*
================
GrowGroup_r

Recursively flood-fills connected patches into a group
================
*/
void GrowGroup_r(int patchNum, int patchCount, unsigned char *bordering, char *group)
{
	int		i;
	const byte *row;

	if ( group[patchNum] ) {
		return;
	}
	group[patchNum] = 1;
	row = bordering + patchNum * patchCount;
	for ( i = 0 ; i < patchCount ; i++ ) {
		if ( row[i] ) {
			GrowGroup_r( i, patchCount, bordering, group );
		}
	}
}


/* ExpandPatchBounds: inlined at its SubdivideTerrain call, but retail still emits the body */
static void ExpandPatchBounds(float amount, float *mins, float *maxs)
{
  mins[0] -= amount;
  mins[1] -= amount;
  mins[2] -= amount;
  maxs[0] += amount;
  maxs[1] += amount;
  maxs[2] += amount;
}


/*
================
ComparePatchSurfaces

qsort comparator for terrain patches (by flags, material, subdiv)
================
*/
int ComparePatchSurfaces(const void *elemA, const void *elemB)
{
  Patch_t *a = *(Patch_t **)elemA;
  Patch_t *b = *(Patch_t **)elemB;

  /* sort by surface flags first */
  if ( a->surfaceFlags != b->surfaceFlags )
    return a->surfaceFlags - b->surfaceFlags;

  /* then by content flags */
  if ( a->contentFlags != b->contentFlags )
    return a->contentFlags - b->contentFlags;

  if ( a->material != b->material )
    return ((char *)a->material - (char *)b->material) / (int)sizeof(shaderInfo_t);

  if ( a->lmMaterial != b->lmMaterial )
    return ((char *)a->lmMaterial - (char *)b->lmMaterial) / (int)sizeof(shaderInfo_t);

  return a->outputNumber - b->outputNumber;
}


/* PackColor: BGRA bytes */
void PackColor(unsigned char *out, unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
  out[2] = r;
  out[1] = g;
  out[0] = b;
  out[3] = a;
}


/*
================
CenterPatchLightmapCoords

Centers lightmap UVs around integer boundary
================
*/
static void CenterPatchLightmapCoords(mapDrawSurface_t *surf)
{
  float mins[2], maxs[2];
  int i;

  if ( !surf || !surf->mtlTex || !surf->mtlTex->globalTexture )
    return;

  mins[0] = surf->verts[0].st[0];
  mins[1] = surf->verts[0].st[1];
  maxs[0] = surf->verts[0].st[0];
  maxs[1] = surf->verts[0].st[1];

  for ( i = 1; i < surf->vertCount; i++ )
  {
    if ( mins[0] > surf->verts[i].st[0] )
      mins[0] = surf->verts[i].st[0];
    else if ( maxs[0] < surf->verts[i].st[0] )
      maxs[0] = surf->verts[i].st[0];

    if ( mins[1] > surf->verts[i].st[1] )
      mins[1] = surf->verts[i].st[1];
    else if ( maxs[1] < surf->verts[i].st[1] )
      maxs[1] = surf->verts[i].st[1];
  }

  mins[0] = (float)I_ffloor((mins[0] + maxs[0]) * 0.5f);
  mins[1] = (float)I_ffloor((mins[1] + maxs[1]) * 0.5f);

  for ( i = 0; i < surf->vertCount; i++ )
  {
    surf->verts[i].st[0] = surf->verts[i].st[0] - mins[0];
    surf->verts[i].st[1] = surf->verts[i].st[1] - mins[1];
  }
}


/*
================
DrawSurfaceForMesh

Creates a draw surface from a parsed patch
================
*/
mapDrawSurface_t *DrawSurfaceForMesh(Patch_t *pt)
{
  mesh_t *src;
  mesh_t *mesh;
  mapDrawSurface_t *surf;
  float plane[4];
  int hasPlane, i, j;

  src = (mesh_t *)&pt->width;
  mesh = CopyMesh(src);
  PutMeshOnCurve(*mesh);
  MakeMeshNormals(mesh);

  /* copy computed normals back to patch vertex data */
  for ( i = 0; i < src->width; i++ )
  {
    for ( j = 0; j < src->height; j++ )
    {
      VectorCopy(mesh->verts[j * src->width + i].normal, src->verts[j * src->width + i].normal);
    }
  }

  hasPlane = GuessPatchPlane(mesh, plane);
  FreeMesh(mesh);

  /* allocate and fill draw surface */
  surf = AllocDrawSurf();
  surf->entityNum = pt->entityNum;
  surf->brushNum = pt->brushNum;
  surf->mapName = pt->mapName;
  surf->mapBrush = 0;
  surf->side = 0;
  surf->surfaceFlags = pt->surfaceFlags;
  surf->contentFlags = pt->contentFlags;
  if ( hasPlane )
    surf->planeNum = FindFloatPlane(plane, plane[3]);
  surf->patch = 1;
  surf->patchType = pt->patchType;
  surf->hasPatchPlane = hasPlane;
  surf->subdivLevel = src->reserved;
  surf->patchWidth = src->width;
  surf->patchHeight = src->height;
  surf->vertCount = surf->patchWidth * surf->patchHeight;
  surf->verts = malloc(sizeof(MeshVert_t) * surf->vertCount);
  memcpy(surf->verts, src->verts, sizeof(MeshVert_t) * surf->vertCount);
  surf->lightStyle = LIGHTSTYLE_NONE;
  surf->fogNum = -1;
  surf->outputNumber = pt->outputNumber;

  return surf;
}


