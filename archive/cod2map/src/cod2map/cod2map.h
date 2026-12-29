/* -------------------------------------------------------------------------------

Cod2map.h - Master header for CoD2 map compiler

Created by Rose.

------------------------------------------------------------------------------- */


/* Marker */
#ifndef COD2MAP_H
#define COD2MAP_H


/* -------------------------------------------------------------------------------

Dependencies

------------------------------------------------------------------------------- */

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../src/universal/com_bool.h"
#ifdef __cplusplus
/* unused here, original name unknown */
inline int I_abs(const int x)
{
	int result;

	result = x;
	if ( x < 0 )
	{
		result = -x;
	}

	return result;
}
#endif
/* the real inline pool, first: its place in the header decides the function order of every file */
#include "../src/universal/com_math.h"
#ifdef __cplusplus
/* the inlines of q_shared.h and com_files.h; those headers clash with the extern "C" prototypes below */
inline bool Com_BitCheck( const int array[], int bitNum )
{
	return (array[bitNum >> 5] >> (bitNum & 31)) & 1;
}

inline void Com_BitSet( int array[], int bitNum )
{
	array[bitNum >> 5] |= 1 << (bitNum & 31);
}

inline void Com_BitClear( int array[], int bitNum )
{
	array[bitNum >> 5] &= ~(1 << (bitNum & 31));
}

TU_STATIC void Vec3LerpFrom(const vec3_t from, const vec3_t to, float frac, vec3_t out)
{
	out[0] = from[0] + (to[0] - from[0]) * frac;
	out[1] = from[1] + (to[1] - from[1]) * frac;
	out[2] = from[2] + (to[2] - from[2]) * frac;
}


static inline int I_strnicmpInline( const char *a, const char *b, int count )
{
	char ca;
	char cb;

	while ( count && *a )
	{
		ca = tolower( *a );
		cb = tolower( *b );
		count--;
		a++;
		b++;
		if ( ca < cb )
			return -1;
		if ( ca > cb )
			return 1;
	}

	return count && *a != *b ? -1 : 0;
}

inline int I_strlen( const char *string ) { return (int)strlen( string ); }

TU_STATIC FILE *FileWrapper_Open(const char *ospath, const char *mode)
{
	FILE* file;

	file = fopen(ospath, mode);

	if (file != (FILE*)-1)
	{
		return file;
	}

	return 0;
}

/*
==============
FileWrapper_Seek
==============
*/
TU_STATIC int FileWrapper_Seek(FILE *h, int offset, int origin)
{
	switch (origin)
	{
	case SEEK_SET:
		return fseek(h, offset, SEEK_SET);
	case SEEK_CUR:
		return fseek(h, offset, SEEK_CUR);
	case SEEK_END:
		return fseek(h, offset, SEEK_END);
	}

	return 0;
}

/*
==============
FileWrapper_GetFileSize
==============
*/
TU_STATIC int FileWrapper_GetFileSize(FILE *h)
{
	int startPos;
	int fileSize;

	startPos = ftell(h);
	fseek(h, 0, SEEK_END);

	fileSize = ftell(h);
	fseek(h, startPos, SEEK_SET);

	return fileSize;
}
#endif
#ifndef __cplusplus
__declspec(dllimport) void __stdcall DebugBreak(void); /* C++ gets it from assertive.h */
#endif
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
typedef signed char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef __int64 int64_t;
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned __int64 uint64_t;
typedef int intptr_t;
typedef unsigned int uintptr_t;
#include <float.h>
#include <limits.h>
#include <time.h>

#if defined(_MSC_VER) && _MSC_VER < 1400
/* MSVC 7.1 CRT has no printf option bits; it already prints the old way */
#endif

#include "zlib.h"
#include "unzip.h"


#ifdef __cplusplus
extern "C" {
#endif

/* CRT internals the C build used undeclared */


/* -------------------------------------------------------------------------------

Platform compatibility

------------------------------------------------------------------------------- */

typedef char static_assert_int_is_4_bytes[sizeof(int) == 4 ? 1 : -1];
typedef char static_assert_float_is_4_bytes[sizeof(float) == 4 ? 1 : -1];


/* -------------------------------------------------------------------------------

Constants

------------------------------------------------------------------------------- */

/* Base types */
typedef float vec_t;
typedef vec_t vec2_t[2];
typedef vec_t vec3_t[3];
typedef vec_t vec4_t[4];

typedef unsigned char byte;
typedef int fileHandle_t;
typedef int clipHandle_t;
typedef vec_t vec5_t[5];
typedef int qboolean;
#define qtrue  1
#define qfalse 0

/* states of TriSurf_t.transient */
enum { TRIS_TRANSIENT_NONE, TRIS_TRANSIENT_WORIG, TRIS_TRANSIENT_MERGE_CHECK_COUNT };
/* how two surfaces of a lightmap group touch; 2 = the group cannot take the surface */
enum { TOUCH_NONE, TOUCH_COMPATIBLY };
enum { SHADOWTRI_USE_NEVER };
enum { SUBDIVIDE_FAILURE_ALLOWED };
enum { OCC_CASTS_SHARED = 1 };
enum { TEST_EXPAND_POINT = 2 };

/* General */
#define ARRAY_COUNT(array) (sizeof(array) / (sizeof(array[0]) * (sizeof(array) != 4 || sizeof(array[0]) <= 4)))
#define EQUAL_EPSILON                0.001f
#define COINCIDENT_EPSILON           0.050000001f
#define MAX_POINTS_ON_CONCAVE_WINDING 16384
#define MAX_HOLES                    ((MAX_POINTS_ON_CONCAVE_WINDING - 3) / 5)
#define MAX_QPATH                    64
#define ON_EPSILON                   0.1f
#define MAX_HULL_POINTS              128
#define PLANESIDE_EPSILON            0.001
#define MIN_NORMAL_LENGTH            0.001f
#define NORMAL_EPSILON               1e-5f
#define SNAP_EPSILON                 0.01
#define SNAP_GRID_SIZE               0.25f
#define MAX_POINTS_ON_WINDING        1024
#define MAX_POINTS_ON_FIXED_WINDING  12
#define EDGE_LENGTH                  0.2
#define WINDING_FREED_SENTINEL       0xDEADDEAD
#define MAX_CLIP_POINTS              (MAX_POINTS_ON_WINDING + 4)
#define PLANE_HASH_DIST_DIV          8
#define WINDING_TREE_LEAF_DEPTH          20u
#define GRID_TREE_MAX_NODES          ((1 << (WINDING_TREE_LEAF_DEPTH + 1)) - 1)
#define GRID_TREE_AXIS_COUNT         (WINDING_TREE_LEAF_DEPTH + 1)
#define NUM_TEXTURE_AXES             6
#define LEAK_POINT_OFFSET            8.0
#define MAX_THREADS                  32
#define BIG_INFO_STRING              8192
#define SM_AUX_VERT_STRIDE           7
#define NUM_NEIGHBORS                8
#define MAX_CONCAVE_INDEX_LISTS      32768
#define MAX_SPLIT_BUF_SIZE           262144
#define TJUNC_HASH_TABLE_SIZE        192
#define VERT_HASH_PRIME_X            7731
#define VERT_HASH_PRIME_Y            7737
#define VERT_HASH_PRIME_Z            911
#define COALESCE_HASH_PRIME          118
#define SHADOW_HASH_PRIME_X          40499
#define SHADOW_HASH_PRIME_Y          25031
#define SHADOW_HASH_PRIME_Z          15473
#define SHADOW_VERT_HASH_MASK        0xFFFFF
#define NUM_BRUSH_METHODS            4
#define SM_RAY_NEAR_THRESHOLD        (-0.1f)
#define SM_CASTER_TREE_MIN_PARTITION 8
#define TRISOUP_AABB_MIN_PARTITION   4
#define TRISOUP_AABB_MIN_LEAF        16
#define TJUNC_COORD_SCALE            7.99999f
#define MERGE_NORMAL_THRESHOLD       0.99900001f
#define MERGE_UV_THRESHOLD           0.25f
#define BOUNDS_INIT_MAX              99999.0f
#define BOUNDS_INIT_MIN              (-99999.0f)
#define SUBDIV_NO_MIN_LENGTH         999.0
#define PLANE_NON_AXIAL              3
#define AXIAL_PLANE_BONUS            5
#define SHADOW_FLANGE_DIST          2.0f
#define SM_GRID_CELL_SIZE            128.0f
#define SM_MAX_OCCLUDERS             16384
#define SM_MERGE_DOT_THRESHOLD       0.9f
#define SM_COPLANAR_DIST_SQ          0.0001f
#define MAX_SHADOW_GROUP_INDEXES     32704
#define MAX_SHADOW_PARTITION_VERTS   65536
#define WINDING_HASH_BUCKETS         256
#define VERTEX_HASH_TABLE_SIZE       16384
#define COALESCE_MIN_SPLIT_SURFS     16
#define MAX_LOOPS                    512
#define NUM_TESS_CLIP_EAR_PASSES     12
#define PASSAGE_WINDING_BUF_SIZE     (1 + MAX_POINTS_ON_FIXED_WINDING * 3)
#define MAX_SORTED_PORTALS           262144
#define CELL_BITMAP_SHIFT            11
#define CLUSTER_INTERNAL             -99
#define DEFAULT_BLOCK_SIZE           1024.0
#define NUM_SCRIPT_CLASSNAMES        7
#define PORTAL_RAND_MASK             0x3F
#define MESH_MIN_EDGE_LENGTH         0.1        
#define TESS_INTERSECT_EPSILON       0.1f       
#define TESS_INTERSECT_EPSILON_FINE  0.01f      
#define TJUNC_SNAP_TOLERANCE         0.1f       
#define HOLE_VALIDATE_EPSILON        0.1f       
#define SM_EDGE_PLANE_EPSILON        0.01f      
#define COPLANAR_DOT_THRESHOLD       0.99000001f

/* Bsp */
#define PSIDE_FRONT                  1
#define PSIDE_BACK                   2
#define SIDE_FRONT                   0
#define SIDE_BACK                    1
#define SIDE_ON                      2
#define SIDE_CROSS                   3
#define SIDE_BIT(side)               (1 << ((side) & 31))
#define POINT_SIDE_WORD(entry, side) ((entry)[((side) >> 5) + 1])
#define PLANENUM_LEAF                -1
#define CELLNUM_OPAQUE               -1
#define CELLNUM_UNKNOWN              -2
#define Q_PI                         3.14159265358979323846f
#define DEG2RAD                      0.017453292f
#define MAX_OS_PATH                  1024
#define MAX_STRING_CHARS             32768
#define MAX_MAP_PLANES               524288
#define MAX_BRUSH_POINTS             0x10000
#define BRUSH_POINT_STRIDE           20
#define BRUSH_POINT_DATA_OFS         3
#define MAX_COLLISION_SIDES          256
#define PLAYER_CAPSULE_RADIUS        15.0f
#define PLAYER_CAPSULE_HALFHEIGHT    20.0f
#define FIRST_NON_BBOX_SIDE            6
#define MIN_BRUSH_POINTS             4

/* Bsp limits */
#define MAX_MAP_MATERIALS         1024
#define MAX_MAP_LIGHTBYTES        0x7C00000
#define MAX_MAP_BRUSHSIDES        655360
#define MAX_MAP_BRUSHES           0x8000
#define MAX_MAP_TRISOUPS          (32 * 1024)
#define MAX_MAP_DRAW_SURFS        0x40000
#define MAX_MAP_DRAW_VERTS        0x80000
#define REORDER_INDEX_LIMIT       0x80000
#define MAX_MAP_DRAW_INDEXES      3145728
#define MAX_MAP_TRIANGLES         0x80000
#define MAX_MAP_VERTEXES          3145728
#define MAX_DRAW_SURF_VERTS       0xFFFF
#define MAX_MAP_CULLGROUPS        2048
#define MAX_MAP_CULLGROUPINDEXES  4096
#define MAX_MAP_SHADOW_VERTS      0x80000
#define MAX_MAP_SHADOW_INDEXES    3145728
#define MAX_MAP_SHADOW_CLUSTERS   256
#define MAX_MAP_SHADOW_AABBS  0x20000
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
#define MAX_CELL_BOUNDS           3072
#define MAX_TJUNC_POINTS          0x40000
#define MAX_MAP_NODES             0x8000
#define MAX_MAP_LEAFS             0x8000
#define MAX_MAP_LEAFBRUSHES       0x40000
#define MAX_MAP_COLLISION_VERTS   0x40000
#define MAX_MAP_COLLISION_EDGES   0x80000
#define MAX_MAP_COLLISION_TRIS    0x40000
#define MAX_MAP_COLLISION_BORDERS 0x20000
#define MAX_MAP_COLLISION_PARTS   0x20000
#define MAX_MAP_COLLISION_AABBS   0x40000
#define CM_MIN_LEAF_TRIS          5
#define CM_MAX_EXTENT             64.0f
#define CM_OVERLAP_RATIO          0.5f
#define CM_CONVEX_EPSILON         6.4e-9f
#define MAX_MAP_MODELS            1023
#define MAX_MAP_VISIBILITY        0x200000
#define MAX_MAP_ENTITIES          0x8000
#define NO_PARENT_PREFAB          -1
#define LIGHTMAP_SIZE             ((512 < 1024) ? 512 : 1024)
#define LIGHTMAP_TEXELS           (LIGHTMAP_SIZE * LIGHTMAP_SIZE)
#define MAX_LIGHTMAP_BYTES        (LIGHTMAP_SIZE * LIGHTMAP_SIZE * 4 * 4)

/* Bsp file format */
#define IWMAP_VERSION  4           /* CoD2 .map version */

/* Collision */
#define MAX_AABB_BUILD_NODES       131072
#define AABB_MIN_PARTITION_SIZE    16
#define AABB_MIN_LEAF_ITEMS        32
#define MAX_SHADOW_MERGE_SURFS     0x400000

/* Content flags */
#define CONTENTS_SOLID             0x00000001
#define CONTENTS_NONCOLLIDING      0x00000004
#define CONTENTS_WATER             0x00000020
#define CONTENTS_MISSILECLIP       0x00000080
#define CONTENTS_VEHICLECLIP       0x00000200
#define CONTENTS_AI_NOSIGHT        0x00001000
#define CONTENTS_CLIPSHOT          0x00002000
#define CONTENTS_PLAYERCLIP        0x00010000
#define CONTENTS_MONSTERCLIP       0x00020000
#define CONTENTS_MANTLE            0x01000000
#define CONTENTS_DETAIL            0x08000000
#define CONTENTS_STRUCTURAL        0x10000000
#define CONTENTS_TRANSLUCENT       0x20000000
#define CONTENTS_NODROP            0x80000000

#define SURF_NODAMAGE              0x00000001
#define SURF_SKY                   0x00000004
#define SURF_NOIMPACT              0x00000010
#define SURF_NOMARKS               0x00000020
#define SURF_NODRAW                0x00000080
#define SURF_NOLIGHTMAP            0x00000400
#define SURF_POINTLIGHT            0x00000800
#define SURF_NOSTEPS               0x00002000
#define SURF_NONSOLID              0x00004000
#define SURF_NOCASTSHADOW          0x00040000
#define SURF_PORTAL                0x80000000

#define TOOL_ORIGIN                0x00000004
#define TOOL_TYPE_MASK             0x0070     /* bits 4-6: material type field */
#define TOOL_TYPE_NONCOLLIDE       0x0020     /* material type value for non-colliding */

/* Material usage types */

/* Texture semantics */

/* Tool flags from material (different from map toolFlags!) */

/* Game flags */

/* Platform table
   Entry 0 = xenon (platformId=0, bigEndian=0 → materials need byte-swap)
   Entry 1 = pc    (platformId=1, bigEndian=1 → materials already native, no swap)
   baseDir is platform name used for path rewriting in byte-swap mode (ReplacePathComponent) */

#define PLATFORM_XENON 0
#define PLATFORM_PC    1

/* File I/O */
#define MAX_TJUNC_EDGE_LINES     0x10000
#define TJUNC_SPATIAL_HASH_SLOTS 0xC000 /* 3 * 128 * 128 = 49152 slots — matches original binary */
#define MAX_OS_PATH_SHORT        256

/* Parser */

/* Tessellation */
#define MAX_EXPANDED_AXIS 512

/* World bounds */
#define MIN_WORLD_COORD      (-131072)
#define MAX_WORLD_COORD      (131072)
#define BOGUS_RANGE          (MAX_WORLD_COORD - MIN_WORLD_COORD)


/* Plane hash */
#define PLANE_HASH_SIZE 1024

/* Lights */
#define MAX_MAP_LIGHTS 2048

#define MAX_MAP_LIGHTMAPS      124
#define LIGHTSTYLE_NONE        31
#define MAX_SEPERATORS         64
#define VIS_WINDING_MAX_POINTS 12
#define VIS_WINDING_SLOT_SIZE  (sizeof(int) + VIS_WINDING_MAX_POINTS * sizeof(vec3_t))
#define MAX_PORTALS_ON_LEAF    128
typedef int (*OptionHandler)();

/* -------------------------------------------------------------------------------

Types

------------------------------------------------------------------------------- */

/* Forward declarations */
typedef struct plane_s plane_t;
typedef struct visPlane_s visPlane_t;
typedef struct entity_s entity_t;
typedef struct Patch_s Patch_t;
typedef struct TerrainNode_s TerrainNode_t;
typedef struct mapDrawSurface_s mapDrawSurface_t;
typedef struct MeshVert_s MeshVert_t;
typedef struct shaderInfo_s shaderInfo_t;
typedef struct LightmapGroup_s LightmapGroup_t;
struct node_s;
struct portal_s;
struct side_s;
struct bspbrush_s;
struct TriSurf_s;
struct leaf_s;
struct HunkFileEntry_s;

typedef enum {
    stat_none,
    stat_working,
    stat_done
} vstatus_t;


/* --------------- On-disk bsp file types --------------- */


typedef struct dplane_s {
    float normal[3];
    float dist;
} dplane_t;

typedef struct dnode_s {
    int planeNum;
    int children[2]; /* negative = -(leaf + 1) */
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
        float bound; /* the six box sides keep a distance */
    } u;
    int materialNum;
} dbrushside_t;

