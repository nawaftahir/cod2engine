#include "r_local.h"

#include "universal/com_math.h"
#ifdef GFX_TOOLS
#include "r_xsurface.h"
#endif
#include "gfx.h"
#include "rb_tess.h"
#include "r_tess_dispatch.h"
#include "r_entity.h"
#include <stddef.h>
#include <string.h>

#ifndef GFX_TOOLS
void RB_EndSurface();
void RB_TessOverflow();
void RB_CheckOverflow(int vertexCount, int indexCount);
void RB_SetCodeConstantVec4(int constant, const float *value);
#endif
extern "C" void Com_Memcpy(void *out, const void *in, int count);

extern DxGlobals dx;

extern const dvar_t *r_logFile;

extern "C" char *va(const char *format, ...);
void RB_LogPrint(const char *text);

extern __declspec(align(128)) DxState dxState;

extern __declspec(align(128)) r_backEndGlobals_t backEnd;

void RB_ChangeIndices(IDirect3DIndexBuffer9 *buffer);
void RB_ChangeStreamSource(int stream, IDirect3DVertexBuffer9 *buffer, int offset, int stride);
void RB_PushMatrixStack();
void RB_PopMatrixStack();
void RB_ChangedWorldMatrix(float scale);
void RB_DrawTechnique(int declaration, const GfxDrawPrimArgs *args);

extern GfxBackEndData *backEndData;

void XSurfaceGetTris(const XSurface *surface, r_index_t *out, short offset);

#include <math.h>
#include "r_names.h"
#include "r_material.h"
#include "rb_state.h"

int XSurfaceGetNumVerts(const XSurface *surface);
int XSurfaceGetNumTris(const XSurface *surface);
GfxCodeMatrix *RB_GetActiveWorldMatrix();
extern "C" float Vec3Normalize(float *vector);
extern "C" void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up);

extern const dvar_t *r_railCoreWidth;

#ifndef GFX_TOOLS
// original name unknown
#pragma optimize("p", on)

static int RB_ParticleCloudOriginsMatch(const float *a, const float *b)
{
    for (int index = 0; index < 3; ++index)
    {
        if ((a[index] - b[index]) * (a[index] - b[index]) > EQUAL_EPSILON * EQUAL_EPSILON)
            return 0;
    }
    return 1;
}

#pragma optimize("p", off)

inline IDirect3DIndexBuffer9 *XSurfaceGetIndexBuffer(const XSurface *surface) // original name unknown
{
	return surface->indexBuffer;
}

// original name unknown
inline const XSurface *RB_GetModelSurfaceXSurface(XSurface *const *xsurf)
{
	return *xsurf;
}

inline void RB_EndTessSurface()
{
	if (tess.indexCount || tess.optimizedIndexCount)
		RB_EndSurface();
}

inline void RB_SetTessDeclType(int declType)
{
	if (tess.declType != declType)
	{
		RB_EndTessSurface();
		tess.declType = declType;
	}
}

inline void RB_CheckOptimizedOverflow(int indexCount)
{
	if (tess.optimizedIndexCount + indexCount > 0x100000)
		RB_TessOverflow();
}
#endif

// original name unknown

static void RB_SetWorldMatrixFromBoneAxis(const GfxModelRigidSurface *modelSurf, const GfxEntity *re)
{
#ifndef GFX_TOOLS
    float (*matrix)[4] = backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m;
#else
	float (*matrix)[4] = (float (*)[4])RB_GetActiveWorldMatrix();
#endif
	matrix[0][0] = modelSurf->boneAxis[0][0];
	matrix[0][1] = modelSurf->boneAxis[0][1];
	matrix[0][2] = modelSurf->boneAxis[0][2];
	matrix[0][3] = 0.0f;
	matrix[1][0] = modelSurf->boneAxis[1][0];
	matrix[1][1] = modelSurf->boneAxis[1][1];
	matrix[1][2] = modelSurf->boneAxis[1][2];
	matrix[1][3] = 0.0f;
	matrix[2][0] = modelSurf->boneAxis[2][0];
	matrix[2][1] = modelSurf->boneAxis[2][1];
	matrix[2][2] = modelSurf->boneAxis[2][2];
	matrix[2][3] = 0.0f;
	matrix[3][0] = modelSurf->boneAxis[3][0];
	matrix[3][1] = modelSurf->boneAxis[3][1];
	matrix[3][2] = modelSurf->boneAxis[3][2];
	matrix[3][3] = 1.0f;
	RB_ChangedWorldMatrix(re->scale);
}

