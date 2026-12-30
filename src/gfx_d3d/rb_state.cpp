#include <string.h>
#include <stddef.h>
#include "r_local.h"
#include "rb_backend.h"
#include "rb_drawargs.h"
#include "r_permanent.h"
#include "r_entity.h"
#include "universal/com_math.h"
#include "rb_tess.h"
#include "rb_state.h"

void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w);

#ifndef GFX_TOOLS
__declspec(align(128)) DxState dxState;
#else
__declspec(align(128)) DxState dxState = { 0 };
#endif

void RB_SetDepthRange(float nearValue, float farValue);
void RB_SetAnisotropy();

static const unsigned char defaultSamplerStateTable[] = { 1, 2, 6, 10, 11 };

static void RB_GetSamplerFilterModes(unsigned char samplerState, DWORD *minFilter, DWORD *magFilter);
void RB_SetSampler(int samplerIndex, unsigned char samplerState, GfxImage *image);
void RB_UnbindImage(const GfxImage *image);
void RB_BindDefaultImages();
void RB_UnbindAllImages();

static const DWORD s_blendTable[] =
{
	0,
	D3DBLEND_ZERO,
	D3DBLEND_ONE,
	D3DBLEND_SRCCOLOR,
	D3DBLEND_INVSRCCOLOR,
	D3DBLEND_SRCALPHA,
	D3DBLEND_INVSRCALPHA,
	D3DBLEND_DESTALPHA,
	D3DBLEND_INVDESTALPHA,
	D3DBLEND_DESTCOLOR,
	D3DBLEND_INVDESTCOLOR,
	D3DBLEND_BLENDFACTOR,
	D3DBLEND_INVBLENDFACTOR
};

static const DWORD s_blendOpTable[] =
{
	0,
	D3DBLENDOP_ADD,
	D3DBLENDOP_SUBTRACT,
	D3DBLENDOP_REVSUBTRACT,
	D3DBLENDOP_MIN,
	D3DBLENDOP_MAX
};

static const DWORD s_cullTable[] =
{
	0,
	D3DCULL_NONE,
	D3DCULL_CCW,
	D3DCULL_CW
};

extern const dvar_t *r_polygonOffsetBias;

extern const dvar_t *r_polygonOffsetScale;

struct DxStencilDecode
{
	int shift;
	D3DRENDERSTATETYPE renderState;
};

enum
{
	DXS1_DEPTHWRITE = 1,
	DXS1_DEPTHTEST_DISABLE = 2
};

static const DWORD s_filterTable[4] = { 0, 1, 2, 3 };

