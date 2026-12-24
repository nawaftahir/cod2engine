/*
lightmaps.c — Lightmap allocation, UV computation, baking

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"

/* free lightmap blocks this thin are dropped; original name unknown */
static const int minBlockSize = 2;
#define allowedLmapList g_lmapList

float sampleScale = 1.0f;
int   numLightmaps = 1;

LmAllowedNode_t *g_lmapList; // name unknown

MatSortEntry_t surfsOnShader[MAX_MAP_MATERIALS];
size_t numSortShaders;
int    c_exactLightmap;


static void AllocateAndBakeGroupLightmap(LightmapGroup_t *group);
static LightmapGroup_t *BuildLightmapGroups(entity_t *entity);
static void ValidateLightmapGroups(LightmapGroup_t *groupList);
static mapDrawSurface_t *MergeSortLightmapSurfaces(mapDrawSurface_t *head, int count);


float  lightmapEfficiency = 0;

/* cod2rad's poly2d.cpp. Nothing here is called any more; only the assert flags are left in the exe. */
#define MAX_VERTS_PER_POLY 8
#define POLY2D_CLIP_SLACK 4
typedef float poly2dBuf_t[MAX_VERTS_PER_POLY + POLY2D_CLIP_SLACK][2];
typedef void (*Poly2dGridCallback_t)(float area, const float *center, const float (*coords)[2], int vertCount, void *userData);

static float Poly2dAreaAndCentroid(const float (*coords)[2], int vertCount, float *centroidOut)
{
	int i;
	double doubleArea;
	double sum[2];

	i = vertCount - 1;

	doubleArea = coords[0][0] * (coords[i][1] - coords[1][1])
		+ coords[i][0] * (coords[i - 1][1] - coords[0][1]);

	sum[0] = coords[0][1] * (coords[1][0] - coords[i][0])
		* (coords[1][0] + coords[0][0] + coords[i][0])
		+ coords[i][1] * (coords[0][0] - coords[i - 1][0])
		* (coords[0][0] + coords[i][0] + coords[i - 1][0]);

	sum[1] = coords[0][0] * (coords[i][1] - coords[1][1])
		* (coords[1][1] + coords[0][1] + coords[i][1])
		+ coords[i][0] * (coords[i - 1][1] - coords[0][1])
		* (coords[0][1] + coords[i][1] + coords[i - 1][1]);

	for (i = 1; i < vertCount - 1; i++)
	{
		doubleArea = coords[i][0] * (coords[i - 1][1] - coords[i + 1][1]) + doubleArea;

		sum[0] = coords[i][1] * (coords[i + 1][0] - coords[i - 1][0])
			* (coords[i + 1][0] + coords[i][0] + coords[i - 1][0]) + sum[0];

		sum[1] = coords[i][0] * (coords[i - 1][1] - coords[i + 1][1])
			* (coords[i + 1][1] + coords[i][1] + coords[i - 1][1]) + sum[1];
	}

	centroidOut[0] = sum[0] / (doubleArea * 3.0);
	centroidOut[1] = sum[1] / (doubleArea * 3.0);

	return doubleArea;
}

static void Poly2dSplitByAxis(const float (*coords)[2], int vertCount, int axis, float dist, float (*coordsFront)[2], int *frontCountOut, float (*coordsBack)[2], int *backCountOut)
{
	int i;
	int sides[MAX_VERTS_PER_POLY];
	int j;
	float mid[2];
	float frontDist;
	int backCount;
	int frontCount;
	float backDist;

	Assert( coords );
	Assert( vertCount >= 3 && vertCount <= MAX_VERTS_PER_POLY );
	Assert( axis == 0 || axis == 1 );
	Assert( coordsFront );
	Assert( frontCountOut );
	Assert( coordsBack );
	Assert( backCountOut );

	Assert( coords != coordsFront );
	Assert( coords != coordsBack );
	Assert( coordsFront != coordsBack );

	*frontCountOut = 0;
	*backCountOut = 0;

	frontCount = 0;
	backCount = 0;

	frontDist = dist + 0.001f;
	backDist = dist - 0.001f;

	for (j = 0; j < vertCount; j++)
	{
		sides[j] = 2;

		if (coords[j][axis] > frontDist)
		{
			sides[j] = 0;
			frontCount++;
		}
		else if (coords[j][axis] < backDist)
		{
			sides[j] = 1;
			backCount++;
		}
	}

	if (backCount == 0)
	{
		memcpy(coordsFront, coords, vertCount * sizeof(float[2]));
		*frontCountOut = vertCount;
	}
	else if (frontCount == 0)
	{
		memcpy(coordsBack, coords, vertCount * sizeof(float[2]));
		*backCountOut = vertCount;
	}
	else
	{
		j = vertCount - 1;

		for (i = 0; i < vertCount; j = i, i++)
		{
			if (sides[j] == 2)
			{
				Vector2Copy(coords[j], coordsFront[*frontCountOut]);
				(*frontCountOut)++;
				Vector2Copy(coords[j], coordsBack[*backCountOut]);
				(*backCountOut)++;
			}
			else
			{
				if (sides[j] == 0)
				{
					Vector2Copy(coords[j], coordsFront[*frontCountOut]);
					(*frontCountOut)++;
				}
				else if (sides[j] == 1)
				{
					Vector2Copy(coords[j], coordsBack[*backCountOut]);
					(*backCountOut)++;
				}

				if (sides[i] != 2 && sides[i] != sides[j])
				{
					mid[1 - axis] = (coords[i][1 - axis] - coords[j][1 - axis]) * ((coords[j][axis] - dist) / (coords[j][axis] - coords[i][axis])) + coords[j][1 - axis];
					mid[axis] = dist;

					Vector2Copy(mid, coordsFront[*frontCountOut]);
					(*frontCountOut)++;
					Vector2Copy(mid, coordsBack[*backCountOut]);
					(*backCountOut)++;
				}
			}
		}

		if (*frontCountOut > MAX_VERTS_PER_POLY || *backCountOut > MAX_VERTS_PER_POLY)
			Error("MAX_VERTS_PER_POLY exceeded on 2d poly\n");
	}
}

