#pragma once
// bspfile.c declarations: the BSP lump types and limits cod2rad's retail bspfile shows.
// Types are the cod2map ones (same source file, two months newer).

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
#define MAX_MAP_TRISOUPS          0x8000
#define MAX_MAP_DRAW_SURFS        0x2E5714
#define MAX_MAP_DRAW_VERTS        0x80000
#define MAX_MAP_DRAW_INDEXES      3145728
#define MAX_MAP_TRIANGLES         0x80000
#define MAX_MAP_VERTEXES          3145728
#define MAX_MAP_CULLGROUPS        2048
#define MAX_MAP_CULLGROUPINDEXES  4096
#define MAX_MAP_SHADOW_VERTS      0x80000
#define MAX_MAP_SHADOW_INDEXES    3145728
#define MAX_MAP_SHADOW_CLUSTERS   256
#define MAX_MAP_SHADOW_AABBTREES  0x20000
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
#define MAX_MAP_LIGHTS 0x80000
#define MAX_MAP_LIGHTS 0x80000
#define LIGHTMAP_BYTES 0x400000
/* Bsp file format */
#define BSP_IDENT      0x50534249  /* 'IBSP' little-endian */
#define BSP_IDENT_SWAP 0x49425350  /* 'IBSP' big-endian */
#define BSP_VERSION    4           /* CoD2 BSP version */
#define IWMAP_VERSION  4           /* CoD2 .map version */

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

/* BspLumpEntry_t */
typedef struct BspLumpEntry_s {
    int size;   /* [0] lump data size in bytes */
    int offset; /* [4] offset from file start */
} BspLumpEntry_t;

/* BspFileHeader_t */
typedef struct BspFileHeader_s {
    int magic;                            /* [0] 'IBSP' */
    int version;                          /* [4] BSP version */
    BspLumpEntry_t lumps[BSP_LUMP_COUNT]; /* [8] lump directory */
} BspFileHeader_t;

/* BspPlane_disk_t */
typedef struct BspPlane_disk_s {
    float normal[3]; /* [0]  plane normal vector (LittleLong) */
    float dist;      /* [12] distance from origin (LittleLong) */
} BspPlane_disk_t;

/* BspNode_disk_t */
typedef struct BspNode_disk_s {
    int planeNum;    /* [0]  splitting plane index */
    int children[2]; /* [4]  child indices (neg = -(leaf+1)) */
    int mins[3];     /* [12] bounding box mins (float bits as int) */
    int maxs[3];     /* [24] bounding box maxs (float bits as int) */
} BspNode_disk_t;

/* BspLeaf_disk_t */
typedef struct BspLeaf_disk_s {
    int cluster;            /* [0]  PVS cluster index */
    int area;               /* [4]  area index */
    int firstCollisionAABB; /* [8]  first collision AABB index */
    int numCollisionAABBs;  /* [12] collision AABB count */
    int firstLeafBrush;     /* [16] first brush in this leaf */
    int numLeafBrushes;     /* [20] brush count */
    int cellnum;            /* [24] cell number */
    int reserved28;         /* [28] unused */
    int reserved32;         /* [32] unused */
} BspLeaf_disk_t;

/* BspModel_t */
typedef struct BspModel_s {
    float mins[3];      /* [0]  bounding box minimum */
    float maxs[3];      /* [12] bounding box maximum */
    int   firstTriSoup; /* [24] first triSoup index */
    int   numTriSoups;  /* [28] number of triSoups */
    int   firstAABB;    /* [32] first collision AABB index */
    int   numAABBs;     /* [36] number of collision AABBs */
    int   firstBrush;   /* [40] first brush index */
    int   numBrushes;   /* [44] number of brushes */
} BspModel_t;

/* BspBrushSide_t */
typedef struct BspBrushSide_s {
    union { int planeNum; float dist; }; /* [0] plane index or distance */
    int shaderNum;                       /* [4] shader/material index */
} BspBrushSide_t;

