#pragma once
#include "r_local.h"
#include "r_permanent.h"

// original name unknown
inline GfxImage *RB_GetTextureImage(const MaterialTextureDef *texture)
{
	return texture->u.image;
}

#include "gfx.h"
#include "r_names.h"

#ifdef GFX_TOOLS
void R_CheckVertexDataOverflow(int dataSize)
{
#line 24
	assert( dx.dynamicVertexBuffer );
	assertInt( dataSize > 0 && dataSize <= dx.dynamicVertexBuffer->total, dataSize );
	if (dx.dynamicVertexBuffer->used + dataSize > dx.dynamicVertexBuffer->total)
		dx.dynamicVertexBuffer->used = 0;
}
#endif

#ifdef GFX_TOOLS
#include "rb_state.h"
#endif
extern const dvar_t *r_outdoorAwayBias;
extern const dvar_t *r_outdoorDownBias;
extern const dvar_t *r_lightMap;
extern const dvar_t *sc_enable;

extern "C" void Com_Memcpy(void *dest, const void *src, int count);
void RB_ChangeIndices(IDirect3DIndexBuffer9 *buffer);
void RB_ChangeStreamSource(int streamIndex, IDirect3DVertexBuffer9 *buffer, int offset, int stride);

void R_FatalLockError(HRESULT result);

extern const dvar_t *r_colorMap, *r_normalMap, *r_specularMap;
void RB_UploadWaterTexture(GfxImage *image, water_t *water);
void RB_SetSampler(int samplerIndex, byte samplerState, GfxImage *image);

extern "C" void MatrixMultiply44(const float a[4][4], const float b[4][4], float out[4][4]);
extern "C" void MatrixTranspose44(const float in[4][4], float out[4][4]);
extern "C" void MatrixInverse44(const float *in, float *out);
extern "C" void MatrixTransformVector44(const float in[4], const float matrix[4][4], float out[4]);
extern const dvar_t *r_objectiveColorDx7Min, *r_objectiveColorDx7Max;
void RB_ChangeState_0(int stateBits);
void RB_ChangeState_1(int stateBits);
void RB_UpdateFogColor(FogColorSrcEnum source);
void RB_SetSamplerConstantDx7(unsigned int color);
void RB_ChangeGenTexCoords(int samplerIndex, byte genTexCoords);
void RB_ChangeColorStageState(int stageIndex, int bits);
void RB_ChangeAlphaStageState(int stageIndex, int bits);
extern const dvar_t *r_debugShader;
void RB_SetViewMatrixForWDx7(float w);

int RB_DeriveEntityLights(vec4_t *colorForDir, float sunVisibility,
    const Material *material, D3DLIGHT9 *lights, int maxLights);

void RB_SetupEntityLighting(const GfxEntity *entity, GfxEntityLighting *lighting);
void RB_UpdateViewport();
void RB_SetIteratorFog();

void RB_BeginSurface(const Material *material, int techType, int lmapIndex);
const float *RB_GetCodeMatrix(unsigned int code, int firstRow, int rowCount);
void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);
