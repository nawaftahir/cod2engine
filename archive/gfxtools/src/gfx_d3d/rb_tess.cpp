// PC surface tessellation; the command table is owned by rb_backend.
#include "r_local.h"
#include "com_math.h"
#include "r_xsurface.h"
#include "gfx.h"
#include "rb_tess.h"
#include "r_tess_dispatch.h"
#include "r_entity.h"
#include <stddef.h>
#include <string.h>
void RB_EndSurface();
extern "C" void Com_Memcpy(void *out, const void *in, int count);
extern DxGlobals dx;
extern const dvar_t *r_logFile;
char *va(const char *format, ...);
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
void Vec3RotateTranspose(const vec3_t in, const vec3_t matrix[3], vec3_t out);
int VecNCompareCustomEpsilon(const float *v0, const float *v1, float epsilon, int coordCount);
GfxCodeMatrix *RB_GetActiveWorldMatrix();
float Vec3Normalize(float *vector);
void MakeNormalVectors(const vec3_t forward, vec3_t right, vec3_t up);
extern const dvar_t *r_railCoreWidth;
// Private name unconfirmed; Retail 1003eea0/123, called only by RB_TessXModelRigid.
static void RB_SetWorldMatrixFromBoneAxis(const GfxModelRigidSurface *modelSurf, const GfxEntity *re)
{
	float (*matrix)[4] = (float (*)[4])RB_GetActiveWorldMatrix();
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
	assertFail( "RB_TessBad called" );
}