/* CoD2 BSP brush entry: 4 bytes (q3map2 uses 12: firstSide + numSides + shaderNum) */
typedef struct dbrush_s {
    short numSides;
    short materialNum;
} dbrush_t;


typedef struct DiskTriangleSoup {
    unsigned short materialIndex;
    unsigned short lightmapIndex;
    int            firstVertex;
    unsigned short vertexCount;
    unsigned short indexCount;
    int            firstIndex;
} DiskTriangleSoup;

typedef struct cplane_s
{
  vec3_t normal;
  float dist;
  byte type;
  byte signbits;
  byte pad[2];
} cplane_t;

/* BspDrawVert_t */
typedef struct BspDrawVert_s {
    float xyz[3];      /* [0]  vertex position */
    float normal[3];   /* [12] smooth normal (from DrawVert_t.smoothNormal) */
    unsigned char color[4]; /* [24] RGBA color */
    float texCoord[2];       /* [28] texture coordinates */
    float lmapCoord[2];     /* [36] lightmap texture coordinates */
    float binormal[3];  /* [44] binormal vector */
    float tangent[3]; /* [56] tangent vector */
} BspDrawVert_t;

/* DiskGfxVertex: the lump keeps tangent and binormal the other way round */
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


/* BspVisibility_t */
typedef struct BspVisibility_s {
    int  numClusters;  /* [0] number of visibility clusters */
    int  clusterBytes; /* [4] bytes per cluster row */
    char data[];       /* [8] visibility bitfield matrix */
} BspVisibility_t;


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
    int firstVert; /* [0] first shadow vertex (BigLong) */
    int count;     /* [4] vertex count (BigLong) */
} BspShadowCluster_disk_t;

/* DiskShadowAabb_t */
typedef struct DiskShadowAabb_s {
    int            firstChildIndex;   /* [0]  index of first child in disk array */
    unsigned short childCount;        /* [4]  number of child nodes */
    char           isLeaf;            /* [6]  1=leaf, 0=branch */
    char           materialPartition; /* [7]  material/partition byte */
    union {
        struct { int firstShadowIndex; int shadowIndexCount; } shared; /* [8] category OCC_CASTS_SHARED: range in shadowIndices */
        int        triSoupIndex;      /* [8]  the other category: the surface that casts */
    } u;
    float          mins[3];           /* [16] bounding box mins */
    float          maxs[3];           /* [28] bounding box maxs */
} DiskShadowAabb_t;

typedef struct dmaterial_s {
    char material[64];
    int  surfaceFlags;
    int  contentFlags;
} dmaterial_t;


/* --------------- Material types --------------- */

/* ContentFlag_t */
typedef struct ContentFlag_s {
    const char *name;  /* [0] flag name string */
    int         flags; /* [4] flag bitmask value */
} ContentFlag_t;

/* shaderInfo_t */
typedef struct shaderInfo_s {
    char           name[64];       /* [0]   material name string */
    int            surfaceFlags;   /* [64]  surface flags (fileData+0x28) */
    int            contentFlags;   /* [68]  content flags (fileData+0x24) */
    unsigned short toolFlagsWord;  /* [72]  tool flags raw value (fileData+0x16) */
    short          _pad74;         /* [74]  padding */
    int            unused76;       /* [76]  (gameFlags >> 1) & 1 — set but never read */
    int            unused80;       /* [80]  toolFlagsWord & 1 — set but never read */
    int            texSortKey;     /* [84]  texture sort key */
    float          subdivisions;   /* [88]  tessellation size */
    int            reserved92;     /* [92]  always 0 */
    int            globalTexture;  /* [96]  (toolFlagsWord >> 7) & 1 */
    int            unused100;      /* [100] set but never read */
    int            noClip;         /* [104] no-clip / no-subdivide flag */
    int            surfFlags_bit7; /* [108] (surfaceFlags >> 7) & 1 */
    int            autoTexScaleW;  /* [112] auto texture scale width */
    int            autoTexScaleH;  /* [116] auto texture scale height */
    int            reserved120;    /* [120] always 0 */
} shaderInfo_t;


/* MatFileHeader_t */
typedef struct MatFileHeader_s {
    int            nameOfs;       /* [0]  offset to material name string */
    int            refImageOfs;   /* [4]  offset to reference image name */
    unsigned short hashIndex;     /* [8]  material hash index */
    unsigned short sortedIndex;   /* [10] material sorted index */
    unsigned char  gameFlags;     /* [12] game flags (bit 1 = unused76) */
    char           pad0D[3];      /* [13] padding */
    unsigned int   maxDeformMove; /* [16] max deform movement */
    char           pad14[2];      /* [20] padding */
    unsigned short toolFlags;     /* [22] tool flags word */
    unsigned int   locale;        /* [24] locale flags */
    unsigned short autoTexScaleW; /* [28] auto texture scale width */
    unsigned short autoTexScaleH; /* [30] auto texture scale height */
    float          tessSize;      /* [32] tessellation size (0 = use default) */
    int            surfaceFlags;  /* [36] surface flags */
    int            contentFlags;  /* [40] content flags */
} MatFileHeader_t;

/* MatSortEntry_t */
typedef struct MatSortEntry_s {
    mapDrawSurface_t *head;     /* [0]  head of surface linked list */
    int         count;    /* [4]  surface count */
    int         maxArea;  /* [8]  maximum area */
    int         reserved; /* [12] unused */
} MatSortEntry_t;

/* MatExpandRegion_t */
typedef struct MatExpandRegion_s {
    shaderInfo_t materialCache[4096]; /* [0]      material cache array */
    int          materialCount;       /* [507904] cached material count */
    char         _pad[0x2C];          /* [507908] padding */
    float        defaultTessSize;     /* [507952] default tessellation size */
} MatExpandRegion_t;


/* --------------- Common types --------------- */

/* winding_t */
typedef struct winding_s {
    int   numpoints;   /* [0] number of vertices */
    float p[][3]; /* [4] array of 3D points */
} winding_t;

/* plane_t */
typedef struct plane_s {
    float           normal[3];  /* [0]  plane normal vector */
    float           dist;       /* [12] distance from origin */
    int             type;       /* [16] PLANE_X/Y/Z/NON_AXIAL */
    int             flags;      /* [20] processing flags (CoD2-specific) */
    struct plane_s *hash_chain; /* [24] hash table chain pointer */
} plane_t;

/* IntWinding_t */
typedef struct IntWinding_s {
    int   ptCount; /* [0] vertex count */
    void *auxData;   /* [4] auxiliary data pointer */
    int   indices[]; /* [8] vertex indices (C99 flexible array) */
} IntWinding_t;

/* WindingAuxPair_t */
typedef struct WindingAuxPair_s {
    winding_t *w; /* [0] winding polygon pointer */
    void      *auxData; /* [4] auxiliary vertex data pointer */
} WindingAuxPair_t;

/* CellBounds_t */
typedef struct CellBounds_s {
    vec3_t mins; /* [0]  bounding box mins */
    vec3_t maxs; /* [12] bounding box maxs */
} CellBounds_t;

/* PlatformEntry_t */
typedef struct PlatformEntry_s {
    int         platformId;        /* [0]  platform ID (0=xenon, 1=pc) */
    const char *name;              /* [4]  platform name string */
    int         bigEndian;         /* [8]  big-endian flag */
    const char *basePath;          /* [12] base path for platform */
    const char *materialDirectory; /* [16] material directory name */
} PlatformEntry_t;

/* BrushPoint_t */
typedef struct BrushPoint_s {
    vec3_t xyz;             /* [0]  intersection coordinates */
    int    planeIndices[3]; /* [12] indices of the 3 planes forming this vertex */
} BrushPoint_t;

/* epair_t */
typedef struct epair_s {
    struct epair_s *next;  /* [0] next in linked list */
    const char     *key;   /* [4] key string */
    const char     *value; /* [8] value string */
} epair_t;


/* --------------- Bsp compiler structures --------------- */

/* bspface_t */
typedef struct bspface_s {
    struct bspface_s *next;     /* [0]  linked list pointer */
    int            planenum; /* [4]  index into mapplanes */
    int            priority; /* [8]  splitting priority score */
    int            checked;  /* [12] processing flag */
    winding_t     *w;        /* [16] face winding polygon */
} bspface_t;

