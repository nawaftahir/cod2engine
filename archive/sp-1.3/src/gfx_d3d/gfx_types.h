// Types shared by the renderer files.
#pragma once
#include "gfx_d3d/r_limits.h"
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <setjmp.h>
struct CardMemory;
struct CodeConstantSource;
struct CodeSamplerSource;
struct DObjSkelMat_s;
struct DSkel;
struct DpvsDebug;
union DvarLimits;
union DvarValue;
struct DxCapsCheckBits;
struct DxCapsCheckInteger;
struct DxGlobals;
struct DxState;
struct DxStencilDecode;
struct DxTextureOpDecode;
struct DxTextureStageEnums;
struct EffectTemplate;
struct Font_s;
struct FxImpactTable;
struct GfxBackEndLightSettings;
struct GfxCell;
struct GfxCmdBeginView;
struct GfxCmdBlendSavedScreen;
struct GfxCmdClearScreen;
struct GfxCmdDrawFullScreenColoredQuad;
struct GfxCmdDrawLines;
struct GfxCmdDrawPoints;
struct GfxCmdDrawQuadPic;
struct GfxCmdDrawSprite;
struct GfxCmdDrawSurfs;
struct GfxCmdDrawTriangles;
struct GfxCmdHeader;
struct GfxCmdSetClipPlanes;
struct GfxCmdSetLightProperties;
struct GfxCmdSetMaterialColor;
struct GfxCmdSetRenderTarget;
struct GfxCmdSetShadowCookie;
struct GfxCmdSetStencilRefValue;
struct GfxCmdSetViewport;
struct GfxCmdStencilPlanes;
struct GfxCmdStretchPic;
struct GfxCmdStretchPicRotate;
struct GfxCmdStretchRaw;
struct GfxCodeMatrices;
struct GfxCodeMatrix;
union GfxColor;
struct GfxCullGroup;
struct GfxDebugPlume;
struct GfxDebugPoly;
struct GfxDrawPrimArgs;
struct GfxEntity;
struct GfxEntityLighting;
struct GfxGammaRamp;
struct GfxImage;
struct GfxLightDef;
struct GfxLightGridColors;
struct GfxLightGridPoint;
struct GfxLightImage;
struct GfxLodParms;
struct GfxOccluder;
struct GfxOccluderEdge;
struct GfxPointVertex;
struct GfxPortal;
struct GfxRenderCommandExecState;
struct GfxRenderTarget;
struct GfxSceneDef;
struct GfxStaticModelInstance;
struct GfxSurface;
union GfxTexture;
struct GfxViewParms;
struct GfxViewport;
struct GfxWindowParms;
struct GfxWindowTarget;
struct GfxWorld;
struct Glyph;
struct ImageList;
struct IncludeClass;
struct LargeLocal;
struct Material;
struct MaterialConstantDefObj;
struct MaterialMemory;
struct MaterialShader;
struct MaterialShaderArgument;
union MaterialShaderPtr;
struct MaterialStateMap;
struct MaterialStateMapRuleSet;
struct MaterialTechniqueSet;
struct MaterialTextureDef;
struct MaterialVertexDeclaration;
struct MemoryFile;
struct MenuList;
struct MtlStateMapBitName;
struct Picmip;
struct ShaderConstantRouting;
struct SndCurve;
struct SunFlareDynamic;
struct WaveletDecode;
struct WeaponDef;
struct XAnimDeltaPart;
struct XAnimNotifyInfo;
struct XAnimPart;
struct XAnimParts_s;
struct XAnimTree_s;
typedef struct XAnimTree_s XAnimTree;
struct XBlendInfo_s;
struct XModel;
struct XModelCollSurf_s;
struct XModelCollTri_s;
struct XModelParts_s;
struct XModelSurfs_s;
struct XVertexBuffer;
struct XVertexInfo_s;
struct _DDSCAPS2;
struct centity_s;
struct clipMap_t;
struct complex_s;
struct cplane_s;
struct dheader_s;
struct dvar_s;
struct entityState_s;
struct menuDef_t;
struct mnode_t;
struct r_backEndGlobals_t;
struct r_global_permanent_t;
struct r_ib_state_t;
struct r_vb_state_t;
struct refdef_s;
struct snd_alias_list_s;
struct srfTriangles_t;
struct trDebugLine_t;
struct trDebugString_t;
struct trXSkin_t;
struct vidConfig_t;
typedef unsigned int dword;
typedef int qboolean;
#include "universal/com_math.h"

enum DpvsForceBevels {
    DPVS_DONT_FORCE_BEVELS = 0,
    DPVS_FORCE_BEVELS = 1
};

enum GfxDrawSurfOrder {
    GFX_DRAW_SURFS_ITER_FORWARD = 0,
    GFX_DRAW_SURFS_ITER_BACKWARD = 1
};

enum GfxFogOffset {
    FOG_OFFSET_NONE = 0,
    FOG_OFFSET_LINEAR = 1,
    FOG_OFFSET_EXP = 2,
    FOG_OFFSET_COUNT = 3
};

