// Renderer initialization: device, capabilities, monitor, window and display modes.
#include "r_local.h"
#include <dxerr9.h>
#include <float.h>
#include <stdlib.h>
#include <stddef.h>
#include <algorithm>
#include "gfx.h"
#include "r_material_globals.h"
#include "r_refapi.h"

refimport_t ri;
__declspec(align(128)) r_globals_t rg;
// Retail retail 0x101d0a8c, before rgp; read by RB_ExecuteRenderCommands.
int g_disableRendering;
__declspec(align(128)) r_global_permanent_t rgp;
DxGlobals dx;
#if GFX_VERSION >= 13
extern const dvar_t *r_smp_backend_allowed;
void R_ReleaseThreadOwnership();
#endif
vidConfig_t vidConfig;


extern const dvar_t *r_swapInterval;
extern const dvar_t *r_gamma;
extern const dvar_t *r_multiGpu;
extern const dvar_t *r_gpuSync;
extern const dvar_t *r_aspectRatio;
extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern __declspec(align(128)) DxState dxState;
extern DebugGlobals debugGlobals;

extern "C" __declspec(dllimport) int __stdcall GetSystemMetrics(int nIndex);

void R_Error(errorParm_t code, const char *fmt, ...);
void R_InitLoadWater();

// Name unconfirmed; Retail out-of-line copy at 10011340 (DX7 36 B, DX9 64 B vertices).
inline int R_DynamicVertexSize()
{
	return r_rendererInUse->current.integer == 2 ? 36 : 64;
}

// Name unconfirmed; Retail out-of-line copy at 10011360: D3D resets the FPU control word.
inline void R_RestoreFpuControl()
{
	_controlfp(_PC_24, _MCW_PC);
	_controlfp(_MCW_EM, _MCW_EM);
}

// Fatal initialization errors.
// Retail 10011390/66
void R_FatalInitError(const char *msg)
{
	ri.Printf(0, "********** DirectX returned an unrecoverable error code during initialization  **********\n");
	ri.Printf(0, "********** Initialization also happens while playing if DirectX loses a device **********\n");
	ri.Printf(0, "********** Consult the readme for how to continue from this problem            **********\n");
	ri.Printf(0, "\n%s\n", msg);
	ri.Sys_DirectXFatalError();
}

// Retail 100113e0/49; both retail upload paths also inline it.
static const char *R_ErrorDescription(HRESULT hr);

void R_FatalLockError(HRESULT result)
{
	ri.Printf(0, "********** DirectX failed a call to lock a vertex buffer or an index buffer **********\n");
	ri.Printf(0, "********** error information:  %s\n", R_ErrorDescription(result));
	ri.Sys_DirectXFatalError();
}

// Retail 10011420/48: release verification helper.
void R_ReleaseAndSetNULL(IUnknown *var, const char *fn, const char *filename, int line)
{
	if (var->Release())
		R_Error(ERR_FATAL, "%s (%i) %s->Release() failed: Leak!\n", filename, line, fn);
}

// Retail 10011450/16: DirectX error string wrapper.
static const char *R_ErrorDescription(HRESULT hr)
{
	return DXGetErrorDescription9(hr);
}

// Retail 10011460/100: this probe always uses adapter zero.
void R_SetupAntiAliasing(const GfxWindowParms *parms)
{
	DWORD qualityLevels;
	int samples = parms->aaSamples;
	while (samples > 1)
	{
		dx.multiSampleType = (D3DMULTISAMPLE_TYPE)samples;
		if (dx.d3d9->CheckDeviceMultiSampleType(0, D3DDEVTYPE_HAL,
			D3DFMT_A8R8G8B8, !parms->fullscreen, dx.multiSampleType, &qualityLevels) >= 0)
		{
			dx.multiSampleQuality = qualityLevels - 1;
			return;
		}
		--samples;
	}
	dx.multiSampleType = D3DMULTISAMPLE_NONE;
	dx.multiSampleQuality = 0;
}

// Retail 100114d0/137: depth format is set although automatic depth is disabled.
void R_SetD3DPresentParameters(D3DPRESENT_PARAMETERS *present, const GfxWindowParms *parms)
{
	R_SetupAntiAliasing(parms);
	memset(present, 0, sizeof(*present));
	present->BackBufferWidth = parms->width;
	present->BackBufferHeight = parms->height;
	present->BackBufferFormat = D3DFMT_A8R8G8B8;
	present->BackBufferCount = 1;
	present->MultiSampleType = dx.multiSampleType;
	present->MultiSampleQuality = dx.multiSampleQuality;
	present->SwapEffect = D3DSWAPEFFECT_DISCARD;
	present->EnableAutoDepthStencil = 0;
	present->AutoDepthStencilFormat = D3DFMT_D24S8;
	present->PresentationInterval = r_swapInterval->current.enabled ?
		D3DPRESENT_INTERVAL_ONE : D3DPRESENT_INTERVAL_IMMEDIATE;
	present->hDeviceWindow = parms->hwnd;
	present->Flags = 0;
	if (parms->fullscreen)
	{
		present->Windowed = 0;
		present->FullScreen_RefreshRateInHz = parms->hz;
	}
	else
	{
		present->Windowed = 1;
		present->FullScreen_RefreshRateInHz = 0;
	}
}

