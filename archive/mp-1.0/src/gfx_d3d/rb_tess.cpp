// PC surface tessellation; the command table is owned by rb_backend.
#include "gfx.h"
#include "rb_tess.h"
#include "r_tess_dispatch.h"
#include "r_entity.h"
#include <stddef.h>
#include <string.h>

void RB_EndSurface();
void RB_TessOverflow();
void RB_CheckOverflow(int vertexCount, int indexCount);
void RB_SetCodeConstantVec4(int constant, const float *value);
extern "C" void Com_Memcpy(void *out, const void *in, int count);

typedef char tessSurfaceLayoutCheck[(sizeof(srfPoly_t) == 16
    && offsetof(srfPoly_t, vertCount) == 10 && offsetof(srfPoly_t, verts) == 12
    && sizeof(GfxWorldVertex) == 68 && offsetof(GfxWorldVertex, color) == 24
    && sizeof(GfxWorldVertexDx7) == 32 && offsetof(GfxWorldVertexDx7, color) == 12
    && offsetof(srfTriangles_t, firstVertex) == 28
    && offsetof(srfTriangles_t, vertexCount) == 32
    && offsetof(srfTriangles_t, indexCount) == 34
    && offsetof(srfTriangles_t, indices) == 36) ? 1 : -1];

extern DxGlobals dx;
extern const dvar_t *r_logFile;
char *va(const char *format, ...);
void RB_LogPrint(const char *text);

typedef char cachedTessLayoutCheck[(offsetof(GfxStaticModelCachedSurface, surface) == 8
    && offsetof(GfxStaticModelSurfaceCached, baseVertIndex) == 0
    && offsetof(XSurface, triCount) == 4
    && offsetof(DxGlobals, smodelCacheIndices) == (GFX_VERSION >= 13 ? 0x2dd4 : 0x2dc8)) ? 1 : -1];

extern __declspec(align(128)) DxState dxState;
extern __declspec(align(128)) r_backEndGlobals_t backEnd;
void RB_ChangeIndices(IDirect3DIndexBuffer9 *buffer);
void RB_ChangeStreamSource(int stream, IDirect3DVertexBuffer9 *buffer, int offset, int stride);
void RB_PushMatrixStack();
void RB_PopMatrixStack();
void RB_ChangedWorldMatrix(float scale);
void RB_DrawTechnique(int declaration, const GfxDrawPrimArgs *args);

typedef char rigidTessLayoutCheck[(sizeof(GfxModelRigidSurface) == 56
    && offsetof(GfxModelRigidSurface, boneAxis) == 8
    && offsetof(XSurface, vertCount) == 2 && offsetof(XSurface, surfRigid) == 16
    && offsetof(XSurface, indexBuffer) == 20
    && sizeof(GfxCodeMatrices) == 0xcd0
    && offsetof(r_backEndGlobals_t, codeMatrixStack) == 0x4e0
    && offsetof(r_backEndGlobals_t, codeMatrixStackLevel) == 0x2b50
    && offsetof(r_backEndGlobals_t, currentEntity) == 0x440
    && offsetof(DxState, indexBuffer) == 0x20cc
    && offsetof(DxState, streams) == 0x20d0
    && offsetof(GfxEntity, scale) == 56 && sizeof(GfxDrawPrimArgs) == 20) ? 1 : -1];

// Retail PC skinned-model submission, 10041140..100413b5.
extern GfxBackEndData *backEndData;
void XSurfaceGetTris(const XSurface *surface, r_index_t *out, short offset);

typedef char skinnedTessLayoutCheck[(sizeof(GfxModelSkinnedSurface) == 16
    && offsetof(GfxModelSkinnedSurface, skinnedCachedOffset) == 8
    && offsetof(GfxModelSkinnedSurface, skinnedVert) == 12
    && sizeof(r_vb_state_t) == 12 && offsetof(r_vb_state_t, buffer) == 8
    && offsetof(GfxBackEndData, skinnedCacheVb) == 0x217c78) ? 1 : -1];

// Retail PC particle-cloud submission, 10040ca0..10041024.
#include <math.h>
float Vec3Normalize(float *vector);

typedef char particleTessLayoutCheck[(offsetof(GfxEntity, origin) == 0x3c
    && offsetof(GfxEntity, endpos) == 0x48 && offsetof(GfxEntity, materialRGBA) == 0x58
    && offsetof(GfxEntity, radius) == 0x64 && offsetof(GfxViewParms, viewMatrix) == 0x48
    && offsetof(DxGlobals, particleCloudVertexBuffer) == (GFX_VERSION >= 13 ? 0x2dc4 : 0x2db8)
    && offsetof(DxGlobals, particleCloudIndexBuffer) == (GFX_VERSION >= 13 ? 0x2dc8 : 0x2dbc)) ? 1 : -1];

void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up);

extern const dvar_t *r_railCoreWidth;

// Private name unconfirmed; Retail 1003ee10/68 is an out-of-line two-pointer call.
#pragma optimize("p", on)
static int RB_ParticleCloudOriginsMatch(const float *a, const float *b)
{
    int index = 0;
    // stand-in: a holds the byte distance from b, for the retail address operand order
    a = (const float *)((const byte *)a - (const byte *)b);
    for (; index < 3; ++index)
    {
        float delta = *(const float *)((const byte *)&b[index] + (int)a) - b[index];
        if (delta * delta > 0.0000010000001111620804f)
            return 0;
    }
    return 1;
}

#pragma optimize("p", off)

/* Header-style inline helpers. Retail keeps uncalled copies at 1003ee60/4, 1003ee70/3,
   1003ee80/24 (Retail); names unconfirmed. */
inline IDirect3DIndexBuffer9 *XSurfaceGetIndexBuffer(const XSurface *surface)
{
    return surface->indexBuffer;
}