static const DWORD s_stencilOpTable[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

static const DWORD s_stencilFuncTable[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };

static const DxStencilDecode s_stencilOpDecode[6] =
{
	{ 8, (D3DRENDERSTATETYPE)55 }, { 11, (D3DRENDERSTATETYPE)53 }, { 14, (D3DRENDERSTATETYPE)54 },
	{ 20, (D3DRENDERSTATETYPE)188 }, { 23, (D3DRENDERSTATETYPE)186 }, { 26, (D3DRENDERSTATETYPE)187 }
};

static const DxStencilDecode s_stencilFuncDecode[2] =
{
	{ 17, (D3DRENDERSTATETYPE)56 }, { 29, (D3DRENDERSTATETYPE)189 }
};

void RB_ChangeState_1(int stateBits1);
void RB_SetViewport(const GfxViewport *viewport);
void RB_ChangeIndices(IDirect3DIndexBuffer9 *ib);
void RB_ChangeStreamSource(int streamIndex, IDirect3DVertexBuffer9 *vb, int vertexOffset, int vertexStride);
void RB_ClearAllStreamSources();
void RB_ChangePixelShader(IDirect3DPixelShader9 *shader);
void RB_ChangeVertexShader(IDirect3DVertexShader9 *shader);
void RB_ChangeVertexDeclaration(IDirect3DVertexDeclaration9 *decl);

extern const dvar_t *r_drawPrimFloor, *r_drawPrimCap;

void RB_DrawIndexedPrimitive(const GfxDrawPrimArgs *args);
void RB_SetFVF(DWORD fvf);

extern const dvar_t *r_textureMode;

extern "C" void MatrixInverse44(const float *mat, float *dst);
extern "C" void MatrixIdentity44(float out[4][4]);
extern "C" void MatrixSet44(float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale);

struct DxTextureOpDecode
{
	DWORD enumerant;
	DWORD usedArgs;
};

struct DxTextureStageEnums
{
	D3DTEXTURESTAGESTATETYPE op;
	D3DTEXTURESTAGESTATETYPE arg[3];
};

static const DxTextureOpDecode s_textureOpTable[23] =
{
	{ 1, 0 }, { 2, 1 }, { 3, 2 }, { 4, 3 }, { 5, 3 }, { 6, 3 }, { 7, 3 }, { 8, 3 },
	{ 9, 3 }, { 10, 3 }, { 11, 3 }, { 12, 3 }, { 13, 3 }, { 14, 3 }, { 15, 3 }, { 16, 3 },
	{ 18, 3 }, { 19, 3 }, { 20, 3 }, { 21, 3 }, { 24, 3 }, { 25, 7 }, { 26, 7 }
};

static const DWORD s_textureArgTable[7] = { 6, 1, 0, 4, 5, 2, 3 };

static const GfxViewportBehavior s_viewportBehaviorForRenderTarget[13] = {
	GFX_USE_VIEWPORT_FOR_VIEW, GFX_USE_VIEWPORT_FULL, GFX_USE_VIEWPORT_FULL,
	GFX_USE_VIEWPORT_FOR_VIEW, GFX_USE_VIEWPORT_FOR_VIEW, GFX_USE_VIEWPORT_FULL,
	GFX_USE_VIEWPORT_FOR_VIEW, GFX_USE_VIEWPORT_FULL, GFX_USE_VIEWPORT_FULL,
	GFX_USE_VIEWPORT_FULL, GFX_USE_VIEWPORT_FULL, GFX_USE_VIEWPORT_FULL,
	GFX_USE_VIEWPORT_FULL
};

void RB_SetAlphaAntiAliasingState(int stateBits0);
void RB_ChangeState_0(int stateBits0);
void RB_DecideDefaultSamplerState();
void RB_InitSceneViewport();

#define RB_GetActiveCodeMatrices() (&backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel])

GfxCodeMatrix *RB_GetActiveWorldMatrix();
static void RB_ChangeTextureStageState(int stageIndex, const DxTextureStageEnums *texStageEnums, int texStageBits, int *activeTexStageBits);
void RB_ChangeColorStageState(int stageIndex, int texStageBits);
void RB_ChangeAlphaStageState(int stageIndex, int texStageBits);
void RB_SetSamplerConstantDx7(unsigned int color);
void RB_ChangeGenTexCoords(int samplerIndex, byte genTexCoords);
void RB_ChangedWorldMatrix(float worldScale);
void RB_SetViewMatrix(const D3DMATRIX *matrix);
void RB_SetViewMatrixForWDx7(float w);
void RB_ProjectionMatrixChanged();
void RB_SetDepthHackNearClip(float nearClip);
static void RB_CopyViewParmsMatrices(const GfxViewParms *viewParms);
void RB_SetMatricesForView(const GfxViewParms *viewParms);
void RB_PushMatrixStack();
void RB_PopMatrixStack();
void RB_UpdateViewport();
void RB_SetRenderTarget(GfxRenderTargetId newTargetId);
void RB_SetInitialDx7State();
void RB_SetInitialState();
void RB_UpdateViewportConstants();

#define RB_InvalidateCodeMatrix(matrix) \
	((matrix)->valid[0] = 0, (matrix)->valid[1] = 0, (matrix)->valid[2] = 0, (matrix)->valid[3] = 0)

#define RB_ValidatePrimaryCodeMatrix(matrix) \
	((matrix)->valid[0] = 1, (matrix)->valid[1] = 0, (matrix)->valid[2] = 0, (matrix)->valid[3] = 0)

#define RB_UsingDx7Renderer() (r_rendererInUse->current.integer == 2)

static void R_SetDefaultStateBits(unsigned int *stateBits)
{
	stateBits[0] = 0x18128812;
	stateBits[1] = 0xe00e0007;
}

static void RB_SetDefaultActiveStateBits(unsigned int *stateBits) // original name unknown
{
	stateBits[1] = 0xe00e0007;
	stateBits[0] = 0x19128912;
}

static void RB_SetDefaultRefStateBits(unsigned int *stateBits) // original name unknown
{
	R_SetDefaultStateBits(stateBits);
}
// original name unknown

void RB_SetInitialDx7State()
{
	D3DMATERIAL9 material;
	int stageIndex;

#line 294
	assert( dxState.fog.mode == D3DFOG_NONE );
	assert( dxState.fog.start == 0 );
	dxState.fog.end = 1.0f;
	dxState.fog.density = 1.0f;
	for (stageIndex = 0; stageIndex < 8; stageIndex++)
	{
		dxState.refColorStageBits[stageIndex] = 0;
		dxState.refAlphaStageBits[stageIndex] = 0;
		dxState.activeColorStageBits[stageIndex] = 0;
		dxState.activeAlphaStageBits[stageIndex] = 0;
	}
	dx.device->SetRenderState(D3DRS_LIGHTING, 0);
	dx.device->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
	material.Ambient.r = 1.0f;
	material.Ambient.g = 1.0f;
	material.Ambient.b = 1.0f;
	material.Ambient.a = 1.0f;
	material.Diffuse.r = 1.0f;
	material.Diffuse.g = 1.0f;
	material.Diffuse.b = 1.0f;
	material.Diffuse.a = 1.0f;
	material.Specular.r = 1.0f;
	material.Specular.g = 1.0f;
	material.Specular.b = 1.0f;
	material.Specular.a = 1.0f;
	material.Emissive.r = 0.0f;
	material.Emissive.g = 0.0f;
	material.Emissive.b = 0.0f;
	material.Emissive.a = 0.0f;
	material.Power = 32.0f;
	dx.device->SetMaterial(&material);
	dxState.gridLighting = 0;
	for (stageIndex = 0; stageIndex < 2; stageIndex++)
		dxState.genTexCoords[stageIndex] = 0;
}

void RB_SetInitialState()
{
	int samplerIndex;
	memset(&dxState, 0, sizeof(dxState));
	RB_DecideDefaultSamplerState();
	RB_SetAnisotropy();
	RB_SetDefaultActiveStateBits((unsigned int *)dxState.activeStateBits);
	RB_SetDefaultRefStateBits((unsigned int *)dxState.refStateBits);
	dxState.stencilRefValue = 0;
	backEnd.sceneViewport.x = 0;
	backEnd.sceneViewport.y = 0;
	backEnd.sceneViewport.width = vidConfig.width;
	backEnd.sceneViewport.height = vidConfig.height;
	dxState.viewport.X = 0;
	dxState.viewport.Y = 0;
	dxState.viewport.Width = vidConfig.width;
	dxState.viewport.Height = vidConfig.height;
	dxState.viewport.MinZ = 0.0f;
	dxState.viewport.MaxZ = 1.0f;
#line 377
	assert( dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].colorSurface );
	assert( dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].depthStencilSurface );
	assert( dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].width );
	assert( dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].height );
	sanity( dxState.renderTargetWidth == 0 );
	sanity( dxState.renderTargetHeight == 0 );
	sanity( dxState.viewportBehavior == 0 );
	sanity( dxState.renderTargetSurface == NULL );
	sanity( dxState.depthStencilSurface == NULL );
	dxState.renderTargetId = R_RENDERTARGET_NONE;
	RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
	dxState.viewportIsNull = 0;



	sanity( dxState.indexBuffer == NULL );

	sanity( dxState.streams[0].vb == NULL );
	sanity( dxState.streams[0].offset == 0 );
	sanity( dxState.streams[0].stride == 0 );
	sanity( dxState.indexBufferDeselecting == NULL );
	sanity( dxState.vertexBufferDeselecting == NULL );
	RB_SetInitialDx7State();
	for (samplerIndex = 0; samplerIndex < 16; ++samplerIndex)
	{
		dxState.samplerImage[samplerIndex] = NULL;
		dxState.samplerState[samplerIndex] = 1;
	}
	dxState.textureColorArg = 1;

#line 410
	sanity( dxState.pixelShader == NULL );
	sanity( dxState.vertexShader == NULL );
	sanity( dxState.vertexDecl == NULL );
	sanity( dxState.fvf == 0 );
	sanity( dxState.alphaRef == 0 );
	dxState.textureFactor = 0xffffffff;
	sanity( dxState.ambientColor == D3DCOLOR_ARGB( 0, 0, 0, 0 ) );
	sanity( dxState.clipPlaneCount == 0 );
	memset(dxState.vertexShaderConsts, 0xff, sizeof(dxState.vertexShaderConsts));
	memset(dxState.pixelShaderConsts, 0xff, sizeof(dxState.pixelShaderConsts));



	sanity( dxState.fog.color.packed == 0 );
}

void RB_SetAlphaAntiAliasingState(int stateBits0)
{
	DWORD aaAlphaFormat;

	if (stateBits0 & 0xf00)
		aaAlphaFormat = 0;
	else if (r_aaAlpha->current.integer == 2)
		aaAlphaFormat = MAKEFOURCC('S', 'S', 'A', 'A');
	else
		aaAlphaFormat = MAKEFOURCC('A', 'T', 'O', 'C');
#line 445
	R_DX_CALL(dx.device->SetRenderState( D3DRS_ADAPTIVETESS_Y, aaAlphaFormat ));
}