// Retail 10011560/132: monitor failures fall back to positive desktop dimensions, then the mode.
void R_GetMonitorDimensions(int *width, int *height)
{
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

// Retail 100115f0: reuse the existing rounding helper.
void R_StoreWindowSettings(const GfxWindowParms *parms)
{
	vidConfig.width = parms->width;
	vidConfig.height = parms->height;
	vidConfig.displayFrequency = parms->hz;
	vidConfig.isFullscreen = parms->fullscreen;
	switch (r_aspectRatio->current.integer)
	{
	case 0:
	{
		int width, height;
		R_GetMonitorDimensions(&width, &height);
		float ratio = (float)height * 16.0f / width;
		int rounded = I_fround(ratio);
		if (rounded == 10)
			goto aspect16x10;
		if (rounded >= 10)
			goto aspect4x3;
	}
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
	}
	vidConfig.aspectRatioPixel = (float)vidConfig.height * vidConfig.aspectRatioWindow / vidConfig.width;
}

// Retail 100116c0/139: capability query.
void R_GetDirect3DCaps(UINT adapter, D3DCAPS9 *caps)
{
	HRESULT hr;
	int attempt;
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

// Retail 10011750/16
static const char *R_DescribeRenderer(int renderer)
{
	return renderer == 1 ? "Direct3D 9" : "Direct3D 7";
}

// Retail 10011760/358
void R_PickRenderer(const D3DCAPS9 *caps)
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

// Retail 100118d0/46; also inlined in capability storage.
static Bool R_CheckTransparencyMsaa(UINT adapter)
{
	if (r_aaSamples->current.integer == 1)
		return false;
	return dx.d3d9->CheckDeviceFormat(adapter, D3DDEVTYPE_HAL, D3DFMT_A8R8G8B8,
		0, D3DRTYPE_SURFACE, (D3DFORMAT)MAKEFOURCC('S', 'S', 'A', 'A')) == 0;
}

// Retail 10011900/307
void R_StoreDirect3DCaps(UINT adapter)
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
	dx.maxClipPlanes = 6;
	if ((int)(caps.MaxUserClipPlanes - 6) < 0)
		dx.maxClipPlanes = caps.MaxUserClipPlanes;
#if GFX_VERSION >= 13
	dx.capsMinFilterBit = (caps.TextureFilterCaps >> 10) & 1;
	dx.capsMagFilterBit = (caps.TextureFilterCaps >> 26) & 1;
#endif
	dx.maxAnisotropy = caps.MaxAnisotropy;
	dx.stencilTwoSided = (caps.StencilCaps >> 8) & 1;
	dx.stencilWrap = (caps.StencilCaps & 0xc0) == 0xc0;
	dx.slopeScaleDepthBias = (caps.RasterCaps >> 25) & 1;
	dx.canMipCubemaps = (caps.TextureCaps >> 16) & 1;
	dx.hasBlendOp = (caps.PrimitiveMiscCaps >> 11) & 1;
	dx.hasSeparateAlphaBlend = (caps.PrimitiveMiscCaps >> 17) & 1;
	dx.hasTransparencyMsaa = R_CheckTransparencyMsaa(adapter);
}

// Direct3D buffer creation.
// Retail 10011a40/129: total is the requested byte count, not a vertex count.
void R_AllocDynamicVertexBuffer(r_vb_state_t *state, int bytes)
{
	state->used = 0;
	state->total = bytes;
	HRESULT result = dx.device->CreateVertexBuffer(bytes,
		D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &state->buffer, 0);
	if (result < 0)
		R_FatalInitError(va("Couldn't create a %i-byte dynamic vertex buffer: %s",
			bytes, R_ErrorDescription(result)));
}

// Retail 10011ad0/129: dynamic index entries use the SDK's 16-bit format.
void R_AllocDynamicIndexBuffer(r_ib_state_t *state, int bytes)
{
	state->used = 0;
	state->total = bytes;
	HRESULT result = dx.device->CreateIndexBuffer(bytes,
		D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, D3DFMT_INDEX16, D3DPOOL_DEFAULT, &state->buffer, 0);
	if (result < 0)
		R_FatalInitError(va("Couldn't create a %i-byte dynamic index buffer: %s",
			bytes, R_ErrorDescription(result)));
}

// Retail 10011b60/143: reserve the skin arena; committing it belongs elsewhere.
#if GFX_VERSION >= 13
void R_InitTempSkinBuf();
void R_ShutdownTempSkinBuf();
#endif
void R_CreateDynamicBuffers()
{
	R_AllocDynamicVertexBuffer(&dx.dynamicVertexBufferPool[0],
		R_DynamicVertexSize() * 32768);
	dx.dynamicVertexBuffer = &dx.dynamicVertexBufferPool[0];
	for (int index = 0; index != 2; ++index)
		R_AllocDynamicVertexBuffer(&dx.skinnedCacheVbPool[index],
			R_DynamicVertexSize() * 131072);
	R_AllocDynamicIndexBuffer(&dx.dynamicIndexBufferPool[0], 2097152);
	dx.dynamicIndexBuffer = &dx.dynamicIndexBufferPool[0];
#if GFX_VERSION >= 13
	R_InitTempSkinBuf();
#else
	dx.tempSkinBuf = (byte *)ri.Z_VirtualReserveInternal(10485760);
#endif
}

void R_FinishStaticIndexBuffer(IDirect3DIndexBuffer9 *ib);
void *R_AllocStaticVertexBuffer(void **buffer, int bytes);
void R_FinishStaticVertexBuffer(void *buffer);
void *R_AllocStaticIndexBuffer(IDirect3DIndexBuffer9 **ib, int sizeInBytes);

struct ParticleCloudVertex
{
	float xyz[3];
	float uv[2];
};

// Retail 10011bf0/544: allocation/lock failure still reaches the original writes.
void R_CreateParticleCloudBuffer()
{
	const float quadTexCoords[4][2] = {{0, 0}, {0, 1}, {1, 0}, {1, 1}};
	const unsigned short quadIndices[6] = {0, 1, 2, 2, 1, 3};
	ParticleCloudVertex *vertices = (ParticleCloudVertex *)R_AllocStaticVertexBuffer(
		(void **)&dx.particleCloudVertexBuffer, 81920);
	unsigned short *indices = (unsigned short *)R_AllocStaticIndexBuffer(
		&dx.particleCloudIndexBuffer, 12288);
	for (int x = 0; x != 8; ++x)
		for (int y = 0; y != 8; ++y)
			for (int z = 0; z != 16; ++z)
			{
				int particle = (x * 8 + y) * 16 + z;
				float xyz[3];
				xyz[0] = (rand() * (1.0f / 32767.0f) + x) * 0.25f - 1.0f;
				xyz[1] = (rand() * (1.0f / 32767.0f) + y) * 0.25f - 1.0f;
				xyz[2] = (rand() * (1.0f / 32767.0f) + z) * 0.125f - 1.0f;
				for (int corner = 0; corner != 4; ++corner)
				{
					vertices->xyz[0] = xyz[0];
					vertices->xyz[1] = xyz[1];
					vertices->xyz[2] = xyz[2];
					vertices->uv[0] = quadTexCoords[corner][0];
					vertices->uv[1] = quadTexCoords[corner][1];
					++vertices;
				}
				for (int index = 0; index != 6; ++index)
					*indices++ = (unsigned short)(4 * particle + quadIndices[index]);
			}
	R_FinishStaticIndexBuffer(dx.particleCloudIndexBuffer);
	R_FinishStaticVertexBuffer(dx.particleCloudVertexBuffer);
}

// Retail 10011e10/72: release particle cloud VB/IB.
void R_DestroyParticleCloudBuffer()
{
	if (dx.particleCloudVertexBuffer)
	{
		IDirect3DVertexBuffer9 *buffer = dx.particleCloudVertexBuffer;
		do
		{
			buffer->Release();
			buffer = 0;
		} while (alwaysfails);
		dx.particleCloudVertexBuffer = 0;
	}
	if (dx.particleCloudIndexBuffer)
	{
		IDirect3DIndexBuffer9 *buffer = dx.particleCloudIndexBuffer;
		do
		{
			buffer->Release();
			buffer = 0;
		} while (alwaysfails);
		dx.particleCloudIndexBuffer = 0;
	}
}

// Retail 10011e60: release pools before freeing the reserved skin arena.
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
#if GFX_VERSION >= 13
	R_ShutdownTempSkinBuf();
#else
	if (dx.tempSkinBuf)
	{
		ri.Z_VirtualFreeInternal(dx.tempSkinBuf);
		dx.tempSkinBuf = 0;
		dx.tempSkinPos = 0;
	}
#endif
}