static void SwapInt(int *a, int *b)
{
	int temp;

	temp = *a;
	*a = *b;
	*b = temp;
}

static void Poly2dSubdivideGrid(poly2dBuf_t *scratch, int vertCount, int countX, int countY, float startX, float startY, float stepX, float stepY, Poly2dGridCallback_t callback, void *userData)
{
	int y;
	int rowVertCount;
	float area;
	float curX;
	int curVertCount;
	int idxD;
	int idxA;
	float center[2];
	float maxArea;
	int i;
	float minArea;
	int x;
	int frontCount;
	float curY;
	int idxB;
	int idxC;
	int cellVertCount;
	double inv;

	minArea = stepX * stepY * 2.0000002e-06f;
	maxArea = stepX * stepY * 0.5f;

	idxA = 0;
	curVertCount = vertCount;
	idxB = 1;
	idxC = 2;
	idxD = 3;
	curY = startY;

	for (y = 0; y < countY && curVertCount != 0; y++)
	{
		if (y == countY - 1)
		{
			idxB = idxA;
			rowVertCount = curVertCount;
		}
		else
		{
			curY = curY + stepY;

			Poly2dSplitByAxis(scratch[idxA], curVertCount, 1, curY, scratch[idxD], &frontCount, scratch[idxB], &rowVertCount);

			SwapInt(&idxA, &idxD);
			curVertCount = frontCount;
		}

		curX = startX;

		for (x = 0; x < countX && rowVertCount != 0; x++)
		{
			if (x == countX - 1)
			{
				SwapInt(&idxB, &idxC);
				cellVertCount = rowVertCount;
			}
			else
			{
				curX = curX + stepX;

				Poly2dSplitByAxis(scratch[idxB], rowVertCount, 0, curX, scratch[idxD], &frontCount, scratch[idxC], &cellVertCount);

				SwapInt(&idxB, &idxD);
				rowVertCount = frontCount;
			}

			if (cellVertCount >= 3)
			{
				area = (float)fabs(Poly2dAreaAndCentroid(scratch[idxC], cellVertCount, center));

				if (!(area < minArea))
				{
					if (area < maxArea)
					{
						center[0] = 0;
						center[1] = 0;

						for (i = 0; i < cellVertCount; i++)
						{
							center[0] = center[0] + scratch[idxC][i][0];
							center[1] = center[1] + scratch[idxC][i][1];
						}

						inv = 1.0f / cellVertCount;
						center[0] = center[0] * inv;
						center[1] = center[1] * inv;
					}

					callback(area, center, scratch[idxC], cellVertCount, userData);
				}
			}
		}
	}
}

extern char lightBytes[];
static LmFreeBlock_t *lmFreeBlocks = 0;

LmFreeBlock_t *AllocFreeBlock(void)
{
  return malloc(sizeof(LmFreeBlock_t));
}


/* CoD1 q3map debug helper, not called here. CoD1 has it after SplitLightmapBlock; this place fits the retail order. */
static void ColorLightmapBlock( int lightmapNum, int x, int y, int w, int h ) {
	vec3_t color;
	float scale, value;
	byte rgb[3];
	byte *dest;
	int i, j;

	color[0] = rand() * ( 1.0f / 32767.0f );
	color[1] = rand() * ( 1.0f / 32767.0f );
	color[2] = rand() * ( 1.0f / 32767.0f );
	scale = 63.0f / ( color[0] > ( color[1] > color[2] ? color[1] : color[2] )
		? color[0] : ( color[1] > color[2] ? color[1] : color[2] ) );
	value = color[0] * scale;
	rgb[0] = 63.0f < value ? 63.0f : value;
	value = color[1] * scale;
	rgb[1] = 63.0f < value ? 63.0f : value;
	value = color[2] * scale;
	rgb[2] = 63.0f < value ? 63.0f : value;
	for ( i = y ; i < y + h ; i++ ) {
		for ( j = x ; j < x + w ; j++ ) {
			lightBytes[( ( lightmapNum * LIGHTMAP_SIZE + i ) * LIGHTMAP_SIZE + j ) * 3] = rgb[0];
			lightBytes[( ( lightmapNum * LIGHTMAP_SIZE + i ) * LIGHTMAP_SIZE + j ) * 3 + 1] = rgb[1];
			lightBytes[( ( lightmapNum * LIGHTMAP_SIZE + i ) * LIGHTMAP_SIZE + j ) * 3 + 2] = rgb[2];
		}
	}
}


static void FreeBlockRemove(LmFreeBlock_t *block)
{
  if ( block->prev )
    block->prev->next = block->next;
  if ( block->next )
    block->next->prev = block->prev;
  if ( lmFreeBlocks == block )
    lmFreeBlocks = block->next;
  free(block);
}


