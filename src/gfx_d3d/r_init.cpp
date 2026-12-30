#include "r_local.h"
#include <dxerr9.h>
#include <float.h>
#include <stdlib.h>
#include <stddef.h>
#include <algorithm>
#include "gfx.h"
#include "r_material_globals.h"
#include "r_refapi.h"
#include "r_init.h"
#ifdef GFX_TOOLS
int g_disableRendering;
int alwaysfails = 0;
DxGlobals dx;
__declspec(align(128)) r_global_permanent_t rgp;
refimport_t ri;
vidConfig_t vidConfig;
__declspec(align(128)) r_globals_t rg;
#else
refimport_t ri;
__declspec(align(128)) r_globals_t rg;
int g_disableRendering;
int alwaysfails = 0;
__declspec(align(128)) r_global_permanent_t rgp;
DxGlobals dx;
vidConfig_t vidConfig;
#endif

extern const dvar_t *r_smp_backend_allowed;
extern const dvar_t *r_gamma;
void R_ReleaseThreadOwnership();
extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern __declspec(align(128)) DxState dxState;
extern DebugGlobals debugGlobals;
void R_FatalInitError(const char *msg)
{
	ri.Printf(0, "********** DirectX returned an unrecoverable error code during initialization  **********\n");
	ri.Printf(0, "********** Initialization also happens while playing if DirectX loses a device **********\n");
	ri.Printf(0, "********** Consult the readme for how to continue from this problem            **********\n");
	ri.Printf(0, "\n%s\n", msg);
	ri.Sys_DirectXFatalError();
}
void R_FatalLockError(HRESULT hr)
{
	ri.Printf(0, "********** DirectX failed a call to lock a vertex buffer or an index buffer **********\n");
	ri.Printf(0, "********** error information:  %s\n", R_ErrorDescription(hr));
	ri.Sys_DirectXFatalError();
}
#ifndef GFX_TOOLS

void R_ReleaseAndSetNULL(IUnknown *var, const char *fn, const char *filename, int line)
{
	if (var->Release())
		R_Error(ERR_FATAL, "%s (%i) %s->Release() failed: Leak!\n", filename, line, fn);
}
#endif

const char *R_ErrorDescription(HRESULT hr)
{
	return DXGetErrorDescription9(hr);
}
#ifdef GFX_TOOLS

// original name unknown
void R_ReleaseChecked(IUnknown *var, const char *fn, const char *filename, int line)
{
#line 160
	assert( var );
	if (var->Release())
		R_Error(ERR_FATAL, "%s (%i) %s->Release() failed: Leak!\n", filename, line, fn);
}
#endif

static void R_SetupAntiAliasing(const GfxWindowParms *wndParms)
{
	DWORD qualityLevels;
	int samples;

#line 190
	assert( wndParms );
	assertInt( wndParms->aaSamples >= 1 && wndParms->aaSamples <= 4, wndParms->aaSamples );
	samples = wndParms->aaSamples;
	while (samples > 1)
	{
		dx.multiSampleType = (D3DMULTISAMPLE_TYPE)samples;
		if (dx.d3d9->CheckDeviceMultiSampleType(0, D3DDEVTYPE_HAL,
			D3DFMT_A8R8G8B8, !wndParms->fullscreen, dx.multiSampleType, &qualityLevels) >= 0)
		{
			dx.multiSampleQuality = qualityLevels - 1;
			return;
		}
		--samples;
	}
	dx.multiSampleType = D3DMULTISAMPLE_NONE;
	dx.multiSampleQuality = 0;
}

static void R_SetD3DPresentParameters(D3DPRESENT_PARAMETERS *d3dpp, const GfxWindowParms *wndParms)
{
#line 235
	assert( d3dpp );
	assert( wndParms );
	R_SetupAntiAliasing(wndParms);
	memset(d3dpp, 0, sizeof(*d3dpp));
	d3dpp->BackBufferWidth = wndParms->width;
	d3dpp->BackBufferHeight = wndParms->height;
	d3dpp->BackBufferFormat = D3DFMT_A8R8G8B8;
	d3dpp->BackBufferCount = 1;
	d3dpp->MultiSampleType = dx.multiSampleType;
	d3dpp->MultiSampleQuality = dx.multiSampleQuality;
	d3dpp->SwapEffect = D3DSWAPEFFECT_DISCARD;
	d3dpp->EnableAutoDepthStencil = 0;
	d3dpp->AutoDepthStencilFormat = D3DFMT_D24S8;
	d3dpp->PresentationInterval = r_swapInterval->current.enabled ?
		D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;

#line 271
	assert( wndParms->hwnd );
	d3dpp->hDeviceWindow = wndParms->hwnd;
	d3dpp->Flags = 0;
	if (wndParms->fullscreen)
	{
		d3dpp->Windowed = 0;
		d3dpp->FullScreen_RefreshRateInHz = wndParms->hz;
	}
	else
	{
		d3dpp->Windowed = 1;
		d3dpp->FullScreen_RefreshRateInHz = 0;
	}
}

static void R_GetMonitorDimensions(int *width, int *height)
{
#line 294
	assert( width );
	assert( height );
	if (vidConfig.isFullscreen)
	{
		MONITORINFO info;
		HMONITOR monitor = dx.d3d9->GetAdapterMonitor(dx.adapterIndex);
		info.cbSize = sizeof(info);
		if (GetMonitorInfoA(monitor, &info))
		{
			*width = info.rcMonitor.right - info.rcMonitor.left;
			*height = info.rcMonitor.bottom - info.rcMonitor.top;
			return;
		}
		*width = GetSystemMetrics(0);
		*height = GetSystemMetrics(1);
		if (*width > 0 && *height > 0)
			return;
	}
	*width = vidConfig.width;
	*height = vidConfig.height;
}


static void R_StoreWindowSettings(const GfxWindowParms *wndParms)
{
	int width;
	int height;
	int aspectRatio;

#line 334
	assert( r_aspectRatio );
	vidConfig.width = wndParms->width;
	vidConfig.height = wndParms->height;
	vidConfig.displayFrequency = wndParms->hz;
	vidConfig.isFullscreen = wndParms->fullscreen;
	switch (r_aspectRatio->current.integer)
	{
	case 0:
		R_GetMonitorDimensions(&width, &height);
		aspectRatio = I_fround((float)height * 16.0f / width);
#ifndef GFX_TOOLS
		if (aspectRatio == 10)
			goto aspect16x10;
		if (aspectRatio >= 10)
			goto aspect4x3;
	case 3:
		vidConfig.aspectRatioWindow = 16.0f / 9.0f;
		break;
	case 1:
aspect4x3:
		vidConfig.aspectRatioWindow = 4.0f / 3.0f;
		break;
	case 2:
aspect16x10:
		vidConfig.aspectRatioWindow = 16.0f / 10.0f;
		break;
#else
		if (aspectRatio == 10)
			vidConfig.aspectRatioWindow = 16.0f / 10.0f;
		else if (aspectRatio < 10)
			vidConfig.aspectRatioWindow = 16.0f / 9.0f;
		else
			vidConfig.aspectRatioWindow = 4.0f / 3.0f;
		break;
	case 1:
		vidConfig.aspectRatioWindow = 4.0f / 3.0f;
		break;
	case 2:
		vidConfig.aspectRatioWindow = 16.0f / 10.0f;
		break;
	case 3:
		vidConfig.aspectRatioWindow = 16.0f / 9.0f;
		break;
#endif
	default:

#line 367
		sanityFail( va( "unhandled case, aspectRatio = %i\n", r_aspectRatio->current.integer ) );
		break;
	}
	vidConfig.aspectRatioPixel = (float)vidConfig.height * vidConfig.aspectRatioWindow / vidConfig.width;
}

static void R_GetDirect3DCaps(UINT adapter, D3DCAPS9 *caps)
{
	HRESULT hr;
	int attempt;
#line 393
	assert( dx.d3d9 );
	attempt = 0;
	do
	{
		hr = dx.d3d9->GetDeviceCaps(adapter, D3DDEVTYPE_HAL, caps);
		if (hr >= 0)
			return;
		Sleep(100);
		++attempt;
	} while (attempt != 20);
	R_FatalInitError(va("GetDeviceCaps failed: %s", R_ErrorDescription(hr)));
}

static const char *R_DescribeRenderer(int technology)
{
#line 417
	assertInt( technology == GFX_RENDERER_DX7 || technology == GFX_RENDERER_DX9, technology );
	return technology == GFX_RENDERER_DX9 ? "Direct3D 9" : "Direct3D 7";
}