// CoD4 name; Retail 10011f00/14, no callers in retail (R_CreateDevice inlines it).
void R_InitGamma()
{
	ri.Dvar_SetModified(r_gamma);
}

#pragma intrinsic(pow)
// Retail 10011f10: the existing I_fround expansion is accounted as assembly.
static __declspec(noinline) void R_CalcGammaRamp(GfxGammaRamp *gammaTable)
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

// Retail 10011fb0: the other real caller of the shared one-channel builder.
void R_SetColorMappings()
{
	GfxGammaRamp gammaTable;
	if (vidConfig.deviceSupportsGamma)
	{
		R_CalcGammaRamp(&gammaTable);
		RB_SetGammaRamp(&gammaTable);
	}
}

// Retail 10011fe0: signed integer division after widening the ushort entry.
void R_GammaCorrect(int bufferSize, byte *buffer)
{
	GfxGammaRamp gammaTable;
	R_CalcGammaRamp(&gammaTable);
	for (int index = 0; index < bufferSize; ++index)
		buffer[index] = (byte)(gammaTable.entries[buffer[index]] * 255 / 65535);
}

void R_InitImages();
void Material_Init();
GfxLightDef *R_RegisterLightDef(const char *name);

typedef char imageStartupLayoutCheck[
	offsetof(r_global_permanent_t, whiteImage) == 0x1008 &&
	offsetof(r_global_permanent_t, rawImage) == 0x1098 &&
	offsetof(r_global_permanent_t, waterColorImage) == 0x10a4 &&
	offsetof(r_global_permanent_t, rawTexdef) == 0x10e4 &&
	offsetof(MaterialTextureDef, samplerState) == 4 &&
	offsetof(MaterialTextureDef, semantic) == 5 &&
	offsetof(MaterialTextureDef, u) == 8 &&
	offsetof(DxState, samplerState) == 0x20e4 ? 1 : -1];

