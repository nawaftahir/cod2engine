#include "r_local.h"
#ifdef GFX_TOOLS
#include "com_math.h"
#else
#include "universal/com_math.h"
#endif
#include "rb_shade.h"
#include <math.h>
#ifndef GFX_TOOLS
#include <dxerr9.h>
#pragma intrinsic(sin)
#endif

extern const dvar_t *r_drawPrimFloor, *r_drawPrimCap;
#ifdef GFX_TOOLS
#define RB_LogPrint(text)
#endif
void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w);
const char *RB_LogTechniqueType(int techType);
void R_EnterCriticalSection(int index);
void R_LeaveCriticalSection(int index);

static const float s_lightGridLookupMatrix[4][4] = {
	{ 0.816496551f, -0.408248276f, -0.408248276f, 0.0f },
	{ 0.0f, 0.707106769f, -0.707106769f, 0.0f },
	{ 0.577350259f, 0.577350259f, 0.577350259f, 0.0f },
	{ 0.0f, 0.0f, 0.0f, 1.0f }
};

static const float debugShaderConsts[5][4] = {
	{ 0, 0, 0, 0 }, { 0, 0, 0, 1 }, { 1, 0, 0, 0 }, { 0, 1, 0, 0 }, { 0, 0, 1, 0 }
};

static const GfxStateOverride overrideEnableRenormalize = { { -1, -1 }, { DXS0_RENORMALIZE, 0 } };

static const DWORD s_fvfForVertDeclType[] = {
	D3DFVF_XYZ | D3DFVF_NORMAL | D3DFVF_DIFFUSE | D3DFVF_TEX1,
	D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX2,
	D3DFVF_XYZ | D3DFVF_TEX1,
#ifndef GFX_TOOLS
	D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1
#endif
};

#ifndef GFX_TOOLS
inline IDirect3DVertexBuffer9 *RB_GetSModelCacheVb() // original name unknown
{
	return dx.smodelCacheVb;
}

inline int RB_GetSModelCacheVertexSize() // original name unknown
{
	return r_rendererInUse->current.integer == 2 ? 24 : 64;
}

inline void RB_SetCodeConstantVec3(int constant, const float *value)
{
	backEnd.codeConsts[constant - 128][0] = value[0];
	backEnd.codeConsts[constant - 128][1] = value[1];
	backEnd.codeConsts[constant - 128][2] = value[2];
	backEnd.codeConsts[constant - 128][3] = 0.0f;
}

#define CONST_SRC_FIRST_MATRIX 0xbb
#define RB_SetCodeConstantFromArgs(constant, x, y, z, w) RB_SetCodeConstant((constant) - 128, x, y, z, w)

inline void R_CheckVertexDataOverflow(int bytes)
{
	if (dx.dynamicVertexBuffer->used + bytes > dx.dynamicVertexBuffer->total)
		dx.dynamicVertexBuffer->used = 0;
}

inline void RB_SetStateBits(const int *stateBits) // original name unknown
{
	if (stateBits[0] != dxState.refStateBits[0])
	{
		RB_ChangeState_0(stateBits[0]);
		dxState.refStateBits[0] = stateBits[0];
	}
	if (stateBits[1] != dxState.refStateBits[1])
	{
		RB_ChangeState_1(stateBits[1]);
		dxState.refStateBits[1] = stateBits[1];
	}
}

inline void RB_SetGenTexCoords(int samplerIndex, byte genTexCoords) // original name unknown
{
	if (dxState.genTexCoords[samplerIndex] != genTexCoords || genTexCoords == 2)
		RB_ChangeGenTexCoords(samplerIndex, genTexCoords);
}

inline void RB_SetColorStageState(int stageIndex, int bits) // original name unknown
{
	if (dxState.refColorStageBits[stageIndex] != bits)
	{
		dxState.refColorStageBits[stageIndex] = bits;
		RB_ChangeColorStageState(stageIndex, bits);
	}
}

inline void RB_SetAlphaStageState(int stageIndex, int bits) // original name unknown
{
	if (dxState.refAlphaStageBits[stageIndex] != bits)
	{
		dxState.refAlphaStageBits[stageIndex] = bits;
		RB_ChangeAlphaStageState(stageIndex, bits);
	}
}

extern const dvar_t *r_drawPrimFloor, *r_drawPrimCap;
#include "rb_state.h"

void RB_ChangePixelShader(IDirect3DPixelShader9 *shader) // original name unknown
{
	if (dxState.pixelShader != shader)
	{
#line 128
		R_DX_CALL(dx.device->SetPixelShader( shader ));
		dxState.pixelShader = shader;
	}
}

void RB_ChangeVertexShader(IDirect3DVertexShader9 *shader) // original name unknown
{
	if (dxState.vertexShader != shader)
	{
		R_DX_CALL(dx.device->SetVertexShader( shader ));
		dxState.vertexShader = shader;
	}
}

void RB_ChangeVertexDeclaration(IDirect3DVertexDeclaration9 *decl) // original name unknown
{
	if (dxState.vertexDecl != decl)
	{
		R_DX_CALL(dx.device->SetVertexDeclaration( decl ));
		dxState.vertexDecl = decl;
		dxState.fvf = 0;
	}
}

void RB_SetFVF(DWORD fvf) // original name unknown
{
	if (!dxState.vertexDecl && dxState.fvf == fvf)
		return;
	R_DX_CALL(dx.device->SetFVF( fvf ));
	dxState.fvf = fvf;
	dxState.vertexDecl = NULL;
}
#endif

TOOLS_STATIC void RB_DrawIndexedPrimitive(const GfxDrawPrimArgs *args) // original name unknown
{
#line 71
	assert( !backEnd.viewportIsDirty );

	if (!backEnd.projection2D)
	{
		if (args->primCount < r_drawPrimFloor->current.integer)
			return;
		if (r_drawPrimCap->current.integer && args->primCount > r_drawPrimCap->current.integer)
			return;
	}

#line 94
	R_DX_CALL(dx.device->DrawIndexedPrimitive( D3DPT_TRIANGLELIST, args->u.buf.baseVertex, args->firstVertexFromBase, args->vertexCount, args->u.buf.baseIndex, args->primCount ));
}

