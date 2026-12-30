#include <xmmintrin.h>
#include "r_local.h"
#include "gfx.h"
#include "r_host.h"
#include "r_names.h"
#include "universal/assertive.h"
#ifdef GFX_TOOLS
#include "renderer/r_xanim.h"
#endif
extern DxGlobals dx;
extern int alwaysfails;
extern "C" __declspec(dllimport) long __stdcall InterlockedExchangeAdd(long volatile *addend, long value);
extern "C" __declspec(dllimport) long __stdcall InterlockedExchange(long volatile *target, long value);
extern "C" __declspec(dllimport) long __stdcall InterlockedCompareExchange(long volatile *, long, long);
extern const dvar_t *developer;
extern const dvar_t *r_optimizeXModels;
extern const dvar_t *r_rendererInUse;
extern const dvar_t *r_skinCache;
extern const dvar_t *r_sse_skinning;
extern const dvar_t *r_xdebug;
extern const dvar_t *sys_SSE;
extern SkinBuffers g_skinBuffers[];
void RB_LogPrint(const char *text);
bool R_ValidXModelName(const char *name);
void R_FatalLockError(HRESULT hr);
#ifdef GFX_TOOLS
const Material *Material_FromHandle(MaterialHandle handle);
#endif
void XModelOptimize(XModel *model);
void XModelUnoptimize(XModel *model);
XVertexInfo *XSurfaceGetVertexInfoArray(const XSurface *surf);
int XSurfaceGetNumVerts(const XSurface *surface);
int XSurfaceGetBoneOffset(const XSurface *surf);
void TransformVectorByAnimMat(const float *in, const DObjAnimMat *mat, float *out);
void R_AddDebugLine(DebugGlobals *debug, const float *start, const float *end, const float *color);
void R_AddFrontendCmd(int type, void *data);
void *Model_Alloc(int size);
static void R_OptimizeModel(XAssetHeader header, void *data);
static void R_ReleaseModel(XAssetHeader header, void *data);
static __m128 Vec4SplatX(const __m128 &v);
static __m128 Vec4SplatY(const __m128 &v);
static __m128 Vec4SplatZ(const __m128 &v);
#ifdef GFX_TOOLS
#define TEMP_SKIN_BUF_SIZE 0x5000000
#else
#define TEMP_SKIN_BUF_SIZE 0xa00000
#include "xanim/xanim_quat.h"
extern const dvar_t *r_smc_enable;
GfxStaticModelSurfaceCached *R_CacheStaticModelSurface(GfxStaticSurface *surface,
    const XSurface *xsurf, int smodelIndex, const Material *material);
void R_UsedCachedStaticModelSurface(GfxStaticModelSurfaceCached *surface);
__declspec(noinline) XModel *R_RegisterModel(const char *name);
void R_ConvertSurfaceBones(const SkinXModelCmd *skinCmd, DObjSkelMat *matArray);
#define R_TEMP_SKIN frontEndDataOut

inline void ConvertQuatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out)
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
#endif
static const int boxVerts[24][3] = {
    {0,0,0},{1,0,0}, {0,0,0},{0,1,0},
    {1,1,0},{1,0,0}, {1,1,0},{0,1,0},
    {0,0,1},{1,0,1}, {0,0,1},{0,1,1},
    {1,1,1},{1,0,1}, {1,1,1},{0,1,1},
    {0,0,0},{0,0,1}, {1,0,0},{1,0,1},
    {0,1,0},{0,1,1}, {1,1,0},{1,1,1},
};
// original name unknown
int R_GetThirdWord(const int *data)
{
    return data[2];
}

static void *Hunk_AllocXModelPrecache(int size)
{
    return Hunk_AllocInternal(size);
}

static void *Hunk_AllocXModelPrecacheColl(int size)
{
    return Hunk_AllocInternal(size);
}


XModel *R_RegisterModel(const char *name)
{
    if (!R_ValidXModelName(name))
    {
        ri.Printf(2, "R_RegisterModel: Invalid model name '%s'\n", name);
        return 0;
    }
    return XModelPrecache(name + 7, Hunk_AllocXModelPrecache, Hunk_AllocXModelPrecacheColl);
}

GfxBrushModel *R_RegisterInlineModel(int modelIndex)
{
#line 194
    assert( rgp.world );
    assert( modelIndex >= 0 );
    assert( modelIndex < rgp.world->modelCount );
    return &rgp.world->models[modelIndex];
}

void R_FinishLoadingModels()
{
    if (!r_optimizeXModels->current.integer)
        return;
    DB_EnumXAssets(1, R_OptimizeModel, 0, 1);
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
float R_GetModelLodDistance(const float *origin, float scale) // original name unknown
{
    float distance;
#line 240
    assert( rg.lodParmsValid );
    distance = Vec3Distance(origin, rg.lodParms.origin);
    distance = rg.lodParms.scale * distance + rg.lodParms.bias;
    if (scale != 0.0f)
        distance /= scale;
    return distance;
}

#ifdef GFX_TOOLS
static int R_GetSurfaceData(const DObj *obj, DSurface_s *surfaces, int *partBits, char *lods)
#else
static int R_GetSurfaceData(const GfxEntity *ent, const DObj *obj, DSurface_s *surfaces, int *partBits, char *lods)
#endif
{
    int modelCount;
    int modelIndex;
#ifndef GFX_TOOLS
    float distance;
#endif

#line 257
    assert( obj );
    modelCount = DObjGetNumModels(obj);

    sanity( modelCount <= DOBJ_MAX_SUBMODELS );
#ifndef GFX_TOOLS
    distance = R_GetModelLodDistance(ent->origin, ent->scale);
#endif
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex)
#ifdef GFX_TOOLS
        lods[modelIndex] = 0;
#else
        lods[modelIndex] = (char)DObjGetLodForDist(obj, modelIndex, distance);
#endif
    return DObjGetSurfaces(obj, surfaces, partBits, lods);
}

static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits)
{
    if (sceneEnt->cent)
    {
#line 283
        assert( obj );
        RI_Slot139((int)sceneEnt->cent, (int)obj, (int)partBits);
    }
}

static void R_XModelDebugBoxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj)
{
    DSurface_s surfaces[64];
    int partBits[4];
    char lods[8];
    XBoneInfo *boneInfo[128];
    const DObjAnimMat *boneMatrix;
    int boneCount;
    int boneIndex;

#ifdef GFX_TOOLS
    R_GetSurfaceData(obj, surfaces, partBits, lods);
#else
    R_GetSurfaceData(ent, obj, surfaces, partBits, lods);
#endif
    R_DObjCalcPose(sceneEnt, obj, partBits);
#line 312
    assert( obj );
    boneCount = DObjNumBones(obj);
    assert( boneCount <= DOBJ_MAX_PARTS );
    DObjGetBoneInfo(obj, boneInfo);
    boneMatrix = DObjGetRotTransArray(obj);
    if (!boneMatrix)
        return;
    const float color[4] = {1.0f, 1.0f, 1.0f, 0.0f};
    for (boneIndex = 0; boneIndex < boneCount; ++boneIndex)
    {
        if (!(partBits[boneIndex >> 5] & (1 << (boneIndex & 31))))
            continue;
        const vec3_t *bounds = boneInfo[boneIndex]->bounds;
        const int (*edge)[3] = boxVerts;
        for (int count = 12; count; --count)
        {
            vec3_t corner, point, start, end;
            corner[0] = bounds[edge[0][0]][0];
            corner[1] = bounds[edge[0][1]][1];
            corner[2] = bounds[edge[0][2]][2];
            TransformVectorByAnimMat(corner, &boneMatrix[boneIndex], point);
            MatrixTransformVector(point, ent->axis, start);
            VectorAdd(start, ent->origin, start);
            ++edge;
            corner[0] = bounds[edge[0][0]][0];
            corner[1] = bounds[edge[0][1]][1];
            corner[2] = bounds[edge[0][2]][2];
            TransformVectorByAnimMat(corner, &boneMatrix[boneIndex], point);
            const vec3_t *entAxis = ent->axis;
            MatrixTransformVector(point, entAxis, end);
            VectorAdd(end, ent->origin, end);
            ++edge;
            R_AddDebugLine(&frontEndDataOut->debugGlobals, start, end, color);
        }
    }
}