typedef char rendererSystemsLayoutCheck[(sizeof(GfxFog) == 32 &&
	offsetof(r_globals_t, sceneWaterMapSetupsCount) == 0x1028 &&
	offsetof(r_globals_t, fogSettings) == 0x146c &&
	offsetof(r_globals_t, fogIndex) == 0x150c && sizeof(DebugGlobals) == 84 &&
	offsetof(DebugGlobals, vertLimit) == 8 && offsetof(DebugGlobals, polyLimit) == 20 &&
	offsetof(DebugGlobals, stringLimit) == 32 && offsetof(DebugGlobals, lineLimit) == 56 &&
	offsetof(DebugGlobals, plumeLimit) == 80) ? 1 : -1];

void R_InitLightDefs();

// Retail 10012040/116: reset the normal debug globals, not the frame's debug block.
void R_InitSystems()
{
	R_InitImages();
	Material_Init();
	R_InitLoadWater();
	R_InitLightDefs();
	memset(rg.fogSettings, 0, sizeof(rg.fogSettings));
	memset(&debugGlobals, 0, sizeof(debugGlobals));
	rg.fogIndex = 0;
	debugGlobals.vertLimit = 4096;
	debugGlobals.polyLimit = 512;
	debugGlobals.stringLimit = 4096;
	debugGlobals.lineLimit = 16384;
	debugGlobals.plumeLimit = 4096;
	rg.registered = 1;
#if GFX_VERSION >= 13
	dx.startedRenderThread = 1;  // Retail 1.3 100120a0 stores 1 to 101d49d1
#endif
}

// Retail 100120c0/60: record attached window dimensions.
static void R_FinishAttachingToWindow(const GfxWindowParms *parms)
{
	dx.windows[dx.windowCount].hwnd = parms->hwnd;
	dx.windows[dx.windowCount].width = parms->width;
	dx.windows[dx.windowCount].height = parms->height;
	++dx.windowCount;
}

void R_InitRenderTargets();
void R_InitStaticModelCache();
void RB_SetInitialState();

// Retail 10012100/261: occlusion-query failures log and continue, event failure stops.
Bool R_CreateForInitOrReset()
{
	ri.Printf(0, "Initializing render targets...\n");
	R_InitRenderTargets();
	ri.Printf(0, "Initializing static model cache...\n");
	R_InitStaticModelCache();
	ri.Printf(0, "Initializing dynamic buffers...\n");
	R_CreateDynamicBuffers();
	ri.Printf(0, "Initializing particle cloud buffer...\n");
	R_CreateParticleCloudBuffer();
	ri.Printf(0, "Creating Direct3D queries...\n");
	dx.flushGpuQueryIssued = 0;
	HRESULT result = dx.device->CreateQuery(D3DQUERYTYPE_EVENT, &dx.flushGpuQuery);
	if (result < 0)
	{
		ri.Printf(0, "Event query creation failed: %s (0x%08x)\n", R_ErrorDescription(result), result);
		return 0;
	}
	for (int view = 0; view < 4; ++view)
		for (int query = 0; query < 2; ++query)
		{
			result = dx.device->CreateQuery(D3DQUERYTYPE_OCCLUSION, &sunFlareState[view].sunQuery[query]);
			if (result < 0)
				ri.Printf(0, "Occlusion query creation failed: %s (0x%08x)\n", R_ErrorDescription(result), result);
			sunFlareState[view].sunQueryIssued[query] = 0;
		}
	ri.Printf(0, "Setting initial state...\n");
	RB_SetInitialState();
	return 1;
}

void R_ShutdownRenderTargets();
void R_FlushStaticModelCache();
void R_ShutdownStaticModelCache();

