// Model registration, bounds, skinning and skinned-cache helpers.
// The decompile's float-array __m128 is not the compiler's SIMD type.
#define __m128 CoD2DecompileVector4
#include "gfx.h"
#undef __m128
#include <xmmintrin.h>
#include "imports.h"
#if GFX_VERSION >= 13
#define R_TEMP_SKIN frontEndDataOut
#else
#define R_TEMP_SKIN (&dx)
#endif

extern DxGlobals dx;
extern int alwaysfails;
void RB_LogPrint(const char *text);
bool R_ValidXModelName(const char *name);
extern "C" __declspec(dllimport) long __stdcall InterlockedExchangeAdd(long volatile *addend, long value);
extern "C" __declspec(dllimport) long __stdcall InterlockedExchange(long volatile *target, long value);

typedef HRESULT(__stdcall *BufferUnlockFn)(void *buffer);
#define VTABLE(obj) (*(void ***)((void *)(obj)))

extern "C" const char *__stdcall DXGetErrorDescription9A(HRESULT hr);
typedef HRESULT(__stdcall *BufferLockFn)(void *buffer, UINT offset, UINT size, void **data, DWORD flags);
void R_LockSkinnedCache(int lockType);
void R_UnlockSkinnedCache();
int R_AllocSkinnedCachedVerts(int vertCount);
void R_DObjGetSurfMaterials(DObj *obj, char lod, MaterialHandle *matHandleArray);
void R_DObjReplaceMaterial(DObj *obj, char lod, int surfaceIndex, MaterialHandle material);
void R_ModelBounds(const vec_t *bounds, vec_t *mins, vec_t *maxs);
GfxBrushModel *R_RegisterInlineModel(int index);
void R_SetIgnorePrecacheErrors(int ignore);
bool R_GetIgnorePrecacheErrors();

void XModelUnoptimize(XModel *model);
void XModelOptimize(XModel *model);
extern const dvar_t *r_optimizeXModels;

// PC 1.0 model bounds/debug cohort, 1001d9f0--100201a3.
extern "C" __declspec(dllimport) long __stdcall InterlockedCompareExchange(long volatile *, long, long);
extern const dvar_t *developer;
#include "xanim/xanim_quat.h"
void TransformVectorByAnimMat(const float *in, const DObjAnimMat *mat, float *out);
void R_AddDebugLine(DebugGlobals *debug, const float *start, const float *end, const float *color);

typedef char model_bounds_layout[(offsetof(GfxEntity, origin) == 0x3c
    && offsetof(GfxSceneEntity, cullState) == 0xc
    && offsetof(GfxSceneEntity, curMins) == 0x14
    && offsetof(GfxBackEndData, debugGlobals) == (GFX_VERSION >= 13 ? 0x249d20 : 0x249d18)
    && sizeof(DObjAnimMat) == 32 && sizeof(DSurface_s) == 4) ? 1 : -1];
static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits);
static int R_GetSurfaceData(const GfxEntity *ent, const DObj *obj,
    DSurface_s *surfaces, int *partBits, char *lods);

// Retail 10190278: twelve consecutive endpoint pairs.
static const int boxVerts[24][3] = {
    {0,0,0},{1,0,0}, {0,0,0},{0,1,0},
    {1,1,0},{1,0,0}, {1,1,0},{0,1,0},
    {0,0,1},{1,0,1}, {0,0,1},{0,1,1},
    {1,1,1},{1,0,1}, {1,1,1},{0,1,1},
    {0,0,0},{0,0,1}, {1,0,0},{1,0,1},
    {0,1,0},{0,1,1}, {1,1,0},{1,1,1},
};
static void R_XModelDebugBoxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_XModelDebugAxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_SetEntityOriginBounds(GfxSceneEntity *sceneEnt, const float *origin);
static void R_ExpandBoneBounds(const vec3_t *bounds, const float *origin,
    const vec3_t *axis, vec3_t *out);
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);

// Retail PC rigid vertex transforms, 1001e260/1001e3a0/1001ed70/1001ee00.
typedef char rigid_vertex_layout[(sizeof(XVertexInfo) == 64
    && sizeof(GfxVertex) == 64 && sizeof(GfxVertexDx7) == 36
    && offsetof(XSurface, verts) == 12 && offsetof(XSurface, vertCount) == 2) ? 1 : -1];
typedef char skinning_layout[(sizeof(XBlendInfo) == 16 && offsetof(XBlendInfo, boneOffset) == 12
    && offsetof(XBlendInfo, boneWeight) == 14 && sizeof(GfxModelSkinnedSurface) == 16
    && offsetof(GfxModelSkinnedSurface, skinnedCachedOffset) == 8
    && offsetof(GfxModelSkinnedSurface, skinnedVert) == 12
    && offsetof(SkinRigidXModelCmd, mat) == 12 && sizeof(DObjSkelMat) == 64
    && offsetof(GfxEntity, axis) == 20 && offsetof(GfxEntity, scale) == 56
    && offsetof(GfxEntity, origin) == 60) ? 1 : -1];

// Helper names, formal argument order and TU grouping are provisional.
static void MatrixTransformVertexAndBasis(const float *position, const float *normal, const float *binormal, const float *tangent, GfxVertex *out, const DObjSkelMat *bone);
static void R_TransformRigidVertexDx7(const float *position, const float *normal, GfxVertexDx7 *out, const DObjSkelMat *bone);
void R_SkinXSurfaceRigid(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out, int boneOffset);
void R_SkinXSurfaceRigidDx7(const XSurface *surface, const DObjSkelMat *bones,
    int boneOffset, GfxVertexDx7 *out);
void R_BlendSkinPosition(const float *in,
    const DObjSkelMat *bone, float weight, float *out);
static void R_SkinXSurfaceBlended(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out);
static void R_SkinXSurfaceBlendedDx7(const XSurface *surface, const DObjSkelMat *bones, GfxVertexDx7 *out);
static __forceinline __m128 R_SkinVectorSse(const __m128 &in, const __m128 *matrixValues);
static __forceinline __m128 R_SkinPositionSse(const __m128 &in, const __m128 *matrixValues);
static void R_SkinXSurfaceBlendedSse(const DObjSkelMat *bones, GfxVertex *out, const XSurface *surface);
static void R_SkinXSurfaceBlendedDx7Sse(const XSurface *surface, GfxVertexDx7 *out, const DObjSkelMat *bones);

extern const dvar_t *sys_SSE;
extern const dvar_t *r_sse_skinning;
extern DxGlobals dx;

void R_ConvertAnimMatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out);
void R_GetRigidTransform(const DObjSkelMat *bone, const float *origin, const vec3_t *axis, float scale, vec3_t *out);

typedef char skin_command_layout[(sizeof(SkinBuffers) == 40960
    && offsetof(SkinXModelCmd, mat) == 8 && offsetof(SkinXModelCmd, surfacePartBits) == 12
    && offsetof(SkinXModelCmd, surfCount) == 28 && offsetof(SkinXModelCmd, boneCount) == 29
    && offsetof(SkinXModelCmd, matOffset) == 30) ? 1 : -1];

extern SkinBuffers g_skinBuffers[];
// Unreferenced 16 bytes in retail between mtlLoadGlob and the r_outdoor data; name unknown.
int r_modelUnknown[4];

// Retail PC pre-skin surface publication, 1001f120/1001f2a0.
extern const dvar_t *r_skinCache;
extern const dvar_t *r_smc_enable;
GfxStaticModelSurfaceCached *R_CacheStaticModelSurface(GfxStaticSurface *surface,
    const XSurface *xsurf, int smodelIndex, const Material *material);
void R_UsedCachedStaticModelSurface(GfxStaticModelSurfaceCached *surface);

typedef char preSkinSurfaceLayoutCheck[(offsetof(XSurface, surfRigid) == 16
    && offsetof(XSurface, indexBuffer) == 20
    && offsetof(GfxSceneEntity, materials) == 44
    && offsetof(GfxBackEndData, skinnedCacheVb) == 0x217c78
    && offsetof(DxGlobals, skinnedCacheLockAddr) == (GFX_VERSION >= 13 ? 0x2dcc : 0x2dc0)
#if GFX_VERSION < 13
    && offsetof(DxGlobals, tempSkinBuf) == 0x2dd0
    && offsetof(DxGlobals, tempSkinPos) == 0x2dd4
#else
    && offsetof(GfxBackEndData, tempSkinBuf) == 0x217c7c
#endif
    && offsetof(Material, techniqueSet) == 56
    && offsetof(MaterialTechniqueSet, techniques) == 4
    && offsetof(MaterialTechnique, passCount) == 6
    && offsetof(MaterialTechnique, passArray) + offsetof(MaterialPassDx7, gridLighting) == 12
    && sizeof(GfxStaticModelCachedSurface) == 16) ? 1 : -1];

// Retail PC model scene publication, 1001f6f0/1001fa70.
typedef char modelPublicationLayoutCheck[(offsetof(GfxScene, sceneEntMaterialCount) == 0x1a55c
    && offsetof(GfxScene, sceneMaterials) == 0x1a560
    && offsetof(GfxBackEndData, surfPos) == 0x80008
    && offsetof(GfxBackEndData, surfsBuffer) == 0x8000c
    && sizeof(((GfxBackEndData *)0)->surfsBuffer) == 0x20000) ? 1 : -1];

