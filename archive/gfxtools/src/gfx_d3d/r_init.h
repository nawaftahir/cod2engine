// Declarations used by the renderer startup code.
#pragma once
#include "r_window.h"

extern const dvar_t *r_swapInterval;
extern const dvar_t *r_multiGpu;
extern const dvar_t *r_gpuSync;
extern const dvar_t *r_aspectRatio;

extern "C" __declspec(dllimport) int __stdcall GetSystemMetrics(int nIndex);

void R_InitTempSkinBuf();
void R_ShutdownTempSkinBuf();
void *R_AllocStaticVertexBuffer(IDirect3DVertexBuffer9 **vb, int sizeInBytes);
void R_FinishStaticVertexBuffer(IDirect3DVertexBuffer9 *vb);
void R_FreeStaticVertexBuffer(IDirect3DVertexBuffer9 *vb);
void *R_AllocStaticIndexBuffer(IDirect3DIndexBuffer9 **ib, int sizeInBytes);
void R_FinishStaticIndexBuffer(IDirect3DIndexBuffer9 *ib);
void R_FreeStaticIndexBuffer(IDirect3DIndexBuffer9 *ib);
void R_InitImages();
void R_ShutdownImages();
void R_ReleaseLostImages();
void R_ReloadLostImages();
void Material_Init();
void Material_Shutdown();
void Material_ReleaseAll();
void Material_ReloadAll();
void Material_FinishLoading();
void R_InitLoadWater();
void R_InitFonts();
void R_ShutdownFonts();
void R_InitLightDefs();
void R_ShutdownLightDefs();
void R_InitDebug();
void R_InitRenderTargets();
void R_ShutdownRenderTargets();
void RB_SetInitialState();
void RB_InitSceneViewport();
void RB_SetWindow(int windowIndex);
void R_ShutdownWorld();
void R_ReleaseWorld();
void R_ReloadWorld();
void R_ShutdownModels();
void R_ReleaseAllModels();
void R_OptimizeAllModels();
void R_RegisterDvars();
void R_UnregisterDvars();
void R_RegisterCmds();
void R_UnregisterCmds();
void RB_InitBackendGlobalStructs();
void RB_DecideDefaultSamplerState();
void RB_ClearAllStreamSources();
void RB_SaveLightVisHistory();
void R_ShutdownBackendData();
void R_UnlockSkinnedCache();
void Swap_Init();
void R_InitRenderCmds();
void R_InitDrawGroups();
void R_AddCmdTouchAllImages();
void FFT_Init(int *bitswap, complex_s *trigTable);
int R_EndDrawGroupLoop(int group, int view);
void R_EndDrawGroupSection(int group);
void R_IssueDrawGroups();
Bool R_RecoverLostDevice();

int R_DynamicVertexSize()
{
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		return 36;
	return 64;
}

/* Direct3D resets the FPU control word. */
static void R_RestoreFpuControl()
{
	_controlfp(_PC_24, _MCW_PC);
	_controlfp(_MCW_EM, _MCW_EM);
}