enum MaterialTechniqueType {
    TECHNIQUE_DEPTH_PREPASS = 0,
    TECHNIQUE_SKY = 1,
    TECHNIQUE_BUILD_FLOAT_Z = 2,
    TECHNIQUE_FOGABLE_FIRST = 3,
    TECHNIQUE_UNLIT = 3,
    TECHNIQUE_UNLIT_FOG_LINEAR = 4,
    TECHNIQUE_UNLIT_FOG_EXP = 5,
    TECHNIQUE_LIGHTING_FIRST = 6,
    TECHNIQUE_LIGHTMAP = 6,
    TECHNIQUE_LIGHTMAP_FOG_LINEAR = 7,
    TECHNIQUE_LIGHTMAP_FOG_EXP = 8,
    TECHNIQUE_LIGHTPROBE_NOT_CACHED_FIRST = 9,
    TECHNIQUE_LIGHTPROBE = 9,
    TECHNIQUE_LIGHTPROBE_FOG_LINEAR = 10,
    TECHNIQUE_LIGHTPROBE_FOG_EXP = 11,
    TECHNIQUE_LIGHTPROBE_SMODEL = 12,
    TECHNIQUE_LIGHTPROBE_SMODEL_FOG_LINEAR = 13,
    TECHNIQUE_LIGHTPROBE_SMODEL_FOG_EXP = 14,
    TECHNIQUE_LIGHTPROBE_NOT_CACHED_LAST = 14,
    TECHNIQUE_LIGHTPROBE_SMODEL_CACHED = 15,
    TECHNIQUE_LIGHTPROBE_SMODEL_CACHED_FOG_LINEAR = 16,
    TECHNIQUE_LIGHTPROBE_SMODEL_CACHED_FOG_EXP = 17,
    TECHNIQUE_LIGHTING_LAST = 17,
    TECHNIQUE_POINTLIGHT = 18,
    TECHNIQUE_POINTLIGHT_FOG_LINEAR = 19,
    TECHNIQUE_POINTLIGHT_FOG_EXP = 20,
    TECHNIQUE_EMISSIVE = 21,
    TECHNIQUE_EMISSIVE_FOG_LINEAR = 22,
    TECHNIQUE_EMISSIVE_FOG_EXP = 23,
    TECHNIQUE_EMISSIVE_FEATHERED = 24,
    TECHNIQUE_EMISSIVE_FEATHERED_FOG_LINEAR = 25,
    TECHNIQUE_EMISSIVE_FEATHERED_FOG_EXP = 26,
    TECHNIQUE_FOGABLE_LAST = 26,
    TECHNIQUE_FAKELIGHT_NORMAL = 27,
    TECHNIQUE_FAKELIGHT_VIEW = 28,
    TECHNIQUE_WIREFRAME_SOLID = 29,
    TECHNIQUE_WIREFRAME_SHADED = 30,
    TECHNIQUE_SHADOWCOOKIE_CASTER = 31,
    TECHNIQUE_SHADOWCOOKIE_RECEIVER = 32,
    TECHNIQUE_DEBUG_BUMPMAP = 33,
    TECHNIQUE_COUNT = 34,
    TECHNIQUE_TOTAL_COUNT = 35,
    TECHNIQUE_NONE = -1
};

enum MaterialTextureSource {
    TEXTURE_SRC_CODE_BLACK = 0,
    TEXTURE_SRC_CODE_WHITE = 1,
    TEXTURE_SRC_CODE_IDENTITY_NORMAL_MAP = 2,
    TEXTURE_SRC_CODE_SPECULARITY = 3,
    TEXTURE_SRC_CODE_SMODEL_LIGHTING = 4,
    TEXTURE_SRC_CODE_LIGHT_GRID_WEIGHTS_0 = 5,
    TEXTURE_SRC_CODE_LIGHT_GRID_WEIGHTS_1 = 6,
    TEXTURE_SRC_CODE_LIGHTMAP_WEIGHTS = 7,
    TEXTURE_SRC_CODE_LIGHTMAP_0 = 8,
    TEXTURE_SRC_CODE_LIGHTMAP_1 = 9,
    TEXTURE_SRC_CODE_LIGHTMAP_2 = 10,
    TEXTURE_SRC_CODE_LIGHTMAP_3 = 11,
    TEXTURE_SRC_CODE_SHADOWCOOKIE = 12,
    TEXTURE_SRC_CODE_FEEDBACK = 13,
    TEXTURE_SRC_CODE_RESOLVED_POST_SUN = 14,
    TEXTURE_SRC_CODE_RESOLVED_SCENE = 15,
    TEXTURE_SRC_CODE_SKY = 16,
    TEXTURE_SRC_CODE_LIGHT0_ATTENUATION = 17,
    TEXTURE_SRC_CODE_LIGHT1_ATTENUATION = 18,
    TEXTURE_SRC_CODE_DYNAMIC_SHADOWS = 19,
    TEXTURE_SRC_CODE_OUTDOOR = 20,
    TEXTURE_SRC_CODE_FLOATZ = 21,
    TEXTURE_SRC_CODE_SUN_HALF_ANGLE = 22,
    TEXTURE_SRC_CODE_WATER_COLOR = 23
};

enum MtlTextureFunctionValidDx7 {
    MTL_TEXFUNC_VALID_COLOR = 1,
    MTL_TEXFUNC_VALID_ALPHA = 2,
    MTL_TEXFUNC_VALID_BOTH = 3
};

enum trType_t {
    TR_STATIONARY = 0,
    TR_INTERPOLATE = 1,
    TR_LINEAR = 2,
    TR_LINEAR_STOP = 3,
    TR_SINE = 4,
    TR_GRAVITY = 5,
    TR_GRAVITY_PAUSED = 6,
    TR_ACCELERATE = 7,
    TR_DECELERATE = 8
};