/*
================
MergeFreeBlocks

Merges adjacent free blocks in lightmap allocator free list
================
*/
static void MergeFreeBlocks(LmFreeBlock_t *block)
{
  LmFreeBlock_t *otherBlock;

restart:
  for ( otherBlock = lmFreeBlocks; otherBlock; otherBlock = otherBlock->next )
  {
    if ( block->lightmapIdx != otherBlock->lightmapIdx || block == otherBlock )
      continue;

    if ( block->x == otherBlock->x )
    {
#line 432
      Assert( block->y != otherBlock->y );
      if ( block->width != otherBlock->width )
        continue;
      if ( block->y == otherBlock->y + otherBlock->height )
      {
        otherBlock->height += block->height;
        FreeBlockRemove(block);
        block = otherBlock;
        goto restart;
      }
      if ( block->y + block->height == otherBlock->y )
      {
        block->height += otherBlock->height;
        FreeBlockRemove(otherBlock);
        goto restart;
      }
    }
    else if ( block->y == otherBlock->y && block->height == otherBlock->height )
    {
      if ( block->x == otherBlock->x + otherBlock->width )
      {
        otherBlock->width += block->width;
        FreeBlockRemove(block);
        block = otherBlock;
        goto restart;
      }
      if ( block->x + block->width == otherBlock->x )
      {
        block->width += otherBlock->width;
        FreeBlockRemove(otherBlock);
        goto restart;
      }
    }
  }
}


/*
================
SplitFreeBlock

Splits remainder of free block after allocation
================
*/
static void SplitFreeBlock(LmFreeBlock_t *freeBlock, int allocWidth, int allocHeight)
{
  LmFreeBlock_t *newBlock = NULL;

  if ( allocWidth == freeBlock->width )
  {
    freeBlock->y += allocHeight;
    freeBlock->height -= allocHeight;
    if ( freeBlock->height <= minBlockSize )
    {
      FreeBlockRemove(freeBlock);
      return;
    }
  }
  else if ( allocHeight == freeBlock->height )
  {
    freeBlock->x += allocWidth;
    freeBlock->width -= allocWidth;
    if ( freeBlock->width <= minBlockSize )
    {
      FreeBlockRemove(freeBlock);
      return;
    }
  }
  else
  {
    if ( allocHeight * freeBlock->width < allocWidth * freeBlock->height )
    {
      freeBlock->y += allocHeight;
      freeBlock->height -= allocHeight;
      if ( freeBlock->width - allocWidth > minBlockSize )
      {
      newBlock = AllocFreeBlock();
      newBlock->x = freeBlock->x + allocWidth;
      newBlock->y = freeBlock->y - allocHeight;
      newBlock->width = freeBlock->width - allocWidth;
      newBlock->height = allocHeight;
      }
    }
    else
    {
      freeBlock->x += allocWidth;
      freeBlock->width -= allocWidth;
      if ( freeBlock->height - allocHeight > minBlockSize )
      {
      newBlock = AllocFreeBlock();
      newBlock->x = freeBlock->x - allocWidth;
      newBlock->y = freeBlock->y + allocHeight;
      newBlock->width = allocWidth;
      newBlock->height = freeBlock->height - allocHeight;
      }
    }
    if ( newBlock )
    {
    newBlock->lightmapIdx = freeBlock->lightmapIdx;
    newBlock->prev = freeBlock;
    newBlock->next = freeBlock->next;
    if ( freeBlock->next )
      freeBlock->next->prev = newBlock;
    freeBlock->next = newBlock;
    MergeFreeBlocks(newBlock);
    }
  }
  MergeFreeBlocks(freeBlock);
}


/*
================
FindFreeBlock

Finds best-fit free block for requested dimensions in lightmap allocator
================
*/
static int FindFreeBlock(int reqWidth, int reqHeight, int *outLightmap, int *outX, int *outY, int *outRotated, LmAllowedNode_t *allowedLmapList)
{
  LmFreeBlock_t *cur, *best;
  LmAllowedNode_t *filter;
  int ew, eh, area;
  int bestWaste, bestMinExcess, bestPartialArea;
  int rotated, pass;
  int tmp;

  bestMinExcess = 0;
  bestWaste = 0;
  bestPartialArea = 0;
  rotated = 0;
  best = NULL;

  for ( pass = 0; pass < 2; pass++ )
  {
    for ( cur = lmFreeBlocks; cur; cur = cur->next )
    {
      if ( allowedLmapList )
      {
        for ( filter = allowedLmapList; filter && cur->lightmapIdx != allowedLmapList->lmapIdx; filter = filter->next )
          ;
        if ( !filter )
          continue;
      }

      /* exact fit */
      if ( cur->width == reqWidth && cur->height == reqHeight )
      {
        *outLightmap = cur->lightmapIdx;
        *outX = cur->x;
        *outY = cur->y;
        *outRotated = pass == 1;
        if ( cur->prev )
          cur->prev->next = cur->next;
        if ( cur->next )
          cur->next->prev = cur->prev;
        if ( lmFreeBlocks == cur )
          lmFreeBlocks = cur->next;
        free(cur);
        return 1;
      }

      if ( cur->width == reqWidth && cur->height > reqHeight )
      {
        if ( !best || bestMinExcess > 0 || bestWaste < cur->height - reqHeight )
        {
          best = cur;
          bestMinExcess = 0;
          bestWaste = cur->height - reqHeight;
          rotated = pass == 1;
        }
      }
      else if ( cur->height == reqHeight && cur->width > reqWidth )
      {
        if ( !best || bestMinExcess > 0 || bestWaste < cur->width - reqWidth )
        {
          best = cur;
          bestMinExcess = 0;
          bestWaste = cur->width - reqWidth;
          rotated = pass == 1;
        }
      }
      else if ( cur->width > reqWidth && cur->height > reqHeight )
      {
        ew = cur->width - reqWidth;
        eh = cur->height - reqHeight;
        area = (cur->height * ew < cur->width * eh) ? cur->height * ew : cur->width * eh;
        if ( !best || (bestMinExcess > 0 && bestPartialArea > area) )
        {
          best = cur;
          bestMinExcess = (ew < eh) ? ew : eh;
          bestWaste = eh - bestMinExcess + ew;
          bestPartialArea = area;
          rotated = pass == 1;
        }
      }
    }

    if ( reqWidth == reqHeight )
      break;

    tmp = reqHeight;
    reqHeight = reqWidth;
    reqWidth = tmp;
  }

  if ( best )
  {
  *outLightmap = best->lightmapIdx;
  *outX = best->x;
  *outY = best->y;
  *outRotated = rotated;

  if ( rotated )
  {
    tmp = reqHeight;
    reqHeight = reqWidth;
    reqWidth = tmp;
  }
  SplitFreeBlock(best, reqWidth, reqHeight);
  return 1;
  }
  return 0;
}