void RB_TessBad(const surfaceType_t *surfType)
{
#line 63
	assertFail( "RB_TessBad called" );
}

void RB_TessPoly(const surfaceType_t *surfType)
{
	const srfPoly_t *poly = (const srfPoly_t *)surfType;
#ifndef GFX_TOOLS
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
#else
	RB_SetTessDeclType(VERTDECL_WORLD);
	RB_CheckOverflow(poly->vertCount, (poly->vertCount - 2) * 3);
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
#endif
	{
#ifndef GFX_TOOLS
        int vertIndex = 0;
        if (poly->vertCount > 0)
        {
            int byteOffset = 0;
            do
#else
		for (int vertIndex = 0; vertIndex < poly->vertCount; ++vertIndex)
#endif
		{
#ifndef GFX_TOOLS
                VectorCopy(((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->xyz,
                    ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].xyz);
                ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].color
                    = ((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->color;
                Vector2Copy(((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->texCoord,
                    ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].texCoord);
                Vector2Copy(((const GfxWorldVertex *)((const byte *)poly->verts + byteOffset))->lmapCoord,
                    ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].lmapCoord);
                ++vertIndex;
                byteOffset += sizeof(GfxWorldVertex);
            }
            while (vertIndex < poly->vertCount);
#else
			VectorCopy(poly->verts[vertIndex].xyz, ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].xyz);
			((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].color = poly->verts[vertIndex].color;
			Vector2Copy(poly->verts[vertIndex].texCoord, ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].texCoord);
			Vector2Copy(poly->verts[vertIndex].lmapCoord, ((GfxWorldVertexDx7 *)tess.verts)[tess.vertexCount + vertIndex].lmapCoord);
#endif
		}
	}
	else
	{
		memcpy((GfxWorldVertex *)tess.verts + tess.vertexCount, poly->verts, poly->vertCount * sizeof(GfxWorldVertex));
	}
	int triCount = poly->vertCount - 2;
	for (int triIndex = 0; triIndex < triCount; ++triIndex)
	{
		tess.indices[tess.indexCount] = (unsigned short)tess.vertexCount;
		tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + triIndex + 1);
		tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + triIndex + 2);
		tess.indexCount += 3;
	}
	tess.vertexCount += poly->vertCount;
}

static void RB_AddQuadStamp(const float *origin, const float *left, const float *up,
    unsigned int nativeColor, float s0, float t0, float s1, float t1)
{
#ifndef GFX_TOOLS
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
#else
    RB_CheckOverflow(4, 6);
#endif
    int base = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)base;
    tess.indices[tess.indexCount + 1] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 2] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 3] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 4] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 5] = (unsigned short)(base + 2);
    GfxVertex *vertices = (GfxVertex *)tess.verts + (unsigned short)base;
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
        vertices[corner].color.packed = nativeColor;
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

static void RB_AddQuadStampDx7(const float *origin, const float *left, const float *up,
    unsigned int nativeColor, float s0, float t0, float s1, float t1)
{
#ifndef GFX_TOOLS
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
#else
    RB_CheckOverflow(4, 6);
#endif
    int base = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)base;
    tess.indices[tess.indexCount + 1] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 2] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 3] = (unsigned short)(base + 3);
    tess.indices[tess.indexCount + 4] = (unsigned short)(base + 1);
    tess.indices[tess.indexCount + 5] = (unsigned short)(base + 2);
    GfxVertexDx7 *vertices = (GfxVertexDx7 *)tess.verts + (unsigned short)base;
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
        vertices[corner].color.packed = nativeColor;
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