inline const XSurface *RB_GetModelSurfaceXSurface(XSurface *const *xsurf)
{
    return *xsurf;
}

inline void RB_CheckOptimizedIndexOverflow(int indexCount)
{
    if (tess.optimizedIndexCount + indexCount > 0x100000)
        RB_TessOverflow();
}

// Private name unconfirmed; Retail 1003eea0/123, called only by RB_TessXModelRigid.
static void RB_SetWorldMatrixFromBoneAxis(const GfxModelRigidSurface *surface,
    const GfxEntity *ent)
{
    float (*matrix)[4] = backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m;
    matrix[0][0] = surface->boneAxis[0][0];
    matrix[0][1] = surface->boneAxis[0][1];
    matrix[0][2] = surface->boneAxis[0][2];
    matrix[0][3] = 0.0f;
    matrix[1][0] = surface->boneAxis[1][0];
    matrix[1][1] = surface->boneAxis[1][1];
    matrix[1][2] = surface->boneAxis[1][2];
    matrix[1][3] = 0.0f;
    matrix[2][0] = surface->boneAxis[2][0];
    matrix[2][1] = surface->boneAxis[2][1];
    matrix[2][2] = surface->boneAxis[2][2];
    matrix[2][3] = 0.0f;
    matrix[3][0] = surface->boneAxis[3][0];
    matrix[3][1] = surface->boneAxis[3][1];
    matrix[3][2] = surface->boneAxis[3][2];
    matrix[3][3] = 1.0f;
    RB_ChangedWorldMatrix(ent->scale);
}

// Retail 1003ef20 is an actual empty return, not a replacement for missing kinds.
void RB_TessBad(const surfaceType_t *surfType)
{
}

// Retail 1003ef30: declaration1, world vertices, then triangle-fan indices.
void RB_TessPoly(const surfaceType_t *surfType)
{
    const srfPoly_t *poly = (const srfPoly_t *)surfType;
    if (tess.declType != 1)
    {
        if (tess.indexCount || tess.optimizedIndexCount)
            RB_EndSurface();
        tess.declType = 1;
    }
    if (tess.vertexCount + poly->vertCount > 5450
        || tess.indexCount + (poly->vertCount - 2) * 3 > 0x100000)
        RB_TessOverflow();
    if (r_rendererInUse->current.integer == 2)
    {
        // stand-in: user-local byteOffset gets smaller symbol number than poly->verts reload so SIB puts base=poly->verts, index=esi
        int index = 0;
        if (poly->vertCount > 0)
        {
            int byteOffset = 0;
            do
            {
                VectorCopy(((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->xyz,
                    ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + index].xyz);
                ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + index].color
                    = ((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->color;
                Vector2Copy(((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->texCoord,
                    ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + index].texCoord);
                Vector2Copy(((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->lmapCoord,
                    ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + index].lmapCoord);
                ++index;
                byteOffset += sizeof(GfxWorldVertex);
            }
            while (index < poly->vertCount);
        }
    }
    else
        memcpy((GfxWorldVertex *)tess.vertexData + tess.vertexCount,
            poly->verts, poly->vertCount * sizeof(GfxWorldVertex));
    int triCount = poly->vertCount - 2;
    for (int triangle = 0; triangle < triCount; ++triangle)
    {
        tess.indices[tess.indexCount] = (unsigned short)tess.vertexCount;
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + triangle + 1);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + triangle + 2);
        tess.indexCount += 3;
    }
    tess.vertexCount += poly->vertCount;
}

// Sprite geometry and projection.
// Retail 1003f120: corner sums/differences precede the origin addition.
static void RB_AddQuadStamp(const float *origin, const float *left, const float *up,
    unsigned int color, float s0, float t0, float s1, float t1)
{
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
    int base = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)base;
    tess.indices[tess.indexCount + 1] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 2] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 3] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 4] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 5] = (unsigned short)(base + 2);
    GfxVertex *vertices = (GfxVertex *)tess.vertexData + (unsigned short)base;
    float sum[3], difference[3], normal[3], binormal[3], tangent[3];
    VectorAdd(left, up, sum);
    VectorSubtract(left, up, difference);
    for (int c = 0; c < 3; ++c)
        vertices[0].xyzw[c] = sum[c] + origin[c];
    for (int c = 0; c < 3; ++c)
        vertices[1].xyzw[c] = origin[c] - difference[c];
    for (int c = 0; c < 3; ++c)
        vertices[2].xyzw[c] = origin[c] - sum[c];
    for (int c = 0; c < 3; ++c)
        vertices[3].xyzw[c] = difference[c] + origin[c];
    for (int corner = 0; corner < 4; ++corner)
        vertices[corner].xyzw[3] = 1.0f;
    VectorNegate(backEnd.viewParms->axis[0], normal);
    VectorCopy(normal, vertices[0].normal);
    VectorCopy(normal, vertices[1].normal);
    VectorCopy(normal, vertices[2].normal);
    VectorCopy(normal, vertices[3].normal);
    VectorCopy(up, binormal);
    VectorCopy(binormal, vertices[0].binormal);
    VectorCopy(binormal, vertices[1].binormal);
    VectorCopy(binormal, vertices[2].binormal);
    VectorCopy(binormal, vertices[3].binormal);
    VectorNegate(left, tangent);
    VectorCopy(tangent, vertices[0].tangent);
    VectorCopy(tangent, vertices[1].tangent);
    VectorCopy(tangent, vertices[2].tangent);
    VectorCopy(tangent, vertices[3].tangent);
    Vector2Set(vertices[0].texCoord, s0, t0);
    Vector2Set(vertices[1].texCoord, s1, t0);
    Vector2Set(vertices[2].texCoord, s1, t1);
    Vector2Set(vertices[3].texCoord, s0, t1);
    for (int corner = 0; corner < 4; ++corner)
        vertices[corner].color.packed = color;
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