// Retail 10012210/269: release each window, then targets, buffers and queries.
void R_ReleaseForShutdownOrReset()
{
	for (int index = 0; index < dx.windowCount; ++index)
		do
		{
			dx.windows[index].swapChain->Release();
			dx.windows[index].swapChain = 0;
		} while (alwaysfails);
	R_ShutdownRenderTargets();
	R_ShutdownStaticModelCache();
	R_DestroyDynamicBuffers();
	R_DestroyParticleCloudBuffer();
	if (dx.flushGpuQuery)
		do
		{
			dx.flushGpuQuery->Release();
			dx.flushGpuQuery = 0;
		} while (alwaysfails);
	for (unsigned int viewIndex = 0; viewIndex < 4; ++viewIndex)
		for (unsigned int queryIndex = 0; queryIndex < 2; ++queryIndex)
			if (sunFlareState[viewIndex].sunQuery[queryIndex])
				do
				{
					sunFlareState[viewIndex].sunQuery[queryIndex]->Release();
					sunFlareState[viewIndex].sunQuery[queryIndex] = 0;
				} while (alwaysfails);
}

struct GfxResolution { int width; int height; };

// Retail 10012320/51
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

// Retail 10012360/55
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

// Retail 100123a0/41
static int R_AddValidResolution(int count, GfxResolution *resolutions, int width, int height)
{
	if (count > 0 && resolutions[count - 1].width == width && resolutions[count - 1].height == height)
		return count;
	if (width < 640 || height < 480)
		return count;
	resolutions[count].width = width;
	resolutions[count].height = height;
	return count + 1;
}

// Retail 100123d0/738
void R_EnumDisplayModes(UINT adapter)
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

// Retail 100126c0/6
static D3DDEVTYPE R_GetDeviceType()
{
	return D3DDEVTYPE_HAL;
}

// Retail 100126d0/113: twenty tries per adapter, then at most one adapter-zero batch.
HRESULT R_CreateDeviceInternal(HWND hwnd, DWORD behavior, D3DPRESENT_PARAMETERS *present)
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

// Monitor selection.
struct GfxEnumMonitors
{
	int monitorIndex;
	HMONITOR foundMonitor;
};

// Retail 10012750/28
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

// Retail 10012770/95
HMONITOR R_ChooseMonitor()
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

// Retail 100127d0/66
unsigned int R_ChooseAdapter()
{
	HMONITOR monitor;
	unsigned int adapterCount;
	unsigned int adapterIndex;
	unsigned int found;

	monitor = R_ChooseMonitor();
	found = 0;
	adapterCount = dx.d3d9->GetAdapterCount();
	for (adapterIndex = 0; adapterIndex < adapterCount; adapterIndex++)
	{
		if (monitor && dx.d3d9->GetAdapterMonitor(adapterIndex) == monitor)
			found = adapterIndex;
	}
	return found;
}

// Retail 10012820/91
bool R_PreCreateWindow()
{
	UINT adapter;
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
	adapter = R_ChooseAdapter();
	dx.adapterIndex = adapter;
	R_StoreDirect3DCaps(adapter);
	R_EnumDisplayModes(dx.adapterIndex);
	return true;
}

// Retail 10012880/39: update GPU sync mode from dvars.
void R_UpdateGpuSyncType()
{
	if (r_multiGpu->current.enabled)
		dx.gpuSync = 0;
	else
		dx.gpuSync = r_gpuSync->current.integer;
}

typedef char deviceStartupLayoutCheck[(offsetof(DxGlobals, gpuSync) == 0x2c20 &&
	offsetof(DxGlobals, deviceLost) == 0x2d3c &&
	offsetof(DxGlobals, windowCount) == 0x2d48 && offsetof(DxGlobals, windows) == 0x2d4c &&
	sizeof(GfxWindowTarget) == 16 && offsetof(GfxWindowTarget, width) == 8 &&
	offsetof(r_backEndGlobals_t, sceneViewport) + offsetof(GfxViewport, width) == 0x3e8 &&
	offsetof(r_backEndGlobals_t, sceneViewport) + offsetof(GfxViewport, height) == 0x3ec &&
	offsetof(vidConfig_t, width) == 0 && offsetof(vidConfig_t, height) == 4) ? 1 : -1];

// Retail 100128b0/271: restore FP control even when device creation fails.
Bool R_CreateDevice(const GfxWindowParms *parms)
{
	HWND hwnd = parms->hwnd;
	D3DPRESENT_PARAMETERS present;
	R_SetD3DPresentParameters(&present, parms);
#if GFX_VERSION >= 13
	r_smp_backend_allowed = ri.Dvar_FindVar("r_smp_backend_allowed");
	DWORD behavior = r_smp_backend_allowed->current.enabled
		? D3DCREATE_HARDWARE_VERTEXPROCESSING | D3DCREATE_MULTITHREADED
		: D3DCREATE_HARDWARE_VERTEXPROCESSING;
	HRESULT result = R_CreateDeviceInternal(hwnd, behavior, &present);
	dx.haveThreadOwnership = 1;
#else
	HRESULT result = R_CreateDeviceInternal(hwnd, D3DCREATE_HARDWARE_VERTEXPROCESSING, &present);
#endif
	R_RestoreFpuControl();
	if (result < 0)
	{
		ri.Printf(0, "Couldn't create a Direct3D device: %s\n", R_ErrorDescription(result));
		return 0;
	}
	dx.deviceLost = 0;
	R_UpdateGpuSyncType();
	R_StoreWindowSettings(parms);
	backEnd.sceneViewport.width = vidConfig.width;
	backEnd.sceneViewport.height = vidConfig.height;
	if (!R_CreateForInitOrReset())
		return 0;
	ri.Dvar_SetModified(r_gamma);
	R_InitSystems();
	R_FinishAttachingToWindow(parms);
#if GFX_VERSION >= 13
	if (r_smp_backend_allowed->current.enabled)
	{
		R_ReleaseThreadOwnership();
		ri.Sys_ResumeThread(1);
	}
#endif
	return 1;
}