static void RB_GetEntityAtlasCoords(const GfxEntity *re, float *texCoords) // original name unknown
{
#line 261
	assert( re );

	const Material *material = Material_FromHandle(re->customMaterial);
	assert( material );

	int subimageCount = material->info.textureAtlasColumnCount * material->info.textureAtlasRowCount;
	assertInt( material->info.textureAtlasColumnCount > 0, material->info.textureAtlasColumnCount );
	assertInt( material->info.textureAtlasRowCount > 0, material->info.textureAtlasRowCount );
	assert( subimageCount == material->info.textureAtlasColumnCount * material->info.textureAtlasRowCount );
	if (subimageCount == 1)
	{
		texCoords[0] = 0.0f;
		texCoords[1] = 0.0f;
		texCoords[2] = 1.0f;
		texCoords[3] = 1.0f;
	}
	else
	{

		assertFloat( re->materialSubimageIndex >= 0, re->materialSubimageIndex );
		assertFloat( re->materialSubimageIndex < subimageCount, re->materialSubimageIndex );

		int colIndex = re->materialSubimageIndex % material->info.textureAtlasColumnCount;
		float deltaS = 1.0f / material->info.textureAtlasColumnCount;
		float deltaT = 1.0f / material->info.textureAtlasRowCount;
		texCoords[0] = colIndex * deltaS;
		texCoords[1] = (re->materialSubimageIndex / material->info.textureAtlasColumnCount) * deltaT;
		texCoords[2] = texCoords[0] + deltaS;
		texCoords[3] = texCoords[1] + deltaT;
	}

	sanityFloat( texCoords[0] >= 0.0f && texCoords[0] <= 1.0f, texCoords[0] );
	sanityFloat( texCoords[1] >= 0.0f && texCoords[1] <= 1.0f, texCoords[1] );
	sanityFloat( texCoords[2] >= 0.0f && texCoords[2] <= 1.0f, texCoords[2] );
	sanityFloat( texCoords[3] >= 0.0f && texCoords[3] <= 1.0f, texCoords[3] );
}

static void RB_BuildSprite(const GfxEntity *re, const float *worldRadius)
{
	float origin[3];
	float left[3], up[3];
	float sine, cosine;

#line 310
	assert( re );
	assertFloat( worldRadius[0] > 0, worldRadius[0] );
	assertFloat( worldRadius[1] > 0, worldRadius[1] );
	assert( backEnd.viewParms );
	assertMsg( Vec3IsNormalized( backEnd.viewParms->axis[1] ), va( "%g %g %g", backEnd.viewParms->axis[1][0], backEnd.viewParms->axis[1][1], backEnd.viewParms->axis[1][2] ) );
	assertMsg( Vec3IsNormalized( backEnd.viewParms->axis[2] ), va( "%g %g %g", backEnd.viewParms->axis[2][0], backEnd.viewParms->axis[2][1], backEnd.viewParms->axis[2][2] ) );

	VectorCopy(re->origin, origin);
	if (re->renderFxFlags & 0x1000)
		origin[2] += worldRadius[1];
	if (re->rotation == 0.0f)
	{
		VectorScale(backEnd.viewParms->axis[1], worldRadius[0], left);
		VectorScale(backEnd.viewParms->axis[2], worldRadius[1], up);
	}
	else
	{
		FastSinCos((re->rotation * 0.017453292f), &sine, &cosine);
		float scale = cosine * worldRadius[0];
		VectorScale(backEnd.viewParms->axis[1], scale, left);
		VectorMA(left, -(sine * worldRadius[0]), backEnd.viewParms->axis[2], left);
		VectorScale(backEnd.viewParms->axis[2], cosine * worldRadius[1], up);
		VectorMA(up, sine * worldRadius[1], backEnd.viewParms->axis[1], up);
	}
	GfxColor rgba;
	rgba.array[2] = re->materialRGBA[0];
	rgba.array[1] = re->materialRGBA[1];
	rgba.array[0] = re->materialRGBA[2];
	rgba.array[3] = re->materialRGBA[3];
	unsigned int color = rgba.packed;
	float uv[4];
	RB_GetEntityAtlasCoords(re, uv);
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		RB_AddQuadStampDx7(origin, left, up, color, uv[0], uv[1], uv[2], uv[3]);
	else
		RB_AddQuadStamp(origin, left, up, color, uv[0], uv[1], uv[2], uv[3]);
}
// original name unknown

#ifndef GFX_TOOLS
inline void RB_TransformPointClipW(const float *point, float *screenW)
#else
TOOLS_STATIC void RB_TransformPointClipW(const float *point, float *screenW)
#endif
{
	const D3DMATRIX *viewProjMat;

#line 358
	assert( screenW );

	viewProjMat = &backEnd.viewParms->viewProjectionMatrix;
	assert( viewProjMat );
	*screenW = point[2] * viewProjMat->m[2][3] + point[1] * viewProjMat->m[1][3] + point[0] * viewProjMat->m[0][3] + viewProjMat->m[3][3];
}
// original name unknown

#ifndef GFX_TOOLS
inline void RB_TransformPointClipXY(const float *point, float *screenXy)
#else
TOOLS_STATIC void RB_TransformPointClipXY(const float *point, float *screenXy)
#endif
{
	const D3DMATRIX *viewProjMat;

	viewProjMat = &backEnd.viewParms->viewProjectionMatrix;
#line 373
	assert( viewProjMat );
	float x = viewProjMat->m[2][0] * point[2];
	x += viewProjMat->m[1][0] * point[1];
	screenXy[0] = x + viewProjMat->m[0][0] * point[0] + viewProjMat->m[3][0];
	float y = viewProjMat->m[2][1] * point[2];
	y += viewProjMat->m[0][1] * point[0];
	screenXy[1] = y + viewProjMat->m[1][1] * point[1] + viewProjMat->m[3][1];
}