// Retail 1003f410: corner sums/differences precede the origin addition.
static void RB_AddQuadStampDx7(const float *origin, const float *left, const float *up,
    unsigned int color, float s0, float t0, float s1, float t1)
{
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
    int base = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)base;
    tess.indices[tess.indexCount + 1] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 2] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 3] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 4] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 5] = (unsigned short)(base + 2);
    GfxVertexDx7 *vertices = (GfxVertexDx7 *)tess.vertexData + (unsigned short)base;
    float sum[3], difference[3], normal[3];
    VectorAdd(left, up, sum);
    VectorSubtract(left, up, difference);
    for (int c = 0; c < 3; ++c)
        vertices[0].xyz[c] = sum[c] + origin[c];
    for (int c = 0; c < 3; ++c)
        vertices[1].xyz[c] = origin[c] - difference[c];
    for (int c = 0; c < 3; ++c)
        vertices[2].xyz[c] = origin[c] - sum[c];
    for (int c = 0; c < 3; ++c)
        vertices[3].xyz[c] = difference[c] + origin[c];
    VectorNegate(backEnd.viewParms->axis[0], normal);
    VectorCopy(normal, vertices[0].normal);
    VectorCopy(normal, vertices[1].normal);
    VectorCopy(normal, vertices[2].normal);
    VectorCopy(normal, vertices[3].normal);
    Vector2Set(vertices[0].texCoord, s0, t0);
    Vector2Set(vertices[1].texCoord, s1, t0);
    Vector2Set(vertices[2].texCoord, s1, t1);
    Vector2Set(vertices[3].texCoord, s0, t1);
    for (int corner = 0; corner < 4; ++corner)
        vertices[corner].color.packed = color;
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

// Retail 1003f620: signed frame division; the column byte is at material+0xf.
static void RB_GetEntityAtlasCoords(const GfxEntity *ent, float *uv)
{
    const Material *material = ent->customMaterial;
    int rows = material->info.textureAtlasRowCount;
    if (material->info.textureAtlasColumnCount * rows == 1)
    {
        uv[0] = 0.0f;
        uv[1] = 0.0f;
        uv[2] = 1.0f;
        uv[3] = 1.0f;
        return;
    }
    int colIndex = ent->materialSubimageIndex % material->info.textureAtlasColumnCount;
    float inverseColumns = 1.0f / material->info.textureAtlasColumnCount;
    float inverseRows = 1.0f / rows;
    uv[0] = colIndex * inverseColumns;
    uv[1] = (ent->materialSubimageIndex / material->info.textureAtlasColumnCount) * inverseRows;
    uv[2] = uv[0] + inverseColumns;
    uv[3] = uv[1] + inverseRows;
}

// Retail 1003f6c0: lifted origin, BGRA color and optional camera-plane rotation.
static void RB_BuildSprite(const GfxEntity *ent, const float *radius)
{
    float origin[3];
    float left[3], up[3];
    float sine, cosine;
    VectorCopy(ent->origin, origin);
    if (ent->renderFxFlags & 0x1000)
        origin[2] += radius[1];
    if (ent->rotation == 0.0f)
    {
        VectorScale(backEnd.viewParms->axis[1], radius[0], left);
        VectorScale(backEnd.viewParms->axis[2], radius[1], up);
    }
    else
    {
        FastSinCos((ent->rotation * 0.017453292f), &sine, &cosine);
        float scale = cosine * radius[0];
        VectorScale(backEnd.viewParms->axis[1], scale, left);
        VectorMA(left, -(sine * radius[0]), backEnd.viewParms->axis[2], left);
        VectorScale(backEnd.viewParms->axis[2], cosine * radius[1], up);
        VectorMA(up, sine * radius[1], backEnd.viewParms->axis[1], up);
    }
    GfxColor rgba;
    rgba.array[2] = ent->materialRGBA[0];
    rgba.array[1] = ent->materialRGBA[1];
    rgba.array[0] = ent->materialRGBA[2];
    rgba.array[3] = ent->materialRGBA[3];
    unsigned int color = rgba.packed;
    float uv[4];
    RB_GetEntityAtlasCoords(ent, uv);
    if (r_rendererInUse->current.integer == 2)
        RB_AddQuadStampDx7(origin, left, up, color, uv[0], uv[1], uv[2], uv[3]);
    else
        RB_AddQuadStamp(origin, left, up, color, uv[0], uv[1], uv[2], uv[3]);
}

// Name unconfirmed; Retail out-of-line copy 1003f8b0/48, inlined by radius projection helpers.
inline void RB_TransformPointClipW(const float *point, float *outW)
{
    const D3DMATRIX *matrix = &backEnd.viewParms->viewProjectionMatrix;
    *outW = point[2] * matrix->m[2][3] + point[1] * matrix->m[1][3]
        + point[0] * matrix->m[0][3] + matrix->m[3][3];
}

// Name unconfirmed; Retail out-of-line copy 1003f8e0/66, inlined by RB_WorldRadiusToScreen.
inline void RB_TransformPointClipXY(const float *point, float *outXy)
{
    const D3DMATRIX *matrix = &backEnd.viewParms->viewProjectionMatrix;
    float x = matrix->m[2][0] * point[2];
    x += matrix->m[1][0] * point[1];
    outXy[0] = x + matrix->m[0][0] * point[0] + matrix->m[3][0];
    float y = matrix->m[2][1] * point[2];
    y += matrix->m[0][1] * point[0];
    outXy[1] = y + matrix->m[1][1] * point[1] + matrix->m[3][1];
}