extern const dvar_t *r_xdebug;
void R_AddFrontendCmd(int type, void *data);
void R_ConvertAnimMatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out);
void R_GetRigidTransform(const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis);
static void *Hunk_AllocXModelPrecache(int size);
static void *Hunk_AllocXModelPrecacheColl(int size);
__declspec(noinline) XModel *R_RegisterModel(const char *name);
GfxBrushModel *R_RegisterInlineModel(int index);
void R_SetIgnorePrecacheErrors(int ignore);
bool R_GetIgnorePrecacheErrors();
void R_ModelBounds(const vec_t *bounds, vec_t *mins, vec_t *maxs);
void R_LockSkinnedCache(int lockType);
void R_UnlockSkinnedCache();
int R_AllocSkinnedCachedVerts(int vertCount);
void R_DObjGetSurfMaterials(DObj *obj, char lod, MaterialHandle *matHandleArray);
void R_DObjReplaceMaterial(DObj *obj, char lod, int surfaceIndex, MaterialHandle material);
static void R_OptimizeModel(XAssetHeader header, void *data);
void R_FinishLoadingModels();
static void R_ReleaseModel(XAssetHeader header, void *data);
void R_ReleaseAllModels();
float R_GetModelLodDistance(const float *origin, float scale);
static int R_GetSurfaceData(const GfxEntity *ent, const DObj *obj,
    DSurface_s *surfaces, int *partBits, char *lods);
static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits);
static void R_XModelDebugBoxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_XModelDebugAxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
static void R_SetEntityOriginBounds(GfxSceneEntity *sceneEnt, const float *origin);
static void R_ExpandBoneBounds(const vec3_t *bounds, const float *origin,
    const vec3_t *axis, vec3_t *out);
static void MatrixTransformVertexAndBasis(const float *position, const float *normal, const float *binormal, const float *tangent, GfxVertex *out, const DObjSkelMat *bone);
static void R_TransformRigidVertexDx7(const float *position, const float *normal, GfxVertexDx7 *out, const DObjSkelMat *bone);
void R_SkinXSurfaceRigid(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out, int boneOffset);
void R_SkinXSurfaceRigidDx7(const XSurface *surface, const DObjSkelMat *bones,
    int boneOffset, GfxVertexDx7 *out);
void R_BlendSkinPosition(const float *in,
    const DObjSkelMat *bone, float weight, float *out);
static void R_SkinXSurfaceBlended(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out);
static void R_SkinXSurfaceBlendedDx7(const XSurface *surface, const DObjSkelMat *bones, GfxVertexDx7 *out);
static __forceinline __m128 R_SkinPositionSse(const __m128 &in, const __m128 *matrixValues);
static void R_SkinXSurfaceBlendedSse(const DObjSkelMat *bones, GfxVertex *out, const XSurface *surface);
static void R_SkinXSurfaceBlendedDx7Sse(const XSurface *surface, GfxVertexDx7 *out, const DObjSkelMat *bones);
static __forceinline __m128 R_SkinVectorSse(const __m128 &in, const __m128 *matrixValues);
void R_SkinRigidSurface(const XSurface *xsurf, const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis);
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *modelSurface, const DObjSkelMat *bones);
byte *R_SkinXModelSurface(const DObjSkelMat *bone, const GfxEntity *entity, byte *cursor);
void R_SkinRigidXModelCmd(SkinRigidXModelCmd *cmd);
static __declspec(noinline) void R_ConvertSurfaceBones(const SkinXModelCmd *cmd, DObjSkelMat *out);
void R_SkinXModelCmd(SkinXModelCmd *cmd, int context);
static int R_PreSkinXSurface(GfxSceneEntity *sceneEnt, const DObj *obj,
    const DSurface_s *surface, int surfaceIndex, const char *lods, byte *surfPos);
byte Material_UsesDx7GridLighting(const Material *material);
static int R_PreSkinStaticSurface(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex,
    const XModel *model, XSurface *xsurf, int surfaceIndex, int lod,
    qboolean *needSkinningSurf, byte *surfPos);
static void R_XModelDebug(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj);
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinStaticModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_ConvertAnimMatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out);
void R_GetRigidTransform(const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis);
static void *Hunk_AllocXModelPrecache(int size);
static void *Hunk_AllocXModelPrecacheColl(int size);
__declspec(noinline) XModel *R_RegisterModel(const char *name);
GfxBrushModel *R_RegisterInlineModel(int index);
void R_FinishLoadingModels();
static void R_ReleaseModel(XAssetHeader header, void *data);
void R_ReleaseAllModels();
void R_SetIgnorePrecacheErrors(int ignore);
bool R_GetIgnorePrecacheErrors();
void R_ModelBounds(const vec_t *bounds, vec_t *mins, vec_t *maxs);
float R_GetModelLodDistance(const float *origin, float scale);
static int R_GetSurfaceData(const GfxEntity *ent, const DObj *obj,
    DSurface_s *surfaces, int *partBits, char *lods);
static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits);
static void R_XModelDebugBoxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_XModelDebugAxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_XModelDebug(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj);
void R_LockSkinnedCache(int lockType);
void R_UnlockSkinnedCache();
int R_AllocSkinnedCachedVerts(int vertCount);
static __forceinline __m128 R_SkinPositionSse(const __m128 &in, const __m128 *matrixValues);
static __forceinline __m128 R_SkinVectorSse(const __m128 &in, const __m128 *matrixValues);
static void R_SkinXSurfaceBlendedSse(const DObjSkelMat *bones, GfxVertex *out, const XSurface *surface);
void R_BlendSkinPosition(const float *in,
    const DObjSkelMat *bone, float weight, float *out);
static void R_SkinXSurfaceBlended(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out);
static void R_SkinXSurfaceBlendedDx7(const XSurface *surface, const DObjSkelMat *bones, GfxVertexDx7 *out);
static void R_SkinXSurfaceBlendedDx7Sse(const XSurface *surface, GfxVertexDx7 *out, const DObjSkelMat *bones);
void R_SkinRigidSurface(const XSurface *xsurf, const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis);
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *modelSurface, const DObjSkelMat *bones);
static int R_PreSkinXSurface(GfxSceneEntity *sceneEnt, const DObj *obj,
    const DSurface_s *surface, int surfaceIndex, const char *lods, byte *surfPos);
byte Material_UsesDx7GridLighting(const Material *material);
static int R_PreSkinStaticSurface(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex,
    const XModel *model, XSurface *xsurf, int surfaceIndex, int lod,
    qboolean *needSkinningSurf, byte *surfPos);
byte *R_SkinXModelSurface(const DObjSkelMat *bone, const GfxEntity *entity, byte *cursor);
void R_SkinRigidXModelCmd(SkinRigidXModelCmd *cmd);
static __declspec(noinline) void R_ConvertSurfaceBones(const SkinXModelCmd *cmd, DObjSkelMat *out);
void R_SkinXModelCmd(SkinXModelCmd *cmd, int context);
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinStaticModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent);
static void R_SetEntityOriginBounds(GfxSceneEntity *sceneEnt, const float *origin);
static void R_ExpandBoneBounds(const vec3_t *bounds, const float *origin,
    const vec3_t *axis, vec3_t *out);
static void MatrixTransformVertexAndBasis(const float *position, const float *normal, const float *binormal, const float *tangent, GfxVertex *out, const DObjSkelMat *bone);
static void R_TransformRigidVertexDx7(const float *position, const float *normal, GfxVertexDx7 *out, const DObjSkelMat *bone);
void R_SkinXSurfaceRigid(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out, int boneOffset);
void R_SkinXSurfaceRigidDx7(const XSurface *surface, const DObjSkelMat *bones,
    int boneOffset, GfxVertexDx7 *out);
void R_DObjGetSurfMaterials(DObj *obj, char lod, MaterialHandle *matHandleArray);
void R_DObjReplaceMaterial(DObj *obj, char lod, int surfaceIndex, MaterialHandle material);
static void R_OptimizeModel(XAssetHeader header, void *data);
void R_ConvertAnimMatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out);
__declspec(noinline) XModel *R_RegisterModel(const char *name);
GfxBrushModel *R_RegisterInlineModel(int index);
void R_FinishLoadingModels();
void R_SetIgnorePrecacheErrors(int ignore);
bool R_GetIgnorePrecacheErrors();
void R_ModelBounds(const vec_t *bounds, vec_t *mins, vec_t *maxs);
float R_GetModelLodDistance(const float *origin, float scale);
static int R_GetSurfaceData(const GfxEntity *ent, const DObj *obj,
    DSurface_s *surfaces, int *partBits, char *lods);
static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits);
static void R_XModelDebugBoxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_XModelDebugAxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj);
static void R_XModelDebug(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj);
void R_LockSkinnedCache(int lockType);
void R_UnlockSkinnedCache();
int R_AllocSkinnedCachedVerts(int vertCount);
static __forceinline __m128 R_SkinPositionSse(const __m128 &in, const __m128 *matrixValues);
static __forceinline __m128 R_SkinVectorSse(const __m128 &in, const __m128 *matrixValues);
static void R_SkinXSurfaceBlendedSse(const DObjSkelMat *bones, GfxVertex *out, const XSurface *surface);
void R_BlendSkinPosition(const float *in,
    const DObjSkelMat *bone, float weight, float *out);
static void R_SkinXSurfaceBlended(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out);
static void R_SkinXSurfaceBlendedDx7(const XSurface *surface, const DObjSkelMat *bones, GfxVertexDx7 *out);
static void R_SkinXSurfaceBlendedDx7Sse(const XSurface *surface, GfxVertexDx7 *out, const DObjSkelMat *bones);
void R_GetRigidTransform(const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis);
static void *Hunk_AllocXModelPrecache(int size);
static void *Hunk_AllocXModelPrecacheColl(int size);
void R_SkinRigidSurface(const XSurface *xsurf, const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis);
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *modelSurface, const DObjSkelMat *bones);
static int R_PreSkinXSurface(GfxSceneEntity *sceneEnt, const DObj *obj,
    const DSurface_s *surface, int surfaceIndex, const char *lods, byte *surfPos);
byte Material_UsesDx7GridLighting(const Material *material);
static int R_PreSkinStaticSurface(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex,
    const XModel *model, XSurface *xsurf, int surfaceIndex, int lod,
    qboolean *needSkinningSurf, byte *surfPos);
