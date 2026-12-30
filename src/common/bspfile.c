/*
bspfile.c - BSP file format I/O

By Rose.
*/

#include "bspfile.h"

char *copystring(const char *str);
char *Com_Parse(const char **parsePtr);
char *Com_ParseOnLine(const char **parsePtr);
void Swap_InitBigEndian(void);
void Swap_Init(void);

#define Assert(cond, flag) \
    if ( 1 ) { static char s_assertDisable = 0; if (!(cond) && !s_assertDisable) { \
        switch (MyAssertHandler(#cond, __FILE__, __LINE__, 0, 1)) { \
        case 0: DebugBreak(); break; \
        case 2: s_assertDisable = 1; break; \
        } \
    } } else (void)0

#define BSP_EXTENSION_SUFFIX "bsp"
#define PORTAL_EXTENSION_SUFFIX "prt"
#define POLYFILE_EXTENSION_SUFFIX "poly"
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

DiskLeaf  dleafs[MAX_MAP_LEAFS];
dmodel_t      dmodels[MAX_MAP_MODELS];
dnode_t  dnodes[MAX_MAP_NODES];
dplane_t dplanes[MAX_MAP_PLANES];

DiskGfxVertex  diskGfxVertices[MAX_MAP_DRAW_VERTS];
Q3DrawVert_t   drawVerts[MAX_MAP_DRAW_VERTS];
BspDrawVert_t  bspVertices[MAX_MAP_DRAW_VERTS];
DiskTriangleSoup   diskTriangleSoups[MAX_MAP_TRISOUPS];
unsigned short drawIndexes[MAX_MAP_DRAW_INDEXES];

/* brushes */
dbrushside_t dbrushsides[MAX_MAP_BRUSHSIDES];
dbrush_t     dbrushes[MAX_MAP_BRUSHES];
int            dleafbrushes[MAX_MAP_LEAFBRUSHES];
int            dleafsurfaces[MAX_MAP_LEAFSURFACES];

DiskGfxPortal dportals[MAX_MAP_PORTALS];
vec3_t      dportalVerts[MAX_MAP_PORTAL_VERTS];
int         numLights;
char        visBytes[MAX_MAP_VISIBILITY];

DiskGfxAabbTree   daabbtrees[MAX_MAP_AABBTREES];
DiskCollBorder collisionBorders[MAX_MAP_COLLISION_BORDERS];
DiskCollEdge   collisionEdges[MAX_MAP_COLLISION_EDGES];
DiskCollPartition   collisionParts[MAX_MAP_COLLISION_PARTS];
DiskCollTriangle    collisionTris[MAX_MAP_COLLISION_TRIS];
DiskCollVertex   collisionVerts[MAX_MAP_COLLISION_VERTS];
DiskCollAabbTree  collisionAabbs[MAX_MAP_COLLISION_AABBS];

BspLightGridColor_t lightGridColors[MAX_MAP_LIGHTGRIDCOLORS];
BspLightGridEntry_t lightGridPoints[MAX_MAP_LIGHTGRID];
int                 lightGridPointCount;
BspLight_t          dlights[MAX_MAP_LIGHTS];

BspShadowCluster_disk_t  shadowClusters[MAX_MAP_SHADOW_CLUSTERS];
BspShadowSource_t        shadowSources[MAX_MAP_SHADOW_SOURCES];
BspShadowVert_t          shadowVerts[MAX_MAP_SHADOW_VERTS];
DiskShadowAabb_t         shadowAabbTrees[MAX_MAP_SHADOW_AABBS];
short                    shadowIndices[MAX_MAP_SHADOW_INDEXES];

DiskGfxOccluder doccluders[MAX_MAP_OCCLUDERS];
DiskGfxOccluderEdge doccluderEdges[MAX_MAP_OCCLUDER_EDGES];
short         occluderIndexes[MAX_MAP_OCCLUDER_INDEXES];
int           occluderPlanes[MAX_MAP_OCCLUDER_PLANES];

DiskGfxCell      dcells[MAX_MAP_CELLS];
DiskGfxCullGroup cullGroups[MAX_MAP_CULLGROUPS];
int            cullGroupIndexes[MAX_MAP_CULLGROUPINDEXES];

entity_t    entities[MAX_MAP_ENTITIES];
dmaterial_t dshaders[MAX_MAP_MATERIALS];
char        dEntstring[MAX_MAP_ENTSTRING];
char        dpaths[MAX_MAP_PATHS];
char        lightBytes[MAX_MAP_LIGHTBYTES];

int  entdatasize;
char bspFileExtension[10];
char polyFileExtension[10];
char prtFileExtension[10];
int  numAABBTrees;
int  numbrushes;
int  numbrushsides;
int  numCells;
int  collisionAabbCount;
int  collisionBorderCount;
int  collisionPartCount;
int  collisionTriCount;
int  collisionVertCount;
int  numCullGroupIndexes;
int  numCullGroups;
int  numDrawIndexes;
int  collisionEdgeCount;
int  diskVertCount;
int  numDrawVerts;
int  numleafbrushes;
int  numleafs;
int  numleafsurfaces;
int  numLightBytes;
int  lightGridColorCount;
int  numShaders;
int  nummodels;
int  numnodes;
int  numOccluderEdges;
int  numOccluderIndexes;
int  numOccluderPlanes;
int  numOccluders;
int  numBSPPaths = 0;
int  numplanes;
int  numPortals;
int  numPortalVerts;
int  shadowAabbCount;
int  shadowClusterCount;
int  shadowIndexCount;
int  shadowSourceCount;
int  shadowVertCount;
int  numTriangleSurfaces;
int  numVisBytes;
int  num_entities;




static int LongSwap(int l)
{
  byte b1, b2, b3, b4;

  b1 = l & 255;
  b2 = (l >> 8) & 255;
  b3 = (l >> 16) & 255;
  b4 = (l >> 24) & 255;
  return ((int)b1 << 24) + ((int)b2 << 16) + ((int)b3 << 8) + b4;
}

static void SwapLongInPlace(int *value) // original name unknown
{
  *value = LittleLong(*value);
}

static void SwapVec3InPlace(float *vec) // original name unknown
{
  SwapLongInPlace((int *)&vec[0]);
  SwapLongInPlace((int *)&vec[1]);
  SwapLongInPlace((int *)&vec[2]);
}

static void SwapBlock(int *block, int sizeOfBlock)
{
	int		i;

	sizeOfBlock >>= 2;
	for ( i = 0 ; i < sizeOfBlock ; i++ ) {
		block[i] = LittleLong( block[i] );
	}
}

static void SwapShortBlock(unsigned short *data, int len)
{
  int count;
  int i;

#line 285
  Assert(data, s_assertDisable_SwapShortBlock);
  Assert(len >= 0, s_assertDisable_SwapShortBlock_0);

  count = len / sizeof(short);
  for ( i = 0; i < count; i++ )
    data[i] = LittleShort(data[i]);
}

static void SwapDrawSurfLumpData(BspTriSoup_disk_t *data, int len)
{
  int count;
  int i;
  int *in;
  int *out;

#line 299
  Assert(data, s_assertDisable_SwapDrawSurfLumpData);
  Assert(len % sizeof( data[0] ) == 0, s_assertDisable_SwapDrawSurfLumpData_0);
  count = len / sizeof(*data);

  for ( i = 0; i < count; i++ )
  {
    data[i].materialSortKey = LittleLong(data[i].materialSortKey);
    data[i].lightmapIndex = LittleShort(data[i].lightmapIndex);

    if ( data[i].surfType )
    {
      data[i].firstVert = LittleLong(data[i].firstVert);
    }
    else
    {
      data[i].firstVert = LittleLong(data[i].firstVert);
      data[i].numVerts = LittleLong(data[i].numVerts);
    }
    in = &data[i].firstIndex;
    out = &data[i].firstIndex;
    out[0] = LittleLong(in[0]);
    out[1] = LittleLong(in[1]);
    out[2] = LittleLong(in[2]);
    out[3] = LittleLong(in[3]);
    out[4] = LittleLong(in[4]);
    out[5] = LittleLong(in[5]);
  }
}

static void SwapMaterialLumpData(dmaterial_t *data, int len)
{
  int count;
  int i;

#line 331
  Assert(data, s_assertDisable_SwapMaterialLumpData);
  Assert(len % sizeof( dmaterial_t ) == 0, s_assertDisable_SwapMaterialLumpData_0);
  count = len / sizeof(dmaterial_t);

  for ( i = 0; i < count; i++ )
  {
    data[i].surfaceFlags = LittleLong(data[i].surfaceFlags);
    data[i].contentFlags = LittleLong(data[i].contentFlags);
  }
}

static void SwapTriangleLumpData(DiskTriangleSoup *dataIn, int len)
{
  int count;
  int i;

#line 373
  Assert(dataIn, s_assertDisable_SwapTriangleLumpData);
  Assert(len >= 0, s_assertDisable_SwapTriangleLumpData_0);

  count = len / sizeof(*dataIn);

  for ( i = 0; i < count; i++ )
  {
    dataIn[i].materialIndex = LittleShort(dataIn[i].materialIndex);
    dataIn[i].lightmapIndex = LittleShort(dataIn[i].lightmapIndex);
    dataIn[i].firstVertex = LittleLong(dataIn[i].firstVertex);
    dataIn[i].vertexCount = LittleShort(dataIn[i].vertexCount);
    dataIn[i].indexCount = LittleShort(dataIn[i].indexCount);
    dataIn[i].firstIndex = LittleLong(dataIn[i].firstIndex);
  }
}

static void SwapOccluderLumpData(DiskGfxOccluder *data, int len)
{
  int count;
  int i;

#line 398
  Assert(data, s_assertDisable_SwapOccluderLumpData);
  Assert(len >= 0, s_assertDisable_SwapOccluderLumpData_0);

  count = len / sizeof(*data);

  for ( i = 0; i < count; i++ )
  {
    data[i].firstPlane  = LittleLong(data[i].firstPlane);
    data[i].planeCount = LittleShort(data[i].planeCount);
    data[i].edgeCount  = LittleShort(data[i].edgeCount);
    data[i].firstEdge   = LittleLong(data[i].firstEdge);
    data[i].firstPortalVertex   = LittleLong(data[i].firstPortalVertex);
    data[i].portalVertexCount  = LittleShort(data[i].portalVertexCount);
  }
}

static void SwapCollisionPartitionLumpData(DiskCollPartition *data, int len)
{
  int count;
  int i;

#line 423
  Assert(data, s_assertDisable_SwapCollisionPartitionLumpData);
  Assert(len >= 0, s_assertDisable_SwapCollisionPartitionLumpData_0);

  count = len / sizeof(*data);

  for ( i = 0; i < count; i++ )
  {
    data[i].checkStamp = LittleShort(data[i].checkStamp);
    data[i].firstTriIndex = LittleLong(data[i].firstTriIndex);
    data[i].firstBorderIndex = LittleLong(data[i].firstBorderIndex);
  }
}

static void SwapCollisionAabbLumpData(BspCollisionAabb_disk_t *data, int len)
{
  int count;
  int i;
  int *in;
  int *out;

#line 445
  Assert(data, s_assertDisable_SwapCollisionAabbLumpData);
  Assert(len >= 0, s_assertDisable_SwapCollisionAabbLumpData_0);

  count = len / sizeof(*data);

  for ( i = 0; i < count; i++ )
  {
    SwapVec3InPlace(data[i].mins);
    SwapVec3InPlace(data[i].maxs);

    data[i].firstChild = LittleShort(data[i].firstChild);
    data[i].childCount = LittleShort(data[i].childCount);
    data[i].firstPartition = LittleLong(data[i].firstPartition);
  }
}

/* original name unknown */

static void SwapByteLumpData(void *data, int len)
{
#line 468
  Assert(data, 0);
  Assert(len >= 0, 0);
}

static void SwapLightGridEntryLumpData(BspLightGridEntry_t *data, int len)
{
  int count;
  int i;

#line 517
  Assert(data, s_assertDisable_SwapLightGridEntryLumpData);
  Assert(len >= 0, s_assertDisable_SwapLightGridEntryLumpData_0);

  count = len / sizeof(*data);

  for ( i = 0; i < count; i++ )
  {
    data[i].colorData = LittleLong(data[i].colorData);
    data[i].dirIndex = LittleShort(data[i].dirIndex);
  }
}

static short SwapShortCount(short *data, int swapFlag) // original name unknown
{
  short value;

  if ( !swapFlag )
  {
    value = *data;
    *data = LittleShort(*data);
  }
  else
  {
    *data = LittleShort(*data);
    value = *data;
  }
  return value;
}

static void SwapVisData(char *data, int len, int swapFlag)
{
  short clusters;
  short portals;
  int i;
  int j;

#line 560
  Assert(data, s_assertDisable_SwapVisData);
  Assert(len >= 0, s_assertDisable_SwapVisData_0);

  SwapLongInPlace((int *)data);
  data += sizeof(int);
  clusters = SwapShortCount((short *)data, swapFlag);
  data += sizeof(short);
  for ( i = 0; i < clusters; i++ )
  {
    portals = SwapShortCount((short *)data, swapFlag);
    data += sizeof(short);
    for ( j = 0; j < portals; j++ )
    {
      *(short *)data = LittleShort(*(short *)data);
      data += sizeof(short);
      *(int *)data = LittleLong(*(int *)data);
      data += sizeof(int);
    }
  }
}

void SwapLumpData(int lumpIdx, void *data, int maxCount, int count, int elemSize, int swapFlag)
{
  int len;
  int *visHeader;

#line 597
  Assert(count >= 0, s_assertDisable_SwapLumpData);
  Assert(elemSize > 0, s_assertDisable_SwapLumpData_0);

  if ( !count )
    return;
  if ( count > maxCount )
    Error("%i > %i\n", count, maxCount);

  len = count * elemSize;
#line 608
  Assert(data, s_assertDisable_SwapLumpData_1);
  Assert(len >= 0, s_assertDisable_SwapLumpData_2);
  if ( !len )
    return;

  switch ( lumpIdx )
  {
    case LUMP_LIGHTGRIDENTRIES:
      SwapLightGridEntryLumpData(data, len);
      break;
    case LUMP_VISIBILITY:
      visHeader = (int *)data;
      visHeader[0] = LittleLong(visHeader[0]);
      visHeader[1] = LittleLong(visHeader[1]);
      break;
    case LUMP_PLANES:
    case LUMP_BRUSHSIDES:
    case LUMP_DRAWVERTS:
    case LUMP_CULLGROUPS:
    case LUMP_CULLGROUPINDICES:
    case LUMP_OBSOLETE_1:
    case LUMP_OBSOLETE_3:
    case LUMP_OBSOLETE_5:
    case LUMP_PORTALVERTS:
    case LUMP_OCCLUDERPLANES:
    case LUMP_AABBTREES:
    case LUMP_CELLS:
    case LUMP_PORTALS:
    case LUMP_NODES:
    case LUMP_LEAFS:
    case LUMP_LEAFBRUSHES:
    case LUMP_LEAFSURFACES:
    case LUMP_COLLISIONVERTS:
    case LUMP_COLLISIONEDGES:
    case LUMP_COLLISIONTRIS:
    case LUMP_COLLISIONBORDERS:
    case LUMP_MODELS:
      if ( len & 3 )
        Error("SwapLumpData: Not a multiple of 4 bytes");
      else
        SwapBlock((int *)data, len);
      break;
    case LUMP_BRUSHES:
    case LUMP_DRAWINDICES:
    case LUMP_OBSOLETE_2:
    case LUMP_OCCLUDERINDICES:
      if ( len & 1 )
        Error("SwapLumpData: Not a multiple of 2 bytes");
      else
        SwapShortBlock(data, len);
      break;
    case LUMP_OBSOLETE_4:
      SwapDrawSurfLumpData(data, len);
      break;
    case LUMP_MATERIALS:
      SwapMaterialLumpData(data, len);
      break;
    case LUMP_TRIANGLES:
      SwapTriangleLumpData(data, len);
      break;
    case LUMP_OCCLUDER:
      SwapOccluderLumpData(data, len);
      break;
    case LUMP_PATHCONNECTIONS:
      SwapVisData((char *)data, len, swapFlag);
      break;
    case LUMP_COLLISIONPARTITIONS:
      SwapCollisionPartitionLumpData(data, len);
      break;
    case LUMP_COLLISIONAABBS:
      SwapCollisionAabbLumpData(data, len);
      break;
    case LUMP_LIGHTBYTES:
    case LUMP_LIGHTGRIDCOLORS:
    case LUMP_OCCLUDEREDGES:
    case LUMP_ENTITIES:
      break;
    default:
      Error("SwapLumpData: Unknown lump type");
      break;
  }
}

void SwapBSPFile(int swapFlag)
{
  Swap_InitBigEndian();

  SwapLumpData(LUMP_MATERIALS,           dshaders,          MAX_MAP_MATERIALS,         numShaders,        sizeof(dshaders[0]),         swapFlag);
  SwapLumpData(LUMP_LIGHTBYTES,          lightBytes,       MAX_MAP_LIGHTBYTES,        numLightBytes,       sizeof(lightBytes[0]),      swapFlag);
  SwapLumpData(LUMP_LIGHTGRIDENTRIES,    lightGridPoints,      MAX_MAP_LIGHTGRID,         lightGridPointCount,    sizeof(lightGridPoints[0]),     swapFlag);
  SwapLumpData(LUMP_LIGHTGRIDCOLORS,     lightGridColors,    MAX_MAP_LIGHTGRIDCOLORS,   lightGridColorCount,  sizeof(lightGridColors[0]),   swapFlag);
  SwapLumpData(LUMP_PLANES,              dplanes,             MAX_MAP_PLANES,            numplanes,           sizeof(dplanes[0]),            swapFlag);
  SwapLumpData(LUMP_BRUSHSIDES,          dbrushsides,     MAX_MAP_BRUSHSIDES,        numbrushsides,       sizeof(dbrushsides[0]),    swapFlag);
  SwapLumpData(LUMP_BRUSHES,             dbrushes,            MAX_MAP_BRUSHES,           numbrushes,          sizeof(dbrushes[0]),           swapFlag);
  SwapLumpData(LUMP_TRIANGLES,           diskTriangleSoups,          MAX_MAP_TRISOUPS,          numTriangleSurfaces,         sizeof(diskTriangleSoups[0]),         swapFlag);
  SwapLumpData(LUMP_DRAWVERTS,           diskGfxVertices,          MAX_MAP_DRAW_VERTS,        diskVertCount,        sizeof(diskGfxVertices[0]),         swapFlag);
  SwapLumpData(LUMP_DRAWINDICES,         drawIndexes,        MAX_MAP_DRAW_INDEXES,      numDrawIndexes,      sizeof(drawIndexes[0]),       swapFlag);
  SwapLumpData(LUMP_CULLGROUPS,          cullGroups,         MAX_MAP_CULLGROUPS,        numCullGroups,       sizeof(cullGroups[0]),        swapFlag);
  SwapLumpData(LUMP_CULLGROUPINDICES,    cullGroupIndexes,   MAX_MAP_CULLGROUPINDEXES,  numCullGroupIndexes, sizeof(cullGroupIndexes[0]),  swapFlag);
  SwapLumpData(LUMP_OBSOLETE_1,          shadowVerts,        MAX_MAP_SHADOW_VERTS,      shadowVertCount,      sizeof(shadowVerts[0]),       swapFlag);
  SwapLumpData(LUMP_OBSOLETE_2,          shadowIndices,      MAX_MAP_SHADOW_INDEXES,    shadowIndexCount,    sizeof(shadowIndices[0]),     swapFlag);
  SwapLumpData(LUMP_OBSOLETE_3,          shadowClusters,     MAX_MAP_SHADOW_CLUSTERS,   shadowClusterCount,   sizeof(shadowClusters[0]),    swapFlag);
  SwapLumpData(LUMP_OBSOLETE_4,          shadowAabbTrees,         MAX_MAP_SHADOW_AABBS,  shadowAabbCount,  sizeof(shadowAabbTrees[0]),        swapFlag);
  SwapLumpData(LUMP_OBSOLETE_5,          shadowSources,      MAX_MAP_SHADOW_SOURCES,    shadowSourceCount,    sizeof(shadowSources[0]),     swapFlag);
  SwapLumpData(LUMP_PORTALVERTS,         dportalVerts,        MAX_MAP_PORTAL_VERTS,      numPortalVerts,      sizeof(dportalVerts[0]),       swapFlag);
  SwapLumpData(LUMP_OCCLUDER,            doccluders,          MAX_MAP_OCCLUDERS,         numOccluders,        sizeof(doccluders[0]),         swapFlag);
  SwapLumpData(LUMP_OCCLUDERPLANES,      occluderPlanes,     MAX_MAP_OCCLUDER_PLANES,   numOccluderPlanes,   sizeof(occluderPlanes[0]),    swapFlag);
  SwapLumpData(LUMP_OCCLUDEREDGES,       doccluderEdges,      MAX_MAP_OCCLUDER_EDGES,    numOccluderEdges,    sizeof(doccluderEdges[0]),     swapFlag);
  SwapLumpData(LUMP_OCCLUDERINDICES,     occluderIndexes,    MAX_MAP_OCCLUDER_INDEXES,  numOccluderIndexes,  sizeof(occluderIndexes[0]),   swapFlag);
  SwapLumpData(LUMP_AABBTREES,           daabbtrees,          MAX_MAP_AABBTREES,         numAABBTrees,        sizeof(daabbtrees[0]),         swapFlag);
  SwapLumpData(LUMP_CELLS,               dcells,              MAX_MAP_CELLS,             numCells,            sizeof(dcells[0]),             swapFlag);
  SwapLumpData(LUMP_PORTALS,             dportals,            MAX_MAP_PORTALS,           numPortals,          sizeof(dportals[0]),           swapFlag);
  SwapLumpData(LUMP_NODES,               dnodes,              MAX_MAP_NODES,             numnodes,            sizeof(dnodes[0]),             swapFlag);
  SwapLumpData(LUMP_LEAFS,               dleafs,              MAX_MAP_LEAFS,             numleafs,            sizeof(dleafs[0]),             swapFlag);
  SwapLumpData(LUMP_LEAFBRUSHES,         dleafbrushes,        MAX_MAP_LEAFBRUSHES,       numleafbrushes,      sizeof(dleafbrushes[0]),       swapFlag);
  SwapLumpData(LUMP_LEAFSURFACES,        dleafsurfaces,       MAX_MAP_LEAFSURFACES,      numleafsurfaces,     sizeof(dleafsurfaces[0]),      swapFlag);
  SwapLumpData(LUMP_COLLISIONVERTS,      collisionVerts,     MAX_MAP_COLLISION_VERTS,   collisionVertCount,   sizeof(collisionVerts[0]),    swapFlag);
  SwapLumpData(LUMP_COLLISIONEDGES,      collisionEdges,  MAX_MAP_COLLISION_EDGES,   collisionEdgeCount,   sizeof(collisionEdges[0]), swapFlag);
  SwapLumpData(LUMP_COLLISIONTRIS,       collisionTris,   MAX_MAP_COLLISION_TRIS,    collisionTriCount,    sizeof(collisionTris[0]),  swapFlag);
  SwapLumpData(LUMP_COLLISIONBORDERS,    collisionBorders,   MAX_MAP_COLLISION_BORDERS, collisionBorderCount, sizeof(collisionBorders[0]),  swapFlag);
  SwapLumpData(LUMP_COLLISIONPARTITIONS, collisionParts,     MAX_MAP_COLLISION_PARTS,   collisionPartCount,   sizeof(collisionParts[0]),    swapFlag);
  SwapLumpData(LUMP_COLLISIONAABBS,      collisionAabbs,     MAX_MAP_COLLISION_AABBS,   collisionAabbCount,   sizeof(collisionAabbs[0]),    swapFlag);
  SwapLumpData(LUMP_MODELS,              dmodels,             MAX_MAP_MODELS,            nummodels,           sizeof(dmodels[0]),            swapFlag);
  SwapLumpData(LUMP_VISIBILITY,          visBytes,           MAX_MAP_VISIBILITY,        numVisBytes,         sizeof(visBytes[0]),          swapFlag);
  SwapLumpData(LUMP_ENTITIES,            dEntstring,            MAX_MAP_ENTSTRING,         entdatasize,         sizeof(dEntstring[0]),           swapFlag);
  if ( numBSPPaths > 0 )
    SwapLumpData(LUMP_PATHCONNECTIONS,     dpaths,              numBSPPaths,             numBSPPaths,            sizeof(dpaths[0]),             swapFlag);

  Swap_Init();
}

int GetLumpCount(dheader_t *header, int lumpIdx, int elemSize) // original name unknown
{
  int length;
  int offset;

  length = header->lumps[lumpIdx].filelen;
  offset = header->lumps[lumpIdx].fileofs;
  if ( offset )
  {
    if ( length % elemSize )
      Error("LoadBspFile: odd lump size");
    return length / elemSize;
  }
  return 0;
}

void SwapAndLoadLump(dheader_t *header, int lumpIdx, int elemSize, int swapFlag)
{
  byte *fileBase = (byte *)header;
  int lumpSize;
  int count;
  void *data;

  lumpSize = header->lumps[lumpIdx].filelen;
  
  data = fileBase + header->lumps[0].fileofs;

  if ( header->lumps[lumpIdx].fileofs )
  {
    if ( lumpSize % elemSize )
      Error("LoadBspFile: odd lump size");
    count = lumpSize / elemSize;
  }
  else
  {
    count = 0;
  }

  SwapLumpData(lumpIdx, data, count, count, elemSize, swapFlag);
}


void SwapBSPFileHeader(dheader_t *header, int swapFlag) // original name unknown
{
#line 806
  Assert(header, s_assertDisable_SwapBSPFileHeader);

  if ( header->ident != BSP_IDENT && header->ident == LongSwap(BSP_IDENT) )
  {
    Swap_InitBigEndian();
    SwapBlock((int *)header, sizeof(dheader_t));
    Swap_Init();
    Swap_InitBigEndian();

    SwapAndLoadLump(header, 0,  0x48, swapFlag);
    SwapAndLoadLump(header, 1,  0x01, swapFlag);
    SwapAndLoadLump(header, 2,  0x08, swapFlag);
    SwapAndLoadLump(header, 3,  0x18, swapFlag);
    SwapAndLoadLump(header, 4,  0x10, swapFlag);
    SwapAndLoadLump(header, 5,  0x08, swapFlag);
    SwapAndLoadLump(header, 6,  0x04, swapFlag);
    SwapAndLoadLump(header, 7,  0x10, swapFlag);
    SwapAndLoadLump(header, 8,  0x44, swapFlag);
    SwapAndLoadLump(header, 9,  0x02, swapFlag);
    SwapAndLoadLump(header, 10, 0x20, swapFlag);
    SwapAndLoadLump(header, 11, 0x04, swapFlag);
    SwapAndLoadLump(header, 12, 0x0c, swapFlag);
    SwapAndLoadLump(header, 13, 0x02, swapFlag);
    SwapAndLoadLump(header, 14, 0x08, swapFlag);
    SwapAndLoadLump(header, 15, 0x28, swapFlag);
    SwapAndLoadLump(header, 16, 0x08, swapFlag);
    SwapAndLoadLump(header, 17, 0x0c, swapFlag);
    SwapAndLoadLump(header, 18, 0x14, swapFlag);
    SwapAndLoadLump(header, 19, 0x04, swapFlag);
    SwapAndLoadLump(header, 20, 0x04, swapFlag);
    SwapAndLoadLump(header, 21, 0x02, swapFlag);
    SwapAndLoadLump(header, 22, 0x0c, swapFlag);
    SwapAndLoadLump(header, 23, 0x34, swapFlag);
    SwapAndLoadLump(header, 24, 0x10, swapFlag);
    SwapAndLoadLump(header, 25, 0x24, swapFlag);
    SwapAndLoadLump(header, 26, 0x24, swapFlag);
    SwapAndLoadLump(header, 27, 0x04, swapFlag);
    SwapAndLoadLump(header, 28, 0x04, swapFlag);
    SwapAndLoadLump(header, 29, 0x10, swapFlag);
    SwapAndLoadLump(header, 30, 0x38, swapFlag);
    SwapAndLoadLump(header, 31, 0x48, swapFlag);
    SwapAndLoadLump(header, 32, 0x1c, swapFlag);
    SwapAndLoadLump(header, 33, 0x0c, swapFlag);
    SwapAndLoadLump(header, 34, 0x20, swapFlag);
    SwapAndLoadLump(header, 35, 0x30, swapFlag);
    SwapAndLoadLump(header, 36, 0x01, swapFlag);
    SwapAndLoadLump(header, 37, 0x01, swapFlag);
    if ( numBSPPaths > 0 )
      SwapAndLoadLump(header, 38, 0x01, swapFlag);

    Swap_Init();
  }
}

int CopyLump(dheader_t *header, int lumpIdx, void *dest, int elemSize, int maxSize)
{
  byte *fileBase = (byte *)header;
  int length;
  int offset;

  length = header->lumps[lumpIdx].filelen;
  offset = header->lumps[lumpIdx].fileofs;

  if ( length % elemSize )
    Error("LoadBspFile: odd lump size");
  if ( length > maxSize )
    Error("LoadBspFile: buffer for lump %i is too small (%i < %i)", lumpIdx, maxSize, length);

  memcpy(dest, fileBase + offset, length);
  return length / elemSize;
}

void LoadBSPFile(char *filename)
{
  dheader_t *header;
  char needSwap;

  if ( LoadFile(filename, (void **)&header) < 0 )
    Error("Could not load file '%s'\n", filename);

  SwapBlock((int *)header, sizeof(dheader_t));

  needSwap = 0;
  if ( header->ident != BSP_IDENT )
  {
    if ( header->ident == BSP_IDENT_SWAP )
    {
      Swap_InitBigEndian();
      SwapBlock((int *)header, sizeof(dheader_t));
      Swap_Init();
      needSwap = 1;
    }
    else
    {
      Error("%s is not a IBSP file", filename);
    }
  }

  if ( header->version != BSP_VERSION )
    Error("%s is version %i, not %i", filename, header->version, BSP_VERSION);

  numShaders        = CopyLump(header, LUMP_MATERIALS,           dshaders,          sizeof(dshaders[0]),          sizeof(dshaders));
  numLightBytes       = CopyLump(header, LUMP_LIGHTBYTES,          lightBytes,       sizeof(lightBytes[0]),       sizeof(lightBytes));
  lightGridPointCount    = CopyLump(header, LUMP_LIGHTGRIDENTRIES,    lightGridPoints,      sizeof(lightGridPoints[0]),      sizeof(lightGridPoints));
  lightGridColorCount  = CopyLump(header, LUMP_LIGHTGRIDCOLORS,     lightGridColors,    sizeof(lightGridColors[0]),    sizeof(lightGridColors));
  numplanes           = CopyLump(header, LUMP_PLANES,              dplanes,             sizeof(dplanes[0]),             sizeof(dplanes));
  numbrushsides       = CopyLump(header, LUMP_BRUSHSIDES,          dbrushsides,     sizeof(dbrushsides[0]),     sizeof(dbrushsides));
  numbrushes          = CopyLump(header, LUMP_BRUSHES,             dbrushes,            sizeof(dbrushes[0]),            sizeof(dbrushes));
  numTriangleSurfaces         = CopyLump(header, LUMP_TRIANGLES,           diskTriangleSoups,          sizeof(diskTriangleSoups[0]),          sizeof(diskTriangleSoups));
  diskVertCount        = CopyLump(header, LUMP_DRAWVERTS,           diskGfxVertices,          sizeof(diskGfxVertices[0]),          sizeof(diskGfxVertices));
  numDrawIndexes      = CopyLump(header, LUMP_DRAWINDICES,         drawIndexes,        sizeof(drawIndexes[0]),        sizeof(drawIndexes));
  numCullGroups       = CopyLump(header, LUMP_CULLGROUPS,          cullGroups,         sizeof(cullGroups[0]),         sizeof(cullGroups));
  numCullGroupIndexes = CopyLump(header, LUMP_CULLGROUPINDICES,    cullGroupIndexes,   sizeof(cullGroupIndexes[0]),   sizeof(cullGroupIndexes));
  shadowVertCount      = CopyLump(header, LUMP_OBSOLETE_1,          shadowVerts,        sizeof(shadowVerts[0]),        sizeof(shadowVerts));
  shadowIndexCount    = CopyLump(header, LUMP_OBSOLETE_2,          shadowIndices,      sizeof(shadowIndices[0]),      sizeof(shadowIndices));
  shadowClusterCount   = CopyLump(header, LUMP_OBSOLETE_3,          shadowClusters,     sizeof(shadowClusters[0]),     sizeof(shadowClusters));
  shadowAabbCount  = CopyLump(header, LUMP_OBSOLETE_4,          shadowAabbTrees,         sizeof(shadowAabbTrees[0]),         sizeof(shadowAabbTrees));
  shadowSourceCount    = CopyLump(header, LUMP_OBSOLETE_5,          shadowSources,      sizeof(shadowSources[0]),      sizeof(shadowSources));
  numPortalVerts      = CopyLump(header, LUMP_PORTALVERTS,         dportalVerts,        sizeof(dportalVerts[0]),        sizeof(dportalVerts));
  numOccluders        = CopyLump(header, LUMP_OCCLUDER,            doccluders,          sizeof(doccluders[0]),          sizeof(doccluders));
  numOccluderPlanes   = CopyLump(header, LUMP_OCCLUDERPLANES,      occluderPlanes,     sizeof(occluderPlanes[0]),     sizeof(occluderPlanes));
  numOccluderEdges    = CopyLump(header, LUMP_OCCLUDEREDGES,       doccluderEdges,      sizeof(doccluderEdges[0]),      sizeof(doccluderEdges));
  numOccluderIndexes  = CopyLump(header, LUMP_OCCLUDERINDICES,     occluderIndexes,    sizeof(occluderIndexes[0]),    sizeof(occluderIndexes));
  numAABBTrees        = CopyLump(header, LUMP_AABBTREES,           daabbtrees,          sizeof(daabbtrees[0]),          sizeof(daabbtrees));
  numCells            = CopyLump(header, LUMP_CELLS,               dcells,              sizeof(dcells[0]),              sizeof(dcells));
  numPortals          = CopyLump(header, LUMP_PORTALS,             dportals,            sizeof(dportals[0]),            sizeof(dportals));
  numnodes            = CopyLump(header, LUMP_NODES,               dnodes,              sizeof(dnodes[0]),              sizeof(dnodes));
  numleafs            = CopyLump(header, LUMP_LEAFS,               dleafs,              sizeof(dleafs[0]),              sizeof(dleafs));
  numleafbrushes      = CopyLump(header, LUMP_LEAFBRUSHES,         dleafbrushes,        sizeof(dleafbrushes[0]),        sizeof(dleafbrushes));
  numleafsurfaces     = CopyLump(header, LUMP_LEAFSURFACES,        dleafsurfaces,       sizeof(dleafsurfaces[0]),       sizeof(dleafsurfaces));
  collisionVertCount   = CopyLump(header, LUMP_COLLISIONVERTS,      collisionVerts,     sizeof(collisionVerts[0]),     sizeof(collisionVerts));
  collisionEdgeCount   = CopyLump(header, LUMP_COLLISIONEDGES,      collisionEdges,  sizeof(collisionEdges[0]),  sizeof(collisionEdges));
  collisionTriCount    = CopyLump(header, LUMP_COLLISIONTRIS,       collisionTris,   sizeof(collisionTris[0]),   sizeof(collisionTris));
  collisionBorderCount = CopyLump(header, LUMP_COLLISIONBORDERS,    collisionBorders,   sizeof(collisionBorders[0]),   sizeof(collisionBorders));
  collisionPartCount   = CopyLump(header, LUMP_COLLISIONPARTITIONS, collisionParts,     sizeof(collisionParts[0]),     sizeof(collisionParts));
  collisionAabbCount   = CopyLump(header, LUMP_COLLISIONAABBS,      collisionAabbs,     sizeof(collisionAabbs[0]),     sizeof(collisionAabbs));
  nummodels           = CopyLump(header, LUMP_MODELS,              dmodels,             sizeof(dmodels[0]),             sizeof(dmodels));
  numVisBytes         = CopyLump(header, LUMP_VISIBILITY,          visBytes,           sizeof(visBytes[0]),           sizeof(visBytes));
  entdatasize         = CopyLump(header, LUMP_ENTITIES,            dEntstring,            sizeof(dEntstring[0]),            sizeof(dEntstring));
  numBSPPaths            = CopyLump(header, LUMP_PATHCONNECTIONS,     dpaths,              sizeof(dpaths[0]),              sizeof(dpaths));

  free(header);
  if ( needSwap )
    SwapBSPFile(1);
}

void AddLump(FILE *fp, dheader_t *header, int lumpIdx, void *data, int length)
{
  lump_t *lump;

  lump = &header->lumps[lumpIdx];

  if ( !lump->fileofs )
    lump->fileofs = LittleLong(ftell(fp));

  lump->filelen += LittleLong(length);

  SafeWrite(fp, data, (length + 3) & ~3);
}

void WriteBSPFile(const char *filename, int swapFlag)
{
  FILE *fp;
  unsigned int fileAttrs;
  int result;
  dheader_t outheader, *header;
  char text[MAX_OS_PATH];
  int needReswap;

  if ( numnodes != (short)numnodes )
    Error(
      "numnodes is %d, exceeds limit of %d.\n"
      "Blocksize is a possible cause, try increasing it (0 will set it as large as possible).\n"
      "Also, you might try making geometry detail.\n",
      numnodes, SHRT_MAX);

  header = &outheader;
  needReswap = (swapFlag == 0);
  memset(header, 0, sizeof(*header));

  if ( needReswap )
    SwapBSPFile(swapFlag);

  fp = fopen(filename, "wb");
  if ( !fp )
  {
    fileAttrs = GetFileAttributesA(filename);
    if ( fileAttrs == INVALID_FILE_ATTRIBUTES || !(fileAttrs & FILE_ATTRIBUTE_READONLY) )
      Error("could not open '%s' for writing\n", filename);

    sprintf(text, "could not open '%s' for writing; replace read-only file?", filename);
    result = MessageBoxA(0, text, "OUTPUT FILE IS READ ONLY", MB_OKCANCEL | MB_ICONQUESTION);
    if ( result != IDOK )
      return;
    SetFileAttributesA(filename, fileAttrs & ~FILE_ATTRIBUTE_READONLY);
    fp = fopen(filename, "wb");
    if ( !fp )
      Error("could not open '%s' for writing\n", filename);
  }
  {
    header->ident = LittleLong(BSP_IDENT);
    header->version = LittleLong(BSP_VERSION);
    SafeWrite(fp, header, sizeof(*header));
	
    AddLump(fp, header, LUMP_MATERIALS,           dshaders,          sizeof(dshaders[0])         * numShaders);
    AddLump(fp, header, LUMP_LIGHTBYTES,          lightBytes,       sizeof(lightBytes[0])      * numLightBytes);
    AddLump(fp, header, LUMP_LIGHTGRIDENTRIES,    lightGridPoints,      sizeof(lightGridPoints[0])     * lightGridPointCount);
    AddLump(fp, header, LUMP_LIGHTGRIDCOLORS,     lightGridColors,    sizeof(lightGridColors[0])   * lightGridColorCount);
    AddLump(fp, header, LUMP_PLANES,              dplanes,             sizeof(dplanes[0])            * numplanes);
    AddLump(fp, header, LUMP_BRUSHSIDES,          dbrushsides,     sizeof(dbrushsides[0])    * numbrushsides);
    AddLump(fp, header, LUMP_BRUSHES,             dbrushes,            sizeof(dbrushes[0])           * numbrushes);
    AddLump(fp, header, LUMP_TRIANGLES,           diskTriangleSoups,          sizeof(diskTriangleSoups[0])         * numTriangleSurfaces);
    AddLump(fp, header, LUMP_DRAWVERTS,           diskGfxVertices,          sizeof(diskGfxVertices[0])         * diskVertCount);
    AddLump(fp, header, LUMP_DRAWINDICES,         drawIndexes,        sizeof(drawIndexes[0])       * numDrawIndexes);
    AddLump(fp, header, LUMP_CULLGROUPS,          cullGroups,         sizeof(cullGroups[0])        * numCullGroups);
    AddLump(fp, header, LUMP_CULLGROUPINDICES,    cullGroupIndexes,   sizeof(cullGroupIndexes[0])  * numCullGroupIndexes);
    AddLump(fp, header, LUMP_OBSOLETE_1,          shadowVerts,        sizeof(shadowVerts[0])       * shadowVertCount);
    AddLump(fp, header, LUMP_OBSOLETE_2,          shadowIndices,      sizeof(shadowIndices[0])     * shadowIndexCount);
    AddLump(fp, header, LUMP_OBSOLETE_3,          shadowClusters,     sizeof(shadowClusters[0])    * shadowClusterCount);
    AddLump(fp, header, LUMP_OBSOLETE_4,          shadowAabbTrees,         sizeof(shadowAabbTrees[0])        * shadowAabbCount);
    AddLump(fp, header, LUMP_OBSOLETE_5,          shadowSources,      sizeof(shadowSources[0])     * shadowSourceCount);
    AddLump(fp, header, LUMP_PORTALVERTS,         dportalVerts,        sizeof(dportalVerts[0])       * numPortalVerts);
    AddLump(fp, header, LUMP_OCCLUDER,            doccluders,          sizeof(doccluders[0])         * numOccluders);
    AddLump(fp, header, LUMP_OCCLUDERPLANES,      occluderPlanes,     sizeof(occluderPlanes[0])    * numOccluderPlanes);
    AddLump(fp, header, LUMP_OCCLUDEREDGES,       doccluderEdges,      sizeof(doccluderEdges[0])     * numOccluderEdges);
    AddLump(fp, header, LUMP_OCCLUDERINDICES,     occluderIndexes,    sizeof(occluderIndexes[0])   * numOccluderIndexes);
    AddLump(fp, header, LUMP_AABBTREES,           daabbtrees,          sizeof(daabbtrees[0])         * numAABBTrees);
    AddLump(fp, header, LUMP_CELLS,               dcells,              sizeof(dcells[0])             * numCells);
    AddLump(fp, header, LUMP_PORTALS,             dportals,            sizeof(dportals[0])           * numPortals);
    AddLump(fp, header, LUMP_NODES,               dnodes,              sizeof(dnodes[0])             * numnodes);
    AddLump(fp, header, LUMP_LEAFS,               dleafs,              sizeof(dleafs[0])             * numleafs);
    AddLump(fp, header, LUMP_LEAFBRUSHES,         dleafbrushes,        sizeof(dleafbrushes[0])       * numleafbrushes);
    AddLump(fp, header, LUMP_LEAFSURFACES,        dleafsurfaces,       sizeof(dleafsurfaces[0])      * numleafsurfaces);
    AddLump(fp, header, LUMP_COLLISIONVERTS,      collisionVerts,     sizeof(collisionVerts[0])    * collisionVertCount);
    AddLump(fp, header, LUMP_COLLISIONEDGES,      collisionEdges,  sizeof(collisionEdges[0]) * collisionEdgeCount);
    AddLump(fp, header, LUMP_COLLISIONTRIS,       collisionTris,   sizeof(collisionTris[0])  * collisionTriCount);
    AddLump(fp, header, LUMP_COLLISIONBORDERS,    collisionBorders,   sizeof(collisionBorders[0])  * collisionBorderCount);
    AddLump(fp, header, LUMP_COLLISIONPARTITIONS, collisionParts,     sizeof(collisionParts[0])    * collisionPartCount);
    AddLump(fp, header, LUMP_COLLISIONAABBS,      collisionAabbs,     sizeof(collisionAabbs[0])    * collisionAabbCount);
    AddLump(fp, header, LUMP_MODELS,              dmodels,             sizeof(dmodels[0])            * nummodels);
    AddLump(fp, header, LUMP_VISIBILITY,          visBytes,           sizeof(visBytes[0])          * numVisBytes);
    AddLump(fp, header, LUMP_ENTITIES,            dEntstring,            sizeof(dEntstring[0])           * entdatasize);
    if ( numBSPPaths > 0 )
      AddLump(fp, header, LUMP_PATHCONNECTIONS,   dpaths,              sizeof(dpaths[0])             * numBSPPaths);

    if ( needReswap )
    {
      Swap_InitBigEndian();
      SwapBlock((int *)header, sizeof(*header));
      Swap_Init();
    }
    fseek(fp, 0, SEEK_SET);
    SafeWrite(fp, header, sizeof(*header));
    fclose(fp);
  }
}

int PrintBSPLumpSize(const char *name, int count, int size, float pctMultiplier)
{
#ifdef COD2RAD
  return printf("%6i %-17s %8i B %6.0f KB %5.1f%%\n", count, name, size, size / 1024.0, pctMultiplier * size);
#else
  char countBuf[16];

  countBuf[0] = '\0';
  if ( count >= 0 )
    itoa(count, countBuf, 10);
  return printf("%6s %-17s %8i B %6.0f KB %5.1f%%\n", countBuf, name, size, size * (1.0f / 1024.0f), pctMultiplier * size);
#endif
}

void StripTrailing(char *e)
{
	char	*s;

	s = e + strlen(e)-1;
	while (s >= e && *s <= 32)
	{
		*s = 0;
		s--;
	}
}

epair_t *ParseEpair(char *key, char **parsePos)
{
  epair_t *ep;
  char *value;

  ep = (epair_t *)malloc(sizeof(*ep));
  memset(ep, 0, sizeof(*ep));

  if ( strlen(key) >= MAX_KEY - 1 )
    Error("ParseEpair: token too long");
  if ( key[strlen(key) - 2] == '\\' )
    Error("ParseEpair: key '%s' ends with a '\\'\n", key);
  if ( strchr(key, '\n') || strchr(key, '\r') )
    Error("ParseEpair: key '%s' contains a newline character\n", key);
  if ( strchr(key, '"') )
    Error("ParseEpair: key '%s' contains a \" character, will cause parsing errors\n", key);
  ep->key = copystring(key);

  value = Com_ParseOnLine(parsePos);
  if ( strlen(value) >= MAX_TOKEN_CHARS - 1 )
    Error("ParseEpair: token too long");
  if ( value[strlen(value) - 2] == '\\' )
    Error("ParseEpair: value '%s' ends with a '\\'\n", value);
  if ( strchr(value, '\n') || strchr(value, '\r') )
    Error("ParseEpair: value '%s' contains a newline character (use of '\\' at end of value?)\n", value);
  if ( strchr(value, '"') )
    Error("ParseEpair: value '%s' contains a \" character, will cause parsing errors\n", value);
  ep->value = copystring(value);

  StripTrailing((char *)ep->key);
  StripTrailing((char *)ep->value);
  return ep;
}

int ParseEntity(char **parsePos)
{
  char *token;
  epair_t *ep;
  entity_t *ent;

  token = Com_Parse(parsePos);
  if ( !*token )
    return 0;
  if ( strcmp(token, "{") )
    Error("ParseEntity: { not found");
  if ( num_entities == MAX_MAP_ENTITIES )
    Error("num_entities == MAX_MAP_ENTITIES");

  ent = &entities[num_entities];
  num_entities++;

  while ( 1 )
  {
    token = Com_Parse(parsePos);
    if ( !*token )
      Error("ParseEntity: EOF without closing brace");
    if ( !strcmp(token, "}") )
      break;
    ep = ParseEpair(token, parsePos);
    ep->next = ent->epairs;
    ent->epairs = ep;
  }
  return 1;
}

void ParseEntities()
{
  char *parsePos;

  num_entities = 0;
  Com_BeginParseSession("LUMP_ENTITIES");
  parsePos = dEntstring;
  while ( ParseEntity(&parsePos) )
    ;
}

void UnparseEntities()
{
  char *buf;
  char *end;
  entity_t *ent;
  epair_t *ep;
  char line[2048];
  char key[MAX_TOKEN_CHARS];
  char value[MAX_TOKEN_CHARS];
  int i;

  buf = dEntstring;
  end = buf;
  *end = '\0';

  for ( i = 0; i < num_entities; i++ )
  {
    ent = &entities[i];
    if ( !ent->epairs )
      continue;

    strcat(end, "{\n");
    end += 2;

    for ( ep = ent->epairs; ep; ep = ep->next )
    {
      strcpy(key, ep->key);
      StripTrailing(key);
      strcpy(value, ep->value);
      StripTrailing(value);

      sprintf(line, "\"%s\" \"%s\"\n", key, value);
      strcat(end, line);
      end += strlen(line);
    }

    strcat(end, "}\n");
    end += 2;

#line 1389
    Assert(end == buf + strlen( buf ), s_assertDisable_UnparseEntities);

    if ( end > buf + MAX_MAP_ENTSTRING )
      Error("Entity string buffer overflow.  This is caused by too many entities and/or too many key pairs.  Max may need to be increased.");
  }

  entdatasize = end - buf + 1;
}

void UnparseEntitiesWithOrigins(void)
{
  epair_t *ep;
  epair_t *newEp;
  char *s;
  char pair[256];
  char key[MAX_TOKEN_CHARS];
  char value[MAX_TOKEN_CHARS];
  char text[256];
  char origin[32];
  int i;
  int len;
  char c;
  char next;

  for ( i = 0; i < num_entities; i++ )
  {
    if ( !entities[i].epairs )
      continue;

    for ( ep = entities[i].epairs; ep; ep = ep->next )
    {
      if ( !strstr(ep->key, "model") || !strstr(ep->value, "*") )
        continue;

      strcpy(key, ep->key);
      StripTrailing(key);
      strcpy(value, ep->value);
      StripTrailing(value);

      sprintf(pair, "\"%s\" \"%s\"\n\"origin\" ", key, value);
      s = strstr(dEntstring, pair);
      if ( s )
      {
        len = strlen(pair);
        memset(origin, 0, sizeof(origin));
        s += len + 1;
        if ( *s != '"' )
        {
          len = 0;
          c = *s;
          do
          {
            origin[len] = c;
            len++;
            s++;
            next = *s;
            text[len] = next;
            c = next;
          } while ( c != '"' );
        }

        newEp = malloc(sizeof(*newEp));
        newEp->next = entities[i].epairs->next;
        entities[i].epairs->next = newEp;
        newEp->key = copystring("origin");
        newEp->value = copystring(origin);
        break;
      }
    }
  }

  {
  char *buf;
  char *end;
  entity_t *ent;
  epair_t *ep;
  char line[2048];

  buf = dEntstring;
  end = buf;
  *end = '\0';

  for ( i = 0; i < num_entities; i++ )
  {
    ent = &entities[i];
    if ( !ent->epairs )
      continue;

    strcat(end, "{\n");
    end += 2;

    for ( ep = ent->epairs; ep; ep = ep->next )
    {
      strcpy(key, ep->key);
      StripTrailing(key);
      strcpy(value, ep->value);
      StripTrailing(value);

      sprintf(line, "\"%s\" \"%s\"\n", key, value);
      strcat(end, line);
      end += strlen(line);
    }

    strcat(end, "}\n");
    end += 2;

    if ( end > buf + MAX_MAP_ENTSTRING )
      Error("Entity string buffer overflow.  This is caused by too many entities and/or too many key pairs.  Max may need to be increased.");
  }

  entdatasize = end - buf + 1;
}
}

void PrintEntity(entity_t *ent)
{
	epair_t	*ep;
	
	printf ("------- entity %p -------\n", ent);
	for (ep=ent->epairs ; ep ; ep=ep->next) {
		printf( "%s = %s\n", ep->key, ep->value );
	}

}

void SetKeyValue(entity_t *ent, const char *key, const char *value)
{
	epair_t	*ep;
	
	for ( ep=ent->epairs ; ep ; ep=ep->next ) {
		if ( !strcmp (ep->key, key) ) {
			free (ep->value);
			ep->value = copystring(value);
			return;
		}
	}
	ep = malloc (sizeof(*ep));
	ep->next = ent->epairs;
	ent->epairs = ep;
	ep->key = copystring(key);
	ep->value = copystring(value);
}

const char *ValueForKey(entity_t *ent, const char *key)
{
	epair_t	*ep;
	
	for (ep=ent->epairs ; ep ; ep=ep->next) {
		if (!strcmp (ep->key, key) ) {
			return ep->value;
		}
	}
	return "";
}

double FloatForKey(entity_t *ent, const char *key)
{
	const char	*k;
	
	k = ValueForKey( ent, key );
	return atof(k);
}

float *GetVectorForKey(entity_t *entity, const char *key, float *out)
{
  const char *val;
  double z, y, x;
  int n;

  val = ValueForKey(entity, key);
  z = 0.0;
  y = 0.0;
  x = 0.0;

  n = sscanf(val, "%lf %lf %lf", &x, &y, &z);

  if ( n == 1 || n == 2 )
    printf(
      "WARNING: entity %i: key '%s' with value '%s', when it should be a vector; treating as '%g %g %g'\n",
      (int)(entity - entities), key, val, x, y, z);

  out[0] = (float)x;
  out[1] = (float)y;
  out[2] = (float)z;
  return out;
}

void LoadAndWriteBSPFile(char *inputPath, const char *lpFileName, int swapFlag)
{
  LoadBSPFile(inputPath);
  return WriteBSPFile(lpFileName, swapFlag);
}

unsigned char IsBSPBigEndian(const char *filename) // original name unknown
{
  dheader_t header;
  FILE *f;
  unsigned char isBig;

  f = SafeOpenRead(filename);
  SafeRead(f, &header, sizeof(header));
  isBig = 0;
  if ( header.ident != BSP_IDENT && header.ident == LongSwap(BSP_IDENT) )
    isBig = 1;
  fclose(f);
  return isBig;
}

int SetBSPFileExtensions(const char *root)
{
#line 1611
  Assert(strlen( root ) + strlen( BSP_EXTENSION_SUFFIX ) < ARRAY_COUNT( bspFileExtension ), s_assertDisable_SetBSPFileExtensions);
  Assert(strlen( root ) + strlen( PORTAL_EXTENSION_SUFFIX ) < ARRAY_COUNT( prtFileExtension ), s_assertDisable_SetBSPFileExtensions_0);
  Assert(strlen( root ) + strlen( POLYFILE_EXTENSION_SUFFIX ) < ARRAY_COUNT( polyFileExtension ), s_assertDisable_SetBSPFileExtensions_1);
  sprintf(bspFileExtension, ".%s" BSP_EXTENSION_SUFFIX, root);
  sprintf(prtFileExtension, ".%s" PORTAL_EXTENSION_SUFFIX, root);
  return sprintf(polyFileExtension, ".%s" POLYFILE_EXTENSION_SUFFIX, root);
}

char *GetBSPFileExtension()
{
#line 1623
  Assert(bspFileExtension[0], s_assertDisable_GetBSPFileExtension);
  return bspFileExtension;
}

char *GetPRTFileExtension()
{
#line 1630
  Assert(prtFileExtension[0], s_assertDisable_GetPRTFileExtension);
  return prtFileExtension;
}

char *GetPolyFileExtension()
{
#line 1637
  Assert(polyFileExtension[0], s_assertDisable_GetPolyFileExtension);
  return polyFileExtension;
}

int PrintBSPFileSizes(int totalSize)
{
  float pct;

  if ( !num_entities )
    ParseEntities();
  pct = 100.0f / totalSize;

  PrintBSPLumpSize("models",            nummodels,                        sizeof(dmodels[0])            * nummodels, pct);
  PrintBSPLumpSize("materials",         numShaders,                     sizeof(dshaders[0])         * numShaders, pct);
  PrintBSPLumpSize("brushes",           numbrushes,                       sizeof(dbrushes[0])           * numbrushes, pct);
  PrintBSPLumpSize("brushsides",        numbrushsides,                    sizeof(dbrushsides[0])    * numbrushsides, pct);
  PrintBSPLumpSize("planes",            numplanes,                        sizeof(dplanes[0])            * numplanes, pct);
  PrintBSPLumpSize("entdata",           num_entities,                        entdatasize, pct);
  printf("\n");

  PrintBSPLumpSize("nodes",             numnodes,                         sizeof(dnodes[0])             * numnodes, pct);
  PrintBSPLumpSize("leafs",             numleafs,                         sizeof(dleafs[0])             * numleafs, pct);
  PrintBSPLumpSize("leafbrushes",       numleafbrushes,                   sizeof(dleafbrushes[0])       * numleafbrushes, pct);
  PrintBSPLumpSize("leafsurfaces",      numleafsurfaces,                  sizeof(dleafsurfaces[0])      * numleafsurfaces, pct);

  PrintBSPLumpSize("collisionverts",    collisionVertCount,                sizeof(collisionVerts[0])    * collisionVertCount, pct);
  PrintBSPLumpSize("collisionedges",    collisionEdgeCount,                sizeof(collisionEdges[0]) * collisionEdgeCount, pct);
  PrintBSPLumpSize("collisiontris",     collisionTriCount,                 sizeof(collisionTris[0])  * collisionTriCount, pct);
  PrintBSPLumpSize("collisionborders",  collisionBorderCount,              sizeof(collisionBorders[0])  * collisionBorderCount, pct);
  PrintBSPLumpSize("collisionparts",    collisionPartCount,                sizeof(collisionParts[0])    * collisionPartCount, pct);
  PrintBSPLumpSize("collisionaabbs",    collisionAabbCount,                sizeof(collisionAabbs[0])    * collisionAabbCount, pct);

  PrintBSPLumpSize("drawverts",         diskVertCount,                     sizeof(diskGfxVertices[0])         * diskVertCount, pct);
  PrintBSPLumpSize("drawindexes",       numDrawIndexes,                   sizeof(drawIndexes[0])       * numDrawIndexes, pct);
  PrintBSPLumpSize("trianglesoups",     numTriangleSurfaces,                      sizeof(diskTriangleSoups[0])         * numTriangleSurfaces, pct);

  PrintBSPLumpSize("shadowverts",       shadowVertCount,                   sizeof(shadowVerts[0])       * shadowVertCount, pct);
  PrintBSPLumpSize("shadowindices",     shadowIndexCount,                 sizeof(shadowIndices[0])     * shadowIndexCount, pct);
  PrintBSPLumpSize("shadowclusters",    shadowClusterCount,                sizeof(shadowClusters[0])    * shadowClusterCount, pct);
  PrintBSPLumpSize("shadowaabbtrees",   shadowAabbCount,               sizeof(shadowAabbTrees[0])        * shadowAabbCount, pct);
  PrintBSPLumpSize("shadowsources",     shadowSourceCount,                 sizeof(shadowSources[0])     * shadowSourceCount, pct);

  PrintBSPLumpSize("lightmaps",         numLightBytes / LIGHTMAP_BYTES,   numLightBytes, pct);
  PrintBSPLumpSize("light grid hash",   lightGridPointCount,                 sizeof(lightGridPoints[0])     * lightGridPointCount, pct);
  PrintBSPLumpSize("light grid values", lightGridColorCount,               sizeof(lightGridColors[0])   * lightGridColorCount, pct);
  PrintBSPLumpSize("lights",            numLights,                        sizeof(dlights[0])            * numLights, pct);
  PrintBSPLumpSize("visibility",        -1,                                  numVisBytes, pct);

  PrintBSPLumpSize("portalverts",       numPortalVerts,                   sizeof(dportalVerts[0])       * numPortalVerts, pct);
  PrintBSPLumpSize("occluders",         numOccluders,                     sizeof(doccluders[0])         * numOccluders, pct);
  PrintBSPLumpSize("occluderplanes",    numOccluderPlanes,                sizeof(occluderPlanes[0])    * numOccluderPlanes, pct);
  PrintBSPLumpSize("occluderedges",     numOccluderEdges,                 sizeof(doccluderEdges[0])     * numOccluderEdges, pct);
  PrintBSPLumpSize("occluderindexes",   numOccluderIndexes,               sizeof(occluderIndexes[0])   * numOccluderIndexes, pct);
  PrintBSPLumpSize("aabbtrees",         numAABBTrees,                     sizeof(daabbtrees[0])         * numAABBTrees, pct);
  PrintBSPLumpSize("cells",             numCells,                         sizeof(dcells[0])             * numCells, pct);
  PrintBSPLumpSize("portals",           numPortals,                       sizeof(dportals[0])           * numPortals, pct);
  PrintBSPLumpSize("cullgroups",        numCullGroups,                    sizeof(cullGroups[0])        * numCullGroups, pct);
  PrintBSPLumpSize("cullgroupindexes",  numCullGroupIndexes,              sizeof(cullGroupIndexes[0])  * numCullGroupIndexes, pct);
  printf("\n");
  return PrintBSPLumpSize("paths",      numBSPPaths != 0,                    numBSPPaths, pct);
}

#ifdef COD2RAD
// original names unknown
int UNNAMED_bss_424;
int UNNAMED_bss_308; // original name unknown
int UNNAMED_bss_137; // original name unknown
int UNNAMED_bss_007; // original name unknown
int UNNAMED_bss_177; // original name unknown
int UNNAMED_bss_453; // original name unknown
int UNNAMED_bss_111; // original name unknown
int UNNAMED_bss_142; // original name unknown
int UNNAMED_bss_595; // original name unknown
int UNNAMED_bss_175; // original name unknown
int UNNAMED_bss_776; // original name unknown
int UNNAMED_bss_033; // original name unknown
int UNNAMED_bss_483; // original name unknown
#endif