int RB_SetIndexData(const unsigned short *indices, int indexCount)
{
	int indexDataSize = indexCount * 2;
	IDirect3DIndexBuffer9 *dxIb;
	void *bufferData;
	HRESULT hr;
	DWORD lockFlags;
	int baseIndex;
#line 143
	assertInt( indexDataSize <= dx.dynamicIndexBuffer->total, indexDataSize );

	if (dx.dynamicIndexBuffer->used + indexDataSize > dx.dynamicIndexBuffer->total)
		dx.dynamicIndexBuffer->used = 0;
	if (dx.dynamicIndexBuffer->used == 0)
		dx.dynamicIndexBuffer = dx.dynamicIndexBufferPool;

	baseIndex = (unsigned int)dx.dynamicIndexBuffer->used >> 1;
	dxIb = dx.dynamicIndexBuffer->buffer;

#line 163
	assert( dxIb );

	lockFlags = dx.dynamicIndexBuffer->used ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD;
	hr = dxIb->Lock(dx.dynamicIndexBuffer->used, indexDataSize, &bufferData, lockFlags);
	if (FAILED(hr))
		R_FatalLockError(hr);
	Com_Memcpy(bufferData, indices, indexDataSize);

#line 193
	R_DX_CALL(dxIb->Unlock());

	if (dxState.indexBuffer != dxIb)
		RB_ChangeIndices(dxIb);
	dx.dynamicIndexBuffer->used += indexDataSize;
	return baseIndex;
}

void RB_SetVertexData(unsigned int streamIndex, const void *data, int vertexCount, int stride)
{
	IDirect3DVertexBuffer9 *dxVb;
	void *bufferData;
	int totalSize;
	HRESULT hr;
	DWORD lockFlags;
#line 216
	assert( vertexCount > 0 );
	totalSize = vertexCount * stride;

#line 222
	assertInt( totalSize <= dx.dynamicVertexBuffer->total, totalSize );
	assert( dx.dynamicVertexBuffer->used + totalSize <= dx.dynamicVertexBuffer->total );
	dxVb = dx.dynamicVertexBuffer->buffer;

#line 242
	assert( dxVb );

	lockFlags = dx.dynamicVertexBuffer->used ? D3DLOCK_NOOVERWRITE : D3DLOCK_DISCARD;
	hr = dxVb->Lock(dx.dynamicVertexBuffer->used, totalSize, &bufferData, lockFlags);
	if (FAILED(hr))
		R_FatalLockError(hr);

#line 255
	assert( bufferData );
	Com_Memcpy(bufferData, data, totalSize);

#line 265
	R_DX_CALL(dxVb->Unlock());

	RB_SetStreamSource(streamIndex, dxVb, dx.dynamicVertexBuffer->used, stride);
	dx.dynamicVertexBuffer->used += totalSize;
}

TOOLS_STATIC void RB_ApplyImageOverride(const dvar_t *overrideDvar, GfxImage **image, byte *samplerState) // original name unknown
{
	if (overrideDvar->current.integer == 0)
		return;
	if (overrideDvar->current.integer == 1)
	{
		*image = rgp.whiteImage;
		*samplerState = 1;
	}
	else if (overrideDvar->current.integer == 2)
	{
		*image = rgp.blackImage;
		*samplerState = 1;
	}
	else
	{
#line 296
		sanityFail( va("unhandled case %i", overrideDvar->current.integer) );
	}
}

TOOLS_STATIC void RB_ApplyMaterialImageOverride(const MaterialTextureDef *texdef, GfxImage **image, byte *samplerState) // original name unknown
{
#line 304
	assert( image );
	assert( samplerState );
	assert( texdef );

	if ((*image)->mapType != 3)
		return;

	switch (texdef->semantic)
	{
	case 0:
	case 1:
		break;
	case 2:
		RB_ApplyImageOverride(r_colorMap, image, samplerState);
		break;
	case 4:
		RB_ApplyImageOverride(r_specularMap, image, samplerState);
		break;
	case 3:
		if (r_normalMap->current.integer == 1)
		{
			*image = rgp.identityNormalMapImage;
			*samplerState = 1;
			break;
		}

		assertInt( r_normalMap->current.integer == R_NORMAL_OVERRIDE_NONE, r_normalMap->current.integer );
		break;
	case 5:
		RB_UploadWaterTexture(*image, texdef->u.water->map);
		*samplerState = 6;
		break;
	default:
#line 343
		sanityFail( va("unhandled case %i", texdef->semantic) );
		return;
	}
}

static void RB_GetTextureFromCode(int codeTexture, GfxImage **image, byte *samplerState)
{
	int lightIndex;

	switch (codeTexture)
	{
	case 0:
		*image = rgp.blackImage;
		*samplerState = 1;
		break;
	case 1:
		*image = rgp.whiteImage;
		*samplerState = 1;
		break;
	case 2:
		*image = rgp.identityNormalMapImage;
		*samplerState = 1;
		break;
	case 3:
		*image = rgp.specularityImage;
		*samplerState = 0x32;
		break;
	case 4:
		if (!rgp.world || !rgp.world->smodelLightingImage)
			Com_Error(ERR_DROP, "Sampler 'smodelLighting' is only valid in a map.\n");
		*image = rgp.world->smodelLightingImage;
		*samplerState = 0x72;
		break;
	case 5:
	case 6:
		*image = rgp.lightGridWeightsImage[codeTexture - 5];
		*samplerState = 0x32;
		break;
	case 7:
		*image = rgp.lightmapWeightsImage;
		*samplerState = 0x32;
		break;
	case 8:
	case 9:
	case 10:
	case 11:
		if (tess.lmapIndex == 31)
			R_Error(ERR_FATAL, "Material '%s' tried to use a lightmap but doesn't have one set.\n\nThis is usually because a model skin uses a world material type.\nSometimes it is caused by a material switching after a map was\ncompiled to a surface type that uses a lightmap.\n", tess.material->info.name);
		*image = rgp.world->lightmaps[tess.lmapIndex][codeTexture - 8];
		*samplerState = 0x32;
		RB_ApplyImageOverride(r_lightMap, image, samplerState);
		break;
	case 20:
		if (!rgp.world || !rgp.world->outdoorImage)
			R_Error(ERR_DROP, "Tried to use 'sampler.outdoor' when it isn't valid\n");
		*image = rgp.world->outdoorImage;
		*samplerState = 0x32;
		break;
	case 12:
		*image = dx.renderTargets[4].image;
		*samplerState = 0x32;
		break;
	case 19:
		if (sc_enable->current.enabled && (backEnd.currentEntity->reType > RT_LAST_XMODEL || (backEnd.currentEntity->renderFxFlags & 0x100)))
			*image = dx.renderTargets[3].image;
		else
			*image = rgp.whiteImage;
		*samplerState = 0x32;
		break;
	case 13:
		*image = backEnd.currentFeedbackImage;
		*samplerState = 0x32;
		break;
	case 14:
		*image = dx.renderTargets[backEnd.resolvedPostSunTarget].image;
		*samplerState = 0x32;
		break;
	case 15:
		*image = dx.renderTargets[backEnd.resolvedSceneTarget].image;
		*samplerState = 0x32;
		break;
	case 16:
		if (!rgp.world || !rgp.world->skyImage)
			R_Error(ERR_DROP, "Tried to use 'sampler.sky' when it isn't valid\n");
		*image = rgp.world->skyImage;
		*samplerState = rgp.world->skySamplerState;
		break;
	case 17:
	case 18:
		lightIndex = codeTexture - 17;

#line 459
		assert( backEnd.light[lightIndex].def );
		*image = backEnd.light[lightIndex].def->attenuation.image;
		*samplerState = backEnd.light[lightIndex].def->attenuation.samplerState;
		break;
#ifdef GFX_TOOLS
	case 22:
#else
	case 21:
		*image = dx.renderTargets[6].image;
		*samplerState = 0x31;
		break;
	case 23:
#endif
		*image = rgp.waterColorImage;
		*samplerState = 0x32;
		break;
#ifdef GFX_TOOLS
	case 21:
#else
	case 22:
#endif
		*image = rgp.sunHalfAngleImage;
		*samplerState = 0x32;
		break;
	default:
		sanityFail( va("unhandled case %i", codeTexture) );
		*samplerState = 0;
		*image = NULL;
		break;
	}
}