byte *R_SkinXModelSurface(const DObjSkelMat *bone, const GfxEntity *entity, byte *cursor);
void R_SkinRigidXModelCmd(SkinRigidXModelCmd *cmd);
static __declspec(noinline) void R_ConvertSurfaceBones(const SkinXModelCmd *cmd, DObjSkelMat *out);
void R_SkinXModelCmd(SkinXModelCmd *cmd, int context);
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinStaticModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent);
static void R_SetEntityOriginBounds(GfxSceneEntity *sceneEnt, const float *origin);
static void R_ExpandBoneBounds(const vec3_t *bounds, const float *origin,
    const vec3_t *axis, vec3_t *out);
static void MatrixTransformVertexAndBasis(const float *position, const float *normal, const float *binormal, const float *tangent, GfxVertex *out, const DObjSkelMat *bone);
static void R_TransformRigidVertexDx7(const float *position, const float *normal, GfxVertexDx7 *out, const DObjSkelMat *bone);
void R_SkinXSurfaceRigid(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out, int boneOffset);
void R_SkinXSurfaceRigidDx7(const XSurface *surface, const DObjSkelMat *bones,
    int boneOffset, GfxVertexDx7 *out);
void R_DObjGetSurfMaterials(DObj *obj, char lod, MaterialHandle *matHandleArray);
void R_DObjReplaceMaterial(DObj *obj, char lod, int surfaceIndex, MaterialHandle material);
static void R_ReleaseModel(XAssetHeader header, void *data);
void R_ReleaseAllModels();
void *Model_Alloc(int size);
static void R_OptimizeModel(XAssetHeader header, void *data);
void R_OptimizeAllModels();

// Name unconfirmed: DObjAnimMat to 4x4 skeleton matrix.
inline void R_ConvertAnimMatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out)
{
    float xx, xy, xz, xw, yy, yz, yw, zz, zw;
    float scaledQuat[3];

    VectorScale(in->quat, in->transWeight, scaledQuat);
    xx = scaledQuat[0] * in->quat[0];
    xy = scaledQuat[0] * in->quat[1];
    xz = scaledQuat[0] * in->quat[2];
    xw = scaledQuat[0] * in->quat[3];
    yy = scaledQuat[1] * in->quat[1];
    yz = scaledQuat[1] * in->quat[2];
    yw = scaledQuat[1] * in->quat[3];
    zz = scaledQuat[2] * in->quat[2];
    zw = scaledQuat[2] * in->quat[3];
    out->axis[0][3] = 0.0f;
    out->axis[1][3] = 0.0f;
    out->axis[2][3] = 0.0f;
    out->axis[0][0] = 1.0f - (zz + yy);
    out->axis[0][1] = xy + zw;
    out->axis[0][2] = xz - yw;
    out->axis[1][0] = xy - zw;
    out->axis[1][1] = 1.0f - (zz + xx);
    out->axis[1][2] = yz + xw;
    out->axis[2][0] = yw + xz;
    out->axis[2][1] = yz - xw;
    out->axis[2][2] = 1.0f - (yy + xx);
    out->origin[0] = in->trans[0];
    out->origin[1] = in->trans[1];
    out->origin[2] = in->trans[2];
    out->origin[3] = 1.0f;
}

// Name unconfirmed; Retail out-of-line copy 1001d800/4, no callers: returns the third word.
int R_GetThirdWord(const int *data)
{
    return data[2];
}

static void *Hunk_AllocXModelPrecache(int size)
{
    return ri.Hunk_AllocInternal(size);
}

static void *Hunk_AllocXModelPrecacheColl(int size)
{
    return ri.Hunk_AllocInternal(size);
}

// Retail 100030d9/10003128 call this body out of line.
__declspec(noinline) XModel *R_RegisterModel(const char *name)
{
    if (!R_ValidXModelName(name))
    {
        ri.Printf(2, "R_RegisterModel: Invalid model name '%s'\n", name);
        return 0;
    }
    return ri.XModelPrecache(name + 7, Hunk_AllocXModelPrecache, Hunk_AllocXModelPrecacheColl);
}

GfxBrushModel *R_RegisterInlineModel(int index)
{
    return &rgp.world->models[index];
}

void R_FinishLoadingModels()
{
    if (!r_optimizeXModels->current.integer)
        return;
    ri.DB_EnumXAssets(1, R_OptimizeModel, 0, 1);
}

void R_SetIgnorePrecacheErrors(int ignore)
{
    rg.ignorePrecacheErrors = ignore != 0;
}

bool R_GetIgnorePrecacheErrors()
{
    return rg.ignorePrecacheErrors != 0;
}

void R_ModelBounds(const vec_t *bounds, vec_t *mins, vec_t *maxs)
{
    if (bounds)
    {
        mins[0] = bounds[0];
        mins[1] = bounds[1];
        mins[2] = bounds[2];
        maxs[0] = bounds[3];
        maxs[1] = bounds[4];
        maxs[2] = bounds[5];
    }
    else
    {
        mins[0] = 0.0f;
        mins[1] = 0.0f;
        mins[2] = 0.0f;
        maxs[0] = 0.0f;
        maxs[1] = 0.0f;
        maxs[2] = 0.0f;
    }
}
// Retail 1001d960; descriptive name.
float R_GetModelLodDistance(const float *origin, float scale)
{
    float distance = Vec3Distance(origin, rg.lodParms.origin);
    distance = rg.lodParms.scale * distance + rg.lodParms.bias;
    if (scale != 0.0f)
        distance /= scale;
    return distance;
}

static int R_GetSurfaceData(const GfxEntity *ent, const DObj *obj,
    DSurface_s *surfaces, int *partBits, char *lods)
{
    int modelCount = ri.DObjGetNumModels(obj);
    float distance = R_GetModelLodDistance(ent->origin, ent->scale);
    for (int index = 0; index < modelCount; ++index)
        lods[index] = (char)ri.DObjGetLodForDist(obj, index, distance);
    return ri.DObjGetSurfaceList(obj, surfaces, partBits, lods);
}

// Retail ri+0x22c: pose context, DObj, four part-bit words.
static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits)
{
    if (sceneEnt->cent)
        ((void (*)(const centity_s *, const DObj *, int *))ri.slot139)(sceneEnt->cent, obj, partBits);
}

static void R_XModelDebugBoxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj)
{
    DSurface_s surfaces[64];
    int partBits[4];
    char lods[8];
    XBoneInfo *boneInfo[128];
    R_GetSurfaceData(ent, obj, surfaces, partBits, lods);
    R_DObjCalcPose(sceneEnt, obj, partBits);
    int boneCount = ri.DObjNumBones(obj);
    ri.DObjGetBoneInfo(obj, boneInfo);
    const DObjAnimMat *boneMatrix = ri.DObjGetRotTransArray(obj);
    if (!boneMatrix)
        return;
    const float color[4] = {1.0f, 1.0f, 1.0f, 0.0f};
    for (int bone = 0; bone < boneCount; ++bone)
    {
        if (!(partBits[bone >> 5] & (1u << (bone & 31))))
            continue;
        const vec3_t *bounds = boneInfo[bone]->bounds;
        const int (*edge)[3] = boxVerts;
        for (int count = 12; count; --count)
        {
            vec3_t corner, point, start, end;
            corner[0] = bounds[edge[0][0]][0];
            corner[1] = bounds[edge[0][1]][1];
            corner[2] = bounds[edge[0][2]][2];
            TransformVectorByAnimMat(corner, &boneMatrix[bone], point);
            MatrixTransformVector(point, ent->axis, start);
            VectorAdd(start, ent->origin, start);
            ++edge;
            corner[0] = bounds[edge[0][0]][0];
            corner[1] = bounds[edge[0][1]][1];
            corner[2] = bounds[edge[0][2]][2];
            TransformVectorByAnimMat(corner, &boneMatrix[bone], point);
            const vec3_t *entAxis = ent->axis;
            MatrixTransformVector(point, entAxis, end);
            VectorAdd(end, ent->origin, end);
            ++edge;
            R_AddDebugLine(&frontEndDataOut->debugGlobals, start, end, color);
        }
    }
}

static void R_XModelDebugAxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent,
    const DObj *obj)
{
    DSurface_s surfaces[64];
    int partBits[4];
    char lods[8];
    R_GetSurfaceData(ent, obj, surfaces, partBits, lods);
    R_DObjCalcPose(sceneEnt, obj, partBits);
    vec3_t translation[3] = {{6,0,0},{0,6,0},{0,0,6}};
    int boneCount = ri.DObjNumBones(obj);
    const DObjAnimMat *boneMatrix = ri.DObjGetRotTransArray(obj);
    if (!boneMatrix)
        return;
    for (int bone = 0; bone < boneCount; ++bone)
    {
        if (!(partBits[bone >> 5] & (1u << (bone & 31))))
            continue;
        for (int axis = 0; axis < 3; ++axis)
        {
            float color[4] = {0,0,0,0};
            vec3_t point, start, end;
            color[axis] = 1.0f;
            TransformVectorByAnimMat(vec3_origin, &boneMatrix[bone], point);
            MatrixTransformVector(point, ent->axis, start);
            VectorAdd(start, ent->origin, start);
            TransformVectorByAnimMat(translation[axis], &boneMatrix[bone], point);
            const vec3_t *entAxis = ent->axis;
            end[0] = point[0] * entAxis[0][0] + point[1] * entAxis[1][0] + point[2] * entAxis[2][0];
            end[1] = point[0] * entAxis[0][1] + point[1] * entAxis[1][1] + point[2] * entAxis[2][1];
            end[2] = point[0] * entAxis[0][2] + point[1] * entAxis[1][2] + point[2] * entAxis[2][2];
            VectorAdd(end, ent->origin, end);
            R_AddDebugLine(&frontEndDataOut->debugGlobals, start, end, color);
        }
    }
}