void RB_ChangeState_0(int stateBits0)
{
	int changedBits;
	DWORD function;
	unsigned char ref;
	DWORD mask;
	int blend;
	unsigned char disableBlendOpRgb;
	unsigned char disableSeparateAlphaBlend;
	unsigned char refDisableBlendOpRgb;
	unsigned char refDisableSeparateAlphaBlend;
#line 462
	assert( dxState.allowed.RB_ChangeState );
	changedBits = stateBits0 ^ dxState.activeStateBits[0];
	if (!changedBits && !((stateBits0 ^ dxState.refStateBits[0]) & 0x7000700))
		return;
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrintState_0(stateBits0, changedBits);
#endif

#line 474
	assert( dx.device );

	if (changedBits & 0x800)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_ALPHATESTENABLE, (stateBits0 & DXS0_ATEST_DISABLE) ? 0 : 1 ));
	if (stateBits0 & 0x800)
	{
		assert( (stateBits0 & DXS0_ATEST_MASK) == 0 );
		stateBits0 |= dxState.activeStateBits[0] & 0x3000;
		changedBits &= ~0x3000;
		assert( (stateBits0 ^ dxState.activeStateBits[0]) == changedBits );
	}
	if (changedBits & 0x3000)
	{
		if ((stateBits0 & 0x3000) == 0x1000)
		{
			function = D3DCMP_GREATER;
			ref = 0;
		}
		else if ((stateBits0 & 0x3000) == 0x2000)
		{
			function = D3DCMP_LESS;
			ref = 0x80;
		}
		else
		{

			sanity( (stateBits0 & DXS0_ATEST_MASK) == DXS0_ATEST_GE_128 );
			function = D3DCMP_GREATEREQUAL;
			ref = 0x80;
		}
		R_DX_CALL(dx.device->SetRenderState( D3DRS_ALPHAFUNC, function ));
		if (dxState.alphaRef != ref)
		{
			R_DX_CALL(dx.device->SetRenderState( D3DRS_ALPHAREF, ref ));
			dxState.alphaRef = ref;
		}
	}
	if (changedBits & 0x18000000)
	{
		mask = (stateBits0 & 0x8000000) ? 7 : 0;
		mask |= ((unsigned int)stateBits0 & 0x10000000u) >> 25;

		R_DX_CALL(dx.device->SetRenderState( D3DRS_COLORWRITEENABLE, mask ));
	}

	if (changedBits & 0x20000000)

		R_DX_CALL(dx.device->SetRenderState( D3DRS_FOGENABLE, (stateBits0 & DXS0_FOG) ? 1 : 0 ));
	if (changedBits & 0xc000)
	{

#line 526
		assert( (stateBits0 & DXS0_CULL_MASK) == DXS0_CULL_NONE || (stateBits0 & DXS0_CULL_MASK) == DXS0_CULL_FRONT || (stateBits0 & DXS0_CULL_MASK) == DXS0_CULL_BACK );
		R_DX_CALL(dx.device->SetRenderState( D3DRS_CULLMODE, s_cullTable[(stateBits0 & DXS0_CULL_MASK) >> DXS0_CULL_SHIFT] ));
	}

	if (changedBits & 0x80000000)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_FILLMODE, (stateBits0 & DXS0_POLYMODE_LINE) ? D3DFILL_WIREFRAME : D3DFILL_SOLID ));
	disableBlendOpRgb = (stateBits0 & 0x700) == 0;
	refDisableBlendOpRgb = (dxState.refStateBits[0] & 0x700) == 0;

	if (refDisableBlendOpRgb != disableBlendOpRgb)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_ALPHABLENDENABLE, disableBlendOpRgb ? 0 : 1 ));
	if (disableBlendOpRgb)
	{
		stateBits0 = (stateBits0 & ~0x7ff) | (dxState.activeStateBits[0] & 0x7ff);
		changedBits &= ~0x7ff;

#line 543
		assert( (stateBits0 ^ dxState.activeStateBits[0]) == changedBits );
	}

	else if (changedBits & 0x700)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_BLENDOP, s_blendOpTable[(stateBits0 >> DXS0_BLENDOP_RGB_SHIFT) & DXS_BLENDOP_MASK] ));
	if (changedBits & 0xff)
	{
		if (changedBits & 0xf)
		{
			blend = stateBits0 & 0xf;

#line 555
			assert( blend > 0 && blend < ARRAY_COUNT( s_blendTable ) );
			R_DX_CALL(dx.device->SetRenderState( D3DRS_SRCBLEND, s_blendTable[blend] ));
		}
		if (changedBits & 0xf0)
		{
			blend = (stateBits0 >> 4) & 0xf;

			assert( blend > 0 && blend < ARRAY_COUNT( s_blendTable ) );
			R_DX_CALL(dx.device->SetRenderState( D3DRS_DESTBLEND, s_blendTable[blend] ));
		}
	}
	disableSeparateAlphaBlend = (stateBits0 & 0x7000000) == 0;
	refDisableSeparateAlphaBlend = (dxState.refStateBits[0] & 0x7000000) == 0;

	if (refDisableSeparateAlphaBlend != disableSeparateAlphaBlend)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_SEPARATEALPHABLENDENABLE, disableSeparateAlphaBlend ? 0 : 1 ));
	if (disableSeparateAlphaBlend)
	{
		stateBits0 = (stateBits0 & ~0x7ff0000) | (dxState.activeStateBits[0] & 0x7ff0000);
		changedBits &= ~0x7ff0000;

#line 577
		assert( (stateBits0 ^ dxState.activeStateBits[0]) == changedBits );
	}

	else if (changedBits & 0x7000000)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_BLENDOPALPHA, s_blendOpTable[(stateBits0 >> DXS0_BLENDOP_ALPHA_SHIFT) & DXS_BLENDOP_MASK] ));
	if (changedBits & 0xff0000)
	{
		if (changedBits & 0xf0000)
		{
			blend = (stateBits0 >> 16) & 0xf;

#line 589
			assert( blend > 0 && blend < ARRAY_COUNT( s_blendTable ) );
			R_DX_CALL(dx.device->SetRenderState( D3DRS_SRCBLENDALPHA, s_blendTable[blend] ));
		}
		if (changedBits & 0xf00000)
		{
			blend = (stateBits0 >> 20) & 0xf;

			assert( blend > 0 && blend < ARRAY_COUNT( s_blendTable ) );
			R_DX_CALL(dx.device->SetRenderState( D3DRS_DESTBLENDALPHA, s_blendTable[blend] ));
		}
	}
	if (changedBits & 0x40000000)
	{

#line 604
		assertInt( r_rendererInUse->current.integer == GFX_RENDERER_DX7, r_rendererInUse->current.integer );
		R_DX_CALL(dx.device->SetRenderState( D3DRS_NORMALIZENORMALS, (stateBits0 & DXS0_RENORMALIZE) ? 1 : 0 ));
	}
	if (dx.hasTransparencyMsaa && r_aaAlpha->current.integer && (changedBits & 0xf00))
		RB_SetAlphaAntiAliasingState(stateBits0);

	dxState.activeStateBits[0] = stateBits0;
}

