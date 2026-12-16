// Renderer initialization: device, capabilities, monitor, windows and display modes.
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

int g_disableRendering; int alwaysfails = 0; // always zero, keeps assert-style loops alive
DxGlobals dx;
__declspec(align(128)) r_global_permanent_t rgp;
refimport_t ri;
vidConfig_t vidConfig;
__declspec(align(128)) r_globals_t rg;

void R_FatalInitError(const char *msg)
{
	ri.Printf(0, "********** DirectX returned an unrecoverable error code during initialization  **********\n");
	ri.Printf(0, "********** Initialization also happens while playing if DirectX loses a device **********\n");
	ri.Printf(0, "********** Consult the readme for how to continue from this problem            **********\n");
	ri.Printf(0, "\n%s\n", msg);
	ri.Sys_DirectXFatalError();
}

void R_FatalLockError(HRESULT result)
{
	ri.Printf(0, "********** DirectX failed a call to lock a vertex buffer or an index buffer **********\n");
	ri.Printf(0, "********** error information:  %s\n", R_ErrorDescription(result));
	ri.Sys_DirectXFatalError();
}

const char *R_ErrorDescription(HRESULT hr)
{
	return DXGetErrorDescription9(hr);
}





















































































































/* Retail keeps this copy without a caller; name unconfirmed. */
void R_ReleaseChecked(IUnknown *var, const char *fn, const char *filename, int line)
{
	assert( var );
	if (var->Release())
		R_Error(ERR_FATAL, "%s (%i) %s->Release() failed: Leak!\n", filename, line, fn);
}





















static void R_SetupAntiAliasing(const GfxWindowParms *wndParms)
{
	DWORD qualityLevels;
	int samples;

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
	default:






		sanityFail( va( "unhandled case, aspectRatio = %i\n", r_aspectRatio->current.integer ) );
		break;
	}
	vidConfig.aspectRatioPixel = (float)vidConfig.height * vidConfig.aspectRatioWindow / vidConfig.width;
}

















static void R_GetDirect3DCaps(UINT adapter, D3DCAPS9 *caps)
{
	HRESULT hr;
	int attempt;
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
	assert( ib );
	ib->used = 0;
	ib->total = bytes;
	HRESULT result = dx.device->CreateIndexBuffer(bytes,
		D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &ib->buffer, 0);
	if (result < 0)
		R_FatalInitError(va("Couldn't create a %i-byte dynamic index buffer: %s",
			bytes, R_ErrorDescription(result)));
}

static void R_CreateDynamicBuffers()
{
	int bufferIter;

	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicVertexBufferPool); ++bufferIter)
		R_AllocDynamicVertexBuffer(&dx.dynamicVertexBufferPool[bufferIter], R_DynamicVertexSize() << 15);
	dx.dynamicVertexBuffer = &dx.dynamicVertexBufferPool[0];
	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.skinnedCacheVbPool); ++bufferIter)
		R_AllocDynamicVertexBuffer(&dx.skinnedCacheVbPool[bufferIter], R_DynamicVertexSize() << 17);
	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicIndexBufferPool); ++bufferIter)
		R_AllocDynamicIndexBuffer(&dx.dynamicIndexBufferPool[bufferIter], 0x200000);
	dx.dynamicIndexBuffer = &dx.dynamicIndexBufferPool[0];
	R_InitTempSkinBuf();
}





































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
					assert( static_cast< int >( quadIndices[indIter] ) + particleId * 4 == static_cast< int >( *particleIndicesIter ) );
					++particleIndicesIter;
				}
			}
		}
	}
	R_FinishStaticIndexBuffer(dx.particleCloudIndexBuffer);
	R_FinishStaticVertexBuffer(dx.particleCloudVertexBuffer);
}




