// Retail 1001e220/50; composite debug helper CoD4 name.
static void R_XModelDebug(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj)
{
    if (r_xdebug->current.integer & 1)
        R_XModelDebugBoxes(sceneEnt, ent, obj);
    if (r_xdebug->current.integer & 2)
        R_XModelDebugAxes(sceneEnt, ent, obj);
}
static void MatrixTransformVertexAndBasis(const float *position, const float *normal, const float *binormal, const float *tangent, GfxVertex *out, const DObjSkelMat *bone)
{
    float d;
    const float (*axis)[4] = bone->axis;
    const float *n = normal;
    const float *b = binormal;
    d = n[1] * axis[1][0];
    d += n[2] * bone->axis[2][0];
    d += bone->axis[0][0] * n[0];
    out->normal[0] = d;
    d = normal[2] * axis[2][1];
    d += bone->axis[0][1] * normal[0];
    d += normal[1] * bone->axis[1][1];
    out->normal[1] = d;
    d = bone->axis[2][2] * normal[2];
    d += normal[0] * bone->axis[0][2];
    d += normal[1] * axis[1][2];
    out->normal[2] = d;
    d = binormal[1] * bone->axis[1][0];
    d += b[2] * bone->axis[2][0];
    d += axis[0][0] * binormal[0];
    out->binormal[0] = d;
    d = bone->axis[0][1] * binormal[0];
    d += b[2] * axis[2][1];
    d += b[1] * bone->axis[1][1];
    out->binormal[1] = d;
    d = b[0] * axis[0][2];
    d += bone->axis[2][2] * binormal[2];
    d += bone->axis[1][2] * b[1];
    out->binormal[2] = d;
    d = axis[0][0] * tangent[0];
    d += axis[2][0] * tangent[2];
    d += tangent[1] * bone->axis[1][0];
    out->tangent[0] = d;
    d = bone->axis[2][1] * tangent[2];
    d += tangent[1] * axis[1][1];
    d += bone->axis[0][1] * tangent[0];
    out->tangent[1] = d;
    d = bone->axis[2][2] * tangent[2];
    d += axis[1][2] * tangent[1];
    d += tangent[0] * axis[0][2];
    out->tangent[2] = d;
    d = position[2] * bone->axis[2][0];
    d += bone->axis[1][0] * position[1];
    d += bone->axis[0][0] * position[0];
    d += bone->origin[0];
    out->xyzw[0] = d;
    d = position[0] * axis[0][1];
    d += position[2] * axis[2][1];
    d += axis[1][1] * position[1];
    d += bone->origin[1];
    out->xyzw[1] = d;
    d = position[0] * bone->axis[0][2];
    d += axis[2][2] * position[2];
    d += axis[1][2] * position[1];
    d += bone->origin[2];
    out->xyzw[2] = d;
    out->xyzw[3] = 1.0f;
}

static void R_TransformRigidVertexDx7(const float *position, const float *normal, GfxVertexDx7 *out, const DObjSkelMat *bone)
{
    float d;
    const float (*axis)[4] = bone->axis;
    const float *n = normal;
    const float *p = position;
    d = normal[0] * axis[0][0];
    d += n[1] * axis[1][0];
    d += normal[2] * axis[2][0];
    out->normal[0] = d;
    d = n[0] * bone->axis[0][1];
    d += axis[2][1] * normal[2];
    d += normal[1] * bone->axis[1][1];
    out->normal[1] = d;
    d = n[0] * bone->axis[0][2];
    d += axis[2][2] * normal[2];
    d += axis[1][2] * n[1];
    out->normal[2] = d;
    d = p[2] * bone->axis[2][0];
    d += position[1] * bone->axis[1][0];
    d += position[0] * bone->axis[0][0];
    d += bone->origin[0];
    out->xyz[0] = d;
    d = position[0] * axis[0][1];
    d += position[2] * bone->axis[2][1];
    d += position[1] * bone->axis[1][1];
    d += bone->origin[1];
    out->xyz[1] = d;
    d = p[0] * axis[0][2];
    d += position[2] * bone->axis[2][2];
    d += p[1] * bone->axis[1][2];
    d += bone->origin[2];
    out->xyz[2] = d;
}

// Retail 1001e920/344 and 1001ec20/330: only position is blended.
// Uncalled in retail (1001e650, y term first); the blend loops spell the sum out, z first.
void R_BlendSkinPosition(const float *in,
    const DObjSkelMat *bone, float weight, float *out)
{
    float x = bone->axis[1][0] * in[1];
    x += bone->axis[2][0] * in[2];
    out[0] += (x + in[0] * bone->axis[0][0] + bone->origin[0]) * weight;
    float y = bone->axis[1][1] * in[1];
    y += bone->axis[2][1] * in[2];
    out[1] += (y + bone->axis[0][1] * in[0] + bone->origin[1]) * weight;
    float z = bone->axis[1][2] * in[1];
    z += bone->axis[2][2] * in[2];
    out[2] += (z + bone->axis[0][2] * in[0] + bone->origin[2]) * weight;
}

void R_LockSkinnedCache(int lockType)
{
    void *vb;
    DWORD lockFlags;
    HRESULT hr;

    vb = (void *)frontEndDataOut->skinnedCacheVb->buffer;
#if GFX_VERSION >= 13
    lockFlags = 0x2000;  // Retail 1.3 1001e6c0: always discard
#else
    if (dx.gpuSync || lockType)
        lockFlags = 0x1000;
    else
        lockFlags = 0x2000;
#endif
    hr = ((BufferLockFn)VTABLE(vb)[0x2c / 4])(vb, 0, 0, (void **)&dx.skinnedCacheLockAddr, lockFlags);
    if (hr < 0)
    {
        ri.Printf(0, "********** DirectX failed a call to lock a vertex buffer or an index buffer **********\n");
        ri.Printf(0, "********** error information:  %s\n", DXGetErrorDescription9A(hr));
        ri.Sys_DirectXFatalError();
    }
    if ((unsigned int)dx.skinnedCacheLockAddr & 0xf)
    {
        ((BufferUnlockFn)VTABLE(vb)[0x30 / 4])(vb);
        dx.skinnedCacheLockAddr = 0;
    }
}

void R_UnlockSkinnedCache()
{
    GfxBackEndData *data;
    void *vb;

    if (!dx.skinnedCacheLockAddr)
        return;
    data = frontEndDataOut;
    dx.skinnedCacheLockAddr = 0;
    vb = (void *)data->skinnedCacheVb->buffer;
    do
    {
        RB_LogPrint("vb->Unlock()\n");
        ((BufferUnlockFn)VTABLE(vb)[0x30 / 4])(vb);
    } while (alwaysfails != 0);
}

int R_AllocSkinnedCachedVerts(int vertCount)
{
    static int skinCacheWarnFrame;
    int offset;

    if (!dx.skinnedCacheLockAddr)
        return -1;
    offset = InterlockedExchangeAdd((long *)&frontEndDataOut->skinnedCacheVb->used, (r_rendererInUse->current.integer == 2 ? 0x24 : 0x40) * vertCount);
    if (frontEndDataOut->skinnedCacheVb->used > frontEndDataOut->skinnedCacheVb->total)
    {
        if (offset <= frontEndDataOut->skinnedCacheVb->total)
            InterlockedExchange((long *)&frontEndDataOut->skinnedCacheVb->used, offset);
        if (skinCacheWarnFrame != frontEndDataOut->frameCount)
        {
            skinCacheWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "R_MAX_SKINNED_CACHE_VERTICES exceeded - not drawing surface\n");
        }
        return -1;
    }
    return offset;
}

// Name unconfirmed; Retail out-of-line copy 1001e640/31, no callers: 64 B aligned matrix copy.
void R_CopySkelMat(DObjSkelMat *out, const DObjSkelMat *in)
{
    _mm_store_ps(out->axis[0], _mm_load_ps(in->axis[0]));
    _mm_store_ps(out->axis[1], _mm_load_ps(in->axis[1]));
    _mm_store_ps(out->axis[2], _mm_load_ps(in->axis[2]));
    _mm_store_ps(out->origin, _mm_load_ps(in->origin));
}

inline __m128 Vec4SplatX(const __m128 &v);
inline __m128 Vec4SplatY(const __m128 &v);
inline __m128 Vec4SplatZ(const __m128 &v);

static __forceinline __m128 R_SkinPositionSse(const __m128 &in, const __m128 *matrixValues)
{
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(matrixValues[0], Vec4SplatX(in)),
        _mm_mul_ps(matrixValues[1], Vec4SplatY(in))),
        _mm_add_ps(_mm_mul_ps(matrixValues[2], Vec4SplatZ(in)), matrixValues[3]));
}

static __forceinline __m128 R_SkinVectorSse(const __m128 &in, const __m128 *matrixValues)
{
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(matrixValues[0], Vec4SplatX(in)),
        _mm_mul_ps(matrixValues[1], Vec4SplatY(in))),
        _mm_mul_ps(matrixValues[2], Vec4SplatZ(in)));
}