static bool RB_ScreenRadiusToWorld(const float *origin, float screenHeight, float *worldHeight) // original name unknown
{
	const D3DMATRIX *invViewProjMat;
	float w;
	float up[3];

	assertFloat( screenHeight > 0, screenHeight );
	assert( worldHeight );
	assert( backEnd.viewParms );
	assertMsg( Vec3IsNormalized( backEnd.viewParms->axis[2] ), va( "%g %g %g", backEnd.viewParms->axis[2][0], backEnd.viewParms->axis[2][1], backEnd.viewParms->axis[2][2] ) );

	RB_TransformPointClipW(origin, &w);
	if (w <= 0.0f)
		return false;

	screenHeight *= 2.0f;
	invViewProjMat = &backEnd.viewParms->inverseViewProjectionMatrix;

#line 405
	assert( invViewProjMat );
	up[0] = screenHeight * invViewProjMat->m[1][0];
	up[1] = screenHeight * invViewProjMat->m[1][1];
	up[2] = screenHeight * invViewProjMat->m[1][2];
	float dist = up[1] * backEnd.viewParms->axis[2][1];
	dist += up[2] * backEnd.viewParms->axis[2][2];
	dist += up[0] * backEnd.viewParms->axis[2][0];
	*worldHeight = dist * w;

#line 411
	sanityFloat( *worldHeight > 0, *worldHeight );
	return true;
}

static bool RB_WorldRadiusToScreen(const float *origin, const float *worldRadius, float *screenRadius) // original name unknown
{
	float w;
	float point[3];
	float xy[2];
	float invW;
#line 423
	assertFloat( worldRadius[0] > 0, worldRadius[0] );
	assertFloat( worldRadius[1] > 0, worldRadius[1] );
	assert( backEnd.viewParms );
	assertMsg( Vec3IsNormalized( backEnd.viewParms->axis[1] ), va( "%g %g %g", backEnd.viewParms->axis[1][0], backEnd.viewParms->axis[1][1], backEnd.viewParms->axis[1][2] ) );
	assertMsg( Vec3IsNormalized( backEnd.viewParms->axis[2] ), va( "%g %g %g", backEnd.viewParms->axis[2][0], backEnd.viewParms->axis[2][1], backEnd.viewParms->axis[2][2] ) );

	RB_TransformPointClipW(origin, &w);
	if (w <= 0.0f)
		return false;
	VectorMA(backEnd.viewParms->origin, -worldRadius[0], backEnd.viewParms->axis[1], point);
	VectorMA(point, worldRadius[1], backEnd.viewParms->axis[2], point);
	RB_TransformPointClipXY(point, xy);
	invW = 1.0f / w;
	xy[0] *= invW;
	xy[1] *= invW;
	screenRadius[0] = xy[0] * 0.5f;
	screenRadius[1] = xy[1] * 0.5f;

#line 445
	sanityFloat( screenRadius[0] > 0, screenRadius[0] );
	sanityFloat( screenRadius[1] > 0, screenRadius[1] );
	return true;
}
// original name unknown

#ifndef GFX_TOOLS
inline void RB_TessScreenSprite(const GfxEntity *re)
#else
TOOLS_STATIC void RB_TessScreenSprite(const GfxEntity *re)
#endif
{
	float radius[2];

#line 457
	assert( re );
	assertFloat( re->radius[1] > 0, re->radius[1] );

	if (!RB_ScreenRadiusToWorld(re->origin, re->radius[1], &radius[1]))
		return;
	radius[0] = radius[1];
	RB_BuildSprite(re, radius);
}

