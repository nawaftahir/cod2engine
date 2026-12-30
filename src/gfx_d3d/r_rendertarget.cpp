#include "r_local.h"
#include <dxerr9.h>
#include "universal/com_math.h"

#include "gfx.h"
#include "r_image.h"
IDirect3DSurface9 *Image_GetSurface(GfxImage *);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
void R_GetFrameBufferDepthStencilRes(int *width, int *height);
extern "C" char *va(const char *format, ...);
extern const dvar_t *r_zFeather;

void R_ShutdownRenderTargets();
#ifndef GFX_TOOLS
static
#endif
const char *R_DescribeFormat(D3DFORMAT format);
TOOLS_STATIC void R_InitFrameBuffer(GfxRenderTarget *renderTarget);
IDirect3DSurface9 *R_AssignSingleSampleDepthStencilSurface();
static IDirect3DSurface9 *R_AssignShadowCookieDepthStencilSurface();

extern "C" __declspec(dllimport) int __stdcall GetSystemMetrics(int nIndex);
const char *R_DescribeFormat(D3DFORMAT format);
IDirect3DSurface9 *R_AssignSingleSampleDepthStencilSurface();
static IDirect3DSurface9 *R_AssignShadowCookieDepthStencilSurface();
TOOLS_STATIC void R_InitFrameBuffer(GfxRenderTarget *renderTarget);
void R_ShutdownRenderTargets();
static inline void R_InitRenderTargetImage(int imageProgId, RenderTargetSize width, RenderTargetSize height, D3DFORMAT format, RenderTargetUsage usage, GfxRenderTarget *renderTarget);
static inline void R_InitAndTrackRenderTargetImage(int imageProgId, RenderTargetSize width, RenderTargetSize height, D3DFORMAT format, RenderTargetUsage usage, GfxRenderTarget *renderTarget);
TOOLS_STATIC void R_InitShadowCookieRenderTarget(GfxRenderTarget *renderTarget);
TOOLS_STATIC void R_InitShadowCookieBlurRenderTarget(GfxRenderTarget *renderTarget);
static void R_InitFullscreenRenderTargetImage(int imageProgId, int picmip, D3DFORMAT format, RenderTargetUsage usage, GfxRenderTarget *renderTarget);
static void R_InitMainFrameBuffer();
static void R_LogFrameBufferFormat();
void R_InitRenderTargets();
void R_GetFrameBufferDepthStencilRes(int *width, int *height);

#ifndef GFX_TOOLS
extern const dvar_t *r_zFeather;
extern "C" const char *__stdcall DXGetErrorDescription9A(HRESULT hr);
#define R_ErrorDescription DXGetErrorDescription9A
enum { FLOAT_Z_IMAGES = 1 };
#define GAME_FORCEINLINE __forceinline
#else
#define GAME_FORCEINLINE
enum { FLOAT_Z_IMAGES = 0 };
#endif

#ifndef GFX_TOOLS
#define AssertUninitializedRenderTarget(renderTarget)
#else
void AssertUninitializedRenderTarget(const GfxRenderTarget *renderTarget)
{
#line 41
    assert( renderTarget );
    assert( renderTarget->image == NULL );
    assert( renderTarget->colorSurface == NULL );
    assert( renderTarget->depthStencilSurface == NULL );
    assert( renderTarget->width == 0 );
    assert( renderTarget->height == 0 );
}
#endif

const char *R_DescribeFormat(D3DFORMAT format)
{
    switch (format)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_A8B8G8R8:
        return "24-bit color with 8-bit alpha";
    case D3DFMT_R5G6B5:
        return "16-bit color";
    case D3DFMT_A1R5G5B5:
        return "15-bit color with 1-bit alpha";
    case D3DFMT_D24S8:
        return "24-bit depth with 8-bit stencil";
    case D3DFMT_D15S1:
        return "15-bit depth with 1-bit stencil";
    case D3DFMT_D16_LOCKABLE:
    case D3DFMT_D16:
        return "16-bit depth without stencil";
    case D3DFMT_D24X8:
        return "24-bit depth without stencil";
    default:
        return va("unknown format 0x%08x", format);
    }
}

void R_GetFrameBufferDepthStencilRes(int *width, int *height)
{
    int virtualWidth;
    int virtualHeight;
    int screenWidth;
    int screenHeight;

#line 96
    assert( dx.device );
    if (vidConfig.isFullscreen)
    {
#ifdef GFX_TOOLS
        int w = *(const volatile int *)&vidConfig.width;
        *width = w;
        int h = *(const volatile int *)&vidConfig.height;
        *height = h;
#else
        int modeWidth = vidConfig.width;
        int modeHeight = vidConfig.height;
        *width = modeWidth;
        *height = modeHeight;
#endif
        return;
    }
    virtualWidth = GetSystemMetrics(78);
    virtualHeight = GetSystemMetrics(79);
    screenWidth = GetSystemMetrics(0);
    screenHeight = GetSystemMetrics(1);
    *width = I_max(virtualWidth, screenWidth);
    *height = I_max(virtualHeight, screenHeight);
}