typedef int LocalizeEntry;
typedef int Offset;
typedef int RawFile;
typedef int SndDriverGlobals;
typedef int baseCoords;
typedef int baseIndex;
typedef int baseVertex;
typedef int brushmodel;
typedef int channels;
typedef int colorForDir;
typedef int copy;
typedef int current;
typedef int data;
typedef int decode;
typedef int density;
typedef int dist;
typedef int duration;
typedef int dwCaps4;
typedef int dwVolumeDepth;
typedef int dx7;
typedef int dx9;
typedef int end;
typedef int entnum;
typedef int eventParm2;
typedef int fadeTime;
typedef int handle;
typedef int item;
typedef int left;
typedef int list;
typedef int marker;
typedef int max;
typedef int min;
typedef int mode;
typedef int next;
typedef int nextFree;
typedef int offset;
typedef int origin;
typedef int pad;
typedef int parent;
typedef int parts;
typedef int planeNum;
typedef int prev;
typedef int rate;
typedef int refCount;
typedef int scale;
typedef int second;
typedef int size;
typedef int stride;
typedef int stringCount;
typedef int strings;
typedef int sunVisibility;
typedef int table;
typedef int tree;
typedef int trees;
typedef int tris;
typedef int type;
typedef int variant;
typedef int vb;
typedef int vertexStride;
typedef int what;
typedef int width;
typedef int world;
typedef int xmodel;
struct tm;
enum GfxRenderTargetId;
enum GfxViewportBehavior;
enum e_status;
enum fsMode_t;
enum refEntityType_t;
typedef struct _DDSCAPS2 DDSCAPS2;
typedef struct DObjSkelMat_s DObjSkelMat;
typedef struct Font_s Font;
typedef struct MaterialConstantDefObj MaterialConstantDef;
typedef struct XBlendInfo_s XBlendInfo;
typedef struct XModelCollSurf_s XModelCollSurf;
typedef struct XModelCollTri_s XModelCollTri;
typedef struct XModelSurfs_s XModelSurfs;
typedef struct XVertexInfo_s XVertexInfo;
typedef struct complex_s complex_t;
typedef struct cplane_s cplane_t;
typedef struct dheader_s dheader_t;
typedef struct entityState_s entityState_t;
typedef struct refdef_s refdef_t;
typedef unsigned char Boolean;
typedef unsigned int GfxDrawSurfSort;
typedef GfxImage * GfxImagePtr;
typedef byte GfxSamplerState;
typedef unsigned char MaterialConstantSource;
typedef struct Material * MaterialHandle;
typedef unsigned char MaterialStreamDest;
typedef unsigned char MaterialStreamSource;
typedef XAnimParts_s XAnimParts;
typedef int XPartBits[4];
typedef float __m128[4];
typedef float float16;
typedef short unsigned int r_index_t;
typedef Boolean (*string)();
typedef Font * FontHandle;
typedef GfxImagePtr GfxLightmapArray[4];
typedef vec3_t GfxPackedVector;

struct DObjAnimMat_s {
    float quat[4];
    float trans[3];
    float transWeight;
};

struct DObjModel_s {
    struct XModel *model;
    const char *boneName;
    qboolean ignoreCollision;
};

struct DObjSkelMat_s {
    float axis[3][4];
    float origin[4];
};

struct DObj_s {
    XAnimTree *tree;
    DSkel *skel;
    int timeStamp;
    short unsigned int *animToModel;
    short unsigned int duplicateParts;
    volatile int locked;
    unsigned char numModels;
    unsigned char numBones;
    unsigned char ignoreCollision;
    XModel * models[8];
    unsigned char modelParents[8];
    unsigned char matOffset[8];
    vec3_t mins;
    vec3_t maxs;
};

struct DebugGlobals {
    vec3_t *verts;
    int vertCount;
    int vertLimit;
    GfxDebugPoly *polys;
    int polyCount;
    int polyLimit;
    trDebugString_t *strings;
    int stringCount;
    int stringLimit;
    trDebugString_t *externStrings;
    int externStringCount;
    int externMaxStringCount;
    trDebugLine_t *lines;
    int lineCount;
    int lineLimit;
    trDebugLine_t *externLines;
    int externLineCount;
    int externMaxLineCount;
    GfxDebugPlume *plumes;
    int plumeCount;
    int plumeLimit;
};

struct DiskGfxAabbTree {
    int firstSurface;
    int surfaceCount;
    int childCount;
};

struct DiskGfxCell {
    vec3_t mins;
    vec3_t maxs;
    int aabbTreeIndex;
    int firstPortal;
    int portalCount;
    int firstCullGroup;
    int cullGroupCount;
    int firstOccluder;
    int occluderCount;
};

struct DiskGfxCullGroup {
    vec3_t mins;
    vec3_t maxs;
    int firstSurface;
    int surfaceCount;
};

struct DiskGfxOccluder {
    int firstPlane;
    short int planeCount;
    short int edgeCount;
    int firstEdge;
    int firstPortalVertex;
    short int portalVertexCount;
};

struct DiskGfxOccluderEdge {
    byte planeIndex[2];
    byte vertexIndex[2];
};

struct DiskGfxPortal {
    int planeIndex;
    int cellIndex;
    int firstPortalVertex;
    int portalVertexCount;
};

struct DiskLeaf {
    int cluster;
    int area;
    int firstCollAabbIndex;
    int collAabbCount;
    int firstLeafBrush;
    int numLeafBrushes;
    int cellNum;
    int firstLightIndex;
    int numLights;
};

union DpvsPlaneInfo {
    byte frontal;
    byte ignoreStackLevel;
};

struct DpvsPlane {
    vec4_t coeffs;
    byte side[3];
    union DpvsPlaneInfo u;
};

#include "EffectsCore/FxCamera.h"

struct GfxBrushModel {
    vec3_t bounds[2];
    int surfaceCount;
    int startSurfIndex;
};

struct GfxCellWritable {
    int markCount;
};

struct GfxCmdArray {
    byte cmds[GFX_CMD_BUFFER_SIZE];
    int usedTotal;
    int usedCritical;
    GfxCmdHeader *lastCmd;
};

struct GfxCullGroupDynamic {
    int viewCount;
};

struct GfxDrawSurf {
    GfxDrawSurfSort sort;
    const surfaceType_t *surface;
};

struct GfxFog {
    GfxFogOffset techniqueOffset;
    int startTime;
    int finishTime;
    union GfxColor color;
    float fogStart;
    float fogEnd;
    float density;
    Bool registered;
    Bool drawSky;
    Bool clearScreen;
};

struct GfxImageFilterPass {
    const Material *material;
    float srcWidth;
    float srcHeight;
    int dstWidth;
    int dstHeight;
    int tapHalfCount;
    vec4_t tapOffsetsAndWeights[8];
};

struct GfxLightDir {
    vec3_t ambientColor;
};