static void RB_TessWorldSprite(const GfxEntity *re) // original name unknown
{
#ifndef GFX_TOOLS
    const float *entRadius = re->radius;
    float radius[2] = {entRadius[0], entRadius[1]};
#else
	float radius[2];
	float screenRadius[2];
	float scale;

#line 477
	assert( re );
	assertFloat( re->radius[0] > 0, re->radius[0] );
	assertFloat( re->radius[1] > 0, re->radius[1] );

	Vector2Copy(re->radius, radius);
#endif
	if (re->minScreenRadius > 0.0f)
	{
#ifndef GFX_TOOLS
        float screenRadius[2];
        if (!RB_WorldRadiusToScreen(re->origin, entRadius, screenRadius))
#else
		if (!RB_WorldRadiusToScreen(re->origin, re->radius, screenRadius))
#endif
			return;

#line 489
		assertFloat( screenRadius[1] > 0, screenRadius[1] );
		if (screenRadius[1] < re->minScreenRadius)
		{
#ifndef GFX_TOOLS
            float scale = re->minScreenRadius / screenRadius[1];
            radius[0] = scale * entRadius[0];
            radius[1] = scale * entRadius[1];
#else
			scale = re->minScreenRadius / screenRadius[1];
			Vec2Scale(re->radius, scale, radius);
#endif
		}
	}
	RB_BuildSprite(re, radius);
}

TOOLS_STATIC void RB_TessSprite(const GfxEntity *re) // original name unknown
{
#line 504
	assert( re );

	if (re->renderFxFlags & 0x2000)
		RB_TessScreenSprite(re);
	else
		RB_TessWorldSprite(re);
}

TOOLS_STATIC void RB_TessOrientedQuad(const GfxEntity *ent) // original name unknown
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

static void RB_TessCylinder(const GfxEntity *ent) // original name unknown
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
    GfxVertex *vertices = (GfxVertex *)tess.verts + tess.vertexCount;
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

static void RB_TessCylinderDx7(const GfxEntity *ent) // original name unknown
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
    GfxVertexDx7 *vertices = (GfxVertexDx7 *)tess.verts + tess.vertexCount;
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

static void RB_AddLine(const float *start, const float *end, float width,
    unsigned int nativeColor, float s0, float t0, float s1, float t1)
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
    GfxVertex *vertices = (GfxVertex *)tess.verts + tess.vertexCount;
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
        vertices[corner].color.packed = nativeColor;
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

static void RB_AddLineDx7(const float *start, const float *end, float width,
    unsigned int nativeColor, float s0, float t0, float s1, float t1)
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
    GfxVertexDx7 *vertices = (GfxVertexDx7 *)tess.verts + tess.vertexCount;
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
        vertices[corner].color.packed = nativeColor;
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

TOOLS_STATIC void RB_TessRailCore(const GfxEntity *ent) // original name unknown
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

static void RB_Vec3DirWorldToView(const float *in, float *out)
{
	const D3DMATRIX *d3dViewMat;
	vec3_t matrix[3];

	d3dViewMat = &backEnd.viewParms->viewMatrix;
#line 952
	assert( d3dViewMat );
	VectorSet(matrix[0], d3dViewMat->m[0][0], d3dViewMat->m[0][1], d3dViewMat->m[0][2]);
	VectorSet(matrix[1], d3dViewMat->m[1][0], d3dViewMat->m[1][1], d3dViewMat->m[1][2]);
	VectorSet(matrix[2], d3dViewMat->m[2][0], d3dViewMat->m[2][1], d3dViewMat->m[2][2]);
#ifndef GFX_TOOLS
    MatrixTransformVector(in, matrix, out);
#else
	Vec3RotateTranspose(in, matrix, out);
#endif
}

#ifndef GFX_TOOLS
static void RB_CreateParticleCloud2dAxis(const GfxEntity *re, const float *viewUp, float *viewAxis)
#else
static void RB_CreateParticleCloud2dAxis(const GfxEntity *re, const float *viewUp, float (*viewAxis)[2])
#endif
{
#ifdef GFX_TOOLS
	float viewAxisLength;
	float invLength;
#endif

#line 968
	assert( re );

	if (viewUp[0] < EQUAL_EPSILON && viewUp[1] < EQUAL_EPSILON)
	{
#ifndef GFX_TOOLS
        Vector2Set(viewAxis, re->radius[0], 0.0f);
        Vector2Set(viewAxis + 2, 0.0f, re->radius[1]);
#else
		Vector2Set(viewAxis[0], re->radius[0], 0.0f);
		Vector2Set(viewAxis[1], 0.0f, re->radius[1]);
#endif

		return;
	}

	float up[2] = { viewUp[1], viewUp[0] * -1.0f };
#ifndef GFX_TOOLS
    viewAxis[0] = up[0];
    viewAxis[1] = up[1];
    Vector2Set(viewAxis + 2, viewUp[0], viewUp[1]);
    float viewAxisLength = Vec2Length(viewAxis);
#else
	viewAxis[0][0] = up[0];
	viewAxis[0][1] = up[1];
	Vector2Set(viewAxis[1], viewUp[0], viewUp[1]);
	viewAxisLength = Vec2Length(viewAxis[0]);
#endif

#line 987
	assertFloat( viewAxisLength > 0, viewAxisLength );
	assert( fabs( viewAxisLength - Vec2Length( viewAxis[1] ) ) < EQUAL_EPSILON );
#ifndef GFX_TOOLS
    float inverseLength = 1.0f / viewAxisLength;
    float scale = inverseLength * re->radius[0];
    viewAxis[0] *= scale;
    viewAxis[1] *= scale;
#else
	invLength = 1.0f / viewAxisLength;
	Vec2Scale(viewAxis[0], invLength * re->radius[0], viewAxis[0]);
#endif
	if (viewAxisLength < re->radius[0])
#ifndef GFX_TOOLS
    {
        inverseLength *= re->radius[0];
        viewAxis[2] *= inverseLength;
        viewAxis[3] *= inverseLength;
#else
		Vec2Scale(viewAxis[1], invLength * re->radius[0], viewAxis[1]);
#endif
}
#ifndef GFX_TOOLS
}
#endif
// original name unknown