// Retail 1003ef30: declaration1, world vertices, then triangle-fan indices.
void RB_TessPoly(const surfaceType_t *surfType)
{
	const srfPoly_t *poly = (const srfPoly_t *)surfType;
	RB_SetTessDeclType(VERTDECL_WORLD);
	RB_CheckOverflow(poly->vertCount, (poly->vertCount - 2) * 3);
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		for (int vertIndex = 0; vertIndex < poly->vertCount; ++vertIndex)
		{
			VectorCopy(poly->verts[vertIndex].xyz, ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + vertIndex].xyz);
			((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + vertIndex].color = poly->verts[vertIndex].color;
			Vector2Copy(poly->verts[vertIndex].texCoord, ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + vertIndex].texCoord);
			Vector2Copy(poly->verts[vertIndex].lmapCoord, ((GfxWorldVertexDx7 *)tess.vertexData)[tess.vertexCount + vertIndex].lmapCoord);
		}
	}
	else
	{
		memcpy((GfxWorldVertex *)tess.vertexData + tess.vertexCount, poly->verts, poly->vertCount * sizeof(GfxWorldVertex));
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

// Sprite geometry and projection.
// Retail 1003f120: corner sums/differences precede the origin addition.
static void RB_AddQuadStamp(const float *origin, const float *left, const float *up,
    unsigned int color, float s0, float t0, float s1, float t1)
{
    RB_CheckOverflow(4, 6);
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
    RB_CheckOverflow(4, 6);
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
static void RB_GetEntityAtlasCoords(const GfxEntity *re, float *texCoords)
{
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






// Retail 1003f6c0: lifted origin, BGRA color and optional camera-plane rotation.
static void RB_BuildSprite(const GfxEntity *re, const float *worldRadius)
{
	float origin[3];
	float left[3], up[3];
	float sine, cosine;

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






// Name unconfirmed; Retail out-of-line copy 1003f8b0/48, inlined by radius projection helpers.
static void RB_TransformPointClipW(const float *point, float *screenW)
{
	const D3DMATRIX *viewProjMat;

	assert( screenW );

	viewProjMat = &backEnd.viewParms->viewProjectionMatrix;
	assert( viewProjMat );
	*screenW = point[2] * viewProjMat->m[2][3] + point[1] * viewProjMat->m[1][3] + point[0] * viewProjMat->m[0][3] + viewProjMat->m[3][3];
}



// Name unconfirmed; Retail out-of-line copy 1003f8e0/66, inlined by RB_WorldRadiusToScreen.
static void RB_TransformPointClipXY(const float *point, float *screenXy)
{
	const D3DMATRIX *viewProjMat;

	viewProjMat = &backEnd.viewParms->viewProjectionMatrix;
	assert( viewProjMat );
	float x = viewProjMat->m[2][0] * point[2];
	x += viewProjMat->m[1][0] * point[1];
	screenXy[0] = x + viewProjMat->m[0][0] * point[0] + viewProjMat->m[3][0];
	float y = viewProjMat->m[2][1] * point[2];
	y += viewProjMat->m[0][1] * point[0];
	screenXy[1] = y + viewProjMat->m[1][1] * point[1] + viewProjMat->m[3][1];
}

// Retail 1003f930: reject ordered W<=0, while unordered enters the projection.
static bool RB_ScreenRadiusToWorld(const float *origin, float screenHeight, float *worldHeight)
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






	assert( invViewProjMat );
	up[0] = screenHeight * invViewProjMat->m[1][0];
	up[1] = screenHeight * invViewProjMat->m[1][1];
	up[2] = screenHeight * invViewProjMat->m[1][2];
	{ float dist = up[1] * backEnd.viewParms->axis[2][1]; dist += up[2] * backEnd.viewParms->axis[2][2]; dist += up[0] * backEnd.viewParms->axis[2][0]; *worldHeight = dist * w; }

	sanityFloat( *worldHeight > 0, *worldHeight );
	return true;
}



static bool RB_WorldRadiusToScreen(const float *origin, const float *worldRadius, float *screenRadius)
{
	float w;
	float point[3];
	float xy[2];
	float invW;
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




	sanityFloat( screenRadius[0] > 0, screenRadius[0] );
	sanityFloat( screenRadius[1] > 0, screenRadius[1] );
	return true;
}



// Name unconfirmed; Retail out-of-line copy 1003fab0/48, inlined by RB_TessSprite.
static void RB_TessScreenSprite(const GfxEntity *re)
{
	float radius[2];

	assert( re );
	assertFloat( re->radius[1] > 0, re->radius[1] );

	if (!RB_ScreenRadiusToWorld(re->origin, re->radius[1], &radius[1]))
		return;
	radius[0] = radius[1];
	RB_BuildSprite(re, radius);
}





// Retail 1003fae0: NaN minimum size skips the ordered-positive clamp path.
static void RB_TessWorldSprite(const GfxEntity *re)
{
	float radius[2];
	float screenRadius[2];
	float scale;

	assert( re );
	assertFloat( re->radius[0] > 0, re->radius[0] );
	assertFloat( re->radius[1] > 0, re->radius[1] );

	Vector2Copy(re->radius, radius);
	if (re->minScreenRadius > 0.0f)
	{
		if (!RB_WorldRadiusToScreen(re->origin, re->radius, screenRadius))
			return;



		assertFloat( screenRadius[1] > 0, screenRadius[1] );
		if (screenRadius[1] < re->minScreenRadius)
		{
			scale = re->minScreenRadius / screenRadius[1];
			Vec2Scale(re->radius, scale, radius);
		}
	}
	RB_BuildSprite(re, radius);
}



// Retail 1003fb50: screen-space sprites use one projected radius for both axes.
static void RB_TessSprite(const GfxEntity *re)
{
	assert( re );

	if (re->renderFxFlags & 0x2000)
		RB_TessScreenSprite(re);
	else
		RB_TessWorldSprite(re);
}

// Retail 1003fba0: oriented quads use entity axis0, without sprite size/lift flags.
static void RB_TessOrientedQuad(const GfxEntity *ent)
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
static void RB_TessRailCore(const GfxEntity *ent)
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
	const D3DMATRIX *d3dViewMat;
	vec3_t matrix[3];

	d3dViewMat = &backEnd.viewParms->viewMatrix;
	assert( d3dViewMat );
	VectorSet(matrix[0], d3dViewMat->m[0][0], d3dViewMat->m[0][1], d3dViewMat->m[0][2]);
	VectorSet(matrix[1], d3dViewMat->m[1][0], d3dViewMat->m[1][1], d3dViewMat->m[1][2]);
	VectorSet(matrix[2], d3dViewMat->m[2][0], d3dViewMat->m[2][1], d3dViewMat->m[2][2]);
	Vec3RotateTranspose(in, matrix, out);
}




// CoD4 name; Retail 10040d40 tests signed components, not fabs.
static void RB_CreateParticleCloud2dAxis(const GfxEntity *re, const float *viewUp, float (*viewAxis)[2])
{
	float viewAxisLength;
	float invLength;

	assert( re );

	if (viewUp[0] < EQUAL_EPSILON && viewUp[1] < EQUAL_EPSILON)
	{
		Vector2Set(viewAxis[0], re->radius[0], 0.0f);
		Vector2Set(viewAxis[1], 0.0f, re->radius[1]);


		return;
	}

	float up[2] = { viewUp[1], viewUp[0] * -1.0f };
	viewAxis[0][0] = up[0];
	viewAxis[0][1] = up[1];
	Vector2Set(viewAxis[1], viewUp[0], viewUp[1]);
	viewAxisLength = Vec2Length(viewAxis[0]);



	assertFloat( viewAxisLength > 0, viewAxisLength );
	assert( fabs( viewAxisLength - Vec2Length( viewAxis[1] ) ) < EQUAL_EPSILON );
	invLength = 1.0f / viewAxisLength;
	Vec2Scale(viewAxis[0], invLength * re->radius[0], viewAxis[0]);
	if (viewAxisLength < re->radius[0])
		Vec2Scale(viewAxis[1], invLength * re->radius[0], viewAxis[1]);
}









// Private name unconfirmed; Retail 10040df0 publishes axis49 and RGBA48.
static void RB_SetParticleCloudConstants(const GfxEntity *re)
{
	float viewAxis[2][2];
	float color[4];
	float worldUp[3], scaledWorldUp[3], viewUp[3];

	assert( re );

	bool isPoint = re->radius[0] == re->radius[1] || VecNCompareCustomEpsilon(re->origin, re->endpos, EQUAL_EPSILON, 3);
	if (isPoint)
	{
		Vector2Set(viewAxis[0], re->radius[0], 0.0f);
		Vector2Set(viewAxis[1], 0.0f, re->radius[1]);
	}
	else
	{
		VectorSubtract(re->endpos, re->origin, worldUp);
		Vec3Normalize(worldUp);
		VectorScale(worldUp, re->radius[1], scaledWorldUp);
		RB_Vec3DirWorldToView(scaledWorldUp, viewUp);
		RB_CreateParticleCloud2dAxis(re, viewUp, viewAxis);
	}
	RB_SetCodeConstantVec4(177, viewAxis[0]);

	color[0] = re->materialRGBA[0] * (1.0f / 255.0f);
	color[1] = re->materialRGBA[1] * (1.0f / 255.0f);
	color[2] = re->materialRGBA[2] * (1.0f / 255.0f);
	color[3] = re->materialRGBA[3] * (1.0f / 255.0f);
	RB_SetCodeConstantVec4(176, color);
}

// Retail 10040f30/245: PC does not add the reference's DX7 early return.
void RB_TessParticleCloud(const GfxEntity *re)
{
	GfxDrawPrimArgs args;

	RB_EndTessSurface();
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

// Retail 10041030: entity radius0 and the same signed frame atlas as sprites.
static void RB_TessLine(const GfxEntity *ent)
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
void RB_TessEntity(const GfxEntity *re)
{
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






		assertFail( va( "unhandled case - %i", re->reType ) );
		break;
	}
}





// Retail 10041130: the surface argument is unused; the live backend entity owns it.
void RB_TessBackEndEntity(const surfaceType_t *surfType)
{
	assert( backEnd.currentEntity );
	RB_TessEntity((const GfxEntity *)backEnd.currentEntity);
}





















































static void RB_TessXModelSkinnedCached(const GfxModelSkinnedSurface *modelSurf)
{
	const XSurface *xsurf;
	IDirect3DIndexBuffer9 *ib;
	GfxDrawPrimArgs args;
	int stride;

	RB_EndTessSurface();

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







	assert( ib );
	if (dxState.indexBuffer != ib)
		RB_ChangeIndices(ib);
	RB_SetStreamSource(0, backEndData->skinnedCacheVb->buffer, 0, stride);
	RB_DrawTechnique(VERTDECL_GENERIC, &args); /* stand-in: dead statements set c2 state for the next fn */ (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf; (void)modelSurf;
}














void RB_TessXModelSkinnedUncached(const GfxModelSkinnedSurface *modelSurf)
{
	const XSurface *xsurf;
	int vertCount;
	int indexCount;
	int baseVertex;

	assert( modelSurf );

	xsurf = modelSurf->surf.xsurf;
	assert( xsurf );

	assert( modelSurf->skinnedCachedOffset < 0 );
	assert( modelSurf->skinnedVert.variant != NULL );

	xsurf = modelSurf->surf.xsurf;
	vertCount = XSurfaceGetNumVerts(xsurf);
	indexCount = XSurfaceGetNumTris(xsurf) * 3;
	RB_CheckOverflow(vertCount, indexCount);

	if (tess.indexCount & 1)
		RB_TessOverflow();
	baseVertex = tess.vertexCount;
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		Com_Memcpy((GfxVertexDx7 *)tess.vertexData + (unsigned short)baseVertex, modelSurf->skinnedVert.variant, vertCount * sizeof(GfxVertexDx7));
	else
		Com_Memcpy((GfxVertex *)tess.vertexData + (unsigned short)baseVertex, modelSurf->skinnedVert.variant, vertCount * sizeof(GfxVertex));
	tess.vertexCount += vertCount;
	XSurfaceGetTris(xsurf, &tess.indices[tess.indexCount], baseVertex);
	tess.indexCount += indexCount;
}




























// Retail 10041390/38: cache eligibility is the signed offset, not renderer type.
void RB_TessXModelSkinned(const surfaceType_t *surfType)
{
	const GfxModelSkinnedSurface *modelSurf = (const GfxModelSkinnedSurface *)surfType;
	assert( modelSurf );
	if (modelSurf->skinnedCachedOffset >= 0)
		RB_TessXModelSkinnedCached(modelSurf);
	else
		RB_TessXModelSkinnedUncached(modelSurf);
}





























// Retail 100413c0: bind buffers, push the bone matrix, draw and restore.
void RB_TessXModelRigid(const surfaceType_t *surfType)
{
	const GfxModelRigidSurface *modelSurf;
	const XSurface *xsurf;
	const XRigidSurface *surfRigid;
	IDirect3DIndexBuffer9 *ib;
	IDirect3DVertexBuffer9 *vb;
	GfxDrawPrimArgs args;

	RB_EndTessSurface();

	assert( backEnd.currentEntity );

	modelSurf = (const GfxModelRigidSurface *)surfType;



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
	vb = XSurfaceGetRigidVertexBuffer(surfRigid);
	assert( vb );
	RB_SetStreamSource(0, vb, 0, r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? sizeof(GfxVertexDx7) : sizeof(GfxVertex));

	RB_PushMatrixStack();
	RB_SetWorldMatrixFromBoneAxis(modelSurf, (const GfxEntity *)backEnd.currentEntity);
	RB_DrawTechnique(VERTDECL_GENERIC, &args);
	RB_PopMatrixStack();
}















































































































// Retail 10041510: capture signed triangle count, publish counts before copying.
// Retail 100415f0: ordinary tess data is retained; optimized indices own these counts.
void RB_TessTriangles(const surfaceType_t *surfType)
{
	const srfTriangles_t *tri = (const srfTriangles_t *)surfType;

	if (tess.optimizedIndexCount && (tess.firstOptimizedVertex != tri->firstVertex || tess.optimizedVertexCount != tri->vertexCount))
		RB_TessOverflow();
	RB_CheckOptimizedOverflow(tri->indexCount);
	assert( tess.optimizedVertexSource == OPT_VERTS_NONE || tess.optimizedVertexSource == OPT_VERTS_WORLD );

	assert( (tess.optimizedVertexSource == OPT_VERTS_NONE) == !tess.optimizedIndexCount );
	tess.optimizedVertexSource = OPT_VERTS_WORLD;
	Com_Memcpy(&tess.secondaryIndices[tess.optimizedIndexCount], tri->indices, tri->indexCount * 2);
	tess.optimizedIndexCount += tri->indexCount;






	assert( tess.optimizedVertexSource != OPT_VERTS_NONE );
	tess.firstOptimizedVertex = tri->firstVertex;
	tess.optimizedVertexCount = tri->vertexCount;
}