static void R_XModelDebugAxes(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj)
{
    DSurface_s surfaces[64];
    int partBits[4];
    char lods[8];
    const DObjAnimMat *boneMatrix;
    int boneCount;
    int boneIndex;
    int axis;
#ifdef GFX_TOOLS
    R_GetSurfaceData(obj, surfaces, partBits, lods);
#else
    R_GetSurfaceData(ent, obj, surfaces, partBits, lods);
#endif
    R_DObjCalcPose(sceneEnt, obj, partBits);
    vec3_t translation[3] = {{6,0,0},{0,6,0},{0,0,6}};
#line 387
    assert( obj );
    boneCount = DObjNumBones(obj);
    boneMatrix = DObjGetRotTransArray(obj);
    if (!boneMatrix)
        return;
    for (boneIndex = 0; boneIndex < boneCount; ++boneIndex)
    {
        if (!(partBits[boneIndex >> 5] & (1 << (boneIndex & 31))))
            continue;
        for (axis = 0; axis < 3; ++axis)
        {
            float color[4] = {0,0,0,0};
            vec3_t point, start, end;
            color[axis] = 1.0f;
            TransformVectorByAnimMat(vec3_origin, &boneMatrix[boneIndex], point);
            MatrixTransformVector(point, ent->axis, start);
            VectorAdd(start, ent->origin, start);
            TransformVectorByAnimMat(translation[axis], &boneMatrix[boneIndex], point);
#ifndef GFX_TOOLS
            const vec3_t *entAxis = ent->axis;
            end[0] = point[0] * entAxis[0][0] + point[1] * entAxis[1][0] + point[2] * entAxis[2][0];
            end[1] = point[0] * entAxis[0][1] + point[1] * entAxis[1][1] + point[2] * entAxis[2][1];
            end[2] = point[0] * entAxis[0][2] + point[1] * entAxis[1][2] + point[2] * entAxis[2][2];
#else
            MatrixTransformVector(point, ent->axis, end);
#endif
            VectorAdd(end, ent->origin, end);
            R_AddDebugLine(&frontEndDataOut->debugGlobals, start, end, color);
        }
    }
}

static void R_XModelDebug(const GfxSceneEntity *sceneEnt, const GfxEntity *ent, const DObj *obj)
{
    if (r_xdebug->current.integer & 1)
        R_XModelDebugBoxes(sceneEnt, ent, obj);
    if (r_xdebug->current.integer & 2)
        R_XModelDebugAxes(sceneEnt, ent, obj);
}
#ifdef GFX_TOOLS
void MatrixTransformVertexAndBasis(const float *offset, const float *normal, const float *binormal, const float *tangent, const DObjSkelMat *mat, GfxVertex *out)
{
    out->normal[0] = normal[0] * mat->axis[0][0] + normal[1] * mat->axis[1][0] + normal[2] * mat->axis[2][0];
    out->normal[1] = normal[0] * mat->axis[0][1] + normal[1] * mat->axis[1][1] + normal[2] * mat->axis[2][1];
    out->normal[2] = normal[0] * mat->axis[0][2] + normal[1] * mat->axis[1][2] + normal[2] * mat->axis[2][2];
    out->binormal[0] = binormal[0] * mat->axis[0][0] + binormal[1] * mat->axis[1][0] + binormal[2] * mat->axis[2][0];
    out->binormal[1] = binormal[0] * mat->axis[0][1] + binormal[1] * mat->axis[1][1] + binormal[2] * mat->axis[2][1];
    out->binormal[2] = binormal[0] * mat->axis[0][2] + binormal[1] * mat->axis[1][2] + binormal[2] * mat->axis[2][2];
    out->tangent[0] = tangent[0] * mat->axis[0][0] + tangent[1] * mat->axis[1][0] + tangent[2] * mat->axis[2][0];
    out->tangent[1] = tangent[0] * mat->axis[0][1] + tangent[1] * mat->axis[1][1] + tangent[2] * mat->axis[2][1];
    out->tangent[2] = tangent[0] * mat->axis[0][2] + tangent[1] * mat->axis[1][2] + tangent[2] * mat->axis[2][2];
    out->xyzw[0] = offset[0] * mat->axis[0][0] + offset[1] * mat->axis[1][0] + offset[2] * mat->axis[2][0] + mat->origin[0];
    out->xyzw[1] = offset[0] * mat->axis[0][1] + offset[1] * mat->axis[1][1] + offset[2] * mat->axis[2][1] + mat->origin[1];
    out->xyzw[2] = offset[0] * mat->axis[0][2] + offset[1] * mat->axis[1][2] + offset[2] * mat->axis[2][2] + mat->origin[2];
    out->xyzw[3] = 1.0f;
}
#else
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
#endif

#ifdef GFX_TOOLS
void R_TransformRigidVertexDx7(const float *offset, const float *normal, const DObjSkelMat *mat, GfxVertexDx7 *out) // original name unknown
{
    out->normal[0] = normal[0] * mat->axis[0][0] + normal[1] * mat->axis[1][0] + normal[2] * mat->axis[2][0];
    out->normal[1] = normal[0] * mat->axis[0][1] + normal[1] * mat->axis[1][1] + normal[2] * mat->axis[2][1];
    out->normal[2] = normal[0] * mat->axis[0][2] + normal[1] * mat->axis[1][2] + normal[2] * mat->axis[2][2];
    out->xyz[0] = offset[0] * mat->axis[0][0] + offset[1] * mat->axis[1][0] + offset[2] * mat->axis[2][0] + mat->origin[0];
    out->xyz[1] = offset[0] * mat->axis[0][1] + offset[1] * mat->axis[1][1] + offset[2] * mat->axis[2][1] + mat->origin[1];
    out->xyz[2] = offset[0] * mat->axis[0][2] + offset[1] * mat->axis[1][2] + offset[2] * mat->axis[2][2] + mat->origin[2];
}
#else
static void R_TransformRigidVertexDx7(const float *position, const float *normal, GfxVertexDx7 *out, const DObjSkelMat *bone) // original name unknown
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
#endif