// Game window creation.
// Retail 100129c0/248: rectangle-adjust failure does not skip window creation.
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
	parms->hwnd = CreateWindowExA(extendedStyle, "CoD2", "Call of Duty 2 Multiplayer",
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

// Retail 10012ac0/55: create window and device, then hide splash and show window.
static Bool R_SetUpWindow(GfxWindowParms *parms)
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

// Retail 10012b00/131: prefer the preceding rate only for the same resolution.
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

// Retail 10012b90/133: the PC startup path forces fullscreen and preserves tileCount.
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
	parms->fullscreen = 1;
	parms->hwnd = 0;
	parms->aaSamples = r_aaSamples->current.integer;
}

// Retail 10012c20/91: lower AA first, then refresh, then resolution.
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

// Retail 10012c80/289: an existing device only reinitializes systems.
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

// Retail 10012db0/168: reload the current window index after Win32 calls.
void R_ShutdownDirect3D()
{
	R_ReleaseForShutdownOrReset();
	while (dx.windowCount)
	{
		--dx.windowCount;
		if (IsWindow(dx.windows[dx.windowCount].hwnd))
			DestroyWindow(dx.windows[dx.windowCount].hwnd);
		dx.windows[dx.windowCount].hwnd = 0;
	}
	if (dx.device)
		do
		{
			dx.device->Release();
			dx.device = 0;
		} while (alwaysfails);
	if (dx.d3d9)
		do
		{
			dx.d3d9->Release();
			dx.d3d9 = 0;
		} while (alwaysfails);
}

void R_RegisterDvars();
void R_RegisterCmds();

// Retail 10012e60/10
static void R_Register()
{
	R_RegisterDvars();
	R_RegisterCmds();
}

// Retail PC 1.0 sizes: rg 0x31a0, rgp 0x10f0
typedef char rgSizeCheck[(sizeof(r_globals_t) == 0x31a0 && sizeof(r_global_permanent_t) == 0x10f0) ? 1 : -1];

void RB_InitBackendGlobalStructs();
void RB_DecideDefaultSamplerState();

// Retail 10012e70/109: KisakCOD name; Mac 1.3 inlines these steps into R_Init
void R_InitGlobalStructs()
{
	memset(&rg, 0, sizeof(rg));
	memset(&rgp, 0, sizeof(rgp));
	RB_InitBackendGlobalStructs();
	RB_DecideDefaultSamplerState();
}

// Retail 10012ee0/43: Mac 1.3 inlines this into R_Init
void R_InitSinTable()
{
	int i;
	float angle;

	for (i = 0; i < 1024; i++)
	{
		angle = i * 0.3515625f;
		rg.sinTable[i] = (float)sin(angle * 0.017453292f);
	}
}

void FFT_Init(int *bitswap, complex_s *trigTable);

// Retail 10012f10/18
void R_InitWater()
{
	FFT_Init(rg.fftBitswap, rg.fftTrigTable);
}

// Retail 10012f30/11
void R_InitLoadWater()
{
	rg.sceneWaterMapSetupsCount = 0;
}

// Retail 10012f40/51: builds the one-model DObj used for model scene entities
void R_InitModelDObj()
{
	DObjModel_s model;

	model.model = 0;
	model.boneName = 0;
	model.ignoreCollision = 0;
	ri.DObjCreate(&model, 1, 0, rg.modelDObjBuf, 0);
	rg.modelDObj = (DObj_s *)rg.modelDObjBuf;
}

#if GFX_VERSION >= 13
void R_InitRenderThread();

// 1.3 only, Retail 10013040; name from KisakBlack R_InitThreads.
void R_InitThreads()
{
	ri.Printf(0, "Trying SMP acceleration...\n");
	R_InitRenderThread();
	ri.Printf(0, "...succeeded.\n");
}
#endif

void Swap_Init();
void R_InitRenderCmds();
void R_InitDrawGroups();
Font_s *R_RegisterFont(const char *name, int imageTrack);
int RB_CalcSunSpriteSamples();