// Retail 1001e6e0/567: aligned loads, position weights and four streaming stores.
static void R_SkinXSurfaceBlendedSse(const DObjSkelMat *bones, GfxVertex *out, const XSurface *surface)
{
    const XVertexInfo *in = &surface->verts->v;
    int vertCount = surface->vertCount;
    _mm_empty();
    for (int vertIndex = 0; vertIndex < vertCount; ++vertIndex)
    {
        const DObjSkelMat *bone = (const DObjSkelMat *)((const byte *)bones + in->boneOffset);
        __m128 offsetIn = _mm_load_ps(in->offset);
        __m128 matrixValues[4];
        matrixValues[0] = _mm_load_ps(bone->axis[0]);
        matrixValues[1] = _mm_load_ps(bone->axis[1]);
        matrixValues[2] = _mm_load_ps(bone->axis[2]);
        matrixValues[3] = _mm_load_ps(bone->origin);
        __m128 normalIn = _mm_load_ps(in->normal);
        __m128 binormalIn = _mm_load_ps(in->binormal);
        __m128 tangentIn = _mm_load_ps(in->tangent);
        __m128 position = R_SkinPositionSse(offsetIn, matrixValues);
        __m128 normal = R_SkinVectorSse(normalIn, matrixValues);
        _mm_prefetch((const char *)in + 128, _MM_HINT_NTA);
        __m128 binormal = R_SkinVectorSse(binormalIn, matrixValues);
        __m128 tangent = R_SkinVectorSse(tangentIn, matrixValues);
        __m128 coords = _mm_unpackhi_ps(binormalIn, tangentIn);
        unsigned int weights = in->numWeights;
        if (weights)
        {
            position = _mm_mul_ps(position, _mm_set1_ps((float)in->boneWeight * (1.0f / 256.0f)));
            ++in;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)in;
                bone = (const DObjSkelMat *)((const byte *)bones + blend->boneOffset);
                matrixValues[0] = _mm_load_ps(bone->axis[0]);
                matrixValues[1] = _mm_load_ps(bone->axis[1]);
                matrixValues[2] = _mm_load_ps(bone->axis[2]);
                matrixValues[3] = _mm_load_ps(bone->origin);
                __m128 transformed = R_SkinPositionSse(_mm_load_ps(blend->offset), matrixValues);
                __m128 weight = _mm_set1_ps((float)blend->boneWeight * (1.0f / 65536.0f));
                position = _mm_add_ps(position, _mm_mul_ps(weight, transformed));
                --weights;
                in = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++in;
        _mm_stream_ps(out[vertIndex].xyzw, position);
        __m128 normalColor = _mm_shuffle_ps(normal, normalIn, 0xfa);
        normalColor = _mm_shuffle_ps(normal, normalColor, 0xd4);
        _mm_stream_ps(out[vertIndex].normal, normalColor);
        _mm_stream_ps(out[vertIndex].texCoord, _mm_shuffle_ps(coords, binormal, 0x4e));
        __m128 tail = _mm_shuffle_ps(binormal, tangent, 0x22);
        _mm_stream_ps(&out[vertIndex].binormal[2], _mm_shuffle_ps(tail, tangent, 0x9c));
    }
}

static void R_SkinXSurfaceBlended(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out)
{
    GfxVertex *dst = out;
    const XVertexInfo *in = &surface->verts->v;
    int vertCount = surface->vertCount;
    for (int vertIndex = 0; vertIndex < vertCount; ++vertIndex)
    {
        __declspec(align(16)) GfxVertex vertex;
        const DObjSkelMat *bone = (const DObjSkelMat *)((const byte *)bones + in->boneOffset);
        MatrixTransformVertexAndBasis(in->offset, in->normal, in->binormal, in->tangent, &vertex, bone);
        vertex.color = *(const GfxColor *)in->color;
        vertex.texCoord[0] = in->texCoordX;
        vertex.texCoord[1] = in->texCoordY;
        unsigned int weights = in->numWeights;
        if (weights)
        {
            float weight = (float)in->boneWeight * (1.0f / 256.0f);
            vertex.xyzw[0] *= weight;
            vertex.xyzw[1] *= weight;
            vertex.xyzw[2] *= weight;
            ++in;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)in;
                bone = (const DObjSkelMat *)((const byte *)bones + blend->boneOffset);
                weight = (float)blend->boneWeight * (1.0f / 65536.0f);
                --weights;
                // stand-in: dead call keeps R_BlendSkinPosition's register convention
                if (0) R_BlendSkinPosition(0, 0, 0.0f, 0);
                {
                    const float *pos = blend->offset;
                    float *out = vertex.xyzw;
                    float x = bone->axis[2][0] * pos[2];
                    x += bone->axis[1][0] * pos[1];
                    out[0] += (x + pos[0] * bone->axis[0][0] + bone->origin[0]) * weight;
                    float y = bone->axis[2][1] * pos[2];
                    y += bone->axis[1][1] * pos[1];
                    out[1] += (y + bone->axis[0][1] * pos[0] + bone->origin[1]) * weight;
                    float z = bone->axis[2][2] * pos[2];
                    z += bone->axis[1][2] * pos[1];
                    out[2] += (z + bone->axis[0][2] * pos[0] + bone->origin[2]) * weight;
                }
                in = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++in;
        memcpy(dst, &vertex, sizeof(vertex));
        ++dst;
    }
}

// Retail 1001ea80/408: the DX7 output is a 36-byte copy, not a streaming store.
static void R_SkinXSurfaceBlendedDx7Sse(const XSurface *surface, GfxVertexDx7 *out, const DObjSkelMat *bones)
{
    GfxVertexDx7 *dst = out;
    const XVertexInfo *in = &surface->verts->v;
    int remaining = surface->vertCount;
    while (remaining > 0)
    {
        const DObjSkelMat *bone = (const DObjSkelMat *)((const byte *)bones + in->boneOffset);
        __m128 matrixValues[4];
        matrixValues[0] = _mm_load_ps(bone->axis[0]);
        matrixValues[1] = _mm_load_ps(bone->axis[1]);
        matrixValues[2] = _mm_load_ps(bone->axis[2]);
        matrixValues[3] = _mm_load_ps(bone->origin);
        __m128 normalIn = _mm_load_ps(in->normal);
        __m128 offsetIn = _mm_load_ps(in->offset);
        __m128 position = R_SkinPositionSse(offsetIn, matrixValues);
        __m128 normal = R_SkinVectorSse(normalIn, matrixValues);
        const XVertexInfo *original = in;
        unsigned int weights = in->numWeights;
        if (weights)
        {
            position = _mm_mul_ps(position, _mm_set1_ps((float)in->boneWeight * (1.0f / 256.0f)));
            ++in;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)in;
                bone = (const DObjSkelMat *)((const byte *)bones + blend->boneOffset);
                __m128 matrixValues[4];
                matrixValues[0] = _mm_load_ps(bone->axis[0]);
                matrixValues[1] = _mm_load_ps(bone->axis[1]);
                matrixValues[2] = _mm_load_ps(bone->axis[2]);
                matrixValues[3] = _mm_load_ps(bone->origin);
                __m128 transformed = R_SkinPositionSse(_mm_load_ps(blend->offset), matrixValues);
                __m128 weight = _mm_set1_ps((float)blend->boneWeight * (1.0f / 65536.0f));
                position = _mm_add_ps(position, _mm_mul_ps(weight, transformed));
                --weights;
                in = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++in;
        __declspec(align(16)) GfxVertexDx7 vertex;
        _mm_store_ps(vertex.xyz, position);
        _mm_storeu_ps(vertex.normal, normal);
        vertex.color = *(const GfxColor *)original->color;
        vertex.texCoord[0] = original->texCoordX;
        vertex.texCoord[1] = original->texCoordY;
        memcpy(dst, &vertex, sizeof(vertex));
        ++dst;
        --remaining;
    }
}

static void R_SkinXSurfaceBlendedDx7(const XSurface *surface, const DObjSkelMat *bones, GfxVertexDx7 *out)
{
    GfxVertexDx7 *dst = out;
    const XVertexInfo *in = &surface->verts->v;
    int vertCount = surface->vertCount;
    for (int vertIndex = 0; vertIndex < vertCount; ++vertIndex)
    {
        GfxVertexDx7 vertex;
        const DObjSkelMat *bone = (const DObjSkelMat *)((const byte *)bones + in->boneOffset);
        R_TransformRigidVertexDx7(in->offset, in->normal, &vertex, bone);
        vertex.color = *(const GfxColor *)in->color;
        vertex.texCoord[0] = in->texCoordX;
        vertex.texCoord[1] = in->texCoordY;
        unsigned int weights = in->numWeights;
        if (weights)
        {
            float weight = (float)in->boneWeight * (1.0f / 256.0f);
            vertex.xyz[0] *= weight;
            vertex.xyz[1] *= weight;
            vertex.xyz[2] *= weight;
            ++in;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)in;
                bone = (const DObjSkelMat *)((const byte *)bones + blend->boneOffset);
                weight = (float)blend->boneWeight * (1.0f / 65536.0f);
                --weights;
                {
                    const float *pos = blend->offset;
                    float *out = vertex.xyz;
                    float x = bone->axis[2][0] * pos[2];
                    x += bone->axis[1][0] * pos[1];
                    out[0] += (x + pos[0] * bone->axis[0][0] + bone->origin[0]) * weight;
                    float y = bone->axis[2][1] * pos[2];
                    y += bone->axis[1][1] * pos[1];
                    out[1] += (y + bone->axis[0][1] * pos[0] + bone->origin[1]) * weight;
                    float z = bone->axis[2][2] * pos[2];
                    z += bone->axis[1][2] * pos[1];
                    out[2] += (z + bone->axis[0][2] * pos[0] + bone->origin[2]) * weight;
                }
                in = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++in;
        memcpy(dst, &vertex, sizeof(vertex));
        ++dst;
    }
}

void R_SkinXSurfaceRigid(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out, int boneOffset)
{
    GfxVertex *dst = out;
    // stand-in: retail reloads bone from its slot every vertex
    const DObjSkelMat *volatile bone = (const DObjSkelMat *)((const byte *)bones + boneOffset);
    const XVertexInfo *in = &surface->verts->v;
    int remaining = surface->vertCount;
    while (remaining > 0)
    {
        __declspec(align(16)) GfxVertex vertex;
        vertex.color = *(const GfxColor *)in->color;
        vertex.texCoord[0] = in->texCoordX;
        vertex.texCoord[1] = in->texCoordY;
        MatrixTransformVertexAndBasis(in->offset, in->normal, in->binormal, in->tangent, &vertex, bone);
        ++in;
        --remaining;
        memcpy(dst, &vertex, sizeof(vertex));
        ++dst;
    }
}

void R_SkinXSurfaceRigidDx7(const XSurface *surface, const DObjSkelMat *bones,
    int boneOffset, GfxVertexDx7 *out)
{
    GfxVertexDx7 *dst = out;
    const DObjSkelMat *volatile bone = (const DObjSkelMat *)((const byte *)bones + boneOffset);
    const XVertexInfo *in = &surface->verts->v;
    int remaining = surface->vertCount;
    while (remaining > 0)
    {
        GfxVertexDx7 vertex;
        vertex.color = *(const GfxColor *)in->color;
        vertex.texCoord[0] = in->texCoordX;
        vertex.texCoord[1] = in->texCoordY;
        R_TransformRigidVertexDx7(in->offset, in->normal, &vertex, bone);
        ++in;
        --remaining;
        memcpy(dst, &vertex, sizeof(vertex));
        ++dst;
    }
}

