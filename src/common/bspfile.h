#pragma once

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stddef.h>
#include <ctype.h>
#include <io.h>
#include <direct.h>
#include <sys/stat.h>
#include <fcntl.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef float vec_t;
typedef vec_t vec2_t[2];
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];
typedef unsigned char byte;
typedef int qboolean;
typedef unsigned short uint16_t;

#include <limits.h>
#define MAX_MAP_PLANES 524288
#define MAX_KEY 32
#define MAX_OS_PATH 1024
#define MAX_TOKEN_CHARS 1024
#define LARGE_BUF_SIZE 0x400000

#define MAX_MAP_MATERIALS         1024
#define MAX_MAP_LIGHTBYTES        0x7C00000
#define MAX_MAP_LIGHTGRID         0x400000
#define MAX_MAP_LIGHTGRIDCOLORS   0xFFFF
#define MAX_MAP_BRUSHSIDES        655360
#define MAX_MAP_BRUSHES           0x8000
#define MAX_MAP_TRISOUPS          (32 * 1024)
#define MAX_MAP_DRAW_SURFS        0x40000
#define MAX_MAP_DRAW_VERTS        0x80000
#define MAX_MAP_DRAW_INDEXES      3145728
#define MAX_MAP_TRIANGLES         0x80000
#define MAX_MAP_VERTEXES          3145728
#define MAX_MAP_CULLGROUPS        2048
#define MAX_MAP_CULLGROUPINDEXES  4096
#define MAX_MAP_SHADOW_VERTS      0x80000
#define MAX_MAP_SHADOW_INDEXES    3145728
#define MAX_MAP_SHADOW_CLUSTERS   256
#define MAX_MAP_SHADOW_AABBS      0x20000
#define MAX_MAP_SHADOW_SOURCES    256
#define MAX_MAP_PORTAL_VERTS      0x4000
#define MAX_MAP_OCCLUDERS         4096
#define MAX_MAP_OCCLUDER_PLANES   0x8000
#define MAX_MAP_OCCLUDER_EDGES    0x10000
#define MAX_MAP_OCCLUDER_INDEXES  49152
#define MAX_MAP_AABBTREES         0x100000
#define MAX_MAP_CELLS             1024
#define MAX_MAP_PORTALS           2048
#define MAX_MAP_PATCHES           0x40000
#define MAX_MAP_NODES             0x8000
#define MAX_MAP_LEAFS             0x8000
#define MAX_MAP_LEAFBRUSHES       0x40000
#define MAX_MAP_LEAFSURFACES      0x20000
#define MAX_MAP_COLLISION_VERTS   0x40000
#define MAX_MAP_COLLISION_EDGES   0x80000
#define MAX_MAP_COLLISION_TRIS    0x40000
#define MAX_MAP_COLLISION_BORDERS 0x20000
#define MAX_MAP_COLLISION_PARTS   0x20000
#define MAX_MAP_COLLISION_AABBS   0x40000
#define MAX_MAP_MODELS            1023
#define MAX_MAP_VISIBILITY        0x200000
#define MAX_MAP_ENTSTRING         3276800
#define MAX_MAP_PATHS             0x200000
#define MAX_MAP_ENTITIES          0x8000
#define MAX_MAP_LIGHTS            2048
#define LIGHTMAP_BYTES 0x400000
/* Bsp file format */
#define BSP_IDENT      0x50534249
#define BSP_IDENT_SWAP 0x49425350
#define BSP_VERSION    4
#define IWMAP_VERSION  4

#define BSP_LUMP_COUNT 39