#ifdef GFX_TOOLS
inline void R_BlendSkinPosition(const float *offset, float weight, const DObjSkelMat *mat, float *out) // original name unknown
{
    out[0] += (offset[0] * mat->axis[0][0] + offset[1] * mat->axis[1][0] + offset[2] * mat->axis[2][0] + mat->origin[0]) * weight;
    out[1] += (offset[0] * mat->axis[0][1] + offset[1] * mat->axis[1][1] + offset[2] * mat->axis[2][1] + mat->origin[1]) * weight;
    out[2] += (offset[0] * mat->axis[0][2] + offset[1] * mat->axis[1][2] + offset[2] * mat->axis[2][2] + mat->origin[2]) * weight;
}
#else
void R_BlendSkinPosition(const float *in, // original name unknown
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
#endif

#ifdef GFX_TOOLS
void R_LockSkinnedCache()
#else
void R_LockSkinnedCache(int lockType)
#endif
{
    LPDIRECT3DVERTEXBUFFER9 vb;
    HRESULT hr;

#line 477
    assert( !dx.skinnedCacheLockAddr );
    vb = (LPDIRECT3DVERTEXBUFFER9)frontEndDataOut->skinnedCacheVb->buffer;

    assert( vb );
    hr = vb->Lock(0, 0, (void **)&dx.skinnedCacheLockAddr, D3DLOCK_DISCARD);
    if (FAILED(hr))
        R_FatalLockError(hr);
    if ((int)dx.skinnedCacheLockAddr & 15)
    {
        vb->Unlock();
        dx.skinnedCacheLockAddr = 0;
    }
}

void R_UnlockSkinnedCache()
{
    LPDIRECT3DVERTEXBUFFER9 vb;

    if (!dx.skinnedCacheLockAddr)
        return;
    dx.skinnedCacheLockAddr = 0;
    vb = (LPDIRECT3DVERTEXBUFFER9)frontEndDataOut->skinnedCacheVb->buffer;
#line 507
    assert( vb );
    R_DX_CALL(vb->Unlock());
}

static int R_AllocSkinnedCachedVerts(int vertCount)
{
    static int skinCacheWarnFrame;
    int offset;

#line 520
    assert( vertCount > 0 );
    if (!dx.skinnedCacheLockAddr)
        return -1;
    offset = InterlockedExchangeAdd((long *)&frontEndDataOut->skinnedCacheVb->used, (r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? 0x24 : 0x40) * vertCount);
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

// original name unknown
TOOLS_STATIC void R_CopySkelMat(DObjSkelMat *out, const DObjSkelMat *in)
{
    _mm_store_ps(out->axis[0], _mm_load_ps(in->axis[0]));
    _mm_store_ps(out->axis[1], _mm_load_ps(in->axis[1]));
    _mm_store_ps(out->axis[2], _mm_load_ps(in->axis[2]));
    _mm_store_ps(out->origin, _mm_load_ps(in->origin));
}
static __forceinline __m128 R_SkinPositionSse(const __m128 &in, const __m128 *matrixValues) // original name unknown
{
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(matrixValues[0], Vec4SplatX(in)),
        _mm_mul_ps(matrixValues[1], Vec4SplatY(in))),
        _mm_add_ps(_mm_mul_ps(matrixValues[2], Vec4SplatZ(in)), matrixValues[3]));
}

static __forceinline __m128 R_SkinVectorSse(const __m128 &in, const __m128 *matrixValues) // original name unknown
{
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(matrixValues[0], Vec4SplatX(in)),
        _mm_mul_ps(matrixValues[1], Vec4SplatY(in))),
        _mm_mul_ps(matrixValues[2], Vec4SplatZ(in)));
}

#ifdef GFX_TOOLS
static void R_SkinXSurfaceBlendedSse(const XSurface *xsurf, GfxVertex *vertices, const DObjSkelMat *boneMatrix) // original name unknown
{
    const XVertexInfo *v;
    GfxVertex *out;
    int vertCount;
#line 635
    assert( vertices );
    assert( !(reinterpret_cast< int >( vertices ) & 15) );
    assert( !(reinterpret_cast< int >( boneMatrix ) & 15) );
    v = XSurfaceGetVertexInfoArray(xsurf);

#line 642
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    _mm_empty();
    out = vertices;
    for (; vertCount > 0; --vertCount)
    {
        const DObjSkelMat *bone = (const DObjSkelMat *)((const byte *)boneMatrix + v->boneOffset);
        __m128 offsetIn = _mm_load_ps(v->offset);
        __m128 matrixValues[4];
        matrixValues[0] = _mm_load_ps(bone->axis[0]);
        matrixValues[1] = _mm_load_ps(bone->axis[1]);
        matrixValues[2] = _mm_load_ps(bone->axis[2]);
        matrixValues[3] = _mm_load_ps(bone->origin);
        __m128 normalIn = _mm_load_ps(v->normal);
        __m128 binormalIn = _mm_load_ps(v->binormal);
        __m128 tangentIn = _mm_load_ps(v->tangent);
        __m128 position = R_SkinPositionSse(offsetIn, matrixValues);
        __m128 normal = R_SkinVectorSse(normalIn, matrixValues);
        _mm_prefetch((const char *)v + 128, _MM_HINT_NTA);
        __m128 binormal = R_SkinVectorSse(binormalIn, matrixValues);
        __m128 tangent = R_SkinVectorSse(tangentIn, matrixValues);
        __m128 coords = _mm_unpackhi_ps(binormalIn, tangentIn);
        int weights = v->numWeights;
        if (weights)
        {
            position = _mm_mul_ps(position, _mm_set1_ps((float)v->boneWeight * (1.0f / 256.0f)));
            ++v;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)v;
                bone = (const DObjSkelMat *)((const byte *)boneMatrix + blend->boneOffset);
                matrixValues[0] = _mm_load_ps(bone->axis[0]);
                matrixValues[1] = _mm_load_ps(bone->axis[1]);
                matrixValues[2] = _mm_load_ps(bone->axis[2]);
                matrixValues[3] = _mm_load_ps(bone->origin);
                __m128 transformed = R_SkinPositionSse(_mm_load_ps(blend->offset), matrixValues);
                __m128 weight = _mm_set1_ps((float)blend->boneWeight * (1.0f / 65536.0f));
                position = _mm_add_ps(position, _mm_mul_ps(weight, transformed));
                --weights;
                v = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++v;
        _mm_stream_ps(out->xyzw, position);
        __m128 normalColor = _mm_shuffle_ps(normal, normalIn, 0xfa);
        normalColor = _mm_shuffle_ps(normal, normalColor, 0xd4);
        _mm_stream_ps(out->normal, normalColor);
        _mm_stream_ps(out->texCoord, _mm_shuffle_ps(coords, binormal, 0x4e));
        __m128 tail = _mm_shuffle_ps(binormal, tangent, 0x22);
        _mm_stream_ps(&out->binormal[2], _mm_shuffle_ps(tail, tangent, 0x9c));
        ++out;
    }
}
#else
static void R_SkinXSurfaceBlendedSse(const DObjSkelMat *bones, GfxVertex *out, const XSurface *surface) // original name unknown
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
#endif

#ifdef GFX_TOOLS
static void R_SkinXSurfaceBlended(const XSurface *xsurf, GfxVertex *vertices, const DObjSkelMat *boneMatrix) // original name unknown
{
    const XVertexInfo *v;
    GfxVertex *out;
    int vertCount;
#line 744
    assert( vertices );
    assert( !(reinterpret_cast< int >( vertices ) & 15) );
    assert( !(reinterpret_cast< int >( boneMatrix ) & 15) );

#line 754
    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    if (0)
        R_CopySkelMat(0, boneMatrix);
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;
    for (; vertCount > 0; --vertCount)
    {
        __declspec(align(16)) GfxVertex vertex;
        MatrixTransformVertexAndBasis(v->offset, v->normal, v->binormal, v->tangent,
            (const DObjSkelMat *)((const byte *)boneMatrix + v->boneOffset), &vertex);
        vertex.color = *(const GfxColor *)v->color;
        vertex.texCoord[0] = v->texCoordX;
        vertex.texCoord[1] = v->texCoordY;
        int weights = v->numWeights;
        if (weights)
        {
            float boneWeight = (float)v->boneWeight * (1.0f / 256.0f);
            vertex.xyzw[0] *= boneWeight;
            vertex.xyzw[1] *= boneWeight;
            vertex.xyzw[2] *= boneWeight;
            ++v;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)v;
                R_BlendSkinPosition(blend->offset, (float)blend->boneWeight * (1.0f / 65536.0f),
                    (const DObjSkelMat *)((const byte *)boneMatrix + blend->boneOffset), vertex.xyzw);
                --weights;
                v = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++v;
        *out = vertex;
        ++out;
    }
}
#else
static void R_SkinXSurfaceBlended(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out) // original name unknown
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
#endif