// Retail 1003f930: reject ordered W<=0, while unordered enters the projection.
static bool RB_ScreenRadiusToWorld(const float *origin, float height, float *radius)
{
    const GfxViewParms *view = backEnd.viewParms;
    float w;
    RB_TransformPointClipW(origin, &w);
    if (w <= 0.0f)
        return false;
    height += height;
    const D3DMATRIX *inverse = &view->inverseViewProjectionMatrix;
    float up[3];
    up[0] = height * inverse->m[1][0];
    up[1] = height * inverse->m[1][1];
    up[2] = height * inverse->m[1][2];
    float dist = up[1] * view->axis[2][1];
    dist += up[2] * view->axis[2][2];
    dist += up[0] * view->axis[2][0];
    *radius = dist * w;
    return true;
}

// Retail 1003f9b0: offset the camera origin and project at the entity's W.
static bool RB_WorldRadiusToScreen(const float *origin, const float *radius, float *screen)
{
    const GfxViewParms *view = backEnd.viewParms;
    float w;
    RB_TransformPointClipW(origin, &w);
    if (w <= 0.0f)
        return false;
    float point[3];
    VectorMA(view->origin, -radius[0], view->axis[1], point);
    VectorMA(point, radius[1], view->axis[2], point);
    float xy[2];
    RB_TransformPointClipXY(point, xy);
    float inverseW = 1.0f / w;
    xy[0] *= inverseW;
    xy[1] *= inverseW;
    screen[0] = xy[0] * 0.5f;
    screen[1] = xy[1] * 0.5f;
    return true;
}

// Name unconfirmed; Retail out-of-line copy 1003fab0/48, inlined by RB_TessSprite.
inline void RB_TessScreenSprite(const GfxEntity *ent)
{
    float radius[2];
    if (!RB_ScreenRadiusToWorld(ent->origin, ent->radius[1], &radius[1]))
        return;
    radius[0] = radius[1];
    RB_BuildSprite(ent, radius);
}

// Retail 1003fae0: NaN minimum size skips the ordered-positive clamp path.
static void RB_TessWorldSprite(const GfxEntity *ent)
{
    const float *entRadius = ent->radius;
    float radius[2] = {entRadius[0], entRadius[1]};
    if (ent->minScreenRadius > 0.0f)
    {
        float screen[2];
        if (!RB_WorldRadiusToScreen(ent->origin, entRadius, screen))
            return;
        if (screen[1] < ent->minScreenRadius)
        {
            float scale = ent->minScreenRadius / screen[1];
            radius[0] = scale * entRadius[0];
            radius[1] = scale * entRadius[1];
        }
    }
    RB_BuildSprite(ent, radius);
}

// Retail 1003fb50: screen-space sprites use one projected radius for both axes.
void RB_TessSprite(const GfxEntity *ent)
{
    if (ent->renderFxFlags & 0x2000)
        RB_TessScreenSprite(ent);
    else
        RB_TessWorldSprite(ent);
}

// Retail 1003fba0: oriented quads use entity axis0, without sprite size/lift flags.
void RB_TessOrientedQuad(const GfxEntity *ent)
{
    float right[3], left[3], up[3];
    float sine, cosine;
    float width = ent->radius[0];
    float height = ent->radius[1];
    if (ent->rotation == 0.0f)
    {
        MakeNormalVectors(ent->axis[0], left, up);
        VectorScale(left, width, left);
        VectorScale(up, height, up);
    }
    else
    {
        MakeNormalVectors(ent->axis[0], right, up);
        float radians = ent->rotation * 0.017453292f;
        FastSinCos(radians, &sine, &cosine);
        VectorScale(right, cosine * width, left);
        VectorMA(left, -(sine * width), up, left);
        VectorScale(up, cosine * height, up);
        VectorMA(up, sine * height, right, up);
    }
    GfxColor rgba;
    rgba.array[2] = ent->materialRGBA[0];
    rgba.array[1] = ent->materialRGBA[1];
    rgba.array[0] = ent->materialRGBA[2];
    rgba.array[3] = ent->materialRGBA[3];
    unsigned int color = rgba.packed;
    float uv[4];
    RB_GetEntityAtlasCoords(ent, uv);
    if (r_rendererInUse->current.integer == 2)
        RB_AddQuadStampDx7(ent->origin, left, up, color, uv[0], uv[1], uv[2], uv[3]);
    else
        RB_AddQuadStamp(ent->origin, left, up, color, uv[0], uv[1], uv[2], uv[3]);
}

