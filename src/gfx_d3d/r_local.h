#pragma once

#include <d3d9.h>
#include "ri.h"




typedef unsigned char Bool;

struct GfxImage;

enum GfxRenderTargetId
{
	R_RENDERTARGET_FRAME_BUFFER = 0,
	R_RENDERTARGET_RESOLVED_POST_SUN = 1,
	R_RENDERTARGET_RESOLVED_SCENE = 2,
	R_RENDERTARGET_DYNAMICSHADOWS = 3,
	R_RENDERTARGET_SHADOWCOOKIE = 4,
	R_RENDERTARGET_SHADOWCOOKIE_BLUR = 5,
#ifndef GFX_TOOLS
	R_RENDERTARGET_FLOAT_Z,
#endif
	R_RENDERTARGET_SAVED_SCREEN,
	R_RENDERTARGET_BLURRED_SCREEN,
	R_RENDERTARGET_GLOW_0,
	R_RENDERTARGET_GLOW_1,
	R_RENDERTARGET_PINGPONG_0,
	R_RENDERTARGET_PINGPONG_1,
	R_RENDERTARGET_COUNT,
	R_RENDERTARGET_NONE
};

enum RenderTargetUsage {
    RENDERTARGET_USAGE_RENDER = 0,
    RENDERTARGET_USAGE_TEXTURE = 1,
    RENDERTARGET_USAGE_READBACK = 2
};

struct GfxRenderTarget
{
    GfxImage *image;
    IDirect3DSurface9 *colorSurface;
    IDirect3DSurface9 *depthStencilSurface;
    int width;
    int height;
};

struct GfxWindowTarget
{
    HWND hwnd;
    IDirect3DSwapChain9 *swapChain;
    int width;
    int height;
};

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
#ifndef GFX_TOOLS
    int sunSpriteSamples;
#endif
    GfxRenderTarget renderTargets[R_RENDERTARGET_COUNT];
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
    // original names unknown
    Bool flushGpuQueryIssued;
#ifndef GFX_TOOLS
    volatile LONG frameData;
#endif
    Bool capsMinFilterBit;
    Bool capsMagFilterBit;
    int samplerMinFilter;
    int samplerMagFilter;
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
    r_vb_state_t skinnedCacheVbPool[SMP_FRAMES];
    r_vb_state_t dynamicVertexBufferPool[1];
    r_vb_state_t *dynamicVertexBuffer;
    IDirect3DVertexBuffer9 *particleCloudVertexBuffer;
    IDirect3DIndexBuffer9 *particleCloudIndexBuffer;
    byte *skinnedCacheLockAddr;
    IDirect3DVertexBuffer9 *smodelCacheVb;
    void *smodelCacheIndices;
    int dynamicBufferFrame;
    // original names unknown
    int smpFrame;
#ifndef GFX_TOOLS
    Bool haveThreadOwnership;
    Bool startedRenderThread;
#endif
};

extern DxGlobals dx;

#include <stdio.h>
#include <string.h>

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
extern "C" char *va(const char *format, ...);

int R_CheckDxCaps(const D3DCAPS9 *caps);












#ifdef GFX_TOOLS
template <class T> void R_ReleaseAndSetNULL(T *var, const char *fn, const char *filename, int line)
{
#line 192
	assert( var );
	int useCount = var->Release();

	assertMsg( !useCount, va( "%s (%i) %s->Release() failed: Leak!", filename, line, fn ) );
}
#endif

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

#define R_DX_STRING(call) #call
const char *R_ErrorDescription(HRESULT hr);

#ifdef GFX_TOOLS
extern int g_disableRendering;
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

#define R_RELEASE(T, var)                                       \
	do                                                          \
	{                                                           \
		(var)->Release();                                       \
		(var) = NULL;                                           \
	} while (alwaysfails)
#endif

enum GfxViewportBehavior
{
	GFX_USE_VIEWPORT_FOR_VIEW = 0,
	GFX_USE_VIEWPORT_FULL = 1
};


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
		union { D3DCOLOR packed; byte array[4]; } color;
		D3DFOGMODE mode;
		float start;
		float end;
		float density;
	} fog;
	#ifndef GFX_TOOLS
	// use unknown
	unsigned char reservedTail[4];
#endif
};

extern __declspec(align(128)) DxState dxState;

#define ROUND_TO_BYTE(dest, x) \
	{ \
		const double bias = 1.0 / (1 << 30); \
		int rounded; \
		float value = x; \
		__asm { fld value } \
		__asm { fadd bias } \
		__asm { fistp rounded } \
		dest = (byte)rounded; \
	}