#ifdef GFX_TOOLS
static void R_SkinXSurfaceBlendedDx7Sse(GfxVertexDx7 *vertices, const XSurface *xsurf, const DObjSkelMat *boneMatrix) // original name unknown
{
    const XVertexInfo *v;
    GfxVertexDx7 *out;
    int vertCount;
#line 843
    assert( vertices );

#line 847
    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;
    for (; vertCount > 0; --vertCount)
    {
        const DObjSkelMat *bone = (const DObjSkelMat *)((const byte *)boneMatrix + v->boneOffset);
        __m128 matrixValues[4];
        matrixValues[0] = _mm_load_ps(bone->axis[0]);
        matrixValues[1] = _mm_load_ps(bone->axis[1]);
        matrixValues[2] = _mm_load_ps(bone->axis[2]);
        matrixValues[3] = _mm_load_ps(bone->origin);
        __m128 normalIn = _mm_load_ps(v->normal);
        __m128 offsetIn = _mm_load_ps(v->offset);
        __m128 position = R_SkinPositionSse(offsetIn, matrixValues);
        __m128 normal = R_SkinVectorSse(normalIn, matrixValues);
        const XVertexInfo *original = v;
        int weights = v->numWeights;
        if (weights)
        {
            position = _mm_mul_ps(position, _mm_set1_ps((float)v->boneWeight * (1.0f / 256.0f)));
            ++v;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)v;
                bone = (const DObjSkelMat *)((const byte *)boneMatrix + blend->boneOffset);
                __m128 matrixValues[4];
                matrixValues[0] = _mm_load_ps(bone->axis[0]);
                matrixValues[1] = _mm_load_ps(bone->axis[1]);
                matrixValues[2] = _mm_load_ps(bone->axis[2]);
                matrixValues[3] = _mm_load_ps(bone->origin);
                __m128 transformed = R_SkinPositionSse(_mm_load_ps(blend->offset), matrixValues);
                __m128 weight = _mm_set1_ps((float)blend->boneWeight * (1.0f / 65536.0f));
                position = _mm_add_ps(position, _mm_mul_ps(weight, transformed));
                --weights;
                v = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++v;
        __declspec(align(16)) GfxVertexDx7 vertex;
        _mm_store_ps(vertex.xyz, position);
        _mm_storeu_ps(vertex.normal, normal);
        vertex.color = *(const GfxColor *)original->color;
        vertex.texCoord[0] = original->texCoordX;
        vertex.texCoord[1] = original->texCoordY;
        *out = vertex;
        ++out;
    }
}
#else
static void R_SkinXSurfaceBlendedDx7Sse(const XSurface *surface, GfxVertexDx7 *out, const DObjSkelMat *bones) // original name unknown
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
#endif

#ifdef GFX_TOOLS
static void R_SkinXSurfaceBlendedDx7(GfxVertexDx7 *vertices, const XSurface *xsurf, const DObjSkelMat *boneMatrix) // original name unknown
{
    const XVertexInfo *v;
    GfxVertexDx7 *out;
    int vertCount;
#line 928
    assert( vertices );

#line 932
    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;
    for (; vertCount > 0; --vertCount)
    {
        GfxVertexDx7 vertex;
        R_TransformRigidVertexDx7(v->offset, v->normal, (const DObjSkelMat *)((const byte *)boneMatrix + v->boneOffset), &vertex);
        vertex.color = *(const GfxColor *)v->color;
        vertex.texCoord[0] = v->texCoordX;
        vertex.texCoord[1] = v->texCoordY;
        int weights = v->numWeights;
        if (weights)
        {
            float boneWeight = (float)v->boneWeight * (1.0f / 256.0f);
            vertex.xyz[0] *= boneWeight;
            vertex.xyz[1] *= boneWeight;
            vertex.xyz[2] *= boneWeight;
            ++v;
            do
            {
                const XBlendInfo *blend = (const XBlendInfo *)v;
                {
                    const DObjSkelMat *mat = (const DObjSkelMat *)((const byte *)boneMatrix + blend->boneOffset);
                    float w = (float)blend->boneWeight * (1.0f / 65536.0f);
                    vertex.xyz[0] += ((((blend->offset[0] * mat->axis[0][0]))) + (blend->offset[1] * mat->axis[1][0] + blend->offset[2] * mat->axis[2][0]) + mat->origin[0]) * w;
                    vertex.xyz[1] += (blend->offset[0] * mat->axis[0][1] + blend->offset[1] * mat->axis[1][1] + blend->offset[2] * mat->axis[2][1] + mat->origin[1]) * w;
                    vertex.xyz[2] += (blend->offset[0] * mat->axis[0][2] + blend->offset[1] * mat->axis[1][2] + blend->offset[2] * mat->axis[2][2] + mat->origin[2]) * w;
                }
                --weights;
                v = (const XVertexInfo *)(blend + 1);
            } while (weights);
        }
        else
            ++v;
        *out = vertex;
        ++out;
    }
}
#else
static void R_SkinXSurfaceBlendedDx7(const XSurface *surface, const DObjSkelMat *bones, GfxVertexDx7 *out) // original name unknown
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
#endif