/* CoD2 BSP brush entry: 4 bytes (q3map2 uses 12: firstSide + numSides + shaderNum) */
typedef struct BspBrush_s { short numSides; short shaderNum; } BspBrush_t;

/* BspTriSoup_disk_t */
typedef struct BspTriSoup_disk_s {
    int            materialSortKey;  /* [0]  material sort key */
    unsigned short lightmapIndex;    /* [4]  lightmap index */
    unsigned char  surfType;         /* [6]  surface type flag */
    unsigned char  _pad;             /* [7]  padding */
    int            firstVert;        /* [8]  first vertex */
    int            numVerts;         /* [12] vertex count (only swapped for patches) */
    int            firstIndex;       /* [16] first draw index */
    int            numIndices;       /* [20] draw index count */
    int            vertBufIndex;     /* [24] vertex buffer index */
    int            vertBufFirstVert; /* [28] first vertex in buffer */
    int            idxBufIndex;      /* [32] index buffer index */
    int            idxBufFirstIdx;   /* [36] first index in buffer */
} BspTriSoup_disk_t;

/* BspTriSoup_t */
typedef struct BspTriSoup_s {
    unsigned short materialIndex; /* [0]  material/shader index */
    unsigned short lightmapIndex; /* [2]  lightmap index */
    int            firstVertex;   /* [4]  first vertex in drawVerts */
    unsigned short vertexCount;   /* [8]  number of vertices */
    unsigned short indexCount;    /* [10] number of draw indices */
    int            firstIndex;    /* [12] first index in drawIndexes */
} BspTriSoup_t;

/* BspDrawVert_t */
typedef struct BspDrawVert_s {
    float pos[3];      /* [0]  vertex position */
    float normal[3];   /* [12] smooth normal (from DrawVert_t.smoothNormal) */
    int   color;       /* [24] packed RGBA color */
    float uv[2];       /* [28] texture coordinates */
    float lmUv[2];     /* [36] lightmap texture coordinates */
    float tangent[3];  /* [44] tangent vector */
    float binormal[3]; /* [56] binormal vector */
} BspDrawVert_t;

/* BspPortal_t */
typedef struct BspPortal_s {
    int planeIdx;  /* [0]  plane index (into BSP planes) */
    int cellIdx;   /* [4]  cell reference (node occupantCount) */
    int firstVert; /* [8]  first vertex in dportalVerts */
    int numVerts;  /* [12] number of vertices */
} BspPortal_t;

/* BspOccluder_t */
typedef struct BspOccluder_s {
    int            startPlanes;  /* [0]  first occluder plane index (LittleLong) */
    unsigned short numNewPlanes; /* [4]  plane count for this occluder (LittleShort) */
    unsigned short numNewEdges;  /* [6]  edge count for this occluder (LittleShort) */
    int            startEdges;   /* [8]  first edge index (LittleLong) */
    int            startVerts;   /* [12] first vertex index (LittleLong) */
    unsigned short numNewVerts;  /* [16] vertex count for this occluder (LittleShort) */
    unsigned short _pad18;       /* [18] padding */
} BspOccluder_t;

/* BspOccluderEdge_t */
typedef struct BspOccluderEdge_s {
    char planeRef0;  /* [0] local plane index, side 0 */
    char planeRef1;  /* [1] local plane index, side 1 */
    char facePlane0; /* [2] face plane index, side 0 */
    char facePlane1; /* [3] face plane index, side 1 */
} BspOccluderEdge_t;

/* BspCollisionVert_t */
typedef struct BspCollisionVert_s {
    int   reserved; /* [0] always 0 */
    float xyz[3];   /* [4] vertex position (X, Y, Z) */
} BspCollisionVert_t;

/* BspCollisionEdge_t */
typedef struct BspCollisionEdge_s {
    int    reserved;      /* [0]  always 0 */
    vec3_t vertData;      /* [4]  vertex position */
    float  perpVec[3][3]; /* [16] perpendicular vectors (3x3 axis matrix) */
    float  edgeLen;       /* [52] edge length */
} BspCollisionEdge_t;