/*
================
AllocNewLightmap

Allocates new 512x512 lightmap and adds to free-block list
================
*/
static void AllocNewLightmap(void)
{
  LmFreeBlock_t *newBlock;

  /* create full-size free block for new lightmap */
  newBlock = AllocFreeBlock();
  newBlock->lightmapIdx = numLightmaps;
  newBlock->width = LIGHTMAP_SIZE;
  newBlock->height = LIGHTMAP_SIZE;
  newBlock->x = 0;
  newBlock->y = 0;

  newBlock->next = lmFreeBlocks;
  newBlock->prev = NULL;
  if ( newBlock->next )
    newBlock->next->prev = newBlock;
  lmFreeBlocks = newBlock;

  numLightmaps++;
  if ( numLightmaps * MAX_LIGHTMAP_BYTES > MAX_MAP_LIGHTBYTES )
    Error("MAX_MAP_LIGHTBYTES (%g MB) exceeded... more than %i lightmaps used\n",
              (double)MAX_MAP_LIGHTMAPS, numLightmaps - 1);
}


/*
================
AllocLMBlock

Allocates a block in a lightmap texture, creating new lightmap if needed
================
*/
int AllocLMBlock(int w, int h, int *outLightmap, int *outX, int *outY, int *outRotated)
{
  if ( !FindFreeBlock(w, h, outLightmap, outX, outY, outRotated, g_lmapList)
    && (!g_lmapList || !FindFreeBlock(w, h, outLightmap, outX, outY, outRotated, NULL)) )
  {
    AllocNewLightmap();
    if ( !FindFreeBlock(w, h, outLightmap, outX, outY, outRotated, NULL) )
      return 0;
  }
  return 1;
}


void AddAllowedLightmap(int lmapIdx)
{
  LmAllowedNode_t *node;

  for ( node = g_lmapList; node; node = node->next )
  {
    if ( node->lmapIdx == lmapIdx )
      return;
  }
  node = malloc(sizeof(*node));
  node->lmapIdx = lmapIdx;
  node->next = g_lmapList;
  g_lmapList = node;
}


int FreeAllowedList(void)
{
  LmAllowedNode_t *next;
  int count;

  count = 0;
  while ( g_lmapList )
  {
    next = g_lmapList->next;
    free(g_lmapList);
    g_lmapList = next;
    ++count;
  }
  return count;
}


int LightmapFloor(float uv)
{
  return (int)floor(uv * 512.0f - 0.5f);
}


int LightmapCeil(float uv)
{
  return (int)ceil(uv * 512.0f + 0.5f);
}


/*
================
LightmapTexelSize

Computes lightmap texel span from min/max UV coordinates
================
*/
int LightmapTexelSize(float minUV, float maxUV)
{
  return LightmapCeil(maxUV) - LightmapFloor(minUV) + 1;
}


/*
================
PrepareGroupLightmapUVs

Computes texel bounds and sets lightmap dimensions for surface group
================
*/
void PrepareGroupLightmapUVs(LightmapGroup_t *group)
{
  mapDrawSurface_t *ds;
  int lightmapWidth, lightmapHeight;
  int i;
  float maxs[2];
  float mins[2];

  ClearBounds2D(mins, maxs);
  for ( ds = group->firstSurf; ds; ds = ds->nextInGroup )
    for ( i = 0; i < ds->vertCount; i++ )
      AddPointToBounds2D(ds->verts[i].lightmap, mins, maxs);

  lightmapWidth = LightmapTexelSize(mins[0], maxs[0]);
  lightmapHeight = LightmapTexelSize(mins[1], maxs[1]);
#line 826
  AssertFatalVar( lightmapWidth > 0, lightmapWidth, "%i" );
  AssertFatalVar( lightmapHeight > 0, lightmapHeight, "%i" );

  mins[0] = (float)LightmapFloor(mins[0]) * (1.0f / LIGHTMAP_SIZE);
  mins[1] = (float)LightmapFloor(mins[1]) * (1.0f / LIGHTMAP_SIZE);

  for ( ds = group->firstSurf; ds; ds = ds->nextInGroup )
  {
#line 834
    AssertFatalVar( ds->lightmapWidth == 0, ds->lightmapWidth, "%i" );
    AssertFatalVar( ds->lightmapHeight == 0, ds->lightmapHeight, "%i" );
    ds->lightmapWidth = lightmapWidth;
    ds->lightmapHeight = lightmapHeight;
    for ( i = 0; i < ds->vertCount; i++ )
    {
      float *st = ds->verts[i].lightmap;
      st[0] -= mins[0];
      st[1] -= mins[1];
    }
  }
}