static void R_DestroyDynamicBuffers()
{
	int bufferIter;

	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicIndexBufferPool); ++bufferIter)
	{
		if (dx.dynamicIndexBufferPool[bufferIter].buffer)
			R_RELEASE( IDirect3DIndexBuffer9, dx.dynamicIndexBufferPool[bufferIter].buffer );
	}
	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.dynamicVertexBufferPool); ++bufferIter)
	{


		if (dx.dynamicVertexBufferPool[bufferIter].buffer)
			R_RELEASE( IDirect3DVertexBuffer9, dx.dynamicVertexBufferPool[bufferIter].buffer );
	}
	for (bufferIter = 0; bufferIter < ARRAY_COUNT(dx.skinnedCacheVbPool); ++bufferIter)
	{


		if (dx.skinnedCacheVbPool[bufferIter].buffer)
			R_RELEASE( IDirect3DVertexBuffer9, dx.skinnedCacheVbPool[bufferIter].buffer );
	}
	R_ShutdownTempSkinBuf();
}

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

void R_InitSystems()
{
	R_InitImages();
	Material_Init();
	R_InitFonts();
	R_InitLoadWater();
	R_InitLightDefs();
	R_ClearFogs();
	R_InitDebug();
	rg.registered = 1;
}























































































static void R_FinishAttachingToWindow(const GfxWindowParms *wndParms)
{
	assertInt( dx.windowCount >= 0 && dx.windowCount < R_MAX_WINDOWS, dx.windowCount );
	assert( dx.windows[dx.windowCount].swapChain );
	dx.windows[dx.windowCount].hwnd = wndParms->hwnd;
	dx.windows[dx.windowCount].width = wndParms->width;
	dx.windows[dx.windowCount].height = wndParms->height;
	++dx.windowCount;
}