#ifdef GFX_TOOLS
static void R_SkinXSurfaceRigid(const XSurface *xsurf, GfxVertex *vertices, const DObjSkelMat *boneMatrix, int boneOffset)
{
    const XVertexInfo *v;
    const DObjSkelMat *bone;
    GfxVertex *out;
    int vertCount;
#line 1110
    assert( vertices );
    assert( !(reinterpret_cast< int >( vertices ) & 15) );
    assert( !(reinterpret_cast< int >( boneMatrix ) & 15) );

#line 1120
    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;

#line 1131
    assert( boneOffset != XSURFACE_BONE_OFFSET_WEIGHT );
    bone = (const DObjSkelMat *)((const byte *)boneMatrix + boneOffset);
    for (; vertCount > 0; --vertCount)
    {
        __declspec(align(16)) GfxVertex vertex;
        vertex.color = *(const GfxColor *)v->color;
        vertex.texCoord[0] = v->texCoordX;
        vertex.texCoord[1] = v->texCoordY;
        MatrixTransformVertexAndBasis(v->offset, v->normal, v->binormal, v->tangent, bone, &vertex);
        ++v;
        *out = vertex;
        ++out;
    }
}
#else
void R_SkinXSurfaceRigid(const XSurface *surface, const DObjSkelMat *bones, GfxVertex *out, int boneOffset)
{
    GfxVertex *dst = out;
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
#endif

#ifdef GFX_TOOLS
static void R_SkinXSurfaceRigidDx7(GfxVertexDx7 *vertices, const XSurface *xsurf, const DObjSkelMat *boneMatrix, int boneIndex) // original name unknown
{
    const XVertexInfo *v;
    const DObjSkelMat *bone;
    GfxVertexDx7 *out;
    int vertCount;
#line 1173
    assert( vertices );

#line 1177
    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;

#line 1184
    assert( boneIndex != XSURFACE_BONE_OFFSET_WEIGHT );
    bone = (const DObjSkelMat *)((const byte *)boneMatrix + boneIndex);
    for (; vertCount > 0; --vertCount)
    {
        GfxVertexDx7 vertex;
        vertex.color = *(const GfxColor *)v->color;
        vertex.texCoord[0] = v->texCoordX;
        vertex.texCoord[1] = v->texCoordY;
        R_TransformRigidVertexDx7(v->offset, v->normal, bone, &vertex);
        ++v;
        *out = vertex;
        ++out;
    }
}
#else
void R_SkinXSurfaceRigidDx7(const XSurface *surface, const DObjSkelMat *bones, // original name unknown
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
#endif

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

static void R_SkinRigidSurface(const XSurface *xsurf, const DObjSkelMat *boneMatrix, const float *origin, const vec3_t *axis, float scale, vec3_t *boneAxis) // original name unknown
{
    int boneOffset;
    boneOffset = XSurfaceGetBoneOffset(xsurf);
#line 1235
    assert( boneOffset != XSURFACE_BONE_OFFSET_WEIGHT );
    R_GetRigidTransform((const DObjSkelMat *)((const byte *)boneMatrix + boneOffset), origin, axis, scale, boneAxis);
}

#ifdef GFX_TOOLS
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *skinnedSurf, const DObjSkelMat *boneMatrix)
{
    void *vertices;
    const XSurface *xsurf;
    int boneOffset;

    xsurf = skinnedSurf->surf.xsurf;
    if (skinnedSurf->skinnedCachedOffset >= 0)
    {
#line 1271
        assert( dx.skinnedCacheLockAddr );
        vertices = dx.skinnedCacheLockAddr + skinnedSurf->skinnedCachedOffset;
    }
    else
        vertices = skinnedSurf->skinnedVert.variant;
    boneOffset = XSurfaceGetBoneOffset(xsurf);
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
    {
        if (boneOffset == XSURFACE_BONE_OFFSET_WEIGHT)
        {
            if (sys_SSE->current.enabled && r_sse_skinning->current.enabled)
                R_SkinXSurfaceBlendedDx7Sse((GfxVertexDx7 *)vertices, xsurf, boneMatrix);
            else
                R_SkinXSurfaceBlendedDx7((GfxVertexDx7 *)vertices, xsurf, boneMatrix);
        }
        else
            R_SkinXSurfaceRigidDx7((GfxVertexDx7 *)vertices, xsurf, boneMatrix, boneOffset);
    }
    else
    {
        if (boneOffset == XSURFACE_BONE_OFFSET_WEIGHT)
        {
            if (sys_SSE->current.enabled && r_sse_skinning->current.enabled)
                R_SkinXSurfaceBlendedSse(xsurf, (GfxVertex *)vertices, boneMatrix);
            else
                R_SkinXSurfaceBlended(xsurf, (GfxVertex *)vertices, boneMatrix);
        }
        else
            R_SkinXSurfaceRigid(xsurf, (GfxVertex *)vertices, boneMatrix, boneOffset);
    }
}
#else
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *skinnedSurf, const DObjSkelMat *bones)
{
    void *out;
    const XSurface *surface = skinnedSurf->surf.xsurf;
    if (skinnedSurf->skinnedCachedOffset >= 0)
        out = dx.skinnedCacheLockAddr + skinnedSurf->skinnedCachedOffset;
    else
        out = skinnedSurf->skinnedVert.variant;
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
#endif

// original name unknown
static const trXSkin_t *R_GetDObjModelSkins(const DObj *obj, int modelIndex)
{
    const XModel *model;

    model = DObjGetModel(obj, modelIndex);
#line 1317
    assert( model );
    return XModelGetSkins(model);
}

#ifdef GFX_TOOLS
int R_PreSkinXSurface(GfxSceneEntity *sceneEnt, const DObj *obj, const DSurface_s *surface, int surfaceIndex, const char *lods, byte *surfPos)
{
    static int dynamicSkinWarnFrame;
    GfxModelSkinnedSurface *out;
    const trXSkin_t *skins;
    const Material *material;
    XSurface *xsurf;
    int modelIndex;
    int lod;
    int vertSize;
    int needed;

#line 1337
    assert( sceneEnt );
    assert( obj );
    assert( surface );
    modelIndex = surface->modelIndex;
    skins = R_GetDObjModelSkins(obj, modelIndex);
    if (!skins)
        return 0;
    lod = lods[modelIndex];

#line 1347
    assert( lod >= 0 );
    material = Material_FromHandle(((MaterialHandle **)skins)[lod][surface->subMatIndex]);
    xsurf = DObjGetSurface(obj, modelIndex, surface->subMatIndex, lod);
    sceneEnt->materials[surfaceIndex] = material;
    if (!xsurf->surfRigid.vb)
    {
        if (r_skinCache->current.enabled && xsurf->indexBuffer)
        {
            out = (GfxModelSkinnedSurface *)surfPos;
            out->skinnedVert.variant = 0;
            out->skinnedCachedOffset = R_AllocSkinnedCachedVerts(XSurfaceGetNumVerts(xsurf));
            if (out->skinnedCachedOffset >= 0)
            {
                volatile uintptr_t addr = (uintptr_t)dx.skinnedCacheLockAddr + frontEndDataOut->skinnedCacheVb->used;
                if (addr)
                    goto done;
            }
        }
        else out = (GfxModelSkinnedSurface *)*(byte *const volatile *)&surfPos;
        out->skinnedCachedOffset = -1;
        vertSize = r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? 0x24 : 0x40;
        needed = vertSize * XSurfaceGetNumVerts(xsurf);

#line 1385
        assert( frontEndDataOut->tempSkinBuf );
        if (frontEndDataOut->tempSkinPos + needed > TEMP_SKIN_BUF_SIZE)
        {
            if (dynamicSkinWarnFrame != frontEndDataOut->frameCount)
            {
                dynamicSkinWarnFrame = frontEndDataOut->frameCount;
                ri.Printf(2, "TEMP_SKIN_BUF_SIZE exceeded - not skinning surface\n");
            }
            return 0;
        }
        out->skinnedVert.variant = frontEndDataOut->tempSkinBuf + frontEndDataOut->tempSkinPos;
        frontEndDataOut->tempSkinPos += needed;
        ri.Z_VirtualCommitInternal(out->skinnedVert.variant, needed);
done:
        out->surf.xsurf = xsurf;
        out->surf.surfType = SF_XMODEL_SKINNED;
        return sizeof(GfxModelSkinnedSurface);
    }
    ((GfxModelRigidSurface *)surfPos)->surf.xsurf = xsurf;
    ((GfxModelRigidSurface *)surfPos)->surf.surfType = SF_XMODEL_RIGID;
    return sizeof(GfxModelRigidSurface);
}
#else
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
#endif
#ifndef GFX_TOOLS

__forceinline byte Material_UsesDx7GridLighting(const Material *material) // original name unknown
{
    const MaterialTechnique *technique = material->techniqueSet->techniques[12];
    if (!technique || !technique->passCount)
        return 0;
    return technique->passArray.dx7[0].gridLighting;
}
#endif

#ifdef GFX_TOOLS
static int R_PreSkinStaticSurface(GfxSceneEntity *sceneEnt, const XModel *model, XSurface *xsurf, int surfaceIndex, int lod, qboolean *needSkinningSurf, byte *surfPos)
{
    static int dynamicSkinWarnFrame;
    GfxModelSkinnedSurface *out = (GfxModelSkinnedSurface *)surfPos;
    const trXSkin_t *skins;
    int vertSize;
    int needed;

#line 1452
    assert( sceneEnt );
    assert( model );
    assert( xsurf );
    skins = XModelGetSkins(model);
    if (!skins)
        return 0;

    assert( lod >= 0 );
    sceneEnt->materials[surfaceIndex] = Material_FromHandle(((MaterialHandle **)skins)[lod][surfaceIndex]);
    if (!xsurf->surfRigid.vb)
    {
        if (r_skinCache->current.enabled && xsurf->indexBuffer)
        {
            out->skinnedVert.variant = 0;
            out->skinnedCachedOffset = R_AllocSkinnedCachedVerts(XSurfaceGetNumVerts(xsurf));
            if (out->skinnedCachedOffset >= 0)
            {
                volatile uintptr_t addr = (uintptr_t)dx.skinnedCacheLockAddr + frontEndDataOut->skinnedCacheVb->used;
                if (addr)
                    goto done;
            }
        }
        out->skinnedCachedOffset = -1;
        vertSize = r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? 0x24 : 0x40;
        needed = vertSize * XSurfaceGetNumVerts(xsurf);

#line 1534
        assert( frontEndDataOut->tempSkinBuf );
        if (frontEndDataOut->tempSkinPos + needed > TEMP_SKIN_BUF_SIZE)
        {
            if (dynamicSkinWarnFrame != frontEndDataOut->frameCount)
            {
                dynamicSkinWarnFrame = frontEndDataOut->frameCount;
                ri.Printf(2, "TEMP_SKIN_BUF_SIZE exceeded - not skinning surface\n");
            }
            return 0;
        }
        out->skinnedVert.variant = frontEndDataOut->tempSkinBuf + frontEndDataOut->tempSkinPos;
        frontEndDataOut->tempSkinPos += needed;
        ri.Z_VirtualCommitInternal(out->skinnedVert.variant, needed);
done:
        out->surf.surfType = SF_XMODEL_SKINNED;
        out->surf.xsurf = xsurf;
        *needSkinningSurf = 1;
        return sizeof(GfxModelSkinnedSurface);
    }
    ((GfxModelRigidSurface *)surfPos)->surf.surfType = SF_XMODEL_RIGID;
    ((GfxModelRigidSurface *)surfPos)->surf.xsurf = xsurf;
    *needSkinningSurf = 1;
    return sizeof(GfxModelRigidSurface);
}
#else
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
#endif

// original name unknown
static surfaceType_t *R_SkinXModelSurface(const DObjSkelMat *boneMatrix, const GfxEntity *ent, surfaceType_t *surfPos)
{
#ifndef GFX_TOOLS
    if (*surfPos != SF_STATICMODEL_CACHED)
#endif
    {
        if (*surfPos == SF_XMODEL_RIGID)
        {
            GfxModelRigidSurface *rigid = (GfxModelRigidSurface *)surfPos;
            R_SkinRigidSurface(rigid->surf.xsurf, boneMatrix, ent->origin, ent->axis, ent->scale, rigid->boneAxis);
            return (surfaceType_t *)(rigid + 1);
        }
#line 1601
        assertInt( *surfPos == SF_XMODEL_SKINNED, *surfPos );
        R_SkinXSurfaceSkinned((GfxModelSkinnedSurface *)surfPos, boneMatrix);
    }
    return (surfaceType_t *)((GfxModelSkinnedSurface *)surfPos + 1);
}

// original name unknown
static surfaceType_t *R_SkinXModelCmdSurface(const DObjSkelMat *boneMatrix, int matOffset, const GfxEntity *ent, surfaceType_t *surfPos)
{
    const DObjSkelMat *mat = &boneMatrix[matOffset];
    if (*surfPos == SF_XMODEL_SKINNED)
    {
        R_SkinXSurfaceSkinned((GfxModelSkinnedSurface *)surfPos, mat);
        return (surfaceType_t *)((GfxModelSkinnedSurface *)surfPos + 1);
    }
#line 1639
    assertInt( *surfPos == SF_XMODEL_RIGID, *surfPos );
#ifndef GFX_TOOLS
    if (*surfPos == SF_STATICMODEL_CACHED)
        return (surfaceType_t *)((GfxStaticModelCachedSurface *)surfPos + 1);
#endif
    GfxModelRigidSurface *rigid = (GfxModelRigidSurface *)surfPos;
    R_SkinRigidSurface(rigid->surf.xsurf, mat, ent->origin, ent->axis, ent->scale, rigid->boneAxis);
    return (surfaceType_t *)(rigid + 1);
}

void R_SkinRigidXModelCmd(SkinRigidXModelCmd *skinRigidCmd)
{
    byte boneStorage[sizeof(DObjSkelMat) + 16];
    DObjSkelMat *boneMatrix = (DObjSkelMat *)(((int)boneStorage + 15) & ~15);
    surfaceType_t *surfPos;
    int surfaceIndex;

#line 1661
    assert( skinRigidCmd );
    ConvertQuatToSkelMat(&skinRigidCmd->mat, boneMatrix);
    surfPos = (surfaceType_t *)skinRigidCmd->surfs;
    for (surfaceIndex = 0; surfaceIndex < skinRigidCmd->surfCount; ++surfaceIndex)
        surfPos = R_SkinXModelSurface(boneMatrix, skinRigidCmd->e, surfPos);
}

void R_ConvertSurfaceBones(const SkinXModelCmd *skinCmd, DObjSkelMat *matArray) // original name unknown
{
    const DObjAnimMat *mat;
    int boneCount;
    int boneIndex;

#line 1684
    assert( skinCmd );
    assert( matArray );
    boneCount = skinCmd->boneCount;

    assert( boneCount <= DOBJ_MAX_PARTS );
    assert( boneCount > 1 );
    mat = skinCmd->mat;
    for (boneIndex = 0; boneIndex < boneCount; ++boneIndex, ++mat)
    {
        if (skinCmd->surfacePartBits[boneIndex >> 5] & (1 << (boneIndex & 31)))
            ConvertQuatToSkelMat(mat, &matArray[boneIndex]);
    }
}

void R_SkinXModelCmd(SkinXModelCmd *skinCmd, int context)
{
    DObjSkelMat *matArray;
    surfaceType_t *surfPos;
    int surfaceIndex;

#line 1716
    assert( skinCmd );
    matArray = g_skinBuffers[context].matArrayBuf;
    R_ConvertSurfaceBones(skinCmd, matArray);
    surfPos = (surfaceType_t *)skinCmd->surfs;
    for (surfaceIndex = 0; surfaceIndex < skinCmd->surfCount; ++surfaceIndex)
        surfPos = R_SkinXModelCmdSurface(matArray, skinCmd->matOffset[surfaceIndex], skinCmd->e, surfPos);
}

const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent)
{
    refEntityType_t reType;
    const XModel *model;
    DObj *obj;

    reType = ent->reType;
    if (reType == RT_DOBJ)
        return sceneEnt->u.obj;
#line 1741
    assert( (reType == RT_XMODEL) || (reType == RT_STATICMODEL) );
    assert( Sys_IsMainThread() );
    model = sceneEnt->u.model;
    obj = rg.modelDObj;
    DObjSetModel(obj, model);
    return obj;
}