static void R_PickRenderer(const D3DCAPS9 *caps)
{
	int allowedPaths;
	int selected;
	int renderer;

	ri.Printf(0, "Pixel shader version is %i.%i\n",
		((const byte *)&caps->PixelShaderVersion)[1], ((const byte *)&caps->PixelShaderVersion)[0]);
	ri.Printf(0, "Vertex shader version is %i.%i\n",
		((const byte *)&caps->VertexShaderVersion)[1], ((const byte *)&caps->VertexShaderVersion)[0]);
	allowedPaths = R_CheckDxCaps(caps);
	selected = 0;
	for (renderer = 2; renderer; --renderer)
	{
		if (allowedPaths & (1 << renderer))
		{
			selected = renderer;
			ri.Printf(0, "%s code path is available.\n", R_DescribeRenderer(renderer));
		}
	}
	if (!selected)
		ri.Error(ERR_FATAL, "No valid rendering code path detected.\n");
	if (r_rendererPreference->current.integer)
	{
		if (allowedPaths & (1 << r_rendererPreference->current.integer))
		{
			selected = r_rendererPreference->current.integer;
			ri.Printf(0, "Using %s code path because r_rendererPreference is set to %s.\n",
				R_DescribeRenderer(selected), ri.Dvar_EnumToString((dvar_t *)r_rendererPreference));
		}
		else
			ri.Printf(0, "Using %s code path because the requested %s code path is unavailable.\n",
				R_DescribeRenderer(selected), R_DescribeRenderer(r_rendererPreference->current.integer));
	}
	else
		ri.Printf(0, "Using %s code path because it is the best available path on this hardware.\n",
			R_DescribeRenderer(selected));
	ri.Dvar_SetInt(r_rendererInUse, selected);
}


static Bool R_CheckTransparencyMsaa(UINT adapter)
{
	if (r_aaSamples->current.integer == 1)
		return false;
	return dx.d3d9->CheckDeviceFormat(adapter, D3DDEVTYPE_HAL, D3DFMT_A8R8G8B8,
		0, D3DRTYPE_SURFACE, (D3DFORMAT)MAKEFOURCC('S', 'S', 'A', 'A')) == 0;
}

static void R_StoreDirect3DCaps(UINT adapter)
{
	D3DCAPS9 caps;

	R_GetDirect3DCaps(adapter, &caps);
	R_PickRenderer(&caps);
	if ((int)(caps.MaxTextureHeight - caps.MaxTextureWidth) >= 0)
		vidConfig.maxTextureSize = caps.MaxTextureWidth;
	else
		vidConfig.maxTextureSize = caps.MaxTextureHeight;
	vidConfig.maxTextureMaps = caps.MaxSimultaneousTextures;
	vidConfig.maxTextureCoords = caps.MaxTextureBlendStages;
	vidConfig.maxActiveLights = caps.MaxActiveLights;
	vidConfig.deviceSupportsGamma = (caps.Caps2 >> 17) & 1;
#line 504
	sanityInt( vidConfig.maxTextureMaps <= 16, vidConfig.maxTextureMaps );
	dx.maxClipPlanes = 6;
	if ((int)(caps.MaxUserClipPlanes - 6) < 0)
		dx.maxClipPlanes = caps.MaxUserClipPlanes;
	dx.capsMinFilterBit = (caps.TextureFilterCaps >> 10) & 1;
	dx.capsMagFilterBit = (caps.TextureFilterCaps >> 26) & 1;
	dx.maxAnisotropy = caps.MaxAnisotropy;
	dx.stencilTwoSided = (caps.StencilCaps >> 8) & 1;
	dx.stencilWrap = (caps.StencilCaps & 0xc0) == 0xc0;
	dx.slopeScaleDepthBias = (caps.RasterCaps >> 25) & 1;
	dx.canMipCubemaps = (caps.TextureCaps >> 16) & 1;
	dx.hasBlendOp = (caps.PrimitiveMiscCaps >> 11) & 1;
	dx.hasSeparateAlphaBlend = (caps.PrimitiveMiscCaps >> 17) & 1;
	dx.hasTransparencyMsaa = R_CheckTransparencyMsaa(adapter);
}

static void R_AllocDynamicVertexBuffer(r_vb_state_t *vb, int bytes)
{
#line 525
	assert( vb );
	vb->used = 0;
	vb->total = bytes;
	HRESULT result = dx.device->CreateVertexBuffer(bytes,
		D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &vb->buffer, 0);
	if (result < 0)
		R_FatalInitError(va("Couldn't create a %i-byte dynamic vertex buffer: %s",
			bytes, R_ErrorDescription(result)));
}

static void R_AllocDynamicIndexBuffer(r_ib_state_t *ib, int bytes)
{
#line 550
	assert( ib );
	ib->used = 0;
	ib->total = bytes;
	HRESULT result = dx.device->CreateIndexBuffer(bytes,
		D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &ib->buffer, 0);
	if (result < 0)
		R_FatalInitError(va("Couldn't create a %i-byte dynamic index buffer: %s",
			bytes, R_ErrorDescription(result)));
}
#ifndef GFX_TOOLS
void R_InitTempSkinBuf();
void R_ShutdownTempSkinBuf();
#endif
static void R_CreateDynamicBuffers()
{
	for (int bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicVertexBufferPool); ++bufferIter)
		R_AllocDynamicVertexBuffer(&dx.dynamicVertexBufferPool[bufferIter], R_DynamicVertexSize() << 15);
	dx.dynamicVertexBuffer = &dx.dynamicVertexBufferPool[0];
	for (int cacheIter = 0; cacheIter != (int)ARRAY_COUNT(dx.skinnedCacheVbPool); ++cacheIter)
		R_AllocDynamicVertexBuffer(&dx.skinnedCacheVbPool[cacheIter], R_DynamicVertexSize() << 17);
	for (int indexIter = 0; indexIter < ARRAY_COUNT(dx.dynamicIndexBufferPool); ++indexIter)
		R_AllocDynamicIndexBuffer(&dx.dynamicIndexBufferPool[indexIter], 0x200000);
	dx.dynamicIndexBuffer = &dx.dynamicIndexBufferPool[0];
	R_InitTempSkinBuf();
}
void R_FinishStaticIndexBuffer(IDirect3DIndexBuffer9 *ib);
void *R_AllocStaticVertexBuffer(IDirect3DVertexBuffer9 **vb, int sizeInBytes);
void R_FinishStaticVertexBuffer(IDirect3DVertexBuffer9 *vb);
void *R_AllocStaticIndexBuffer(IDirect3DIndexBuffer9 **ib, int sizeInBytes);
struct ParticleCloudVertex
{
	float xyz[3];
	float uv[2];
};

static void R_CreateParticleCloudBuffer()
{
	const float quadTexCoords[4][2] = { { 0, 0 }, { 0, 1 }, { 1, 0 }, { 1, 1 } };
	const unsigned short quadIndices[6] = { 0, 1, 2, 2, 1, 3 };
	ParticleCloudVertex *particleVerticesIter;
	unsigned short *particleIndicesIter;
	int x;
	int y;
	int z;
	int particleId;
	int vertIter;
	int indIter;
	float xyz[3];

	particleVerticesIter = (ParticleCloudVertex *)R_AllocStaticVertexBuffer(&dx.particleCloudVertexBuffer, 4096 * sizeof(ParticleCloudVertex));
	particleIndicesIter = (unsigned short *)R_AllocStaticIndexBuffer(&dx.particleCloudIndexBuffer, 6144 * sizeof(unsigned short));
	for (x = 0; x != 8; ++x)
	{
		for (y = 0; y != 8; ++y)
		{
			for (z = 0; z != 16; ++z)
			{
				particleId = (x * 8 + y) * 16 + z;
				xyz[0] = (rand() * (1.0f / 32767.0f) + x) * 0.25f - 1.0f;
				xyz[1] = (rand() * (1.0f / 32767.0f) + y) * 0.25f - 1.0f;
				xyz[2] = (rand() * (1.0f / 32767.0f) + z) * 0.125f - 1.0f;
				for (vertIter = 0; vertIter != 4; ++vertIter)
				{
					particleVerticesIter->xyz[0] = xyz[0];
					particleVerticesIter->xyz[1] = xyz[1];
					particleVerticesIter->xyz[2] = xyz[2];
					particleVerticesIter->uv[0] = quadTexCoords[vertIter][0];
					particleVerticesIter->uv[1] = quadTexCoords[vertIter][1];
					++particleVerticesIter;
				}
				for (indIter = 0; indIter != 6; ++indIter)
				{
					*particleIndicesIter = quadIndices[indIter] + particleId * 4;
#line 654
					assert( static_cast< int >( quadIndices[indIter] ) + particleId * 4 == static_cast< int >( *particleIndicesIter ) );
					++particleIndicesIter;
				}
			}
		}
	}
	R_FinishStaticIndexBuffer(dx.particleCloudIndexBuffer);
	R_FinishStaticVertexBuffer(dx.particleCloudVertexBuffer);
}
#ifdef GFX_TOOLS

static void R_DestroyDynamicBuffers()
{
	int bufferIter;

	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicIndexBufferPool); ++bufferIter)
	{
		if (dx.dynamicIndexBufferPool[bufferIter].buffer)
#line 698
			R_RELEASE( IDirect3DIndexBuffer9, dx.dynamicIndexBufferPool[bufferIter].buffer );
	}
	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicVertexBufferPool); ++bufferIter)
	{

		if (dx.dynamicVertexBufferPool[bufferIter].buffer)
#line 705
			R_RELEASE( IDirect3DVertexBuffer9, dx.dynamicVertexBufferPool[bufferIter].buffer );
	}
	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.skinnedCacheVbPool); ++bufferIter)
	{

		if (dx.skinnedCacheVbPool[bufferIter].buffer)
#line 712
			R_RELEASE( IDirect3DVertexBuffer9, dx.skinnedCacheVbPool[bufferIter].buffer );
	}
	R_ShutdownTempSkinBuf();
}
#endif