TOOLS_STATIC void RB_GetTextureFromMaterial(const char *name, GfxImage **image, byte *samplerState)
{
	int texIndex;
	const MaterialTextureDef *texdef;

	for (texIndex = 0; texIndex < tess.material->textureCount; ++texIndex)
	{
		texdef = &tess.material->textures[texIndex];
		if (name == texdef->name)
		{
			if (texdef->semantic == 5)
				*image = texdef->u.water->map->image;
			else
				*image = RB_GetTextureImage(texdef);
			*samplerState = texdef->samplerState;
			RB_ApplyMaterialImageOverride(texdef, image, samplerState);
			return;
		}
	}

	sanityFail( va("material '%s' doesn't have a '%s' texture", tess.material->info.name, name) );
}

static void RB_ScaleCodeMatrix(float scale, const float *in, float *out) // original name unknown
{
	for (int row = 0; row < 3; ++row)
	{
		out[row * 4] = scale * in[row * 4];
		out[row * 4 + 1] = scale * in[row * 4 + 1];
		out[row * 4 + 2] = scale * in[row * 4 + 2];
		out[row * 4 + 3] = in[row * 4 + 3];
	}
	out[12] = in[12]; out[13] = in[13]; out[14] = in[14]; out[15] = in[15];
}
static void RB_DeriveOutdoorLookupMatrix(float out[4][4]);

