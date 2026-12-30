/* -------------------------------------------------------------------------------

Cod2map.h - Master header of the map compiler

Created by Rose.

------------------------------------------------------------------------------- */

#ifndef COD2MAP_H
#define COD2MAP_H

#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "../src/universal/com_bool.h"
#ifdef __cplusplus
/* original name unknown */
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

#include "../src/universal/com_math.h"
#ifdef __cplusplus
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


static inline float FloatFromBits( int l ) // original name unknown
{
	union
	{
		int i;
		float f;
	} dat;

	dat.i = l;
	return FloatIdentity( dat.f );
}

static inline int I_strnicmpInline( const char *a, const char *b, int count ) // original name unknown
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

inline int I_strlen( const char *string ) { return (int)strlen( string ); } // original name unknown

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
__declspec(dllimport) void __stdcall DebugBreak(void);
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
#endif

#include "zlib.h"
#include "unzip.h"


#ifdef __cplusplus
extern "C" {
#endif

typedef char static_assert_int_is_4_bytes[sizeof(int) == 4 ? 1 : -1];
typedef char static_assert_float_is_4_bytes[sizeof(float) == 4 ? 1 : -1];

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

enum { TRIS_TRANSIENT_NONE, TRIS_TRANSIENT_WORIG, TRIS_TRANSIENT_MERGE_CHECK_COUNT };
enum { TOUCH_NONE, TOUCH_COMPATIBLY };
enum { SHADOWTRI_USE_NEVER };
enum { SUBDIVIDE_FAILURE_ALLOWED };
enum { OCC_CASTS_SHARED = 1 };
enum { TEST_EXPAND_POINT = 2 };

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
#define IWMAP_VERSION  4

#define MAX_AABB_BUILD_NODES       131072
#define AABB_MIN_PARTITION_SIZE    16
#define AABB_MIN_LEAF_ITEMS        32
#define MAX_SHADOW_MERGE_SURFS     0x400000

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
#define TOOL_TYPE_MASK             0x0070
#define TOOL_TYPE_NONCOLLIDE       0x0020

#define PLATFORM_XENON 0
#define PLATFORM_PC    1

#define MAX_TJUNC_EDGE_LINES     0x10000
#define TJUNC_SPATIAL_HASH_SLOTS 0xC000
#define MAX_OS_PATH_SHORT        256

#define MAX_EXPANDED_AXIS 512

#define MIN_WORLD_COORD      (-131072)
#define MAX_WORLD_COORD      (131072)
#define BOGUS_RANGE          (MAX_WORLD_COORD - MIN_WORLD_COORD)

#define PLANE_HASH_SIZE 1024

#define MAX_MAP_LIGHTS 2048

#define MAX_MAP_LIGHTMAPS      124
#define LIGHTSTYLE_NONE        31
#define MAX_SEPERATORS         64
#define VIS_WINDING_MAX_POINTS 12
#define VIS_WINDING_SLOT_SIZE  (sizeof(int) + VIS_WINDING_MAX_POINTS * sizeof(vec3_t))
#define MAX_PORTALS_ON_LEAF    128
typedef int (*OptionHandler)();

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

typedef struct BspDrawVert_s {
    float xyz[3];
    float normal[3];
    unsigned char color[4];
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

typedef struct BspVisibility_s {
    int  numClusters;
    int  clusterBytes;
    char data[];
} BspVisibility_t;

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

typedef struct ContentFlag_s {
    const char *name;
    int         flags;
} ContentFlag_t;

typedef struct shaderInfo_s {
    char           name[64];
    int            surfaceFlags;
    int            contentFlags;
    unsigned short toolFlagsWord;
    short          _pad74;
    int            unused76;
    int            unused80;
    int            texSortKey;
    float          subdivisions;
    int            reserved92;
    int            globalTexture;
    int            unused100;
    int            noClip;
    int            surfFlags_bit7;
    int            autoTexScaleW;
    int            autoTexScaleH;
    int            alphaMask;
} shaderInfo_t;

typedef struct MatFileHeader_s {
    int            nameOfs;
    int            refImageOfs;
    unsigned short hashIndex;
    unsigned short sortedIndex;
    unsigned char  gameFlags;
    char           pad0D[3];
    unsigned int   maxDeformMove;
    char           pad14[2];
    unsigned short toolFlags;
    unsigned int   locale;
    unsigned short autoTexScaleW;
    unsigned short autoTexScaleH;
    float          tessSize;
    int            surfaceFlags;
    int            contentFlags;
} MatFileHeader_t;

typedef struct MatSortEntry_s {
    mapDrawSurface_t *head;
    int         count;
    int         maxArea;
    int         reserved;
} MatSortEntry_t;

typedef struct MatExpandRegion_s {
    shaderInfo_t materialCache[4096];
    int          materialCount;
    char         _pad[0x2C];
    float        defaultTessSize;
} MatExpandRegion_t;


/* --------------- Common types --------------- */

/* winding_t */
typedef struct winding_s {
    int   numpoints;
    float p[][3];
} winding_t;

typedef struct plane_s {
    float           normal[3];
    float           dist;
    int             type;
    int             flags;
    struct plane_s *hash_chain;
} plane_t;

typedef struct IntWinding_s {
    int   ptCount;
    void *auxData;
    int   indices[];
} IntWinding_t;

typedef struct WindingAuxPair_s {
    winding_t *w;
    void      *auxData;
} WindingAuxPair_t;

typedef struct CellBounds_s {
    vec3_t mins;
    vec3_t maxs;
} CellBounds_t;

typedef struct PlatformEntry_s {
    int         platformId;
    const char *name;
    int         bigEndian;
    const char *basePath;
    const char *materialDirectory;
} PlatformEntry_t;

typedef struct BrushPoint_s {
    vec3_t xyz;
    int    planeIndices[3];
} BrushPoint_t;

typedef struct epair_s {
    struct epair_s *next;
    const char     *key;
    const char     *value;
} epair_t;

typedef struct bspface_s {
    struct bspface_s *next;
    int            planenum;
    int            priority;
    int            checked;
    winding_t     *w;
} bspface_t;

typedef struct side_s {
    int             planenum;
    float           texVecs[2][4];
    float           lmTexVecs[2][4];
    winding_t      *winding;
    winding_t      *visibleHull;
    shaderInfo_t   *shaderInfo;
    const char     *materialName;
    int             contentFlags;
    union {
        float       smoothAngle;
        int         smoothAngleAsInt;
    };
    int             surfaceFlags;
    int             visible;
    int             bevel;
    int             compileFlags;
    int             value;
    int             culled;
    struct bspbrush_s *ownerBrush;
} side_t;

typedef struct bspbrush_s {
    struct bspbrush_s *next;
    int             entityNum;
    int             brushNum;
    const char     *mapName;
    const char     *contentShader;
    int             contentFlags;
    int             opaque;
    int             forceVisible;
    int             hasPortals;
    int             detail;
    int             isOccluder;
    int             outputNumber;
    int             bspBrushIdx;
    int             parentBrush;
    int             siblingBrush;
    struct bspbrush_s *original;
    int             collisionSideCount;
    side_t    *collisionSides;
    float           mins[3];
    float           maxs[3];
    int             sideCount;
    side_t     sides[];
} bspbrush_t;

typedef struct entity_s {
    float          origin[3];
    bspbrush_t       *brushes;
    Patch_t       *patches;
    TerrainNode_t *terrainList;
    int            firstDrawSurf;
    int            firstTriSurf;
    epair_t       *epairs;
} entity_t;

typedef struct Patch_s {
    struct Patch_s    *next;
    int                width;
    int                height;
    int                subdivLevel;
    struct MeshVert_s *vertexData;
    void              *indexData;
    shaderInfo_t      *material;
    shaderInfo_t      *lmMaterial;
    int                patchType;
    int                surfaceFlags;
    int                contentFlags;
    int                brushNum;
    int                entityNum;
    const char        *mapName;
    int                outputNumber;
    int                reserved60;   /* unknown */
    int                reserved64;   /* unknown */
} Patch_t;

typedef struct drawSurfRef_s {
    struct drawSurfRef_s *nextRef;
    int                   outputNumber;
} drawSurfRef_t;

typedef struct node_s {
    int                     planenum;
    union {                                    
        struct bspbrush_s     *brushes;
        struct node_s      *parent;
        struct side_s *portalFaces;
    };                               
    float                   mins[3];
    float                   maxs[3];
    struct bspbrush_s         *volume;
    void                   *side;
    struct node_s          *children[2];
    int                     tinyportals;
    float                   referencepoint[3];
    int                     reserved64;        /* unknown */
    int                     opaque;
    int                     cluster;
    int                     area;
    struct bspbrush_s         *brushlist;
    int                     reserved84;        /* unknown */
    struct drawSurfRef_s   *drawSurfReferences;
    void                   *collideBoxList;
    int                     occupied;
    entity_t               *occupant;
    int                     cellnum;
    struct portal_s        *portals;
} node_t;

typedef struct portal_s {
    float               plane[4];
    struct node_s      *onnode;
    int                 padding[2];
    struct node_s      *hint;
    struct node_s      *nodes[2];
    struct portal_s    *next[2];
    winding_t          *winding;
    struct side_s *manualPortalFace;
    struct bspbrush_s     *manualPortalBrush;
} portal_t;

typedef struct tree_s {
    node_t *headnode;
    node_t  outside_node;
    float   mins[3];
    float   maxs[3];
} tree_t;

typedef struct CellPortalLink_s {
    side_t             *face;
    node_t                  *neighbor;
    struct CellPortalLink_s *next;
} CellPortalLink_t;

typedef struct DrawVert_s {
    float xyz[3];
    float faceNormal[3];
    float uv[2];
    float lmUv[2];
    float normal[3];
    int   color;
    float smoothNormal[3];
    float smoothAngle;
} DrawVert_t;

typedef struct MeshVert_s {
    float xyz[3];
    float st[2];
    float lightmap[2];
    float normal[3];
    unsigned char color[4];
} MeshVert_t;

typedef struct mesh_s {
    int         width;
    int         height;
    int         reserved;
    MeshVert_t *verts;
    int         reserved2;
} mesh_t;

typedef struct TerrainNode_s {
    struct TerrainNode_s *next;
    shaderInfo_t         *shaderInfo;
    const char           *materialName;
    int                   surfaceFlags;
    int                   contentFlags;
    int                   outputNumber;
    int                   numIndexes;
    unsigned short       *indexes;
    int                   numVerts;
    MeshVert_t           *verts;
} TerrainNode_t;

typedef struct CoalesceNode_s {
    intptr_t               value;
    struct CoalesceNode_s *next;
} CoalesceNode_t;

typedef struct TriSurfProps_s {
    shaderInfo_t          *si;
    int                    lightStyle;
    float                  smoothAngle;
    float                  texVecs[8];
    float                  lmapVecs[8];
    float                  colorVecs[16];
    float                  subdivisions;
    char                   surfFlagBit7;
    char                   contentFlagBit8;
    char                   _pad146[2];
    float                  plane[4];
    CoalesceNode_t        *coalesceChain;
    struct TriSurfProps_s *freeListNext;
} TriSurfProps_t;

typedef struct TriSurf_s {
    int               auxElemSize;
    WindingAuxPair_t  verts;
    TriSurfProps_t   *props;
    float             mins[3];
    float             maxs[3];
    union {
        winding_t    *wOrig;
        int           mergeCheckCount;
    } transient;
    struct TriSurf_s *visGroupPrev;
    struct TriSurf_s *visGroupNext;
    struct TriSurf_s *gridPrev;
    struct TriSurf_s *gridNext;
    int               holeCount;
    WindingAuxPair_t *holes;
} TriSurf_t;

typedef struct TriSoup_s {
    unsigned short materialSort;
    unsigned short lightmapSort;
    int            firstVert;
    int            vertCount;
    int            indexCount;
    int            firstIndex;
} TriSoup_t;

typedef struct mapDrawSurface_s {
    shaderInfo_t      *mtlTex;
    const char        *materialName;
    int                surfaceFlags;
    int                contentFlags;
    int                entityNum;
    int                brushNum;
    const char        *mapName;
    bspbrush_t           *mapBrush;
    side_t       *side;
    mapDrawSurface_t        *nextOnShader;
    int                fogNum;
    int                lightStyle;
    int                lightmapAllocX;
    int                lightmapAllocY;
    int                lightmapWidth;
    int                lightmapHeight;
    LightmapGroup_t   *ownerGroup;
    struct mapDrawSurface_s *nextInGroup;
    float              lmapMins[3];
    float              lmapMaxs[3];
    int                vertCount;
    MeshVert_t        *verts;
    int                numIndexes;
    int               *indexes;
    int                outputNumber;
    int                planeNum;
    int                patch;
    int                patchType;
    int                hasPatchPlane;
    int                patchWidth;
    int                patchHeight;
    int                subdivLevel;
    int                isTerrain;
} mapDrawSurface_t;

typedef struct LightmapGroup_s {
    float                   lmapMins[3];
    float                   lmapMaxs[3];
    mapDrawSurface_t             *firstSurf;
    struct LightmapGroup_s *nextGroup;
    struct LightmapGroup_s *prevGroup;
} LightmapGroup_t;

typedef struct TriRecord_s {
    int           drawOrder;
    int           cullGroupIndex;
    shaderInfo_t *si;
    int           lightStyle;
    int           vertIdx[3];
    float         texVecS[4];
    float         texVecT[4];
    float         lmapVecS[4];
    float         lmapVecT[4];
    float         colorVecR[4];
    float         colorVecG[4];
    float         colorVecB[4];
    float         colorVecA[4];
    int           triGroupId;
} TriRecord_t;

typedef struct TriGroup_s {
    int   firstTri;
    int   triCount;
    float mins[3];
    float maxs[3];
    float extents[3];
} TriGroup_t;

typedef struct GridTreeNode_s {
    float      splitValue;
    TriSurf_t *surfListHead;
} GridTreeNode_t;

typedef struct CoalesceBspNode_s {
    int                       splitAxis;
    union {                  
        float                 splitDist;
        void                 *surfList;
    };
    struct CoalesceBspNode_s *front;
    struct CoalesceBspNode_s *back;
} CoalesceBspNode_t;

typedef struct CoalesceSurfListNode_s {
    struct CoalesceSurfListNode_s *next;
    struct TriSurf_s              *surf;
} CoalesceSurfListNode_t;

typedef struct edgePoint_s {
    float                intercept;
    float                pos[3];
    void                *auxData;
    int                  flags;
    struct edgePoint_s *prev;
    struct edgePoint_s *next;
} edgePoint_t;

typedef struct edgeLine_s {
    float                   normalA[3];
    float                   distA;
    float                   normalB[3];
    float                   distB;
    float                   edgeDir[3];
    float                   startVert[3];
    float                   tolerance;
    struct edgeLine_s *hashNext2;
    struct edgeLine_s *hashNext;
    edgePoint_t            sentinel;
} edgeLine_t;

typedef struct TangentSources_s {
    char *pos;
    char *normal;
    char *uv;
    char *tangent;
    char *bitangent;
    int   posStride;
    int   normalStride;
    int   uvStride;
    int   tangentStride;
    int   bitangentStride;
} TangentSources_t;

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

typedef struct AabbTreeNode_s {
    int firstItem;
    int itemCount;
    int firstChild;
    int childCount;
} AabbTreeNode_t;

typedef struct AabbTreeBuilder_s {
    void           *itemData;
    int             itemCount;
    int             itemStride;
    void           *hasBoundsData;
    float          *itemMins;
    float          *itemMaxs;
    AabbTreeNode_t *nodes;
    int             maxNodes;
    int             minPartitionSize;
    int             minLeafItems;
} AabbTreeBuilder_t;

typedef struct CollisionEdge_s {
    int                     useCount;
    int                     reverseMatch;
    int                     processed;
    int                     matId;
    float                   normalZ;
    int   vertIndex[2];
    int                     oppositeVert;
    float                   origin[3];
    vec3_t                  axis[3];
    float                   length;
    int                     emitIndex;
    struct CollisionEdge_s *hashNext;
} CollisionEdge_t;

typedef struct CollisionTri_s {
    int         partitionId;
    float       mins[3];
    float       maxs[3];
    mapDrawSurface_t *ds;
    float       plane[4];
    float       svec[4];
    float       tvec[4];
    int         vertIndices[3];
    int         edgeIdx[3];
} CollisionTri_t;

typedef struct CmVert_s {
    int   useCount;
    int   partitionId;
    float xyz[3];
    int   emitIndex;
} CmVert_t;

typedef struct CmPartition_s {
    float           sideMins[2];
    float           sideMaxs[2];
    int             sideCount[2];
    int             triCount;
    CollisionTri_t *triArray;
    int             emitIndex;
} CmPartition_t;

typedef struct CmCollideBox_s {
    vec3_t                 mins;
    vec3_t                 maxs;
    CmPartition_t         *partition;
    struct CmCollideBox_s *child;
    struct CmCollideBox_s *next;
} CmCollideBox_t;

typedef struct SmAuxVert_s {
    vec3_t            xyz;
    float             proj[3];
    union {                                               
        float         projW;
        struct { char flagA; char flagB; char _pad[2]; };
    };
} SmAuxVert_t;

typedef struct ShadowAabb_s {
    int                  category;
    int                  materialPartition;
    struct ShadowAabb_s *parent;
    struct ShadowAabb_s *firstChild;
    struct ShadowAabb_s *nextSibling;
    struct ShadowAabb_s *prevSibling;
    int                  triSoupIndex;
    int                  triCount;
    float                mins[3];
    float                maxs[3];
} ShadowAabb_t;

typedef struct ExtraShadowTri_s {
    int                      usage;
    vec3_t                   v0;
    vec3_t                   v1;
    vec3_t                   v2;
    struct ExtraShadowTri_s *next;
} ExtraShadowTri_t;

typedef struct ShadowTri_s {
    int partitionId;
    int clusterId;
    int firstVertex;
    int indices[3];
} ShadowTri_t;

typedef struct ShadowPartition_s {
    int   vertCount;
    int   firstVert;
    int   partitionId;
    float mins[3];
    float maxs[3];
} ShadowPartition_t;

typedef struct ShadowBuildNode_s {
    int triStartIndex;
    int triCount;
    int firstChildIndex;
    int childCount;
} ShadowBuildNode_t;

typedef struct SmCasterTri_s {
    float plane[4];
    char  flag;
    char  _pad[3];
    float projMins[3];
    float projMaxs[3];
    vec3_t pts[3];
} SmCasterTri_t;

typedef struct SmCasterBounds_s {
    float  plane[4];
    int    vertCount;
    float *receiverVerts;
    float  mins[3];
    float  maxs[3];
} SmCasterBounds_t;

typedef struct SmOccluderNode_s {
    float                    mins[3];
    float                    maxs[3];
    int                      triCount;
    SmCasterTri_t           *triPtr;
    int                      childCount;
    struct SmOccluderNode_s *childPtr;
} SmOccluderNode_t;

typedef struct SmOccluder_s {
    SmCasterTri_t *casterTri;
    float          area;
    char           active;
    winding_t     *polygon;
    float          sidePlanes[4][4];
} SmOccluder_t;

typedef struct LmFreeBlock_s {
    int                   lightmapIdx;
    int                   x;
    int                   y;
    int                   width;
    int                   height;
    struct LmFreeBlock_s *next;
    struct LmFreeBlock_s *prev;
} LmFreeBlock_t;

typedef struct LmAllowedNode_s {
    struct LmAllowedNode_s *next;
    int                     lmapIdx;
} LmAllowedNode_t;

typedef struct OptionEntry_s {
    const char    *name;
    const char    *description;
    OptionHandler  handler;
} OptionEntry_t;

int MyAssertHandler(const char *expr, const char *file, int line, int type, int skip);

#define ASSERT_IMPL( expr, msg, type ) \
    { static char s_assertDisable = 0; \
    if ( !( expr ) && !s_assertDisable ) { \
        switch ( MyAssertHandler( msg, __FILE__, __LINE__, type, 1 ) ) { \
        case 0: DebugBreak(); break; \
        case 2: s_assertDisable = 1; break; \
        } \
    } }
#define ASSERT_VAR_IMPL( expr, var, fmt, type ) ASSERT_IMPL( expr, va( "%s\n\t(" #var ") = " fmt, "(" #expr ")", var ), type )

#define Assert( expr )                     ASSERT_IMPL( expr, #expr, 0 )
#define AssertFatal( expr )                ASSERT_IMPL( expr, #expr, 1 )
#define AssertMsg( expr, msg )             ASSERT_IMPL( expr, va( "%s\n\t%s", #expr, msg ), 0 )
#define AssertFatalMsg( expr, msg )        ASSERT_IMPL( expr, va( "%s\n\t%s", #expr, msg ), 1 )
#define AssertVar( expr, var, fmt )        ASSERT_VAR_IMPL( expr, var, fmt, 0 )
#define AssertFatalVar( expr, var, fmt )   ASSERT_VAR_IMPL( expr, var, fmt, 1 )
#define AssertFailFatal( msg )             ASSERT_IMPL( g_assertsDisabled, msg, 1 )

#define Vector4Copy(a,b)      ((b)[0]=(a)[0],(b)[1]=(a)[1],(b)[2]=(a)[2],(b)[3]=(a)[3])

int ShortSwap(short l);
short ShortNoSwap(short l);
int LongNoSwap(int l);
unsigned long long Long64Swap(long long l);
double                FloatSwap(int f);
int                   LongSwapUnsigned(unsigned int l);
extern int         (*_BigLong)(int);
				   
void Swap_Init(void);
void Swap_InitBigEndian(void);

int __stdcall D3DXOptimizeFaces(const void* meshData, unsigned int faceCount, unsigned int vertexCount, int adjacency, unsigned int* faceRemap);
int __stdcall D3DXOptimizeVertices(const void* meshData, unsigned int faceCount, unsigned int vertexCount, int adjacency, unsigned int* vertexRemap);

#define DRAW_VERT(idx)       (triGlob.verts[(idx)])
#define MAP_PLANE(idx)       (&mapplanes[(idx)])

#define mapMins            map_mins[0]
#define mapMins_y          map_mins[1]
#define mapMins_z          map_mins[2]
#define mapMaxs            map_maxs[0]
#define mapMaxs_y          map_maxs[1]
#define mapMaxs_z          map_maxs[2]

typedef int (*MergeCallback_t)(TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int auxElemSize, TriSurf_t *baseSurf, IntWinding_t *baseWinding, int flags);

#define MAX_TRI_SUBGROUPS       0x10000
#define MAX_TRIS_PER_GROUP      32
#define GROUP_OVERLAP_TOLERANCE 128.0f
#define TESS_CELL_SHADOW        -2

int AabbBuildTree(AabbTreeBuilder_t *builder);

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

int HandlePlatformOption(int argc, char **argv);
void LoadBSPFile(char *source);
void WriteBSPFile(const char *lpFileName, int swapFlag);
epair_t *ParseEpair(char *Str, char **parsePos);
void ParseEntities();
int UnparseEntities();
void UnparseEntitiesWithOrigins(void);
void SetKeyValue(entity_t *entity, const char *key, const char *value);
const char *ValueForKey(entity_t *entity, const char *key);
double FloatForKey(entity_t *entityPtr, const char *keyName);
float *GetVectorForKey(entity_t *entity, const char *key, float *outVector);
void LoadAndWriteBSPFile(char *inputPath, const char *lpFileName, int swapFlag);
int SetBSPFileExtensions(const char *root);
int PrintBSPFileSizes(int totalSize);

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

void ClipWindingEpsilon(winding_t *in, float *normal, float planeDist, float epsilon, winding_t **front, winding_t **back, int keepOnPlane);
void CheckWinding(winding_t *w);

const PlatformEntry_t *GetPlatformById(int platformId);
int SetTargetPlatformByName(char *cmdlineSwitch);
int ValidatePlatformSet(void);

float Q_round(float x);

void BuildTextureVecs(const vec3_t normal, const vec2_t scale, const vec2_t shift, float rotate, float skew, vec4_t *texVecs);

int FloatCompare(const void *va, const void *vb);
bspface_t *MakeStructuralBspFaceList(bspbrush_t *brushList);
bspface_t *MakeVisibleBspFaceList(bspbrush_t *brushList);
tree_t *FaceBSP(bspface_t *windingList);

int FloodLeakPath_r(node_t *node, node_t *targetNode, int floodDist);

int Q_filelength(FILE *f);
int LoadFile(const char *filename, void **bufferptr);
void DefaultExtension(char *path, char *extension);
void ExtractFileName(const char *path, char *dest);
double I_FloatTime(void);
void StripExtension(char *path);
char *ExpandArg(const char *path);

int AllocLMBlock(int w, int h, int *outLightmap, int *outX, int *outY, int *outRotated);
int LightmapTexelSize(float minUV, float maxUV);
void PrepareGroupLightmapUVs(LightmapGroup_t *group);
int CompareMaterialGroupsByArea(const void *va, const void *vb);
void AllocateLightmaps(entity_t *entity);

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

shaderInfo_t *LoadMaterial(const char *materialName);
shaderInfo_t *FindMaterialInCache(const char *materialName);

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

mapDrawSurface_t *DrawSurfaceForMesh(Patch_t *patch);
void GrowGroup_r(int patchIdx, int patchCount, unsigned char *bordering, char *group);
void PatchMapDrawSurfs(entity_t *entity);
void ParsePatch(const char **parsePtr, int patchType, const orientation_t *orient, float brushScale, const char *mapName);
int ComparePatchSurfaces(const void *elemA, const void *elemB);
mapDrawSurface_t *DrawSurfaceForTerrain(TerrainNode_t *terrain);
void EmitTerrainGroup(entity_t *entity, Patch_t **meshList, int meshCount);
void ProcessEntityPatches(entity_t *entity);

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

void ThreadSetDefault(void);
void ThreadLock(void);
void ThreadUnlock(void);
void RunThreadsOn(int workcnt, int showpacifier, void (*func)(int));
int GetThreadWork(void);
void ThreadWorkerFunction(int threadnum);
void RunThreadsOnIndividual(int workcnt, int showpacifier, void (*func)(int));

void FreeTreePortals_r(node_t *node);
void FreeTree_r(node_t *node);
void FreeTree(tree_t *tree);
void PrintTree_r(node_t *node, int depth);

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
void Tris_TriangulateWindings(void);
void Tris_FindPatchWindings(mapDrawSurface_t *drawSurf, tree_t *bspTree);
int Tris_SortWindingsComparatorPass( TriSurf_t **surfArray, IntWinding_t **windingArray, int count, int epsilon );
void ClipTriWinding(WindingAuxPair_t *windingPair, int auxDataSize, float *normal, float dist, float epsilon, WindingAuxPair_t *frontOut, WindingAuxPair_t *backOut);
void Tris_FixTJunctions(tree_t *bspTree);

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

GridTreeNode_t *GridTree_FindNode(float *mins, float *maxs);
TriSurf_t *GridTree_Insert(TriSurf_t *ts);
void GridTree_Remove(TriSurf_t *ts);
void GridTree_ForEach_r(float *queryMins, float *queryMaxs, int nodeIdx, int depth, void (*callback)(TriSurf_t *));
void GridTree_ForEach(float *queryMins, float *queryMaxs, void (*callback)(TriSurf_t *));
int GridTree_CountIntersecting_r(float *queryMins, float *queryMaxs, int nodeIdx, int depth, int maxCount);
int GridTree_CountIntersecting(float *queryMins, float *queryMaxs, int maxCount);
GridTreeNode_t *GridTree_Init();
void GridTree_Shutdown();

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

int *BuildMergeMap(float *baseVert, int coordCount, unsigned int vertStride, int vertCount, float epsilon);
void ApplyMergeMap(float *baseVert, int vertStride, int vertCount, int startIndex, int *indexMap);
int RemoveLoops(int ptCount, int *indices, intptr_t auxData, int auxElemSize, int *loopStarts, int *loopLengths, int loopCount);
int SnapAndMergeWinding(int firstVert, int ptCount, int *indexMap, int *outIndices, char *auxData, int auxElemSize);

TriSurf_t *TrisLoadWindingBin();

void TesselateClipEar(TriSurf_t *ts, int cellIndex, int cullGroupIndex, int axisX, int axisY, void (*triCallback)(TriSurf_t *, int, int, int, int, int));
void TrisTestWindingBin();
void TesselateInsertVertices(char *splitPoints, int numSplits, winding_t **w, winding_t **wOrig, void **auxData, int auxElemSize);

int TjuncReset();
void TJunc_SetBounds(float *boundsMin, float *boundsMax);
void TJunc_SetSnapTolerance(float tolerance);
char TJunc_SetCreateNonAxial(char enabled);
void TJunc_AddEdgeLine(float *vertA, float *vertB, const void *auxDataA, const void *auxDataB, int hashAxis, float tolerance);
void FixSurfaceJunctions(WindingAuxPair_t *verts, int auxElemSize, float *surfPlane);

char *ExpandPath(const char *path);
void CreatePathFromMaps(const char *path);
void FS_Startup_Simple(void);
void ReplacePathComponent(char *path, const char *oldName, const char *newName);
void FS_FreeFile(void* buffer);
int FS_ReadFile(const char* qpath, void** buffer);
void InitFilesystem(const char *installDir, const char *game, const char *baseGame);

void qprintf(const char *format, ...);
void Error(const char *pFormat, ...);
FILE *SafeOpenWrite(const char *filename);
void SaveFile(const char *filename, void *buffer, int count);
void DefaultPath(char *path, char *basepath);
void StripFilename(char *path);
void ExtractFilePath(const char *path, char *dest);
void ExtractFileBase(const char *path, char *dest);
void ExtractFileExtension(const char *path, char *dest);
void SetErrorHandler(void (*handler)(const char *, va_list));
void _printf(const char *format, ...);
int Com_Printf(const char *fmt, ...);

void Com_SetSpaceDelimited(qboolean spaceDelimited);
void Com_SetKeepStringQuotes(qboolean keepStringQuotes);
void Com_SetParseNegativeNumbers(qboolean negativeNumbers);
void Com_BeginParseSession(const char *filename);
void Com_EndParseSession(void);
int Com_GetCurrentParseLine(void);
void Com_ScriptWarning(const char *msg, ...);
void Com_UngetToken();
char *Com_Parse(const char **data_p);
char *Com_ParseOnLine(const char **data_p);
qboolean Com_MatchToken(const char **buf_p, const char *match, qboolean warning);
float Com_ParseFloat(const char **buf_p);
float Com_ParseFloatOnLine(const char **buf_p);
int Com_ParseInt(const char **buf_p);
int Com_ParseIntOnLine(const char **buf_p);
void Com_Parse1DMatrix(const char **buf_p, int x, float *m);

int LongNoSwap(int l);
short LittleShort(short l);
int LittleLong(int l);
int ShortSwap(short l);
short ShortNoSwap(short l);
unsigned long long Long64Swap(long long l);
long long Long64NoSwap(long long ll);
double FloatSwap(int f);
int LongSwapUnsigned(unsigned int l);
int I_islower(int c);
int I_strnicmp(const char *s0, const char *s1, int n);
int I_strncmp(const char *s0, const char *s1, int n);
int I_stricmp(const char *s0, const char *s1);
int I_strcmp(const char *s0, const char *s1);
int I_stricmpwild(const char *wild, const char *s);
char *I_strlwr(char *s);
int Com_sprintf(char *dest, size_t size, const char *fmt, ...);
int CanKeepStringPointer(uintptr_t string);
char *va(const char *format, ...);
char *Info_ValueForKey(const char *s, const char *key);
void Info_RemoveKey(const char *s, const char *key);
void Info_RemoveKey_Big(const char *s, const char *key);
#ifndef __cplusplus
#endif
void OrientationConcatenate(const orientation_t *orFirst, const orientation_t *orSecond, orientation_t *out);
void ScaledOrientationPosToWorldPos(const orientation_t *orient, float scale, const float *pos, float *out);
void ScaledOrientationPlaneToWorldPlane(const orientation_t *orient, float scale, const float *plane, float *out);
void I_strncpyz(char *dest, const char *src, int destsize);
void I_strncat(char *dest, int size, const char *src);

void TangentSpaceGenerate(const TangentSources_t *sources, int vertCount, const unsigned short *indices, int indexCount);

void LeakFile(tree_t *tree);
void PortalLeakFile(tree_t *tree, portal_t *portal);
void SetModelNumbers(void);
void EndModel(node_t *headnode);
void ClipSidesIntoTree(entity_t *entity, tree_t *tree);
bspface_t *BspFaceForPortal(portal_t *p);

mesh_t *TransposeMesh(mesh_t *in);
void InvertMesh(mesh_t *in);
void *MutexAlloc(void);
void MutexLock(void *m);
void MutexUnlock(void *m);
void pw(winding_t *w);

int PComp(const void *a, const void *b);
void SortPortals(void);
winding_t *NewWinding(int points);
void BetterPortalVis(int portalnum);
void PassageFlow(int portalnum);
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

int EmitMaterial(const char *materialName, int surfaceFlags);
void RemapNodePlanes(int *planeMap);
void RemapBrushSidePlanes(int *planeMap);
int BeginModel();
void EmitPlanes();
int EmitCollisionAABBs_r(CmCollideBox_t *nodeList);
int EmitDrawNode_r(node_t *node);
void EndBSPFile();

void Com_FatalError(const char *Format, va_list c_faceLeafs);
char *GetBSPFileExtension();
char *GetPRTFileExtension();
char *GetPolyFileExtension();
void TrisGenerateAllVertices();


/* --------------- Global variables --------------- */

extern char g_aabbAssert_firstChild;
extern char g_aabbAssert_itemCount;
extern char g_aabbAssert_sideAll;
extern char g_aabbAssert_sideBack;
extern char g_aabbAssert_sideFront;
extern char g_aabbAssert_sideOn;
extern char g_aabbAssert_sideSplit;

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

extern int   g_cmEdgeReuses;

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

extern int   numLightmaps;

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

extern void (*workfunction)(int);
extern int   threaded;
extern int   dispatch;
extern int   oldf;
extern int   pacifier;
extern int   workcount;
extern int   numthreads;

extern void            (*g_lerpAuxDataCallback)(float *from, float *to, double frac, float *result);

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

#endif