static void R_DestroyParticleCloudBuffer()
{
	if (dx.particleCloudVertexBuffer)
	{
		R_FreeStaticVertexBuffer(dx.particleCloudVertexBuffer);
		dx.particleCloudVertexBuffer = NULL;
	}
	if (dx.particleCloudIndexBuffer)
	{
		R_FreeStaticIndexBuffer(dx.particleCloudIndexBuffer);
		dx.particleCloudIndexBuffer = NULL;
	}
}
#ifndef GFX_TOOLS

void R_DestroyDynamicBuffers()
{
	if (dx.dynamicIndexBufferPool[0].buffer)
		do
		{
			dx.dynamicIndexBufferPool[0].buffer->Release();
			dx.dynamicIndexBufferPool[0].buffer = 0;
		} while (alwaysfails);
	if (dx.dynamicVertexBufferPool[0].buffer)
		do
		{
			dx.dynamicVertexBufferPool[0].buffer->Release();
			dx.dynamicVertexBufferPool[0].buffer = 0;
		} while (alwaysfails);
	for (int index = 0; index != 2; ++index)
		if (dx.skinnedCacheVbPool[index].buffer)
			do
			{
				dx.skinnedCacheVbPool[index].buffer->Release();
				dx.skinnedCacheVbPool[index].buffer = 0;
			} while (alwaysfails);
	R_ShutdownTempSkinBuf();
}

void R_InitGamma()
{
	ri.Dvar_SetModified(r_gamma);
}

#pragma intrinsic(pow)

static void R_CalcGammaRamp(GfxGammaRamp *gammaTable)
{
	float inverseGamma = 1.0f / r_gamma->current.value;
	int index = 0;
	int linearValue = 0;
	int remaining = 256;
	unsigned short *entry = gammaTable->entries;
	do
	{
		int value;
		if (inverseGamma == 1.0f)
			value = linearValue;
		else
			value = I_fround((float)(pow(index * (1.0f / 255.0f), inverseGamma) * 65535.0f));
		linearValue += 257;
		*entry = (unsigned short)value;
		++index;
		++entry;
	} while (--remaining);
}
#pragma function(pow)

void RB_SetGammaRamp(const GfxGammaRamp *gammaTable);


void R_SetColorMappings()
{
	GfxGammaRamp gammaTable;
	if (vidConfig.deviceSupportsGamma)
	{
		R_CalcGammaRamp(&gammaTable);
		RB_SetGammaRamp(&gammaTable);
	}
}

void R_GammaCorrect(int bufferSize, byte *buffer)
{
	GfxGammaRamp gammaTable;
	R_CalcGammaRamp(&gammaTable);
	for (int index = 0; index < bufferSize; ++index)
		buffer[index] = (byte)(gammaTable.entries[buffer[index]] * 255 / 65535);
}
#endif
void R_InitImages();
void Material_Init();
GfxLightDef *R_RegisterLightDef(const char *name);
void R_InitLightDefs();
void R_InitSystems()
{
	R_InitImages();
	Material_Init();
#ifdef GFX_TOOLS
	R_InitFonts();
#endif
	R_InitLoadWater();
	R_InitLightDefs();
	R_ClearFogs();
	R_InitDebug();
	rg.registered = 1;
#ifndef GFX_TOOLS
	dx.startedRenderThread = 1;
#endif
}

static void R_FinishAttachingToWindow(const GfxWindowParms *wndParms)
{
#line 831
	assertInt( dx.windowCount >= 0 && dx.windowCount < R_MAX_WINDOWS, dx.windowCount );
	assert( dx.windows[dx.windowCount].swapChain );
	dx.windows[dx.windowCount].hwnd = wndParms->hwnd;
	dx.windows[dx.windowCount].width = wndParms->width;
	dx.windows[dx.windowCount].height = wndParms->height;
	++dx.windowCount;
}
void R_InitRenderTargets();
void R_InitStaticModelCache();
void RB_SetInitialState();
static Bool R_CreateForInitOrReset()
{
	HRESULT hr;
	int viewIndex;
	int queryIndex;

	ri.Printf(0, "Initializing render targets...\n");
	R_InitRenderTargets();
#ifndef GFX_TOOLS
	ri.Printf(0, "Initializing static model cache...\n");
	R_InitStaticModelCache();
#endif
	ri.Printf(0, "Initializing dynamic buffers...\n");
	R_CreateDynamicBuffers();
	ri.Printf(0, "Initializing particle cloud buffer...\n");
	R_CreateParticleCloudBuffer();
	ri.Printf(0, "Creating Direct3D queries...\n");
	dx.flushGpuQueryIssued = 0;
#ifdef GFX_TOOLS
	dx.flushGpuQueryCount = 0;
#endif
	hr = dx.device->CreateQuery(D3DQUERYTYPE_EVENT, &dx.flushGpuQuery);
	if (hr < 0)
	{
		ri.Printf(0, "Event query creation failed: %s (0x%08x)\n", R_ErrorDescription(hr), hr);
		return 0;
	}
	for (viewIndex = 0; viewIndex < (int)ARRAY_COUNT(sunFlareArray); ++viewIndex)
	{
		for (queryIndex = 0; queryIndex < 2; ++queryIndex)
		{
			hr = dx.device->CreateQuery(D3DQUERYTYPE_OCCLUSION, &sunFlareArray[viewIndex].sunQuery[queryIndex]);
			if (hr < 0)
				ri.Printf(0, "Occlusion query creation failed: %s (0x%08x)\n", R_ErrorDescription(hr), hr);
			sunFlareArray[viewIndex].sunQueryIssued[queryIndex] = 0;
		}
	}
	ri.Printf(0, "Setting initial state...\n");
	RB_SetInitialState();
	return 1;
}
void R_ShutdownRenderTargets();
void R_FlushStaticModelCache();
void R_ShutdownStaticModelCache();
static void R_ReleaseForShutdownOrReset()
{
	int windowIndex;
	int viewIndex;
	int queryIndex;

	for (windowIndex = 0; windowIndex < dx.windowCount; ++windowIndex)
#line 901
		R_RELEASE( IDirect3DSwapChain9, dx.windows[windowIndex].swapChain );
	R_ShutdownRenderTargets();
#ifndef GFX_TOOLS
	R_ShutdownStaticModelCache();
#endif
	R_DestroyDynamicBuffers();
	R_DestroyParticleCloudBuffer();

#line 910
	assert( !dx.smodelCacheVb );

	if (dx.flushGpuQuery)
		R_RELEASE( IDirect3DQuery9, dx.flushGpuQuery );
	for (viewIndex = 0; viewIndex < ARRAY_COUNT(sunFlareArray); ++viewIndex)
	{
		for (queryIndex = 0; queryIndex < 2; ++queryIndex)
		{

			if (sunFlareArray[viewIndex].sunQuery[queryIndex])
				R_RELEASE( IDirect3DQuery9, sunFlareArray[viewIndex].sunQuery[queryIndex] );
		}
	}
}

struct GfxResolution { int width; int height; };

static bool R_DisplayModeLess(const D3DDISPLAYMODE &mode0, const D3DDISPLAYMODE &mode1)
{
	if (mode0.Width > mode1.Width)
		return false;
	if (mode0.Width < mode1.Width)
		return true;
	if (mode0.Height > mode1.Height)
		return false;
	if (mode0.Height < mode1.Height)
		return true;
	return mode0.RefreshRate < mode1.RefreshRate;
}

static int R_AddValidRefreshRate(int count, int *rates, int rate)
{
	int index;
	for (index = 0; index < count; ++index)
		if (rates[index] == rate)
			return count;
	for (index = count; index > 0 && rates[index - 1] > rate; --index)
		rates[index] = rates[index - 1];
	rates[index] = rate;
	return count + 1;
}

static int R_AddValidResolution(int resolutionCount, GfxResolution *resolutions, int width, int height)
{
#line 967
	assertInt( resolutionCount >= 0, resolutionCount );
	if (resolutionCount > 0 && resolutions[resolutionCount - 1].width == width && resolutions[resolutionCount - 1].height == height)
		return resolutionCount;
	if (width < 640 || height < 480)
		return resolutionCount;
	resolutions[resolutionCount].width = width;
	resolutions[resolutionCount].height = height;
	return resolutionCount + 1;
}