/* side_t */
typedef struct side_s {
    int             planenum;         /* [0]   index into mapplanes array */
    float           texVecs[2][4];    /* [4]   texture coordinate vectors */
    float           lmTexVecs[2][4];  /* [36]  lightmap texture coord vectors */
    winding_t      *winding;          /* [68]  winding polygon */
    winding_t      *visibleHull;      /* [72]  convex hull of visible fragments */
    shaderInfo_t   *shaderInfo;       /* [76]  material/shader pointer */
    const char     *materialName;     /* [80]  material name pointer */
    int             contentFlags;     /* [84]  content flags */
    union {
        float       smoothAngle;      /* [88]  smoothing angle (float) */
        int         smoothAngleAsInt; /* [88]  surfaceFlags stored during parse init */
    };
    int             surfaceFlags;     /* [92]  surface flags */
    int             visible;          /* [96]  visibility flag */
    int             bevel;            /* [100] bevel flag */
    int             compileFlags;     /* [104] compile flags (from shaderInfo) */
    int             value;            /* [108] value (from shaderInfo) */
    int             culled;           /* [112] face culling flag */
    struct bspbrush_s *ownerBrush;       /* [116] brush that owns this side (for portal warnings) */
} side_t;

/* bspbrush_t */
typedef struct bspbrush_s {
    struct bspbrush_s *next;              /* [0]   next brush in linked list */
    int             entityNum;         /* [4]   entity number */ 
    int             brushNum;          /* [8]   brush number */ 
    const char     *mapName;           /* [12]  map name string pointer */
    const char     *contentShader;     /* [16]  content shader/material name (for EmitBrushes) */
    int             contentFlags;      /* [20]  content/surface flags (for EmitBrushes) */ 
    int             opaque;            /* [24]  opaque flag */ 
    int             forceVisible;      /* [28]  force visible in face list (overrides opaque) */ 
    int             hasPortals;        /* [32]  has portal content */ 
    int             detail;            /* [36]  detail brush (skip collision bevels) */ 
    int             isOccluder;        /* [40]  occluder brush flag */ 
    int             outputNumber;         /* [44]  output number (init -1) */ 
    int             bspBrushIdx;       /* [48]  BSP brush index (set by EmitBrushes) */ 
    int             parentBrush;       /* [52]  parent brush (init -1) */ 
    int             siblingBrush;      /* [56]  sibling brush (init -1) */ 
    struct bspbrush_s *original;          /* [60]  pointer to original brush */
    int             collisionSideCount; /* [64]  collision side count */ 
    side_t    *collisionSides;    /* [68]  collision sides pointer */
    float           mins[3];          /* [72]  entity-space mins */ 
    float           maxs[3];          /* [84]  entity-space maxs */ 
    int             sideCount;          /* [96]  number of brush sides */ 
    side_t     sides[];           /* [100] variable-length inline sides (q3map2 pattern) */ 
} bspbrush_t;

/* entity_t */
typedef struct entity_s {
    float          origin[3];     /* [0]  entity origin */ 
    bspbrush_t       *brushes;       /* [12] brush linked list */
    Patch_t       *patches;       /* [16] patch linked list */
    TerrainNode_t *terrainList;   /* [20] terrain linked list */
    int            firstDrawSurf; /* [24] first draw surface index */ 
    int            firstTriSurf;  /* [28] first tri soup index */ 
    epair_t       *epairs;        /* [32] key-value pair linked list */
} entity_t;

/* Patch_t */
typedef struct Patch_s {
    struct Patch_s    *next;         /* [0]  linked list next (entity patch list) */
    int                width;        /* [4]  mesh/patch width */
    int                height;       /* [8]  mesh/patch height */
    int                subdivLevel;  /* [12] subdivision level */
    struct MeshVert_s *vertexData;   /* [16] vertex data pointer */
    void              *indexData;    /* [20] index array pointer */
    shaderInfo_t      *material;     /* [24] primary material */
    shaderInfo_t      *lmMaterial;   /* [28] lightmap material */
    int                patchType;    /* [32] patch type (0=curve, 1=mesh) */
    int                surfaceFlags; /* [36] surface flags */
    int                contentFlags; /* [40] content flags | material bits */
    int                brushNum;     /* [44] brush/patch number */
    int                entityNum;    /* [48] entity number */
    const char        *mapName;      /* [52] map name string pointer */
    int                outputNumber;    /* [56] output surface number (init -1) */
    int                reserved60;   /* [60] unknown */
    int                reserved64;   /* [64] unknown */
} Patch_t;

/* drawSurfRef_t */
typedef struct drawSurfRef_s {
    struct drawSurfRef_s *nextRef;/* [0] next in linked list */
    int                   outputNumber; /* [4] output number of the surface */
} drawSurfRef_t;

/* node_t */
typedef struct node_s {
    int                     planenum;          /* [0]   splitting plane (-1 = leaf) */ 
    union {                                    
        struct bspbrush_s     *brushes;           /* [4]   brush list */     
        struct node_s      *parent;        /* [4]   parent node */   
        struct side_s *portalFaces;       /* [4]   portal face list */  
    };                               
    float                   mins[3];           /* [8]   bounding box minimum */ 
    float                   maxs[3];           /* [20]  bounding box maximum */ 
    struct bspbrush_s         *volume;            /* [32]  volume brush */
    void                   *side;              /* [36]  side that created this node */
    struct node_s          *children[2];       /* [40]  child nodes (front/back) */
    int                     tinyportals;       /* [48]  tiny portal count */ 
    float                   referencepoint[3]; /* [52]  reference point */ 
    int                     reserved64;        /* [64]  unknown (CoD2-specific) */ 
    int                     opaque;            /* [68]  view cannot be inside */ 
    int                     cluster;           /* [72]  cluster / leaf number (-1 = none, -99 = internal) */ 
    int                     area;              /* [76]  area number (-1 = unassigned) */ 
    struct bspbrush_s         *brushlist;         /* [80]  leaf brush list */
    int                     reserved84;        /* [84]  unknown */ 
    struct drawSurfRef_s   *drawSurfReferences;      /* [88]  draw surface reference list */ 
    void                   *collideBoxList;    /* [92]  collision AABB tree */
    int                     occupied;          /* [96]  entity reach distance */ 
    entity_t               *occupant;          /* [100] entity that reached leaf */
    int                     cellnum;           /* [104] cell number */ 
    struct portal_s        *portals;           /* [108] linked list of portals */
} node_t;

/* portal_t */
typedef struct portal_s {
    float               plane[4];    /* [0]  portal plane: normal[3] + dist */ 
    struct node_s      *onnode;      /* [16] node this portal sits on */
    int                 padding[2];  /* [20] unused */ 
    struct node_s      *hint;        /* [28] splitting node (non-NULL = passable portal) */ 
    struct node_s      *nodes[2];    /* [32] nodes on each side of portal */
    struct portal_s    *next[2];     /* [40] next portal in each node's list */
    winding_t          *winding;     /* [48] portal winding polygon */
    struct side_s *manualPortalFace;  /* [52] face assigned during AssignPortalFace */
    struct bspbrush_s     *manualPortalBrush; /* [56] brush owning the assigned face */
} portal_t;

/* tree_t */
typedef struct tree_s {
    node_t *headnode;     /* [0]   root BSP node */
    node_t  outside_node; /* [4]   embedded outside node (112 bytes) */
    float   mins[3];      /* [116] tree bounding box min */
    float   maxs[3];      /* [128] tree bounding box max */
} tree_t;

/* CellPortalLink_t */
typedef struct CellPortalLink_s {
    side_t             *face;     /* [0] portal face brush side */
    node_t                  *neighbor; /* [4] neighbor node pointer */
    struct CellPortalLink_s *next;     /* [8] next link in list */
} CellPortalLink_t;


/* --------------- Mesh and patch types --------------- */

/* DrawVert_t */
typedef struct DrawVert_s {
    float xyz[3];          /* [0]  vertex position */
    float faceNormal[3];   /* [12] face/surface normal (pre-smoothing) */
    float uv[2];           /* [24] texture coordinates */
    float lmUv[2];         /* [32] lightmap texture coordinates */
    float normal[3];       /* [40] vertex normal (smoothing input) */
    int   color;           /* [52] packed RGBA color */
    float smoothNormal[3]; /* [56] accumulated smooth normal (smoothing output) */
    float smoothAngle;     /* [68] max cosine angle for smoothing */
} DrawVert_t;

/* MeshVert_t */
typedef struct MeshVert_s {
    float xyz[3];    /* [0]  vertex position */
    float st[2];     /* [12] texture coordinates */
    float lightmap[2];   /* [20] lightmap texture coordinates */
    float normal[3]; /* [28] vertex normal */
    unsigned char color[4]; /* [40] packed RGBA color */
} MeshVert_t;

/* mesh_t */
typedef struct mesh_s {
    int         width;     /* [0]  grid width */
    int         height;    /* [4]  grid height */
    int         reserved;  /* [8]  unused */
    MeshVert_t *verts;     /* [12] vertex data pointer */
    int         reserved2; /* [16] unused */
} mesh_t;

/* TerrainNode_t */
typedef struct TerrainNode_s {
    struct TerrainNode_s *next;         /* [0]  next node in entity's terrain list */
    shaderInfo_t         *shaderInfo;   /* [4]  shader/material pointer */   
    const char           *materialName; /* [8]  material name string pointer */   
    int                   surfaceFlags; /* [12] surface flags */   
    int                   contentFlags; /* [16] content flags */   
    int                   outputNumber;    /* [20] output surface number */   
    int                   numIndexes;   /* [24] total index count (3 * triCount) */   
    unsigned short       *indexes;      /* [28] index array (unsigned shorts) */   
    int                   numVerts;     /* [32] vertex count */   
    MeshVert_t           *verts;        /* [36] vertex array (44 bytes per vert) */   
} TerrainNode_t;


/* --------------- Tris/triangulation structures --------------- */

/* CoalesceNode_t */
typedef struct CoalesceNode_s {
    intptr_t               value; /* [0] TriSurfProps_t pointer stored as int */
    struct CoalesceNode_s *next;  /* [4] next node in chain */
} CoalesceNode_t;

/* TriSurfProps_t */
typedef struct TriSurfProps_s {
    shaderInfo_t          *si;              /* [0]   pointer to shaderInfo_t cache entry */
    int                    lightStyle;      /* [4]   light style (31 = shadow/nodraw) */
    float                  smoothAngle;     /* [8]   smoothing angle */
    float                  texVecs[8];      /* [12]  texture coord vectors: S.xyzw + T.xyzw */
    float                  lmapVecs[8];     /* [44]  lightmap coord vectors: LM-S.xyzw + LM-T.xyzw */
    float                  colorVecs[16];   /* [76]  color channel vectors: R.xyzw, G.xyzw, B.xyzw, A.xyzw */
    float                  subdivisions;    /* [140] copy of si->subdivisions */
    char                   surfFlagBit7;    /* [144] si->surfFlags_bit7 (set but never read) */
    char                   contentFlagBit8; /* [145] (contentFlags >> 8) & 1 */
    char                   _pad146[2];      /* [146] padding */
    float                  plane[4];        /* [148] surface plane (normal[3] + dist) */
    CoalesceNode_t        *coalesceChain;   /* [164] init 0; linked list chain */
    struct TriSurfProps_s *freeListNext;    /* [168] free-list next pointer */
} TriSurfProps_t;

/* TriSurf_t */
typedef struct TriSurf_s {
    int               auxElemSize; /* [0]  aux data element size (0 = no aux data) */ 
    WindingAuxPair_t  verts;       /* [4]  winding and its per-vertex data */
    TriSurfProps_t   *props;       /* [12] surface properties pointer (0xAC struct) */
    float             mins[3];     /* [16] bounding box minimum */ 
    float             maxs[3];     /* [28] bounding box maximum */ 
    union {
        winding_t    *wOrig;           /* TRIS_TRANSIENT_WORIG: winding before snapping */
        int           mergeCheckCount; /* TRIS_TRANSIENT_MERGE_CHECK_COUNT: last search that saw it */
    } transient;                 /* [40] */
    struct TriSurf_s *visGroupPrev;        /* [44] linked list prev */
    struct TriSurf_s *visGroupNext;        /* [48] linked list next */
    struct TriSurf_s *gridPrev;    /* [52] grid tree prev */
    struct TriSurf_s *gridNext;    /* [56] grid tree next */
    int               holeCount;   /* [60] number of holes */ 
    WindingAuxPair_t *holes;       /* [64] holes array (winding + auxData pairs) */
} TriSurf_t;

/* TriSoup_t */
typedef struct TriSoup_s {
    unsigned short materialSort; /* [0]  material sort key */
    unsigned short lightmapSort; /* [2]  lightmap sort key */
    int            firstVert;    /* [4]  first vertex index */  
    int            vertCount;     /* [8]  vertex count */  
    int            indexCount;   /* [12] index count */  
    int            firstIndex;   /* [16] first index */  
} TriSoup_t;