typedef enum LumpType_e {
    LUMP_MATERIALS           = 0,
    LUMP_LIGHTBYTES          = 1,
    LUMP_LIGHTGRIDENTRIES    = 2,
    LUMP_LIGHTGRIDCOLORS     = 3,
    LUMP_PLANES              = 4,
    LUMP_BRUSHSIDES          = 5,
    LUMP_BRUSHES             = 6,
    LUMP_TRIANGLES           = 7,
    LUMP_DRAWVERTS           = 8,
    LUMP_DRAWINDICES         = 9,
    LUMP_CULLGROUPS          = 10,
    LUMP_CULLGROUPINDICES    = 11,
    LUMP_OBSOLETE_1          = 12,
    LUMP_OBSOLETE_2          = 13,
    LUMP_OBSOLETE_3          = 14,
    LUMP_OBSOLETE_4          = 15,
    LUMP_OBSOLETE_5          = 16,
    LUMP_PORTALVERTS         = 17,
    LUMP_OCCLUDER            = 18,
    LUMP_OCCLUDERPLANES      = 19,
    LUMP_OCCLUDEREDGES       = 20,
    LUMP_OCCLUDERINDICES     = 21,
    LUMP_AABBTREES           = 22,
    LUMP_CELLS               = 23,
    LUMP_PORTALS             = 24,
    LUMP_NODES               = 25,
    LUMP_LEAFS               = 26,
    LUMP_LEAFBRUSHES         = 27,
    LUMP_LEAFSURFACES        = 28,
    LUMP_COLLISIONVERTS      = 29,
    LUMP_COLLISIONEDGES      = 30,
    LUMP_COLLISIONTRIS       = 31,
    LUMP_COLLISIONBORDERS    = 32,
    LUMP_COLLISIONPARTITIONS = 33,
    LUMP_COLLISIONAABBS      = 34,
    LUMP_MODELS              = 35,
    LUMP_VISIBILITY          = 36,
    LUMP_ENTITIES            = 37,
    LUMP_PATHCONNECTIONS     = 38,
    LUMP_COUNT               = 39
} LumpType_t;

typedef struct lump_s {
    int filelen;
    int fileofs;
} lump_t;

typedef struct dheader_s {
    int    ident;
    int    version;
    lump_t lumps[BSP_LUMP_COUNT];
} dheader_t;

typedef struct dplane_s {
    float normal[3];
    float dist;
} dplane_t;

typedef struct dnode_s {
    int planeNum;
    int children[2];
    int mins[3];
    int maxs[3];
} dnode_t;

typedef struct DiskLeaf {
    int cluster;
    int area;
    int firstCollAabbIndex;
    int collAabbCount;
    int firstLeafBrush;
    int numLeafBrushes;
    int cellNum;
    int firstLightIndex;
    int numLights;
} DiskLeaf;

typedef struct dmodel_s {
    float mins[3];
    float maxs[3];
    int   firstTriangle;
    int   numTriangles;
    int   firstSurface;
    int   numSurfaces;
    int   firstBrush;
    int   numBrushes;
} dmodel_t;

typedef struct dbrushside_s {
    union {
        int   planeNum;
        float bound;
    } u;
    int materialNum;
} dbrushside_t;

typedef struct dbrush_s {
    short numSides;
    short materialNum;
} dbrush_t;

typedef struct BspTriSoup_disk_s {
    int            materialSortKey;
    unsigned short lightmapIndex;
    unsigned char  surfType;
    unsigned char  _pad;
    int            firstVert;
    int            numVerts;
    int            firstIndex;
    int            numIndices;
    int            vertBufIndex;
    int            vertBufFirstVert;
    int            idxBufIndex;
    int            idxBufFirstIdx;
} BspTriSoup_disk_t;

typedef struct DiskTriangleSoup {
    unsigned short materialIndex;
    unsigned short lightmapIndex;
    int            firstVertex;
    unsigned short vertexCount;
    unsigned short indexCount;
    int            firstIndex;
} DiskTriangleSoup;

typedef struct
{
    vec3_t        xyz;
    float         st[2];
    float         lightmap[2];
    vec3_t        normal;
    unsigned char color[4];
} Q3DrawVert_t;

typedef struct BspDrawVert_s {
    float xyz[3];
    float normal[3];
    int   color;
    float texCoord[2];
    float lmapCoord[2];
    float binormal[3];
    float tangent[3];
} BspDrawVert_t;

typedef struct DiskGfxVertex {
    float         xyz[3];
    float         normal[3];
    unsigned char color[4];
    float         texCoord[2];
    float         lmapCoord[2];
    float         tangent[3];
    float         binormal[3];
} DiskGfxVertex;

typedef struct DiskGfxPortal {
    int planeIndex;
    int cellIndex;
    int firstPortalVertex;
    int portalVertexCount;
} DiskGfxPortal;

typedef struct DiskGfxOccluder {
    int            firstPlane;
    unsigned short planeCount;
    unsigned short edgeCount;
    int            firstEdge;
    int            firstPortalVertex;
    unsigned short portalVertexCount;
} DiskGfxOccluder;

typedef struct DiskGfxOccluderEdge {
    char planeIndex[2];
    char vertexIndex[2];
} DiskGfxOccluderEdge;

typedef struct DiskCollVertex {
    int   checkStamp;
    float xyz[3];
} DiskCollVertex;

typedef struct DiskCollEdge {
    int    checkStamp;
    vec3_t origin;
    vec3_t axis[3];
    float  length;
} DiskCollEdge;

