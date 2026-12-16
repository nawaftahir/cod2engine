// Renderer-private declarations for TUs that use the real Direct3D 9 interfaces.
#pragma once

#include <d3d9.h>
#include "ri.h"
#ifndef NO_HEADER_STATIC
#include "universal/q_header_static.h"
#endif

typedef unsigned char Bool;

struct GfxImage;

// Layout as in q_types.h; 20 bytes is consistent with dx.device 0x101d1bf8 / dx.inScene 0x101d492d.
struct GfxRenderTarget
{
    GfxImage *image;
    IDirect3DSurface9 *colorSurface;
    IDirect3DSurface9 *depthStencilSurface;
    int width;
    int height;
};

// Layout as in q_types.h
struct GfxWindowTarget
{
    HWND hwnd;
    IDirect3DSwapChain9 *swapChain;
    int width;
    int height;
};

// Mac 1.3 layout; Retail on PC 1.0 through hasTransparencyMsaa (maxAnisotropy 0x2d70 .. 0x2d7e, R_StoreDirect3DCaps).
struct r_ib_state_t
{
    int used;
    int total;
    IDirect3DIndexBuffer9 *buffer;
};

struct r_vb_state_t
{
    int used;
    int total;
    IDirect3DVertexBuffer9 *buffer;
};

struct DxGlobals
{
    HINSTANCE hinst;
    IDirect3D9 *d3d9;
    IDirect3DDevice9 *device;
    UINT adapterIndex;
    D3DFORMAT backBufferFormat;
    int displayModeCount;
    D3DDISPLAYMODE displayModes[256];
    const char *resolutionNameTable[257];
    const char *refreshRateNameTable[257];
    char modeText[5120];
    int gpuSync;
    D3DMULTISAMPLE_TYPE multiSampleType;
    DWORD multiSampleQuality;
    GfxRenderTarget renderTargets[12];
    IDirect3DSurface9 *singleSampleDepthStencilSurface;
    unsigned short cubemapShotRes;
    unsigned short cubemapShotPixelBorder;
    Bool deviceLost;
    Bool inScene;
    unsigned short feedbackWidth;
    unsigned short feedbackHeight;
    int targetWindowIndex;
    int windowCount;
#ifdef GFX_TOOLS
    GfxWindowTarget windows[4];
    int flushGpuQueryCount;
#else
    GfxWindowTarget windows[1];
#endif
    IDirect3DQuery9 *flushGpuQuery;
    int gpuSyncDelay;
#if GFX_VERSION >= 13
    // 1.3 layout, Retail offsets 2d60..2d74; names of the new fields unconfirmed
    Bool flushGpuQueryIssued;
    Bool capsMinFilterBit;  // TextureFilterCaps MINFANISOTROPIC, 2d6c
    Bool capsMagFilterBit;  // TextureFilterCaps MAGFANISOTROPIC, 2d6d
    int samplerMinFilter;  // set to 2 in rb_state when the bit is clear
    int samplerMagFilter;
#else
    int gpuSyncAlreadyWaited;
    Bool flushGpuQueryIssued;
#endif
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
    void *smodelCacheIndices;
    int dynamicBufferFrame;
#if GFX_VERSION < 13
    byte *tempSkinBuf;
    int tempSkinPos;
#else
    // 1.3 SMP state, Retail 101d49cc/d0/d1 (dx+2ddc..); names from KisakCOD r_glob
    int smpFrame;
#endif
};

extern DxGlobals dx;

#include <stdio.h>
#include <string.h>

// Mac 1.3 layout; only current (+8) is relied on.
union DvarValue
{
    Bool enabled;
    int integer;
    float value;
    float *vector;
    const char *string;
    unsigned char color[4];
};

union DvarLimits
{
    struct { int stringCount; const char **strings; } enumeration;
    struct { int min; int max; } integer;
    struct { float min; float max; } value;
    struct { float min; float max; } vector;
};

struct dvar_s
{
    const char *name;
    unsigned short flags;
    unsigned char type;
    Bool modified;
    DvarValue current;
    DvarValue latched;
    DvarValue reset;
    DvarLimits domain;
    dvar_s *next;
    dvar_s *hashNext;
};

// Mac 1.3 layout; Retail maxTextureSize..deviceSupportsGamma (vidConfig 0x101d4c6c, R_StoreDirect3DCaps).
struct vidConfig_t
{
    int width;
    int height;
    int displayFrequency;
    int isFullscreen;
    float aspectRatioWindow;
    float aspectRatioPixel;
    int maxTextureSize;
    int maxTextureMaps;
    int maxTextureCoords;
    int maxActiveLights;
    Bool deviceSupportsGamma;
};