/* BspCollisionTri_t */
typedef struct BspCollisionTri_s {
    float plane[4];       /* [0]  triangle plane (normal[3] + dist) */
    float baryCoords0[4]; /* [16] barycentric coords set 0 */
    float baryCoords1[4]; /* [32] barycentric coords set 1 */
    int   vertIdx[3];     /* [48] vertex indices */
    int   edgeIdx[3];     /* [60] edge indices */
} BspCollisionTri_t;

/* BspCollisionBorder_t */
typedef struct BspCollisionBorder_s {
    float edgeNormal[2]; /* [0]  edge normal (2D: X,Y) */
    float planeDist;     /* [8]  plane distance */
    float vertZ;         /* [12] vertex Z coordinate */
    float perpDist;      /* [16] perpendicular distance */
    float crossProduct;  /* [20] cross product term */
    float edgeLen;       /* [24] scaled edge length */
} BspCollisionBorder_t;

/* BspCollisionPart_t */
typedef struct BspCollisionPart_s {
    unsigned short reserved0;   /* [0] always 0 */
    unsigned char  triCount;    /* [2] collision triangle count */
    unsigned char  borderCount; /* [3] border count */
    int            firstTri;    /* [4] first collision tri index */
    int            firstBorder; /* [8] first collision border index */
} BspCollisionPart_t;

/* BspCollisionAabb_disk_t */
typedef struct BspCollisionAabb_disk_s {
    float          mins[3];        /* [0]  bounding box mins */
    float          maxs[3];        /* [12] bounding box maxs */
    unsigned short firstChild;     /* [24] first child index */
    unsigned short childCount;     /* [26] child count */
    int            firstPartition; /* [28] first collision partition index */
} BspCollisionAabb_disk_t;

/* BspAabbTreeEntry_t */
typedef struct BspAabbTreeEntry_s {
    int firstTriSoup; /* [0] first triSoup index or child offset */
    int triSoupCount; /* [4] triSoup count or child count */
    int childIndex;   /* [8] child/leaf index data */
} BspAabbTreeEntry_t;

/* BspCullGroup_t */
typedef struct BspCullGroup_s {
    float mins[3];      /* [0]  bounding box mins */
    float maxs[3];      /* [12] bounding box maxs */
    int   firstTriSoup; /* [24] first triSoup index */
    int   triSoupCount; /* [28] number of triSoups */
} BspCullGroup_t;

/* BspCell_t */
typedef struct BspCell_s {
    float mins[3];        /* [0]  bounding box mins */
    float maxs[3];        /* [12] bounding box maxs */
    int   aabbTreeIndex;  /* [24] AABB tree index */
    int   firstPortal;    /* [28] first portal index */
    int   portalCount;    /* [32] number of portals */
    int   firstCullGroup; /* [36] first cull group index */
    int   cullGroupCount; /* [40] cull group count */
    int   firstOccluder;  /* [44] first occluder index */
    int   occluderCount;  /* [48] occluder count */
} BspCell_t;

typedef struct BspVisPortal_s {
    unsigned short index;  /* [0] portal index */
    int            offset; /* [2] portal offset */
} BspVisPortal_t;

/* BspVisHeader_t */
typedef struct BspVisHeader_s {
    int            numClusters;  /* [0] total cluster count */
    short          numPortals;   /* [4] portal count */
    unsigned short portalData[]; /* [6] variable-length portal stream */
} BspVisHeader_t;

/* BspVisibility_t */
typedef struct BspVisibility_s {
    int  numClusters;  /* [0] number of visibility clusters */
    int  clusterBytes; /* [4] bytes per cluster row */
    char data[];       /* [8] visibility bitfield matrix */
} BspVisibility_t;

/* BspLightGridEntry_t */
typedef struct BspLightGridEntry_s {
    int            colorData; /* [0] packed color/light data */
    unsigned char  pad[2];    /* [4] byte data (no swap needed) */
    unsigned short dirIndex;  /* [6] direction index */
} BspLightGridEntry_t;