struct GfxLightGrid {
    int pointCount;
    GfxLightGridPoint *points;
    int colorCount;
    GfxLightGridColors *colors;
};

union GfxLightInfo {
    struct GfxLightDir dir;
};

struct GfxLight {
    GfxLightDef *def;
    vec4_t position;
    vec3_t color;
    union GfxLightInfo u;
};

union GfxModel {
    const struct DObj_s *obj;
    const struct XModel *model;
    const struct GfxBrushModel *bmodel;
    const void *data;
};

struct GfxModelSurface {
    surfaceType_t surfType;
    XSurface *xsurf;
};

struct GfxPortalWritable {
    Bool isQueued;
    Bool isAncestor;
    GfxPortal *queuedParent;
};

struct GfxSModelCachedVertex {
    vec3_t xyz;
    vec3_t normal;
    GfxColor color;
    vec2_t texCoord;
    short unsigned int baseLightingCoords[2];
    vec3_t binormal;
    vec3_t tangent;
};

struct GfxSModelCachedVertexDx7 {
    vec3_t xyz;
    GfxColor color;
    vec2_t texCoord;
};

struct GfxSceneEntity {
    int refCount;
    union GfxModel u;
    const struct centity_s *cent;
    volatile int cullState;
    int surfCount;
    vec3_t curMins;
    vec3_t curMaxs;
    const Material * *materials;
    surfaceType_t *surfs;
};

struct GfxSceneModelCellRef {
    int entIndex;
    vec3_t mins;
    vec3_t maxs;
    intptr_t next;
};

struct GfxSurfaceDynamic {
    int viewCount;
};

struct GfxWorldVertex {
    vec3_t xyz;
    GfxPackedVector normal;
    union GfxColor color;
    vec2_t texCoord;
    vec2_t lmapCoord;
    GfxPackedVector binormal;
    GfxPackedVector tangent;
};

struct GfxWorldVertexData {
    GfxWorldVertex *vertices;
    IDirect3DVertexBuffer9 *worldVb;
};

struct Image_MemUsage {
    int total;
    int lightmap;
    int minspec;
};

#include "qcommon/legacyhacks.h"

struct MaterialArgumentCodeConst {
    short unsigned int index;
    byte firstRow;
    byte rowCount;
};

union MaterialArgumentDef {
    const float16 *literalConst;
    struct MaterialArgumentCodeConst codeConst;
    int codeSampler;
    const char *name;
};

struct MaterialInfo {
    const char *name;
    const char *refImageName;
    short unsigned int hashIndex;
    short unsigned int sortedIndex;
    byte gameFlags;
    byte sortKey;
    byte textureAtlasRowCount;
    byte textureAtlasColumnCount;
    float maxDeformMove;
    byte deformFlags;
    byte usage;
    short unsigned int toolFlags;
    unsigned int locale;
    short unsigned int autoTexScaleWidth;
    short unsigned int autoTexScaleHeight;
    float tessSize;
    int surfaceFlags;
    int contents;
};

struct Material {
    struct MaterialInfo info;
    int stateBits[2];
    short unsigned int textureCount;
    short unsigned int constantCount;
    MaterialTechniqueSet *techniqueSet;
    MaterialTextureDef *textures;
    MaterialConstantDef *constants;
};

struct MaterialPassDx9 {
    MaterialStateMap *stateMap;
    MaterialVertexDeclaration *vertexDecl;
    MaterialShader *vertexShader;
    MaterialShader *pixelShader;
    short unsigned int vertexArgCount;
    short unsigned int pixelArgCount;
    MaterialShaderArgument *vertexArgs;
    MaterialShaderArgument *pixelArgs;
};

struct MaterialShaderArgument {
    short unsigned int type;
    short unsigned int dest;
    union MaterialArgumentDef u;
};

struct MaterialPassDx7 {
    MaterialStateMap *stateMap;
    Bool gridLighting;
    Bool projectToInfinity;
    Bool ambientLighting;
    Bool objectiveGlow;
    Bool fogToBlack;
    byte genTexCoords[2];
    MaterialShaderArgument samplers[2];
    int colorStageBits[8];
    int alphaStageBits[8];
};

union MaterialPassArray {
    MaterialPassDx7 dx7[1];
    MaterialPassDx9 dx9[1];
};

struct MaterialStateMapRule {
    int stateBitsMask[2];
    int stateBitsValue[2];
    int stateBitsSet[2];
    int stateBitsClear[2];
};

struct PortalHeapNode {
    GfxPortal *portal;
    float dist;
};

struct ShadowCandidate {
    int entIndex;
    float weight;
};

struct SunLightParseParams {
    char name[64];
    float ambientScale;
    vec3_t ambientColor;
    float diffuseFraction;
    float sunLight;
    vec3_t sunColor;
    vec3_t diffuseColor;
    Bool diffuseColorHasBeenSet;
    vec3_t angles;
};

struct WaterWritable {
    int frameCount;
};

struct XAnimParent {
    short unsigned int flags;
    short unsigned int children;
};

struct XAnimEntry {
    short unsigned int numAnims;
    short unsigned int parent;
    union { XAnimParts *parts; struct XAnimParent s; } u;
};

struct XAnimParts_s {
    short unsigned int numframes;
    Bool bLoop;
    Bool bDelta;
    float framerate;
    float frequency;
    byte notifyCount;
    short int boneCount;
    short unsigned int *names;
    char *simpleQuatBits;
    XAnimPart *parts;
    XAnimNotifyInfo *notify;
    XAnimDeltaPart *deltaPart;
    const char *name;
    Bool isDefault;
};

struct XAnim_s {
    const char *debugName;
    unsigned int size;
    const char * *debugAnimNames;
    XAnimEntry entries[1];
};