IDirect3DSurface9 *R_AssignSingleSampleDepthStencilSurface()
{
    int width;
    int height;
    HRESULT hr;

    if (!dx.singleSampleDepthStencilSurface && !dx.multiSampleType)
        dx.singleSampleDepthStencilSurface = dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].depthStencilSurface;
    if (dx.singleSampleDepthStencilSurface)
    {
        dx.singleSampleDepthStencilSurface->AddRef();
        return dx.singleSampleDepthStencilSurface;
    }
    R_GetFrameBufferDepthStencilRes(&width, &height);
    hr = dx.device->CreateDepthStencilSurface(width, height, D3DFMT_D24S8, D3DMULTISAMPLE_NONE, 0, FALSE, &dx.singleSampleDepthStencilSurface, NULL);
    if (FAILED(hr))
        Com_Error(ERR_FATAL, "Couldn't create a %i x %i depth-stencil surface: %s\n", width, height, R_ErrorDescription(hr));
#line 152
    assert( dx.singleSampleDepthStencilSurface );
    return dx.singleSampleDepthStencilSurface;
}

static IDirect3DSurface9 *R_AssignShadowCookieDepthStencilSurface()
{
    IDirect3DSurface9 *depthStencilSurface;
    HRESULT hr;

    if (dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].depthStencilSurface)
    {
        dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].depthStencilSurface->AddRef();
        return dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].depthStencilSurface;
    }
    hr = dx.device->CreateDepthStencilSurface(128, 128, D3DFMT_D24S8, D3DMULTISAMPLE_NONE, 0, FALSE, &depthStencilSurface, NULL);
    if (FAILED(hr))
        Com_Error(ERR_FATAL, "Couldn't create a %i x %i depth-stencil surface: %s\n", 128, 128, R_ErrorDescription(hr));
#line 186
    sanity( depthStencilSurface );
    return depthStencilSurface;
}


TOOLS_STATIC void R_InitFrameBuffer(GfxRenderTarget *renderTarget) // original name unknown
{
    int width;
    int height;
    HRESULT hr;
#line 198
    assert( renderTarget );
    renderTarget->width = vidConfig.width;
    renderTarget->height = vidConfig.height;
    hr = dx.device->GetSwapChain(0, &dx.windows[0].swapChain);
    if (FAILED(hr))
        Com_Error(ERR_FATAL, "Couldn't get an interface to the swap chain: %s\n", R_ErrorDescription(hr));

#line 206
    R_DX_CALL( dx.device->GetBackBuffer( 0, 0, D3DBACKBUFFER_TYPE_MONO, &renderTarget->colorSurface ) );
    assert( renderTarget->colorSurface );
    R_GetFrameBufferDepthStencilRes(&width, &height);
    hr = dx.device->CreateDepthStencilSurface(width, height, D3DFMT_D24S8, dx.multiSampleType, dx.multiSampleQuality, FALSE, &renderTarget->depthStencilSurface, NULL);
    if (FAILED(hr))
        Com_Error(ERR_FATAL, "Couldn't create a %i x %i depth-stencil surface: %s\n", width, height, R_ErrorDescription(hr));
}

// original name unknown
static void R_InitMainFrameBuffer()
{
    R_InitFrameBuffer(&dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER]);
}

static inline void R_InitRenderTargetImage(int imageProgId, RenderTargetSize width, RenderTargetSize height, D3DFORMAT format, RenderTargetUsage usage, GfxRenderTarget *renderTarget)
{
    AssertUninitializedRenderTarget(renderTarget);
#line 348
    assertInt( width > 0, width );
    assertInt( height > 0, height );

    renderTarget->image = Image_AllocProg(imageProgId, 6);
    sanity( renderTarget->image );
    if (usage == RENDERTARGET_USAGE_READBACK)
        Image_SetupSystem(renderTarget->image, width, height, format);
    else
        Image_SetupRenderTarget(renderTarget->image, width, height, format);
    renderTarget->colorSurface = Image_GetSurface(renderTarget->image);
    renderTarget->width = (unsigned short)width;
    renderTarget->height = (unsigned short)height;
}


static inline void R_InitAndTrackRenderTargetImage(int imageProgId, RenderTargetSize width, RenderTargetSize height, D3DFORMAT format, RenderTargetUsage usage, GfxRenderTarget *renderTarget)
{
    R_InitRenderTargetImage(imageProgId, width, height, format, usage, renderTarget);
    Image_TrackTexture(renderTarget->image, 3, format, (unsigned short)width, (unsigned short)height, 1);
}