/*
================
AllocateAndBakeGroupLightmap

Allocates lightmap block and bakes UV coordinates into vertices
================
*/
static void AllocateAndBakeGroupLightmap(LightmapGroup_t *group)
{
  mapDrawSurface_t *ds;
  int allocH, allocW;
  int allocXOut, allocYOut;
  int uAxis, vAxis;
  int rotatedOut, lmapIdxOut;
  float scale[2];
  float blockOriginUV[2];
  float bakedUV[2];
  int w, h;
  int i;

  ds = group->firstSurf;

  w = ds->lightmapWidth;
  if ( w > LIGHTMAP_SIZE )
  {
    scale[0] = (float)LIGHTMAP_SIZE / w;
    allocW = LIGHTMAP_SIZE;
  }
  else
  {
    scale[0] = 1.0f;
    allocW = w;
  }

  h = ds->lightmapHeight;
  if ( h > LIGHTMAP_SIZE )
  {
    scale[1] = (float)LIGHTMAP_SIZE / h;
    allocH = LIGHTMAP_SIZE;
  }
  else
  {
    scale[1] = 1.0f;
    allocH = h;
  }

  c_exactLightmap += allocW * allocH;

  if ( !AllocLMBlock(allocW, allocH, &lmapIdxOut, &allocXOut, &allocYOut, &rotatedOut) )
    Error("Map %s, Entity %i, brush %i: Lightmap allocation failed", ds->mapName, ds->entityNum, ds->brushNum);

  if ( rotatedOut )
  {
    int tmp = allocH;
    uAxis = 1;
    vAxis = 0;
    allocH = allocW;
    allocW = tmp;
  }
  else
  {
    uAxis = 0;
    vAxis = 1;
  }

  blockOriginUV[0] = (float)allocXOut * (1.0f / LIGHTMAP_SIZE);
  blockOriginUV[1] = (float)allocYOut * (1.0f / LIGHTMAP_SIZE);

  for ( ds = group->firstSurf; ds; ds = ds->nextInGroup )
  {
    ds->lightStyle = lmapIdxOut;
    ds->lightmapWidth = allocW;
    ds->lightmapHeight = allocH;
    ds->lightmapAllocX = allocXOut;
    ds->lightmapAllocY = allocYOut;

    for ( i = 0; i < ds->vertCount; i++ )
    {
      MeshVert_t *mv = &ds->verts[i];

      bakedUV[uAxis] = blockOriginUV[uAxis] + scale[0] * mv->lightmap[0];
      bakedUV[vAxis] = blockOriginUV[vAxis] + scale[1] * mv->lightmap[1];
      Vector2Copy(bakedUV, mv->lightmap);

#line 923
      AssertVar( ds->verts[i].lightmap[0] >= 0 && ds->verts[i].lightmap[0] <= 1, ds->verts[i].lightmap[0], "%g" );
      AssertVar( ds->verts[i].lightmap[1] >= 0 && ds->verts[i].lightmap[1] <= 1, ds->verts[i].lightmap[1], "%g" );
    }
  }
}


/*
================
CollectTerrainVertsInBounds

Collects terrain vertices within bounding box
================
*/
static int CollectTerrainVertsInBounds(mapDrawSurface_t *ds, float *mins, float *maxs, MeshVert_t **dvList)
{
  int dvCount = 0;
  int row, col, idx;

  for ( row = 0; row < ds->patchHeight; row += 2 )
  {
    for ( col = 0; col < ds->patchWidth; col += 2 )
    {
      idx = col + row * ds->patchWidth;
      if ( PointInBounds(ds->verts[idx].xyz, mins, maxs) )
        dvList[dvCount++] = &ds->verts[idx];
    }
  }
  return dvCount;
}


/*
================
CollectNormalVertsInBounds

Collects normal vertices within bounding box
================
*/
static int CollectNormalVertsInBounds(int vertCount, MeshVert_t *verts, float *mins, float *maxs, MeshVert_t **dvList)
{
  int dvCount = 0;
  int i;

  for ( i = 0; i < vertCount; i++ )
  {
    if ( PointInBounds(verts[i].xyz, mins, maxs) )
      dvList[dvCount++] = &verts[i];
  }
  return dvCount;
}


static int CollectVertsInBounds(mapDrawSurface_t *ds, float *mins, float *maxs, MeshVert_t **dvList)
{
  if ( ds->patch )
    return CollectTerrainVertsInBounds(ds, mins, maxs, dvList);
  return CollectNormalVertsInBounds(ds->vertCount, (MeshVert_t *)ds->verts, mins, maxs, dvList);
}