union XAssetHeader {
    struct XAnimParts_s *parts;
    struct XModel *model;
    struct Material *material;
    struct GfxImage *image;
    struct snd_alias_list_s *sound;
    struct SndCurve *sndCurve;
    struct clipMap_t *clipMap;
    struct GfxWorld *world;
    struct GfxLightDef *lightDef;
    struct XAnimParts_s * (*font)[64];
    struct MenuList *menuList;
    struct menuDef_t *menu;
    LocalizeEntry *localize;
    struct WeaponDef *weapon;
    SndDriverGlobals *sndDriverGlobals;
    struct EffectTemplate *fx;
    struct FxImpactTable *impactFx;
    RawFile *rawfile;
    void *data;
};

struct XBlendInfo_s {
    vec3_t offset;
    short int boneOffset;
    short unsigned int boneWeight;
};

struct XBoneInfo_s {
    vec3_t bounds[2];
    vec3_t offset;
    float radiusSquared;
};

struct XModelLodInfo {
    float dist;
    const char *filename;
    short int numsurfs;
    short unsigned int *surfNames;
    XModelSurfs *surfs;
};

struct XModel {
    XModelParts_s *parts;
    XModelLodInfo lodInfo[4];
    XModelCollSurf *collSurfs;
    int numCollSurfs;
    int contents;
    XBoneInfo_s *boneInfo;
    vec3_t mins;
    vec3_t maxs;
    short int numLods;
    short int collLod;
    struct trXSkin_t *xskins;
    int memUsage;
    const char *name;
    unsigned char flags;
    Bool bad;
};

struct XModelSurfs_s {
    XSurface **surfs;
    XPartBits partBits;
};

struct XRigidSurface {
    IDirect3DVertexBuffer9 *vb;
};

struct XVertexInfo_s {
    vec3_t normal;
    byte color[4];
    vec3_t binormal;
    float texCoordX;
    vec3_t tangent;
    float texCoordY;
    vec3_t offset;
    byte numWeights;
    byte boneWeight;
    short int boneOffset;
};

struct ShadowCookie {
    int firstCasterDrawSurf;
    int firstReceiverDrawSurf;
    int firstUnusedDrawSurf;
    D3DMATRIX shadowLookupMatrix;
    vec3_t boxMin;
    vec3_t boxMax;
    GfxViewParms *shadowViewParms;
    float fade;
};

struct ShadowCookieList {
    ShadowCookie cookies[24];
    int cookieCount;
};

struct _DDSCAPS2 {
    DWORD dwCaps;
    DWORD dwCaps2;
    DWORD dwCaps3;
    union { DWORD dwCaps4; DWORD dwVolumeDepth; };
};

struct complex_s {
    float real;
    float imag;
};

struct cplane_s {
    vec3_t normal;
    float dist;
    byte type;
    byte signbits;
    byte pad[2];
};

struct dmaterial_t {
    char material[64];
    int surfaceFlags;
    int contentFlags;
};

struct lump_t {
    int filelen;
    int fileofs;
};

struct dheader_s {
    int ident;
    int version;
    lump_t lumps[39];
};

struct mnode_leaf_t {
    int cluster;
};

struct mnode_node_t {
    cplane_t *plane;
    mnode_t * children[2];
};

union mnode_info_t {
    struct mnode_node_t node;
    struct mnode_leaf_t leaf;
};

struct parseInfo_t {
    char token[1024];
    int lines;
    Bool ungetToken;
    Bool spaceDelimited;
    Bool keepStringQuotes;
    Bool csv;
    Bool negativeNumbers;
    const char *errorPrefix;
    const char *warningPrefix;
    int backup_lines;
    const char *backup_text;
    char parseFile[64];
};

struct r_lightmapMerge_t {
    short int index;
    float shift[2];
    float scale[2];
};

struct refdef_s {
    int x;
    int y;
    int width;
    int height;
    float fov_x;
    float fov_y;
    vec3_t vieworg;
    vec3_t viewaxis[3];
    int time;
    float zNear;
    float blurRadius;
    int viewIndex;
};

struct srfPoly_t {
    surfaceType_t surfaceType;
    MaterialHandle material;
    short unsigned int lmapIndex;
    short unsigned int vertCount;
    GfxWorldVertex *verts;
};

struct GfxBackEndData {
    int frameCount;
    int drawSurfCount;
    GfxDrawSurf drawSurfs[65536];
    int surfPos;
    byte surfsBuffer[131072];
    int entityCount;
    GfxEntity entities[GFX_MAX_ENTITIES];
    int polyCount;
    srfPoly_t polys[2048];
    int polyVertCount;
    GfxWorldVertex polyVerts[8192];
    r_vb_state_t *skinnedCacheVb;
    byte *tempSkinBuf;
    int tempSkinPos;
    int viewParmCount;
    GfxViewParms viewParms[25];
    struct GfxFog fogSettings;
    struct GfxCmdArray commands;
    DebugGlobals debugGlobals;
};

struct sunflare_t {
    Bool hasValidData;
    Material *spriteMaterial;
    Material *flareMaterial;
    float spriteSize;
    float flareMinSize;
    float flareMinDot;
    float flareMaxSize;
    float flareMaxDot;
    float flareMaxAlpha;
    int flareFadeInTime;
    int flareFadeOutTime;
    float blindMinDot;
    float blindMaxDot;
    float blindMaxDarken;
    int blindFadeInTime;
    int blindFadeOutTime;
    float glareMinDot;
    float glareMaxDot;
    float glareMaxLighten;
    int glareFadeInTime;
    int glareFadeOutTime;
    vec3_t sunFxPosition;
};