static void R_EnumDisplayModes(UINT adapter)
{
	int refreshRates[256];
	GfxResolution resolutions[256];
	unsigned int modeCount;
	unsigned int index;
	int resolutionCount;
	int refreshCount;
	int defaultIndex;
	int defaultRefresh;
	int i;
	char *text;

	modeCount = dx.d3d9->GetAdapterModeCount(adapter, D3DFMT_X8R8G8B8);
	dx.displayModeCount = 0;
	for (index = 0; index < modeCount; ++index)
	{
		if ((unsigned int)dx.displayModeCount >= 256)
			break;
		if (dx.d3d9->EnumAdapterModes(adapter, D3DFMT_X8R8G8B8, index,
			&dx.displayModes[dx.displayModeCount]) >= 0)
		{
			if (!dx.displayModes[dx.displayModeCount].RefreshRate)
				dx.displayModes[dx.displayModeCount].RefreshRate = 60;
			++dx.displayModeCount;
		}
	}
	std::sort(dx.displayModes, dx.displayModes + dx.displayModeCount, R_DisplayModeLess);
	resolutionCount = 0;
	refreshCount = 0;
	for (index = 0; index < (unsigned int)dx.displayModeCount; ++index)
	{
		resolutionCount = R_AddValidResolution(resolutionCount, resolutions,
			dx.displayModes[index].Width, dx.displayModes[index].Height);
		refreshCount = R_AddValidRefreshRate(refreshCount, refreshRates, dx.displayModes[index].RefreshRate);
	}
	text = dx.modeText;
	if (!resolutionCount)
		R_FatalInitError(va("No valid resolutions of %i x %i or above found", 640, 480));
	defaultIndex = 0;
	for (i = 0; i < resolutionCount; ++i)
	{
		dx.resolutionNameTable[i] = text;
		text += sprintf(text, "%ix%i", resolutions[i].width, resolutions[i].height) + 1;
		if (resolutions[defaultIndex].width < 640 || resolutions[defaultIndex].height < 480)
			defaultIndex = i;
	}
	dx.resolutionNameTable[i] = 0;
	r_mode = ri.Dvar_RegisterEnum("r_mode", dx.resolutionNameTable, defaultIndex, 0x2021);
	defaultRefresh = 0;
	for (i = 0; i < refreshCount; ++i)
	{
		dx.refreshRateNameTable[i] = text;
		text += sprintf(text, "%i Hz", refreshRates[i]) + 1;
		if (refreshRates[defaultRefresh] < 60)
			defaultRefresh = i;
	}
	dx.refreshRateNameTable[i] = 0;
	r_displayRefresh = ri.Dvar_RegisterEnum("r_displayRefresh", dx.refreshRateNameTable, defaultRefresh, 0x2021);
}

static D3DDEVTYPE R_GetDeviceType()
{
#ifdef GFX_TOOLS
	D3DADAPTER_IDENTIFIER9 id;

	if (dx.d3d9->GetAdapterIdentifier(dx.adapterIndex, 0, &id) >= 0 && !strcmp(id.Description, "NVIDIA NVPerfHUD"))
		return D3DDEVTYPE_REF;
#endif
	return D3DDEVTYPE_HAL;
}

static HRESULT R_CreateDeviceInternal(HWND hwnd, DWORD behavior, D3DPRESENT_PARAMETERS *present)
{
	HRESULT result;
	for (;;)
	{
		ri.Printf(0, "Creating Direct3D device...\n");
		int attempt = 0;
		do
		{
			result = dx.d3d9->CreateDevice(dx.adapterIndex, R_GetDeviceType(),
				hwnd, behavior, present, &dx.device);
			if (result >= 0)
				return result;
			Sleep(100);
			++attempt;
		} while (attempt != 20);
		if (!dx.adapterIndex)
			return result;
		dx.adapterIndex = 0;
	}
}

struct GfxEnumMonitors
{
	int monitorIndex;
	HMONITOR foundMonitor;
};

static BOOL CALLBACK R_MonitorEnumCallback(HMONITOR monitorHandle, HDC hdc, LPRECT rect, LPARAM userData)
{
	GfxEnumMonitors *enumData = (GfxEnumMonitors *)userData;

	if (--enumData->monitorIndex == 0)
	{
		enumData->foundMonitor = monitorHandle;
		return 0;
	}
	return 1;
}

static HMONITOR R_ChooseMonitor()
{
	POINT pt;
	GfxEnumMonitors enumData;

	if (r_fullscreen->current.enabled)
	{
		enumData.monitorIndex = r_monitor->current.integer;
		enumData.foundMonitor = 0;
		EnumDisplayMonitors(0, 0, R_MonitorEnumCallback, (LPARAM)&enumData);
		if (enumData.foundMonitor)
			return enumData.foundMonitor;
	}
	pt.x = vid_xpos->current.integer;
	pt.y = vid_ypos->current.integer;
	return MonitorFromPoint(pt, 1);
}

static unsigned int R_ChooseAdapter()
{
	D3DADAPTER_IDENTIFIER9 id;
	HMONITOR monitor;
	unsigned int adapterCount;
	unsigned int adapterIndex;
	unsigned int foundAdapter;

	monitor = R_ChooseMonitor();
	foundAdapter = 0;
	adapterCount = dx.d3d9->GetAdapterCount();
	for (adapterIndex = 0; adapterIndex < adapterCount; ++adapterIndex)
	{
		if (monitor)
		{
			if (dx.d3d9->GetAdapterMonitor(adapterIndex) != monitor)
				continue;
			foundAdapter = adapterIndex;
		}
#ifdef GFX_TOOLS
		if (dx.d3d9->GetAdapterIdentifier(adapterIndex, 0, &id) >= 0 && !strcmp(id.Description, "NVIDIA NVPerfHUD"))
			return adapterIndex;
#endif
	}
	return foundAdapter;
}

static bool R_PreCreateWindow()
{
	if (!dx.d3d9)
	{
		ri.Printf(0, "Getting Direct3D 9 interface...\n");
		dx.d3d9 = Direct3DCreate9(D3D_SDK_VERSION);
		if (!dx.d3d9)
		{
			ri.Printf(0, "Direct3D 9 failed to initialize\n");
			return false;
		}
	}
	else
	{
#line 1193
		sanityFail( "D3D re-initialized before being shutdown" );
	}
	dx.adapterIndex = R_ChooseAdapter();
	R_StoreDirect3DCaps(dx.adapterIndex);
	R_EnumDisplayModes(dx.adapterIndex);
	return true;
}

void R_UpdateGpuSyncType()
{
	if (r_multiGpu->current.enabled)
		dx.gpuSync = 0;
	else
		dx.gpuSync = r_gpuSync->current.integer;
}

Bool R_CreateDevice(const GfxWindowParms *wndParms)
{
	D3DPRESENT_PARAMETERS d3dpp;
	HWND hwnd;
	HRESULT hr;
#ifndef GFX_TOOLS
	DWORD behavior;
#endif

#line 1222
	assert( wndParms );

	assert( dx.windowCount == 0 );
	assert( wndParms->hwnd );
	hwnd = wndParms->hwnd;

#line 1233
	assert( dx.device == NULL );
	R_SetD3DPresentParameters(&d3dpp, wndParms);
#ifdef GFX_TOOLS
	hr = R_CreateDeviceInternal(hwnd, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &d3dpp);
#else
	r_smp_backend_allowed = ri.Dvar_FindVar("r_smp_backend_allowed");
	behavior = r_smp_backend_allowed->current.enabled
		? D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED
		: D3DCREATE_HARDWARE_VERTEXPROCESSING;
	hr = R_CreateDeviceInternal(hwnd, behavior, &d3dpp);
	dx.haveThreadOwnership = 1;
#endif
	R_RestoreFpuControl();
	if (hr < 0)
	{
		ri.Printf(0, "Couldn't create a Direct3D device: %s\n", R_ErrorDescription(hr));
		return 0;
	}

#line 1267
	sanity( dx.device );
	dx.deviceLost = 0;
	R_UpdateGpuSyncType();
	R_StoreWindowSettings(wndParms);
#ifdef GFX_TOOLS
	RB_InitSceneViewport();
#else
	backEnd.sceneViewport.width = vidConfig.width;
	backEnd.sceneViewport.height = vidConfig.height;
#endif
	if (!R_CreateForInitOrReset())
		return 0;
#ifndef GFX_TOOLS
	ri.Dvar_SetModified(r_gamma);
#endif
	R_InitSystems();
	R_FinishAttachingToWindow(wndParms);
#ifndef GFX_TOOLS
	if (r_smp_backend_allowed->current.enabled)
	{
		R_ReleaseThreadOwnership();
		ri.Sys_ResumeThread(1);
	}
#endif
	return 1;
}
#ifdef GFX_TOOLS


static void R_CreateSwapChains(const GfxWindowParms *wndParms)
{
	D3DPRESENT_PARAMETERS d3dpp;
	HRESULT hr;
#line 1552
	assert( dx.windowCount >= 0 && dx.windowCount <= R_MAX_WINDOWS );
	assert( dx.d3d9 != NULL );
	assert( dx.device != NULL );
	if (dx.windowCount == R_MAX_WINDOWS)
		R_Error(ERR_FATAL, "R_MAX_WINDOWS (%i) exceeded", R_MAX_WINDOWS);
	R_SetD3DPresentParameters(&d3dpp, wndParms);
	hr = dx.device->CreateAdditionalSwapChain(&d3dpp, &dx.windows[dx.windowCount].swapChain);
	if (hr < 0)
		R_Error(ERR_FATAL, "Couldn't create an additional swap chain: %s\n", R_ErrorDescription(hr));
	R_FinishAttachingToWindow(wndParms);
}

void R_InitRendererForWindow(HWND hwnd)
{
	RECT rect;
	GfxWindowParms wndParms;

	GetClientRect(hwnd, &rect);
	wndParms.hwnd = hwnd;
	wndParms.x = rect.left;
	wndParms.y = rect.top;
	wndParms.width = rect.right - rect.left;
	wndParms.height = rect.bottom - rect.top;
	wndParms.hz = 0;
	wndParms.fullscreen = 0;
	wndParms.aaSamples = 1;
	if (dx.windowCount)
		R_CreateSwapChains(&wndParms);
	else if (!R_CreateDevice(&wndParms))
		R_Error(ERR_FATAL, "Couldn't attach to window");
}