extern vidConfig_t vidConfig;
extern const dvar_t *r_aaSamples;
extern const dvar_t *vid_xpos, *vid_ypos, *r_fullscreen, *r_monitor, *r_rendererPreference, *r_rendererInUse;
extern const dvar_t *r_mode;
extern const dvar_t *r_displayRefresh;
extern const dvar_t *r_anisotropy;
extern const dvar_t *r_aaAlpha;
void R_Error(errorParm_t code, const char *fmt, ...);
char *va(const char *format, ...);

int R_CheckDxCaps(const D3DCAPS9 *caps);

#ifdef GFX_TOOLS
// Releases the last reference of a D3D object; retail r_local.h lines 192 and 195.
template <class T> void R_ReleaseAndSetNULL(T *var, const char *fn, const char *filename, int line)
{
	assert( var );
	int useCount = var->Release();

	assertMsg( !useCount, va( "%s (%i) %s->Release() failed: Leak!", filename, line, fn ) );
}
#endif

struct r_logfile_globals_t
{
    FILE *fp;
};

extern const dvar_t *r_logFile;
extern r_logfile_globals_t r_logFileGlob;
extern int alwaysfails;

bool RB_IsLogging();
void RB_UpdateLogging();
void RB_LogPrint(const char *text);
void RB_LogPrintState_0(int stateBits0, int changedBits0);
void RB_LogPrintState_1(int stateBits1, int changedBits1);

// Mac 1.3 layout; Retail on PC 1.0: sizeof 0x24, semantic +0xa, track +0xc, width +0x18,
// height +0x1a, depth +0x1c, category +0x1e, name +0x20 (Image_Alloc 0x1000cc10, Image_Create2DTexture 0x1000ce80).
union GfxTexture
{
    IDirect3DBaseTexture9 *basemap;
    IDirect3DTexture9 *map;
    IDirect3DVolumeTexture9 *volmap;
    IDirect3DCubeTexture9 *cubemap;
};

struct Picmip
{
    unsigned char platform[2];
};

struct CardMemory
{
    int platform[2];
};

struct GfxImage
{
    int mapType;
    GfxTexture texture;
    Picmip picmip;
    unsigned char semantic;
    Bool noPicmip;
    unsigned char track;
    CardMemory cardMemory;
    unsigned short width;
    unsigned short height;
    unsigned short depth;
    unsigned char category;
    const char *name;
};

// Stringized after expansion, so the log shows D3D macros expanded.
#define R_DX_STRING(call) #call
#ifdef GFX_TOOLS
extern int g_disableRendering;
const char *R_ErrorDescription(HRESULT hr);
// The tools renderer reports a failed call instead of logging every call.
#define R_DX_CALL(call) \
	do \
	{ \
		do \
		{ \
			HRESULT hr = call; \
			if (hr < 0) \
			{ \
				do \
				{ \
					g_disableRendering = 1; \
					R_Error(ERR_FATAL, __FILE__ " (%i) " R_DX_STRING(call) " failed: %s\n", \
						__LINE__, R_ErrorDescription(hr)); \
				} while (alwaysfails); \
			} \
		} while (alwaysfails); \
	} while (alwaysfails)

// Same, for a call whose result is used afterwards.
#define R_DX_CALL_HR(hr, call) \
	do \
	{ \
		do \
		{ \
			hr = call; \
			if (hr < 0) \
			{ \
				do \
				{ \
					g_disableRendering = 1; \
					R_Error(ERR_FATAL, __FILE__ " (%i) " R_DX_STRING(call) " failed: %s\n", \
						__LINE__, R_ErrorDescription(hr)); \
				} while (alwaysfails); \
			} \
		} while (alwaysfails); \
	} while (alwaysfails)

