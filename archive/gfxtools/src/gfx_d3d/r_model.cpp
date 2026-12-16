#include <xmmintrin.h>
#include "r_local.h"
#define __m128 CoD2DecompileVector4
#include "gfx.h"
#undef __m128
#include "r_host.h"
#include "r_names.h"
#include "universal/assertive.h"
#include "renderer/r_xanim.h"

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
const Material *Material_FromHandle(MaterialHandle handle);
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

#define TEMP_SKIN_BUF_SIZE 0x5000000


static const int boxVerts[24][3] = {
    {0,0,0},{1,0,0}, {0,0,0},{0,1,0},
    {1,1,0},{1,0,0}, {1,1,0},{0,1,0},
    {0,0,1},{1,0,1}, {0,0,1},{0,1,1},
    {1,1,1},{1,0,1}, {1,1,1},{0,1,1},
    {0,0,0},{0,0,1}, {1,0,0},{1,0,1},
    {0,1,0},{0,1,1}, {1,1,0},{1,1,1},
};


// Name unconfirmed; Retail out-of-line copy 1001d800/4, no callers: returns the third word.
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

// Retail 100030d9/10003128 call this body out of line.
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
// Retail 1001d960; descriptive name.
float R_GetModelLodDistance(const float *origin, float scale)
{
    float distance;
    assert( rg.lodParmsValid );
    distance = Vec3Distance(origin, rg.lodParms.origin);
    distance = rg.lodParms.scale * distance + rg.lodParms.bias;
    if (scale != 0.0f)
        distance /= scale;
    return distance;
}





static int R_GetSurfaceData(const DObj *obj, DSurface_s *surfaces, int *partBits, char *lods)
{
    int modelCount;
    int modelIndex;

    assert( obj );
    modelCount = DObjGetNumModels(obj);

    sanity( modelCount <= DOBJ_MAX_SUBMODELS );
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex)
        lods[modelIndex] = 0;
    return DObjGetSurfaceList(obj, surfaces, partBits, lods);
}