void RB_ChangeState_1(int stateBits1)
{
	int changedBits;
	unsigned int decodeIndex;

#line 632
	assert( dxState.allowed.RB_ChangeState );
	changedBits = stateBits1 ^ dxState.activeStateBits[1];
	if (!changedBits)
		return;
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrintState_1(stateBits1, changedBits);
#endif

#line 638
	assert( !(stateBits1 & DXS1_STENCIL_BACK_ENABLE) | (stateBits1 & DXS1_STENCIL_FRONT_ENABLE) );

#line 643
	assert( dx.device );

	if (changedBits & 1)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_ZWRITEENABLE, (stateBits1 & DXS1_DEPTHWRITE) ? 1 : 0 ));

	if (changedBits & 2)
		R_DX_CALL(dx.device->SetRenderState( D3DRS_ZENABLE, (stateBits1 & DXS1_DEPTHTEST_DISABLE) ? D3DZB_FALSE : D3DZB_TRUE ));
	if (stateBits1 & 2)
	{
		assert( (stateBits1 & DXS1_DEPTHTEST_MASK) == 0 );
		stateBits1 |= dxState.activeStateBits[1] & 0xc;
		changedBits &= ~0xc;
		assert( (stateBits1 ^ dxState.activeStateBits[1]) == changedBits );
	}
	if (changedBits & 0xc)
	{
		DWORD function;
		DWORD depthCode = stateBits1 & 0xc;
		if (depthCode == 4)
			function = D3DCMP_LESSEQUAL;
		else if (depthCode == 8)
			function = D3DCMP_EQUAL;
		else
		{

#line 670
			sanity( (stateBits1 & DXS1_DEPTHTEST_MASK) == DXS1_DEPTHTEST_ALWAYS );
			function = D3DCMP_ALWAYS;
		}
		R_DX_CALL(dx.device->SetRenderState( D3DRS_ZFUNC, function ));
	}
	if (changedBits & 0x30)
	{
		float offsetUnits = (float)((stateBits1 & 0x30) >> 4);
		float bias = offsetUnits * r_polygonOffsetBias->current.value * 1.52587890625e-05f;
		if (dx.slopeScaleDepthBias)
		{
			float scale = offsetUnits * r_polygonOffsetScale->current.value;
			R_DX_CALL(dx.device->SetRenderState( D3DRS_SLOPESCALEDEPTHBIAS, FloatAsInt( &scale ) ));
		}
		else
			bias *= 2.0f;


		R_DX_CALL(dx.device->SetRenderState( D3DRS_DEPTHBIAS, FloatAsInt( &bias ) ));
	}
	if (stateBits1 & 0x40)
	{

		if (changedBits & 0x40)
			R_DX_CALL(dx.device->SetRenderState( D3DRS_STENCILENABLE, 1 ));
	}
	else
	{
		if (changedBits & 0x40)
			R_DX_CALL(dx.device->SetRenderState( D3DRS_STENCILENABLE, 0 ));
		stateBits1 |= dxState.activeStateBits[1] & ~0x7f;
		changedBits &= 0x7f;
	}
	if (stateBits1 & 0x80)
	{

		assert( dx.stencilTwoSided );
		if (changedBits & 0x80)
			R_DX_CALL(dx.device->SetRenderState( D3DRS_TWOSIDEDSTENCILMODE, 1 ));
	}
	else
	{
		if (changedBits & 0x80)
			R_DX_CALL(dx.device->SetRenderState( D3DRS_TWOSIDEDSTENCILMODE, 0 ));
		stateBits1 |= dxState.activeStateBits[1] & ~0xfffff;
		changedBits &= 0xfffff;
	}
	if (changedBits & 0x1ff1ff00)
	{
		for (decodeIndex = 0; decodeIndex < 6; ++decodeIndex)
		{
			if (((changedBits >> s_stencilOpDecode[decodeIndex].shift) & 7) != 0)
			{
				unsigned int stateNibble = (stateBits1 >> s_stencilOpDecode[decodeIndex].shift) & 7;

#line 733
				R_DX_CALL(dx.device->SetRenderState( s_stencilOpDecode[decodeIndex].renderState, s_stencilOpTable[stateNibble] ));
			}
		}
	}
	if (changedBits & 0xe00e0000)
	{
		for (decodeIndex = 0; decodeIndex < 2; ++decodeIndex)
		{
			if (((changedBits >> s_stencilFuncDecode[decodeIndex].shift) & 7) != 0)
			{
				unsigned int stateNibble = (stateBits1 >> s_stencilFuncDecode[decodeIndex].shift) & 7;


				R_DX_CALL(dx.device->SetRenderState( s_stencilFuncDecode[decodeIndex].renderState, s_stencilFuncTable[stateNibble] ));
			}
		}
	}
	dxState.activeStateBits[1] = stateBits1;
}
// original name unknown

static __forceinline DWORD RB_DecodeTextureStageArg(int argBits)
{
	DWORD texArg = s_textureArgTable[argBits & 7];
	if (argBits & 8)
		texArg |= 0x10;
	if (argBits & 0x10)
		texArg |= 0x20;
	return texArg;
}

static void RB_ChangeTextureStageState(int stageIndex, const DxTextureStageEnums *texStageEnums, int texStageBits, int *activeTexStageBits)
{
	int changedBits;
	const DxTextureOpDecode *texOp;
	int argIndex;
	int argShift;
	int argMask;
	int argBits;
	DWORD texArg;
	changedBits = texStageBits ^ activeTexStageBits[stageIndex];
#line 786
	assert( changedBits );
	texOp = &s_textureOpTable[texStageBits & 0x1f];

	if (changedBits & 0x1f)
		R_DX_CALL(dx.device->SetTextureStageState( stageIndex, texStageEnums->op, texOp->enumerant ));
	argShift = 10;
	argMask = 0x7c00;
	for (argIndex = 0; argIndex < 3; argIndex++, argShift += 5, argMask <<= 5)
	{
		if (changedBits & argMask)
		{
			if (texOp->usedArgs & (1 << argIndex))
			{
				argBits = (texStageBits >> argShift) & 0x1f;
				texArg = RB_DecodeTextureStageArg(argBits);



				R_DX_CALL(dx.device->SetTextureStageState( stageIndex, texStageEnums->arg[argIndex], texArg ));
			}
			else
			{
				texStageBits = (texStageBits & ~argMask) | (activeTexStageBits[stageIndex] & argMask);
			}
		}
	}
	activeTexStageBits[stageIndex] = texStageBits;
}