typedef struct DiskCollTriangle {
    float plane[4];
    float svec[4];
    float tvec[4];
    int   vertIndices[3];
    int   edgeIndices[3];
} DiskCollTriangle;

typedef struct DiskCollBorder {
    float distEq[3];
    float zBase;
    float zSlope;
    float start;
    float length;
} DiskCollBorder;

typedef struct DiskCollPartition {
    unsigned short checkStamp;
    unsigned char  triCount;
    unsigned char  borderCount;
    int            firstTriIndex;
    int            firstBorderIndex;
} DiskCollPartition;

typedef struct BspCollisionAabb_disk_s {
    float          mins[3];
    float          maxs[3];
    unsigned short firstChild;
    unsigned short childCount;
    int            firstPartition;
} BspCollisionAabb_disk_t;

typedef struct DiskGfxAabbTree {
    int firstSurface;
    int surfaceCount;
    int childCount;
} DiskGfxAabbTree;

typedef struct DiskGfxCullGroup {
    float mins[3];
    float maxs[3];
    int   firstSurface;
    int   surfaceCount;
} DiskGfxCullGroup;

typedef struct DiskGfxCell {
    float mins[3];
    float maxs[3];
    int   aabbTreeIndex;
    int   firstPortal;
    int   portalCount;
    int   firstCullGroup;
    int   cullGroupCount;
    int   firstOccluder;
    int   occluderCount;
} DiskGfxCell;

typedef struct BspVisPortal_s {
    unsigned short index;
    int            offset;
} BspVisPortal_t;

typedef struct BspVisHeader_s {
    int            numClusters;
    short          numPortals;
    unsigned short portalData[];
} BspVisHeader_t;

typedef struct BspVisibility_s {
    int  numClusters;
    int  clusterBytes;
    char data[];
} BspVisibility_t;

typedef struct BspLightGridEntry_s {
    int            colorData;
    unsigned char  pad[2];
    unsigned short dirIndex;
} BspLightGridEntry_t;

typedef struct BspLightGridColor_s {
    unsigned char rgb[3][8];
} BspLightGridColor_t;

typedef struct BspLight_s {
    int   lightType;
    float color[3];
    float dir[3];
    float origin[3];
    int   reserved[8];
} BspLight_t;

typedef struct BspShadowVert_s {
    float xyz[3];
} BspShadowVert_t;

typedef struct BspShadowSource_s {
    int firstAabbIndex;
    int aabbCount;
} BspShadowSource_t;

typedef struct BspShadowCluster_disk_s {
    int firstVert;
    int count;
} BspShadowCluster_disk_t;

typedef struct DiskShadowAabb_s {
    int            firstChildIndex;
    unsigned short childCount;
    char           isLeaf;
    char           materialPartition;
    union {
        struct { int firstShadowIndex; int shadowIndexCount; } shared;
        int        triSoupIndex;
    } u;
    float          mins[3];
    float          maxs[3];
} DiskShadowAabb_t;

typedef struct dmaterial_s {
    char material[64];
    int  surfaceFlags;
    int  contentFlags;
} dmaterial_t;

typedef struct epair_s {
    struct epair_s *next;
    const char     *key;
    const char     *value;
} epair_t;

struct bspbrush_s;
struct Patch_s;
struct TerrainNode_s;
typedef struct entity_s {
    float          origin[3];
    struct bspbrush_s *brushes;
    struct Patch_s *patches;
    struct TerrainNode_s *terrainList;
    int            firstDrawSurf;
    int            firstTriSurf;
    epair_t       *epairs;
} entity_t;

typedef struct DiskCollAabbTree {
    float          origin[3];
    float          halfSize[3];
    unsigned short materialIndex;
    unsigned short childCount;
    union {
        int firstChildIndex;
        int partitionIndex;
    } u;
} DiskCollAabbTree;

extern char lightBytes[MAX_MAP_LIGHTBYTES];
extern int numBSPPaths;
extern char g_emptyString[4];

int MyAssertHandler(const char *expr, const char *file, int line, int a4, int a5);
int LittleLong(int l);
unsigned short LittleShort(unsigned short l);
char *Com_Parse(const char **parsePtr);
char *Com_ParseOnLine(const char **parsePtr);
void Com_BeginParseSession(const char *sessionName);
int Error(const char *fmt, ...);
void _printf(const char *fmt, ...);
char *copystring(const char *str);
int LoadFile(char *filename, void **bufferptr);
int SafeWrite(FILE *Stream, void *Buffer, int ElementCount);

#ifdef __cplusplus
}
#endif