const float *RB_GetCodeMatrix(unsigned int source, int firstRow, int rowCount)
{
#ifdef GFX_TOOLS
	GfxCodeMatrices *activeMatrices = &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
	GfxCodeMatrix *codeMatrix;
	int matrixIndex, transposeIndex, inverseIndex, otherIndex;

#line 546
	assert( activeMatrices->world.valid[0] );
	assert( activeMatrices->view.valid[0] );
	assert( activeMatrices->projection.valid[0] );
	assert( firstRow >= 0 && firstRow <= 3 );
	assert( rowCount >= 1 && rowCount <= 4 - firstRow );

	switch (source & ~3)
	{
	case 188:
		codeMatrix = &activeMatrices->world;
		break;
	case 192:
		codeMatrix = &activeMatrices->view;
		break;
	case 196:
		codeMatrix = &activeMatrices->projection;
		break;
	case 200:
		codeMatrix = &activeMatrices->worldView;
		if (!codeMatrix->valid[0])
		{
			MatrixMultiply44(activeMatrices->world.matrix[0].m, activeMatrices->view.matrix[0].m, codeMatrix->matrix[0].m);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 204:
		codeMatrix = &activeMatrices->viewProjection;
		if (!codeMatrix->valid[0])
		{
			MatrixMultiply44(activeMatrices->view.matrix[0].m, activeMatrices->projection.matrix[0].m, codeMatrix->matrix[0].m);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 208:
		codeMatrix = &activeMatrices->worldViewProjection;
		if (!codeMatrix->valid[0])
		{
			if (!activeMatrices->worldView.valid[0])
			{
				MatrixMultiply44(activeMatrices->world.matrix[0].m, activeMatrices->view.matrix[0].m, activeMatrices->worldView.matrix[0].m);
				activeMatrices->worldView.valid[0] = 1;
			}
			MatrixMultiply44(activeMatrices->worldView.matrix[0].m, activeMatrices->projection.matrix[0].m, codeMatrix->matrix[0].m);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 212:
		codeMatrix = &activeMatrices->normalizedWorld;
		if (!codeMatrix->valid[0])
		{
			RB_ScaleCodeMatrix(1.0f / activeMatrices->worldScale, RB_GetCodeMatrix(188, 0, 4), (float *)&codeMatrix->matrix[0]);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 216:
		codeMatrix = &activeMatrices->normalizedWorldView;
		if (!codeMatrix->valid[0])
		{
			RB_ScaleCodeMatrix(1.0f / activeMatrices->worldScale, RB_GetCodeMatrix(200, 0, 4), (float *)&codeMatrix->matrix[0]);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 220:
		codeMatrix = &activeMatrices->normalizedWorldView;
		if (!codeMatrix->valid[0])
		{
			RB_ScaleCodeMatrix(1.0f / activeMatrices->worldScale, RB_GetCodeMatrix(208, 0, 4), (float *)&codeMatrix->matrix[0]);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 224:
		codeMatrix = &activeMatrices->shadowLookupMatrix;
		if (!codeMatrix->valid[0])
		{
			MatrixMultiply44(activeMatrices->world.matrix[0].m, backEnd.shadowLookupMatrix.m, codeMatrix->matrix[0].m);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 228:
		codeMatrix = &activeMatrices->lightGridLookupMatrix;
		if (!codeMatrix->valid[0])
		{
			const float *worldMatrix = RB_GetCodeMatrix(191, 0, 4);
			MatrixMultiply44((const float (*)[4])worldMatrix, s_lightGridLookupMatrix, codeMatrix->matrix[0].m);
			codeMatrix->valid[0] = 1;
		}
		break;
	case 232:
		codeMatrix = &activeMatrices->worldOutdoorLookup;
		if (!codeMatrix->valid[0])
		{
			RB_DeriveOutdoorLookupMatrix(codeMatrix->matrix[0].m);
			codeMatrix->valid[0] = 1;
		}
		break;
	default:
#line 657
		sanityFail( va("unhandled case %i", source) );
		return NULL;
	}

	matrixIndex = source & 3;
	if (!codeMatrix->valid[matrixIndex])
	{
		transposeIndex = matrixIndex ^ 2;
		if (codeMatrix->valid[transposeIndex])
		{
			MatrixTranspose44(codeMatrix->matrix[transposeIndex].m, codeMatrix->matrix[matrixIndex].m);
		}
		else
		{
			inverseIndex = matrixIndex ^ 1;
			if (codeMatrix->valid[inverseIndex])
			{
				MatrixInverse44((float *)&codeMatrix->matrix[inverseIndex], (float *)&codeMatrix->matrix[matrixIndex]);
			}
			else
			{
				otherIndex = matrixIndex ^ 3;

#line 681
				assert( codeMatrix->valid[otherIndex] );
				MatrixTranspose44(codeMatrix->matrix[matrixIndex ^ 3].m, codeMatrix->matrix[transposeIndex].m);
				codeMatrix->valid[transposeIndex] = 1;
				MatrixInverse44((float *)&codeMatrix->matrix[transposeIndex], (float *)&codeMatrix->matrix[matrixIndex]);
			}
		}
		codeMatrix->valid[matrixIndex] = 1;
	}

	assert( codeMatrix->valid[matrixIndex] );
	return codeMatrix->matrix[matrixIndex].m[firstRow];
#else
	GfxCodeMatrices *stack = &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
	GfxCodeMatrix *matrix;
	switch (source & ~3u)
	{
	case 188: matrix = &stack->world; goto variants;
	case 192: matrix = &stack->view; goto variants;
	case 196: matrix = &stack->projection; goto variants;
	case 200:
		matrix = &stack->worldView;
		if (matrix->valid[0]) goto variants;
		MatrixMultiply44(stack->world.matrix[0].m, stack->view.matrix[0].m, matrix->matrix[0].m);
		break;
	case 204:
		matrix = &stack->viewProjection;
		if (matrix->valid[0]) goto variants;
		MatrixMultiply44(stack->view.matrix[0].m, stack->projection.matrix[0].m, matrix->matrix[0].m);
		break;
	case 208:
		matrix = &stack->worldViewProjection;
		if (matrix->valid[0]) goto variants;
		{
			if (!stack->worldView.valid[0])
			{
				MatrixMultiply44(stack->world.matrix[0].m, stack->view.matrix[0].m, stack->worldView.matrix[0].m);
				stack->worldView.valid[0] = 1;
			}
			MatrixMultiply44(stack->worldView.matrix[0].m, stack->projection.matrix[0].m, matrix->matrix[0].m);
		}
		break;
	case 212:
		matrix = &stack->normalizedWorld;
		if (matrix->valid[0]) goto variants;
		RB_ScaleCodeMatrix(1.0f / stack->worldScale, RB_GetCodeMatrix(188, 0, 4), (float *)&matrix->matrix[0]);
		break;
	
	case 216:
		matrix = &stack->normalizedWorldView;
		if (matrix->valid[0]) goto variants;
		RB_ScaleCodeMatrix(1.0f / stack->worldScale, RB_GetCodeMatrix(200, 0, 4), (float *)&matrix->matrix[0]);
		break;
	case 220:
		matrix = &stack->normalizedWorldView;
		if (matrix->valid[0]) goto variants;
		RB_ScaleCodeMatrix(1.0f / stack->worldScale, RB_GetCodeMatrix(208, 0, 4), (float *)&matrix->matrix[0]);
		break;
	case 224:
		matrix = &stack->shadowLookupMatrix;
		if (matrix->valid[0]) goto variants;
		MatrixMultiply44(stack->world.matrix[0].m, backEnd.shadowLookupMatrix.m, matrix->matrix[0].m);
		break;
	case 228:
		matrix = &stack->lightGridLookupMatrix;
		if (matrix->valid[0]) goto variants;
		MatrixMultiply44((const float (*)[4])RB_GetCodeMatrix(191, 0, 4), s_lightGridLookupMatrix, matrix->matrix[0].m);
		break;
	case 232:
		matrix = &stack->worldOutdoorLookup;
		if (matrix->valid[0]) goto variants;
		RB_DeriveOutdoorLookupMatrix(matrix->matrix[0].m);
		break;
	default: return 0;
	}
	matrix->valid[0] = 1;
variants:
	unsigned int variant = source & 3;
	if (!matrix->valid[variant])
	{
		if (matrix->valid[variant ^ 2])
			MatrixTranspose44(matrix->matrix[variant ^ 2].m, matrix->matrix[variant].m);
		else
		{
			if (matrix->valid[variant ^ 1])
				MatrixInverse44((float *)&matrix->matrix[variant ^ 1], (float *)&matrix->matrix[variant]);
			else
			{
				MatrixTranspose44(matrix->matrix[variant ^ 3].m, matrix->matrix[variant ^ 2].m);
				matrix->valid[variant ^ 2] = 1;
				MatrixInverse44((float *)&matrix->matrix[variant ^ 2], (float *)&matrix->matrix[variant]);
			}
		}
		matrix->valid[variant] = 1;
	}
	return (float *)&matrix->matrix[variant] + firstRow * 4;
#endif
}

static void RB_DeriveOutdoorLookupMatrix(float out[4][4]) // original name unknown
{
	float awayBias = r_outdoorAwayBias->current.value;
	float downBias = r_outdoorDownBias->current.value;
	const float (*world)[4] = (const float (*)[4])RB_GetCodeMatrix(188, 0, 4);
	const float (*inverseView)[4] = (const float (*)[4])RB_GetCodeMatrix(193, 0, 4);
	float nearOffset[4] = { 0.0f, 0.0f, -awayBias, 0.0f };
	float worldOffset[4], outdoorOffset[4];
	MatrixTransformVector44(nearOffset, inverseView, worldOffset);
	worldOffset[2] += downBias;
#line 737
	assert( rgp.world );
	MatrixTransformVector44(worldOffset, rgp.world->outdoorLookupMatrix, outdoorOffset);
	MatrixMultiply44(world, rgp.world->outdoorLookupMatrix, out);
	Vec4Add(out[3], outdoorOffset, out[3]);
}

TOOLS_STATIC void RB_GetShaderCodeConstant(const MaterialArgumentCodeConst *codeConst, const float **data, unsigned int *rowCount) // original name unknown
{
#line 746
	assert( tess.material );
	assertInt( codeConst->rowCount > 0, codeConst->rowCount );

	if (codeConst->index < CONST_SRC_FIRST_MATRIX)
	{
		*data = RB_GET_CODE_CONSTANT(codeConst->index);
		*rowCount = codeConst->rowCount;
	}
	else
	{
		*data = RB_GetCodeMatrix(codeConst->index, codeConst->firstRow, codeConst->rowCount);
		*rowCount = codeConst->rowCount;
	}
}

TOOLS_STATIC void RB_GetMaterialConstant(const char *name, const float **data, unsigned int *rowCount) // original name unknown
{
	int constIndex;
	const MaterialConstantDefObj *constDef;
	for (constIndex = 0; constIndex < tess.material->constantCount; ++constIndex)
	{
		constDef = &tess.material->constants[constIndex];
		if (name == constDef->name)
		{
			*data = constDef->literal;
			*rowCount = 1;
			return;
		}
	}
#line 777
	sanityFail( va("material doesn't have a '%s' constant", name) );
}

TOOLS_STATIC void RB_ChangeVertexShaderConstants(int destIndex, const float *data, unsigned int rowCount) // original name unknown
{
#ifndef GFX_TOOLS
	int rowIndex;

	if (r_logFile->current.integer)
	{
		for (rowIndex = 0; rowIndex < (int)rowCount; rowIndex++)
			RB_LogPrint(va("---------- const %i value %g %g %g %g\n", destIndex + rowIndex, data[rowIndex * 4], data[rowIndex * 4 + 1], data[rowIndex * 4 + 2], data[rowIndex * 4 + 3]));
	}
#endif
	if (memcmp(dxState.vertexShaderConsts[destIndex], data, rowCount * 16))
	{
		memcpy(dxState.vertexShaderConsts[destIndex], data, rowCount * 16);

		R_DX_CALL(dx.device->SetVertexShaderConstantF( destIndex, data, rowCount ));
	}
}

TOOLS_STATIC void RB_ChangePixelShaderConstants(int destIndex, const float *data, unsigned int rowCount) // original name unknown
{
#ifndef GFX_TOOLS
	int rowIndex;

	if (r_logFile->current.integer)
	{
		for (rowIndex = 0; rowIndex < (int)rowCount; rowIndex++)
			RB_LogPrint(va("---------- const %i value %g %g %g %g\n", destIndex + rowIndex, data[rowIndex * 4], data[rowIndex * 4 + 1], data[rowIndex * 4 + 2], data[rowIndex * 4 + 3]));
	}
#endif
	if (memcmp(dxState.pixelShaderConsts[destIndex], data, rowCount * 16))
	{
		memcpy(dxState.pixelShaderConsts[destIndex], data, rowCount * 16);
#line 864
		R_DX_CALL(dx.device->SetPixelShaderConstantF( destIndex, data, rowCount ));
	}
}

TOOLS_STATIC void RB_SetVertexShaderArguments(int argCount, const MaterialShaderArgument *args) // original name unknown
{
	const float *data;
	unsigned int rowCount;

#line 925
	assert( dx.device );

	for (; argCount > 0; --argCount, ++args)
	{
		switch (args->type)
		{
		case 0:
			RB_ChangeVertexShaderConstants(args->dest, args->u.literalConst, 1);
			break;
		case 1:
			RB_GetShaderCodeConstant(&args->u.codeConst, &data, &rowCount);
			RB_ChangeVertexShaderConstants(args->dest, data, rowCount);
			break;
		case 2:
			RB_GetMaterialConstant(args->u.name, &data, &rowCount);
			RB_ChangeVertexShaderConstants(args->dest, data, rowCount);
			break;
		case 3:
		case 4:

#line 947
			sanityFail( "vertex texturing not handled" );
			break;
		default:

			sanityFail( va("unhandled case %i", args->type) );
			break;
		}
	}
}

#ifndef GFX_TOOLS
void RB_SetPixelShaderArguments(int argCount, const MaterialShaderArgument *args) // original name unknown
#else
TOOLS_STATIC void RB_SetPixelShaderArguments(const MaterialShaderArgument *args, int argCount)
#endif
{
	const float *data;
	unsigned int rowCount;
	GfxImage *image;
	byte samplerState;

#line 967
	assert( dx.device );

	for (; argCount > 0; --argCount, ++args)
	{
		switch (args->type)
		{
		case 0:
			RB_ChangePixelShaderConstants(args->dest, args->u.literalConst, 1);
			break;
		case 1:
			RB_GetShaderCodeConstant(&args->u.codeConst, &data, &rowCount);
			RB_ChangePixelShaderConstants(args->dest, data, rowCount);
			break;
		case 2:
			RB_GetMaterialConstant(args->u.name, &data, &rowCount);
			RB_ChangePixelShaderConstants(args->dest, data, rowCount);
			break;
		case 3:
			RB_GetTextureFromCode(args->u.codeSampler, &image, &samplerState);
			RB_SetSampler(args->dest, samplerState, image);
			break;
		case 4:
			RB_GetTextureFromMaterial(args->u.name, &image, &samplerState);
			RB_SetSampler(args->dest, samplerState, image);
			break;
		default:

#line 998
			sanityFail( va("unhandled case %i", args->type) );
			break;
		}
	}
}

TOOLS_STATIC Bool RB_ApplyStateMapRules(const MaterialStateMapRuleSet *ruleSet, const int *refStateBits, int *stateBitsOut) // original name unknown
{
	int ruleIndex;
	const MaterialStateMapRule *rule;

#line 1012
	assert( ruleSet );
	assert( stateBitsOut );

	for (ruleIndex = 0; ruleIndex < ruleSet->ruleCount; ++ruleIndex)
	{
		rule = &ruleSet->rules[ruleIndex];
		if ((refStateBits[0] & rule->stateBitsMask[0]) == rule->stateBitsValue[0]
			&& (refStateBits[1] & rule->stateBitsMask[1]) == rule->stateBitsValue[1])
		{
			stateBitsOut[0] &= rule->stateBitsClear[0];
			stateBitsOut[0] |= rule->stateBitsSet[0];
			stateBitsOut[1] &= rule->stateBitsClear[1];
			stateBitsOut[1] |= rule->stateBitsSet[1];
			return 1;
		}
	}
	return 0;
}

TOOLS_STATIC void RB_RemapStateBits(const int *refStateBits, const MaterialStateMap *stateMap, int *stateBitsOut)
{
	unsigned int ruleSetIndex;

#line 1039
	assert( stateMap );
	assert( stateBitsOut );

	stateBitsOut[0] = refStateBits[0];
	stateBitsOut[1] = refStateBits[1];
	for (ruleSetIndex = 0; ruleSetIndex < 11; ++ruleSetIndex)
	{
		if (!RB_ApplyStateMapRules(stateMap->ruleSet[ruleSetIndex], refStateBits, stateBitsOut))
			R_Error(ERR_FATAL, "No rule in stateMap '%s' rule set %i matched the current material state for material '%s'", stateMap->name, ruleSetIndex, tess.material->info.name);
	}
}

#ifndef GFX_TOOLS
void RB_SetupPass(const GfxStateOverride *stateOverride, // original name unknown
	const MaterialPassDx9 *pass, int vertDeclType)
#else
TOOLS_STATIC void RB_SetupPass(const MaterialPassDx9 *pass, int vertDeclType, const GfxStateOverride *stateOverride)
#endif
{
	int stateBits[2];

#line 1058
	assert( dx.device );
	assert( pass );
	assert( pass->vertexDecl );
	assert( pass->vertexDecl->decl );
	assert( pass->vertexShader );
	assertInt( pass->vertexShader->shaderType == MTL_VERTEX_SHADER, pass->vertexShader->shaderType );
	assert( pass->vertexShader->u.vs );
	assert( pass->pixelShader );
	assertInt( pass->pixelShader->shaderType == MTL_PIXEL_SHADER, pass->pixelShader->shaderType );
	assert( pass->pixelShader->u.ps );

	if (!pass->vertexDecl->decl[vertDeclType])
		R_Error(ERR_FATAL, "Vertex type %i doesn't have the information used by shader %s in material %s\n", vertDeclType, pass->vertexShader->name, tess.material->info.name);

	RB_RemapStateBits(tess.material->stateBits, pass->stateMap, stateBits);
	if (stateOverride)
	{
		for (int i = 0; i < 2; ++i)
		{
			stateBits[i] &= stateOverride->stateBitsMaskClear[i];
			stateBits[i] |= stateOverride->stateBitsMaskSet[i];
		}
	}
	if (backEnd.projection2D)
		stateBits[1] &= ~0x30;
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
	{
		RB_LogPrint("---------- RB_SetupPass\n");
		RB_LogPrint(va("---------- vertex shader: %s version %i.%i\n",
			pass->vertexShader->name, pass->vertexShader->shaderVersion / 10,
			pass->vertexShader->shaderVersion % 10));
		RB_LogPrint(va("---------- pixel shader: %s version %i.%i\n",
			pass->pixelShader->name, pass->pixelShader->shaderVersion / 10,
			pass->pixelShader->shaderVersion % 10));
		RB_LogPrint(va("---------- state map: %s\n", pass->stateMap->name));
		RB_LogPrint(va("---------- state bits: 0x%08x, 0x%08x --> 0x%08x, 0x%08x\n",
			tess.material->stateBits[0], tess.material->stateBits[1], stateBits[0], stateBits[1]));
	}
#endif

	RB_SetStateBits(stateBits);
	RB_UpdateFogColor(FOG_COLOR_SRC_UNSPECIFIED);

	RB_ChangePixelShader(pass->pixelShader->u.ps);
	RB_ChangeVertexShader(pass->vertexShader->u.vs);
	RB_ChangeVertexDeclaration(pass->vertexDecl->decl[vertDeclType]);
	RB_SetVertexShaderArguments(pass->vertexArgCount, pass->vertexArgs);
#ifndef GFX_TOOLS
	RB_SetPixelShaderArguments(pass->pixelArgCount, pass->pixelArgs);
#else
	RB_SetPixelShaderArguments(pass->pixelArgs, pass->pixelArgCount);
#endif
}

TOOLS_STATIC void RB_SetSamplerFromArgument(const MaterialShaderArgument *texArg, int samplerIndex) // original name unknown
{
	GfxImage *image;
	byte samplerState;

	if (texArg->type == 3)
	{
		RB_GetTextureFromCode(texArg->u.codeSampler, &image, &samplerState);
	}
	else
	{
#line 1123
		sanityInt( texArg->type == MTL_ARG_SAMPLER_FROM_MATERIAL, texArg->type );
		RB_GetTextureFromMaterial(texArg->u.name, &image, &samplerState);
	}
	RB_SetSampler(samplerIndex, samplerState, image);
}

TOOLS_STATIC void RB_GetObjectiveColorDx7(byte *color) // original name unknown
{
	float time = backEnd.sceneDef.floatTime;
	float fraction = time - floorf(time);
	float minimum[4], maximum[4], value[4];
	float blend;

	minimum[0] = r_objectiveColorDx7Min->current.color[0] * (1.0f / 255.0f);
	minimum[1] = r_objectiveColorDx7Min->current.color[1] * (1.0f / 255.0f);
	minimum[2] = r_objectiveColorDx7Min->current.color[2] * (1.0f / 255.0f);
	minimum[3] = r_objectiveColorDx7Min->current.color[3] * (1.0f / 255.0f);
	maximum[0] = r_objectiveColorDx7Max->current.color[0] * (1.0f / 255.0f);
	maximum[1] = r_objectiveColorDx7Max->current.color[1] * (1.0f / 255.0f);
	maximum[2] = r_objectiveColorDx7Max->current.color[2] * (1.0f / 255.0f);
	maximum[3] = r_objectiveColorDx7Max->current.color[3] * (1.0f / 255.0f);
	blend = 0.5f - ((sinf(fraction * 6.2831855f) * 0.5f));
	Vec4Lerp(minimum, maximum, blend, value);
#ifndef GFX_TOOLS
	color[0] = (byte)(int)(value[2] * 255.0f);
	color[1] = (byte)(int)(value[1] * 255.0f);
	color[2] = (byte)(int)(value[0] * 255.0f);
	color[3] = (byte)(int)(value[3] * 255.0f);
#else
	R_ConvertColorToBytes(value, color);
#endif
}

#ifndef GFX_TOOLS
void RB_SetupPassDx7(const GfxStateOverride *stateOverride, // original name unknown
	const MaterialPassDx7 *pass, int vertDeclType)
#else
TOOLS_STATIC void RB_SetupPassDx7(const MaterialPassDx7 *pass, int vertDeclType, const GfxStateOverride *stateOverride)
#endif
{
	int stateBits[2];
	unsigned int textureFactor;
	int i;
#line 1159
	assert( dx.device );
	assert( pass );

	RB_RemapStateBits(tess.material->stateBits, pass->stateMap, stateBits);
	if (stateOverride)
	{
		for (i = 0; i < 2; ++i)
		{
			stateBits[i] &= stateOverride->stateBitsMaskClear[i];
			stateBits[i] |= stateOverride->stateBitsMaskSet[i];
		}
	}
	if (backEnd.projection2D)
		stateBits[1] &= ~0x30;
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
	{
		RB_LogPrint("---------- RB_SetupPassDx7\n");
		RB_LogPrint(va("---------- state map: %s\n", pass->stateMap->name));
		RB_LogPrint(va("---------- state bits: 0x%08x, 0x%08x --> 0x%08x, 0x%08x\n",
			tess.material->stateBits[0], tess.material->stateBits[1], stateBits[0], stateBits[1]));
	}
#endif

	RB_SetStateBits(stateBits);
	RB_UpdateFogColor(pass->fogToBlack ? FOG_COLOR_SRC_BLACK : FOG_COLOR_SRC_UNSPECIFIED);
	if (pass->gridLighting != dxState.gridLighting)
	{

#line 1187
		R_DX_CALL(dx.device->SetRenderState( D3DRS_LIGHTING, pass->gridLighting ? 1 : 0 ));
		dxState.gridLighting = pass->gridLighting;
	}

	assertInt( vertDeclType >= 0 && vertDeclType < ARRAY_COUNT( s_fvfForVertDeclType ), vertDeclType );
	RB_SetFVF(s_fvfForVertDeclType[vertDeclType]);

	if (pass->objectiveGlow)
		RB_GetObjectiveColorDx7((byte *)&textureFactor);
	else
		textureFactor = ~0u;
	RB_SetSamplerConstantDx7(textureFactor);
	for (i = 0; i < 2; ++i)
	{
		RB_SetSamplerFromArgument(&pass->samplers[i], i);
		RB_SetGenTexCoords(i, pass->genTexCoords[i]);
	}
	for (i = 0; i < 8; ++i)
	{
		RB_SetColorStageState(i, pass->colorStageBits[i]);
		RB_SetAlphaStageState(i, pass->alphaStageBits[i]);
	}
}

#ifndef GFX_TOOLS
static void RB_SetupTechniquePass(const GfxStateOverride *stateOverride, // original name unknown
	const MaterialTechnique *technique, int passIndex, int vertDeclType)
#else
static void RB_SetupTechniquePass(const MaterialTechnique *technique, int passIndex, int vertDeclType, const GfxStateOverride *stateOverride)
#endif
{
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
#ifndef GFX_TOOLS
		RB_SetupPassDx7(stateOverride, &technique->passArray.dx7[passIndex], vertDeclType);
#else
		RB_SetupPassDx7(&technique->passArray.dx7[passIndex], vertDeclType, stateOverride);
#endif
	else
#ifndef GFX_TOOLS
		RB_SetupPass(stateOverride, &technique->passArray.dx9[passIndex], vertDeclType);
#else
		RB_SetupPass(&technique->passArray.dx9[passIndex], vertDeclType, stateOverride);
#endif
}

TOOLS_STATIC void RB_DrawSingleTechnique(int techType, int vertDeclType, const GfxDrawPrimArgs *args, const GfxStateOverride *stateOverride)
{
	const MaterialTechnique *technique;
	int passIndex;

	technique = tess.material->techniqueSet->techniques[techType];
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("\n---------- RB_DrawSingleTechnique( %s ) ----------\n", technique->name));
#endif
#line 1236
	assert( technique );

	if (techType == 33)
		RB_SET_CODE_CONSTANT_VEC4(154, debugShaderConsts[r_debugShader->current.integer]);

	for (passIndex = 0; passIndex < technique->passCount; ++passIndex)
	{
#ifdef GFX_TOOLS
		RB_SetupTechniquePass(technique, passIndex, vertDeclType, stateOverride);
#else
		RB_SetupTechniquePass(stateOverride, technique, passIndex, vertDeclType);
#endif
		if (r_rendererInUse->current.integer == GFX_RENDERER_DX7 && technique->passArray.dx7[passIndex].projectToInfinity)
		{
			RB_SetViewMatrixForWDx7(0.0f);
			RB_DrawIndexedPrimitive(args);
			RB_SetViewMatrixForWDx7(1.0f);
		}
		else
		{
			RB_DrawIndexedPrimitive(args);
		}
	}
	RB_LogPrint("\n");
}

TOOLS_STATIC void RB_SetEntityHwLightsDx7(vec4_t *colorForDir, float sunVisibility)
{
	D3DLIGHT9 lights[8];
	int lightCount;
	int lightIndex;

	lightCount = RB_DeriveEntityLights(colorForDir, sunVisibility, tess.material, lights, 8);
	for (lightIndex = 0; lightIndex < lightCount; ++lightIndex)
	{
#line 1276
		R_DX_CALL(dx.device->LightEnable( lightIndex, 1 ));
		R_DX_CALL(dx.device->SetLight( lightIndex, &lights[lightIndex] ));
	}
	for (; (unsigned int)lightIndex < 8; ++lightIndex)
		R_DX_CALL(dx.device->LightEnable( lightIndex, 0 ));
}

TOOLS_STATIC void RB_SetupLighting()
{
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		if (tess.techType == 15 || tess.techType == 16 || tess.techType == 17)
			return;
		if (backEnd.currentEntityLighting)
		{
			if (backEnd.currentEntityLighting->viewCount != backEnd.viewCount)
			{
				RB_SetupEntityLighting(backEnd.currentEntity, backEnd.currentEntityLighting);
#line 1298
				sanity( backEnd.currentEntityLighting->viewCount == backEnd.viewCount );
			}
			RB_SetEntityHwLightsDx7(backEnd.currentEntityLighting->colorForDir, backEnd.currentEntityLighting->sunVisibility);
		}
		else if (backEnd.currentEntity->reType == RT_LAST_XMODEL)
		{
			RB_SetEntityHwLightsDx7((vec4_t *)backEnd.currentEntity->lighting.dx7.colorForDir, backEnd.currentEntity->lighting.dx7.sunVisibility);
		}
	}
	else if (backEnd.currentEntityLighting)
	{
		if (backEnd.currentEntityLighting->viewCount != backEnd.viewCount)
		{
			RB_SetupEntityLighting(backEnd.currentEntity, backEnd.currentEntityLighting);

#line 1315
			sanity( backEnd.currentEntityLighting->viewCount == backEnd.viewCount );
		}
		RB_SetCodeConstantFromArgs(133, backEnd.light[0].color[0], backEnd.light[0].color[1], backEnd.light[0].color[2], backEnd.currentEntityLighting->sunVisibility);
		RB_SET_CODE_CONSTANT_VEC4(146, backEnd.currentEntityLighting->colorForDir[0]);
		RB_SET_CODE_CONSTANT_VEC4(147, backEnd.currentEntityLighting->colorForDir[1]);
		RB_SET_CODE_CONSTANT_VEC4(148, backEnd.currentEntityLighting->colorForDir[2]);
		RB_SET_CODE_CONSTANT_VEC4(149, backEnd.currentEntityLighting->colorForDir[3]);
		RB_SET_CODE_CONSTANT_VEC4(150, backEnd.currentEntityLighting->colorForDir[4]);
		RB_SET_CODE_CONSTANT_VEC4(151, backEnd.currentEntityLighting->colorForDir[5]);
	}
	else
	{
#line 1329
		sanityFloat( backEnd.light[0].color[3] == 1.0f, backEnd.light[0].color[3] );
		RB_SET_CODE_CONSTANT_VEC4(133, backEnd.light[0].color);
		if (backEnd.currentEntity->reType == RT_LAST_XMODEL)
		{
			RB_SetCodeConstantVec3(153, rgp.world->smodelLightingLookupScale);
			RB_SetCodeConstantVec3(152, backEnd.currentEntity->lighting.baseCoords);
		}
	}
}

void RB_DrawTechnique(int vertDeclType, const GfxDrawPrimArgs *args)
{
	const GfxStateOverride *stateOverride;

	if (backEnd.viewportIsDirty)
		RB_UpdateViewport();
#line 1350
	assert( tess.material );
	if (tess.techType >= 6 && tess.techType <= 17)
		RB_SetupLighting();
	if (tess.techType >= 3 && tess.techType <= 26)
		RB_SetIteratorFog();
	stateOverride = NULL;
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7 && tess.techType >= 9 && tess.techType <= 14)
		stateOverride = &overrideEnableRenormalize;
	RB_DrawSingleTechnique(tess.techType, vertDeclType, args, stateOverride);
}

void RB_BeginSurface(const Material *material, int techType, int lmapIndex)
{
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("---------- RB_BeginSurface( %s, %s )\n", material->info.name, RB_LogTechniqueType(techType)));
#endif
#line 1375
	assertInt( tess.indexCount == 0, tess.indexCount );
	assertInt( tess.vertexCount == 0, tess.vertexCount );
	assertInt( tess.optimizedIndexCount == 0, tess.optimizedIndexCount );

	assert( material );

	tess.declType = VERTDECL_GENERIC;
	tess.optimizedVertexSource = OPT_VERTS_NONE;
	tess.indexCount = 0;
	tess.vertexCount = 0;
	tess.firstVertex = 0;
	tess.lastVertex = 0;
	tess.material = material;
	tess.techType = techType;
	tess.lmapIndex = lmapIndex;
}

TOOLS_STATIC void RB_DrawOptimizedTessSurface() // original name unknown
{
	GfxDrawPrimArgs args;

#line 1403
	assert( tess.optimizedIndexCount );
	assert( tess.optimizedVertexSource != OPT_VERTS_NONE );

	args.u.buf.baseVertex = tess.firstOptimizedVertex;
	args.firstVertexFromBase = 0;
	args.vertexCount = tess.optimizedVertexCount;
	args.primCount = tess.optimizedIndexCount / 3;
	args.u.buf.baseIndex = RB_SetIndexData(tess.optimizedIndices, tess.optimizedIndexCount);
	if (tess.optimizedVertexSource == 1)
	{
		RB_SetStreamSource(0, rgp.world->vd.worldVb, 0, r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? 32 : 68);
		RB_DrawTechnique(1, &args);
#ifndef GFX_TOOLS
	}
	else
	{
		R_EnterCriticalSection(0);
		RB_SetStreamSource(0, RB_GetSModelCacheVb(), 0, RB_GetSModelCacheVertexSize());
		RB_DrawTechnique(3, &args);
		R_LeaveCriticalSection(0);
#endif
	}
	tess.optimizedIndexCount = 0;
	tess.optimizedVertexSource = OPT_VERTS_NONE;
}

TOOLS_STATIC void RB_DrawTessSurface()
{
	GfxDrawPrimArgs args;
	int stride;

	args.firstVertexFromBase = 0;
	args.vertexCount = tess.vertexCount;
	args.primCount = tess.indexCount / 3;

#line 1464
	sanityInt( tess.declType == VERTDECL_GENERIC || tess.declType == VERTDECL_WORLD, tess.declType );
	if (tess.declType == VERTDECL_WORLD)
		stride = r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? 32 : 68;
	else
		stride = r_rendererInUse->current.integer == GFX_RENDERER_DX7 ? 36 : 64;

	args.u.buf.baseIndex = RB_SetIndexData(tess.indices, tess.indexCount);
	R_CheckVertexDataOverflow(tess.vertexCount * stride);
	RB_SetVertexData(0, tess.verts, tess.vertexCount, stride);
	args.u.buf.baseVertex = 0;
	RB_DrawTechnique(tess.declType, &args);
	tess.indexCount = 0;
	tess.vertexCount = 0;
}

static bool RB_IsTechniqueBlocked(const MaterialTechnique *technique) // original name unknown
{
	if (!technique)
		return true;
	if (backEnd.viewportIsDirty)
		RB_UpdateViewport();
	if (dxState.viewportIsNull)
		return true;
	if ((technique->flags & 1) && backEnd.resolvedPostSunTarget == R_RENDERTARGET_NONE)
		return true;
	if ((technique->flags & 2) && backEnd.resolvedSceneTarget == R_RENDERTARGET_NONE)
		return true;
	return false;
}

void RB_EndSurface()
{
	const MaterialTechnique *technique;

#line 1509
	assert( tess.material );
	assert( tess.indexCount || tess.optimizedIndexCount );

#ifdef GFX_TOOLS
	tess.finishedFilling = true;
#endif
	technique = tess.material->techniqueSet->techniques[tess.techType];
	if (RB_IsTechniqueBlocked(technique))
	{
		tess.optimizedIndexCount = 0;
		tess.indexCount = 0;
		tess.vertexCount = 0;
	}
	else
	{
		if (tess.optimizedIndexCount)
		{
			RB_DrawOptimizedTessSurface();

#line 1534
			assert( tess.optimizedIndexCount == 0 );
		}
		if (tess.indexCount)
		{
			RB_DrawTessSurface();

			assert( tess.indexCount == 0 );
		}
		RB_LogPrint("---------- RB_EndSurface\n");

#line 1547
		assert( tess.vertexCount == 0 );
	}
#ifdef GFX_TOOLS
	tess.finishedFilling = false;
#endif
}

void RB_CreateDynamicBuffers()
{
#ifndef GFX_TOOLS
	tess.indices = (unsigned short *)ri.Hunk_AllocInternal(0x200000);
#else
	tess.indices = (unsigned short *)ri.Hunk_AllocInternal(0xFF80);
#endif
#ifndef GFX_TOOLS
	tess.optimizedIndices = (unsigned short *)ri.Hunk_AllocInternal(0x200000);
#else
	tess.optimizedIndices = (unsigned short *)ri.Hunk_AllocInternal(0xFF80);
#endif
}

int marker_rb_shade;