#define R_RELEASE(T, var)                                       \
	do                                                          \
	{                                                           \
		T *varCopy = var;                                       \
		var = NULL;                                             \
		R_ReleaseAndSetNULL(varCopy, #var, __FILE__, __LINE__); \
	} while (alwaysfails)
#else
#define R_DX_CALL(call)                                         \
	do                                                          \
	{                                                           \
		RB_LogPrint(R_DX_STRING(call) "\n");                    \
		call;                                                   \
	} while (alwaysfails)
#endif

// Layout as in q_types.h
enum GfxRenderTargetId
{
	R_RENDERTARGET_FRAME_BUFFER = 0,
	R_RENDERTARGET_RESOLVED_POST_SUN = 1,
	R_RENDERTARGET_RESOLVED_SCENE = 2,
	R_RENDERTARGET_DYNAMICSHADOWS = 3,
	R_RENDERTARGET_SHADOWCOOKIE = 4,
	R_RENDERTARGET_SHADOWCOOKIE_BLUR = 5,
#ifdef GFX_TOOLS
	R_RENDERTARGET_SAVED_SCREEN = 6,
	R_RENDERTARGET_BLURRED_SCREEN = 7,
	R_RENDERTARGET_GLOW_0 = 8,
	R_RENDERTARGET_GLOW_1 = 9,
	R_RENDERTARGET_PINGPONG_0 = 10,
	R_RENDERTARGET_PINGPONG_1 = 11,
	R_RENDERTARGET_COUNT = 12,
	R_RENDERTARGET_NONE = 13
#else
	R_RENDERTARGET_FLOAT_Z = 6,
	R_RENDERTARGET_SAVED_SCREEN = 7,
	R_RENDERTARGET_BLURRED_SCREEN = 8,
	R_RENDERTARGET_GLOW_0 = 9,
	R_RENDERTARGET_GLOW_1 = 10,
	R_RENDERTARGET_PINGPONG_0 = 11,
	R_RENDERTARGET_PINGPONG_1 = 12,
	R_RENDERTARGET_COUNT = 13,
	R_RENDERTARGET_NONE = 14
#endif
};

enum GfxViewportBehavior
{
	GFX_USE_VIEWPORT_FOR_VIEW = 0,
	GFX_USE_VIEWPORT_FULL = 1
};

// Mac 1.3 layout; Retail on PC 1.0 at 0x10764680 (pixelShaderConsts +0x1000, refStateBits +0x2000,
// genTexCoords +0x2095, renderTargetId +0x2098, viewport +0x20b0, pixelShader +0x2138).
// Enumerators, not macros: retail D3D logs print these names unexpanded.
enum
{
	DXS0_BLENDOP_RGB_SHIFT = 8,
	DXS0_ATEST_DISABLE = 0x800,
	DXS0_CULL_SHIFT = 14,
	DXS0_CULL_MASK = 0xc000,
	DXS0_BLENDOP_ALPHA_SHIFT = 24,
	DXS0_FOG = 0x20000000,
	DXS0_RENORMALIZE = 0x40000000,
	DXS0_POLYMODE_LINE = 0x80000000,
	DXS_BLENDOP_MASK = 7
};

struct DxState
{
	float vertexShaderConsts[256][4];
	float pixelShaderConsts[256][4];
	int refStateBits[2];
	int activeStateBits[2];
	int stencilRefValue;
#ifdef GFX_TOOLS
	struct
	{
		bool RB_ChangeState;
		bool RB_ChangeGenTexCoords;
		bool RB_ChangeColorStageState;
		bool RB_ChangeAlphaStageState;
	} allowed;
#endif
	int refColorStageBits[8];
	int refAlphaStageBits[8];
	int activeColorStageBits[8];
	int activeAlphaStageBits[8];
	Bool gridLighting;
	unsigned char genTexCoords[2];
	GfxRenderTargetId renderTargetId;
	int renderTargetWidth;
	int renderTargetHeight;
	GfxViewportBehavior viewportBehavior;
	IDirect3DSurface9 *renderTargetSurface;
	IDirect3DSurface9 *depthStencilSurface;
	D3DVIEWPORT9 viewport;
	Bool viewportIsNull;
	IDirect3DIndexBuffer9 *indexBuffer;
	struct
	{
		IDirect3DVertexBuffer9 *vb;
		int offset;
		int stride;
	} streams[1];
	IDirect3DIndexBuffer9 *volatile indexBufferDeselecting;
	IDirect3DVertexBuffer9 *volatile vertexBufferDeselecting;
	unsigned char samplerState[16];
	const GfxImage *samplerImage[16];
	DWORD textureColorArg;
	IDirect3DPixelShader9 *pixelShader;
	IDirect3DVertexShader9 *vertexShader;
	IDirect3DVertexDeclaration9 *vertexDecl;
	DWORD fvf;
	unsigned char alphaRef;
	D3DCOLOR textureFactor;
	D3DCOLOR ambientColor;
	int clipPlaneCount;
	struct
	{
#ifdef GFX_TOOLS
		union { D3DCOLOR packed; byte array[4]; } color;
#else
		D3DCOLOR color;
#endif
		D3DFOGMODE mode;
		float start;
		float end;
		float density;
	} fog;
	// PINNED1003c2a4 clears0x2170 bytes; the last4 bytes have no identified use.
#ifndef GFX_TOOLS
	unsigned char reservedTail[4];
#endif
};

extern __declspec(align(128)) DxState dxState;