// Cylinder geometry and entity dispatch.
// Retail 1003fdb0: LOD count before overflow, basis/radii afterward; normals untouched.
static void RB_TessCylinder(const GfxEntity *ent)
{
    float center[3];
    const float *endpos = ent->endpos;
    center[0] = (ent->origin[0] + endpos[0]) * 0.5f;
    center[1] = (ent->origin[1] + endpos[1]) * 0.5f;
    center[2] = (ent->origin[2] + endpos[2]) * 0.5f;
    VectorSubtract(center, backEnd.lodParms.origin, center);
    float distance = Vec3Normalize(center);
    int segments = I_fround((1.0f - (distance * backEnd.lodParms.scale + backEnd.lodParms.bias)
        * 0.0009765625f) * 32.0f);
    if (segments < 8)
        segments = 8;
    else if (segments > 32)
        segments = 32;
    RB_CheckOverflow(segments * 2 + 2, segments * 6);
    float direction[3], right[3], up[3];
    VectorSubtract(ent->origin, ent->endpos, direction);
    Vec3Normalize(direction);
    MakeNormalVectors(direction, right, up);
    GfxVertex *vertices = (GfxVertex *)tess.vertexData + tess.vertexCount;
    GfxColor rgba;
    rgba.array[2] = ent->materialRGBA[0];
    rgba.array[1] = ent->materialRGBA[1];
    rgba.array[0] = ent->materialRGBA[2];
    rgba.array[3] = ent->materialRGBA[3];
    unsigned int color = rgba.packed;
    float coordStep = 1.0f / segments;
    float angle = 1.0f / segments * 6.2831855f;
    float coordinate = 0.0f;
    float sine, cosine;
    FastSinCos(angle, &sine, &cosine);
    float x = 1.0f, y = 0.0f;
    int vert;
    for (vert = 0; vert < segments * 2; vert += 2)
    {
        VectorMA(ent->origin, y * ent->radius[1], right, vertices[vert].xyzw);
        VectorMA(vertices[vert].xyzw, x * ent->radius[1], up, vertices[vert].xyzw);
        vertices[vert].xyzw[3] = 1.0f;
        vertices[vert].texCoord[1] = 1.0f;
        vertices[vert].color.packed = color;
        vertices[vert].texCoord[0] = coordinate;

        VectorMA(ent->endpos, y * ent->radius[0], right, vertices[vert + 1].xyzw);
        VectorMA(vertices[vert + 1].xyzw, x * ent->radius[0], up, vertices[vert + 1].xyzw);
        vertices[vert + 1].xyzw[3] = 1.0f;
        vertices[vert + 1].texCoord[1] = 0.0f;
        vertices[vert + 1].color.packed = color;
        vertices[vert + 1].texCoord[0] = coordinate;

        coordinate += coordStep;
        float nextY = x * sine + y * cosine;
        float nextX = x * cosine - y * sine;
        x = nextX;
        y = nextY;

        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + vert);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + vert + 1);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + vert + 3);
        tess.indexCount += 3;
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + vert + 3);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + vert + 2);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + vert);
        tess.indexCount += 3;
    }
    VectorCopy4(vertices[0].xyzw, vertices[vert].xyzw);
    vertices[vert].texCoord[0] = 1.0f;
    vertices[vert].texCoord[1] = 1.0f;
    vertices[vert].color.packed = color;
    VectorCopy4(vertices[1].xyzw, vertices[vert + 1].xyzw);
    vertices[vert + 1].texCoord[0] = 1.0f;
    vertices[vert + 1].texCoord[1] = 0.0f;
    vertices[vert + 1].color.packed = color;
    tess.vertexCount += segments * 2 + 2;
}

// Retail 100401a0: LOD count before overflow, basis/radii afterward; normals untouched.
static void RB_TessCylinderDx7(const GfxEntity *ent)
{
    float center[3];
    const float *endpos = ent->endpos;
    center[0] = (ent->origin[0] + endpos[0]) * 0.5f;
    center[1] = (ent->origin[1] + endpos[1]) * 0.5f;
    center[2] = (ent->origin[2] + endpos[2]) * 0.5f;
    VectorSubtract(center, backEnd.lodParms.origin, center);
    float distance = Vec3Normalize(center);
    int segments = I_fround((1.0f - (distance * backEnd.lodParms.scale + backEnd.lodParms.bias)
        * 0.0009765625f) * 32.0f);
    if (segments < 8)
        segments = 8;
    else if (segments > 32)
        segments = 32;
    RB_CheckOverflow(segments * 2 + 2, segments * 6);
    float direction[3], right[3], up[3];
    VectorSubtract(ent->origin, ent->endpos, direction);
    Vec3Normalize(direction);
    MakeNormalVectors(direction, right, up);
    GfxVertexDx7 *vertices = (GfxVertexDx7 *)tess.vertexData + tess.vertexCount;
    GfxColor rgba;
    rgba.array[2] = ent->materialRGBA[0];
    rgba.array[1] = ent->materialRGBA[1];
    rgba.array[0] = ent->materialRGBA[2];
    rgba.array[3] = ent->materialRGBA[3];
    unsigned int color = rgba.packed;
    float coordStep = 1.0f / segments;
    float angle = 1.0f / segments * 6.2831855f;
    float coordinate = 0.0f;
    float sine, cosine;
    FastSinCos(angle, &sine, &cosine);
    float x = 1.0f, y = 0.0f;
    int first;
    for (first = 0; first < segments * 2; first += 2)
    {
        VectorMA(ent->origin, y * ent->radius[1], right, vertices[first].xyz);
        VectorMA(vertices[first].xyz, x * ent->radius[1], up, vertices[first].xyz);
        vertices[first].texCoord[1] = 1.0f;
        vertices[first].color.packed = color;
        vertices[first].texCoord[0] = coordinate;
        VectorMA(ent->endpos, y * ent->radius[0], right, vertices[first + 1].xyz);
        VectorMA(vertices[first + 1].xyz, x * ent->radius[0], up, vertices[first + 1].xyz);
        vertices[first + 1].texCoord[1] = 0.0f;
        vertices[first + 1].color.packed = color;
        vertices[first + 1].texCoord[0] = coordinate;
        coordinate += coordStep;
        float nextX = x * cosine - y * sine;
        float nextY = y * cosine + x * sine;
        x = nextX;
        y = nextY;
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + first);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + first + 1);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + first + 3);
        tess.indexCount += 3;
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + first + 3);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + first + 2);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + first);
        tess.indexCount += 3;
    }
    VectorCopy(vertices[0].xyz, vertices[first].xyz);
    vertices[first].texCoord[0] = 1.0f;
    vertices[first].texCoord[1] = 1.0f;
    vertices[first].color.packed = color;
    VectorCopy(vertices[1].xyz, vertices[first + 1].xyz);
    vertices[first + 1].texCoord[0] = 1.0f;
    vertices[first + 1].texCoord[1] = 0.0f;
    vertices[first + 1].color.packed = color;
    tess.vertexCount += segments * 2 + 2;
}