typedef char rendererInitLayoutCheck[(offsetof(r_globals_t, fftTrigTable) == 0x2510
	&& offsetof(r_globals_t, fftBitswap) == 0x2d10
	&& offsetof(r_backEndGlobals_t, debugFont) == 0x36b58
	&& offsetof(DxGlobals, sunSpriteSamples) == 0x2c2c) ? 1 : -1];

void RB_RegisterBackendAssets();

// Retail 10012f80/169: preserve the retail startup and publication order.
void R_Init()
{
	ri.Printf(0, "----- R_Init -----\n");
	Swap_Init();
	R_Register();
	R_InitGlobalStructs();
	R_InitRenderCmds();
	R_InitDrawGroups();
	R_InitHardware();
	RB_RegisterBackendAssets();
	R_InitSinTable();
	R_InitWater();
	R_InitModelDObj();
	dx.sunSpriteSamples = RB_CalcSunSpriteSamples();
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
void Material_ClearAll();
void R_UnlockSkinnedCache();

typedef char rendererShutdownLayoutCheck[(sizeof(MaterialGlobals) == 0x299c
	&& offsetof(refimport_t, Dvar_UnregisterSystem) == (GFX_VERSION >= 13 ? 0x8c : 0x88)
	&& offsetof(refimport_t, Cmd_RemoveCommand) == (GFX_VERSION >= 13 ? 0x10c : 0x108)) ? 1 : -1];

// Retail 10013030/68: clear streams if device is active.
static void R_ShutdownStreams()
{
	if (dx.device && !dx.deviceLost)
		RB_ClearAllStreamSources();
}

// Retail 10013080/265: logical shutdown always runs; hardware teardown is optional.
void R_Shutdown(int destroyWindow)
{
	rg.registered = 0;
#if GFX_VERSION >= 13
	dx.startedRenderThread = 0;
#endif
	R_ShutdownStreams();
	R_ShutdownBackendData();
	R_ShutdownDebug();
	RB_SaveLightVisHistory();
	R_ShutdownLightDefs();
	R_ShutdownWorld();
	R_ShutdownFonts();
	R_ReleaseAllModels();
	Material_ClearAll();
	R_ShutdownImages();
	rgp.world = 0;
	R_UnlockSkinnedCache();
	R_FlushStaticModelCache();
	if (destroyWindow)
	{
		R_ShutdownDirect3D();
		R_UnregisterDvars();
	}
	R_UnregisterCmds();
}

typedef char rendererRegistrationLayoutCheck[(sizeof(vidConfig_t) == 44) ? 1 : -1];

// Retail 10013190/26: initialize on every call before publishing all eleven words.
void R_BeginRegistration(vidConfig_t *config)
{
	R_Init();
	*config = vidConfig;
}

#include "rb_commands.h"
GfxCmdHeader *R_GetCommandBuffer(int renderCmd, int bytes);

// Retail 100131b0/79: queues the header-only touch-all-images command (id 0x21).
void R_EndRegistration()
{
	R_GetCommandBuffer(0x21, sizeof(GfxCmdHeader));
}

int R_EndDrawGroupLoop(int group, int view);
void R_EndDrawGroupSection(int group);

// Retail 10013200/79
void R_EndView(int viewIndex)
{
	R_EndDrawGroupLoop(4, viewIndex);
	R_EndDrawGroupSection(4);
}

void R_IssueDrawGroups();

// Retail 10013250/5
void R_DoneRenderingViews()
{
	R_IssueDrawGroups();
}

// Retail 10013260/10
void R_TrackStatistics(trStatistics_t *stats)
{
	rg.stats = stats;
}

#if GFX_VERSION >= 13
extern GfxBackEndData *frontEndDataOut;

// 1.3 moves it here, Retail 10013380 (before GetRefAPI), with the query test inline.
Bool RB_IsGpuFinished();
int RB_IsGpuFenceFinished()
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
#endif

// Retail 10013270/1051: copy imports and clear all 108 exports before version validation.

#if GFX_VERSION >= 13
void R_InitCriticalSections();
#endif
extern "C" RendererExports59 *GetRefAPI(int apiVersion, const refimport_t *imports)
{
	// function-local, so LTCG emits it after the file-scope globals (retail 1076a880)
	static RendererExports59 re;
#if GFX_VERSION >= 13
	R_InitCriticalSections();
#endif
	memcpy(&ri, imports, sizeof(ri));
	memset(&re, 0, sizeof(re));
#if GFX_VERSION >= 13
#define REF_API_VERSION 60  // Retail 1.3 GetRefAPI cmp 0x3c
#else
#define REF_API_VERSION 59
#endif
	if (apiVersion != REF_API_VERSION)
	{
		ri.Printf(0, "Mismatched REF_API_VERSION: expected %i, got %i\n", REF_API_VERSION, apiVersion);
		return 0;
	}
	re.R_Shutdown = R_Shutdown;
	re.R_BeginRegistration = R_BeginRegistration;
	re.R_RegisterModel = R_RegisterModel;
	re.R_RegisterInlineModel = R_RegisterInlineModel;
	re.R_GetMinSpecImageMemory = R_GetMinSpecImageMemory;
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
	re.R_BeginDebugFrame = R_BeginDebugFrame;
	re.R_EndDebugFrame = R_EndDebugFrame;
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
#if GFX_VERSION >= 13
	re.R_InitThreads = R_InitThreads;
#endif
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
	re.R_BeginDelayedDrawing = R_BeginDelayedDrawing;
	re.R_EndDelayedDrawing = R_EndDelayedDrawing;
	re.R_IssueDelayedDrawing = R_IssueDelayedDrawing;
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
	re.Material_Duplicate = Material_Duplicate;
	re.R_DuplicateFont = R_DuplicateFont;
	re.XModelReadSurface = XModelReadSurface;
	re.R_LoadXSkins = R_LoadXSkins;
	re.XSurfaceGetVerts = XSurfaceGetVerts;
	re.XSurfaceGetTris = XSurfaceGetTris;
	re.XSurfaceGetNumTris = XSurfaceGetNumTris;
	re.XSurfaceGetNumVerts = XSurfaceGetNumVerts;
	re.R_SyncRenderThread = R_SyncRenderThread;
	re.R_AbortRenderCommands = R_AbortRenderCommands;
	re.RB_IsGpuFenceFinished = RB_IsGpuFenceFinished;
#if GFX_VERSION >= 13
	re.RB_GpuSyncDelay = RB_GpuSyncDelay;
#else
	re.RB_AdaptiveGpuSyncWait = RB_AdaptiveGpuSyncWait;
	re.RB_GpuWaited = RB_GpuWaited;
#endif
	re.R_SetLodOrigin = R_SetLodOrigin;
	return &re;
}

// Retail 10013690/319: construct reset parameters before releasing resources.
void R_ResetDevice()
{
	GfxWindowParms parms;
	parms.hwnd = dx.windows[0].hwnd;
	parms.x = 0;
	parms.y = 0;
	parms.width = dx.windows[0].width;
	parms.height = dx.windows[0].height;
	parms.hz = vidConfig.displayFrequency;
	parms.fullscreen = vidConfig.isFullscreen != 0;
	parms.aaSamples = r_aaSamples->current.integer;
	D3DPRESENT_PARAMETERS present;
	R_SetD3DPresentParameters(&present, &parms);
	R_ReleaseForShutdownOrReset();
	HRESULT result = dx.device->Reset(&present);
	R_RestoreFpuControl();
	if (result < 0)
		R_FatalInitError(va("Couldn't reset a lost Direct3D device - IDirect3DDevice9::Reset returned 0x%08x (%s)",
			result, R_ErrorDescription(result)));
	dx.deviceLost = 0;
	if (!R_CreateForInitOrReset())
		R_FatalInitError("Couldn't reinitialize after a lost Direct3D device");
}

// Retail 100137d0/20: only DEVICELOST postpones recovery.
Bool R_CanRecoverLostDevice()
{
	HRESULT hr = dx.device->TestCooperativeLevel();
	return hr != D3DERR_DEVICELOST;
}

void R_ReleaseLostImages();
void Material_ReleaseDeviceObjects();
void R_ReleaseWorld();
void R_ReloadWorld();
void Material_ReloadDeviceObjects();
void R_ReloadLostImages();

// Retail 100137f0/203: only DEVICELOST postpones recovery; other results continue.
Bool R_RecoverLostDevice()
{
	if (!R_CanRecoverLostDevice())
		return 0;
	ri.Printf(0, "Recovering lost device...\n");
	R_ReleaseAllModels();
	R_ReleaseLostImages();
	Material_ReleaseDeviceObjects();
	if (rgp.world)
		R_ReleaseWorld();
	R_ResetDevice();
	if (rgp.world)
		R_ReloadWorld();
	Material_ReloadDeviceObjects();
	R_ReloadLostImages();
	R_FinishLoadingModels();
	// stand-in: single-trip while(!done) makes the compiler align the label like retail
	{
		int done = 0;
		while (!done)
		{
			dx.sunSpriteSamples = RB_CalcSunSpriteSamples();
			done = 1;
		}
	}
	ri.Printf(0, "Finished recovering lost device.\n");
	return 1;
}

// Retail 100138c0/112
void R_Error(errorParm_t code, const char *fmt, ...)
{
	char text[1024];
	va_list ap;

	if (ri.Sys_IsMainThread())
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

#if GFX_VERSION >= 13
// 1.3 only, Retail 10013ad0..10013b11. Names unconfirmed.
extern CRITICAL_SECTION s_criticalSections[1];

void R_InitCriticalSections()
{
	InitializeCriticalSection(&s_criticalSections[0]);
}

void R_EnterCriticalSection(int index)
{
	EnterCriticalSection(&s_criticalSections[index]);
}

void R_LeaveCriticalSection(int index)
{
	LeaveCriticalSection(&s_criticalSections[index]);
}
#endif