// Retail 1001ee70: four transformed rows; only translation adds origin.
void R_GetRigidTransform(const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis)
{
    vec3_t scaledAxis[3];
    VectorScale(axis[0], scale, scaledAxis[0]);
    VectorScale(axis[1], scale, scaledAxis[1]);
    VectorScale(axis[2], scale, scaledAxis[2]);
    boneAxis[0][0] = bone->axis[0][0] * scaledAxis[0][0]
        + bone->axis[0][1] * scaledAxis[1][0] + bone->axis[0][2] * scaledAxis[2][0];
    boneAxis[0][1] = bone->axis[0][0] * scaledAxis[0][1]
        + bone->axis[0][1] * scaledAxis[1][1] + bone->axis[0][2] * scaledAxis[2][1];
    boneAxis[0][2] = bone->axis[0][0] * scaledAxis[0][2]
        + bone->axis[0][1] * scaledAxis[1][2] + bone->axis[0][2] * scaledAxis[2][2];
    boneAxis[1][0] = bone->axis[1][0] * scaledAxis[0][0]
        + bone->axis[1][1] * scaledAxis[1][0] + bone->axis[1][2] * scaledAxis[2][0];
    boneAxis[1][1] = bone->axis[1][0] * scaledAxis[0][1]
        + bone->axis[1][1] * scaledAxis[1][1] + bone->axis[1][2] * scaledAxis[2][1];
    boneAxis[1][2] = bone->axis[1][0] * scaledAxis[0][2]
        + bone->axis[1][1] * scaledAxis[1][2] + bone->axis[1][2] * scaledAxis[2][2];
    boneAxis[2][0] = bone->axis[2][0] * scaledAxis[0][0]
        + bone->axis[2][1] * scaledAxis[1][0] + bone->axis[2][2] * scaledAxis[2][0];
    boneAxis[2][1] = bone->axis[2][0] * scaledAxis[0][1]
        + bone->axis[2][1] * scaledAxis[1][1] + bone->axis[2][2] * scaledAxis[2][1];
    boneAxis[2][2] = bone->axis[2][0] * scaledAxis[0][2]
        + bone->axis[2][1] * scaledAxis[1][2] + bone->axis[2][2] * scaledAxis[2][2];
    boneAxis[3][0] = bone->origin[0] * scaledAxis[0][0]
        + bone->origin[1] * scaledAxis[1][0] + bone->origin[2] * scaledAxis[2][0] + origin[0];
    boneAxis[3][1] = bone->origin[0] * scaledAxis[0][1]
        + bone->origin[1] * scaledAxis[1][1] + bone->origin[2] * scaledAxis[2][1] + origin[1];
    boneAxis[3][2] = bone->origin[0] * scaledAxis[0][2]
        + bone->origin[1] * scaledAxis[1][2] + bone->origin[2] * scaledAxis[2][2] + origin[2];
}

// Retail 1001f000/37: rigid surface transform wrapper.
void R_SkinRigidSurface(const XSurface *xsurf, const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *boneAxis)
{
    R_GetRigidTransform((const DObjSkelMat *)((const byte *)bone + xsurf->boneOffset),
        origin, axis, scale, boneAxis);
}

// Retail 1001f030/195: cached byte offsets and per-surface rigid/blended routing.
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *modelSurface, const DObjSkelMat *bones)
{
    void *out;
    const XSurface *surface = modelSurface->surf.xsurf;
    if (modelSurface->skinnedCachedOffset >= 0)
        out = dx.skinnedCacheLockAddr + modelSurface->skinnedCachedOffset;
    else
        out = modelSurface->skinnedVert.variant;
    int boneOffset = surface->boneOffset;
    if (r_rendererInUse->current.integer == 2)
    {
        if (boneOffset == -1)
        {
            if (sys_SSE->current.enabled && r_sse_skinning->current.enabled)
                R_SkinXSurfaceBlendedDx7Sse(surface, (GfxVertexDx7 *)out, bones);
            else
                R_SkinXSurfaceBlendedDx7(surface, bones, (GfxVertexDx7 *)out);
        }
        else
            R_SkinXSurfaceRigidDx7(surface, bones, boneOffset, (GfxVertexDx7 *)out);
    }
    else
    {
        if (boneOffset == -1)
        {
            if (sys_SSE->current.enabled && r_sse_skinning->current.enabled)
                R_SkinXSurfaceBlendedSse(bones, (GfxVertex *)out, surface);
            else
                R_SkinXSurfaceBlended(surface, bones, (GfxVertex *)out);
        }
        else
            R_SkinXSurfaceRigid(surface, bones, (GfxVertex *)out, boneOffset);
    }
}

// Name unconfirmed; Retail out-of-line copy 1001f100/19, no direct callers in retail.
const trXSkin_t *R_GetDObjModelSkins(const DObj *obj, int modelIndex)
{
    return ri.XModelGetSkins(ri.DObjGetModel(obj, modelIndex));
}

// Retail 1001f120/347: material assignment precedes every allocation path.
static int R_PreSkinXSurface(GfxSceneEntity *sceneEnt, const DObj *obj,
    const DSurface_s *surface, int surfaceIndex, const char *lods, byte *surfPos)
{
    static int dynamicSkinWarnFrame;
    int modelIndex = surface->modelIndex;
    const trXSkin_t *skins = R_GetDObjModelSkins(obj, modelIndex);
    if (!skins)
        return 0;
    int lod = lods[modelIndex];
    const Material *material = ((MaterialHandle **)skins)[lod][surface->subMatIndex];
    XSurface *xsurf = ri.DObjGetSurface(obj, modelIndex, surface->subMatIndex, lod);
    sceneEnt->materials[surfaceIndex] = material;
    GfxModelSkinnedSurface *out = (GfxModelSkinnedSurface *)surfPos;
    if (!xsurf->surfRigid.vb)
    {
    if (r_skinCache->current.enabled && xsurf->indexBuffer)
    {
        out->skinnedVert.variant = 0;
        out->skinnedCachedOffset = R_AllocSkinnedCachedVerts(xsurf->vertCount);
        if (out->skinnedCachedOffset >= 0)
        {
            volatile uintptr_t addr = (uintptr_t)dx.skinnedCacheLockAddr + frontEndDataOut->skinnedCacheVb->used;
            if (addr)
                goto done;
        }
    }
    out->skinnedCachedOffset = -1;
    {
        int stride;
        if (r_rendererInUse->current.integer == 2)
            stride = 36;
        else
            stride = 64;
        int needed = stride * xsurf->vertCount;
        if (R_TEMP_SKIN->tempSkinPos + needed > 0xa00000)
        {
            if (dynamicSkinWarnFrame != frontEndDataOut->frameCount)
            {
                dynamicSkinWarnFrame = frontEndDataOut->frameCount;
                ri.Printf(2, "TEMP_SKIN_BUF_SIZE exceeded - not skinning surface\n");
            }
            return 0;
        }
        out->skinnedVert.variant = R_TEMP_SKIN->tempSkinBuf + R_TEMP_SKIN->tempSkinPos;
        R_TEMP_SKIN->tempSkinPos += needed;
        ri.Z_VirtualCommitInternal(out->skinnedVert.variant, needed);
    }
done:
    out->surf.xsurf = xsurf;
    out->surf.surfType = (surfaceType_t)3;
    return sizeof(GfxModelSkinnedSurface);
    }
    out->surf.xsurf = xsurf;
    out->surf.surfType = (surfaceType_t)4;
    return sizeof(GfxModelRigidSurface);
}

// Retail 1001f280/24: check if DX7 technique has gridLighting on pass 0.
__forceinline byte Material_UsesDx7GridLighting(const Material *material)
{
    const MaterialTechnique *technique = material->techniqueSet->techniques[12];
    if (!technique || !technique->passCount)
        return 0;
    return technique->passArray.dx7[0].gridLighting;
}

// Retail 1001f2a0/479: DX7 cache publication requires a grid-lighting pass.
static int R_PreSkinStaticSurface(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex,
    const XModel *model, XSurface *xsurf, int surfaceIndex, int lod,
    qboolean *needSkinningSurf, byte *surfPos)
{
    static int dynamicSkinWarnFrame;
    const trXSkin_t *skins = ri.XModelGetSkins(model);
    if (!skins)
        return 0;
    const Material *material = ((MaterialHandle **)skins)[lod][surfaceIndex];
    sceneEnt->materials[surfaceIndex] = material;
    if (ent->reType == 2 && r_smc_enable->current.enabled && xsurf->boneOffset != -1)
    {
        if (r_rendererInUse->current.integer == 2)
        {
            if (!Material_UsesDx7GridLighting(material))
                goto uncached;
        }
        GfxStaticSurface *surface = &rg.smodelDyncs[smodelIndex].staticSurfs[surfaceIndex];
        if (!surface->cachedLods[lod])
            surface->cachedLods[lod] = R_CacheStaticModelSurface(surface, xsurf, smodelIndex, material);
        if (surface->cachedLods[lod])
        {
            R_UsedCachedStaticModelSurface(surface->cachedLods[lod]);
            GfxStaticModelCachedSurface *out = (GfxStaticModelCachedSurface *)surfPos;
            out->surf.surfType = (surfaceType_t)5;
            out->surf.xsurf = xsurf;
            out->surface = surface->cachedLods[lod];
            out->ent = ent;
            return sizeof(GfxStaticModelCachedSurface);
        }
    }
uncached:
    GfxModelSkinnedSurface *out = (GfxModelSkinnedSurface *)surfPos;
    if (!xsurf->surfRigid.vb)
    {
    if (r_skinCache->current.enabled && xsurf->indexBuffer)
    {
        out->skinnedVert.variant = 0;
        out->skinnedCachedOffset = R_AllocSkinnedCachedVerts(xsurf->vertCount);
        if (out->skinnedCachedOffset >= 0)
        {
            volatile uintptr_t addr = (uintptr_t)dx.skinnedCacheLockAddr + frontEndDataOut->skinnedCacheVb->used;
            if (addr)
                goto done;
        }
    }
    out->skinnedCachedOffset = -1;
    {
        int stride;
        if (r_rendererInUse->current.integer == 2)
            stride = 36;
        else
            stride = 64;
        int needed = stride * xsurf->vertCount;
        if (R_TEMP_SKIN->tempSkinPos + needed > 0xa00000)
        {
            if (dynamicSkinWarnFrame != frontEndDataOut->frameCount)
            {
                dynamicSkinWarnFrame = frontEndDataOut->frameCount;
                ri.Printf(2, "TEMP_SKIN_BUF_SIZE exceeded - not skinning surface\n");
            }
            return 0;
        }
        out->skinnedVert.variant = R_TEMP_SKIN->tempSkinBuf + R_TEMP_SKIN->tempSkinPos;
        R_TEMP_SKIN->tempSkinPos += needed;
        ri.Z_VirtualCommitInternal(out->skinnedVert.variant, needed);
    }
done:
    out->surf.surfType = (surfaceType_t)3;
    out->surf.xsurf = xsurf;
    *needSkinningSurf = 1;
    return sizeof(GfxModelSkinnedSurface);
    }
    out->surf.xsurf = xsurf;
    out->surf.surfType = (surfaceType_t)4;
    *needSkinningSurf = 1;
    return sizeof(GfxModelRigidSurface);
}