// Line and rail geometry.
// Retail 10040580: frame vectors precede overflow; endpoint positions follow it.
static void RB_AddLine(const float *start, const float *end, float width,
    unsigned int color, float s0, float t0, float s1, float t1)
{
    const float *viewOrigin = backEnd.viewParms->origin;
    float from[3], to[3], tangent[3], direction[3], normal[3], offset[3];
    VectorSubtract(start, viewOrigin, from);
    VectorSubtract(end, viewOrigin, to);
    Vec3Cross(from, to, tangent);
    Vec3Normalize(tangent);
    VectorScale(tangent, width, offset);
    VectorSubtract(end, start, direction);
    Vec3Normalize(direction);
    Vec3Cross(tangent, direction, normal);
    RB_CheckOverflow(4, 6);
    GfxVertex *vertices = (GfxVertex *)tess.vertexData + tess.vertexCount;
    for (int c = 0; c < 3; ++c)
        vertices[0].xyzw[c] = offset[c] + start[c];
    for (int c = 0; c < 3; ++c)
        vertices[1].xyzw[c] = start[c] - offset[c];
    for (int c = 0; c < 3; ++c)
        vertices[2].xyzw[c] = offset[c] + end[c];
    for (int c = 0; c < 3; ++c)
        vertices[3].xyzw[c] = end[c] - offset[c];
    for (int corner = 0; corner < 4; ++corner)
        vertices[corner].xyzw[3] = 1.0f;
    VectorCopy(normal, vertices[0].normal);
    VectorCopy(normal, vertices[1].normal);
    VectorCopy(normal, vertices[2].normal);
    VectorCopy(normal, vertices[3].normal);
    VectorCopy(direction, vertices[0].binormal);
    VectorCopy(direction, vertices[1].binormal);
    VectorCopy(direction, vertices[2].binormal);
    VectorCopy(direction, vertices[3].binormal);
    VectorCopy(tangent, vertices[0].tangent);
    VectorCopy(tangent, vertices[1].tangent);
    VectorCopy(tangent, vertices[2].tangent);
    VectorCopy(tangent, vertices[3].tangent);
    Vector2Set(vertices[0].texCoord, s0, t0);
    Vector2Set(vertices[1].texCoord, s1, t0);
    Vector2Set(vertices[2].texCoord, s0, t1);
    Vector2Set(vertices[3].texCoord, s1, t1);
    for (int corner = 0; corner < 4; ++corner)
        vertices[corner].color.packed = color;
    int base = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)base;
    tess.indices[tess.indexCount + 1] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 2] = (unsigned short)(base + 2);
    tess.indices[tess.indexCount + 3] = (unsigned short)(base + 2);
    tess.indices[tess.indexCount + 4] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 5] = (unsigned short)(base + 3);
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

// Retail 10040920: frame vectors precede overflow; endpoint positions follow it.
static void RB_AddLineDx7(const float *start, const float *end, float width,
    unsigned int color, float s0, float t0, float s1, float t1)
{
    const float *viewOrigin = backEnd.viewParms->origin;
    float from[3], to[3], tangent[3], direction[3], normal[3], offset[3];
    VectorSubtract(start, viewOrigin, from);
    VectorSubtract(end, viewOrigin, to);
    Vec3Cross(from, to, tangent);
    Vec3Normalize(tangent);
    VectorScale(tangent, width, offset);
    VectorSubtract(end, start, direction);
    Vec3Normalize(direction);
    Vec3Cross(tangent, direction, normal);
    RB_CheckOverflow(4, 6);
    GfxVertexDx7 *vertices = (GfxVertexDx7 *)tess.vertexData + tess.vertexCount;
    for (int c = 0; c < 3; ++c)
        vertices[0].xyz[c] = offset[c] + start[c];
    for (int c = 0; c < 3; ++c)
        vertices[1].xyz[c] = start[c] - offset[c];
    for (int c = 0; c < 3; ++c)
        vertices[2].xyz[c] = offset[c] + end[c];
    for (int c = 0; c < 3; ++c)
        vertices[3].xyz[c] = end[c] - offset[c];
    VectorCopy(normal, vertices[0].normal);
    VectorCopy(normal, vertices[1].normal);
    VectorCopy(normal, vertices[2].normal);
    VectorCopy(normal, vertices[3].normal);
    Vector2Set(vertices[0].texCoord, s0, t0);
    Vector2Set(vertices[1].texCoord, s1, t0);
    Vector2Set(vertices[2].texCoord, s0, t1);
    Vector2Set(vertices[3].texCoord, s1, t1);
    for (int corner = 0; corner < 4; ++corner)
        vertices[corner].color.packed = color;
    int base = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)base;
    tess.indices[tess.indexCount + 1] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 2] = (unsigned short)(base + 2);
    tess.indices[tess.indexCount + 3] = (unsigned short)(base + 2);
    tess.indices[tess.indexCount + 4] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 5] = (unsigned short)(base + 3);
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

// Retail 10040c00: rail width is the dvar; longitudinal UV is length/256.
void RB_TessRailCore(const GfxEntity *ent)
{
    const float *origin = ent->origin;
    const float *endpos = ent->endpos;
    float x = endpos[0] - origin[0];
    float y = endpos[1] - origin[1];
    float z = endpos[2] - origin[2];
    float length = (float)sqrt(z * z + y * y + x * x);
    GfxColor rgba;
    rgba.array[2] = ent->materialRGBA[0];
    rgba.array[1] = ent->materialRGBA[1];
    rgba.array[0] = ent->materialRGBA[2];
    rgba.array[3] = ent->materialRGBA[3];
    unsigned int color = rgba.packed;
    if (r_rendererInUse->current.integer == 2)
        RB_AddLineDx7(origin, endpos, r_railCoreWidth->current.value,
            color, 0.0f, 0.0f, 1.0f, length * 0.00390625f);
    else
        RB_AddLine(origin, endpos, r_railCoreWidth->current.value,
            color, 0.0f, 0.0f, 1.0f, length * 0.00390625f);
}