struct GfxWorld {
    const char *name;
    const char *baseName;
    int nodeCount;
    mnode_t *nodes;
    int surfaceCount;
    GfxSurface *surfaces;
    int skySurfCount;
    int *skyStartSurfs;
    GfxImage *skyImage;
    GfxSamplerState skySamplerState;
    int vertexCount;
    struct GfxWorldVertexData vd;
    struct SunLightParseParams sunParse;
    struct GfxLight sunLight;
    vec3_t sunColorFromBsp;
    int cullGroupCount;
    GfxCullGroup *cullGroups;
    int smodelCount;
    GfxStaticModelInstance *smodelInsts;
    int cellCount;
    GfxCell *cells;
    int lightmapCount;
    GfxLightmapArray *lightmaps;
    GfxImage *smodelLightingImage;
    vec3_t smodelLightingLookupScale;
    struct GfxLightGrid lightGrid;
    vec4_t (*smodelLightingColorTable)[6];
    float *smodelLightingSunVisTable;
    int modelCount;
    GfxBrushModel *models;
    vec3_t mins;
    vec3_t maxs;
    unsigned int checksum;
    int materialMemoryCount;
    MaterialMemory *materialMemory;
    struct sunflare_t sun;
    vec4_t outdoorLookupMatrix[4];
    GfxImage *outdoorImage;
};

struct trStatistics_t {
    int c_indexes;
    int c_fxIndexes;
    int c_viewIndexes;
    int c_shadowIndexes;
    int c_vertexes;
    int c_batches;
    int c_refents;
    float dc;
    struct Image_MemUsage c_imageUsage;
};

struct trXSkin_t {
    MaterialHandle *materialHandles;
};

struct trace_t {
    float fraction;
    vec3_t normal;
    int surfaceFlags;
    int contents;
    const char *material;
    short unsigned int entityNum;
    short unsigned int partName;
    short unsigned int partGroup;
    byte allsolid;
    byte startsolid;
};

struct trajectory_t {
    trType_t trType;
    int trTime;
    int trDuration;
    vec3_t trBase;
    vec3_t trDelta;
};

struct entityState_s {
    int number;
    int eType;
    int eFlags;
    struct trajectory_t pos;
    trajectory_t apos;
    int time;
    int time2;
    vec3_t origin2;
    vec3_t angles2;
    int otherEntityNum;
    int attackerEntityNum;
    int groundEntityNum;
    int constantLight;
    int loopSound;
    int surfType;
    union { int brushmodel; int item; int xmodel; } index;
    int clientNum;
    int iHeadIcon;
    int iHeadIconTeam;
    int solid;
    int eventParm;
    int eventSequence;
    int events[4];
    int eventParms[4];
    int weapon;
    int legsAnim;
    int torsoAnim;
    float leanf;
    union { int scale; int eventParm2; };
    int dmgFlags;
    int animMovetype;
    float fTorsoHeight;
    float fTorsoPitch;
    float fWaistPitch;
};

struct centity_s {
    entityState_t currentState;
    entityState_t nextState;
    Bool nextValid;
    byte cullIn;
    Bool bMuzzleFlash;
    Bool bTrailMade;
    int previousEventSequence;
    int miscTime;
    vec3_t lerpOrigin;
    vec3_t lerpAngles;
    vec3_t lightingOrigin;
    int dl_time;
    MaterialHandle voiceChatSprite;
    int voiceChatSpriteTime;
    struct XAnimTree_s *tree;
    int localClientNum;
};

struct water_t {
    struct WaterWritable writable;
    complex_t *H0;
    float *wTerm;
    int M;
    int N;
    float Lx;
    float Lz;
    float gravity;
    float windvel;
    vec2_t winddir;
    float amplitude;
    vec4_t codeConstant;
    GfxImage *image;
};

struct GfxCmdDrawTextInSpace {
    GfxCmdHeader header;
    vec3_t org;
    FontHandle font;
    vec3_t xPixelStep;
    vec3_t yPixelStep;
    GfxColor color;
    char text[4];
};

struct GfxMarkFragment {
    MaterialHandle markMaterial;
    short unsigned int lmapIndex;
    byte pointCount;
    int firstPoint;
};

struct SkinBuffers {
    DObjSkelMat matArrayBuf[128];
    union { GfxSModelCachedVertexDx7 dx7[512]; GfxSModelCachedVertex dx9[512]; } verts;
};

struct infoParm_t {
    char *name;
    int clearSolid;
    int surfaceFlags;
    int contents;
    int toolFlags;
};

struct ParseThreadInfo {
    parseInfo_t parseInfo[16];
    int parseInfoNum;
    const char *tokenPos;
    const char *prevTokenPos;
    char line[1024];
};

struct GfxCmdApplyLatePostEffects {
    GfxCmdHeader header;
    float blurRadius;
};

struct GfxImageFilter {
    int passCount;
    GfxImageFilterPass passes[16];
    GfxImage *sourceImage;
    GfxRenderTargetId finalTarget;
    GfxRenderTargetId pingPongTargets[2];
};

struct GfxDebugPlume {
    vec3_t origin;
    vec4_t color;
    int score;
    int startTime;
    int duration;
};

struct GfxDebugPoly {
    vec4_t color;
    int firstVert;
    int vertCount;
};

struct GfxVertex {
    vec4_t xyzw;
    vec3_t normal;
    GfxColor color;
    vec2_t texCoord;
    vec3_t binormal;
    vec3_t tangent;
};

struct GfxVertexDx7 {
    vec3_t xyz;
    vec3_t normal;
    GfxColor color;
    vec2_t texCoord;
};

struct GfxWorldVertexDx7 {
    vec3_t xyz;
    GfxColor color;
    vec2_t texCoord;
    vec2_t lmapCoord;
};

struct trDebugLine_t {
    vec3_t start;
    vec3_t end;
    vec4_t color;
    qboolean depthTest;
};

struct trDebugString_t {
    vec3_t xyz;
    vec4_t color;
    float scale;
    char text[96];
};

struct XSurface_s {
    byte tileMode;
    short int vertCount;
    short int triCount;
    short int boneOffset;
    int (*triIndices)[4];
    XVertexBuffer *verts;
    struct XRigidSurface surfRigid;
    IDirect3DIndexBuffer9 *indexBuffer;
};

struct XVertexBuffer {
    XVertexInfo v;
    XBlendInfo w[1];
};