/* mapDrawSurface_t */
typedef struct mapDrawSurface_s {
    shaderInfo_t      *mtlTex;     /* [0]   material/shader pointer */
    const char        *materialName;   /* [4]   material name pointer */
    int                surfaceFlags;   /* [8]   surface flags */
    int                contentFlags;   /* [12]  content flags */
    int                entityNum;      /* [16]  entity number */
    int                brushNum;       /* [20]  brush number */
    const char        *mapName;        /* [24]  map name string pointer */
    bspbrush_t           *mapBrush;       /* [28]  source brush pointer */
    side_t       *side;           /* [32]  source brush side pointer */
    mapDrawSurface_t        *nextOnShader;    /* [36]  next surface in material list */
    int                fogNum;         /* [40]  fog number (-1 = none) */
    int                lightStyle;     /* [44]  light style (31 = default) */
    int                lightmapAllocX; /* [48]  lightmap atlas @ allocation */
    int                lightmapAllocY; /* [52]  lightmap atlas X allocation */
    int                lightmapWidth;  /* [56]  lightmap pixel width */
    int                lightmapHeight; /* [60]  lightmap pixel height */
    LightmapGroup_t   *ownerGroup;     /* [64]  ownerGroup pointer */
    struct mapDrawSurface_s *nextInGroup;    /* [68]  nextInGroup pointer */
    float              lmapMins[3];    /* [72]  lightmap bounds minimum */
    float              lmapMaxs[3];    /* [84]  lightmap bounds maximum */
    int                vertCount;       /* [96]  vertex count */
    MeshVert_t        *verts;          /* [100] vertex data pointer */
    int                numIndexes;     /* [104] index count */
    int               *indexes;        /* [108] index data pointer */
    int                outputNumber;      /* [112] output surface number / cell index */
    int                planeNum;       /* [116] plane number */
    int                patch;        /* [120] 1 = patch/curve surface */
    int                patchType;      /* [124] patch type (0=curve, 1=mesh) */
    int                hasPatchPlane;  /* [128] has valid patch plane */
    int                patchWidth;     /* [132] patch mesh width */
    int                patchHeight;    /* [136] patch mesh height */
    int                subdivLevel;    /* [140] subdivision level */
    int                isTerrain;      /* [144] terrain surface flag */
} mapDrawSurface_t;

/* LightmapGroup_t */
typedef struct LightmapGroup_s {
    float                   lmapMins[3]; /* [0]  lightmap bounds minimum */
    float                   lmapMaxs[3]; /* [12] lightmap bounds maximum */
    mapDrawSurface_t             *firstSurf;   /* [24] first mapDrawSurface_t in this group */
    struct LightmapGroup_s *nextGroup;   /* [28] next group in linked list */
    struct LightmapGroup_s *prevGroup;   /* [32] previous group in linked list */
} LightmapGroup_t;

/* TriRecord_t */
typedef struct TriRecord_s {
    int           drawOrder;    /* [0]   brush model index or -1 */          
    int           cullGroupIndex; /* [4]   cull group index */          
    shaderInfo_t *si;           /* [8]   shader/material pointer */    
    int           lightStyle;   /* [12]  light style */       
    int           vertIdx[3];   /* [16]  vertex indices into triGlob.verts */       
    float         texVecS[4];   /* [28]  texture S generation vector */      
    float         texVecT[4];   /* [44]  texture T generation vector */      
    float         lmapVecS[4];  /* [60]  lightmap S vector */      
    float         lmapVecT[4];  /* [76]  lightmap T vector */      
    float         colorVecR[4]; /* [92]  color R vector */      
    float         colorVecG[4]; /* [108] color G vector */      
    float         colorVecB[4]; /* [124] color B vector */      
    float         colorVecA[4]; /* [140] color A vector */      
    int           triGroupId;      /* [156] group ID (assigned by GroupAdjacentTris) */        
} TriRecord_t;

/* TriGroup_t */
typedef struct TriGroup_s {
    int   firstTri;   /* [0]  first triangle index */   
    int   triCount;   /* [4]  number of triangles */   
    float mins[3];    /* [8]  bounding box min */ 
    float maxs[3];    /* [20] bounding box max */ 
    float extents[3]; /* [32] box extents */ 
} TriGroup_t;

/* GridTreeNode_t */
typedef struct GridTreeNode_s {
    float      splitValue;   /* [0] split plane distance */                   
    TriSurf_t *surfListHead; /* [4] head of surface linked list */              
} GridTreeNode_t;

/* CoalesceBspNode_t */
typedef struct CoalesceBspNode_s {
    int                       splitAxis; /* [0]  splitting axis (0/1/2), -1 = leaf */   
    union {                  
        float                 splitDist; /* [4]  internal: split distance */   
        void                 *surfList;  /* [4]  leaf: surface linked list head */   
    };
    struct CoalesceBspNode_s *front;     /* [8]  front child (internal only) */  
    struct CoalesceBspNode_s *back;      /* [12] back child (internal only) */  
} CoalesceBspNode_t;

/* CoalesceSurfListNode_t */
typedef struct CoalesceSurfListNode_s {
    struct CoalesceSurfListNode_s *next; /* [0] next node in list */
    struct TriSurf_s              *surf; /* [4] surface pointer */
} CoalesceSurfListNode_t;

/* edgePoint_t */
typedef struct edgePoint_s {
    float                intercept; /* [0]  position along edge line */    
    float                pos[3];    /* [4]  xyz position */    
    void                *auxData;   /* [16] auxiliary vertex data pointer */    
    int                  flags;     /* [20] point flags */      
    struct edgePoint_s *prev;      /* [24] linked list prev */
    struct edgePoint_s *next;      /* [28] linked list next */ 
} edgePoint_t;

/* edgeLine_t */
typedef struct edgeLine_s {
    float                   normalA[3];   /* [0]  first clip plane normal */
    float                   distA;        /* [12] first clip plane distance */
    float                   normalB[3];   /* [16] second clip plane normal */
    float                   distB;        /* [28] second clip plane distance */
    float                   edgeDir[3];   /* [32] normalized edge direction */
    float                   startVert[3]; /* [44] edge start vertex */
    float                   tolerance;    /* [56] snap tolerance */
    struct edgeLine_s *hashNext2;    /* [60] second hash chain link */
    struct edgeLine_s *hashNext;     /* [64] next edge in hash chain */
    edgePoint_t            sentinel;     /* [68] sentinel node for sorted point list */
} edgeLine_t;

/* TangentSources_t */
typedef struct TangentSources_s {
    char *pos;             /* [0]  position data base pointer */
    char *normal;          /* [4]  normal data base pointer */
    char *uv;              /* [8]  UV data base pointer */
    char *tangent;         /* [12] tangent output base pointer */
    char *bitangent;       /* [16] bitangent output base pointer */
    int   posStride;       /* [20] position stride in bytes */
    int   normalStride;    /* [24] normal stride in bytes */
    int   uvStride;        /* [28] UV stride in bytes */
    int   tangentStride;   /* [32] tangent stride in bytes */
    int   bitangentStride; /* [36] bitangent stride in bytes */
} TangentSources_t;


/* --------------- Collision structures --------------- */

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

/* AabbTreeNode_t */
typedef struct AabbTreeNode_s {
    int firstItem;  /* [0]  index of first item */
    int itemCount;  /* [4]  number of items */
    int firstChild; /* [8]  index of first child node */
    int childCount; /* [12] number of children (0 = leaf) */
} AabbTreeNode_t;

/* AabbTreeBuilder_t */
typedef struct AabbTreeBuilder_s {
    void           *itemData;         /* [0]  item data array */           
    int             itemCount;        /* [4]  total items */           
    int             itemStride;       /* [8]  bytes per item */           
    void           *hasBoundsData;    /* [12] non-NULL if separate bounds arrays exist */          
    float          *itemMins;         /* [16] per-item mins (3 floats each) */           
    float          *itemMaxs;         /* [20] per-item maxs (3 floats each) */           
    AabbTreeNode_t *nodes;            /* [24] output tree node buffer */  
    int             maxNodes;         /* [28] max allowed nodes */           
    int             minPartitionSize; /* [32] min items before partition attempt */           
    int             minLeafItems;     /* [36] min items per leaf */           
} AabbTreeBuilder_t;

/* CollisionEdge_t */
typedef struct CollisionEdge_s {
    int                     useCount;        /* [0]  number of tris sharing this edge */
    int                     reverseMatch;    /* [4]  reverse match flag */
    int                     processed;       /* [8]  has been processed (0/1) */
    int                     matId;           /* [12] material ID */
    float                   normalZ;         /* [16] edge normal Z component */
    int   vertIndex[2];  /* [20] vertex indices */
    int                     oppositeVert;    /* [28] opposite vertex index */
    float                   origin[3];       /* [32] first vertex */
    vec3_t                  axis[3];         /* [44] perpendicular, cross, edge direction */
    float                   length;         /* [80] edge length (normalized) */
    int                     emitIndex;       /* [84] index in the lump, -1 = not written */
    struct CollisionEdge_s *hashNext;        /* [88] hash chain next pointer */
} CollisionEdge_t;

/* CollisionTri_t */
typedef struct CollisionTri_s {
    int         partitionId;    /* [0]  partition ID (init 0 = unvisited) */
    float       mins[3];        /* [4]  AABB minimum */
    float       maxs[3];        /* [16] AABB maximum */
    mapDrawSurface_t *ds;       /* [28] draw surface pointer */
    float       plane[4];       /* [32] triangle plane (normal[3] + dist) */
    float       svec[4]; /* [48] texture s axis */
    float       tvec[4]; /* [64] texture t axis */
    int         vertIndices[3];     /* [80] vertex indices into collGlob.verts */
    int         edgeIdx[3];     /* [92] edge indices (from CollisionAddEdge) */
} CollisionTri_t;

/* CmVert_t */
typedef struct CmVert_s {
    int   useCount;    /* [0]  nonzero if vertex is in use */
    int   partitionId; /* [4]  partition ID for grouping connected tris */
    float xyz[3];      /* [8]  vertex position */
    int   emitIndex;   /* [20] BSP output vertex index */
} CmVert_t;

/* CmPartition_t */
typedef struct CmPartition_s {
    float           sideMins[2];   /* [0]  min bound per side (for split axis) */
    float           sideMaxs[2];   /* [8]  max bound per side (for split axis) */
    int             sideCount[2]; /* [16] count of tris assigned to each side */
    int             triCount;     /* [24] split phase: unassigned count; leaf phase: final tri count */
    CollisionTri_t *triArray;     /* [28] CollisionTri_t array pointer (set by CM_BuildCollisionTreeLeaf) */
    int             emitIndex;    /* [32] BSP partition index (set by CM_BuildCollisionTreeLeaf) */
} CmPartition_t;

/* CmCollideBox_t */
typedef struct CmCollideBox_s {
    vec3_t                 mins;      /* [0]  bounding box mins */
    vec3_t                 maxs;      /* [12] bounding box maxs */
    CmPartition_t         *partition; /* [24] partition (leaf node) or NULL (parent) */
    struct CmCollideBox_s *child;     /* [28] child box (parent nodes only) */
    struct CmCollideBox_s *next;      /* [32] next sibling in list */
} CmCollideBox_t;


/* --------------- Shadow structures --------------- */

/* SmAuxVert_t */
typedef struct SmAuxVert_s {
    vec3_t            xyz;                               /* [0]  original XYZ position */
    float             proj[3];                            /* [12] projected XYZ */
    union {                                               
        float         projW;                              /* [24] projected W coordinate */
        struct { char flagA; char flagB; char _pad[2]; }; /* [24] packed flags (2 bytes + 2 pad) */
    };
} SmAuxVert_t;

/* ShadowAabb_t */
typedef struct ShadowAabb_s {
    int                  category;         /* [0]  0=internal, 1=shared leaf, 2=unique leaf */
    int                  materialPartition; /* [4]  material partition ID (type 1) or 0 (type 2) */
    struct ShadowAabb_s *parent;            /* [8]  parent node pointer */
    struct ShadowAabb_s *firstChild;        /* [12] first child pointer */
    struct ShadowAabb_s *nextSibling;       /* [16] next sibling pointer */
    struct ShadowAabb_s *prevSibling;       /* [20] previous sibling pointer */
    int                  triSoupIndex;      /* [24] triSoup index for type 2 unique leaf */
    int                  triCount;          /* [28] triangle count */
    float                mins[3];           /* [32] AABB minimum */
    float                maxs[3];           /* [44] AABB maximum */
} ShadowAabb_t;

/* ExtraShadowTri_t */
typedef struct ExtraShadowTri_s {
    int                      usage; /* [0]  usage/category flag */
    vec3_t                   v0;    /* [4]  first vertex */
    vec3_t                   v1;    /* [16] second vertex */
    vec3_t                   v2;    /* [28] third vertex */
    struct ExtraShadowTri_s *next;  /* [40] next in linked list */
} ExtraShadowTri_t;

/* ShadowTri_t */
typedef struct ShadowTri_s {
    int partitionId; /* [0]  partition assignment (qsort key) */
    int clusterId;   /* [4]  BSP cluster index (from partition after remap) */
    int firstVertex; /* [8]  first vertex in cluster (from partition) */
    int indices[3];  /* [12] triangle vertex indices */
} ShadowTri_t;

/* ShadowPartition_t */
typedef struct ShadowPartition_s {
    int   vertCount;   /* [0]  vertex count in this partition */
    int   firstVert;   /* [4]  base vertex index (set after cluster assignment) */
    int   partitionId; /* [8]  partition/cluster assignment ID */
    float mins[3];     /* [12] bounding box mins */
    float maxs[3];     /* [24] bounding box maxs */
} ShadowPartition_t;

/* ShadowBuildNode_t */
typedef struct ShadowBuildNode_s {
    int triStartIndex;   /* [0]  first tri index (offset from firstTriIndex) */
    int triCount;        /* [4]  number of tris in this leaf */
    int firstChildIndex; /* [8]  index of first child node (relative to base) */
    int childCount;      /* [12] number of child nodes */
} ShadowBuildNode_t;

/* SmCasterTri_t */
typedef struct SmCasterTri_s {
    float plane[4];    /* [0]  triangle plane equation (nx, ny, nz, dist) */
    char  flag;        /* [16] 0=front-facing, 1=back-facing to light */
    char  _pad[3];     /* [17] alignment padding */
    float projMins[3]; /* [20] projected bounding box mins */
    float projMaxs[3]; /* [32] projected bounding box maxs */
    vec3_t pts[3]; /* [44] 3 triangle vertices (3 * vec3) */
} SmCasterTri_t;