Bool R_SetupRendertarget_CheckDevice(HWND hwnd)
{
	int windowIndex;

#line 1603
	assert( hwnd );
	assert( dx.device );
	if (dx.targetWindowIndex >= 0 || g_disableRendering)
		return 0;
	if (!dx.deviceLost && dx.device->TestCooperativeLevel() < 0)
		dx.deviceLost = 1;
	if (dx.deviceLost)
	{
		if (!R_RecoverLostDevice())
			return 0;

#line 1618
		sanity( !dx.deviceLost );
	}
	for (windowIndex = 0; windowIndex < dx.windowCount; ++windowIndex)
	{
		if (dx.windows[windowIndex].hwnd == hwnd)
		{
			if (dx.windows[windowIndex].width <= 0 || dx.windows[windowIndex].height <= 0)
				return 0;
			RB_SetWindow(windowIndex);
			return 1;
		}
	}

#line 1632
	assertFail( "invalid hwnd" );
	return 0;
}

void R_CheckTargetWindow(HWND hwnd)
{
#line 1639
	assert( dx.targetWindowIndex >= 0 );
	assert( dx.windows[dx.targetWindowIndex].hwnd == hwnd );
	dx.targetWindowIndex = -1;
}

void R_ResizeWindow(HWND hwnd, int width, int height)
{
	D3DPRESENT_PARAMETERS d3dpp;
	GfxWindowParms wndParms;
	int windowIndex;

#line 1651
	assert( hwnd );
	if (!width || !height)
		return;
	for (windowIndex = 0; windowIndex < dx.windowCount; ++windowIndex)
	{
		if (dx.windows[windowIndex].hwnd == hwnd)
		{
			wndParms.hwnd = hwnd;
			wndParms.fullscreen = 0;
			wndParms.width = width;
			wndParms.height = height;
			wndParms.aaSamples = 1;
			R_SetD3DPresentParameters(&d3dpp, &wndParms);

			R_DX_CALL( dx.windows[windowIndex].swapChain->Release() );
			R_DX_CALL( dx.device->CreateAdditionalSwapChain( &d3dpp, &dx.windows[windowIndex].swapChain ) );
			dx.windows[windowIndex].width = width;
			dx.windows[windowIndex].height = height;
			return;
		}
	}

#line 1674
	assertFail( "invalid hwnd" );
}

void R_EnableRendering()
{
#line 1680
	assert( g_disableRendering > 0 );
	--g_disableRendering;
}

void R_DisableRendering()
{
	++g_disableRendering;
}
#else