enum DpvsClipChildren {
    DPVS_DONT_CLIP_CHILDREN = 0,
    DPVS_CLIP_CHILDREN = 1
};

enum FogColorSrcEnum {
    FOG_COLOR_SRC_UNSPECIFIED = 0,
    FOG_COLOR_SRC_STANDARD = 1,
    FOG_COLOR_SRC_BLACK = 2
};

enum MtlParseSuccess {
    MTL_PARSE_SUCCESS = 0,
    MTL_PARSE_NO_MATCH = 1,
    MTL_PARSE_ERROR = 2
};

struct BuiltInMaterialTable {
    const char *name;
    Material **material;
};

struct DSurface_s {
    short int modelIndex;
    short int subMatIndex;
};

struct DiskGfxVertex {
    vec3_t xyz;
    vec3_t normal;
    byte color[4];
    vec2_t texCoord;
    vec2_t lmapCoord;
    vec3_t tangent;
    vec3_t binormal;
};

struct DiskTriangleSoup {
    short unsigned int materialIndex;
    short unsigned int lightmapIndex;
    int firstVertex;
    short unsigned int vertexCount;
    short unsigned int indexCount;
    int firstIndex;
};

struct FxMemMgr_Emitter {
    int _placeholder;
};

struct GfxAabbTree {
    vec3_t mins;
    vec3_t maxs;
    int surfaceCount;
    int startSurfIndex;
    int staticModelCount;
    int *staticModels;
    int childCount;
    struct GfxAabbTree *children;
};

struct GfxCachedShaderText {
    const char *name;
    const char *text;
    int textSize;
};

struct GfxCell {
    struct GfxCellWritable writable;
    vec3_t mins;
    vec3_t maxs;
    GfxAabbTree *aabbTree;
    int portalCount;
    GfxPortal *portals;
    int cullGroupCount;
    int *cullGroups;
    int occluderCount;
    GfxOccluder * *occluders;
    GfxSceneModelCellRef *modelRefs;
};

struct GfxCmdDrawSunPostEffects {
    GfxCmdHeader header;
    int viewIndex;
};

struct GfxCullGroup {
    vec3_t mins;
    vec3_t maxs;
    int surfaceCount;
    int startSurfIndex;
};

struct GfxImageFileHeader {
    char tag[3];
    byte version;
    byte format;
    byte flags;
    short int dimensions[3];
    int fileSizeForPicmip[4];
};

struct GfxLightGridColors {
    byte rgb[3][8];
};

struct GfxLightGridPoint {
    unsigned int xyzHighBits;
    unsigned char xyzLowBitsAndSunVisible;
    unsigned char needsTrace;
    short unsigned int colorsIndex;
};

struct GfxModelRigidSurface {
    GfxModelSurface surf;
    vec3_t boneAxis[4];
};

struct GfxModelSkinnedSurface {
    struct GfxModelSurface surf;
    int skinnedCachedOffset;
    union { void *variant; GfxVertexDx7 *dx7; GfxVertex *dx9; } skinnedVert;
};

struct GfxOccluder {
    int planeCount;
    DpvsPlane *planes;
    int edgeCount;
    GfxOccluderEdge *edges;
    int vertexCount;
    vec3_t *vertices;
    int ignoreStackLevel;
    int viewPlaneCount;
    DpvsPlane *viewPlanes;
};

struct GfxOccluderEdge {
    DpvsPlane * plane[2];
    vec3_t * vertex[2];
};

struct GfxPortal {
    struct GfxPortalWritable writable;
    struct DpvsPlane plane;
    GfxCell *cell;
    vec3_t *vertices;
    byte vertexCount;
    byte hullPointCount;
    vec2_t *hullPoints;
    vec3_t hullAxis[2];
};

struct GfxScene {
    int viewCount;
    struct GfxSceneDef def;
    int dlightCount;
    GfxLight dlights[32];
    Bool dlightCulled[32];
    int drawSurfCount;
    GfxDrawSurf *drawSurfs;
    int polyCount;
    GfxSceneEntity sceneEnts[2046];
    int sceneEntMaterialCount;
    const Material * sceneMaterials[4096];
};

struct DpvsScene {
    GfxSceneModelCellRef modelRefs[4096];
    int modelRefCount;
};

struct GfxStateOverride {
    int stateBitsMaskClear[2];
    int stateBitsMaskSet[2];
};

struct GfxStaticSurface;

struct GfxStaticModelSurfaceCached {
    int baseVertIndex;
    int smodelIndex;
    const XSurface *xsurf;
    GfxStaticSurface *surface;
};

struct GfxStaticSurface {
    GfxStaticModelSurfaceCached *cachedLods[4];
};

struct GfxStaticModelCachedSurface {
    GfxModelSurface surf;
    GfxStaticModelSurfaceCached *surface;
    GfxEntity *ent;
};

struct SkinStaticModelCachedCmd {
    GfxStaticModelSurfaceCached *cached;
    int smodelIndex;
    const Material *material;
};

struct static_model_node_list_t {
    intptr_t prev;
    intptr_t next;
};

union static_model_leaf_t {
    GfxStaticModelSurfaceCached surf;
    static_model_node_list_t freenode;
};

struct static_model_node_t {
    short usedVerts;
    Bool inuse;
    byte reserved;
};

struct static_model_tree_list_t {
    intptr_t prev;
    intptr_t next;
};

struct static_model_tree_t {
    static_model_tree_list_t usedlist;
    int frameCount;
    static_model_node_t nodes[31];
    static_model_leaf_t leafs[16];
};

struct static_model_cache_t {
    static_model_tree_t trees[128];
    static_model_node_list_t freelist[5];
    static_model_tree_list_t usedlist;
    struct { int allocatedVerts; int usedVerts; } stats;
};

struct GfxStaticModelDynamic {
    int viewCount;
    GfxStaticSurface *staticSurfs;
};