void RB_ChangeColorStageState(int stageIndex, int texStageBits)
{
	DxTextureStageEnums texStageEnums = { D3DTSS_COLOROP, { D3DTSS_COLORARG1, D3DTSS_COLORARG2, D3DTSS_COLORARG0 } };
#line 826
	assert( dxState.allowed.RB_ChangeColorStageState );
	RB_ChangeTextureStageState(stageIndex, &texStageEnums, texStageBits, dxState.activeColorStageBits);
}

void RB_ChangeAlphaStageState(int stageIndex, int texStageBits)
{
	DxTextureStageEnums texStageEnums = { D3DTSS_ALPHAOP, { D3DTSS_ALPHAARG1, D3DTSS_ALPHAARG2, D3DTSS_ALPHAARG0 } };

#line 840
	assert( dxState.allowed.RB_ChangeAlphaStageState );
	RB_ChangeTextureStageState(stageIndex, &texStageEnums, texStageBits, dxState.activeAlphaStageBits);
}

void RB_SetSamplerConstantDx7(unsigned int color)
{
	if (dxState.textureFactor != color)
	{
		dxState.textureFactor = color;


		R_DX_CALL(dx.device->SetRenderState( D3DRS_TEXTUREFACTOR, color ));
	}
}

void RB_ChangeGenTexCoords(int samplerIndex, byte genTexCoords)
{
	D3DMATRIX transform;


	assert( genTexCoords != dxState.genTexCoords[samplerIndex] || genTexCoords == GFX_DX7_GEN_TC_TEX_SCROLL );
	switch ((unsigned char)genTexCoords)
	{
	case 0:

		R_DX_CALL(dx.device->SetTextureStageState( samplerIndex, D3DTSS_TEXCOORDINDEX, 0x00000000 | samplerIndex ));
		R_DX_CALL(dx.device->SetTextureStageState( samplerIndex, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE ));
		break;
	case 1:
		MatrixInverse44((const float *)&backEnd.viewParms->viewMatrix, (float *)&transform);
		transform._41 = 0.0f;
		transform._42 = 0.0f;
		transform._43 = 0.0f;


		R_DX_CALL(dx.device->SetTextureStageState( samplerIndex, D3DTSS_TEXCOORDINDEX, 0x00020000 ));
		R_DX_CALL(dx.device->SetTextureStageState( samplerIndex, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 ));
		R_DX_CALL(dx.device->SetTransform( static_cast< D3DTRANSFORMSTATETYPE >( D3DTS_TEXTURE0 + samplerIndex ), &transform ));
		break;
	case 2:
		MatrixIdentity44((float (*)[4])&transform);
		transform._32 = -backEnd.texScrollAmountDx7;

		R_DX_CALL(dx.device->SetTextureStageState( samplerIndex, D3DTSS_TEXCOORDINDEX, 0x00000000 | samplerIndex));
		R_DX_CALL(dx.device->SetTextureStageState( samplerIndex, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_COUNT3 ));
		R_DX_CALL(dx.device->SetTransform( static_cast< D3DTRANSFORMSTATETYPE >( D3DTS_TEXTURE0 + samplerIndex ), &transform ));
		break;
	default:
		break;
	}
	dxState.genTexCoords[samplerIndex] = (unsigned char)genTexCoords;
}

void RB_DecideDefaultSamplerState()
{

	assert( r_textureMode );
	backEnd.defaultSamplerState = defaultSamplerStateTable[r_textureMode->current.integer];
}

void RB_SetAnisotropy()
{
	int anisotropy;
	int samplerIndex;
	dx.anisotropy = r_anisotropy->current.integer;
	if (dx.anisotropy > dx.maxAnisotropy)
		dx.anisotropy = dx.maxAnisotropy;
	if (dx.anisotropy <= 1)
	{
		dx.anisotropy = 0;
		dx.samplerMinFilter = D3DTEXF_LINEAR;
		dx.samplerMagFilter = D3DTEXF_LINEAR;
	}
	else
	{
		dx.samplerMagFilter = dx.capsMagFilterBit ? D3DTEXF_ANISOTROPIC : D3DTEXF_LINEAR;
		dx.samplerMinFilter = dx.capsMinFilterBit ? D3DTEXF_ANISOTROPIC : D3DTEXF_LINEAR;
	}
	anisotropy = I_max(1, dx.anisotropy);
	for (samplerIndex = 0; samplerIndex < vidConfig.maxTextureMaps; samplerIndex++)
#line 924
		R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_MAXANISOTROPY, anisotropy ));
}

static void RB_GetSamplerFilterModes(unsigned char samplerState, DWORD *minFilter, DWORD *magFilter) // original name unknown
{

	assert( minFilter );
	assert( magFilter );
	*minFilter = s_filterTable[samplerState & 3];

	assert( *minFilter == D3DTEXF_POINT || *minFilter == D3DTEXF_LINEAR || *minFilter == D3DTEXF_ANISOTROPIC );
	*magFilter = *minFilter;
	if (*minFilter == D3DTEXF_ANISOTROPIC)
	{
		*magFilter = dx.samplerMagFilter;
		*minFilter = dx.samplerMinFilter;
	}
}

void RB_SetSampler(int samplerIndex, unsigned char samplerState, GfxImage *image)
{
	unsigned char diffSamplerState;
#line 954
	assertInt( samplerIndex < ARRAY_COUNT( dxState.samplerImage ), samplerIndex );
	if (image != dxState.samplerImage[samplerIndex])
	{


		assert( image == NULL || image->texture.basemap != NULL );
		if (image)
		{
#ifndef GFX_TOOLS
			if (r_logFile->current.integer)
				RB_LogPrint(va("---------- texture %i: %s\n", samplerIndex, image->name));
#endif

#line 964
			R_DX_CALL(dx.device->SetTexture( samplerIndex, image->texture.basemap ));
		}
		else
		{
			R_DX_CALL(dx.device->SetTexture( samplerIndex, 0 ));
		}
		dxState.samplerImage[samplerIndex] = image;
	}
	if (!image) return;
	if (!(samplerState & 0xf))
		samplerState |= backEnd.defaultSamplerState;
	diffSamplerState = samplerState ^ dxState.samplerState[samplerIndex];
	if (!diffSamplerState)
		return;
	if (diffSamplerState & 3)
	{
		DWORD minFilter, magFilter, prevMinFilter, prevMagFilter;
		RB_GetSamplerFilterModes(samplerState, &minFilter, &magFilter);
		RB_GetSamplerFilterModes(dxState.samplerState[samplerIndex], &prevMinFilter, &prevMagFilter);

		if (minFilter != prevMinFilter)
			R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_MINFILTER, minFilter ));
		if (magFilter != prevMagFilter)
			R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_MAGFILTER, magFilter ));
	}
	if (diffSamplerState & 0xc)
	{
		DWORD mipFilter = s_filterTable[(samplerState >> 2) & 3];

		assert( mipFilter == D3DTEXF_NONE || mipFilter == D3DTEXF_POINT || mipFilter == D3DTEXF_LINEAR );
		R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_MIPFILTER, mipFilter ));
	}
	if (diffSamplerState & 0x70)
	{
		if (diffSamplerState & 0x10)
		{
			DWORD address = (samplerState & 0x10) ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;

			R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_ADDRESSU, address ));
		}
		if (diffSamplerState & 0x20)
		{
			DWORD address = (samplerState & 0x20) ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
			R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_ADDRESSV, address ));
		}
		if (diffSamplerState & 0x40)
		{
			DWORD address = (samplerState & 0x40) ? D3DTADDRESS_CLAMP : D3DTADDRESS_WRAP;
			R_DX_CALL(dx.device->SetSamplerState( samplerIndex, D3DSAMP_ADDRESSW, address ));
		}
	}
	dxState.samplerState[samplerIndex] = samplerState;
}