/* SmCasterBounds_t */
typedef struct SmCasterBounds_s {
    float  plane[4];      /* [0]  caster plane equation */
    int    vertCount;     /* [16] receiver vertex count */
    float *receiverVerts; /* [20] pointer to receiver projected vertices */
    float  mins[3];       /* [24] caster projected AABB mins */
    float  maxs[3];       /* [36] caster projected AABB maxs */
} SmCasterBounds_t;

/* SmOccluderNode_t */
typedef struct SmOccluderNode_s {
    float                    mins[3];    /* [0]  bounding box mins */
    float                    maxs[3];    /* [12] bounding box maxs */
    int                      triCount;   /* [24] number of leaf triangles */
    SmCasterTri_t           *triPtr;     /* [28] pointer to first leaf SmCasterTri_t */
    int                      childCount; /* [32] number of child nodes */
    struct SmOccluderNode_s *childPtr;   /* [36] pointer to first child node */
} SmOccluderNode_t;

/* SmOccluder_t */
typedef struct SmOccluder_s {
    SmCasterTri_t *casterTri;    /* [0]  source caster triangle pointer */
    float          area;         /* [4]  projected area for sort */
    char           active;       /* [8]  active/valid flag (cleared during clipping) */
    winding_t     *polygon;      /* [12] occluder winding */
    float          sidePlanes[4][4]; /* [16] side planes (up to 4 planes, nx/ny/nz/dist) */
} SmOccluder_t;


/* --------------- Lightmap structures --------------- */

/* LmFreeBlock_t */
typedef struct LmFreeBlock_s {
    int                   lightmapIdx; /* [0]  lightmap index */
    int                   x;           /* [4]  X position in lightmap */
    int                   y;           /* [8]  Y position in lightmap */
    int                   width;       /* [12] block width */
    int                   height;      /* [16] block height */
    struct LmFreeBlock_s *next;        /* [20] next in free list */
    struct LmFreeBlock_s *prev;        /* [24] prev in free list */
} LmFreeBlock_t;

/* LmAllowedNode_t */
typedef struct LmAllowedNode_s {
    struct LmAllowedNode_s *next;    /* [0] next node in list */
    int                     lmapIdx; /* [4] lightmap index */
} LmAllowedNode_t;


/* --------------- Vis structures --------------- */

/* passage_t */


/* --------------- Command-line types --------------- */

/* OptionEntry_t */
typedef struct OptionEntry_s {
    const char    *name;        /* [0] option name string */
    const char    *description; /* [4] help description */
    OptionHandler  handler;     /* [8] handler function pointer */
} OptionEntry_t;

/* --------------- Assert macros --------------- */


int MyAssertHandler(const char *expr, const char *file, int line, int type, int skip);

/* the handler answers 0 = break into the debugger, 2 = ignore this assert from now on */
#define ASSERT_IMPL( expr, msg, type ) \
    { static char s_assertDisable = 0; \
    if ( !( expr ) && !s_assertDisable ) { \
        switch ( MyAssertHandler( msg, __FILE__, __LINE__, type, 1 ) ) { \
        case 0: DebugBreak(); break; \
        case 2: s_assertDisable = 1; break; \
        } \
    } }
#define ASSERT_VAR_IMPL( expr, var, fmt, type ) ASSERT_IMPL( expr, va( "%s\n\t(" #var ") = " fmt, "(" #expr ")", var ), type )

/* Fatal: the caller cannot go on. Msg adds a text, Var adds the value of one variable */
#define Assert( expr )                     ASSERT_IMPL( expr, #expr, 0 )
#define AssertFatal( expr )                ASSERT_IMPL( expr, #expr, 1 )
#define AssertMsg( expr, msg )             ASSERT_IMPL( expr, va( "%s\n\t%s", #expr, msg ), 0 )
#define AssertFatalMsg( expr, msg )        ASSERT_IMPL( expr, va( "%s\n\t%s", #expr, msg ), 1 )
#define AssertVar( expr, var, fmt )        ASSERT_VAR_IMPL( expr, var, fmt, 0 )
#define AssertFatalVar( expr, var, fmt )   ASSERT_VAR_IMPL( expr, var, fmt, 1 )
#define AssertFailFatal( msg )             ASSERT_IMPL( g_assertsDisabled, msg, 1 )


/* --------------- Vector and math macros --------------- */

/* The com_math.h vector functions are inline functions in the retail source. C++ files get the real header;
   C files get the same functions below. */
/* q3map2 vector macros */
#define Vector4Copy(a,b)      ((b)[0]=(a)[0],(b)[1]=(a)[1],(b)[2]=(a)[2],(b)[3]=(a)[3])


/* --------------- Byte-swap declarations --------------- */

/*
 * Byte-swap function pointer setup.
 * Sets real swap functions (ShortSwap, LongSwap, etc.) for big-endian mode.
 * Opposite of Swap_Init which sets identity (no-op) functions.
 */
int ShortSwap(short l);
short ShortNoSwap(short l);
int LongNoSwap(int l);
unsigned long long Long64Swap(long long l);
double                FloatSwap(int f);
int                   LongSwapUnsigned(unsigned int l);
extern int         (*_BigLong)(int);
				   
void Swap_Init(void);
void Swap_InitBigEndian(void);


/* --------------- D3DX declarations --------------- */

/* D3DX functions — dynamically loaded from d3dx9_27.dll */

int __stdcall D3DXOptimizeFaces(const void* meshData, unsigned int faceCount, unsigned int vertexCount, int adjacency, unsigned int* faceRemap);
int __stdcall D3DXOptimizeVertices(const void* meshData, unsigned int faceCount, unsigned int vertexCount, int adjacency, unsigned int* vertexRemap);


/* --------------- Accessor macros --------------- */

#define DRAW_VERT(idx)       (triGlob.verts[(idx)])
#define MAP_PLANE(idx)       (&mapplanes[(idx)])

/* Global variable aliases */
#define mapMins            map_mins[0]
#define mapMins_y          map_mins[1]
#define mapMins_z          map_mins[2]
#define mapMaxs            map_maxs[0]
#define mapMaxs_y          map_maxs[1]
#define mapMaxs_z          map_maxs[2]

/* Tris callback type */
typedef int (*MergeCallback_t)(TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxElemSize, TriSurf_t *baseSurf, IntWinding_t *baseWinding, int flags);

/* Dvar flags */

/* Tessellation constants */
#define MAX_TRI_SUBGROUPS       0x10000
#define MAX_TRIS_PER_GROUP      32
#define GROUP_OVERLAP_TOLERANCE 128.0f
#define TESS_CELL_SHADOW        -2


/* --------------- Prototypes --------------- */


/* Aabbtree.c */
int AabbBuildTree(AabbTreeBuilder_t *builder);

/* Bsp.c */
void OnlyEnts(void);
void ProcessWorldModel(void);
void ProcessSubModel(void);
void ProcessModels(void);
void Com_Error(int errorLevel, char *Format, ...);
void Bspinfo(int argc, const char **argv);
float ParseSmoothAngle(char *String, const char *optionName);
void BSP_SetTargetPlatform();
int Opt_OnlyEnts();
int Opt_Verbose();
int Opt_VerboseEntities();
int Opt_NoWater();
int Opt_NoCurves();
int Opt_NoDetail();
int Opt_FullDetail();
int Opt_NoSubdivide();
int Opt_LeakTest();
int Opt_ExpandPlayer();
int Opt_ExpandBullet();
int Opt_DebugPortals();
int Opt_NoReorderTris();
int Opt_PcToXenon();
int Opt_XenonToPc();
int main(int argc, const char **argv, const char **envp);
int Opt_loadFrom(int argc, char **argv);
int Opt_blockSize(int argc, char **argv);
int Opt_sampleScale(int argc, char **argv);
int Opt_brushSmoothAngle(int argc, char **argv);
int Opt_curveSmoothAngle(int argc, char **argv);
int Opt_terrainSmoothAngle(int argc, char **argv);
int Opt_subdivisions(int argc, char **argv);
int Opt_brushMethod(int argc, char **argv);
void ProcessCoronaLights();
int BeginBSPFile();

/* Brush.c */
int CountBrushList(bspbrush_t *brushes);
bspbrush_t *AllocBrush(int maxSides);
void FreeBrush(bspbrush_t *brush);
void FreeBrushList(bspbrush_t *brushList);
bspbrush_t *CopyBrush(bspbrush_t *srcBrush);
bspbrush_t *CopyCollisionBrush(bspbrush_t *srcBrush);
int BoundBrush(bspbrush_t *brush);
float BrushVolume(bspbrush_t *brush);
int WriteBspBrushMap(char *name, bspbrush_t *list);
tree_t *AllocTree();
node_t *AllocNode();
int WindingIsTiny(winding_t *w);
int WindingIsHuge(winding_t *winding);
void SetGridDivisionPoints(float *mins, float *maxs);
void TJunc_Init(int auxElemSize);
void TJunc_ProcessBrushList(TriSurf_t *brushList);
void TJunc_ProcessSurface(TriSurf_t *surf);
void TjuncFixSurfaceEdges(TriSurf_t *ts);
void TjuncFixAll(float *boundsMin, float *boundsMax);
void TjuncFixFaces(intptr_t *surfArray, int surfCount, TriSurf_t *extraSurf);
void TesselateWinding(TriSurf_t *surf, int cellIndex, int cullGroupIndex, void (*triCallback)(TriSurf_t *, int, int, int, int, int));
TriSurfProps_t *EmitShadowcasterTriSurface(winding_t *winding);
extern int g_assertsDisabled;
int BrushMostlyOnSide(bspbrush_t *brush, float *plane);
void SplitBrush(bspbrush_t *brush, int planeIdx, bspbrush_t **frontBrush, bspbrush_t **backBrush);
int TestBrushAgainstPlane(bspbrush_t *brush, float *normal, float dist, float epsilon);
int AddBrushPoint(bspbrush_t *brush, float capsuleRad, float capsuleHalf, int *planeIndices, float *point, int pointCount);
int AddBrushPointCapsule(bspbrush_t *brush, float capsRadius, float capsHeight, int *planeIndices, float *point, int numPoints);
int BrushToPoints(bspbrush_t *brush, side_t *sides, int numSides, float capsuleRadius, float capsuleHalfHeight, int checkBevel, int (*addPointFn)(bspbrush_t *, float, float, int *, float *, int));
int CreateBrushWindings(bspbrush_t *brush);
void FilterDetailBrushesIntoTree(entity_t *entity, tree_t *tree);
void FilterStructuralBrushesIntoTree(entity_t *entity, tree_t *tree);
int RemoveRedundantBrushPlanes(bspbrush_t *brush, bspbrush_t **neighbors, int numNeighbors, float capsRadius, float capsHeight, char passIndex, char *redundancyFlags);
void AddBrushNeighborBevels(entity_t *entity, tree_t *tree);

/* Collision.c */
CollisionTri_t *CM_AllocCollisionTri();
void CM_PartitionTris(void);
int CM_CompareTrisByMaterial(const void *va, const void *vb);
void CM_SortTrisByPartition(CollisionTri_t *tris, int triCount);
void CM_GetAxisSortOrder(float *extents, int *order);
void CM_ForEachPartitionGroup(void (*callback)(CollisionTri_t *, int));
int CM_ComparePartitionId(const void *va, const void *vb);
int CM_FilterWindingIntoTree(winding_t *front, int partitionId, node_t *node);
void CM_BuildTriWindings(node_t *tree);
int CM_ComparePartitions(const void *elem1, const void *elem2);
void CM_BuildLeafCollision(node_t *leaf);
void CM_BuildNodeCollision_r(node_t *node);
void CM_EmitCollisionVerts();
void CM_EmitCollisionEdges();
void CM_EmitCollisionPartitions();
void CM_EmitCollision();
void CollisionBegin();
void CollisionAddPatchTris(mapDrawSurface_t *ds);
void CollisionComputePartitionBounds(CollisionTri_t *tris, int triCount, float *mins, float *maxs);
void CM_BuildCollisionTreeSplitRecursive(CollisionTri_t *triArray, int triCount);
void CM_BuildCollisionTreeLeaf(CollisionTri_t *triArray, int triCount);
void CM_BuildCollisionTree();
void EmitLeafBrushes(entity_t *model, tree_t *tree);

/* Common/bspfile.c */
int HandlePlatformOption(int argc, char **argv);
void LoadBSPFile(char *source);
void WriteBSPFile(const char *lpFileName, int swapFlag);
epair_t *ParseEpair(char *Str, char **parsePos);
int ParseEntities();
int UnparseEntities();
void UnparseEntitiesWithOrigins(void);
char *SetKeyValue(entity_t *entity, const char *key, const char *value);
const char *ValueForKey(entity_t *entity, const char *key);
double FloatForKey(entity_t *entityPtr, const char *keyName);
float *GetVectorForKey(entity_t *entity, const char *key, float *outVector);
void LoadAndWriteBSPFile(char *inputPath, const char *lpFileName, int swapFlag);
int SetBSPFileExtensions(const char *root);
int PrintBSPFileSizes(int totalSize);