static void RB_SetParticleCloudConstants(const GfxEntity *re)
{
#ifndef GFX_TOOLS
    float viewAxis[4];
    bool degenerate = (re->radius[0] == re->radius[1]
        || RB_ParticleCloudOriginsMatch(re->origin, re->endpos));
    if (degenerate)
    {
        viewAxis[0] = re->radius[0];
        *(volatile float *)&viewAxis[1] = 0.0f;
        *(volatile float *)&viewAxis[2] = 0.0f;
        *(volatile float *)&viewAxis[3] = re->radius[1];
    }
    else
    {
        const float *endpos = re->endpos;
        const float *origin = re->origin;
#else
	float viewAxis[2][2];
	float color[4];
#endif
	float worldUp[3], scaledWorldUp[3], viewUp[3];

#line 1010
	assert( re );

#ifndef GFX_TOOLS
        VectorSubtract(endpos, origin, worldUp);
#else
	bool isPoint = re->radius[0] == re->radius[1] || VecNCompareCustomEpsilon(re->origin, re->endpos, EQUAL_EPSILON, 3);
	if (isPoint)
	{
		Vector2Set(viewAxis[0], re->radius[0], 0.0f);
		Vector2Set(viewAxis[1], 0.0f, re->radius[1]);
	}
	else
	{
		VectorSubtract(re->endpos, re->origin, worldUp);
#endif
		Vec3Normalize(worldUp);
		VectorScale(worldUp, re->radius[1], scaledWorldUp);
		RB_Vec3DirWorldToView(scaledWorldUp, viewUp);
		RB_CreateParticleCloud2dAxis(re, viewUp, viewAxis);
	}
#ifndef GFX_TOOLS
    RB_SetCodeConstantVec4(177, viewAxis);
    const float oneOver255 = 0.003921568859368563f;
    float color[4];
    color[0] = re->materialRGBA[0] * oneOver255;
    color[1] = re->materialRGBA[1] * oneOver255;
    color[2] = re->materialRGBA[2] * oneOver255;
    color[3] = re->materialRGBA[3] * oneOver255;
#else
	RB_SetCodeConstantVec4(177, viewAxis[0]);
	color[0] = re->materialRGBA[0] * (1.0f / 255.0f);
	color[1] = re->materialRGBA[1] * (1.0f / 255.0f);
	color[2] = re->materialRGBA[2] * (1.0f / 255.0f);
	color[3] = re->materialRGBA[3] * (1.0f / 255.0f);
#endif
	RB_SetCodeConstantVec4(176, color);
}

void RB_TessParticleCloud(const GfxEntity *re)
{
	GfxDrawPrimArgs args;

	RB_EndTessSurface();
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("--- RB_TessParticleCloud( %s ) ---\n", tess.material->info.name));
#endif
	args.u.buf.baseVertex = 0;
	args.u.buf.baseIndex = 0;
	args.firstVertexFromBase = 0;
	args.vertexCount = 4096;
	args.primCount = 2048;
	RB_SetParticleCloudConstants(re);
	if (dxState.indexBuffer != dx.particleCloudIndexBuffer)
		RB_ChangeIndices(dx.particleCloudIndexBuffer);
	RB_SetStreamSource(0, dx.particleCloudVertexBuffer, 0, 20);
	RB_DrawTechnique(2, &args);
}

TOOLS_STATIC void RB_TessLine(const GfxEntity *ent) // original name unknown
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