void RB_UnbindImage(const GfxImage *image)
{
	int samplerIndex;

	for (samplerIndex = 0; samplerIndex < vidConfig.maxTextureMaps; samplerIndex++)
	{
		if (dxState.samplerImage[samplerIndex] == image)
			RB_SetSampler(samplerIndex, 0, NULL);
	}
}

void RB_UnbindAllImages()
{
	int samplerIndex;

	if (!dx.deviceLost)
	{
		for (samplerIndex = 0; samplerIndex < vidConfig.maxTextureMaps; samplerIndex++)
			RB_SetSampler(samplerIndex, 0, NULL);
	}
}

void RB_SetWorldMatrixForEntity(const GfxEntity *re)
{
#line 1051
	assert( re );
	assertMsg( Vec3IsNormalized( re->axis[0] ), va( "%g %g %g", re->axis[0][0], re->axis[0][1], re->axis[0][2] ) );
	assertMsg( Vec3IsNormalized( re->axis[1] ), va( "%g %g %g", re->axis[1][0], re->axis[1][1], re->axis[1][2] ) );
	assertMsg( Vec3IsNormalized( re->axis[2] ), va( "%g %g %g", re->axis[2][0], re->axis[2][1], re->axis[2][2] ) );
	MatrixSet44(backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m,
		re->origin, re->axis, re->scale);
	RB_ChangedWorldMatrix(re->scale);
}

GfxCodeMatrix *RB_GetActiveWorldMatrix()
{
	return &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world;
}

void RB_ChangedWorldMatrix(float worldScale)
{
	GfxCodeMatrices *activeMatrices;
	const dvar_t *rendererInUse;



	assert( worldScale );
	rendererInUse = r_rendererInUse;
	activeMatrices = RB_GetActiveCodeMatrices();
	activeMatrices->worldScale = worldScale;
	activeMatrices->world.valid[0] = 1;
	activeMatrices->world.valid[1] = 0;
	activeMatrices->world.valid[2] = 0;
	activeMatrices->world.valid[3] = 0;
	RB_InvalidateCodeMatrix(&activeMatrices->worldView);
	RB_InvalidateCodeMatrix(&activeMatrices->worldViewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorld);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorldView);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorldViewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->shadowLookupMatrix);
	RB_InvalidateCodeMatrix(&activeMatrices->lightGridLookupMatrix);
	RB_InvalidateCodeMatrix(&activeMatrices->worldOutdoorLookup);

	if (rendererInUse->current.integer == 2)
#line 1124
		R_DX_CALL(dx.device->SetTransform( (D3DTRANSFORMSTATETYPE)(0 + 256), &activeMatrices->world.matrix[0] ));
}

void RB_SetViewMatrix(const D3DMATRIX *matrix)
{
	GfxCodeMatrices *activeMatrices;
#line 1133
	assert( matrix );
	activeMatrices = RB_GetActiveCodeMatrices();
	activeMatrices->view.matrix[0] = *matrix;
	activeMatrices->view.valid[0] = 1;
	activeMatrices->view.valid[1] = 0;
	activeMatrices->view.valid[2] = 0;
	activeMatrices->view.valid[3] = 0;
	RB_InvalidateCodeMatrix(&activeMatrices->worldView);
	RB_InvalidateCodeMatrix(&activeMatrices->viewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->worldViewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorldView);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorldViewProjection);

	if (RB_UsingDx7Renderer())
#line 1170
		R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, matrix ));
}

void RB_SetViewMatrixForWDx7(float w)
{
	D3DMATRIX transform;
	transform = backEnd.viewParms->viewMatrix;
#line 1181
	sanity( transform._14 == 0 );
	sanity( transform._24 == 0 );
	sanity( transform._34 == 0 );
	sanity( transform._44 == 1 );
	transform._44 = w;
	R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, &transform ));
}
// original name unknown

void RB_ProjectionMatrixChanged()
{
	GfxCodeMatrices *activeMatrices;
	const dvar_t *rendererInUse;

	activeMatrices = RB_GetActiveCodeMatrices();
	rendererInUse = r_rendererInUse;
	activeMatrices->projection.valid[0] = 1;
	activeMatrices->projection.valid[1] = 0;
	activeMatrices->projection.valid[2] = 0;
	activeMatrices->projection.valid[3] = 0;
	RB_InvalidateCodeMatrix(&activeMatrices->viewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->worldViewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorldViewProjection);
	if (rendererInUse->current.integer == 2)
#line 1219
		R_DX_CALL(dx.device->SetTransform( D3DTS_PROJECTION, &activeMatrices->projection.matrix[0] ));
}

void RB_SetProjectionMatrix(const D3DMATRIX *matrix)
{
#line 1228
	assert( matrix );
	memcpy(&RB_GetActiveCodeMatrices()->projection.matrix[0], matrix, sizeof(D3DMATRIX));
	RB_ProjectionMatrixChanged();
}

void RB_SetDepthHackNearClip(float nearClip)
{
	RB_GetActiveCodeMatrices()->projection.matrix[0]._43 = -nearClip;
	RB_ProjectionMatrixChanged();
}

void RB_SetShadowLookupMatrix(const D3DMATRIX *matrix)
{
	GfxCodeMatrix *lookup = &backEnd.codeMatrixStack[0].shadowLookupMatrix;
	backEnd.shadowLookupMatrix = *matrix;
#line 1251
	assert( backEnd.codeMatrixStackLevel == 0 );
	lookup->valid[0] = false;
	lookup->valid[1] = false;
	lookup->valid[2] = false;
	lookup->valid[3] = false;
}
// original name unknown