// CoD4 name; Retail 10040ca0 uses Z,Y,X accumulation order.
static void RB_Vec3DirWorldToView(const float *in, float *out)
{
    const D3DMATRIX *view = &backEnd.viewParms->viewMatrix;
    vec3_t matrix[3];
    VectorSet(matrix[0], view->m[0][0], view->m[0][1], view->m[0][2]);
    VectorSet(matrix[1], view->m[1][0], view->m[1][1], view->m[1][2]);
    VectorSet(matrix[2], view->m[2][0], view->m[2][1], view->m[2][2]);
    MatrixTransformVector(in, matrix, out);
}

// CoD4 name; Retail 10040d40 tests signed components, not fabs.
static void RB_CreateParticleCloud2dAxis(const GfxEntity *ent, const float *viewUp, float *axis)
{
    if (viewUp[0] < 0.001f && viewUp[1] < 0.001f)
    {
        Vector2Set(axis, ent->radius[0], 0.0f);
        Vector2Set(axis + 2, 0.0f, ent->radius[1]);
        return;
    }
    float up[2] = { viewUp[1], viewUp[0] * -1.0f };
    axis[0] = up[0];
    axis[1] = up[1];
    Vector2Set(axis + 2, viewUp[0], viewUp[1]);
    float length = Vec2Length(axis);
    float inverseLength = 1.0f / length;
    float scale = inverseLength * ent->radius[0];
    axis[0] *= scale;
    axis[1] *= scale;
    if (length < ent->radius[0])
    {
        inverseLength *= ent->radius[0];
        axis[2] *= inverseLength;
        axis[3] *= inverseLength;
    }
}

// Private name unconfirmed; Retail 10040df0 publishes axis49 and RGBA48.
static void RB_SetParticleCloudConstants(const GfxEntity *ent)
{
    float axis[4];
    bool degenerate = (ent->radius[0] == ent->radius[1]
        || RB_ParticleCloudOriginsMatch(ent->origin, ent->endpos));
    if (degenerate)
    {
        axis[0] = ent->radius[0];
        *(volatile float *)&axis[1] = 0.0f;
        *(volatile float *)&axis[2] = 0.0f;
        *(volatile float *)&axis[3] = ent->radius[1];
    }
    else
    {
        const float *endpos = ent->endpos;
        const float *origin = ent->origin;
        float worldUp[3], scaledWorldUp[3], viewUp[3];
        VectorSubtract(endpos, origin, worldUp);
        Vec3Normalize(worldUp);
        VectorScale(worldUp, ent->radius[1], scaledWorldUp);
        RB_Vec3DirWorldToView(scaledWorldUp, viewUp);
        RB_CreateParticleCloud2dAxis(ent, viewUp, axis);
    }
    RB_SetCodeConstantVec4(177, axis);
    const float oneOver255 = 0.003921568859368563f; // Retail float at1019bd54.
    float color[4];
    color[0] = ent->materialRGBA[0] * oneOver255;
    color[1] = ent->materialRGBA[1] * oneOver255;
    color[2] = ent->materialRGBA[2] * oneOver255;
    color[3] = ent->materialRGBA[3] * oneOver255;
    RB_SetCodeConstantVec4(176, color);
}

// Retail 10040f30/245: PC does not add the reference's DX7 early return.
void RB_TessParticleCloud(const GfxEntity *ent)
{
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessParticleCloud( %s ) ---\n", tess.material->info.name));
    GfxDrawPrimArgs args;
    args.u.buf.baseVertex = 0;
    args.u.buf.baseIndex = 0;
    args.firstVertexFromBase = 0;
    args.vertexCount = 4096;
    args.primCount = 2048;
    RB_SetParticleCloudConstants(ent);
    if (dxState.indexBuffer != dx.particleCloudIndexBuffer)
        RB_ChangeIndices(dx.particleCloudIndexBuffer);
    IDirect3DVertexBuffer9 *buffer = dx.particleCloudVertexBuffer;
    if (dxState.streams[0].vb != buffer || dxState.streams[0].offset != 0
        || dxState.streams[0].stride != 20)
        RB_ChangeStreamSource(0, buffer, 0, 20);
    RB_DrawTechnique(2, &args);
}

// Retail 10041030: entity radius0 and the same signed frame atlas as sprites.
void RB_TessLine(const GfxEntity *ent)
{
    GfxColor rgba;
    rgba.array[2] = ent->materialRGBA[0];
    rgba.array[1] = ent->materialRGBA[1];
    rgba.array[0] = ent->materialRGBA[2];
    rgba.array[3] = ent->materialRGBA[3];
    unsigned int color = rgba.packed;
    float uv[4];
    RB_GetEntityAtlasCoords(ent, uv);
    if (r_rendererInUse->current.integer == 2)
        RB_AddLineDx7(ent->origin, ent->endpos, ent->radius[0], color, uv[0], uv[1], uv[2], uv[3]);
    else
        RB_AddLine(ent->origin, ent->endpos, ent->radius[0], color, uv[0], uv[1], uv[2], uv[3]);
}

// Retail 100410b0: physical case-block order differs from the entity enum.
void RB_TessEntity(const GfxEntity *ent)
{
    switch (ent->reType)
    {
    case 4: RB_TessSprite(ent); break;
    case 7: RB_TessOrientedQuad(ent); break;
    case 5: RB_TessRailCore(ent); break;
    case 8: RB_TessLine(ent); break;
    case 9:
        if (r_rendererInUse->current.integer == 2)
            RB_TessCylinderDx7(ent);
        else
            RB_TessCylinder(ent);
        break;
    case 6: RB_TessParticleCloud(ent); break;
    }
}

// Retail 10041130: the surface argument is unused; the live backend entity owns it.
void RB_TessBackEndEntity(const surfaceType_t *surfType)
{
    RB_TessEntity((const GfxEntity *)backEnd.currentEntity);
}

