// Renderer types. Included from universal/q_types.h.
#pragma once
typedef struct GfxCmdDrawLines GfxCmdDrawLines;
typedef struct GfxCmdDrawPoints GfxCmdDrawPoints;
typedef struct GfxCmdDrawSprite GfxCmdDrawSprite;
typedef struct GfxCmdDrawTriangles GfxCmdDrawTriangles;
typedef struct GfxCmdSetStencilRefValue GfxCmdSetStencilRefValue;
typedef struct GfxCmdStencilPlanes GfxCmdStencilPlanes;
typedef struct SunFlareDynamic SunFlareDynamic;
typedef struct r_backEndGlobals_t r_backEndGlobals_t;
#ifndef COD2_SDK_TYPES
struct GfxCmdDrawTriangles {
    GfxCmdHeader header;
    const Material *material;
    MaterialTechniqueType techType;
    short int indexCount;
    short int vertexCount;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdSetStencilRefValue {
    GfxCmdHeader header;
    int refValue;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdStencilPlanes {
    GfxCmdHeader header;
    vec_t nearDist;
    int planeCount;
    vec_t planeDists[1];
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdDrawSprite {
    GfxCmdHeader header;
    Material *material;
    GfxColor rgbaColor;
    vec3_t pos;
    float radius;
    float minScreenRadius;
    int renderFxFlags;
};
#endif
#ifndef COD2_SDK_TYPES
struct SunFlareDynamic {
    float flareIntensity;
    float currentBlind;
    float currentGlare;
    int lastTime;
    Bool error;
    float cumulVisibility;
    float lastVisibility;
    float lastDot;
    int hitNum;
    IDirect3DQuery9 * sunQuery[2];
    Bool sunQueryIssued[2];
};
#endif
enum GfxOptimizedVertexSource {
    OPT_VERTS_NONE = 0,
    OPT_VERTS_WORLD = 1,
    OPT_VERTS_SMC = 2,
    OPT_VERTS_COUNT = 3
};
enum MaterialVertexDeclType {
    VERTDECL_GENERIC = 0,
    VERTDECL_WORLD = 1,
    VERTDECL_POS_TEX = 2,
    VERTDECL_STATICMODELCACHE = 3,
    VERTDECL_COUNT = 4
};
#ifndef COD2_SDK_TYPES
struct GfxBackEndLightSettings {
    vec4_t position;
    vec4_t ambient;
    vec4_t color;
    vec4_t specular;
    GfxLightDef *def;
};
#endif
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
#ifndef COD2_SDK_TYPES
struct GfxEntityLighting {
    int viewCount;
    float sunVisibility;
    vec4_t colorForDir[6];
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxPointVertex {
    vec3_t xyz;
    byte color[4];
};
#endif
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
struct Glyph {
    short unsigned int letter;
    signed char x0;
    signed char y0;
    byte dx;
    byte pixelWidth;
    byte pixelHeight;
    float s0;
    float t0;
    float s1;
    float t1;
};
struct Font_s {
    const char *name;
    int pixelHeight;
    int glyphCount;
    MaterialHandle material;
    Glyph *glyphs;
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
#ifndef COD2_SDK_TYPES
struct GfxCmdDrawLines {
    GfxCmdHeader header;
    short int lineCount;
    short int width;
    GfxPointVertex verts[2];
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdDrawPoints {
    GfxCmdHeader header;
    short int pointCount;
    short int size;
    GfxPointVertex verts[1];
};
#endif
#ifndef COD2_SDK_TYPES
struct r_backEndGlobals_t {
    vec4_t codeConsts[59];
    int frameCount;
    int viewCount;
    GfxSceneDef sceneDef;
    const GfxViewParms *viewParms;
    GfxLodParms lodParms;
    GfxViewport sceneViewport;
    D3DMATRIX viewProjectionMatrix;
    int tileIndex;
    int tileCount;
    int width;
    int height;
    GfxEntity *currentEntity;
    GfxEntityLighting *currentEntityLighting;
    GfxEntity worldEntity;
    Bool viewportIsDirty;
    Bool projection2D;
    GfxSamplerState defaultSamplerState;
    GfxColor color_axis;
    GfxColor color_allies;
    GfxColor fogColor;
    int glowIndexFirst;
    int glowCount;
    GfxImage * glowImage[2];
    float texScrollAmountDx7;
    GfxCodeMatrices codeMatrixStack[3];
    int codeMatrixStackLevel;
    GfxRenderTargetId resolvedPostSunTarget;
    GfxRenderTargetId resolvedSceneTarget;
    GfxImage *currentFeedbackImage;
    GfxBackEndLightSettings light[2];
    GfxEntityLighting entityLighting[2046];
    D3DMATRIX shadowLookupMatrix;
    FontHandle debugFont;
};
#endif

#ifndef GFX_XSURFACE_TYPES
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
#endif
struct XVertexBuffer {
    XVertexInfo v;
    XBlendInfo w[1];
};

typedef struct BuiltInMaterialTable BuiltInMaterialTable;
typedef struct DSurface_s DSurface_s;
typedef struct DiskGfxVertex DiskGfxVertex;
typedef struct DiskTriangleSoup DiskTriangleSoup;
typedef struct DxCapsCheckBits DxCapsCheckBits;
typedef struct DxCapsCheckInteger DxCapsCheckInteger;
typedef struct DxStencilDecode DxStencilDecode;
typedef struct DxTextureOpDecode DxTextureOpDecode;
typedef struct DxTextureStageEnums DxTextureStageEnums;
typedef struct FxMemMgr_Emitter FxMemMgr_Emitter;
typedef struct GfxAabbTree GfxAabbTree;
typedef struct GfxCachedShaderText GfxCachedShaderText;
typedef struct GfxCell GfxCell;
typedef struct GfxCmdCall GfxCmdCall;
typedef struct GfxCmdClearScreen GfxCmdClearScreen;
typedef struct GfxCmdDrawSunPostEffects GfxCmdDrawSunPostEffects;
typedef struct GfxCmdDrawSurfs GfxCmdDrawSurfs;
typedef struct GfxCmdSetClipPlanes GfxCmdSetClipPlanes;
typedef struct GfxCmdSetLightProperties GfxCmdSetLightProperties;
typedef struct GfxCmdSetMaterialColor GfxCmdSetMaterialColor;
typedef struct GfxCmdSetRenderTarget GfxCmdSetRenderTarget;
typedef struct GfxCmdStretchRaw GfxCmdStretchRaw;
typedef struct GfxCmdStretchPic GfxCmdStretchPic;
typedef struct GfxCullGroup GfxCullGroup;
typedef struct GfxImageFileHeader GfxImageFileHeader;
typedef struct GfxLightGridColors GfxLightGridColors;
typedef struct GfxLightGridPoint GfxLightGridPoint;
typedef struct GfxLightDef GfxLightDef;
typedef struct GfxModelRigidSurface GfxModelRigidSurface;
typedef struct GfxModelSkinnedSurface GfxModelSkinnedSurface;
typedef struct GfxOccluder GfxOccluder;
typedef struct GfxOccluderEdge GfxOccluderEdge;
typedef struct GfxPortal GfxPortal;
typedef struct GfxRenderCommandExecState GfxRenderCommandExecState;
typedef struct GfxScene GfxScene;
typedef struct DpvsScene DpvsScene;
typedef struct GfxStateOverride GfxStateOverride;
typedef struct GfxStaticModelDynamic GfxStaticModelDynamic;
typedef struct GfxStaticModelInstance GfxStaticModelInstance;
typedef struct GfxSurface GfxSurface;
typedef struct GfxCmdSetViewport GfxCmdSetViewport;
typedef struct ImageList ImageList;
typedef struct GfxCmdDrawText GfxCmdDrawText;
typedef struct MtlStateMapBitGroup MtlStateMapBitGroup;
typedef struct MtlStateMapBitName MtlStateMapBitName;
typedef struct MtlTextureFunctionDx7 MtlTextureFunctionDx7;
typedef struct OutdoorGlob OutdoorGlob;
typedef struct PassOptionDx7 PassOptionDx7;
typedef struct PointLightPartition PointLightPartition;
typedef struct ShadowCookieGlob ShadowCookieGlob;
typedef struct SkinRigidXModelCmd SkinRigidXModelCmd;
typedef struct SkinXModelCmd SkinXModelCmd;
typedef struct WaveletDecode WaveletDecode;
typedef struct WaveletHuffmanDecode WaveletHuffmanDecode;
typedef struct GfxCmdSetShadowCookie GfxCmdSetShadowCookie;
typedef struct DxState DxState;
typedef struct WaterGlob WaterGlob;
typedef struct mnode_t mnode_t;
typedef struct r_global_permanent_t r_global_permanent_t;
typedef struct r_globals_load_t r_globals_load_t;
typedef struct r_lightmapGroup_t r_lightmapGroup_t;
typedef struct GfxBspLoad GfxBspLoad;
typedef struct GfxDebugFrameGlob GfxDebugFrameGlob;
typedef struct srfTriangles_t srfTriangles_t;
typedef struct stream_dest_info_t stream_dest_info_t;
typedef struct stream_source_info_t stream_source_info_t;
typedef struct DxGlobals DxGlobals;
typedef struct r_globals_t r_globals_t;
typedef struct MaterialConstantDefObj MaterialConstantDefObj;
typedef struct MaterialShader MaterialShader;
typedef struct MaterialStateMap MaterialStateMap;
typedef struct MaterialStateMapRuleSet MaterialStateMapRuleSet;
typedef struct MaterialStreamRouting MaterialStreamRouting;
typedef struct MaterialTechnique MaterialTechnique;
typedef struct MaterialTechniqueSet MaterialTechniqueSet;
typedef struct MaterialVertexDeclaration MaterialVertexDeclaration;
typedef struct MaterialWaterDef MaterialWaterDef;
#ifndef COD2_SDK_TYPES
enum D3DXINCLUDE_TYPE {
    D3DXINC_LOCAL = 0,
    D3DXINC_SYSTEM = 1,
    D3DXINC_FORCE_DWORD = 2147483647
};
#endif
enum DpvsClipChildren {
    DPVS_DONT_CLIP_CHILDREN = 0,
    DPVS_CLIP_CHILDREN = 1
};
enum FogColorSrcEnum {
    FOG_COLOR_SRC_UNSPECIFIED = 0,
    FOG_COLOR_SRC_STANDARD = 1,
    FOG_COLOR_SRC_BLACK = 2
};
enum GfxDrawGroupType {
    R_DRAWGROUP_DEPTH_PREPASS = 0,
    R_DRAWGROUP_SHADOW_COOKIE = 1,
    R_DRAWGROUP_WORLD_SUN = 2,
    R_DRAWGROUP_WORLD_REMAINDER = 3,
    R_DRAWGROUP_POST_AA = 4,
    R_DRAWGROUP_COUNT = 5
};
enum MaterialShaderType {
    MTL_VERTEX_SHADER = 0,
    MTL_PIXEL_SHADER = 1
};
enum MtlParseSuccess {
    MTL_PARSE_SUCCESS = 0,
    MTL_PARSE_NO_MATCH = 1,
    MTL_PARSE_ERROR = 2
};
enum RenderTargetUsage {
    RENDERTARGET_USAGE_RENDER = 0,
    RENDERTARGET_USAGE_TEXTURE = 1,
    RENDERTARGET_USAGE_READBACK = 2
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
struct DxCapsCheckBits {
    int offset;
    DWORD setBits;
    DWORD clearBits;
    DxCapsResponse response;
    const char *msg;
};
struct DxCapsCheckInteger {
    int offset;
    int min;
    int max;
    DxCapsResponse response;
    const char *msg;
};
struct DxStencilDecode {
    int shift;
    D3DRENDERSTATETYPE renderState;
};
struct DxTextureOpDecode {
    DWORD enumerant;
    int usedArgs;
};
struct DxTextureStageEnums {
    D3DTEXTURESTAGESTATETYPE op;
    D3DTEXTURESTAGESTATETYPE arg[3];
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
struct GfxCmdCall {
    struct GfxCmdHeader header;
    const void *subCmd;
};
#ifndef COD2_SDK_TYPES
struct GfxCmdClearScreen {
    GfxCmdHeader header;
    byte whichToClear;
    byte stencil;
    float depth;
    vec4_t color;
};
#endif
struct GfxCmdDrawSunPostEffects {
    GfxCmdHeader header;
    int viewIndex;
};
#ifndef COD2_SDK_TYPES
struct GfxCmdDrawSurfs {
    GfxCmdHeader header;
    GfxDrawSurfOrder order;
    GfxDrawSurf *drawSurfs;
    int drawSurfCount;
    MaterialTechniqueType techType;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdSetClipPlanes {
    GfxCmdHeader header;
    int clipPlaneCount;
    vec4_t clipPlanes[1];
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdSetLightProperties {
    GfxCmdHeader header;
    int lightIndex;
    vec4_t position;
    vec4_t ambient;
    vec4_t color;
    vec4_t specular;
    GfxLightDef *lightDef;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdSetMaterialColor {
    GfxCmdHeader header;
    vec4_t color;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdSetRenderTarget {
    GfxCmdHeader header;
    GfxRenderTargetId renderTargetId;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdStretchRaw {
    GfxCmdHeader header;
    int x;
    int y;
    int w;
    int h;
    int cols;
    int rows;
    const byte *data;
    int client;
    qboolean dirty;
};
#endif
#ifndef COD2_SDK_TYPES
struct GfxCmdStretchPic {
    GfxCmdHeader header;
    const Material *material;
    float x;
    float y;
    float w;
    float h;
    float s0;
    float t0;
    float s1;
    float t1;
    GfxColor color;
};
#endif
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
#ifndef COD2_SDK_TYPES
struct GfxLightDef {
    GfxLightType type;
    struct GfxLightImage cookie;
    GfxLightImage attenuation;
    const char *name;
};
#endif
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
#ifndef COD2_SDK_TYPES
struct GfxRenderCommandExecState {
    const void *cmd;
    int stackPos;
    const void * retCmd[2];
};
#endif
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
struct GfxStaticModelDynamic {
    int viewCount;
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
#ifndef COD2_SDK_TYPES
struct GfxCmdSetViewport {
    GfxCmdHeader header;
    GfxViewport viewport;
};
#endif
#ifndef COD2_SDK_TYPES
struct ImageList {
    int count;
    GfxImage * image[2048];
};
#endif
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
#ifndef COD2_SDK_TYPES
struct WaveletDecode {
    short unsigned int value;
    short unsigned int bit;
    const byte *data;
    int width;
    int height;
    int channels;
    int bpp;
    int mipLevel;
    Bool dataInitialized;
};
#endif
struct WaveletHuffmanDecode {
    short int value;
    short int bits;
};
#ifndef COD2_SDK_TYPES
struct GfxCmdSetShadowCookie {
    GfxCmdHeader header;
    D3DMATRIX lookupMatrix;
    float fade;
};
#endif
#ifndef COD2_SDK_TYPES
struct DxState {
    vec4_t vertexShaderConsts[256];
    vec4_t pixelShaderConsts[256];
    int refStateBits[2];
    int activeStateBits[2];
    int stencilRefValue;
    int refColorStageBits[8];
    int refAlphaStageBits[8];
    int activeColorStageBits[8];
    int activeAlphaStageBits[8];
    Bool gridLighting;
    byte genTexCoords[2];
    GfxRenderTargetId renderTargetId;
    int renderTargetWidth;
    int renderTargetHeight;
    GfxViewportBehavior viewportBehavior;
    IDirect3DSurface9 *renderTargetSurface;
    IDirect3DSurface9 *depthStencilSurface;
    D3DVIEWPORT9 viewport;
    Bool viewportIsNull;
    IDirect3DIndexBuffer9 *indexBuffer;
    struct { IDirect3DVertexBuffer9 *vb; int offset; int stride; } streams[1];
    volatile IDirect3DIndexBuffer9 *indexBufferDeselecting;
    volatile IDirect3DVertexBuffer9 *vertexBufferDeselecting;
    byte samplerState[16];
    const GfxImage * samplerImage[16];
    DWORD textureColorArg;
    IDirect3DPixelShader9 *pixelShader;
    IDirect3DVertexShader9 *vertexShader;
    IDirect3DVertexDeclaration9 *vertexDecl;
    DWORD fvf;
    byte alphaRef;
    D3DCOLOR textureFactor;
    D3DCOLOR ambientColor;
    int clipPlaneCount;
    struct { union GfxColor color; D3DFOGMODE mode; float start; float end; float density; } fog;
};
#endif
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
#ifndef COD2_SDK_TYPES
struct r_global_permanent_t {
    qboolean materialLoaded;
    int materialCount;
    Material * sortedMaterials[4096];
    GfxImage *whiteImage;
    GfxImage *blackImage;
    GfxImage *identityNormalMapImage;
    GfxImage *specularityImage;
    GfxImage *lightmapWeightsImage;
    GfxImage * lightGridWeightsImage[2];
    GfxImage *outdoorImage;
    GfxLightDef *dlightDef;
    Material *defaultMaterial;
    Material *rawMaterial;
    Material *stencilPlaneMaterial;
    Material *whiteMaterial;
    Material *additiveMaterial;
    Material *pointMaterial;
    Material *lineMaterial;
    Material *clearAlphaStencilMaterial;
    Material *shadowClearMaterial;
    Material *shadowCookieOverlayMaterial;
    Material *shadowCookieBlurMaterial;
    Material *glareBlindMaterial;
    Material *normalFillMaterial;
    Material *alphaBlendFillMaterial;
    Material *alphaTestPassFillMaterial;
    Material *alphaTestFailFillMaterial;
    Material *additiveFillMaterial;
    Material *depthOnlyFillMaterial;
    Material *stencilOneSideKeepFillMaterial;
    Material *stencilOneSideRejectFillMaterial;
    Material *stencilTwoSideKeepFillMaterial;
    Material *stencilTwoSideRejectFillMaterial;
    Material *phongBumpFillMaterial;
    Material *phongBumpSpecFillMaterial;
    Material *colorChannelMixerMaterial;
    Material *frameColorDebugMaterial;
    Material *frameAlphaDebugMaterial;
    GfxImage *rawImage;
    GfxWorld *world;
    GfxImage *sunHalfAngleImage;
    GfxImage *waterColorImage;
    Material *feedbackReplaceMaterial;
    Material *feedbackBlendMaterial;
    Material * symmetricFilterMaterial[8];
    Material *shellShockMaterial;
    Material *glowSetupMaterial;
    Material *glowApplySkyBleedMaterial;
    Material *glowApplyBloomMaterial;
    int savedScreenTime;
    MaterialTextureDef rawTexdef;
};
#endif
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
#ifndef COD2_SDK_TYPES
struct DxGlobals {
    HINSTANCE hinst;
    IDirect3D9 *d3d9;
    void (*device)();
    UINT adapterIndex;
    D3DFORMAT backBufferFormat;
    int displayModeCount;
    D3DDISPLAYMODE displayModes[256];
    const char * resolutionNameTable[257];
    const char * refreshRateNameTable[257];
    char modeText[5120];
    int gpuSync;
    D3DMULTISAMPLE_TYPE multiSampleType;
    DWORD multiSampleQuality;
    GfxRenderTarget renderTargets[12];
    IDirect3DSurface9 *singleSampleDepthStencilSurface;
    short unsigned int cubemapShotRes;
    short unsigned int cubemapShotPixelBorder;
    Bool deviceLost;
    Bool inScene;
    short unsigned int feedbackWidth;
    short unsigned int feedbackHeight;
    int targetWindowIndex;
    int windowCount;
    GfxWindowTarget windows[4];
    int flushGpuQueryCount;
    IDirect3DQuery9 *flushGpuQuery;
    int gpuSyncDelay;

    Bool flushGpuQueryIssued;
    Bool capsMinFilterBit;
    Bool capsMagFilterBit;
    int samplerMinFilter;
    int samplerMagFilter;
    int anisotropy;
    int maxAnisotropy;
    int maxClipPlanes;
    Bool stencilTwoSided;
    Bool stencilWrap;
    Bool slopeScaleDepthBias;
    Bool canMipCubemaps;
    Bool hasBlendOp;
    Bool hasSeparateAlphaBlend;
    Bool hasTransparencyMsaa;
    r_ib_state_t dynamicIndexBufferPool[1];
    r_ib_state_t *dynamicIndexBuffer;
    r_vb_state_t skinnedCacheVbPool[1];
    r_vb_state_t dynamicVertexBufferPool[1];
    r_vb_state_t *dynamicVertexBuffer;
    IDirect3DVertexBuffer9 *particleCloudVertexBuffer;
    IDirect3DIndexBuffer9 *particleCloudIndexBuffer;
    byte *skinnedCacheLockAddr;
    IDirect3DVertexBuffer9 *smodelCacheVb;
    r_index_t *smodelCacheIndices;
    int dynamicBufferFrame;

    int smpFrame;
};
#endif
struct r_globals_t {
    int viewCountStart;
    Bool inFrame;
    Bool lodParmsValid;
    Bool registered;
    Bool forbidDelayLoadImages;
    Bool ignorePrecacheErrors;
    vec3_t viewOrg;
    vec3_t viewDir;
    int frameCountInternal;
    int markCount;
    int totalImageMemory;
    Material * materialHashTable[4096];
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
#ifndef COD2_SDK_TYPES
struct MaterialShader {
    const char *name;
    void (*program)();
    short unsigned int programLen;
    byte shaderType;
    byte shaderVersion;
    union MaterialShaderPtr u;
};
#endif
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
    struct IDirect3DVertexDeclaration9 *decl[3];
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