/*
================
CheckVertexPairCompatibility

Tests vertex pair compatibility for lightmap merging
================
*/
static int CheckVertexPairCompatibility(MeshVert_t **dvList1, int ptCount0, MeshVert_t **dvList0, int ptCount1, float dotThreshold, unsigned int touchType, float *lmapShift)
{
  int j, i;
  float diff_UV[2];

#line 994
  AssertVar( ptCount0 >= 0, ptCount0, "%i" );
  AssertVar( ptCount1 >= 0, ptCount1, "%i" );
  Assert( dvList0 );
  Assert( dvList1 );
  AssertVar( touchType == TOUCH_NONE || touchType == TOUCH_COMPATIBLY, touchType, "%i" );
  Assert( lmapShift );

  for ( i = 0; i < ptCount0; ++i )
  {
    for ( j = 0; j < ptCount1; ++j )
    {
      /* check if vertices are at the same position */
      if ( Vec3Equal(dvList0[i]->xyz, dvList1[j]->xyz) )
      {
        /* normals must be compatible */
        if ( Vec3Dot(dvList0[i]->normal, dvList1[j]->normal) < dotThreshold )
          return 2;

        /* compute lightmap UV difference */
        Vector2Subtract(dvList0[i]->lightmap, dvList1[j]->lightmap, diff_UV);

        if ( !touchType )
        {
          /* first match: texel-snapped UV shift */
          touchType = 1;
          lmapShift[0] = I_fround(diff_UV[0] * LIGHTMAP_SIZE) * (1.0f / LIGHTMAP_SIZE);
          lmapShift[1] = I_fround(diff_UV[1] * LIGHTMAP_SIZE) * (1.0f / LIGHTMAP_SIZE);
        }

        /* UV shift must match across all vertex pairs */
        if ( !Vec2CompareEpsilon(diff_UV, lmapShift, 0.00001953125f) )
          return 2;
      }
    }
  }
  return touchType;
}


/*
================
TestSurfacesTouch

Tests if two surfaces touch using vertex collection and compatibility check
================
*/
static int TestSurfacesTouch(mapDrawSurface_t *ds0, mapDrawSurface_t *ds1, float dotThreshold, unsigned int touchType, float *lmapShift)
{
  int ptCount0, ptCount1;
  #define MAX_TOUCH_VERTS 65536
  MeshVert_t *dvList[2][MAX_TOUCH_VERTS];
  #define dvList0 dvList[0]
  #define dvList1 dvList[1]

#line 1031
  AssertVar( ds0->vertCount <= ARRAY_COUNT( dvList[0] ), ds0->vertCount, "%i" );
  AssertVar( ds1->vertCount <= ARRAY_COUNT( dvList[1] ), ds1->vertCount, "%i" );

  ptCount0 = CollectVertsInBounds(ds0, ds1->lmapMins, ds1->lmapMaxs, dvList0);
  ptCount1 = CollectVertsInBounds(ds1, ds0->lmapMins, ds0->lmapMaxs, dvList1);

  return CheckVertexPairCompatibility(dvList1, ptCount0, dvList0, ptCount1, dotThreshold, touchType, lmapShift);
}


static float SurfaceSmoothAngle(mapDrawSurface_t *ds)
{
  if ( ds->patch )
    return curveSmoothAngle - 0.001f;
  if ( ds->isTerrain )
    return terrainSmoothAngle - 0.001f;
  return brushSmoothAngle - 0.001f;
}


/*
================
TestTouchingAgainstGroupList

Tests surface touching against all surfaces in a group
================
*/
static int TestTouchingAgainstGroupList(unsigned int touchType, float *lmapShift, mapDrawSurface_t *ds, LightmapGroup_t *group)
{
  mapDrawSurface_t *surf;
  float maxDot, dot1, dot0;
  float dots[2];

  /* get smooth angle threshold for source surface */
  dots[0] = SurfaceSmoothAngle(ds);

  /* test against each surface in the group */
  for ( surf = group->firstSurf; surf; surf = surf->nextInGroup )
  {
    dots[1] = SurfaceSmoothAngle(surf);

    maxDot = (dots[0] > dots[1]) ? dots[0] : dots[1];
    touchType = TestSurfacesTouch(ds, surf, maxDot, touchType, lmapShift);
    if ( touchType == 2 )
      return 2;
  }
  return touchType;
}


/*
================
TestTouchingAcrossGroup

Tests surface touching across all surfaces in a group and its siblings
================
*/
static unsigned int TestTouchingAcrossGroup(float *lmapShift, LightmapGroup_t *group, mapDrawSurface_t *ds)
{
  unsigned int result;

  result = TestTouchingAgainstGroupList(0, lmapShift, ds, group);

  if ( result == 1 )
  {
    LightmapGroup_t *grp = ds->ownerGroup;
    mapDrawSurface_t *i;
    for ( i = grp->firstSurf; i; i = i->nextInGroup )
    {
      if ( i != ds )
      {
        result = TestTouchingAgainstGroupList(result, lmapShift, i, group);
        if ( result != 1 )
          break;
      }
    }
  }
  return result;
}


/*
================
ComputeSurfaceLightmapBounds

Computes bounds of surface vertices with epsilon padding
================
*/
static void ComputeSurfaceLightmapBounds(mapDrawSurface_t *ds)
{
  int i;

  ClearBounds(ds->lmapMins, ds->lmapMaxs);

#line 1103
  Assert( !ds->patch || ds->vertCount == ds->patchWidth * ds->patchHeight );

  /* compute bounds from all vertex positions */
  for ( i = 0; i < ds->vertCount; i++ )
    AddPointToBounds(ds->verts[i].xyz, ds->lmapMins, ds->lmapMaxs);

  /* pad bounds by epsilon */
  ds->lmapMins[0] -= ON_EPSILON;
  ds->lmapMins[1] -= ON_EPSILON;
  ds->lmapMins[2] -= ON_EPSILON;
  ds->lmapMaxs[0] += ON_EPSILON;
  ds->lmapMaxs[1] += ON_EPSILON;
  ds->lmapMaxs[2] += ON_EPSILON;

}