static GAME_FORCEINLINE void R_InitFullscreenRenderTargetImage(int imageProgType, int picmip, D3DFORMAT format, RenderTargetUsage usage, GfxRenderTarget *renderTarget)
{
    int width;
    int height;

    width = 1 > (vidConfig.width >> picmip) ? 1 : vidConfig.width >> picmip;
    height = 1 > (vidConfig.height >> picmip) ? 1 : vidConfig.height >> picmip;

    R_InitRenderTargetImage(imageProgType, width, height, format, usage, renderTarget);
    if (usage == RENDERTARGET_USAGE_RENDER)
        renderTarget->depthStencilSurface = R_AssignSingleSampleDepthStencilSurface();
    Image_TrackFullscreenTexture(renderTarget->image, picmip, format);
}

// original names unknown
TOOLS_STATIC void R_InitShadowCookieRenderTarget(GfxRenderTarget *renderTarget)
{
    AssertUninitializedRenderTarget(renderTarget);
    R_InitAndTrackRenderTargetImage(1, 128, 128, D3DFMT_A8R8G8B8, RENDERTARGET_USAGE_RENDER, renderTarget);
#line 455
    sanity( renderTarget->colorSurface );
    renderTarget->depthStencilSurface = R_AssignShadowCookieDepthStencilSurface();
}

TOOLS_STATIC void R_InitShadowCookieBlurRenderTarget(GfxRenderTarget *renderTarget)
{
    AssertUninitializedRenderTarget(renderTarget);
    R_InitAndTrackRenderTargetImage(2, 128, 128, D3DFMT_A8R8G8B8, RENDERTARGET_USAGE_RENDER, renderTarget);
    renderTarget->depthStencilSurface = R_AssignShadowCookieDepthStencilSurface();
}

// original name unknown
static void R_LogFrameBufferFormat()
{
    D3DSURFACE_DESC desc;

    ri.Printf(0, "Requested frame buffer to be %s\n", R_DescribeFormat(D3DFMT_A8R8G8B8));
    dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].colorSurface->GetDesc(&desc);
    dx.backBufferFormat = desc.Format;
#line 479
    assert( dx.backBufferFormat != D3DFMT_UNKNOWN );
    ri.Printf(0, "DirectX returned a frame buffer that is %s\n", R_DescribeFormat(dx.backBufferFormat));
}


void R_InitRenderTargets()
{
    R_InitMainFrameBuffer();
    R_LogFrameBufferFormat();
#ifndef GFX_TOOLS
    if (r_rendererInUse->current.integer != GFX_RENDERER_DX7 && r_zFeather->current.enabled)
        R_InitFullscreenRenderTargetImage(3, 0, D3DFMT_R32F, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_FLOAT_Z]);
#endif
    R_InitFullscreenRenderTargetImage(0, 0, dx.backBufferFormat, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_DYNAMICSHADOWS]);
    R_InitFullscreenRenderTargetImage(8 + FLOAT_Z_IMAGES, 0, dx.backBufferFormat, RENDERTARGET_USAGE_TEXTURE, &dx.renderTargets[R_RENDERTARGET_RESOLVED_POST_SUN]);
    R_InitFullscreenRenderTargetImage(9 + FLOAT_Z_IMAGES, 0, dx.backBufferFormat, RENDERTARGET_USAGE_TEXTURE, &dx.renderTargets[R_RENDERTARGET_RESOLVED_SCENE]);
    R_InitFullscreenRenderTargetImage(10 + FLOAT_Z_IMAGES, 0, dx.backBufferFormat, RENDERTARGET_USAGE_TEXTURE, &dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN]);
    R_InitShadowCookieRenderTarget(&dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE]);
    R_InitShadowCookieBlurRenderTarget(&dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE_BLUR]);
    R_InitFullscreenRenderTargetImage(3 + FLOAT_Z_IMAGES, 2, dx.backBufferFormat, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_BLURRED_SCREEN]);
    R_InitFullscreenRenderTargetImage(4 + FLOAT_Z_IMAGES, 2, dx.backBufferFormat, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_GLOW_0]);
    R_InitFullscreenRenderTargetImage(5 + FLOAT_Z_IMAGES, 2, dx.backBufferFormat, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_GLOW_1]);
    R_InitFullscreenRenderTargetImage(6 + FLOAT_Z_IMAGES, 2, dx.backBufferFormat, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_PINGPONG_0]);
    R_InitFullscreenRenderTargetImage(7 + FLOAT_Z_IMAGES, 2, dx.backBufferFormat, RENDERTARGET_USAGE_RENDER, &dx.renderTargets[R_RENDERTARGET_PINGPONG_1]);
}

void R_ShutdownRenderTargets()
{
    for (int index = 0; index < R_RENDERTARGET_COUNT; ++index)
    {
        GfxRenderTarget *target = &dx.renderTargets[index];
        if (target->colorSurface)
            target->colorSurface->Release();
        if (target->depthStencilSurface)
            target->depthStencilSurface->Release();
        if (target->image)
            Image_Release(target->image);
    }
    memset(dx.renderTargets, 0, sizeof(dx.renderTargets));
    dx.singleSampleDepthStencilSurface = 0;
}

int marker_r_rendertarget;