static void RB_TessXModelSkinnedCached(const GfxModelSkinnedSurface *surface)
{
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessXModelSkinnedCached( %s ) ---\n", tess.material->info.name));
    const XSurface *xsurf = RB_GetModelSurfaceXSurface(&surface->surf.xsurf);
    int stride = r_rendererInUse->current.integer == 2 ? 36 : 64;
    GfxDrawPrimArgs args;
    args.u.buf.baseIndex = 0;
    args.firstVertexFromBase = 0;
    args.u.buf.baseVertex = surface->skinnedCachedOffset / stride;
    args.vertexCount = xsurf->vertCount;
    args.primCount = xsurf->triCount;
    if (dxState.indexBuffer != XSurfaceGetIndexBuffer(xsurf))
        RB_ChangeIndices(XSurfaceGetIndexBuffer(xsurf));
    IDirect3DVertexBuffer9 *buffer = backEndData->skinnedCacheVb->buffer;
    if (dxState.streams[0].vb != buffer || dxState.streams[0].offset != 0
        || dxState.streams[0].stride != stride)
        RB_ChangeStreamSource(0, buffer, 0, stride);
    RB_DrawTechnique(0, &args);
}

static void RB_TessXModelSkinnedUncached(const GfxModelSkinnedSurface *surface)
{
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessXModelSkinnedUncached( %s ) ---\n", tess.material->info.name));
    const XSurface *xsurf = RB_GetModelSurfaceXSurface(&surface->surf.xsurf);
    int vertCount = xsurf->vertCount;
    int indexCount = xsurf->triCount * 3;
    if (tess.vertexCount + vertCount > 5450 || tess.indexCount + indexCount > 0x100000)
        RB_TessOverflow();
    if (tess.indexCount & 1)
        RB_TessOverflow();
    unsigned int baseVertex = tess.vertexCount;
    if (r_rendererInUse->current.integer == 2)
        Com_Memcpy(tess.vertexData + (unsigned short)baseVertex * 36,
            surface->skinnedVert.variant, vertCount * 36);
    else
        Com_Memcpy(tess.vertexData + (unsigned short)baseVertex * 64,
            surface->skinnedVert.variant, vertCount * 64);
    tess.vertexCount += vertCount;
    XSurfaceGetTris(xsurf, tess.indices + tess.indexCount, (short)baseVertex);
    tess.indexCount += indexCount;
}

// Retail 10041390/38: cache eligibility is the signed offset, not renderer type.
void RB_TessXModelSkinned(const surfaceType_t *surfType)
{
    const GfxModelSkinnedSurface *surface = (const GfxModelSkinnedSurface *)surfType;
    if (surface->skinnedCachedOffset >= 0)
        RB_TessXModelSkinnedCached(surface);
    else
        RB_TessXModelSkinnedUncached(surface);
}

// Retail 100413c0: bind buffers, push the bone matrix, draw and restore.
void RB_TessXModelRigid(const surfaceType_t *surfType)
{
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessXModelRigid( %s ) ---\n", tess.material->info.name));
    const GfxModelRigidSurface *surface = (const GfxModelRigidSurface *)surfType;
    const XSurface *xsurf = RB_GetModelSurfaceXSurface(&surface->surf.xsurf);
    GfxDrawPrimArgs args;
    args.u.buf.baseIndex = 0;
    args.u.buf.baseVertex = 0;
    args.firstVertexFromBase = 0;
    args.vertexCount = xsurf->vertCount;
    args.primCount = xsurf->triCount;
    if (dxState.indexBuffer != XSurfaceGetIndexBuffer(xsurf))
        RB_ChangeIndices(XSurfaceGetIndexBuffer(xsurf));
    IDirect3DVertexBuffer9 *vb = xsurf->surfRigid.vb;
    int stride = r_rendererInUse->current.integer == 2 ? 36 : 64;
    if (dxState.streams[0].vb != vb || dxState.streams[0].offset != 0
        || dxState.streams[0].stride != stride)
        RB_ChangeStreamSource(0, vb, 0, stride);
    RB_PushMatrixStack();
    RB_SetWorldMatrixFromBoneAxis(surface, backEnd.currentEntity);
    RB_DrawTechnique(0, &args);
    RB_PopMatrixStack();
}

// Retail 10041510: capture signed triangle count, publish counts before copying.
void RB_TessStaticModelCached(const surfaceType_t *surfType)
{
    const GfxStaticModelCachedSurface *surface = (const GfxStaticModelCachedSurface *)surfType;
    int indexCount = RB_GetModelSurfaceXSurface(&surface->surf.xsurf)->triCount * 3;
    RB_CheckOptimizedIndexOverflow(indexCount);
    tess.optimizedVertexSource = 2;
    tess.firstOptimizedVertex = 0;
    tess.optimizedVertexCount = 0x10000;
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessStaticModelCached( %s ) ---\n", tess.material->info.name));
    unsigned short *out = tess.secondaryIndices + tess.optimizedIndexCount;
    tess.optimizedIndexCount += indexCount;
    const byte *in = (const byte *)dx.smodelCacheIndices + surface->surface->baseVertIndex * 12;
    Com_Memcpy(out, in, indexCount * 2);
}

// Retail 100415f0: ordinary tess data is retained; optimized indices own these counts.
void RB_TessTriangles(const surfaceType_t *surfType)
{
    const srfTriangles_t *triangles = (const srfTriangles_t *)surfType;
    if (tess.optimizedIndexCount && (tess.firstOptimizedVertex != triangles->firstVertex
        || tess.optimizedVertexCount != triangles->vertexCount))
        RB_TessOverflow();
    RB_CheckOptimizedIndexOverflow(triangles->indexCount);
    tess.optimizedVertexSource = 1;
    Com_Memcpy(tess.secondaryIndices + tess.optimizedIndexCount,
        triangles->indices, triangles->indexCount * 2);
    tess.optimizedIndexCount += triangles->indexCount;
    tess.firstOptimizedVertex = triangles->firstVertex;
    tess.optimizedVertexCount = triangles->vertexCount;
}