/*
================
AddNewLightmapGroup

Creates a new lightmap group for a surface
================
*/
static LightmapGroup_t *AddNewLightmapGroup(LightmapGroup_t *prevGroup, mapDrawSurface_t *ds)
{
  LightmapGroup_t *grp;

  grp = malloc(sizeof(*grp));
  if ( !grp )
    Error("AddNewLightmapGroup: Out of memory\n");

  ds->ownerGroup = grp;
  grp->firstSurf = ds;
  VectorCopy(ds->lmapMins, grp->lmapMins);
  VectorCopy(ds->lmapMaxs, grp->lmapMaxs);
  grp->prevGroup = NULL;
  grp->nextGroup = prevGroup;
  if ( prevGroup )
    prevGroup->prevGroup = grp;
  return grp;
}


/*
================
AbsorbLightmapGroup

Merges source group into destination group
================
*/
static void AbsorbLightmapGroup(LightmapGroup_t *dst, LightmapGroup_t *group1)
{
  mapDrawSurface_t *surf;

#line 1139
  Assert( group1->prevGroup );

  /* unlink source from group chain */
  group1->prevGroup->nextGroup = group1->nextGroup;
  if ( group1->nextGroup )
    group1->nextGroup->prevGroup = group1->prevGroup;

  /* reassign all source surfaces to destination group */
  for ( surf = group1->firstSurf; surf->nextInGroup; surf = surf->nextInGroup )
    surf->ownerGroup = dst;
  Assert( surf );
  surf->ownerGroup = dst;

  /* splice source surface list onto front of destination */
  surf->nextInGroup = dst->firstSurf;
  dst->firstSurf = group1->firstSurf;
  ExpandBounds(group1->lmapMins, group1->lmapMaxs, dst->lmapMins, dst->lmapMaxs);
  free(group1);
}


/*
================
TryMergeSurfaceGroups

Tries to merge a surface into compatible lightmap groups
================
*/
static LightmapGroup_t *TryMergeSurfaceGroups(mapDrawSurface_t *ds, LightmapGroup_t *groupList)
{
  LightmapGroup_t *grp, *next;
  float lmapShift[2];

#line 1163
  Assert( ds->ownerGroup == NULL );
  Assert( ds->nextInGroup == NULL );

  ComputeSurfaceLightmapBounds(ds);
  groupList = AddNewLightmapGroup(groupList, ds);

  /* try to absorb compatible groups */
  for ( grp = groupList; grp; grp = next )
  {
    next = grp->nextGroup;
    if ( grp == ds->ownerGroup )
      continue;
    if ( !BoundsOverlap(ds->lmapMins, ds->lmapMaxs, grp->lmapMins, grp->lmapMaxs) )
      continue;
    if ( ds->materialName != grp->firstSurf->materialName )
      continue;
    if ( TestTouchingAcrossGroup(lmapShift, grp, ds) == 1 )
      AbsorbLightmapGroup(ds->ownerGroup, grp);
  }
  return groupList;
}


/*
================
BuildLightmapGroups

Builds lightmap groups by merging compatible surfaces
================
*/
static LightmapGroup_t *BuildLightmapGroups(entity_t *entity)
{
  mapDrawSurface_t *ds;
  LightmapGroup_t *groupList;
  int i, r;

  groupList = NULL;

  for ( i = entity->firstDrawSurf; i < numMapDrawSurfs; i++ )
  {
    ds = &mapDrawSurfs[i];

#line 1202
    AssertFatal( ds->ownerGroup == NULL );
    AssertFatal( ds->nextInGroup == NULL );

    if ( ds->vertCount && ds->mtlTex->unused76 )
      groupList = TryMergeSurfaceGroups(ds, groupList);
  }
  return groupList;
}


/*
================
ValidateLightmapGroups

Validates all groups have positive lightmap dimensions
================
*/
static void ValidateLightmapGroups(LightmapGroup_t *groupList)
{
  LightmapGroup_t *group;

  for ( group = groupList; group; group = group->nextGroup )
  {
    PrepareGroupLightmapUVs(group);

#line 1224
    AssertFatalVar( group->firstSurf->lightmapWidth > 0, group->firstSurf->lightmapWidth, "%i" );
    AssertFatalVar( group->firstSurf->lightmapHeight > 0, group->firstSurf->lightmapHeight, "%i" );
  }
}


static int CompareLightmapSurfaces(mapDrawSurface_t *a, mapDrawSurface_t *b)
{
  return b->lightmapWidth * b->lightmapHeight - a->lightmapWidth * a->lightmapHeight;
}


/*
================
MergeSortLightmapSurfaces

Merge-sorts surface list by lightmap area (largest first)
================
*/
static mapDrawSurface_t *MergeSortLightmapSurfaces(mapDrawSurface_t *head, int n)
{
  int leftCount, rightCount, i;
  mapDrawSurface_t *left, *right, *split;
  mapDrawSurface_t **tail;

#line 1244
  Assert( n > 0 );

  if ( n == 1 )
    return head;

  /* find midpoint */
  leftCount = n / 2;
  split = head;
  for ( i = 0; i < leftCount; i++ )
    split = split->nextOnShader;
  rightCount = n - leftCount;

  /* sort each half */
  left = MergeSortLightmapSurfaces(head, leftCount);
  right = MergeSortLightmapSurfaces(split, rightCount);

  /* merge by lightmap area (largest first) */
  tail = &head;
  while ( leftCount || rightCount )
  {
    if ( !leftCount || ( rightCount && CompareLightmapSurfaces(left, right) > 0 ) )
    {
      *tail = right;
      right = right->nextOnShader;
      rightCount--;
    }
    else
    {
      *tail = left;
      left = left->nextOnShader;
      leftCount--;
    }
    tail = &(*tail)->nextOnShader;
  }
  *tail = NULL;
  return head;
}