/* Common/polylib.c */
winding_t *AllocWinding(int numPoints);
void FreeWinding(winding_t *w);
winding_t *CopyWinding(winding_t *w);
winding_t *ReverseWinding(winding_t *w);
void ChopWindingInPlace(winding_t **inout, float *normal, float dist, float epsilon);
void WindingPlaneDistExtent(winding_t *w, float *normal, float dist, float *outMinDist, float *outMaxDist);
int WindingOnPlaneSide(winding_t *w, float *normal, float dist);
int WindingIsOnPlane(winding_t *w, float *normal, float dist, float epsilon);
winding_t *ChopWinding(winding_t *in, float *normal, float dist);
void AddWindingToConvexHull(winding_t *w, winding_t **hull, float *normal);
void CheckWindingInPlane(winding_t *w, float *normal, float dist);
int ColinearEdge(float *pointA, float *pointB, float *lineEnd, float tolerance);
int CheckPointsAgainstPlane(vec3_t *points, int numPoints, float *normal, float dist, float epsilon);
int CheckPointsAgainstPlaneReversed(vec3_t *points, int numPoints, float *normal, float dist, float epsilon);
int CheckWindingSeparation(winding_t *w, winding_t *testW, float *normal, float epsilon);
int CoplanarWindingsDisjoint(winding_t *w1, winding_t *w2, float *normal, float epsilon);
int CheckWindingContainment(winding_t *outer, winding_t *inner, float *normal, float epsilon);
float WindingLargestTriangleArea(winding_t *w, float *planeNormal, int *outIdx0, int *outIdx1, int *outIdx2);
void RemoveDuplicatePoints(winding_t *w, float epsilon);
int RemoveColinearPoints(winding_t *w);
void WindingPlane(winding_t *w, float *normal, float *dist);
int WindingPlaneAverage(int numPoints, float *points, float *normal, float *dist);
double WindingArea(winding_t *w);
float WindingAreaWithKnownNormal(winding_t *w, float *normal);
void WindingBounds(winding_t *w, float *mins, float *maxs);
void WindingCenter(winding_t *w, float *center);
winding_t *BaseWindingForPlane(float *normal, float dist);

/* ClipWindingEpsilon — clips a winding against a plane, producing front and back pieces */
void ClipWindingEpsilon(winding_t *in, float *normal, float planeDist, float epsilon, winding_t **front, winding_t **back, int keepOnPlane);
void CheckWinding(winding_t *w);

/* Common/targetplatform.c */
const PlatformEntry_t *GetPlatformById(int platformId);
int SetTargetPlatformByName(char *cmdlineSwitch);
int ValidatePlatformSet(void);

float Q_round(float x);

/* Common/texturevecs.c */

/* Common/texturevecs.c */
void BuildTextureVecs(const vec3_t normal, const vec2_t scale, const vec2_t shift, float rotate, float skew, vec4_t *texVecs);

/* Facebsp.c */
int FloatCompare(const void *va, const void *vb);
bspface_t *MakeStructuralBspFaceList(bspbrush_t *brushList);
bspface_t *MakeVisibleBspFaceList(bspbrush_t *brushList);
tree_t *FaceBSP(bspface_t *windingList);

/* Leakfile.c */
int FloodLeakPath_r(node_t *node, node_t *targetNode, int floodDist);

/* Libs/cmdlib.c */
int Q_filelength(FILE *f);
int LoadFile(const char *filename, void **bufferptr);
void DefaultExtension(char *path, char *extension);
void ExtractFileName(const char *path, char *dest);
double I_FloatTime(void);
void StripExtension(char *path);
char *ExpandArg(const char *path);

/* Lightmaps.c */
int AllocLMBlock(int w, int h, int *outLightmap, int *outX, int *outY, int *outRotated);
int LightmapTexelSize(float minUV, float maxUV);
void PrepareGroupLightmapUVs(LightmapGroup_t *group);
int CompareMaterialGroupsByArea(const void *va, const void *vb);
void AllocateLightmaps(entity_t *entity);

/* Map.c */
void Map_BeginParseSession(char *mapFilePath);
void Map_EndParseSession(void);
void ParseMapFile(char *filename, char *filenameCopy, char *fileData, const orientation_t *orient, float brushScale, int parentPrefab);
void LoadMapFile(char *filename);
void SetBrushContents(bspbrush_t *b);
int RemoveDuplicateBrushPlanes(bspbrush_t *b);
void MoveBrushesToWorld(entity_t *ent, int parentEntity);
int CreateNewFloatPlane(float *normal, float dist);
int FindFloatPlane(float *normal, float dist);
void AddEdgeBevels();
void AddBrushBevels();
void AdjustBrushesForOrigin(entity_t *ent);
int ParseCollMapEntity(const char *modelName, const char **parsePtr, float *origin, float *angles, float modelScale);
void ProcessMiscModels();
int ParseVehicleCollMap(const char **parsePtr, const char *vehicleName);
void ProcessScriptVehicles();
void TestExpandBrushes(void);
int ParseFlagTokens(const char **parsePtr, const char *keyword, const ContentFlag_t *flagTable);
int ParseContentsFlags(const char **parsePtr);
int ParseToolFlags(const char **parsePtr);

/* Materials.c */
shaderInfo_t *LoadMaterial(const char *materialName);
shaderInfo_t *FindMaterialInCache(const char *materialName);

/* Mesh.c */
void LerpDrawVert(MeshVert_t *a, MeshVert_t *b, MeshVert_t *out);
void FreeMesh(void *mesh);
mesh_t *CopyMesh(mesh_t *src);
void PutMeshOnCurve(mesh_t mesh);
mesh_t *RemoveLinearMeshColumnsRows(mesh_t *inMesh, int *widthTable, int *heightTable);
void LerpDrawVertAmount(MeshVert_t *a, MeshVert_t *b, float amount, MeshVert_t *out);
mesh_t *SubdivideMeshQuads(mesh_t *mesh, float subdivSize, int maxsize, int *widthTable, int *heightTable, int *widthArr, int *heightArr);
void MakeMeshNormals(mesh_t *mesh);
int GuessPatchPlane(mesh_t *mesh, float *plane);
mesh_t *SubdivideMesh(mesh_t inMesh, float maxError, float minLength, int *widthTable, int *heightTable);

/* Patch.c */
mapDrawSurface_t *DrawSurfaceForMesh(Patch_t *patch);
void GrowGroup_r(int patchIdx, int patchCount, unsigned char *bordering, char *group);
void PatchMapDrawSurfs(entity_t *entity);
void ParsePatch(const char **parsePtr, int patchType, const orientation_t *orient, float brushScale, const char *mapName);
int ComparePatchSurfaces(const void *elemA, const void *elemB);
mapDrawSurface_t *DrawSurfaceForTerrain(TerrainNode_t *terrain);
void EmitTerrainGroup(entity_t *entity, Patch_t **meshList, int meshCount);
void ProcessEntityPatches(entity_t *entity);

/* Portals.c */
portal_t *AllocPortal(void);
void FreePortal(portal_t *p);
int Portal_Passable(portal_t *portal);
void AddPortalToNodes(portal_t *portal, node_t *frontNode, node_t *backNode);
void RemovePortalFromNode(portal_t *portal, node_t *node);
void MakeHeadnodePortals(tree_t *tree);
void CalcNodeBounds(node_t *node);
void FloodPortals_r(node_t *node, int dist);
void FloodAreas_r(node_t *node);
void FindAreas_r(node_t *node);
void CheckAreas_r(node_t *node);
void FloodAreas(tree_t *tree);
void FillOutside_r(node_t *node);
void FillOutside(node_t *tree);
void AssignPortalFace(portal_t *portal, winding_t *brushFace, bspbrush_t *portalBrush, side_t *portalFace);
void AssignPortalBrushSide_r(side_t *face, bspbrush_t *brush, float (*sidePlanes)[4], node_t *node, tree_t *tree);
void InitNodeCells_r(node_t *node);
void FloodOutsideCells_r(node_t *node);
void FloodCell_r(node_t *node, int depth, tree_t *tree);
void AssignBspCells(node_t *node, tree_t *tree);
void IgnoreSameCellPortals_r(node_t *node);
void AddLeafCellPortals_r(node_t *node);
void EmitOccluders(entity_t *entityData);
int LeafBoundaryPlaneOrientation(int planeIdx, node_t *node, float epsilon);
void EmitCellPortals(void);
void EmitCellPortalsAndOccluders(entity_t *entityData, node_t *node);
void RemapPortalPlanes(int *planeMap);
void RemapOccluderPlanes(int *planeMap);
int PropagateCellNum_r(node_t *node);
/* static in portals.c: WriteBrushFace */
/* static in portals.c: WritePortalBrush */
void WritePortalBrushes_r(node_t *node, FILE *file);
void PortalizeWorld(bspbrush_t *brushList, tree_t *tree, int skipBuild);
winding_t *BaseWindingForNode(node_t *node);
void MakeNodePortal(node_t *node);
void SplitNodePortals(node_t *node);
void MakeTreePortals_r(node_t *node);
void MakeTreePortals(tree_t *tree);
int PlaceOccupant(node_t *headnode, float *origin, entity_t *occupant);
int FloodEntities(tree_t *tree);
int WriteFloat(FILE *file, float value);
void WriteFaceFile_r(node_t *node);
void NumberLeafs_r(node_t *node);
void NumberClusters(tree_t *tree);
void WritePortalFile_r(node_t *node);
int WritePortalFile(tree_t *tree);

/* Shadows.c */
ShadowAabb_t *AllocShadowAABB(void);
int ShadowPartitionCompareMaxs(ShadowPartition_t **lhs, ShadowPartition_t **rhs);
int ShadowPartitionCompareMins(ShadowPartition_t **lhs, ShadowPartition_t **rhs);
char SplitShadowPartition(int numPartitions, int totalVerts, int partitionId, int axis);
int ShadowClusterCompareSize(int *lhs, int *rhs);
void BuildShadowClusters(int numPartitions);
int ShadowTriPartitionCompare(int *lhs, int *rhs);
int PartitionShadowTris_r(int targetPartition, int sourcePartition, int numTris, int uniqueCount);
int ShadowTriSortCompare(ShadowTri_t *lhs, ShadowTri_t *rhs);
void CreateShadowAabbLeaves(AabbTreeBuilder_t *builder, int firstTriIndex, int nodeCount);
void BuildShadowAabbTrees(void);
ShadowAabb_t *FindSmallestEnclosingAabb(ShadowAabb_t *aabb, ShadowAabb_t *searchList, ShadowAabb_t *best, float *bestVolume);
void EmitSharedShadowIndices(ShadowAabb_t *aabb, DiskShadowAabb_t *disk);
int ShouldCastShadow(shaderInfo_t *si);
void AddShadowTri(int usage, float *v0, float *v1, float *v2);
void EmitShadowTriIndices(float *triVerts);
int ChooseSplitAxes(float *mins, float *maxs, int *splitAxis);
void PartitionShadowVerts(int numPartitions, int vertCount, int partitionId, float *mins, float *maxs);
void SortAndRemapShadowVerts(int numPartitions);
void BuildShadowPartitions(void);
void ChopConcaveCasterWindings();

/* Shadows_midpoint.c */
void ShadowMid_Shutdown(void);
void ShadowMid_FindMinimalCastingTris(void);
void BuildMidpointShadowCasters(tree_t *visGroups);
void ShadowMid_ClipWindingByOccluders_r(winding_t *winding, int groupId, void (*acceptCallback)(winding_t *), void (*rejectCallback)(winding_t *), int startIndex);
int ShadowMid_CompareOccluderEntries(SmOccluder_t *lhs, SmOccluder_t *rhs);
void ShadowMid_FixTJunctions(void);
void ShadowMid_SimplifyConcaveHoles(void);
int ShadowMid_PlugNotchesInWinding(TriSurf_t **_unused, IntWinding_t **neighbors, int neighborCount, int *auxStride, IntWinding_t *baseWinding);
char ShadowMid_WindingBehindPlane(TriSurf_t *tsA, TriSurf_t *tsB);
char ShadowMid_IsConvex(TriSurf_t *ts);
void ShadowMid_TriangulateConcaveCasters(void);
void ShadowMid_SortShadowTris(void);
void ShadowMid_SnapAndMergeVerts();
char ShadowMid_AlwaysAccept();
void SM_BuildProjectionMatrix(void);
SmAuxVert_t *SM_AllocProjectedPoints(winding_t *winding);
int *SM_ProjectWindingThroughOccluders(winding_t *winding);
void SM_ProjectWindingThroughOccluders_r(winding_t *winding);
char SM_CanMergeSurfaces(TriSurf_t *tsA, TriSurf_t *tsB);
void SM_InterpolateVert(float *from, float *to, double frac, float *result);
int SM_MergeSurfacesCallback(TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxStride, TriSurf_t *baseSurf, IntWinding_t *baseWinding, int flags);
int SM_PlugNotchesCallback(TriSurf_t **surfArray, IntWinding_t **neighbors, int count, int auxStride, TriSurf_t *baseSurf, IntWinding_t *baseWinding, int flags);
void MergeShadowCasters(tree_t *visGroups);
void PlugShadowCasterNotches(void);

/* Surface.c */
mapDrawSurface_t *AllocDrawSurf(void);
FILE *OpenDebugFile(void);
void CloseDebugFile(void);
void WriteDebugSurfaceToFile(TerrainNode_t *tn);
void ClipSideIntoTree_r(winding_t *winding, side_t *side, node_t *node);
mapDrawSurface_t *DrawSurfaceForSide(bspbrush_t *brush, side_t *side, winding_t *winding);
void WriteDebugWindingToFile(side_t *side, winding_t *winding);
void SubdivideDrawSurf(mapDrawSurface_t *ds, winding_t *winding, float subdivisions);
winding_t *WindingFromDrawSurf(mapDrawSurface_t *surf);
void SubdivideDrawSurfs(entity_t *entity, tree_t *tree);