// Retail 1001f480/65; the helper name is descriptive.
byte *R_SkinXModelSurface(const DObjSkelMat *bone, const GfxEntity *entity, byte *cursor)
{
    GfxModelSurface *surface = (GfxModelSurface *)cursor;
    if (surface->surfType != 5)
    {
        if (surface->surfType == 4)
        {
            GfxModelRigidSurface *rigid = (GfxModelRigidSurface *)cursor;
            R_SkinRigidSurface(surface->xsurf, bone, entity->origin, entity->axis, entity->scale, rigid->boneAxis);
            return cursor + 56;
        }
        R_SkinXSurfaceSkinned((GfxModelSkinnedSurface *)cursor, bone);
    }
    return cursor + 16;
}

// Name unconfirmed; Retail out-of-line copy 1001f4d0/71, inlined into R_SkinXModelCmd.
byte *R_SkinXModelCmdSurface(const DObjSkelMat *bones, int matOffset, const GfxEntity *entity, byte *cursor)
{
    const DObjSkelMat *bone = bones + matOffset;
    GfxModelSurface *surface = (GfxModelSurface *)cursor;
    if (surface->surfType == 3)
    {
        R_SkinXSurfaceSkinned((GfxModelSkinnedSurface *)cursor, bone);
        return cursor + 16;
    }
    if (surface->surfType == 5)
        return cursor + 16;
    GfxModelRigidSurface *rigid = (GfxModelRigidSurface *)cursor;
    R_SkinRigidSurface(surface->xsurf, bone, entity->origin, entity->axis, entity->scale, rigid->boneAxis);
    return cursor + 56;
}

// Retail 1001f520/135: one aligned pose, then variable-size surface records.
void R_SkinRigidXModelCmd(SkinRigidXModelCmd *cmd)
{
    byte boneStorage[sizeof(DObjSkelMat) + 16];
    DObjSkelMat *bone = (DObjSkelMat *)(((size_t)boneStorage + 15) & ~(size_t)15);
    R_ConvertAnimMatToSkelMat(&cmd->mat, bone);
    byte *cursor = (byte *)cmd->surfs;
    for (int index = 0; index < cmd->surfCount; ++index)
        cursor = R_SkinXModelSurface(bone, cmd->e, cursor);
}

// Retail 1001f5b0/84: convert only the bones selected by the surface bitset.
static __declspec(noinline) void R_ConvertSurfaceBones(const SkinXModelCmd *cmd, DObjSkelMat *out)
{
    int count = cmd->boneCount;
    const DObjAnimMat *in = cmd->mat;
    for (int index = 0; index < count; ++index, ++in)
    {
        if (cmd->surfacePartBits[index >> 5] & (1u << (index & 31)))
            R_ConvertAnimMatToSkelMat(in, &out[index]);
    }
}

// Retail 1001f610/152: offsets select a skeleton base before per-surface routing.
void R_SkinXModelCmd(SkinXModelCmd *cmd, int context)
{
    DObjSkelMat *bones = g_skinBuffers[context].matArrayBuf;
    R_ConvertSurfaceBones(cmd, bones);
    byte *cursor = (byte *)cmd->surfs;
    for (int index = 0; index < cmd->surfCount; ++index)
        cursor = R_SkinXModelCmdSurface(bones, cmd->matOffset[index], cmd->e, cursor);
}

// Retail 1001f6b0/34: select DObj or bind model to rg.modelDObj.
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent)
{
    if (ent->reType == 0)
        return sceneEnt->u.obj;
    DObj *obj = rg.modelDObj;
    ri.DObjSetModel(obj, sceneEnt->u.model);
    return obj;
}

// Retail 1001f6f0/886: all-cached static surfaces need no further skinning.
// CoD4 name; Retail out-of-line copy 1001f6e0/8: skinning finished.
void R_FlagXModelAsSkinned(GfxSceneEntity *sceneEnt)
{
    sceneEnt->cullState = 4;
}