/*
================
CompareMaterialGroupsByArea

qsort comparator: sorts material groups by max area (descending)
================
*/
int CompareMaterialGroupsByArea(const void *va, const void *vb)
{
  const MatSortEntry_t *a = va;
  const MatSortEntry_t *b = vb;
  int diff;

  diff = b->maxArea - a->maxArea;
  if ( !diff )
    return b->count - a->count;
  return diff;
}


/*
================
AllocateLightmaps

Main entry: sorts surfaces, builds groups, allocates lightmap blocks, bakes UVs
================
*/
void AllocateLightmaps(entity_t *entity)
{
  MatSortEntry_t *mat;
  mapDrawSurface_t *surf;
  shaderInfo_t *si;
  LmAllowedNode_t *allowed, *node;
  LmFreeBlock_t *block;
  LightmapGroup_t *groups;
  int i, j, area, lmapCount, totalLmaps, wastedTexels;
  double efficiency;

  qprintf("--- AllocateLightmaps---\n");
  numSortShaders = 0;

  /* build material groups from entity's draw surfaces */
  for ( i = entity->firstDrawSurf; i < numMapDrawSurfs; i++ )
  {
    surf = &mapDrawSurfs[i];
    surf->lightStyle = LIGHTSTYLE_NONE;
    surf->ownerGroup = 0;
    surf->nextInGroup = 0;

    if ( !surf->vertCount )
      continue;

    /* find matching material group */
    for ( j = 0; j < (int)numSortShaders; j++ )
    {
      if ( surf->mtlTex == surfsOnShader[j].head->mtlTex )
      {
        /* prepend surface to existing material group */
        surf->nextOnShader = surfsOnShader[j].head;
        surfsOnShader[j].head = surf;
        surfsOnShader[j].count++;
        break;
      }
    }

    if ( j == (int)numSortShaders )
    {
      /* create new material group */
      if ( (int)numSortShaders >= MAX_MAP_MATERIALS )
        Error("MAX_MAP_MATERIALS (%i) exceeded", numSortShaders);
      surfsOnShader[j].head = surf;
      surfsOnShader[j].count = 1;
      surfsOnShader[j].reserved = 0;
      numSortShaders++;
    }
  }

  if ( entity == entities )
    printf("%5i unique shaders\n", numSortShaders);

  groups = BuildLightmapGroups(entity);

  if ( !lmFreeBlocks )
    numLightmaps = 0;

  ValidateLightmapGroups(groups);

  /* sort each material's surface list and compute max lightmap area */
  for ( i = 0; i < (int)numSortShaders; i++ )
  {
    surfsOnShader[i].head = MergeSortLightmapSurfaces(surfsOnShader[i].head, surfsOnShader[i].count);
    surfsOnShader[i].maxArea = 0;
    for ( surf = surfsOnShader[i].head; surf; surf = surf->nextOnShader )
    {
      area = surf->lightmapWidth * surf->lightmapHeight;
      if ( surfsOnShader[i].maxArea < area )
        surfsOnShader[i].maxArea = area;
    }
  }

  qsort(surfsOnShader, numSortShaders, sizeof(MatSortEntry_t), CompareMaterialGroupsByArea);

  /* allocate lightmaps for each material group */
  totalLmaps = 0;
  for ( i = 0; i < (int)numSortShaders; i++ )
  {
    si = surfsOnShader[i].head->mtlTex;

#line 1375
    AssertFatal( allowedLmapList == NULL );

    for ( surf = surfsOnShader[i].head; surf; surf = surf->nextOnShader )
    {
      if ( !si->unused76 )
      {
        surf->lightStyle = LIGHTSTYLE_NONE;
      }
      else
      {
        /* surface has lightmap: allocate if not yet done */
        if ( surf->lightStyle == LIGHTSTYLE_NONE )
          AllocateAndBakeGroupLightmap(surf->ownerGroup);

        /* track which lightmap indices are used */
        {
          int lmap = surf->lightStyle;
          for ( node = g_lmapList; node; node = node->next )
          {
            if ( node->lmapIdx == lmap )
              break;
          }
          if ( !node )
          {
            node = malloc(sizeof(*node));
            node->lmapIdx = lmap;
            node->next = g_lmapList;
            g_lmapList = node;
          }
        }
      }
    }

    /* free allowed list and count unique lightmaps */
    lmapCount = 0;
    while ( g_lmapList )
    {
      node = g_lmapList->next;
      free(g_lmapList);
      g_lmapList = node;
      ++lmapCount;
    }
    totalLmaps += lmapCount;
  }

  if ( entity == entities )
    printf("%5i actual shaders\n", totalLmaps);

  /* compute wasted texels in last lightmap */
  wastedTexels = 0;
  for ( block = lmFreeBlocks; block; block = block->next )
  {
    if ( block->lightmapIdx == numLightmaps - 1 )
      wastedTexels += block->width * block->height;
  }

  /* compute and report lightmap efficiency */
  if ( numLightmaps > 1 )
  {
    lightmapEfficiency = (float)(c_exactLightmap + wastedTexels - LIGHTMAP_TEXELS) * (100.0f / LIGHTMAP_TEXELS) / (numLightmaps - 1);
  }
  else if ( numLightmaps == 1 )
  {
    lightmapEfficiency = (float)c_exactLightmap * (100.0f / LIGHTMAP_TEXELS);
  }

  qprintf("%7i exact lightmap texels\n", c_exactLightmap);
  qprintf("%7i block lightmap texels\n", numLightmaps * LIGHTMAP_TEXELS);
  qprintf("%.2f%% lightmap efficiency\n", lightmapEfficiency);
}