struct GfxStaticModelInstance {
    float cullDist;
    vec3_t origin;
    struct XModel *model;
    vec3_t mins;
    vec3_t maxs;
    vec3_t axis[3];
    float scale;
    vec3_t baseLightingCoords;
};

struct GfxSurface {
    const Material *material;
    short unsigned int lightmapIndex;
    short unsigned int sortGroup;
    union { surfaceType_t *data; srfTriangles_t *tris; };
};

struct GfxCmdDrawText {
    GfxCmdHeader header;
    float x;
    float y;
    FontHandle font;
    float xScale;
    float yScale;
    GfxColor color;
    int style;
    int cursorPos;
    char cursor;
    int maxChars;
    char text[3];
};

struct MtlStateMapBitGroup {
    const char *name;
    const MtlStateMapBitName *bitNames;
    int stateBitsMask[2];
};

struct MtlStateMapBitName {
    const char *name;
    int bits;
};

struct MtlTextureFunctionDx7 {
    const char *name;
    int enumerant;
    int argCount;
    MtlTextureFunctionValidDx7 valid;
};

struct OutdoorGlob {
    vec3_t bbox[2];
    vec3_t scale;
    vec3_t invScale;
    vec3_t add;
    byte *pic;
};

struct PassOptionDx7 {
    const char *name;
    size_t valueOffset;
};

struct PointLightPartition {
    const GfxLight *light;
    int firstDrawSurf;
    int drawSurfCount;
};

struct ShadowCookieGlob {
    float weightCap;
    int lastTime;
};

struct SkinRigidXModelCmd {
    surfaceType_t *surfs;
    int surfCount;
    GfxEntity *e;
    DObjAnimMat mat;
};

struct SkinXModelCmd {
    surfaceType_t *surfs;
    GfxEntity *e;
    const DObjAnimMat *mat;
    int surfacePartBits[4];
    byte surfCount;
    byte boneCount;
    byte matOffset[64];
};

struct WaveletHuffmanDecode {
    short int value;
    short int bits;
};

struct WaterGlob {
    complex_t H[16384];
    byte pixels[65536];
};

struct mnode_t {
    int contents;
    int parent;
    int cellIndex;
    union mnode_info_t u;
};

struct r_globals_load_t {
    GfxOccluder * *occluderIndices;
    int *cullGroupIndices;
    GfxOccluder *occluders;
    vec3_t *portalVerts;
    GfxAabbTree *aabbTrees;
    int aabbTreeCount;
};

struct r_lightmapGroup_t {
    int wideCount;
    int highCount;
};

struct GfxBspLoad {
    const dheader_t *header;
    const byte *fileBase;
    int fileSize;
    const dmaterial_t *materials;
    int materialCount;
    r_lightmapMerge_t lmapMergeInfo[32];
};

struct GfxDebugFrameGlob {
    GfxCmdArray *restoreCmdList;
    GfxBackEndData *restoreFrontEndDataOut;
    Bool restoreSkinnedCache;
    GfxBackEndData frontEndDataOut;
};

struct srfTriangles_t {
    surfaceType_t surfaceType;
    vec3_t bounds[2];
    int firstVertex;
    short unsigned int vertexCount;
    short unsigned int indexCount;
    int (*indices)[4];
};

struct stream_dest_info_t {
    BYTE Usage;
    BYTE UsageIndex;
};

struct stream_source_info_t {
    BYTE Stream;
    BYTE Offset;
    BYTE Type;
};

struct r_globals_t {
    Bool registered;
    Bool forbidDelayLoadImages;
    Bool ignorePrecacheErrors;
    vec3_t viewOrg;
    vec3_t viewDir;
    int frameCountInternal;
    int markCount;
    int totalImageMemory;
    Material * materialHashTable[1024];
    int sceneWaterMapSetupsCount;
    water_t sceneWaterMapSetups[16];
    GfxFog fogSettings[5];
    int fogIndex;
    float sinTable[1024];
    complex_t fftTrigTable[256];
    int fftBitswap[256];
    struct DObj_s *modelDObj;
    char modelDObjBuf[100];
    trStatistics_t *stats;
    struct GfxLodParms lodParms;
    const GfxViewParms *debugViewParms;
    GfxStaticModelDynamic *smodelDyncs;
    GfxSurfaceDynamic *surfaces;
    GfxCullGroupDynamic *cullGroups;
};

struct MaterialConstantDefObj {
    const char *name;
    vec4_t literal;
};

struct MaterialStateMap {
    const char *name;
    const MaterialStateMapRuleSet * ruleSet[11];
};

struct MaterialStateMapRuleSet {
    int ruleCount;
    MaterialStateMapRule rules[1];
};

struct MaterialStreamRouting {
    MaterialStreamSource source;
    MaterialStreamDest dest;
};

struct MaterialTechnique {
    const char *name;
    short unsigned int flags;
    short unsigned int passCount;
    union MaterialPassArray passArray;
};

struct MaterialTechniqueSet {
    const char *name;
    MaterialTechnique * techniques[34];
};

struct MaterialVertexDeclaration {
    MaterialStreamRouting *data;
    int streamCount;
    struct IDirect3DVertexDeclaration9 *decl[4];
};

struct MaterialWaterDef {
    int textureWidth;
    float horizontalWorldLength;
    float verticalWorldLength;
    float amplitude;
    float windSpeed;
    vec2_t windDirection;
    water_t *map;
};

struct XModelCollSurf_s {
    XModelCollTri *collTris;
    int numCollTris;
    vec3_t mins;
    vec3_t maxs;
    int boneIdx;
    int contents;
    int surfFlags;
};

struct XModelCollTri_s {
    vec4_t plane;
    vec4_t svec;
    vec4_t tvec;
};

enum errorParm_t;
typedef struct XAnim_s XAnim;

struct XAnimTree_s {
    XAnim *anims;
    short unsigned int entnum;
    Bool bAbs;
    Bool bUseGoalWeight;
    short unsigned int infoArray[1];
};