/* Threads.c */
void ThreadSetDefault(void);
void ThreadLock(void);
void ThreadUnlock(void);
void RunThreadsOn(int workcnt, int showpacifier, void (*func)(int));
int GetThreadWork(void);
void ThreadWorkerFunction(int threadnum);
void RunThreadsOnIndividual(int workcnt, int showpacifier, void (*func)(int));

/* Tree.c */
void FreeTreePortals_r(node_t *node);
void FreeTree_r(node_t *node);
void FreeTree(tree_t *tree);
void PrintTree_r(node_t *node, int depth);

/* Tris.c */
void MergeTriGroups(TriRecord_t *triRecs, int triCount, int firstGroup, int secondGroup, float *mins, float *maxs, float *extents, TriGroup_t *groups, int groupCount);
int GroupTriSurfsIntoSubgroups(TriRecord_t *records, int numTris, int groupCount);
void EmitDrawSurfaces(entity_t *entity, tree_t *tree);
int GetTrisTransientMode();
void SetTrisTransientMode(int mode, int preserveSurfaces);
void FreeVerts(WindingAuxPair_t *verts);
void CopyVerts(WindingAuxPair_t *from, int auxElemSize, WindingAuxPair_t *dest);
void NullLerpAuxDataCallback(float *from, float *to, double frac, float *result);
int GetTrisCount();
int ForEachSurf(void (*callback)(TriSurf_t *, bool), TriSurf_t *targetSurf);
void UnlinkAndFreeSurf(TriSurf_t *ts, TriSurf_t **listHead);
int FreeTriSurf(TriSurf_t *ts);
void FreeAllTriSurfs(void);
char TriSurfPropsGroupable(TriSurfProps_t *s1, TriSurfProps_t *s2, winding_t *testPoints);
char TriSurfGroupableCallback(intptr_t entry1, intptr_t entry2);
int EmitTriSurface_r(winding_t *winding, TriSurfProps_t *props, node_t *node);
void TrisResetMergeLists();
bool TrisCanCoalesceWindings(TriSurf_t *surf1, TriSurf_t *surf2);
int TrisComputeWindingBounds();
void TrisSetupTJunctionKDTree();
void TrisSnapWindingToVertices(int *indexMap);
void TrisTimerCheck(void);
int CompareVertsByIndexMap(int *a1, int *a2);
void SmoothVertexNormals(int *indexMap);
int CompareTrisByMaterialAndVertexIndices(int *a1, int *a2);
int CompareTrisByGroupId(int *tri0, int *tri1);
int CompareSortedTriIndices(intptr_t *tri0, intptr_t *tri1);
int GroupAdjacentTris(TriRecord_t *records, int count, int *indexMap);
void MarkCullGroupCells_r(winding_t *winding, float *side, TriRecord_t *sideData, node_t *node);
/* EmitDrawVert is static in tris.cpp */
char GroupTriangles(TriSoup_t *ts);
char SplitSoupOnAxis(TriSoup_t *ts, int axis, float splitValue);
void BuildTriSoupAABBTree(DiskGfxAabbTree *treeBase);
int Tris_ReorderSortCompare(intptr_t *entry0, intptr_t *entry1);
void Tris_ReorderDrawVerts();
void ValidateTriSurfLmapCoords(winding_t *winding, TriSurfProps_t *material);
TriSurf_t *AllocTriSurf(winding_t *winding, void *auxData, int flags, TriSurfProps_t *material);
TriSurf_t *CopyTriSurf(TriSurf_t *src);
TriSurf_t *PrependTriSurf(winding_t *winding, void *auxData, int flags, TriSurfProps_t *material, TriSurf_t **listHead);
TriSurf_t *InsertTriSurfAfter(winding_t *winding, void *auxData, int flags, TriSurfProps_t *material, TriSurf_t *tsAfter);
void EmitPatchSurface(int *Block, TriSurfProps_t *material, node_t *bspNode);
void TriangulateSurf(TriSurf_t *ts, int vertIdx0, int vertIdx1, int vertIdx2, int drawOrder, int triFlags);
void Tris_FindPatchWindings(mapDrawSurface_t *drawSurf, tree_t *bspTree);
int Tris_SortWindingsComparatorPass( TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int epsilon );
void ClipTriWinding(WindingAuxPair_t *windingPair, int auxDataSize, float *normal, float dist, float epsilon, WindingAuxPair_t *frontOut, WindingAuxPair_t *backOut);
void Tris_FixTJunctions(tree_t *bspTree);

/* Tris_coalesce.c */
int CoalesceTreeSearch(CoalesceBspNode_t *node, float *mins, float *maxs, int (*callback)(CoalesceBspNode_t *, TriSurf_t *), TriSurf_t *userData);
int CoalesceLeafRemove(CoalesceBspNode_t *leafNode, TriSurf_t *surfPtr);
int CoalesceLeafInsert(CoalesceBspNode_t *leafNode, TriSurf_t *surfPtr);
int CollectCoalesceLeaves(uintptr_t surfProps, intptr_t *outArray, int propsCount, winding_t *testPoints);
CoalesceNode_t *BuildCoalesceChain(intptr_t *array, int count);
void FreeCoalesceTree(CoalesceBspNode_t *node);
CoalesceBspNode_t *BuildCoalesceBspNode(float *mins, float *maxs, CoalesceSurfListNode_t *surfList, int surfCount);
CoalesceBspNode_t *BuildCoalesceBspTree(TriSurf_t **listHead);
int FindAndMergeSurfInLeaf(CoalesceBspNode_t *leafNode, TriSurf_t *targetSurf);
void CoalesceVisGroup(TriSurf_t **listHead);

/* Tris_gridtree.c */
GridTreeNode_t *GridTree_FindNode(float *mins, float *maxs);
TriSurf_t *GridTree_Insert(TriSurf_t *ts);
void GridTree_Remove(TriSurf_t *ts);
void GridTree_ForEach_r(float *queryMins, float *queryMaxs, int nodeIdx, int depth, void (*callback)(TriSurf_t *));
void GridTree_ForEach(float *queryMins, float *queryMaxs, void (*callback)(TriSurf_t *));
int GridTree_CountIntersecting_r(float *queryMins, float *queryMaxs, int nodeIdx, int depth, int maxCount);
int GridTree_CountIntersecting(float *queryMins, float *queryMaxs, int maxCount);
GridTreeNode_t *GridTree_Init();
void GridTree_Shutdown();

/* Tris_mergeconcave.c */
IntWinding_t *AllocIntWinding(int ptCount, int auxElemSize);
void FreeIntWinding(IntWinding_t *w);
void IntWindingToWinding(IntWinding_t *intWinding, WindingAuxPair_t *out);
void FreeMergeVertMap();
signed int AddWindingWithoutOverlap_r(int startIdx, int surfCount, int prevSurfCount, WindingAuxPair_t *windingPair, int windingBase, TriSurfProps_t *props);
int CompareSurfaces(const void *surfA, const void *surfB);
int FindSharedEdge(IntWinding_t *windingA, IntWinding_t *windingB, int *outStartA, int *outStartB);
void MergeConcave_AddSurf( TriSurf_t *ts, TriSurf_t **listHead );
void MergeCheckGroupCallback(TriSurf_t *ts);
void MergeMarkGroupCallback(TriSurf_t *ts);
size_t MergeConcave_PropagateGroup(TriSurf_t *seedSurf);
char MergeConcave_BuildGridTree(TriSurf_t *surfList, float *worldMins, float *worldMaxs);
void MergeSurfaces_Init(int maxSurfs, int (*groupableCallback)(TriSurf_t *, TriSurf_t *), MergeCallback_t mergeCallback);
void MergeSurfaces_Shutdown();
bool WindingEdgesIntersect(float *p1, float *p2, float *p3, float *p4, int axisU, int axisV);
bool WindingHasCrossingEdge(winding_t *w, float *edgeStart, float *edgeEnd, int axisU, int axisV);
void MergeHoles(TriSurf_t *ts, char dbg);
int RemoveDuplicateIndices(int numPts, int *indices, char *auxData, int auxElemSize);
void RemoveSharedBoundaryPoints(IntWinding_t *w0, int auxElemSize, int startIdx, int dupCount);
IntWinding_t *SpliceWindingsAtSharedEdge(IntWinding_t *w0, IntWinding_t *w1, int auxElemSize, int unused4, int unused5, int startA, int startB, int dupCount);
void MergeVisGroupList(TriSurf_t **visGroupList, float *worldMins, float *worldMaxs, tree_t *bspHead, MergeCallback_t mergeCallback);
void PlugNotchesInList(TriSurf_t **surfList, float *worldMins, float *worldMaxs, char (*isNotchCallback)(TriSurf_t *), MergeCallback_t mergeCallback);
void FreeSurface(void *surf);

/* Tris_mergeverts.c */
int *BuildMergeMap(float *baseVert, int coordCount, unsigned int vertStride, int vertCount, float epsilon);
void ApplyMergeMap(float *baseVert, int vertStride, int vertCount, int startIndex, int *indexMap);
int RemoveLoops(int ptCount, int *indices, intptr_t auxData, int auxElemSize, int *loopStarts, int *loopLengths, int loopCount);
int SnapAndMergeWinding(int firstVert, int ptCount, int *indexMap, int *outIndices, char *auxData, int auxElemSize);

/* Tris_tesselate.c */
TriSurf_t *TrisLoadWindingBin();

void TesselateClipEar(TriSurf_t *ts, int cellIndex, int cullGroupIndex, int axisX, int axisY, void (*triCallback)(TriSurf_t *, int, int, int, int, int));
void TrisTestWindingBin();
void TesselateInsertVertices(char *splitPoints, int numSplits, winding_t **w, winding_t **wOrig, void **auxData, int auxElemSize);

/* Tris_tjunc.c */
int TjuncReset();
void TJunc_SetBounds(float *boundsMin, float *boundsMax);
void TJunc_SetSnapTolerance(float tolerance);
char TJunc_SetCreateNonAxial(char enabled);
void TJunc_AddEdgeLine(float *vertA, float *vertB, const void *auxDataA, const void *auxDataB, int hashAxis, float tolerance);
void FixSurfaceJunctions(WindingAuxPair_t *verts, int auxElemSize, float *surfPlane);

/* Universal/assertive.c */

/* Universal/com_files.c */
char *ExpandPath(const char *path);
void CreatePathFromMaps(const char *path);
void FS_Startup_Simple(void);
void ReplacePathComponent(char *path, const char *oldName, const char *newName);
void FS_FreeFile(void* buffer);
int FS_ReadFile(const char* qpath, void** buffer);
void InitFilesystem(const char *installDir, const char *game, const char *baseGame);

/* Universal/com_math.c */
#ifndef __cplusplus
void ClearBounds(vec3_t mins, vec3_t maxs);
#endif
void AddPointToBounds(const vec3_t v, vec3_t mins, vec3_t maxs);
#ifndef __cplusplus
int BoxOnPlaneSide(float *emins, float *emaxs, struct cplane_s *plane);
#endif
int VecNCompareCustomEpsilon(const float *v0, const float *v1, float epsilon, int coordCount);
void Vec3Cross(const vec3_t v0, const vec3_t v1, vec3_t cross);
float Vec3Normalize(float *vec);
#ifndef __cplusplus
vec_t Vec2Normalize(vec3_t v);
#endif
void AngleVectors(const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up);
#ifndef __cplusplus
#endif
void PerpendicularVector(const vec3_t src, vec3_t dst);
void ProjectPointOntoLine(const vec3_t point, const vec3_t start, const vec3_t end, vec3_t out);
#ifndef __cplusplus
#endif
#ifndef __cplusplus
void ClearBounds2D(vec2_t mins, vec2_t maxs);
#endif
void AddPointToBounds2D(const vec2_t v, vec2_t mins, vec2_t maxs);
int PointInBounds(const vec3_t v, const vec3_t mins, const vec3_t maxs);
int BoundsOverlap(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2);
int BoundsOverlapEpsilon(const vec3_t mins1, const vec3_t maxs1, const vec3_t mins2, const vec3_t maxs2, float epsilon);
void ExpandBounds(const vec3_t addedmins, const vec3_t addedmaxs, vec3_t mins, vec3_t maxs);
void AxisCopy(const vec3_t in[3], vec3_t out[3]);
void AnglesToAxis(const vec3_t angles, vec3_t axis[3]);
void AxisToAngles(vec3_t axis[3], vec3_t angles);
int IntersectPlanes(const float **plane, vec3_t xyz);
void SnapPointToIntersectingPlanes(const float **planes, vec3_t xyz, float snapGrid, float snapEpsilon);
void SnapPointToPlanes(const vec4_t *planes, int planeCount, vec3_t xyz, float snapGrid, float snapEpsilon);
int PlaneFromPoints(vec4_t plane, const vec3_t a, const vec3_t b, const vec3_t c);
#ifndef __cplusplus
void SetPlaneSignbits(cplane_t *out);
#endif
float SnapFloatBits(float f, int tolerance, int bits);
#ifndef __cplusplus
#endif
float Vec3Distance(const vec3_t v1, const vec3_t v2);
float Vec3DistanceSq(const vec3_t v1, const vec3_t v2);
int Vec3MajorAxis(const float *dir);
void Vec3ProjectionCoords(const vec3_t normal, int *i, int *j);
#ifndef __cplusplus
vec_t Vec3NormalizeTo(const vec3_t v, vec3_t out);
#endif
void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up);