static void RB_CopyViewParmsMatrices(const GfxViewParms *viewParms)
{
	GfxCodeMatrices *activeMatrices;

	activeMatrices = RB_GetActiveCodeMatrices();
	activeMatrices->view.matrix[0] = viewParms->viewMatrix;
	activeMatrices->projection.matrix[0] = viewParms->projectionMatrix;
	activeMatrices->viewProjection.matrix[0] = viewParms->viewProjectionMatrix;
	activeMatrices->viewProjection.matrix[1] = viewParms->inverseViewProjectionMatrix;
}

void RB_SetMatricesForView(const GfxViewParms *viewParms)
{
	GfxCodeMatrices *activeMatrices;

#line 1355
	assert( viewParms );
	RB_CopyViewParmsMatrices(viewParms);
	activeMatrices = RB_GetActiveCodeMatrices();
	RB_ValidatePrimaryCodeMatrix(&activeMatrices->view);
	RB_ValidatePrimaryCodeMatrix(&activeMatrices->projection);
	RB_InvalidateCodeMatrix(&activeMatrices->worldView);
	activeMatrices->viewProjection.valid[0] = 1;
	activeMatrices->viewProjection.valid[1] = 1;
	activeMatrices->viewProjection.valid[2] = 0;
	activeMatrices->viewProjection.valid[3] = 0;
	RB_InvalidateCodeMatrix(&activeMatrices->worldViewProjection);
	RB_InvalidateCodeMatrix(&activeMatrices->normalizedWorldViewProjection);
	if (RB_UsingDx7Renderer())
	{

#line 1403
		R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, &viewParms->viewMatrix ));
		R_DX_CALL(dx.device->SetTransform( D3DTS_PROJECTION, &viewParms->projectionMatrix ));
	}
}

void RB_PushMatrixStack()
{


    assert( backEnd.codeMatrixStackLevel >= 0 && backEnd.codeMatrixStackLevel < ARRAY_COUNT( backEnd.codeMatrixStack ) - 1 );
    backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel + 1] =
        backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
    ++backEnd.codeMatrixStackLevel;
}

void RB_PopMatrixStack()
{

	assert( backEnd.codeMatrixStackLevel >= 1 && backEnd.codeMatrixStackLevel < ARRAY_COUNT( backEnd.codeMatrixStack ) );
	backEnd.codeMatrixStackLevel -= 1;
	if (!RB_UsingDx7Renderer())
		return;



	R_DX_CALL(dx.device->SetTransform( (D3DTRANSFORMSTATETYPE)(0 + 256), &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0] ));
	R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].view.matrix[0] ));
	R_DX_CALL(dx.device->SetTransform( D3DTS_PROJECTION, &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0] ));
}

void RB_InitSceneViewport()
{
	backEnd.sceneViewport.width = vidConfig.width;
	backEnd.sceneViewport.height = vidConfig.height;
}

bool RB_GetViewport(GfxViewport *outViewport)
{
#line 1457
	assertInt( backEnd.sceneViewport.width > 0, backEnd.sceneViewport.width );
	assertInt( backEnd.sceneViewport.height > 0, backEnd.sceneViewport.height );
	assertInt( dxState.renderTargetWidth > 0, dxState.renderTargetWidth );
	assertInt( dxState.renderTargetHeight > 0, dxState.renderTargetHeight );
	if (dxState.viewportBehavior == GFX_USE_VIEWPORT_FULL)
	{
		outViewport->x = 0;
		outViewport->y = 0;
		outViewport->width = dxState.renderTargetWidth;
		outViewport->height = dxState.renderTargetHeight;
		return true;
	}
	*outViewport = backEnd.sceneViewport;

#line 1483
	assertInt( outViewport->width > 0, outViewport->width );
	assertInt( outViewport->height > 0, outViewport->height );
	return true;
}

void RB_UpdateViewportConstants()
{
	GfxViewport viewport;
	float invRenderTargetSize[2];
	float viewportSize[2];
	float halfViewportSize[2];
	float viewportOffset[2];
	float viewportCenter[2];
	backEnd.projection2D = 0;
	backEnd.viewportIsDirty = 1;
#line 1502
	assertInt( dxState.renderTargetWidth > 0, dxState.renderTargetWidth );
	assertInt( dxState.renderTargetHeight > 0, dxState.renderTargetHeight );
	float invW = 1.0f / dxState.renderTargetWidth;
	float invH = 1.0f / dxState.renderTargetHeight;
	invRenderTargetSize[0] = invW;
	invRenderTargetSize[1] = invH;
	if (!RB_GetViewport(&viewport))
		return;
	viewportSize[0] = viewport.width * invW;
	viewportSize[1] = viewport.height * invH;
	halfViewportSize[0] = viewportSize[0] * 0.5f;
	halfViewportSize[1] = viewportSize[1] * 0.5f;
	viewportOffset[0] = viewport.x * invW;
	viewportOffset[1] = viewport.y * invH;
	viewportCenter[0] = viewportOffset[0] + viewportSize[0] * 0.5f;
	viewportCenter[1] = viewportOffset[1] + viewportSize[1] * 0.5f;
	VectorMA2(viewportCenter, 0.5f, invRenderTargetSize, viewportCenter);
#ifndef GFX_TOOLS
	RB_SetCodeConstant(43, dxState.renderTargetWidth, dxState.renderTargetHeight, invW, invH);
	RB_SetCodeConstant(46, halfViewportSize[0], -halfViewportSize[1], 0.0f, 1.0f);
	RB_SetCodeConstant(47, viewportCenter[0], viewportCenter[1], 0.0f, 0.0f);
#else
	RB_SetCodeConstantFromArgs(171, dxState.renderTargetWidth, dxState.renderTargetHeight, invW, invH);
	RB_SetCodeConstantFromArgs(174, halfViewportSize[0], -halfViewportSize[1], 0.0f, 1.0f);
	RB_SetCodeConstantFromArgs(175, viewportCenter[0], viewportCenter[1], 0.0f, 0.0f);
#endif
}

void RB_SetDepthRange(float nearValue, float farValue)
{
#line 1535
	assert( RB_IsStateChangeSafe() );
	if (dxState.viewport.MinZ == nearValue && dxState.viewport.MaxZ == farValue)
		return;
	dxState.viewport.MinZ = nearValue;
	dxState.viewport.MaxZ = farValue;


	R_DX_CALL(dx.device->SetViewport( &dxState.viewport ));
}

void RB_SetViewport(const GfxViewport *viewport)
{
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("Viewport at (%i, %i) with size %i x %i\n",
		               viewport->x, viewport->y, viewport->width, viewport->height));