// Retail ri+0x22c: pose context, DObj, four part-bit words.
static void R_DObjCalcPose(const GfxSceneEntity *sceneEnt, const DObj *obj, int *partBits)
{
    if (sceneEnt->cent)
    {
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

    R_GetSurfaceData(obj, surfaces, partBits, lods);
    R_DObjCalcPose(sceneEnt, obj, partBits);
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
            MatrixTransformVector(point, ent->axis, end);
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
    R_GetSurfaceData(obj, surfaces, partBits, lods);
    R_DObjCalcPose(sceneEnt, obj, partBits);
    vec3_t translation[3] = {{6,0,0},{0,6,0},{0,0,6}};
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
            vec3_t point, start, end;
            vec4_t color;
            color[0] = 0.0f;
            color[1] = 0.0f;
            color[2] = 0.0f;
            color[3] = 0.0f;
            color[axis] = 1.0f;
            TransformVectorByAnimMat(vec3_origin, &boneMatrix[boneIndex], point);
            MatrixTransformVector(point, ent->axis, start);
            VectorAdd(start, ent->origin, start);
            TransformVectorByAnimMat(translation[axis], &boneMatrix[boneIndex], point);
            MatrixTransformVector(point, ent->axis, end);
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

void R_TransformRigidVertexDx7(const float *offset, const float *normal, const DObjSkelMat *mat, GfxVertexDx7 *out)
{
    out->normal[0] = normal[0] * mat->axis[0][0] + normal[1] * mat->axis[1][0] + normal[2] * mat->axis[2][0];
    out->normal[1] = normal[0] * mat->axis[0][1] + normal[1] * mat->axis[1][1] + normal[2] * mat->axis[2][1];
    out->normal[2] = normal[0] * mat->axis[0][2] + normal[1] * mat->axis[1][2] + normal[2] * mat->axis[2][2];
    out->xyz[0] = offset[0] * mat->axis[0][0] + offset[1] * mat->axis[1][0] + offset[2] * mat->axis[2][0] + mat->origin[0];
    out->xyz[1] = offset[0] * mat->axis[0][1] + offset[1] * mat->axis[1][1] + offset[2] * mat->axis[2][1] + mat->origin[1];
    out->xyz[2] = offset[0] * mat->axis[0][2] + offset[1] * mat->axis[1][2] + offset[2] * mat->axis[2][2] + mat->origin[2];
}

// Retail 1001e920/344 and 1001ec20/330: only position is blended.
// Uncalled in retail (1001e650, y term first); the blend loops spell the sum out, z first.
inline void R_BlendSkinPosition(const float *offset, float weight, const DObjSkelMat *mat, float *out)
{
    out[0] += (offset[0] * mat->axis[0][0] + offset[1] * mat->axis[1][0] + offset[2] * mat->axis[2][0] + mat->origin[0]) * weight;
    out[1] += (offset[0] * mat->axis[0][1] + offset[1] * mat->axis[1][1] + offset[2] * mat->axis[2][1] + mat->origin[1]) * weight;
    out[2] += (offset[0] * mat->axis[0][2] + offset[1] * mat->axis[1][2] + offset[2] * mat->axis[2][2] + mat->origin[2]) * weight;
}













void R_LockSkinnedCache()
{
    LPDIRECT3DVERTEXBUFFER9 vb;
    HRESULT hr;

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
    assert( vb );
    R_DX_CALL(vb->Unlock());
}





static int R_AllocSkinnedCachedVerts(int vertCount)
{
    static int skinCacheWarnFrame;
    int offset;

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

// Name unconfirmed; Retail out-of-line copy 1001e640/31, no callers: 64 B aligned matrix copy.
static void R_CopySkelMat(DObjSkelMat *out, const DObjSkelMat *in)
{
    _mm_store_ps(out->axis[0], _mm_load_ps(in->axis[0]));
    _mm_store_ps(out->axis[1], _mm_load_ps(in->axis[1]));
    _mm_store_ps(out->axis[2], _mm_load_ps(in->axis[2]));
    _mm_store_ps(out->origin, _mm_load_ps(in->origin));
}

static __m128 Vec4SplatX(const __m128 &v);
static __m128 Vec4SplatY(const __m128 &v);
static __m128 Vec4SplatZ(const __m128 &v);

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
static void R_SkinXSurfaceBlendedSse(const XSurface *xsurf, GfxVertex *vertices, const DObjSkelMat *boneMatrix)
{
    const XVertexInfo *v;
    GfxVertex *out;
    int vertCount;
    assert( vertices );
    assert( !(reinterpret_cast< int >( vertices ) & 15) );
    assert( !(reinterpret_cast< int >( boneMatrix ) & 15) );
    v = XSurfaceGetVertexInfoArray(xsurf);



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











































static void R_SkinXSurfaceBlended(const XSurface *xsurf, GfxVertex *vertices, const DObjSkelMat *boneMatrix)
{
    const XVertexInfo *v;
    GfxVertex *out;
    int vertCount;
    assert( vertices );
    assert( !(reinterpret_cast< int >( vertices ) & 15) );
    assert( !(reinterpret_cast< int >( boneMatrix ) & 15) );







    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    // Stand-in: retail keeps this helper although no code path reaches it.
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












































// Retail 1001ea80/408: the DX7 output is a 36-byte copy, not a streaming store.
static void R_SkinXSurfaceBlendedDx7Sse(GfxVertexDx7 *vertices, const XSurface *xsurf, const DObjSkelMat *boneMatrix)
{
    const XVertexInfo *v;
    GfxVertexDx7 *out;
    int vertCount;
    assert( vertices );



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

























static void R_SkinXSurfaceBlendedDx7(GfxVertexDx7 *vertices, const XSurface *xsurf, const DObjSkelMat *boneMatrix)
{
    const XVertexInfo *v;
    GfxVertexDx7 *out;
    int vertCount;
    assert( vertices );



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




































































































































static void R_SkinXSurfaceRigid(const XSurface *xsurf, GfxVertex *vertices, const DObjSkelMat *boneMatrix, int boneOffset)
{
    const XVertexInfo *v;
    const DObjSkelMat *bone;
    GfxVertex *out;
    int vertCount;
    assert( vertices );
    assert( !(reinterpret_cast< int >( vertices ) & 15) );
    assert( !(reinterpret_cast< int >( boneMatrix ) & 15) );







    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;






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






















static void R_SkinXSurfaceRigidDx7(GfxVertexDx7 *vertices, const XSurface *xsurf, const DObjSkelMat *boneMatrix, int boneIndex)
{
    const XVertexInfo *v;
    const DObjSkelMat *bone;
    GfxVertexDx7 *out;
    int vertCount;
    assert( vertices );



    assert( xsurf );
    v = XSurfaceGetVertexInfoArray(xsurf);
    assert( !(reinterpret_cast< int >( v ) & 15) );
    vertCount = XSurfaceGetNumVerts(xsurf);
    out = vertices;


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
static void R_SkinRigidSurface(const XSurface *xsurf, const DObjSkelMat *boneMatrix, const float *origin, const vec3_t *axis, float scale, vec3_t *boneAxis)
{
    int boneOffset;
    boneOffset = XSurfaceGetBoneOffset(xsurf);
    assert( boneOffset != XSURFACE_BONE_OFFSET_WEIGHT );
    R_GetRigidTransform((const DObjSkelMat *)((const byte *)boneMatrix + boneOffset), origin, axis, scale, boneAxis);
}























// Retail 1001f030/195: cached byte offsets and per-surface rigid/blended routing.
static void R_SkinXSurfaceSkinned(GfxModelSkinnedSurface *modelSurface, const DObjSkelMat *boneMatrix)
{
    void *vertices;
    const XSurface *xsurf;
    int boneOffset;

    xsurf = modelSurface->surf.xsurf;
    if (modelSurface->skinnedCachedOffset >= 0)
    {
        assert( dx.skinnedCacheLockAddr );
        vertices = dx.skinnedCacheLockAddr + modelSurface->skinnedCachedOffset;
    }
    else
        vertices = modelSurface->skinnedVert.variant;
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









// Name unconfirmed; Retail out-of-line copy 1001f100/19, no direct callers in retail.
static const trXSkin_t *R_GetDObjModelSkins(const DObj *obj, int modelIndex)
{
    const XModel *model;

    model = DObjGetModel(obj, modelIndex);
    assert( model );
    return XModelGetSkins(model);
}




// Retail 1001f120/347: material assignment precedes every allocation path.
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

    assert( sceneEnt );
    assert( obj );
    assert( surface );
    modelIndex = surface->modelIndex;
    skins = R_GetDObjModelSkins(obj, modelIndex);
    if (!skins)
        return 0;
    lod = lods[modelIndex];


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



































// Retail 1001f280/24: check if DX7 technique has gridLighting on pass 0.
// Retail 1001f2a0/479: DX7 cache publication requires a grid-lighting pass.
static int R_PreSkinStaticSurface(GfxSceneEntity *sceneEnt, const XModel *model, XSurface *xsurf, int surfaceIndex, int lod, qboolean *needSkinningSurf, byte *surfPos)
{
    static int dynamicSkinWarnFrame;
    GfxModelSkinnedSurface *out = (GfxModelSkinnedSurface *)surfPos;
    const trXSkin_t *skins;
    int vertSize;
    int needed;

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


































// Retail 1001f480/65; the helper name is descriptive.
static surfaceType_t *R_SkinXModelSurface(const DObjSkelMat *boneMatrix, const GfxEntity *ent, surfaceType_t *surfPos)
{
    if (*surfPos == SF_XMODEL_RIGID)
    {
        GfxModelRigidSurface *rigid = (GfxModelRigidSurface *)surfPos;
        R_SkinRigidSurface(rigid->surf.xsurf, boneMatrix, ent->origin, ent->axis, ent->scale, rigid->boneAxis);
        return (surfaceType_t *)(rigid + 1);
    }
    assertInt( *surfPos == SF_XMODEL_SKINNED, *surfPos );
    R_SkinXSurfaceSkinned((GfxModelSkinnedSurface *)surfPos, boneMatrix);
    return (surfaceType_t *)((GfxModelSkinnedSurface *)surfPos + 1);
}

























// Name unconfirmed; Retail out-of-line copy 1001f4d0/71, inlined into R_SkinXModelCmd.
static surfaceType_t *R_SkinXModelCmdSurface(const DObjSkelMat *boneMatrix, int matOffset, const GfxEntity *ent, surfaceType_t *surfPos)
{
    const DObjSkelMat *mat = &boneMatrix[matOffset];
    if (*surfPos == SF_XMODEL_SKINNED)
    {
        R_SkinXSurfaceSkinned((GfxModelSkinnedSurface *)surfPos, mat);
        return (surfaceType_t *)((GfxModelSkinnedSurface *)surfPos + 1);
    }
    assertInt( *surfPos == SF_XMODEL_RIGID, *surfPos );
    GfxModelRigidSurface *rigid = (GfxModelRigidSurface *)surfPos;
    R_SkinRigidSurface(rigid->surf.xsurf, mat, ent->origin, ent->axis, ent->scale, rigid->boneAxis);
    return (surfaceType_t *)(rigid + 1);
}









// Retail 1001f520/135: one aligned pose, then variable-size surface records.
void R_SkinRigidXModelCmd(SkinRigidXModelCmd *skinRigidCmd)
{
    byte boneStorage[sizeof(DObjSkelMat) + 15];
    DObjSkelMat *boneMatrix = (DObjSkelMat *)(((int)boneStorage + 15) & ~15);
    surfaceType_t *surfPos;
    int surfaceIndex;

    assert( skinRigidCmd );
    R_ConvertAnimMatToSkelMat(&skinRigidCmd->mat, boneMatrix);
    surfPos = (surfaceType_t *)skinRigidCmd->surfs;
    for (surfaceIndex = 0; surfaceIndex < skinRigidCmd->surfCount; ++surfaceIndex)
        surfPos = R_SkinXModelSurface(boneMatrix, skinRigidCmd->e, surfPos);
}










// Retail 1001f5b0/84: convert only the bones selected by the surface bitset.
void R_ConvertSurfaceBones(const SkinXModelCmd *skinCmd, DObjSkelMat *matArray)
{
    const DObjAnimMat *mat;
    int boneCount;
    int boneIndex;

    assert( skinCmd );
    assert( matArray );
    boneCount = skinCmd->boneCount;

    assert( boneCount <= DOBJ_MAX_PARTS );
    assert( boneCount > 1 );
    mat = skinCmd->mat;
    for (boneIndex = 0; boneIndex < boneCount; ++boneIndex, ++mat)
    {
        if (skinCmd->surfacePartBits[boneIndex >> 5] & (1 << (boneIndex & 31)))
            R_ConvertAnimMatToSkelMat(mat, &matArray[boneIndex]);
    }
}












// Retail 1001f610/152: offsets select a skeleton base before per-surface routing.
void R_SkinXModelCmd(SkinXModelCmd *skinCmd, int context)
{
    DObjSkelMat *matArray;
    surfaceType_t *surfPos;
    int surfaceIndex;

    assert( skinCmd );
    matArray = g_skinBuffers[context].matArrayBuf;
    R_ConvertSurfaceBones(skinCmd, matArray);
    surfPos = (surfaceType_t *)skinCmd->surfs;
    for (surfaceIndex = 0; surfaceIndex < skinCmd->surfCount; ++surfaceIndex)
        surfPos = R_SkinXModelCmdSurface(matArray, skinCmd->matOffset[surfaceIndex], skinCmd->e, surfPos);
}








// Retail 1001f6b0/34: select DObj or bind model to rg.modelDObj.
const DObj *R_GetGfxEntityDObj(const GfxSceneEntity *sceneEnt, const GfxEntity *ent)
{
    refEntityType_t reType;
    const XModel *model;
    DObj *obj;

    reType = ent->reType;
    if (reType == RT_DOBJ)
        return sceneEnt->u.obj;
    assert( (reType == RT_XMODEL) || (reType == RT_STATICMODEL) );
    assert( Sys_IsMainThread() );
    model = sceneEnt->u.model;
    obj = rg.modelDObj;
    DObjSetModel(obj, model);
    return obj;
}
// Retail 1001f6f0/886: all-cached static surfaces need no further skinning.
// CoD4 name; Retail out-of-line copy 1001f6e0/8: skinning finished.
static void R_FlagXModelAsSkinned(GfxSceneEntity *sceneEnt)
{
    assert( sceneEnt->cullState == CULL_STATE_SKINNED_PENDING );
    sceneEnt->cullState = 4;
}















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

    assert( !sceneEnt->cent );

    assertInt( sceneEnt->cullState >= CULL_STATE_BOUNDED && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
    if (sceneEnt->cullState >= 4)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, CULL_STATE_SKINNED_PENDING, CULL_STATE_BOUNDED) != CULL_STATE_BOUNDED)
    {
        do {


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




















        assert( Sys_IsMainThread() );
        DObjSetModel(rg.modelDObj, model);
        R_XModelDebug(sceneEnt, ent, rg.modelDObj);
    }
    if (needSkinningSurf)
    {
        boneMatrix = XModelGetBasePose(model);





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


                    assert( !IS_NAN((mat->quat)[0]) && !IS_NAN((mat->quat)[1]) && !IS_NAN((mat->quat)[2]) && !IS_NAN((mat->quat)[3]) );
                }
            }
            R_AddFrontendCmd(surfaceCount > 10 ? 6 : 5, &skinCmd);
        }
    }
    R_FlagXModelAsSkinned(sceneEnt);
}





// Retail 1001fa70/766: acquire state 2 -> 3 before publishing scene surfaces.
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent)
{
    static int skinWarnFrame;
    const DObj *obj;
    DSurface_s surfaces[64];
    SkinXModelCmd skinCmd;
    char lods[8];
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
    byte *surfPos;
    byte surfBuffer[3584];

    assert( ent->reType == RT_DOBJ );

    assertInt( sceneEnt->cullState >= CULL_STATE_BOUNDED && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
    if (sceneEnt->cullState >= 4)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, CULL_STATE_SKINNED_PENDING, CULL_STATE_BOUNDED) != CULL_STATE_BOUNDED)
    {
        do {


            assertInt( sceneEnt->cullState >= CULL_STATE_SKINNED_PENDING && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
        } while (sceneEnt->cullState < 4);
        return;
    }
    obj = sceneEnt->u.obj;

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
    surfaceCount = R_GetSurfaceData(obj, surfaces, skinCmd.surfacePartBits, lods);
    if (!surfaceCount)
    {
        R_FlagXModelAsSkinned(sceneEnt);
        return;
    }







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
        skinCmd.surfCount = (byte)surfaceCount;
        skinCmd.e = ent;
        skinCmd.mat = boneMatrix;
        skinCmd.boneCount = (byte)boneCount;
        for (boneIndex = 0; boneIndex < boneCount; ++boneIndex)
        {
            if (skinCmd.surfacePartBits[boneIndex >> 5] & (1 << (boneIndex & 31)))
            {
                mat = &boneMatrix[boneIndex];























                assert( !IS_NAN((mat->quat)[0]) && !IS_NAN((mat->quat)[1]) && !IS_NAN((mat->quat)[2]) && !IS_NAN((mat->quat)[3]) );
            }
        }
        R_AddFrontendCmd(surfaceCount > 10 ? 6 : 5, &skinCmd);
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
    assert( ent->reType == RT_STATICMODEL );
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
static void R_SetSceneEntBounded(GfxSceneEntity *sceneEnt)
{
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

    assertInt( sceneEnt->cullState >= 0 && sceneEnt->cullState <= CULL_STATE_IN, sceneEnt->cullState );
    if (sceneEnt->cullState >= CULL_STATE_BOUNDED)
        return;
    if (InterlockedCompareExchange((long volatile *)&sceneEnt->cullState, CULL_STATE_BOUNDED_PENDING, CULL_STATE_OUT) != CULL_STATE_OUT)
    {
        do {


            assert( sceneEnt->cullState >= CULL_STATE_BOUNDED_PENDING && sceneEnt->cullState <= CULL_STATE_IN );
        } while (sceneEnt->cullState < CULL_STATE_BOUNDED);
        return;
    }
    obj = R_GetGfxEntityDObj(sceneEnt, ent);

    assert( obj );
    if (DObjBad(obj))
    {
        R_XModelDebugBoxes(sceneEnt, ent, obj);
        R_XModelDebugAxes(sceneEnt, ent, obj);
        R_SetEntityOriginBounds(sceneEnt, ent->origin);
        R_SetSceneEntBounded(sceneEnt);
        return;
    }
    if (!R_GetSurfaceData(obj, surfaces, partBits, lods))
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

    assert( obj && matHandleArray );
    assert( lod >= 0 );
    modelCount = DObjGetNumModels(obj);

    sanity( modelCount <= ARRAY_COUNT( lods ) );
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex)
        lods[modelIndex] = (char)lod;
    surfaceCount = DObjGetSurfaceList(obj, surfaces, partBits, lods);
    for (surfaceIndex = 0; surfaceIndex < surfaceCount; ++surfaceIndex)
    {
        modelIndex = surfaces[surfaceIndex].modelIndex;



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

    assert( obj );
    assert( lod >= 0 );
    modelCount = DObjGetNumModels(obj);

    sanity( modelCount <= ARRAY_COUNT( lods ) );
    for (modelIndex = 0; modelIndex < modelCount; ++modelIndex)
        lods[modelIndex] = (char)lod;
    DObjGetSurfaceList(obj, surfaces, partBits, lods);
    modelIndex = surfaces[surfaceIndex].modelIndex;
    skins = R_GetDObjModelSkins(obj, modelIndex);
    if (!skins)
        return;




    assert( lods[modelIndex] >= 0 );
    ((MaterialHandle **)skins)[lods[modelIndex]][surfaces[surfaceIndex].subMatIndex] = material;
}

// Retail 10020310/21: Mac name; same body as R_ReleaseAllModels.
void R_ShutdownModels()
{
    DB_EnumXAssets(1, R_ReleaseModel, 0, 1);
}

// Retail order: release helpers sit right after R_DObjReplaceMaterial (10020330, 10020350).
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

// Retail 10020370/11: Mac name, no retail caller.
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

// Retail 100203a0/33: Mac name; same body as R_FinishLoadingModels.
void R_OptimizeAllModels()
{
    if (!r_optimizeXModels->current.integer)
        return;
    DB_EnumXAssets(1, R_OptimizeModel, 0, 1);
}

// Name unconfirmed; Retail out-of-line copies 100203d0/100203e0/100203f0 (r_model tail).
static __m128 Vec4SplatX(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0);
}

static __m128 Vec4SplatY(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0x55);
}

static __m128 Vec4SplatZ(const __m128 &v)
{
    return _mm_shuffle_ps(v, v, 0xaa);
}