static Bool R_CreateForInitOrReset()
{
	HRESULT hr;
	int viewIndex;
	int queryIndex;

	ri.Printf(0, "Initializing render targets...\n");
	R_InitRenderTargets();
	ri.Printf(0, "Initializing dynamic buffers...\n");
	R_CreateDynamicBuffers();
	ri.Printf(0, "Initializing particle cloud buffer...\n");
	R_CreateParticleCloudBuffer();
	ri.Printf(0, "Creating Direct3D queries...\n");
	dx.flushGpuQueryIssued = 0;
	dx.flushGpuQueryCount = 0;
	hr = dx.device->CreateQuery(D3DQUERYTYPE_EVENT, &dx.flushGpuQuery);
	if (hr < 0)
	{
		ri.Printf(0, "Event query creation failed: %s (0x%08x)\n", R_ErrorDescription(hr), hr);
		return 0;
	}
	for (viewIndex = 0; viewIndex < ARRAY_COUNT(sunFlareArray); ++viewIndex)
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




















static void R_ReleaseForShutdownOrReset()
{
	int windowIndex;
	int viewIndex;
	int queryIndex;

	for (windowIndex = 0; windowIndex < dx.windowCount; ++windowIndex)
		R_RELEASE( IDirect3DSwapChain9, dx.windows[windowIndex].swapChain );
	R_ShutdownRenderTargets();
	R_DestroyDynamicBuffers();
	R_DestroyParticleCloudBuffer();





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

struct GfxResolution
{
	int width;
	int height;
};

static bool R_DisplayModeLess(const D3DDISPLAYMODE &a, const D3DDISPLAYMODE &b)
{
	if (a.Width > b.Width)
		return false;
	if (a.Width < b.Width)
		return true;
	if (a.Height > b.Height)
		return false;
	if (a.Height < b.Height)
		return true;
	return a.RefreshRate < b.RefreshRate;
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
	D3DADAPTER_IDENTIFIER9 id;

	if (dx.d3d9->GetAdapterIdentifier(dx.adapterIndex, 0, &id) >= 0 && !strcmp(id.Description, "NVIDIA NVPerfHUD"))
		return D3DDEVTYPE_REF;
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
		if (dx.d3d9->GetAdapterIdentifier(adapterIndex, 0, &id) >= 0 && !strcmp(id.Description, "NVIDIA NVPerfHUD"))
			return adapterIndex;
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

	assert( wndParms );

	assert( dx.windowCount == 0 );
	assert( wndParms->hwnd );
	hwnd = wndParms->hwnd;






	assert( dx.device == NULL );
	R_SetD3DPresentParameters(&d3dpp, wndParms);
	hr = R_CreateDeviceInternal(hwnd, D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE, &d3dpp);
	R_RestoreFpuControl();
	if (hr < 0)
	{
		ri.Printf(0, "Couldn't create a Direct3D device: %s\n", R_ErrorDescription(hr));
		return 0;
	}

























	sanity( dx.device );
	dx.deviceLost = 0;
	R_UpdateGpuSyncType();
	R_StoreWindowSettings(wndParms);
	RB_InitSceneViewport();
	if (!R_CreateForInitOrReset())
		return 0;
	R_InitSystems();
	R_FinishAttachingToWindow(wndParms);
	return 1;
}













































































































































































































































































/* Name from the later editor renderer. */
static void R_CreateSwapChains(const GfxWindowParms *wndParms)
{
	D3DPRESENT_PARAMETERS d3dpp;
	HRESULT hr;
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


	assertFail( "invalid hwnd" );
	return 0;
}


void R_CheckTargetWindow(HWND hwnd)
{
	assert( dx.targetWindowIndex >= 0 );
	assert( dx.windows[dx.targetWindowIndex].hwnd == hwnd );
	dx.targetWindowIndex = -1;
}


void R_ResizeWindow(HWND hwnd, int width, int height)
{
	D3DPRESENT_PARAMETERS d3dpp;
	GfxWindowParms wndParms;
	int windowIndex;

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


	assertFail( "invalid hwnd" );
}


void R_EnableRendering()
{
	assert( g_disableRendering > 0 );
	--g_disableRendering;
}

void R_DisableRendering()
{
	++g_disableRendering;
}







static void R_ShutdownDirect3D()
{
	R_ReleaseForShutdownOrReset();
	while (dx.windowCount)
	{
		--dx.windowCount;
		assert( dx.windows[dx.windowCount].hwnd );
		dx.windows[dx.windowCount].hwnd = NULL;
	}





	if (dx.device)
		R_RELEASE( IDirect3DDevice9, dx.device );

	if (dx.d3d9)
		R_RELEASE( IDirect3D9, dx.d3d9 );
}

static void R_Register()
{
	R_RegisterDvars();
	R_RegisterCmds();
}

static void R_InitGlobalStructs()
{
	memset(&rg, 0, sizeof(rg));
	memset(&rgp, 0, sizeof(rgp));
	RB_InitBackendGlobalStructs();
	RB_DecideDefaultSamplerState();
}

static void R_InitSinTable()
{
	int i;
	float angle;

	for (i = 0; i < 1024; i++)
	{
		angle = i * 0.3515625f;
		rg.sinTable[i] = (float)sin(angle * 0.017453292f);
	}
}

static void R_InitWater()
{
	FFT_Init(rg.fftBitswap, rg.fftTrigTable);
}

void R_InitLoadWater()
{
	rg.sceneWaterMapSetupsCount = 0;
}

static void R_InitModelDObj()
{
	DObjModel_s model;

	model.model = 0;
	model.boneName = 0;
	model.ignoreCollision = 0;
	ri.DObjCreate(&model, 1, 0, rg.modelDObjBuf, 0);
	rg.modelDObj = (DObj_s *)rg.modelDObjBuf;
}

void R_Init()
{
	ri.Printf(0, "----- R_Init -----\n");
	Swap_Init();
	R_Register();
	R_InitGlobalStructs();
	R_InitRenderCmds();
	R_InitDrawGroups();
	R_PreCreateWindow();
	dx.targetWindowIndex = -1;
	R_InitSinTable();
	R_InitWater();
	R_InitModelDObj();
}

static void R_ShutdownStreams()
{
	if (dx.device && !dx.deviceLost)
		RB_ClearAllStreamSources();
}

void R_Shutdown(int destroyWindow)
{
	rg.registered = 0;
	R_ShutdownStreams();
	R_ShutdownBackendData();
	R_ShutdownDebug();
	RB_SaveLightVisHistory();
	R_ShutdownLightDefs();
	R_ShutdownWorld();
	R_ShutdownFonts();
	R_ShutdownModels();
	Material_Shutdown();
	R_ShutdownImages();
	rgp.world = NULL;
	R_UnlockSkinnedCache();
	if (destroyWindow)
	{
		R_ShutdownDirect3D();
		R_UnregisterDvars();
	}
	R_UnregisterCmds();
}








































































































































void R_BeginRegistration(vidConfig_t *vidConfigOut)
{
	assert( !rg.registered );
	R_Init();









	sanity( dx.d3d9 != NULL );
	sanity( dx.device == NULL );

	sanity( rg.registered == false );



	assert( vidConfigOut );
	*vidConfigOut = vidConfig;
}



void R_EndRegistration()
{
	assert( rg.registered );
	Material_FinishLoading();
	R_AddCmdTouchAllImages();
}

void R_EndView(int viewIndex)
{
	R_EndDrawGroupLoop(4, viewIndex);
	R_EndDrawGroupSection(4);
}

void R_DoneRenderingViews()
{
	R_IssueDrawGroups();
}

void R_TrackStatistics(trStatistics_t *stats)
{
	rg.stats = stats;
}













































































































































































































































































































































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
	for (windowIndex = 0; windowIndex < dx.windowCount; ++windowIndex)
	{
		wndParms.hwnd = dx.windows[windowIndex].hwnd;
		wndParms.width = dx.windows[windowIndex].width;
		wndParms.height = dx.windows[windowIndex].height;
		wndParms.aaSamples = 1;
		assert( wndParms.fullscreen == false );
		R_SetD3DPresentParameters(&d3dpp, &wndParms);
		hr = dx.device->CreateAdditionalSwapChain(&d3dpp, &dx.windows[windowIndex].swapChain);
		if (hr < 0)
			R_FatalInitError("Couldn't create a swap chain from a lost Direct3D device");

		sanity( dx.windows[windowIndex].swapChain );
	}
}




static Bool R_CanRecoverLostDevice()
{
	HRESULT hr;

	assert( dx.device );
	assert( dx.deviceLost );
	hr = dx.device->TestCooperativeLevel();

	assert( hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET );
	if (hr == D3DERR_DEVICELOST)
		return 0;
	return 1;
}


Bool R_RecoverLostDevice()
{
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
	R_EdShutdownVertexBuffers();
	if (rgp.world)
		R_ReleaseWorld();
	R_ResetDevice();
	if (rgp.world)
		R_ReloadWorld();
	ri.slot137();
	Material_ReloadAll();
	R_ReloadLostImages();
	R_OptimizeAllModels();
	ri.Printf(0, "Finished recovering lost device.\n");
	return 1;
}

void R_Error(errorParm_t code, const char *fmt, ...)
{
	char text[1024];
	va_list ap;

	if (Sys_IsMainThread())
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

extern "C" RendererExportsTools *GetRefAPI(int apiVersion, const refimport_t *imports)
{
	static RendererExportsTools re;

	ri = *imports;
	memset(&re, 0, sizeof(re));
	if (apiVersion != REF_API_VERSION)
	{
		ri.Printf(0, "Mismatched REF_API_VERSION: expected %i, got %i\n", REF_API_VERSION, apiVersion);
		return NULL;
	}
	re.R_Shutdown = R_Shutdown;
	re.R_BeginRegistration = R_BeginRegistration;
	re.R_RegisterModel = R_RegisterModel;
	re.R_RegisterInlineModel = R_RegisterInlineModel;
	re.Material_RegisterHandle = Material_RegisterHandle;
	re.R_RegisterRawImage = R_RegisterRawImage;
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
	re.R_ResetEntries = R_ResetEntries;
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
	re.RB_UpdateColor = RB_UpdateColor;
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
	re.XModelReadSurface = XModelReadSurface;
	re.R_LoadXSkins = R_LoadXSkins;
	re.XSurfaceGetVerts = XSurfaceGetVerts;
	re.XSurfaceGetTris = XSurfaceGetTris;
	re.XSurfaceGetNumTris = XSurfaceGetNumTris;
	re.XSurfaceGetNumVerts = XSurfaceGetNumVerts;
	re.R_SyncRenderThread = R_SyncRenderThread;
	re.R_AbortRenderCommands = R_AbortRenderCommands;
	return &re;
}