void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex)
{
    static int skinWarnFrame;
    long volatile *state = (long volatile *)&sceneEnt->cullState;
    if (*state >= 4)
        return;
    if (InterlockedCompareExchange(state, 3, 2) != 2)
    {
        while (*state < 4) {}
        return;
    }
    const XModel *model = sceneEnt->u.model;
    if (ri.XModelBad(model))
    {
        if (developer->current.integer)
        {
            ri.DObjSetModel(rg.modelDObj, model);
            R_XModelDebugBoxes(sceneEnt, ent, rg.modelDObj);
            R_XModelDebugAxes(sceneEnt, ent, rg.modelDObj);
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    int boneCount = ri.XModelNumBones(model);
    float distance = R_GetModelLodDistance(ent->origin, ent->scale);
    int lod = ri.XModelGetLodForDist(model, distance);
    if (lod < 0)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    XSurface **surfaces;
    int *partBits;
    int surfaceCount = ri.XModelGetSurfaces(model, &surfaces, lod, &partBits);
    int firstMaterial = InterlockedExchangeAdd((long *)&scene.sceneEntMaterialCount, surfaceCount);
    if ((unsigned int)(firstMaterial + surfaceCount) > 4096)
    {
        scene.sceneEntMaterialCount = 4096;
        if (skinWarnFrame != frontEndDataOut->frameCount)
        {
            skinWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "MAX_SCENE_MATERIALS exceeded - not drawing surface\n");
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    sceneEnt->materials = scene.sceneMaterials + firstMaterial;
    byte surfBuffer[3584];
    qboolean needSkinningSurf = 0;
    int index = 0;
    byte *surfPos = surfBuffer;
    for (; index < surfaceCount; ++index)
    {
        int bytes = R_PreSkinStaticSurface(sceneEnt, ent, smodelIndex, model,
            surfaces[index], index, lod, &needSkinningSurf, surfPos);
        if (!bytes)
        {
            R_FlagXModelAsSkinned(sceneEnt);
            return;
        }
        surfPos += bytes;
    }
    int size = surfPos - surfBuffer;
    int offset = InterlockedExchangeAdd((long *)&frontEndDataOut->surfPos, size);
    if ((unsigned int)(offset + size) > 0x20000)
    {
        frontEndDataOut->surfPos = 0x20000;
        if (skinWarnFrame != frontEndDataOut->frameCount)
        {
            skinWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "MAX_SCENE_SURFS_SIZE exceeded - not drawing surface\n");
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    sceneEnt->surfs = (surfaceType_t *)(frontEndDataOut->surfsBuffer + offset);
    memcpy(sceneEnt->surfs, surfBuffer, size);
    sceneEnt->surfCount = surfaceCount;
    if (r_xdebug->current.integer)
    {
        ri.DObjSetModel(rg.modelDObj, model);
        R_XModelDebug(sceneEnt, ent, rg.modelDObj);
    }
    if (!needSkinningSurf)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    const DObjAnimMat *boneMatrix = ri.XModelGetBasePose(model);
    if (boneCount == 1)
    {
        SkinRigidXModelCmd command;
        command.surfs = sceneEnt->surfs;
        command.surfCount = surfaceCount;
        command.e = ent;
        command.mat = *boneMatrix;
        R_SkinRigidXModelCmd(&command);
    }
    else
    {
        SkinXModelCmd command;
        memcpy(command.surfacePartBits, partBits, sizeof(command.surfacePartBits));
        for (int surfIndex = 0; surfIndex < surfaceCount; ++surfIndex)
            command.matOffset[surfIndex] = 0;
        command.surfs = sceneEnt->surfs;
        command.e = ent;
        command.mat = boneMatrix;
        command.surfCount = (byte)surfaceCount;
        command.boneCount = (byte)boneCount;
        R_AddFrontendCmd(surfaceCount > 10 ? 7 : 6, &command);
    }
    R_FlagXModelAsSkinned(sceneEnt);
}

// Retail 1001fa70/766: acquire state 2 -> 3 before publishing scene surfaces.
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent)
{
    static int skinWarnFrame;
    long volatile *state = (long volatile *)&sceneEnt->cullState;
    if (*state >= 4)
        return;
    if (InterlockedCompareExchange(state, 3, 2) != 2)
    {
        while (*state < 4) {}
        return;
    }
    const DObj *obj = sceneEnt->u.obj;
    if (ri.DObjBad(obj))
    {
        if (developer->current.integer)
        {
            R_XModelDebugBoxes(sceneEnt, ent, obj);
            R_XModelDebugAxes(sceneEnt, ent, obj);
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    int boneCount = ri.DObjNumBones(obj);
    DSurface_s surfaces[64];
    SkinXModelCmd skinCmd;
    char lods[8];
    int surfaceCount = R_GetSurfaceData(ent, obj, surfaces, skinCmd.surfacePartBits, lods);
    if (!surfaceCount)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    const DObjAnimMat *boneMatrix = ri.DObjGetRotTransArray(obj);
    if (!boneMatrix)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    int firstMaterial = InterlockedExchangeAdd((long *)&scene.sceneEntMaterialCount, surfaceCount);
    if ((unsigned int)(firstMaterial + surfaceCount) > 4096)
    {
        scene.sceneEntMaterialCount = 4096;
        if (skinWarnFrame != frontEndDataOut->frameCount)
        {
            skinWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "MAX_SCENE_MATERIALS exceeded - not drawing surface\n");
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    sceneEnt->materials = scene.sceneMaterials + firstMaterial;
    byte surfBuffer[3584];
    byte *cursor = surfBuffer;
    for (int index = 0; index < surfaceCount; ++index)
    {
        int bytes = R_PreSkinXSurface(sceneEnt, obj, &surfaces[index], index, lods, cursor);
        if (!bytes)
        {
            R_FlagXModelAsSkinned(sceneEnt);
            return;
        }
        cursor += bytes;
    }
    int size = cursor - surfBuffer;
    int offset = InterlockedExchangeAdd((long *)&frontEndDataOut->surfPos, size);
    if ((unsigned int)(offset + size) > 0x20000)
    {
        frontEndDataOut->surfPos = 0x20000;
        if (skinWarnFrame != frontEndDataOut->frameCount)
        {
            skinWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "MAX_SCENE_SURFS_SIZE exceeded - not drawing surface\n");
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    sceneEnt->surfs = (surfaceType_t *)(frontEndDataOut->surfsBuffer + offset);
    memcpy(sceneEnt->surfs, surfBuffer, size);
    sceneEnt->surfCount = surfaceCount;
    if (r_xdebug->current.integer)
        R_XModelDebug(sceneEnt, ent, obj);
    if (boneCount == 1)
    {
        SkinRigidXModelCmd command;
        command.surfs = sceneEnt->surfs;
        command.surfCount = surfaceCount;
        command.e = ent;
        command.mat = *boneMatrix;
        R_AddFrontendCmd(2, &command);
    }
    else
    {
        for (int index = 0; index < surfaceCount; ++index)
        {
            int modelIndex = surfaces[index].modelIndex;
            skinCmd.matOffset[index] = (byte)ri.DObjGetMatOffset(obj, modelIndex);
        }
        skinCmd.surfs = sceneEnt->surfs;
        skinCmd.e = ent;
        skinCmd.mat = boneMatrix;
        skinCmd.surfCount = (byte)surfaceCount;
        skinCmd.boneCount = (byte)boneCount;
        R_AddFrontendCmd(surfaceCount > 10 ? 7 : 6, &skinCmd);
    }
    R_FlagXModelAsSkinned(sceneEnt);
}

void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent)
{
    if (ent->reType == 1)
        R_SkinXModel(sceneEnt, ent, -1);
    else
        R_SkinSceneDObj(sceneEnt, ent);
}

// Mac entry points; the PC draw caller inlines this routing.
void R_SkinStaticModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex)
{
    R_SkinXModel(sceneEnt, ent, smodelIndex);
}

static void R_SetEntityOriginBounds(GfxSceneEntity *sceneEnt, const float *origin)
{
    VectorCopy(origin, sceneEnt->curMins);
    VectorCopy(origin, sceneEnt->curMaxs);
}

// Retail 1001fdd0; no historical helper name is asserted.
static void R_ExpandBoneBounds(const vec3_t *bounds, const float *origin,
    const vec3_t *axis, vec3_t *out)
{
    for (int index = 0; index < 3; ++index)
    {
        int offset = I_sel(FloatAsInt(&axis[0][index]), 0, 12);
        float lower = ((const float *)((const byte *)bounds + offset))[0] * axis[0][index] + origin[index];
        float upper = ((const float *)((const byte *)bounds - offset))[3] * axis[0][index] + origin[index];
        offset = I_sel(FloatAsInt(&axis[1][index]), 0, 12);
        lower += ((const float *)((const byte *)bounds + offset))[1] * axis[1][index];
        upper += ((const float *)((const byte *)bounds - offset))[4] * axis[1][index];
        offset = I_sel(FloatAsInt(&axis[2][index]), 0, 12);
        lower += ((const float *)((const byte *)bounds + offset))[2] * axis[2][index];
        upper += ((const float *)((const byte *)bounds - offset))[5] * axis[2][index];
        if (out[0][index] > lower) out[0][index] = lower;
        if (upper > out[1][index]) out[1][index] = upper;
    }
}

// Name unconfirmed; Retail out-of-line copy 1001ffb0/8: bounds published.
void R_SetSceneEntBounded(GfxSceneEntity *sceneEnt)
{
    sceneEnt->cullState = 2;
}

void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent)
{
    DSurface_s surfaces[64];
    int partBits[4];
    char lods[8];
    XBoneInfo *boneInfo[128];
    vec3_t bounds[2], axis[3];
    if (sceneEnt->cullState >= 2)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, 1, 0))
    {
        while (sceneEnt->cullState < 2) {}
        return;
    }
    const DObj *obj = R_GetGfxEntityDObj(sceneEnt, ent);
    if (ri.DObjBad(obj))
    {
        if (developer->current.integer)
        {
            R_XModelDebugBoxes(sceneEnt, ent, obj);
            R_XModelDebugAxes(sceneEnt, ent, obj);
        }
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
    if (!R_GetSurfaceData(ent, obj, surfaces, partBits, lods))
    {
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
    R_DObjCalcPose(sceneEnt, obj, partBits);
    const DObjAnimMat *boneMatrix = ri.DObjGetRotTransArray(obj);
    if (!boneMatrix)
    {
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
    ClearBounds(bounds[0], bounds[1]);
    ri.DObjGetBoneInfo(obj, boneInfo);
    int boneCount = ri.DObjNumBones(obj);
    for (int bone = 0; bone < boneCount; ++bone)
    {
        if (partBits[bone >> 5] & (1u << (bone & 31)))
        {
            ConvertQuatToMat(&boneMatrix[bone], axis);
            R_ExpandBoneBounds(boneInfo[bone]->bounds, boneMatrix[bone].trans, axis, bounds);
        }
    }
    GetRotatedBounds(bounds, ent->origin, ent->axis, (vec3_t *)&sceneEnt->curMins);
    R_SetSceneEntBounded(sceneEnt);
}

void R_DObjGetSurfMaterials(DObj *obj, char lod, MaterialHandle *matHandleArray)
{
    char lods[8];
    int partBits[4];
    DSurface_s surfaces[64];
    int numModels;
    int i;
    int surfaceCount;
    int surfaceIndex;
    int modelIndex;
    const trXSkin_t *skins;

    numModels = ri.DObjGetNumModels(obj);
    for (i = 0; i < numModels; ++i)
        lods[i] = lod;
    surfaceCount = ri.DObjGetSurfaceList(obj, surfaces, partBits, lods);
    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
    {
        modelIndex = surfaces[surfaceIndex].modelIndex;
        skins = R_GetDObjModelSkins(obj, modelIndex);
        if (!skins)
            matHandleArray[surfaceIndex] = 0;
        else
            matHandleArray[surfaceIndex] = ((MaterialHandle **)skins)[lods[modelIndex]][surfaces[surfaceIndex].subMatIndex];
    }
}

void R_DObjReplaceMaterial(DObj *obj, char lod, int surfaceIndex, MaterialHandle material)
{
    char lods[8];
    int partBits[4];
    DSurface_s surfaces[64];
    int numModels;
    int i;
    int modelIndex;
    const trXSkin_t *skins;

    numModels = ri.DObjGetNumModels(obj);
    for (i = 0; i < numModels; ++i)
        lods[i] = lod;
    ri.DObjGetSurfaceList(obj, surfaces, partBits, lods);
    modelIndex = surfaces[surfaceIndex].modelIndex;
    skins = R_GetDObjModelSkins(obj, modelIndex);
    if (skins)
        ((MaterialHandle **)skins)[lods[modelIndex]][surfaces[surfaceIndex].subMatIndex] = material;
}

// Retail 10020310/21: Mac name; same body as R_ReleaseAllModels.
void R_ShutdownModels()
{
    ri.DB_EnumXAssets(1, R_ReleaseModel, 0, 1);
}

// Retail order: release helpers sit right after R_DObjReplaceMaterial (10020330, 10020350).
static void R_ReleaseModel(XAssetHeader header, void *data)
{
    if (ri.XModelBad(header.model))
        return;
    XModelUnoptimize(header.model);
}

void R_ReleaseAllModels()
{
    ri.DB_EnumXAssets(1, R_ReleaseModel, 0, 1);
}

// Retail 10020370/11: Mac name, no retail caller.
void *Model_Alloc(int size)
{
    return ri.Hunk_AllocInternal(size);
}

static void R_OptimizeModel(XAssetHeader header, void *data)
{
    if (ri.XModelBad(header.model))
        return;
    XModelOptimize(header.model);
}

// Retail 100203a0/33: Mac name; same body as R_FinishLoadingModels.
void R_OptimizeAllModels()
{
    if (!r_optimizeXModels->current.integer)
        return;
    ri.DB_EnumXAssets(1, R_OptimizeModel, 0, 1);
}

// Name unconfirmed; Retail out-of-line copies 100203d0/100203e0/100203f0 (r_model tail).
inline __m128 Vec4SplatX(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0);
}

inline __m128 Vec4SplatY(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0x55);
}

inline __m128 Vec4SplatZ(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0xaa);
}