/* BspLightGridColor_t */
typedef struct BspLightGridColor_s {
    unsigned char rgb[3][8]; /* 8 basis samples per channel; bytes, never swapped */
} BspLightGridColor_t;

/* BspLight_t */
typedef struct BspLight_s {
    int   lightType;   /* [0]  1 = sun/point, 0 = directional */
    float color[3];    /* [4]  light color RGB (from "suncolor" key) */
    float dir[3];      /* [16] direction vector (directional lights) */
    float origin[3];   /* [28] origin / forward vector (sun lights via AngleVectors) */
    int   reserved[8]; /* [40] unused (zeroed by cod2map) */
} BspLight_t;

/* BspShadowVert_t */
typedef struct BspShadowVert_s {
    float xyz[3]; /* [0] vertex position (X, Y, Z) */
} BspShadowVert_t;

/* BspShadowSource_t */
typedef struct BspShadowSource_s {
    int firstAabbIndex; /* [0] base AABB tree node index */
    int aabbCount;      /* [4] number of AABB tree nodes */
} BspShadowSource_t;

/* BspShadowCluster_disk_t */
typedef struct BspShadowCluster_disk_s {
    int firstVert; /* [0] first shadow vertex (LittleLong) */
    int count;     /* [4] vertex count (LittleLong) */
} BspShadowCluster_disk_t;

/* DiskShadowAabb_t */
typedef struct DiskShadowAabb_s {
    int            firstChildIndex;   /* [0]  index of first child in disk array */
    unsigned short childCount;        /* [4]  number of child nodes */
    char           isLeaf;            /* [6]  1=leaf, 0=branch */
    char           materialPartition; /* [7]  material/partition byte */
    int            triSoupIndex;      /* [8]  tri soup base (leaf) / indexStart (emit) */
    int            indexCount;        /* [12] index count (filled by EmitSharedShadowIndices) */
    float          mins[3];           /* [16] bounding box mins */
    float          maxs[3];           /* [28] bounding box maxs */
} DiskShadowAabb_t;

/* Dmaterial_t */
typedef struct Dmaterial_s {
    char material[64]; /* [0]  material name string */
    int  surfaceFlags; /* [64] surface flags */
    int  contentFlags; /* [68] content flags */
} Dmaterial_t;
typedef Dmaterial_t dmaterial_t;

typedef struct Epair_s {
    struct Epair_s *next;
    const char     *key;
    const char     *value;
} Epair_t;

struct Brush_s;
struct Patch_s;
struct TerrainNode_s;
typedef struct Entity_s {
    float          origin[3];
    struct Brush_s *brushes;
    struct Patch_s *patches;
    struct TerrainNode_s *terrainList;
    int            firstDrawSurf;
    int            firstTriSoup;
    Epair_t       *epairs;
} Entity_t;

/* CollisionAabbTree_t */
typedef struct CollisionAabbTree_s {
    float    origin[3];       /* [0]  center of AABB */     
    float    halfSize[3];     /* [12] half-extents */     
    uint16_t materialIndex;   /* [24] material index */  
    uint16_t childCount;      /* [26] number of children */  
    union {
        int  firstChildIndex; /* [28] index of first child */   
        int  partitionIndex;  /* [28] index into partitions */   
    } u;
} CollisionAabbTree_t;

extern char lightBytes[MAX_MAP_LIGHTBYTES];
extern int numBSPPaths;
extern char g_emptyString[4];

int MyAssertHandler(const char *expr, const char *file, int line, int a4, int a5);
int LittleLong(int l);
unsigned short LittleShort(unsigned short l);
char *COM_Parse(char **parsePtr);
char *COM_ParseExt(char **parsePtr);
void Com_BeginParseSession(const char *sessionName);
int Com_Error(const char *fmt, ...);
void Com_Printf(const char *fmt, ...);
char *CopyString(const char *str);
int LoadFile(char *filename, void **bufferptr);
int SafeWrite(FILE *Stream, void *Buffer, int ElementCount);

#ifdef __cplusplus
}
#endif