Bool R_CreateGameWindow(GfxWindowParms *parms)
{
	DWORD extendedStyle;
	DWORD style;
	if (parms->fullscreen)
	{
		ri.Printf(0, "Attempting %i x %i fullscreen with 32 bpp at %i hz\n",
			parms->width, parms->height, parms->hz);
		extendedStyle = WS_EX_TOPMOST;
		style = WS_POPUP;
	}
	else
	{
		ri.Printf(0, "Attempting %i x %i window at (%i, %i)\n",
			parms->width, parms->height, parms->x, parms->y);
		extendedStyle = 0;
		style = WS_CAPTION | WS_SYSMENU;
	}
	RECT rect;
	rect.left = 0;
	rect.right = parms->width;
	rect.top = 0;
	rect.bottom = parms->height;
	AdjustWindowRectEx(&rect, style, FALSE, extendedStyle);
	HINSTANCE instance = GetModuleHandleA(0);
#ifdef COD2SP
	parms->hwnd = CreateWindowExA(extendedStyle, "CoD2", "Call of Duty 2",
#else
	parms->hwnd = CreateWindowExA(extendedStyle, "CoD2", "Call of Duty 2 Multiplayer",
#endif
		style, parms->x, parms->y, rect.right - rect.left, rect.bottom - rect.top,
		0, 0, instance, 0);
	if (!parms->hwnd)
	{
		ri.Printf(0, "Couldn't create a window.\n");
		return 0;
	}
	ri.Printf(0, "Game window successfully created.\n");
	return 1;
}

static Bool R_SetUpWindow(GfxWindowParms *parms) // original name unknown
{
	if (!R_CreateGameWindow(parms))
		return 0;
	if (!R_CreateDevice(parms))
		return 0;
	ri.Sys_HideSplashWindow();
	dx.targetWindowIndex = 0;
	ShowWindow(parms->hwnd, SW_SHOW);
	return 1;
}

int R_ClosestRefreshRateForMode(int width, int height, int hz)
{
	int low = 0;
	int high = dx.displayModeCount - 1;
	while (low <= high)
	{
		int middle = (high + low) / 2;
		int difference = (int)dx.displayModes[middle].Width - width;
		if (!difference)
			difference = (int)dx.displayModes[middle].Height - height;
		if (!difference)
			difference = (int)dx.displayModes[middle].RefreshRate - hz;
		if (!difference)
			return hz;
		if (difference < 0)
			low = middle + 1;
		else
			high = middle - 1;
	}
	if (dx.displayModes[high].Width == (UINT)width &&
		dx.displayModes[high].Height == (UINT)height)
		return dx.displayModes[high].RefreshRate;
	return dx.displayModes[low].RefreshRate;
}

void R_SetWndParms(GfxWindowParms *parms)
{
	const char *resolutionString;
	int hz;
	const char *refreshRateString;

	resolutionString = ri.Dvar_EnumToString((dvar_t *)r_mode);
	sscanf(resolutionString, "%ix%i", &parms->width, &parms->height);
	refreshRateString = ri.Dvar_EnumToString((dvar_t *)r_displayRefresh);
	sscanf(refreshRateString, "%i Hz", &hz);
	parms->hz = R_ClosestRefreshRateForMode(parms->width, parms->height, hz);
	parms->x = vid_xpos->current.integer;
	parms->y = vid_ypos->current.integer;
#ifdef COD2SP
	parms->fullscreen = r_fullscreen->current.enabled;
#else
	parms->fullscreen = 1;
#endif
	parms->hwnd = 0;
	parms->aaSamples = r_aaSamples->current.integer;
}

Bool R_ReduceWindowSettings()
{
	if (r_aaSamples->current.integer > 1)
	{
		ri.Dvar_SetInt(r_aaSamples, r_aaSamples->current.integer - 1);
		return 1;
	}
	if (r_displayRefresh->current.integer > 0 && vidConfig.displayFrequency > 60)
	{
		ri.Dvar_SetInt(r_displayRefresh, r_displayRefresh->current.integer - 1);
		return 1;
	}
	if (r_mode->current.integer > 0 && (vidConfig.width > 640 || vidConfig.height > 480))
	{
		ri.Dvar_SetInt(r_mode, r_mode->current.integer - 1);
		return 1;
	}
	return 0;
}

void R_InitHardware()
{
	if (dx.device)
	{
		R_InitSystems();
		return;
	}
	GfxWindowParms parms;
	R_PreCreateWindow();
	for (;;)
	{
		R_SetWndParms(&parms);
		if (R_SetUpWindow(&parms))
			break;
		if (!R_ReduceWindowSettings())
			R_FatalInitError("Couldn't initialize renderer");
	}
}
#endif

static void R_ShutdownDirect3D()
{
	R_ReleaseForShutdownOrReset();
	while (dx.windowCount)
	{
		--dx.windowCount;
#line 1701
		assert( dx.windows[dx.windowCount].hwnd );
#ifndef GFX_TOOLS
		if (IsWindow(dx.windows[dx.windowCount].hwnd))
			DestroyWindow(dx.windows[dx.windowCount].hwnd);
#endif
		dx.windows[dx.windowCount].hwnd = NULL;
	}

	if (dx.device)
		R_RELEASE( IDirect3DDevice9, dx.device );

	if (dx.d3d9)
		R_RELEASE( IDirect3D9, dx.d3d9 );
}
void R_RegisterDvars();
void R_RegisterCmds();
static void R_Register()
{
	R_RegisterDvars();
	R_RegisterCmds();
}
void RB_InitBackendGlobalStructs();
void RB_DecideDefaultSamplerState();
static void R_InitGlobalStructs()
{
	memset(&rg, 0, sizeof(rg));
	memset(&rgp, 0, sizeof(rgp));
	RB_InitBackendGlobalStructs();
	RB_DecideDefaultSamplerState();
}

static void R_InitSinTable() // original name unknown
{
	int i;
	float angle;

	for (i = 0; i < 1024; i++)
	{
		angle = i * 0.3515625f;
		rg.sinTable[i] = (float)sin(angle * 0.017453292f);
	}
}
extern "C" void FFT_Init(int *bitswap, complex_s *trigTable);
static void R_InitWater()
{
	FFT_Init(rg.fftBitswap, rg.fftTrigTable);
}

void R_InitLoadWater()
{
	rg.sceneWaterMapSetupsCount = 0;
}

static void R_InitModelDObj() // original name unknown
{
	DObjModel_s model;

	model.model = 0;
	model.boneName = 0;
	model.ignoreCollision = 0;
	ri.DObjCreate(&model, 1, 0, rg.modelDObjBuf, 0);
	rg.modelDObj = (DObj_s *)rg.modelDObjBuf;
}
#ifndef GFX_TOOLS

void R_InitRenderThread();

void R_InitThreads()
{
	ri.Printf(0, "Trying SMP acceleration...\n");
	R_InitRenderThread();
	ri.Printf(0, "...succeeded.\n");
}
#endif

extern "C" void Swap_Init();
void R_InitBackendData();
void R_InitDrawGroups();
Font_s *R_RegisterFont(const char *name, int imageTrack);
int RB_CalcSunSpriteSamples();

void RB_RegisterBackendAssets();

void R_Init()
{
	ri.Printf(0, "----- R_Init -----\n");
	Swap_Init();
	R_Register();
	R_InitGlobalStructs();
	R_InitBackendData();
	R_InitDrawGroups();
#ifdef GFX_TOOLS
	R_PreCreateWindow();
	dx.targetWindowIndex = -1;
#else
	R_InitHardware();
	RB_RegisterBackendAssets();
#endif
	R_InitSinTable();
	R_InitWater();
	R_InitModelDObj();
#ifndef GFX_TOOLS
	dx.sunSpriteSamples = RB_CalcSunSpriteSamples();
#endif
}
void R_UnregisterCmds();
void RB_ClearAllStreamSources();
void R_ShutdownBackendData();
void R_ShutdownLightDefs();
void R_ShutdownFonts();
void R_ShutdownImages();
void R_ShutdownDebug();
void R_UnregisterDvars();
void RB_SaveLightVisHistory();
void R_ShutdownWorld();
void R_ReleaseAllModels();
void Material_Shutdown();
void R_UnlockSkinnedCache();
static void R_ShutdownStreams()
{
	if (dx.device && !dx.deviceLost)
		RB_ClearAllStreamSources();
}

void R_Shutdown(int destroyWindow)
{
	rg.registered = 0;
#ifndef GFX_TOOLS
	dx.startedRenderThread = 0;
#endif
	R_ShutdownStreams();
	R_ShutdownBackendData();
	R_ShutdownDebug();
	RB_SaveLightVisHistory();
	R_ShutdownLightDefs();
	R_ShutdownWorld();
	R_ShutdownFonts();
#ifdef GFX_TOOLS
	R_ShutdownModels();
#else
	R_ReleaseAllModels();
#endif
	Material_Shutdown();
	R_ShutdownImages();
	rgp.world = NULL;
	R_UnlockSkinnedCache();
#ifndef GFX_TOOLS
	R_FlushStaticModelCache();
#endif
	if (destroyWindow)
	{
		R_ShutdownDirect3D();
		R_UnregisterDvars();
	}
	R_UnregisterCmds();
}

void R_BeginRegistration(vidConfig_t *vidConfigOut)
{
#line 1944
	assert( !rg.registered );
	R_Init();

#line 1955
	sanity( dx.d3d9 != NULL );
	sanity( dx.device == NULL );

	sanity( rg.registered == false );

#line 1962
	assert( vidConfigOut );
	*vidConfigOut = vidConfig;
}
#include "rb_commands.h"
GfxCmdHeader *R_GetCommandBuffer(int renderCmd, int bytes);
void R_EndRegistration()
{
#line 1970
	assert( rg.registered );
#ifdef GFX_TOOLS
	Material_FinishLoading();
#endif
	R_AddCmdTouchAllImages();
}
int R_EndDrawGroupLoop(int group, int view);
void R_EndDrawGroupSection(int group);
void R_EndView(int viewIndex)
{
	R_EndDrawGroupLoop(4, viewIndex);
	R_EndDrawGroupSection(4);
}
void R_IssueDrawGroups();
void R_DoneRenderingViews()
{
	R_IssueDrawGroups();
}

void R_TrackStatistics(trStatistics_t *stats)
{
	rg.stats = stats;
}
#ifndef GFX_TOOLS

extern GfxBackEndData *frontEndDataOut;

Bool RB_IsGpuFinished();
int R_IsGpuFenceFinished()
{
	if (dx.frameData == (LONG)frontEndDataOut)
		return false;
	if (!dx.flushGpuQueryIssued)
		return true;
	if (!RB_IsGpuFinished())
		return false;
	dx.flushGpuQueryIssued = 0;
	return true;
}

void R_InitCriticalSections();
extern "C" refexport_t *GetRefAPI(int apiVersion, const refimport_t *rimp)
{
	static refexport_t re;
#ifndef GFX_TOOLS
	R_InitCriticalSections();
#endif
	ri = *rimp;
	memset(&re, 0, sizeof(re));
	if (apiVersion != REF_API_VERSION)
	{
		ri.Printf(0, "Mismatched REF_API_VERSION: expected %i, got %i\n", REF_API_VERSION, apiVersion);
		return NULL;
	}
	re.Shutdown = R_Shutdown;
	re.BeginRegistration = R_BeginRegistration;
	re.RegisterModel = R_RegisterModel;
	re.RegisterInlineModel = R_RegisterInlineModel;
#ifndef GFX_TOOLS
	re.R_GetMinSpecImageMemory = R_GetMinSpecImageMemory;
#endif
	re.RegisterMaterial = Material_RegisterHandle;
	re.RegisterRawImage = R_RegisterRawImage;
	re.Material_IsDefault = Material_IsDefault;
	re.R_LoadWorld = R_LoadWorld;
	re.R_GetWorldBounds = R_GetWorldBounds;
	re.R_FinishLoadingModels = R_FinishLoadingModels;
	re.R_SetIgnorePrecacheErrors = R_SetIgnorePrecacheErrors;
	re.R_GetIgnorePrecacheErrors = R_GetIgnorePrecacheErrors;
	re.R_EndRegistration = R_EndRegistration;
	re.R_GetMaterialName = R_GetMaterialName;
	re.R_GetMaterialSubimageCount = R_GetMaterialSubimageCount;
	re.R_IsMaterialRefractive = R_IsMaterialRefractive;
	re.R_GetFarPlaneDist = R_GetFarPlaneDist;
	re.R_BeginFrame = R_BeginFrame;
	re.R_EndFrame = R_EndFrame;
#ifndef GFX_TOOLS
	re.R_BeginDebugFrame = R_BeginDebugFrame;
	re.R_EndDebugFrame = R_EndDebugFrame;
#endif
	re.R_EndView = R_EndView;
	re.R_DoneRenderingViews = R_DoneRenderingViews;
	re.R_AddCmdSaveScreen = R_AddCmdSaveScreen;
	re.R_AddCmdBlendSavedScreen = R_AddCmdBlendSavedScreen;
	re.R_AddCmdClearScreen = R_AddCmdClearScreen;
	re.R_AddCmdSetViewport = R_AddCmdSetViewport;
	re.R_MarkFragments = R_MarkFragments;
	re.R_ModelBounds = R_ModelBounds;
	re.R_ClearScene = R_ClearScene;
	re.R_SkinGfxEntityDelayed = R_SkinGfxEntityDelayed;
	re.R_AddRefEntityToScene = R_AddRefEntityToScene;
	re.R_UpdateXModelBoundsDelayed = R_UpdateXModelBoundsDelayed;
	re.R_UpdateEffectsBolt = R_UpdateEffectsBolt;
	re.R_UpdateEffectsNonBolt = R_UpdateEffectsNonBolt;
#ifndef GFX_TOOLS
	re.R_InitThreads = R_InitThreads;
#endif
	re.R_DefaultVertexFrames = R_DefaultVertexFrames;
	re.R_AddPolyToScene = R_AddPolyToScene;
	re.R_AddLightToScene = R_AddLightToScene;
	re.R_InterpretSunLightParseParams = R_InterpretSunLightParseParams;
	re.R_ResetSunLightParseParams = R_ResetSunLightParseParams;
	re.R_SetCullDist = R_SetCullDist;
	re.R_SetFog = R_SetFog;
	re.R_SwitchFog = R_SwitchFog;
	re.R_ArchiveFogState = R_ArchiveFogState;
	re.R_ClearFogs = R_ClearFogs;
	re.R_SetSunLightOverride = R_SetSunLightOverride;
	re.R_ResetSunLightOverride = R_ResetSunLightOverride;
	re.R_RenderScene = R_RenderScene;
#ifndef GFX_TOOLS
	re.R_BeginDelayedDrawing = R_BeginDelayedDrawing;
	re.R_EndDelayedDrawing = R_EndDelayedDrawing;
	re.R_IssueDelayedDrawing = R_IssueDelayedDrawing;
#endif
	re.R_ClearFlares = R_ClearFlares;
	re.R_AddCmdDrawStretchPic = R_AddCmdDrawStretchPic;
	re.R_AddCmdDrawStretchPicRotate = R_AddCmdDrawStretchPicRotate;
	re.R_AddCmdDrawStretchRaw = R_AddCmdDrawStretchRaw;
	re.R_AddCmdDrawQuadPic = R_AddCmdDrawQuadPic;
	re.R_AddCmdDrawSprite = R_AddCmdDrawSprite;
	re.R_AddCmdSetMaterialColor = R_AddCmdSetMaterialColor;
	re.R_RegisterFont = R_RegisterFont;
	re.R_ResetImageAllocations = R_ResetImageAllocations;
	re.R_FreeImageAllocations = R_FreeImageAllocations;
	re.R_BeginCubemapShot = R_BeginCubemapShot;
	re.R_EndCubemapShot = R_EndCubemapShot;
	re.R_SaveCubemapShot = R_SaveCubemapShot;
	re.R_LightingFromCubemapShots = R_LightingFromCubemapShots;
	re.R_LocateDebugStrings = R_LocateDebugStrings;
	re.R_LocateDebugLines = R_LocateDebugLines;
	re.R_AddPlume = R_AddPlume;
	re.R_ShutdownDebug = R_ShutdownDebug;
	re.R_TrackStatistics = R_TrackStatistics;
	re.R_PickMaterial = R_PickMaterial;
	re.UpdateColor = RB_UpdateColor;
	re.R_NormalizedTextScale = R_NormalizedTextScale;
	re.R_TextWidth = R_TextWidth;
	re.R_TextHeight = R_TextHeight;
	re.R_DrawText = R_DrawText;
	re.R_AddCmdDrawTextInSpace = R_AddCmdDrawTextInSpace;
	re.R_ConsoleTextWidth = R_ConsoleTextWidth;
	re.R_DrawConsoleText = R_DrawConsoleText;
	re.R_AddCmdDrawTextWithCursor = R_AddCmdDrawTextWithCursor;
	re.R_DObjGetSurfMaterials = R_DObjGetSurfMaterials;
	re.R_DObjReplaceMaterial = R_DObjReplaceMaterial;
	re.R_ParseSunLight = R_ParseSunLight;
#ifdef GFX_TOOLS
	re.Material_GetInfo = Material_GetInfo;
	re.R_InitRendererForWindow = R_InitRendererForWindow;
	re.R_SetupRendertarget_CheckDevice = R_SetupRendertarget_CheckDevice;
	re.R_CheckTargetWindow = R_CheckTargetWindow;
	re.R_ResizeWindow = R_ResizeWindow;
	re.R_EnableRendering = R_EnableRendering;
	re.R_DisableRendering = R_DisableRendering;
	re.R_Ed_SetupZ = R_Ed_SetupZ;
	re.R_Ed_SetupCamera = R_Ed_SetupCamera;
	re.R_AddCmdDrawPoints = R_AddCmdDrawPoints;
	re.R_AddCmdDrawLines = R_AddCmdDrawLines;
	re.R_AddCmdDrawTriangles = R_AddCmdDrawTriangles;
	re.R_ConvertColorToBytes = R_ConvertColorToBytes;
	re.R_UploadLightmap = R_UploadLightmap;
	re.R_GetImagePixels = R_GetImagePixels;
	re.R_ReloadImages = R_ReloadImages;
	re.R_EdBeginSurfs = R_EdBeginSurfs;
	re.R_EdEndSurfs = R_EdEndSurfs;
	re.R_EdAddFace = R_EdAddFace;
	re.R_EdAddBackFace = R_EdAddBackFace;
	re.R_EdAddMesh = R_EdAddMesh;
	re.R_EdAddModelInst = R_EdAddModelInst;
	re.R_EdRemoveModelInst = R_EdRemoveModelInst;
	re.R_EdMoveModelInst = R_EdMoveModelInst;
	re.R_EdGetModelInstBounds = R_EdGetModelInstBounds;
	re.R_EdAddModel = R_EdAddModel;
	re.R_EdGetModelTris = R_EdGetModelTris;
	re.R_EdReserveVertices = R_EdReserveVertices;
	re.R_EdAllocVertices = R_EdAllocVertices;
	re.R_EdFreeVertices = R_EdFreeVertices;
	re.R_EdShutdownVertexBuffers = R_EdShutdownVertexBuffers;
#else
	re.Material_Duplicate = Material_Duplicate;
	re.R_DuplicateFont = R_DuplicateFont;
#endif
	re.XModelReadSurface = XModelReadSurface;
	re.R_LoadXSkins = R_LoadXSkins;
	re.XSurfaceGetVerts = XSurfaceGetVerts;
	re.XSurfaceGetTris = XSurfaceGetTris;
	re.XSurfaceGetNumTris = XSurfaceGetNumTris;
	re.XSurfaceGetNumVerts = XSurfaceGetNumVerts;
	re.R_SyncRenderThread = R_SyncRenderThread;
	re.R_AbortRenderCommands = R_AbortRenderCommands;
#ifndef GFX_TOOLS
	re.R_IsGpuFenceFinished = R_IsGpuFenceFinished;
	re.RB_GpuSyncDelay = RB_GpuSyncDelay;
	re.R_SetLodOrigin = R_SetLodOrigin;
#endif
	return &re;
}
#endif

static void R_ResetDevice()
{
	D3DPRESENT_PARAMETERS d3dpp;
	GfxWindowParms wndParms;
	HRESULT hr;
	int windowIndex;

	wndParms.hwnd = dx.windows[0].hwnd;
	wndParms.x = 0;
	wndParms.y = 0;
	wndParms.width = dx.windows[0].width;
	wndParms.height = dx.windows[0].height;
	wndParms.hz = vidConfig.displayFrequency;
	wndParms.fullscreen = vidConfig.isFullscreen != 0;
	wndParms.aaSamples = r_aaSamples->current.integer;
	R_SetD3DPresentParameters(&d3dpp, &wndParms);
	R_ReleaseForShutdownOrReset();
	hr = dx.device->Reset(&d3dpp);
	R_RestoreFpuControl();
	if (hr < 0)
		R_FatalInitError(va("Couldn't reset a lost Direct3D device - IDirect3DDevice9::Reset returned 0x%08x (%s)", hr, R_ErrorDescription(hr)));
	dx.deviceLost = 0;
	if (!R_CreateForInitOrReset())
		R_FatalInitError("Couldn't reinitialize after a lost Direct3D device");
#ifdef GFX_TOOLS
	for (windowIndex = 0; windowIndex < dx.windowCount; ++windowIndex)
	{
		wndParms.hwnd = dx.windows[windowIndex].hwnd;
		wndParms.width = dx.windows[windowIndex].width;
		wndParms.height = dx.windows[windowIndex].height;
		wndParms.aaSamples = 1;
#line 2353
		assert( wndParms.fullscreen == false );
		R_SetD3DPresentParameters(&d3dpp, &wndParms);
		hr = dx.device->CreateAdditionalSwapChain(&d3dpp, &dx.windows[windowIndex].swapChain);
		if (hr < 0)
			R_FatalInitError("Couldn't create a swap chain from a lost Direct3D device");

		sanity( dx.windows[windowIndex].swapChain );
	}
#endif
}

static Bool R_CanRecoverLostDevice()
{
	HRESULT hr;

#line 2370
	assert( dx.device );
	assert( dx.deviceLost );
	hr = dx.device->TestCooperativeLevel();

	assert( hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET );
	if (hr == D3DERR_DEVICELOST)
		return 0;
	return 1;
}
void R_ReleaseLostImages();
void R_ReleaseWorld();
void R_ReloadWorld();
void R_ReloadLostImages();
Bool R_RecoverLostDevice()
{
#line 2383
	assert( dx.device );
	assert( dx.deviceLost );

	assert( dx.dynamicVertexBuffer->buffer );

	assert( dx.dynamicIndexBuffer->buffer );
	assert( dx.windowCount > 0 );
	if (!R_CanRecoverLostDevice())
		return 0;
	ri.Printf(0, "Recovering lost device...\n");
	R_ReleaseAllModels();
	R_ReleaseLostImages();
	Material_ReleaseAll();
#ifdef GFX_TOOLS
	R_EdShutdownVertexBuffers();
#endif
	if (rgp.world)
		R_ReleaseWorld();
	R_ResetDevice();
	if (rgp.world)
		R_ReloadWorld();
#ifdef GFX_TOOLS
	ri.slot137();
#endif
	Material_ReloadAll();
	R_ReloadLostImages();
#ifdef GFX_TOOLS
	R_OptimizeAllModels();
#else
	R_FinishLoadingModels();
	{
		int done = 0;
		while (!done)
		{
			dx.sunSpriteSamples = RB_CalcSunSpriteSamples();
			done = 1;
		}
	}
#endif
	ri.Printf(0, "Finished recovering lost device.\n");
	return 1;
}

void R_Error(errorParm_t code, const char *fmt, ...)
{
	char text[1024];
	va_list ap;

#ifdef GFX_TOOLS
	if (Sys_IsMainThread())
#else
	if (ri.Sys_IsMainThread())
#endif
		R_SyncRenderThread();
	if (dx.inScene)
	{
		dx.device->EndScene();
		dx.inScene = 0;
	}
	va_start(ap, fmt);
	_vsnprintf(text, sizeof(text) - 1, fmt, ap);
	va_end(ap);
	text[sizeof(text) - 1] = 0;
	ri.Error(code, "%s", text);
}
#ifdef GFX_TOOLS

extern "C" refexport_t *GetRefAPI(int apiVersion, const refimport_t *rimp)
{
	static refexport_t re;
#ifndef GFX_TOOLS
	R_InitCriticalSections();
#endif
	ri = *rimp;
	memset(&re, 0, sizeof(re));
	if (apiVersion != REF_API_VERSION)
	{
		ri.Printf(0, "Mismatched REF_API_VERSION: expected %i, got %i\n", REF_API_VERSION, apiVersion);
		return NULL;
	}
	re.Shutdown = R_Shutdown;
	re.BeginRegistration = R_BeginRegistration;
	re.RegisterModel = R_RegisterModel;
	re.RegisterInlineModel = R_RegisterInlineModel;
#ifndef GFX_TOOLS
	re.R_GetMinSpecImageMemory = R_GetMinSpecImageMemory;
#endif
	re.RegisterMaterial = Material_RegisterHandle;
	re.RegisterRawImage = R_RegisterRawImage;
	re.Material_IsDefault = Material_IsDefault;
	re.R_LoadWorld = R_LoadWorld;
	re.R_GetWorldBounds = R_GetWorldBounds;
	re.R_FinishLoadingModels = R_FinishLoadingModels;
	re.R_SetIgnorePrecacheErrors = R_SetIgnorePrecacheErrors;
	re.R_GetIgnorePrecacheErrors = R_GetIgnorePrecacheErrors;
	re.R_EndRegistration = R_EndRegistration;
	re.R_GetMaterialName = R_GetMaterialName;
	re.R_GetMaterialSubimageCount = R_GetMaterialSubimageCount;
	re.R_IsMaterialRefractive = R_IsMaterialRefractive;
	re.R_GetFarPlaneDist = R_GetFarPlaneDist;
	re.R_BeginFrame = R_BeginFrame;
	re.R_EndFrame = R_EndFrame;
#ifndef GFX_TOOLS
	re.R_BeginDebugFrame = R_BeginDebugFrame;
	re.R_EndDebugFrame = R_EndDebugFrame;
#endif
	re.R_EndView = R_EndView;
	re.R_DoneRenderingViews = R_DoneRenderingViews;
	re.R_AddCmdSaveScreen = R_AddCmdSaveScreen;
	re.R_AddCmdBlendSavedScreen = R_AddCmdBlendSavedScreen;
	re.R_AddCmdClearScreen = R_AddCmdClearScreen;
	re.R_AddCmdSetViewport = R_AddCmdSetViewport;
	re.R_MarkFragments = R_MarkFragments;
	re.R_ModelBounds = R_ModelBounds;
	re.R_ClearScene = R_ClearScene;
	re.R_SkinGfxEntityDelayed = R_SkinGfxEntityDelayed;
	re.R_AddRefEntityToScene = R_AddRefEntityToScene;
	re.R_UpdateXModelBoundsDelayed = R_UpdateXModelBoundsDelayed;
	re.R_UpdateEffectsBolt = R_UpdateEffectsBolt;
	re.R_UpdateEffectsNonBolt = R_UpdateEffectsNonBolt;
#ifndef GFX_TOOLS
	re.R_InitThreads = R_InitThreads;
#endif
	re.R_DefaultVertexFrames = R_DefaultVertexFrames;
	re.R_AddPolyToScene = R_AddPolyToScene;
	re.R_AddLightToScene = R_AddLightToScene;
	re.R_InterpretSunLightParseParams = R_InterpretSunLightParseParams;
	re.R_ResetSunLightParseParams = R_ResetSunLightParseParams;
	re.R_SetCullDist = R_SetCullDist;
	re.R_SetFog = R_SetFog;
	re.R_SwitchFog = R_SwitchFog;
	re.R_ArchiveFogState = R_ArchiveFogState;
	re.R_ClearFogs = R_ClearFogs;
	re.R_SetSunLightOverride = R_SetSunLightOverride;
	re.R_ResetSunLightOverride = R_ResetSunLightOverride;
	re.R_RenderScene = R_RenderScene;
#ifndef GFX_TOOLS
	re.R_BeginDelayedDrawing = R_BeginDelayedDrawing;
	re.R_EndDelayedDrawing = R_EndDelayedDrawing;
	re.R_IssueDelayedDrawing = R_IssueDelayedDrawing;
#endif
	re.R_ClearFlares = R_ClearFlares;
	re.R_AddCmdDrawStretchPic = R_AddCmdDrawStretchPic;
	re.R_AddCmdDrawStretchPicRotate = R_AddCmdDrawStretchPicRotate;
	re.R_AddCmdDrawStretchRaw = R_AddCmdDrawStretchRaw;
	re.R_AddCmdDrawQuadPic = R_AddCmdDrawQuadPic;
	re.R_AddCmdDrawSprite = R_AddCmdDrawSprite;
	re.R_AddCmdSetMaterialColor = R_AddCmdSetMaterialColor;
	re.R_RegisterFont = R_RegisterFont;
	re.R_ResetImageAllocations = R_ResetImageAllocations;
	re.R_FreeImageAllocations = R_FreeImageAllocations;
	re.R_BeginCubemapShot = R_BeginCubemapShot;
	re.R_EndCubemapShot = R_EndCubemapShot;
	re.R_SaveCubemapShot = R_SaveCubemapShot;
	re.R_LightingFromCubemapShots = R_LightingFromCubemapShots;
	re.R_LocateDebugStrings = R_LocateDebugStrings;
	re.R_LocateDebugLines = R_LocateDebugLines;
	re.R_AddPlume = R_AddPlume;
	re.R_ShutdownDebug = R_ShutdownDebug;
	re.R_TrackStatistics = R_TrackStatistics;
	re.R_PickMaterial = R_PickMaterial;
	re.UpdateColor = RB_UpdateColor;
	re.R_NormalizedTextScale = R_NormalizedTextScale;
	re.R_TextWidth = R_TextWidth;
	re.R_TextHeight = R_TextHeight;
	re.R_DrawText = R_DrawText;
	re.R_AddCmdDrawTextInSpace = R_AddCmdDrawTextInSpace;
	re.R_ConsoleTextWidth = R_ConsoleTextWidth;
	re.R_DrawConsoleText = R_DrawConsoleText;
	re.R_AddCmdDrawTextWithCursor = R_AddCmdDrawTextWithCursor;
	re.R_DObjGetSurfMaterials = R_DObjGetSurfMaterials;
	re.R_DObjReplaceMaterial = R_DObjReplaceMaterial;
	re.R_ParseSunLight = R_ParseSunLight;
#ifdef GFX_TOOLS
	re.Material_GetInfo = Material_GetInfo;
	re.R_InitRendererForWindow = R_InitRendererForWindow;
	re.R_SetupRendertarget_CheckDevice = R_SetupRendertarget_CheckDevice;
	re.R_CheckTargetWindow = R_CheckTargetWindow;
	re.R_ResizeWindow = R_ResizeWindow;
	re.R_EnableRendering = R_EnableRendering;
	re.R_DisableRendering = R_DisableRendering;
	re.R_Ed_SetupZ = R_Ed_SetupZ;
	re.R_Ed_SetupCamera = R_Ed_SetupCamera;
	re.R_AddCmdDrawPoints = R_AddCmdDrawPoints;
	re.R_AddCmdDrawLines = R_AddCmdDrawLines;
	re.R_AddCmdDrawTriangles = R_AddCmdDrawTriangles;
	re.R_ConvertColorToBytes = R_ConvertColorToBytes;
	re.R_UploadLightmap = R_UploadLightmap;
	re.R_GetImagePixels = R_GetImagePixels;
	re.R_ReloadImages = R_ReloadImages;
	re.R_EdBeginSurfs = R_EdBeginSurfs;
	re.R_EdEndSurfs = R_EdEndSurfs;
	re.R_EdAddFace = R_EdAddFace;
	re.R_EdAddBackFace = R_EdAddBackFace;
	re.R_EdAddMesh = R_EdAddMesh;
	re.R_EdAddModelInst = R_EdAddModelInst;
	re.R_EdRemoveModelInst = R_EdRemoveModelInst;
	re.R_EdMoveModelInst = R_EdMoveModelInst;
	re.R_EdGetModelInstBounds = R_EdGetModelInstBounds;
	re.R_EdAddModel = R_EdAddModel;
	re.R_EdGetModelTris = R_EdGetModelTris;
	re.R_EdReserveVertices = R_EdReserveVertices;
	re.R_EdAllocVertices = R_EdAllocVertices;
	re.R_EdFreeVertices = R_EdFreeVertices;
	re.R_EdShutdownVertexBuffers = R_EdShutdownVertexBuffers;
#else
	re.Material_Duplicate = Material_Duplicate;
	re.R_DuplicateFont = R_DuplicateFont;
#endif
	re.XModelReadSurface = XModelReadSurface;
	re.R_LoadXSkins = R_LoadXSkins;
	re.XSurfaceGetVerts = XSurfaceGetVerts;
	re.XSurfaceGetTris = XSurfaceGetTris;
	re.XSurfaceGetNumTris = XSurfaceGetNumTris;
	re.XSurfaceGetNumVerts = XSurfaceGetNumVerts;
	re.R_SyncRenderThread = R_SyncRenderThread;
	re.R_AbortRenderCommands = R_AbortRenderCommands;
#ifndef GFX_TOOLS
	re.R_IsGpuFenceFinished = R_IsGpuFenceFinished;
	re.RB_GpuSyncDelay = RB_GpuSyncDelay;
	re.R_SetLodOrigin = R_SetLodOrigin;
#endif
	return &re;
}
#else

// original name unknown
static CRITICAL_SECTION s_criticalSection[1];

void R_InitCriticalSections()
{
	InitializeCriticalSection(&s_criticalSection[0]);
}

void R_EnterCriticalSection(int index) // original name unknown
{
	EnterCriticalSection(&s_criticalSection[index]);
}

void R_LeaveCriticalSection(int index) // original name unknown
{
	LeaveCriticalSection(&s_criticalSection[index]);
}
#endif

int marker_r_init;