/* Universal/com_memory.c */

/* Universal/com_shared.c */
void qprintf(const char *format, ...);
void Error(const char *pFormat, ...);
void SetErrorHandler(void (*handler)(const char *, va_list));
void _printf(const char *format, ...);
int Com_Printf(const char *fmt, ...);

/* Universal/dvar.c */

/* Universal/q_parse.c */
void Com_SetSpaceDelimited(qboolean spaceDelimited);
void Com_SetParseNegativeNumbers(qboolean negativeNumbers);
void Com_BeginParseSession(const char *filename);
void Com_EndParseSession(void);
int Com_GetCurrentParseLine(void);
void Com_UngetToken();
char *Com_Parse(const char **data_p);
char *Com_ParseOnLine(const char **data_p);
qboolean Com_MatchToken(const char **buf_p, const char *match, qboolean warning);
float Com_ParseFloatOnLine(const char **buf_p);
int Com_ParseInt(const char **buf_p);
int Com_ParseIntOnLine(const char **buf_p);
void Com_Parse1DMatrix(const char **buf_p, int x, float *m);

/* Universal/q_shared.c */
int LongNoSwap(int l);
char *COM_GetExtension(char *filename);
short LittleShort(short l);
int LittleLong(int l);
int ShortSwap(short l);
short ShortNoSwap(short l);
unsigned long long Long64Swap(long long l);
long long Long64NoSwap(long long l);
double FloatSwap(int f);
int LongSwapUnsigned(unsigned int l);
int I_islower(int c);
int I_strnicmp(const char *s0, const char *s1, int n);
int I_strncmp(const char *s0, const char *s1, int n);
int I_stricmp(const char *s0, const char *s1);
int I_strcmp(const char *s0, const char *s1);
int I_stricmpwild(const char *wild, const char *s);
char *I_strlwr(char *s);
int Com_sprintf(char *dest, size_t size, const char *format, ...);
int CanKeepStringPointer(uintptr_t string);
char *va(const char *format, ...);
char *Info_ValueForKey(const char *s, const char *key);
void Info_RemoveKey(const char *s, const char *key);
void Info_RemoveKey_Big(const char *s, const char *key);
#ifndef __cplusplus
#endif
void TransformPoint(const orientation_t *orFirst, const orientation_t *orSecond, orientation_t *out);
void ScaledOrientationPosToWorldPos(const orientation_t *orient, float scale, const float *pos, float *out);
void ScaledOrientationPlaneToWorldPlane(const orientation_t *orient, float scale, const float *plane, float *out);
void I_strncpyz(char *dest, const char *src, int destsize);
void I_strncat(char *dest, int size, const char *src);

/* Universal/tangentspace.c */
void TangentSpaceGenerate(const TangentSources_t *sources, int vertCount, const unsigned short *indices, int indexCount);

/* Vis.c */
int PComp(const void *a, const void *b);
void SortPortals(void);
int LeafVectorFromPortalVector(byte *portalbits, byte *leafbits);
void ClusterMerge(int leafnum);
void CalcFastVis(void);
void CalcVis(void);
void CalcPHS(void);
void UpdatePortals(void);
void PlaneFromWinding(winding_t *w, float *plane);
int Winding_PlanesConcave(winding_t *w1, winding_t *w2,
							 vec3_t normal1, vec3_t normal2,
							 float dist1, float dist2);
int TryMergeLeaves(int l1num, int l2num);
void MergeLeaves(void);
winding_t *TryMergeWinding(winding_t *f1, winding_t *f2, float *planenormal);
void MergeLeafPortals(void);
void LoadPortals(char *portalFile);
int VisMain(int argc, char **argv);
int CountBits(unsigned char *bits, int numbits);
void CreatePassages(int portalnum);
void PassageMemory(void);
void BasePortalVis (int portalnum);
void RecursiveLeafBitFlow (int leafnum, byte *mightsee, byte *cansee);
void PortalFlow (int portalnum);
void PassagePortalFlow (int portalnum);

/* Win_shared.c */

/* Writebsp.c */
int EmitMaterial(const char *materialName, int surfaceFlags);
void RemapNodePlanes(int *planeMap);
void RemapBrushSidePlanes(int *planeMap);
int BeginModel();
void EmitPlanes();
int EmitCollisionAABBs_r(CmCollideBox_t *nodeList);
int EmitDrawNode_r(node_t *node);
void EndBSPFile();

/* Misc */
void Com_FatalError(const char *Format, va_list c_faceLeafs);
char *GetBSPFileExtension();
char *GetPRTFileExtension();
char *GetPolyFileExtension();
void TrisGenerateAllVertices();


/* --------------- Global variables --------------- */


/* Aabbtree globals */
extern char g_aabbAssert_firstChild;
extern char g_aabbAssert_itemCount;
extern char g_aabbAssert_sideAll;
extern char g_aabbAssert_sideBack;
extern char g_aabbAssert_sideFront;
extern char g_aabbAssert_sideOn;
extern char g_aabbAssert_sideSplit;

/* Assert globals */

/* Bsp lump buffers */
extern DiskGfxAabbTree       daabbtrees[MAX_MAP_AABBTREES];    
extern dbrushside_t           dbrushsides[MAX_MAP_BRUSHSIDES];    
extern dbrush_t               dbrushes[MAX_MAP_BRUSHES];    
extern DiskGfxCell                dcells[MAX_MAP_CELLS];    
extern DiskCollBorder     collisionBorders[MAX_MAP_COLLISION_BORDERS];    
extern DiskCollEdge       collisionEdges[MAX_MAP_COLLISION_EDGES];    
extern DiskCollPartition       collisionParts[MAX_MAP_COLLISION_PARTS];    
extern DiskCollTriangle        collisionTris[MAX_MAP_COLLISION_TRIS];    
extern DiskCollVertex       collisionVerts[MAX_MAP_COLLISION_VERTS];      
extern DiskGfxCullGroup           cullGroups[MAX_MAP_CULLGROUPS];    
extern DiskGfxVertex            diskGfxVertices[MAX_MAP_DRAW_VERTS];    
extern BspDrawVert_t            bspVertices[MAX_MAP_DRAW_VERTS];    
extern DiskLeaf           dleafs[MAX_MAP_LEAFS];     
extern BspLight_t               dlights[MAX_MAP_LIGHTS]; 
extern dmodel_t               dmodels[MAX_MAP_MODELS]; 
extern dnode_t           dnodes[MAX_MAP_NODES];     
extern DiskGfxOccluder            doccluders[MAX_MAP_OCCLUDERS];    
extern dplane_t          dplanes[MAX_MAP_PLANES];      
extern DiskGfxPortal              dportals[MAX_MAP_PORTALS];
extern BspShadowCluster_disk_t  shadowClusters[MAX_MAP_SHADOW_CLUSTERS];              
extern BspShadowSource_t        shadowSources[MAX_MAP_SHADOW_SOURCES];        
extern BspShadowVert_t          shadowVerts[MAX_MAP_SHADOW_VERTS];      
extern DiskTriangleSoup             diskTriangleSoups[MAX_MAP_TRISOUPS];   
extern char                     g_bspSwapPath[MAX_OS_PATH];
extern DiskCollAabbTree      collisionAabbs[MAX_MAP_COLLISION_AABBS];          
extern DiskShadowAabb_t         shadowAabbTrees[MAX_MAP_SHADOW_AABBS];       
extern dmaterial_t              dshaders[MAX_MAP_MATERIALS];  
extern char                     visBytes[MAX_MAP_VISIBILITY]; 
extern char                     g_bspTreeByte0; 
extern int                      cullGroupIndexes[MAX_MAP_CULLGROUPINDEXES]; 
extern int                      dleafbrushes[MAX_MAP_LEAFBRUSHES]; 
extern int                      occluderPlanes[MAX_MAP_OCCLUDER_PLANES]; 
extern short                   shadowIndices[];
extern unsigned short           drawIndexes[MAX_MAP_DRAW_INDEXES]; 
extern short                    occluderIndexes[MAX_MAP_OCCLUDER_INDEXES];
extern DiskGfxOccluderEdge        doccluderEdges[MAX_MAP_OCCLUDER_EDGES];
extern vec3_t                   dportalVerts[MAX_MAP_PORTAL_VERTS]; 

/* Bsp output counts */
extern int numAABBTrees;
extern int numbrushsides;
extern int numbrushes;
extern int numCells;
extern int collisionAabbCount;
extern int collisionBorderCount;
extern int collisionEdgeCount;
extern int collisionPartCount;
extern int collisionTriCount;
extern int collisionVertCount;
extern int numCullGroupIndexes;
extern int numCullGroups;
extern int numDrawIndexes;
extern int diskVertCount;
extern int numDrawVerts;
extern int numleafbrushes;
extern int numleafsurfaces;
extern int numleafs;
extern int numLights;
extern int numShaders;
extern int nummodels;
extern int numnodes;
extern int numOccluderEdges;
extern int numOccluderIndexes;
extern int numOccluderPlanes;
extern int numOccluders;
extern int numplanes;
extern int numPortalVerts;
extern int numPortals;
extern int shadowAabbCount;
extern int shadowClusterCount;
extern int shadowIndexCount;
extern int shadowSourceCount;
extern int shadowVertCount;
extern int numTriangleSurfaces;
extern int numVisBytes;

/* Collision globals */
extern int   g_cmEdgeReuses;

/* Command-line globals */
extern float blockSize;
extern float brushSmoothAngle;
extern float curveSmoothAngle;
extern float sampleScale;
extern float terrainSmoothAngle;
extern int   brushMethod;
extern int   byteswapMode;
extern int   debugPortals;
extern int   fastvis;
extern int   fulldetail;
extern int   leaktest;
extern int   mergevis;
extern int   noCurveBrushes;
extern int   nopassagevis;
extern int   nodetail;
extern int   nosort;
extern int   nosubdivide;
extern int   nowater;
extern int   reorderTris;
extern int   testExpand;
extern int   testlevel;
extern int   verbose;
extern int   verboseentities;

/* Dvar globals */

/* Filesystem globals */


/* vis globals */

/* General globals */


extern char           Str;
extern char           qdir[MAX_OS_PATH];


extern char           tempsource[MAX_OS_PATH];
extern char           name[MAX_OS_PATH];
extern char           source[MAX_OS_PATH];


extern float          position;
extern int          (*addPointFn)(bspbrush_t *, float, float, int *, float *, int);
extern int            c_detail;
extern int            c_faceLeafs;
extern int            bitangentStride;
extern int            count;
extern int            data;
extern int            edgeIdx;
extern int            entity_num;

extern int            entitySourceBrushes;
extern int            c_exactLightmap;
extern int            c_edgebevels;
extern int            c_boxbevels;
extern int            c_structural;
extern int            nummapplanes;
extern int            c_patches;
extern int            onlyents;
extern int            c_removedBrushSides;
extern int            normalStride;
extern int            c_active_brushes;
extern int            numMapDrawSurfs;
extern int            num_entities;
extern int            num_solidfaces;
extern int            numfaces;
extern int            posStride;
extern int            reserved;
extern int            tangentStride;
extern int            uvStride;
extern int            vertIdx;
extern intptr_t       auxData;
extern size_t         numSortShaders;

/* Lightmap globals */
extern int   numLightmaps;

/* Map compilation globals */
extern bspbrush_t           *buildBrush;
extern mapDrawSurface_t         mapDrawSurfs[MAX_MAP_DRAW_SURFS];
extern entity_t          *mapent;
extern entity_t           entities[MAX_MAP_ENTITIES];
extern MatExpandRegion_t  g_matExpandRegion;
extern MatSortEntry_t     surfsOnShader[MAX_MAP_MATERIALS];
extern const OptionEntry_t optionsTable[];
extern plane_t            mapplanes[MAX_MAP_PLANES];
extern plane_t           *planehash[PLANE_HASH_SIZE];
extern PlatformEntry_t   *g_sourcePlatform;
extern PlatformEntry_t   *targetPlatform;
extern char              *g_scriptClassnames[7];
extern unsigned char      cellCullGroupBits[MAX_MAP_CELLS * MAX_MAP_CULLGROUPS / 8];
extern char               inbase[32];
extern float              map_maxs[3];
extern float              map_mins[3];
extern int                c_active_portals;
extern int                c_active_windings;
extern int                c_areas;
extern int                c_floodedleafs;
extern int                c_inside;
extern int                c_outside;
extern int                c_peak_portals;
extern int                c_peak_windings;
extern int                c_removed;
extern int                c_solid;
extern int                c_tinyportals;
extern int                c_winding_allocs;
extern int                c_winding_points;

extern int                map_entity_num;
extern int                c_nodes;
extern int                useOptimizedSplit;

/* Memory globals */


/* Parser globals */

/* Shadow globals */

/* Thread globals */
extern void (*workfunction)(int);
extern int   threaded;
extern int   dispatch;
extern int   oldf;
extern int   pacifier;
extern int   workcount;
extern int   numthreads;

/* Tris globals */

extern void            (*g_lerpAuxDataCallback)(float *from, float *to, double frac, float *result);

/* Tjunction globals */

/* Vis globals */
extern int    leafbytes;
extern int    leaflongs;
extern int    maxArea;
extern int    num_visclusters;
extern int    num_visportals;
extern int    numportals;
extern int    portalclusters;
extern int    saveprt;
extern int    totalvis;
extern int    c_flood;
extern int    portallongs;
extern size_t portalbytes;

#ifdef __cplusplus
}
#endif

#endif /* COD2MAP_H */