static void R_FlagXModelAsSkinned(GfxSceneEntity *sceneEnt)
{
#line 1752
    assert( sceneEnt->cullState == CULL_STATE_SKINNED_PENDING );
    sceneEnt->cullState = 4;
}

#ifdef GFX_TOOLS
void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex)
{
    static int skinWarnFrame;
    const XModel *model;
    XSurface **surfaces;
    int *partBits;
    const DObjAnimMat *boneMatrix;
    const DObjAnimMat *mat;
    int boneCount;
    int boneIndex;
    int surfaceCount;
    int surfaceIndex;
    int firstMaterial;
    int firstSurf;
    int size;
    int surfSize;
    qboolean needSkinningSurf;
    byte *surfPos;
    byte surfBuffer[3584];

#line 1790
    assert( !sceneEnt->cent );

    assertInt( sceneEnt->cullState >= CULL_STATE_BOUNDED && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
    if (sceneEnt->cullState >= 4)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, CULL_STATE_SKINNED_PENDING, CULL_STATE_BOUNDED) != CULL_STATE_BOUNDED)
    {
        do {

#line 1800
            assertInt( sceneEnt->cullState >= CULL_STATE_SKINNED_PENDING && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
        } while (sceneEnt->cullState < 4);
        return;
    }

    assert( (ent->reType == RT_XMODEL) || (ent->reType == RT_STATICMODEL) );
    model = sceneEnt->u.model;
    if (XModelBad(model))
    {
        if (developer->current.integer)
        {

#line 1813
            assert( Sys_IsMainThread() );
            DObjSetModel(rg.modelDObj, model);
            R_XModelDebugBoxes(sceneEnt, ent, rg.modelDObj);
            R_XModelDebugAxes(sceneEnt, ent, rg.modelDObj);
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    boneCount = XModelNumBones(model);
    surfaceCount = XModelGetSurfaces(model, &surfaces, 0, &partBits);

#line 1840
    assert( surfaceCount );
    firstMaterial = InterlockedExchangeAdd((long *)&scene.sceneEntMaterialCount, surfaceCount);
    if ((unsigned int)(firstMaterial + surfaceCount) > ARRAY_COUNT( scene.sceneMaterials ))
    {
        scene.sceneEntMaterialCount = ARRAY_COUNT( scene.sceneMaterials );
        if (skinWarnFrame != frontEndDataOut->frameCount)
        {
            skinWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "MAX_SCENE_MATERIALS exceeded - not drawing surface\n");
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    sceneEnt->materials = &scene.sceneMaterials[firstMaterial];
    needSkinningSurf = 0;
    surfPos = surfBuffer;
    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
    {
        surfSize = R_PreSkinStaticSurface(sceneEnt, model, surfaces[surfaceIndex], surfaceIndex, 0, &needSkinningSurf, surfPos);
        if (!surfSize)
        {
            R_FlagXModelAsSkinned(sceneEnt);
            return;
        }
        surfPos += surfSize;
    }
    size = surfPos - surfBuffer;
    firstSurf = InterlockedExchangeAdd((long *)&frontEndDataOut->surfPos, size);
    if ((unsigned int)(firstSurf + size) > 0x20000)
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
    sceneEnt->surfs = (surfaceType_t *)(frontEndDataOut->surfsBuffer + firstSurf);
    memcpy(sceneEnt->surfs, surfBuffer, size);
    sceneEnt->surfCount = surfaceCount;
    if (r_xdebug->current.integer)
    {

#line 1904
        assert( Sys_IsMainThread() );
        DObjSetModel(rg.modelDObj, model);
        R_XModelDebug(sceneEnt, ent, rg.modelDObj);
    }
    if (needSkinningSurf)
    {
        boneMatrix = XModelGetBasePose(model);

#line 1916
        assert( boneMatrix );
        if (boneCount == 1)
        {
            SkinRigidXModelCmd skinRigidCmd;
            skinRigidCmd.surfs = sceneEnt->surfs;
            skinRigidCmd.surfCount = surfaceCount;
            skinRigidCmd.e = ent;
            skinRigidCmd.mat = *boneMatrix;
            R_AddFrontendCmd(2, &skinRigidCmd);
        }
        else
        {
            SkinXModelCmd skinCmd;
            memcpy(skinCmd.surfacePartBits, partBits, sizeof(skinCmd.surfacePartBits));
            for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
                skinCmd.matOffset[surfaceIndex] = 0;
            skinCmd.surfs = sceneEnt->surfs;
            skinCmd.surfCount = (byte)surfaceCount;
            skinCmd.e = ent;
            skinCmd.mat = boneMatrix;
            skinCmd.boneCount = (byte)boneCount;
            for (boneIndex = 0; boneIndex < boneCount; ++boneIndex)
            {
                if (skinCmd.surfacePartBits[boneIndex >> 5] & (1 << (boneIndex & 31)))
                {
                    mat = &boneMatrix[boneIndex];

#line 1944
                    assert( !IS_NAN((mat->quat)[0]) && !IS_NAN((mat->quat)[1]) && !IS_NAN((mat->quat)[2]) && !IS_NAN((mat->quat)[3]) );
                }
            }
            R_AddFrontendCmd(surfaceCount > 10 ? 6 : 5, &skinCmd);
        }
    }
    R_FlagXModelAsSkinned(sceneEnt);
}
#else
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
#endif

void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent)
{
    static int skinWarnFrame;
    const DObj *obj;
    int boneCount;
    DSurface_s surfaces[64];
    SkinXModelCmd skinCmd;
    char lods[8];
    int surfaceCount;
    const DObjAnimMat *boneMatrix;
    int firstMaterial;
    byte surfBuffer[3584];
    byte *surfPos;
    int surfaceIndex;
    int surfSize;
    int size;
    int firstSurf;
    const DObjAnimMat *mat;
    int boneIndex;

#line 1978
    assert( ent->reType == RT_DOBJ );

#ifndef GFX_TOOLS
    long volatile *state = (long volatile *)&sceneEnt->cullState;
    if (*state >= 4)
        return;
    if (InterlockedCompareExchange(state, CULL_STATE_SKINNED_PENDING, CULL_STATE_BOUNDED) != CULL_STATE_BOUNDED)
    {
        while (*state < 4) {}
        return;
    }
#else
#line 1980
    assertInt( sceneEnt->cullState >= CULL_STATE_BOUNDED && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
    if (sceneEnt->cullState >= 4)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, CULL_STATE_SKINNED_PENDING, CULL_STATE_BOUNDED) != CULL_STATE_BOUNDED)
    {
        do {

#line 1988
            assertInt( sceneEnt->cullState >= CULL_STATE_SKINNED_PENDING && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
        } while (sceneEnt->cullState < 4);
        return;
    }
#endif
    obj = sceneEnt->u.obj;

#line 1994
    assert( obj );
    if (DObjBad(obj))
    {
        if (developer->current.integer)
        {
            R_XModelDebugBoxes(sceneEnt, ent, obj);
            R_XModelDebugAxes(sceneEnt, ent, obj);
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    boneCount = DObjNumBones(obj);
#ifdef GFX_TOOLS
    surfaceCount = R_GetSurfaceData(obj, surfaces, skinCmd.surfacePartBits, lods);
#else
    surfaceCount = R_GetSurfaceData(ent, obj, surfaces, skinCmd.surfacePartBits, lods);
#endif
    if (!surfaceCount)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }

#line 2019
    assert( DObjSkelAreBonesUpToDate( obj, skinCmd.surfacePartBits ) );
    boneMatrix = DObjGetRotTransArray(obj);
    if (!boneMatrix)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    firstMaterial = InterlockedExchangeAdd((long *)&scene.sceneEntMaterialCount, surfaceCount);
    if ((unsigned int)(firstMaterial + surfaceCount) > ARRAY_COUNT( scene.sceneMaterials ))
    {
        scene.sceneEntMaterialCount = ARRAY_COUNT( scene.sceneMaterials );
        if (skinWarnFrame != frontEndDataOut->frameCount)
        {
            skinWarnFrame = frontEndDataOut->frameCount;
            ri.Printf(2, "MAX_SCENE_MATERIALS exceeded - not drawing surface\n");
        }
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }
    sceneEnt->materials = &scene.sceneMaterials[firstMaterial];
    surfPos = surfBuffer;
    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
    {
        surfSize = R_PreSkinXSurface(sceneEnt, obj, &surfaces[surfaceIndex], surfaceIndex, lods, surfPos);
        if (!surfSize)
        {
            R_FlagXModelAsSkinned(sceneEnt);
            return;
        }
        surfPos += surfSize;
    }
    size = surfPos - surfBuffer;
    firstSurf = InterlockedExchangeAdd((long *)&frontEndDataOut->surfPos, size);
    if ((unsigned int)(firstSurf + size) > 0x20000)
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
    sceneEnt->surfs = (surfaceType_t *)(frontEndDataOut->surfsBuffer + firstSurf);
    memcpy(sceneEnt->surfs, surfBuffer, size);
    sceneEnt->surfCount = surfaceCount;
    if (r_xdebug->current.integer)
        R_XModelDebug(sceneEnt, ent, obj);
    if (boneCount == 1)
    {
        SkinRigidXModelCmd skinRigidCmd;
        skinRigidCmd.surfs = sceneEnt->surfs;
        skinRigidCmd.surfCount = surfaceCount;
        skinRigidCmd.e = ent;
        skinRigidCmd.mat = *boneMatrix;
        R_AddFrontendCmd(2, &skinRigidCmd);
    }
    else
    {
        for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
            skinCmd.matOffset[surfaceIndex] = (byte)DObjGetMatOffset(obj, surfaces[surfaceIndex].modelIndex);
        skinCmd.surfs = sceneEnt->surfs;
#ifdef GFX_TOOLS
        skinCmd.surfCount = (byte)surfaceCount;
#endif
        skinCmd.e = ent;
        skinCmd.mat = boneMatrix;
#ifndef GFX_TOOLS
        skinCmd.surfCount = (byte)surfaceCount;
#endif
        skinCmd.boneCount = (byte)boneCount;
#ifdef GFX_TOOLS
        for (boneIndex = 0; boneIndex < boneCount; ++boneIndex)
        {
            if (skinCmd.surfacePartBits[boneIndex >> 5] & (1 << (boneIndex & 31)))
            {
                mat = &boneMatrix[boneIndex];

#line 2114
                assert( !IS_NAN((mat->quat)[0]) && !IS_NAN((mat->quat)[1]) && !IS_NAN((mat->quat)[2]) && !IS_NAN((mat->quat)[3]) );
            }
        }
#endif
#ifdef GFX_TOOLS
        R_AddFrontendCmd(surfaceCount > 10 ? 6 : 5, &skinCmd);
#else
        R_AddFrontendCmd(surfaceCount > 10 ? 7 : 6, &skinCmd);
#endif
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


void R_SkinStaticModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex)
{
#line 2139
    assert( ent->reType == RT_STATICMODEL );
    R_SkinXModel(sceneEnt, ent, smodelIndex);
}

static void R_SetEntityOriginBounds(GfxSceneEntity *sceneEnt, const float *origin) // original name unknown
{
    VectorCopy(origin, sceneEnt->curMins);
    VectorCopy(origin, sceneEnt->curMaxs);
}

// original name unknown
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

// original name unknown
static void R_SetSceneEntBounded(GfxSceneEntity *sceneEnt)
{
#line 2225
    assert( sceneEnt->cullState == CULL_STATE_BOUNDED_PENDING );
    sceneEnt->cullState = CULL_STATE_BOUNDED;
}

void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent)
{
    const DObj *obj;
    DSurface_s surfaces[64];
    int partBits[4];
    char lods[8];
    XBoneInfo *boneInfo[128];
    const DObjAnimMat *boneMatrix;
    vec3_t bounds[2];
    vec3_t axis[3];
    int boneCount;
    int boneIndex;

#line 2251
    assertInt( sceneEnt->cullState >= 0 && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
    if (sceneEnt->cullState >= CULL_STATE_BOUNDED)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, CULL_STATE_BOUNDED_PENDING, CULL_STATE_OUT) != CULL_STATE_OUT)
    {
        do {

#line 2259
            assert( sceneEnt->cullState >= CULL_STATE_BOUNDED_PENDING && sceneEnt->cullState <= CULL_STATE_IN );
        } while (sceneEnt->cullState < CULL_STATE_BOUNDED);
        return;
    }
    obj = R_GetGfxEntityDObj(sceneEnt, ent);

    assert( obj );
    if (DObjBad(obj))
    {
#ifndef GFX_TOOLS
        if (developer->current.integer)
        {
#endif
        R_XModelDebugBoxes(sceneEnt, ent, obj);
        R_XModelDebugAxes(sceneEnt, ent, obj);
#ifndef GFX_TOOLS
        }
#endif
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
#ifdef GFX_TOOLS
    if (!R_GetSurfaceData(obj, surfaces, partBits, lods))
#else
    if (!R_GetSurfaceData(ent, obj, surfaces, partBits, lods))
#endif
    {
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
    R_DObjCalcPose(sceneEnt, obj, partBits);
    boneMatrix = DObjGetRotTransArray(obj);
    if (!boneMatrix)
    {
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
    ClearBounds(bounds[0], bounds[1]);
    DObjGetBoneInfo(obj, boneInfo);
    boneCount = DObjNumBones(obj);
    for (boneIndex = 0; boneIndex < boneCount; ++boneIndex)
    {
        if (partBits[boneIndex >> 5] & (1 << (boneIndex & 31)))
        {
            ConvertQuatToMat(&boneMatrix[boneIndex], axis);
            R_ExpandBoneBounds(boneInfo[boneIndex]->bounds, boneMatrix[boneIndex].trans, axis, bounds);
        }
    }
    GetRotatedBounds(bounds, ent->origin, ent->axis, (vec3_t *)&sceneEnt->curMins);
    R_SetSceneEntBounded(sceneEnt);
}

void R_DObjGetSurfMaterials(DObj *obj, int lod, MaterialHandle *matHandleArray)
{
    char lods[DOBJ_MAX_SUBMODELS];
    int partBits[4];
    DSurface_s surfaces[64];
    const trXSkin_t *skins;
    int modelCount;
    int modelIndex;
    int surfaceCount;
    int surfaceIndex;

#line 2335
    assert( obj && matHandleArray );
    assert( lod >= 0 );
    modelCount = DObjGetNumModels(obj);

    sanity( modelCount <= ARRAY_COUNT( lods ) );
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex)
        lods[modelIndex] = (char)lod;
    surfaceCount = DObjGetSurfaces(obj, surfaces, partBits, lods);
    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
    {
        modelIndex = surfaces[surfaceIndex].modelIndex;

#line 2349
        assert( lods[modelIndex] >= 0 );
        skins = R_GetDObjModelSkins(obj, modelIndex);
        if (!skins)
            matHandleArray[surfaceIndex] = 0;
        else
            matHandleArray[surfaceIndex] = ((MaterialHandle **)skins)[lods[modelIndex]][surfaces[surfaceIndex].subMatIndex];
    }
}

void R_DObjReplaceMaterial(DObj *obj, int lod, int surfaceIndex, MaterialHandle material)
{
    char lods[DOBJ_MAX_SUBMODELS];
    int partBits[4];
    DSurface_s surfaces[64];
    const trXSkin_t *skins;
    int modelCount;
    int modelIndex;

#line 2373
    assert( obj );
    assert( lod >= 0 );
    modelCount = DObjGetNumModels(obj);

    sanity( modelCount <= ARRAY_COUNT( lods ) );
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex)
        lods[modelIndex] = (char)lod;
    DObjGetSurfaces(obj, surfaces, partBits, lods);
    modelIndex = surfaces[surfaceIndex].modelIndex;
    skins = R_GetDObjModelSkins(obj, modelIndex);
    if (!skins)
        return;

#line 2389
    assert( lods[modelIndex] >= 0 );
    ((MaterialHandle **)skins)[lods[modelIndex]][surfaces[surfaceIndex].subMatIndex] = material;
}

void R_ShutdownModels()
{
    DB_EnumXAssets(1, R_ReleaseModel, 0, 1);
}

static void R_ReleaseModel(XAssetHeader header, void *data)
{
    if (XModelBad(header.model))
        return;
    XModelUnoptimize(header.model);
}

void R_ReleaseAllModels()
{
    DB_EnumXAssets(1, R_ReleaseModel, 0, 1);
}

void *Model_Alloc(int size)
{
    return Hunk_AllocInternal(size);
}

static void R_OptimizeModel(XAssetHeader header, void *data)
{
    if (XModelBad(header.model))
        return;
    XModelOptimize(header.model);
}

void R_OptimizeAllModels()
{
    if (!r_optimizeXModels->current.integer)
        return;
    DB_EnumXAssets(1, R_OptimizeModel, 0, 1);
}

// original name unknown
static __m128 Vec4SplatX(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0);
}

static __m128 Vec4SplatY(const __m128 &v) // original name unknown
{
    return _mm_shuffle_ps(v, v, 0x55);
}

static __m128 Vec4SplatZ(const __m128 &v) // original name unknown
{
    return _mm_shuffle_ps(v, v, 0xaa);
}

int marker_r_model;