#endif
#line 1550
	assertInt( viewport->x >= 0, viewport->x );
	assertInt( viewport->y >= 0, viewport->y );
	assertInt( viewport->width > 0, viewport->width );
	assertInt( viewport->height > 0, viewport->height );
	if ((DWORD)viewport->x == dxState.viewport.X && (DWORD)viewport->y == dxState.viewport.Y && (DWORD)viewport->width == dxState.viewport.Width && (DWORD)viewport->height == dxState.viewport.Height)
		return;
	dxState.viewport.X = viewport->x;
	dxState.viewport.Y = viewport->y;
	dxState.viewport.Width = viewport->width;
	dxState.viewport.Height = viewport->height;

	R_DX_CALL(dx.device->SetViewport( &dxState.viewport ));
}

void RB_UpdateViewport()
{
	GfxViewport viewport;



	assert( backEnd.viewportIsDirty );
	backEnd.viewportIsDirty = 0;


	assert( RB_IsStateChangeSafe() );
#ifndef GFX_TOOLS
	if (RB_GetViewport(&viewport))
	{
		dxState.viewportIsNull = 0;
#else
	dxState.viewportIsNull = !RB_GetViewport(&viewport);
	if (!dxState.viewportIsNull)
#endif
		RB_SetViewport(&viewport);
}
#ifndef GFX_TOOLS
	else
	{
		if (r_logFile->current.integer)
			RB_LogPrint("Viewport is NULL\n");
		dxState.viewportIsNull = 1;
	}
}
#endif
// original name unknown

GfxViewportBehavior RB_GetViewportBehavior()
{
#ifndef GFX_TOOLS
	return s_viewportBehaviorForRenderTarget[dxState.renderTargetId];
#else
	return GFX_USE_VIEWPORT_FULL;
#endif
}

void RB_SetRenderTarget(GfxRenderTargetId newTargetId)
{
	if (newTargetId == dxState.renderTargetId)
		return;
#ifndef GFX_TOOLS
	if (r_logFile->current.integer)
		RB_LogPrint(va("\n========== RB_SetRenderTarget( %i ) ==========\n\n", newTargetId));
#endif
#line 1604
	assert( RB_IsStateChangeSafe() );
	dxState.renderTargetId = newTargetId;
	if (dx.renderTargets[newTargetId].image)
		RB_UnbindImage(dx.renderTargets[newTargetId].image);
	if (dxState.renderTargetSurface != dx.renderTargets[newTargetId].colorSurface)
	{

#line 1620
		R_DX_CALL(dx.device->SetRenderTarget( 0, dx.renderTargets[newTargetId].colorSurface ));
		dxState.renderTargetSurface = dx.renderTargets[newTargetId].colorSurface;
		dxState.viewportBehavior = RB_GetViewportBehavior();
		dxState.renderTargetWidth = dx.renderTargets[newTargetId].width;
		dxState.renderTargetHeight = dx.renderTargets[newTargetId].height;
		assertInt( dxState.renderTargetWidth > 0, dxState.renderTargetWidth );
		assertInt( dxState.renderTargetHeight > 0, dxState.renderTargetHeight );
		dxState.viewport.X = 0;
		dxState.viewport.Y = 0;
		dxState.viewport.Width = dxState.renderTargetWidth;
		dxState.viewport.Height = dxState.renderTargetHeight;
		dxState.viewport.MinZ = 0.0f;
		dxState.viewport.MaxZ = 1.0f;
	}
	if (dxState.depthStencilSurface != dx.renderTargets[newTargetId].depthStencilSurface)
	{

#line 1639
		R_DX_CALL(dx.device->SetDepthStencilSurface( dx.renderTargets[newTargetId].depthStencilSurface ));
		dxState.depthStencilSurface = dx.renderTargets[newTargetId].depthStencilSurface;
	}
	RB_UpdateViewportConstants();
}


void RB_ClearPixelShader()
{
	RB_ChangePixelShader(0);

	sanity( dxState.pixelShader == NULL );
}

void RB_ClearVertexShader()
{
	RB_ChangeVertexShader(0);

	sanity( dxState.vertexShader == NULL );
}

void RB_ReleaseVertexDecl()
{
	RB_SetFVF(0);

	sanity( dxState.vertexDecl == NULL );
}

void RB_BindDefaultImages()
{
	for (int index = 0; index < 16; ++index)
		RB_SetSampler(index, dxState.samplerState[index], rgp.whiteImage);
}

void RB_InitImages()
{
	for (int index = 0; index < 16; ++index)
		RB_SetSampler(index, dxState.samplerState[index], rgp.whiteImage);
}
#ifdef GFX_TOOLS
bool RB_IsStateChangeSafe()
{
	if (tess.finishedFilling)
		return true;
	if (!tess.indexCount && !tess.optimizedIndexCount)
		return true;
	return false;
}
#endif

void RB_ChangeIndices(IDirect3DIndexBuffer9 *ib)
{
#line 1698
	assert( ib != dxState.indexBuffer );
	assert( dx.device );
	dxState.indexBufferDeselecting = dxState.indexBuffer;
	dxState.indexBuffer = ib;
	R_DX_CALL(dx.device->SetIndices( ib ));
	dxState.indexBufferDeselecting = NULL;
}

void RB_ChangeStreamSource(int streamIndex, IDirect3DVertexBuffer9 *vb, int vertexOffset, int vertexStride)
{

	assert( dxState.streams[streamIndex].vb != vb || dxState.streams[streamIndex].offset != vertexOffset || dxState.streams[streamIndex].stride != vertexStride );
	assert( dx.device );
	dxState.vertexBufferDeselecting = dxState.streams[streamIndex].vb;
	dxState.streams[streamIndex].vb = vb;
	dxState.streams[streamIndex].offset = vertexOffset;
	dxState.streams[streamIndex].stride = vertexStride;
	R_DX_CALL(dx.device->SetStreamSource( streamIndex, vb, vertexOffset, vertexStride ));
	dxState.vertexBufferDeselecting = NULL;
}

void RB_ClearAllStreamSources()
{
	for (int streamIndex = 0; streamIndex < 1; ++streamIndex)
		RB_SetStreamSource(streamIndex, NULL, 0, 0);
}

#ifdef GFX_TOOLS
// original name unknown
void RB_SetWindow(int windowIndex)
{
	dx.targetWindowIndex = windowIndex;
	vidConfig.width = dx.windows[windowIndex].width;
	vidConfig.height = dx.windows[windowIndex].height;
	dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].width = vidConfig.width;
	dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].height = vidConfig.height;
	dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].colorSurface->Release();
#line 1785
	R_DX_CALL(dx.windows[windowIndex].swapChain->GetBackBuffer( 0, D3DBACKBUFFER_TYPE_MONO, &dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].colorSurface ));
	dxState.renderTargetId = R_RENDERTARGET_NONE;
	dxState.renderTargetSurface = NULL;
	RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
}
#endif

int marker_rb_state;