void RB_TessEntity(const GfxEntity *re)
{
#line 1113
	assert( re );

	switch (re->reType)
	{
	case RT_SPRITE:
		RB_TessSprite(re);
		break;
	case RT_ORIENTED_QUAD:
		RB_TessOrientedQuad(re);
		break;
	case RT_RAIL_CORE:
		RB_TessRailCore(re);
		break;
	case RT_LINE:
		RB_TessLine(re);
		break;
	case RT_CYLINDER:
		if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
			RB_TessCylinderDx7(re);
		else
			RB_TessCylinder(re);
		break;
	case RT_PARTICLE_CLOUD:
		RB_TessParticleCloud(re);
		break;
	default:

#line 1145
		assertFail( va( "unhandled case - %i", re->reType ) );
		break;
	}
}

void RB_TessBackEndEntity(const surfaceType_t *surfType)
{
#line 1157
	assert( backEnd.currentEntity );
	RB_TessEntity((const GfxEntity *)backEnd.currentEntity);
}

static void RB_TessXModelSkinnedCached(const GfxModelSkinnedSurface *modelSurf) // original name unknown
{
	const XSurface *xsurf;
	IDirect3DIndexBuffer9 *ib;
	GfxDrawPrimArgs args;
	int stride;

	RB_EndTessSurface();
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("--- RB_TessXModelSkinnedCached( %s ) ---\n", tess.material->info.name));
#endif

#line 1222
	assert( modelSurf );

	xsurf = modelSurf->surf.xsurf;
	assert( xsurf );


	assert( modelSurf->skinnedVert.variant == NULL );

	assert( modelSurf->skinnedCachedOffset >= 0 );
	stride = r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? sizeof(GfxVertexDx7) : sizeof(GfxVertex);
	args.u.buf.baseIndex = 0;
	args.firstVertexFromBase = 0;
	args.u.buf.baseVertex = modelSurf->skinnedCachedOffset / stride;


	assert( xsurf->vertCount );
	args.vertexCount = xsurf->vertCount;
	args.primCount = xsurf->triCount;

	ib = XSurfaceGetIndexBuffer(xsurf);
#line 1249
	assert( ib );
	if (dxState.indexBuffer != ib)
		RB_ChangeIndices(ib);
	RB_SetStreamSource(0, backEndData->skinnedCacheVb->buffer, 0, stride);
	RB_DrawTechnique(VERTDECL_GENERIC, &args);
}

#ifndef GFX_TOOLS
static void RB_TessXModelSkinnedUncached(const GfxModelSkinnedSurface *modelSurf) // original name unknown
#else
void RB_TessXModelSkinnedUncached(const GfxModelSkinnedSurface *modelSurf)
#endif
{
#ifndef GFX_TOOLS
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessXModelSkinnedUncached( %s ) ---\n", tess.material->info.name));
    const XSurface *xsurf = RB_GetModelSurfaceXSurface(&modelSurf->surf.xsurf);
#else
	const XSurface *xsurf;
	int vertCount;
	int indexCount;
	int baseVertex;

#line 1276
	assert( modelSurf );

	xsurf = modelSurf->surf.xsurf;
#endif
#line 1279
	assert( xsurf );

	assert( modelSurf->skinnedCachedOffset < 0 );
	assert( modelSurf->skinnedVert.variant != NULL );

#ifndef GFX_TOOLS
    int vertCount = xsurf->vertCount;
    int indexCount = xsurf->triCount * 3;
    if (tess.vertexCount + vertCount > 5450 || tess.indexCount + indexCount > 0x100000)
        RB_TessOverflow();
#else
	xsurf = modelSurf->surf.xsurf;
	vertCount = XSurfaceGetNumVerts(xsurf);
	indexCount = XSurfaceGetNumTris(xsurf) * 3;
	RB_CheckOverflow(vertCount, indexCount);
#endif

	if (tess.indexCount & 1)
		RB_TessOverflow();
#ifndef GFX_TOOLS
    unsigned int baseVertex = tess.vertexCount;
    if (r_rendererInUse->current.integer == 2)
        Com_Memcpy(tess.verts + (unsigned short)baseVertex * 36,
            modelSurf->skinnedVert.variant, vertCount * 36);
#else
	baseVertex = tess.vertexCount;
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		Com_Memcpy((GfxVertexDx7 *)tess.verts + (unsigned short)baseVertex, modelSurf->skinnedVert.variant, vertCount * sizeof(GfxVertexDx7));
#endif
	else
		Com_Memcpy((GfxVertex *)tess.verts + (unsigned short)baseVertex, modelSurf->skinnedVert.variant, vertCount * sizeof(GfxVertex));
	tess.vertexCount += vertCount;
	XSurfaceGetTris(xsurf, &tess.indices[tess.indexCount], baseVertex);
	tess.indexCount += indexCount;
}

void RB_TessXModelSkinned(const surfaceType_t *surfType)
{
	const GfxModelSkinnedSurface *modelSurf = (const GfxModelSkinnedSurface *)surfType;
#line 1332
	assert( modelSurf );
	if (modelSurf->skinnedCachedOffset >= 0)
		RB_TessXModelSkinnedCached(modelSurf);
	else
		RB_TessXModelSkinnedUncached(modelSurf);
}

void RB_TessXModelRigid(const surfaceType_t *surfType)
{
	const GfxModelRigidSurface *modelSurf;
	const XSurface *xsurf;
	const XRigidSurface *surfRigid;
	IDirect3DIndexBuffer9 *ib;
	IDirect3DVertexBuffer9 *vb;
	GfxDrawPrimArgs args;

	RB_EndTessSurface();
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("--- RB_TessXModelRigid( %s ) ---\n", tess.material->info.name));
#endif

#line 1379
	assert( backEnd.currentEntity );

	modelSurf = (const GfxModelRigidSurface *)surfType;
#line 1385
	assert( modelSurf );
	xsurf = modelSurf->surf.xsurf;
	assert( xsurf );
	surfRigid = &xsurf->surfRigid;

	args.u.buf.baseIndex = 0;
	args.u.buf.baseVertex = 0;
	args.firstVertexFromBase = 0;
	args.vertexCount = xsurf->vertCount;
	args.primCount = xsurf->triCount;

	ib = XSurfaceGetIndexBuffer(xsurf);

	assert( ib );
	if (dxState.indexBuffer != ib)
		RB_ChangeIndices(ib);
#ifdef GFX_TOOLS
	vb = XSurfaceGetRigidVertexBuffer(surfRigid);
#else
	vb = surfRigid->vb;
#endif
#line 1402
	assert( vb );
	RB_SetStreamSource(0, vb, 0, r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? sizeof(GfxVertexDx7) : sizeof(GfxVertex));

	RB_PushMatrixStack();
	RB_SetWorldMatrixFromBoneAxis(modelSurf, (const GfxEntity *)backEnd.currentEntity);
	RB_DrawTechnique(VERTDECL_GENERIC, &args);
	RB_PopMatrixStack();
}
#ifndef GFX_TOOLS
void RB_TessStaticModelCached(const surfaceType_t *surfType)
{
    const GfxStaticModelCachedSurface *surface = (const GfxStaticModelCachedSurface *)surfType;
    int indexCount = surface->surf.xsurf->triCount * 3;
    RB_CheckOptimizedOverflow(indexCount);
    tess.optimizedVertexSource = OPT_VERTS_SMC;
    tess.firstOptimizedVertex = 0;
    tess.optimizedVertexCount = 0x10000;
    if (r_logFile->current.integer)
        RB_LogPrint(va("--- RB_TessStaticModelCached( %s ) ---\n", tess.material->info.name));
    unsigned short *out = tess.optimizedIndices + tess.optimizedIndexCount;
    tess.optimizedIndexCount += indexCount;
    const byte *in = (const byte *)dx.smodelCacheIndices + surface->surface->baseVertIndex * 12;
    Com_Memcpy(out, in, indexCount * 2);
}
#endif

void RB_TessTriangles(const surfaceType_t *surfType)
{
	const srfTriangles_t *tri = (const srfTriangles_t *)surfType;

	if (tess.optimizedIndexCount && (tess.firstOptimizedVertex != tri->firstVertex || tess.optimizedVertexCount != tri->vertexCount))
		RB_TessOverflow();
	RB_CheckOptimizedOverflow(tri->indexCount);
#line 1530
	assert( tess.optimizedVertexSource == OPT_VERTS_NONE || tess.optimizedVertexSource == OPT_VERTS_WORLD );

	assert( (tess.optimizedVertexSource == OPT_VERTS_NONE) == !tess.optimizedIndexCount );
	tess.optimizedVertexSource = OPT_VERTS_WORLD;
	Com_Memcpy(&tess.optimizedIndices[tess.optimizedIndexCount], tri->indices, tri->indexCount * 2);
	tess.optimizedIndexCount += tri->indexCount;
#line 1542
	assert( tess.optimizedVertexSource != OPT_VERTS_NONE );
	tess.firstOptimizedVertex = tri->firstVertex;
	tess.optimizedVertexCount = tri->vertexCount;
}

int marker_rb_tess;
