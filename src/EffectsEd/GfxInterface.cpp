#include "stdafx.h"
#include "../src/universal/assertive.h"
#include <math.h>
#include "EffectsEdShared.h"
#include "GfxInterface.h"
#include "../src/qcommon/qcommon.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/com_math.h"
#include "../src/cgame_mp/cg_local_mp.h"
#include "../src/universal/com_files.h"
#include "../src/universal/dvar.h"

#include "../src/qcommon/com_bsp.h"
#include "GfxFakeImports.h"
#include "MediaStore.h"
#include "../src/xanim/xanim_public.h"
#include "GamePathDlg.h"
#include "EffectsEdRegistry.h"
#include "../src/script/scr_stringlist.h"
#include "../src/EffectsCore/FxUtil.h"

#include "../src/renderer/refimport.h"

refexport_t re;
cg_t s_cg;
HMODULE hGfxDll = NULL;
void Gfx_LoadRenderer() // original name unknown
{
	refimport_t ri;
	refexport_t *(*GetRefAPI)(int, refimport_t *);
	refexport_t *ret;

	hGfxDll = LoadLibrary("gfx_d3d_tools.dll");
	if (!hGfxDll)
		Com_Error(ERR_FATAL, "couldn't load renderer dll");
	GetRefAPI = (refexport_t *(*)(int, refimport_t *))GetProcAddress(hGfxDll, "GetRefAPI");
	if (!GetRefAPI)
	{
		FreeLibrary(hGfxDll);
		Com_Error(ERR_FATAL, "couldn't get renderer API");
	}

	memset(&ri, 0, sizeof(ri));
	ri.Cmd_AddCommand = (void *)Cmd_AddCommand;
	ri.Cmd_RemoveCommand = (void *)Cmd_RemoveCommand;
	ri.Cmd_Argc = (void *)Cmd_Argc;
	ri.Cmd_Argv = (void *)Cmd_Argv;
	ri.Cbuf_ExecuteText = (void *)Cbuf_ExecuteText;
	ri.Printf = (void *)Renderer_Printf;
	ri.Error = (void *)Com_Error;
	ri.Milliseconds = (void *)Renderer_Milliseconds;
	ri.Hunk_AllocInternal = (void *)Hunk_AllocInternal;
	ri.Hunk_AllocateTempMemoryInternal = (void *)Hunk_AllocateTempMemoryInternal;
	ri.Z_MallocInternal = (void *)Z_MallocInternal;
	ri.Z_FreeInternal = (void *)Z_FreeInternal;
	ri.Hunk_AllocAlignInternal = (void *)Hunk_AllocAlignInternal;
	ri.Z_VirtualReserveInternal = (void *)Z_VirtualReserveInternal;
	ri.Z_VirtualCommitInternal = (void *)Z_VirtualCommitInternal;
	ri.Z_VirtualDecommitInternal = (void *)Z_VirtualDecommitInternal;
	ri.Z_VirtualFreeInternal = (void *)Z_VirtualFreeInternal;
	ri.Hunk_FreeTempMemory = (void *)Hunk_FreeTempMemory;
	ri.Hunk_ClearTempMemory = (void *)Hunk_ClearTempMemory;
	ri.Hunk_HideTempMemory = (void *)Hunk_HideTempMemory;
	ri.Hunk_ShowTempMemory = (void *)Hunk_ShowTempMemory;
	ri.Hunk_CheckTempMemoryClear = (void *)Hunk_CheckTempMemoryClear;
	ri.Sys_DirectXFatalError = (void *)Sys_DirectXFatalError;
	ri.Sys_ShowSplashWindow = (void *)Sys_ShowSplashWindow;
	ri.Sys_HideSplashWindow = (void *)Sys_HideSplashWindow;
	ri.Sys_LoadingKeepAlive = (void *)Sys_LoadingKeepAlive;
	ri.FS_ReadFile = (void *)FS_ReadFile;
	ri.FS_FreeFile = (void *)FS_FreeFile;
	ri.FS_FOpenFileRead = (void *)FS_FOpenFileRead;
	ri.FS_WriteFile = (void *)FS_WriteFile;
	ri.FS_FreeFileList = (void *)FS_FreeFileList;
	ri.FS_ListFiles = (void *)FS_ListFiles;
	ri.FS_FileExists = (void *)FS_FileExists;
	ri.FS_FOpenFileByMode = (void *)FS_FOpenFileByMode;
	ri.FS_FCloseFile = (void *)FS_FCloseFile;
	ri.FS_Read = (void *)FS_Read;
	ri.FS_Write = (void *)FS_Write;
	ri.CM_SaveLump = (void *)CM_SaveLump;
	ri.CM_GetPlaneNum = (void *)CM_GetPlaneNum;
	ri.CM_BoxTrace = (void *)CM_BoxTrace;
	ri.CM_BoxSightTrace = (void *)CM_BoxSightTrace;
	ri.Dvar_RegisterBool = (void *)Dvar_RegisterBool;
	ri.Dvar_RegisterInt = (void *)Dvar_RegisterInt;
	ri.Dvar_RegisterFloat = (void *)Dvar_RegisterFloat;
	ri.Dvar_RegisterString = (void *)Dvar_RegisterString;
	ri.Dvar_RegisterEnum = (void *)Dvar_RegisterEnum;
	ri.Dvar_RegisterColor = (void *)Dvar_RegisterColor;
	ri.Dvar_RegisterVec2 = (void *)Dvar_RegisterVec2;
	ri.Dvar_RegisterVec3 = (void *)Dvar_RegisterVec3;
	ri.Dvar_RegisterVec4 = (void *)Dvar_RegisterVec4;
	ri.Dvar_ClearModified = (void *)Dvar_ClearModified;
	ri.Dvar_SetModified = (void *)Dvar_SetModified;
	ri.Dvar_UpdateEnumDomain = (void *)Dvar_UpdateEnumDomain;
	ri.Dvar_UnregisterSystem = (void *)Dvar_UnregisterSystem;
	ri.Dvar_ChangeResetValue = (void *)Dvar_ChangeResetValue;
	ri.Dvar_IsAtDefaultValue = (void *)Dvar_IsAtDefaultValue;
	ri.Dvar_SetBool = (void *)Dvar_SetBool;
	ri.Dvar_SetInt = (void *)Dvar_SetInt;
	ri.Dvar_SetFloat = (void *)Dvar_SetFloat;
	ri.Dvar_SetString = (void *)Dvar_SetString;
	ri.Dvar_SetColor = (void *)Dvar_SetColor;
	ri.Dvar_SetVec2 = (void *)Dvar_SetVec2;
	ri.Dvar_SetVec3 = (void *)Dvar_SetVec3;
	ri.Dvar_SetVec4 = (void *)Dvar_SetVec4;
	ri.Dvar_SetFromString = (void *)Dvar_SetFromString;
	ri.Dvar_SetBoolByName = (void *)Dvar_SetBoolByName;
	ri.Dvar_SetIntByName = (void *)Dvar_SetIntByName;
	ri.Dvar_SetFloatByName = (void *)Dvar_SetFloatByName;
	ri.Dvar_SetStringByName = (void *)Dvar_SetStringByName;
	ri.Dvar_SetColorByName = (void *)Dvar_SetColorByName;
	ri.Dvar_SetVec2ByName = (void *)Dvar_SetVec2ByName;
	ri.Dvar_SetVec3ByName = (void *)Dvar_SetVec3ByName;
	ri.Dvar_SetVec4ByName = (void *)Dvar_SetVec4ByName;
	ri.Dvar_SetFromStringByName = (void *)Dvar_SetFromStringByName;
	ri.Dvar_GetBool = (void *)Dvar_GetBool;
	ri.Dvar_GetInt = (void *)Dvar_GetInt;
	ri.Dvar_GetFloat = (void *)Dvar_GetFloat;
	ri.Dvar_GetString = (void *)Dvar_GetString;
	ri.Dvar_GetVariantString = (void *)Dvar_GetVariantString;
	ri.Dvar_EnumToString = (void *)Dvar_EnumToString;
	ri.Dvar_Reset = (void *)Dvar_Reset;
	ri.Com_SaveDvarsToBuffer = (void *)Com_SaveDvarsToBuffer;
	ri.Com_LoadDvarsFromBuffer = (void *)Com_LoadDvarsFromBuffer;
	ri.Com_GetBsp = (void *)Com_GetBsp;
	ri.SEH_ReadCharFromString = (void *)SEH_ReadCharFromString;
	ri.CL_UpdateDebugData = (void *)CL_UpdateDebugData;
	ri.CL_FlushDebugData = (void *)CL_FlushDebugData;
	ri.StatMon_Warning = (void *)StatMon_Warning;
	ri.XModelPrecache = (void *)XModelPrecache;
	ri.XModelGetSurfaces = (void *)XModelGetSurfaces;
	ri.XModelBad = (void *)XModelBad;
	ri.Hunk_OverrideDataForFile = (void *)Hunk_OverrideDataForFile;
	ri.XModelGetNumLods = (void *)XModelGetNumLods;
	ri.XModelSetTestLods = (void *)XModelSetTestLods;
	ri.XModelGetLodForDist = (void *)XModelGetLodForDist;
	ri.XModelGetLodOutDist = (void *)XModelGetLodOutDist;
	ri.XModelGetSurfaceName = (void *)XModelGetSurfaceName;
	ri.XModelGetName = (void *)XModelGetName;
	ri.XModelGetFlags = (void *)XModelGetFlags;
	ri.XModelNumBones = (void *)XModelNumBones;
	ri.XModelGetSkins = (void *)XModelGetSkins;
	ri.XModelGetMemUsage = (void *)XModelGetMemUsage;
	ri.XModelGetLodName = (void *)XModelGetLodName;
	ri.XModelGetBasePose = (void *)XModelGetBasePose;
	ri.XModelGetBasePoseBone = (void *)XModelGetBasePoseBone;
	ri.DObjBad = (void *)DObjBad;
	ri.DB_EnumXAssets = (void *)DB_EnumXAssets;
	ri.Sys_GetValue = (void *)Sys_GetValue;
	ri.Sys_IsMainThread = (void *)Sys_IsMainThread;
	ri.Sys_IsRenderThread = (void *)Sys_IsRenderThread;
	ri.DObjGetBounds = (void *)DObjGetBounds;
	ri.DObjGetSurface = (void *)DObjGetSurface;
	ri.DObjGetNumModels = (void *)DObjGetNumModels;
	ri.DObjGetNumSurfaces = (void *)DObjGetNumSurfaces;
	ri.DObjGetSurfaces = (void *)DObjGetSurfaces;
	ri.DObjGetModel = (void *)DObjGetModel;
	ri.DObjGetSurfaceName = (void *)DObjGetSurfaceName;
	ri.DObjCreate = (void *)DObjCreate;
	ri.DObjGetAllocSkelSize = (void *)DObjGetAllocSkelSize;
	ri.DObjCreateSkel = (void *)DObjCreateSkel;
	ri.DObjCalcAnim = (void *)DObjCalcAnim;
	ri.DObjCalcSkel = (void *)DObjCalcSkel;
	ri.DObjGetRotTransArray = (void *)DObjGetRotTransArray;
	ri.DObjGetMatrixArray = (void *)DObjGetMatrixArray;
	ri.DObjGetMatOffset = (void *)DObjGetMatOffset;
	ri.DObjNumBones = (void *)DObjNumBones;
	ri.DObjGetBoneInfo = (void *)DObjGetBoneInfo;
	ri.DObjGetLodForDist = (void *)DObjGetLodForDist;
	ri.DObjGetLodOutDist = (void *)DObjGetLodOutDist;
	ri.DObjCompleteHierarchyBits = (void *)DObjCompleteHierarchyBits;
	ri.DObjSetModel = (void *)DObjSetModel;
	ri.CIN_UploadCinematic = (void *)CIN_UploadCinematic;
	ri.CIN_PlayCinematic = (void *)CIN_PlayCinematic;
	ri.CIN_RunCinematic = (void *)CIN_RunCinematic;
	ri.CG_DObjCalcPose = (void *)CG_DObjCalcPose;
	ri.LostVisuals = (void *)Renderer_LostVisuals;
	ri.AssertHandler = (void *)MyAssertHandler;
	ri.slot139 = (void *)RefImport_ReturnFloat1;
	ri.slot140 = (void *)RefImport_ReturnFloat2;
	ri.GetVirtualWidthFromRealWidth = (void *)GetVirtualWidthFromRealWidth;
	ri.slot142 = (void *)RefImport_ReturnFloat3;

	ret = GetRefAPI(60, &ri);
	if (!ret)
	{
		FreeLibrary(hGfxDll);
		Com_Error(ERR_FATAL, "couldn't init renderer");
	}
	re = *ret;
}

#define CONTENTS_SOLID 1

#include <math.h>

float randomf();
float crandom();

static bool s_scenePaused = false;
// use unknown
float g_unusedFloats[18] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f, -19.0f, 0.0f, 0.0f, 59.0f, -99.0f, 0.0f, 20.0f, 0.0f, 0.0f, 0.0f };
static bool s_viewChanged = true;
static float s_windGoal[3] = { 20.0f, 5.0f, 0.0f };

void Gfx_Shutdown() // original name unknown
{
	Media_ClearNames();
	if (re.Shutdown)
	{
#line 287
		assert(AppVars.bGfxInitialized);
		AppVars.bGfxInitialized = false;
		re.Shutdown(1);
		DObjShutdown();
		FS_ResetFiles();
		FS_Shutdown(1);
		Hunk_Clear();
		Hunk_Shutdown();
		FreeLibrary(hGfxDll);
		Com_InitHunkMemory();
	}

	memset(&re, 0, sizeof(re));


	assert(!re.Shutdown);
	assert(!AppVars.bGfxInitialized);
}


void Gfx_Init() // original name unknown
{
	vidConfig_t vidConfig;

	s_cg.time = 0;
	s_cg.frametime = 0;
	s_cg.clientFrame = 0;
	VectorClear(s_cg.wind);



	GamePath_Init();
	Registry_GetBool(g_regDrawAxes, &AppVars.drawAxes);
	Registry_GetBool(g_regDrawWindVector, &AppVars.drawWindVector);
	Registry_GetBool(g_regDrawRoom, &AppVars.drawRoom);
	Registry_GetBool(g_regDrawWireframe, &AppVars.drawWireframe);

	assert(!AppVars.bGfxInitialized);
	assert(!re.Shutdown);

	SL_Restart();
	DObjInit();
	Gfx_LoadRenderer();
	re.BeginRegistration(&vidConfig);


	assert(AppVars.hWnd);
	re.InitRendererForWindow(AppVars.hWnd);
	re.EndRegistration();
	AppVars.font = re.RegisterFont("fonts/qerfont", 7);
	AppVars.white = re.RegisterMaterial("white", 3, 0);
	AppVars.opaque = re.RegisterMaterial("$opaque", 3, 0);
	AppVars.additive = re.RegisterMaterial("$additive", 3, 0);
	Dvar_SetIntByName("r_vc_compile", 0);
	Com_LoadBsp("maps/effectsEd_box.d3dbsp");
	CM_LoadBoxPlanes();
	re.LoadWorld("maps/effectsEd_box.d3dbsp", NULL);
	Com_UnloadBsp();
	AppVars.bGfxInitialized = true;
}

void FX_TraceStub(float *fraction, const float *start, const float *mins, const float *maxs, const float *end, int skipNumber, int mask, int capsule) // original name unknown
{
#line 360
	assert(skipNumber == -1);
	assert(mask == CONTENTS_SOLID);
	memset(fraction, 0, sizeof(int));
	*fraction = 1.0f;
}

int CL_MarkFragments(const vec3_t *points, const vec_t *origin, const vec3_t *axis, float radius, int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragmentBuffer, MaterialHandle markMaterial)
{
	return re.MarkFragments(points, origin, axis, radius, maxPoints, verts, maxFragments, fragmentBuffer, markMaterial);
}

void CL_AddPolyToScene(MaterialHandle mtlHandle, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts)
{
	re.AddPolyToScene(mtlHandle, lmapIndex, vertCount, verts);
}

void Gfx_InitMarks() // original name unknown
{
	CG_InitMarkPolys();
}

void Gfx_AddEntity(const GfxEntity *ent, GfxModel sceneModel, const centity_s *cent) // original name unknown
{
	GfxEntity e = *ent;
	if (AppVars.effectOverdraw)
		e.customMaterial = AppVars.additive;
	else if (!e.customMaterial || AppVars.effectTextured)
		e.customMaterial = AppVars.white;
#line 413
	assert(re.AddRefEntityToScene);
	re.AddRefEntityToScene(&e, sceneModel, cent);
}

extern const GfxPointVertex s_axisVerts[6] =
{
	{ { 0.0f, 0.0f, 0.0f }, { 0, 0, 255, 255 } },
	{ { 16.0f, 0.0f, 0.0f }, { 0, 0, 255, 255 } },
	{ { 0.0f, 0.0f, 0.0f }, { 0, 255, 0, 255 } },
	{ { 0.0f, 16.0f, 0.0f }, { 0, 255, 0, 255 } },
	{ { 0.0f, 0.0f, 0.0f }, { 255, 0, 0, 255 } },
	{ { 0.0f, 0.0f, 16.0f }, { 255, 0, 0, 255 } },
};

extern cg_t *const cg = &s_cg;
#define cg (&s_cg)


void Gfx_UpdateScene(bool paused, int time) // original name unknown
{
	float ftime;
	float fdt;

#line 420
	assert(re.ClearScene);
	s_scenePaused = paused;
	s_cg.frametime = time - s_cg.time;
	s_cg.time = time;
	ftime = (float)time;
	fdt = (float)s_cg.frametime;
	s_cg.wind[0] += cos(ftime * 0.0005f) * fdt * (0.01f * 5.0f);
	s_cg.wind[1] += sin(ftime * 0.0006f) * fdt * 0.06f;
	s_cg.wind[2] += cos(ftime * 0.0007f) * fdt * 0.04f;
	VectorMA(s_cg.wind, 0.05f, s_windGoal, s_cg.wind);
	VectorScale(s_cg.wind, 0.95f, s_cg.wind);
	if (randomf() > 0.99f)
	{
		VectorSet(s_windGoal, crandom() * 60.0f, crandom() * 60.0f, crandom() * 10.0f);
	}
	privateEffectActiveCountBolt = 0;
	initialEffectActiveCountBolt = 0;
	privateEffectActiveCountNonBolt = 0;
	initialEffectActiveCountNonBolt = 0;
	cullEffectCountNonBolt = 0;
	cullEffectCountBolt = 0;
	visibleEffectCountNonBolt = 0;
	visibleEffectCountBolt = 0;
	re.ClearScene();
}

void Gfx_DrawAxes() // original name unknown
{
	float origin[3];
	GfxPointVertex verts[6];
	int i;

	if (AppVars.drawAxes)
	{
		GetEffectPlay()->GetSpawnOrigin(&origin[0], &origin[1], &origin[2]);
		for (i = 0; i != 6; i++)
		{
			VectorAdd(origin, s_axisVerts[i].xyz, verts[i].xyz);
			*(unsigned int *)verts[i].color = *(const unsigned int *)s_axisVerts[i].color;
		}
		re.DrawLines(3, 2, verts);
	}
}

void Gfx_DrawWindVector() // original name unknown
{
	float dir[3];
	float origin[3];
	unsigned char color[4];
	GfxPointVertex verts[2];
	float len;

	color[0] = 0;
	color[1] = 192;
	color[2] = 192;
	color[3] = 255;
	if (AppVars.drawWindVector)
	{
		GetEffectPlay()->GetSpawnOrigin(&origin[0], &origin[1], &origin[2]);
		len = Vec3NormalizeTo(s_cg.wind, dir);
		if (len > 50.0f)
			len = 50.0f;
		len = len * 0.2f + 6.0f;
		VectorCopy(origin, verts[0].xyz);
		*(unsigned int *)verts[0].color = *(unsigned int *)color;
		VectorMA(origin, len, dir, verts[1].xyz);
		*(unsigned int *)verts[1].color = *(unsigned int *)color;
		re.DrawLines(1, 3, verts);
	}
}

void Gfx_ResizeWindow(int width, int height) // original name unknown
{
	s_viewChanged = true;
	if (re.ResizeWindow)
		re.ResizeWindow(AppVars.hWnd, width, height);
}

void Gfx_DrawMaterialPreview() // original name unknown
{
	int size;
	PreviewMaterial mat = GetEffectPlay()->GetPreviewMaterial();

	size = I_min(s_cg.refdef.width, s_cg.refdef.height);
	re.DrawStretchPic((float)((s_cg.refdef.width - size) / 2), (float)((s_cg.refdef.height - size) / 2), (float)size, (float)size, 0.0f, 0.0f, 1.0f, 1.0f, colorWhite, (Material *)mat.handle);
}

void Gfx_BeginFrame() // original name unknown
{
#line 531
	assert(AppVars.bGfxInitialized);
	if (AppVars.effectWireframe)
		Dvar_SetIntByName("r_showtris", 1);
	else
		Dvar_SetIntByName("r_showtris", 0);
	re.SetupRendertarget_CheckDevice(AppVars.hWnd);
	re.BeginFrame();
	re.ClearScreen(3, AppVars.bgColor, 1.0f, 0);
	re.Ed_SetupCamera(s_cg.refdef.vieworg, s_cg.refdef.viewaxis, s_cg.refdef.fov_x, s_cg.refdef.fov_y);
	s_cg.refdef.blurRadius = 0.0f;
	s_cg.refdef.viewIndex = 0;
}

void Gfx_RenderFrame() // original name unknown
{
#line 552
	assert(AppVars.bGfxInitialized);
	assert(re.Shutdown);
	if (GetEffectPlay()->IsPreviewing())
	{
		Gfx_DrawMaterialPreview();
	}
	else
	{
		re.RenderScene(&s_cg.refdef);
		if (!AppVars.effectOverdraw)
		{
			Gfx_DrawAxes();
			Gfx_DrawWindVector();
		}
		re.EndView(0);
		re.DoneRenderingViews();
	}
	re.EndFrame();
	re.CheckTargetWindow(AppVars.hWnd);
	Hunk_ClearTempMemory();
}

void Gfx_ViewChanged() // original name unknown
{
	s_viewChanged = true;
}

void Gfx_UpdateFov() // original name unknown
{
	RECT rect;
	float w, h;

	GetWindowRect(AppVars.hWnd, &rect);
	s_cg.refdef.width = rect.right - rect.left;
#line 588
	assert(cg->refdef.width > 0);
	s_cg.refdef.height = rect.bottom - rect.top;
	assert(cg->refdef.height > 0);
	w = (float)s_cg.refdef.width;
	h = (float)s_cg.refdef.height;
	if (w > h)
	{
		s_cg.refdef.fov_x = 90.0f;
		s_cg.refdef.fov_y = atan2(h, w) * 114.591552734375f;
	}
	else
	{
		s_cg.refdef.fov_y = 90.0f;
		s_cg.refdef.fov_x = atan2(w, h) * 114.591552734375f;
	}
}

void Gfx_GetCameraAxis(float (*axis)[3]) // original name unknown
{
	float angles[3];

	angles[0] = AppVars.camAngles[0];
	angles[1] = AppVars.camAngles[1];
	if (AppVars.camAngles[2] >= 0.0f)
		angles[2] = I_fmax(0.0f, AppVars.camAngles[2] - 5.0f);
	else
		angles[2] = I_fmin(0.0f, AppVars.camAngles[2] + 5.0f);
	AnglesToAxis(angles, axis);
}

void Gfx_UpdateCamera() // original name unknown
{
	float origin[3];
	float right;

	Gfx_GetCameraAxis(s_cg.refdef.viewaxis);
	GetEffectPlay()->GetSpawnOrigin(&origin[0], &origin[1], &origin[2]);
	s_cg.refdef.vieworg[0] = origin[0] + AppVars.camOffset[2] * s_cg.refdef.viewaxis[0][0];
	s_cg.refdef.vieworg[1] = origin[1] + AppVars.camOffset[2] * s_cg.refdef.viewaxis[0][1];
	s_cg.refdef.vieworg[2] = origin[2] + AppVars.camOffset[2] * s_cg.refdef.viewaxis[0][2];
	right = -AppVars.camOffset[0];
	s_cg.refdef.vieworg[0] = s_cg.refdef.vieworg[0] + right * s_cg.refdef.viewaxis[1][0];
	s_cg.refdef.vieworg[1] = s_cg.refdef.vieworg[1] + right * s_cg.refdef.viewaxis[1][1];
	s_cg.refdef.vieworg[2] = s_cg.refdef.vieworg[2] + right * s_cg.refdef.viewaxis[1][2];
	s_cg.refdef.vieworg[0] = s_cg.refdef.vieworg[0] + AppVars.camOffset[1] * s_cg.refdef.viewaxis[2][0];
	s_cg.refdef.vieworg[1] = s_cg.refdef.vieworg[1] + AppVars.camOffset[1] * s_cg.refdef.viewaxis[2][1];
	s_cg.refdef.vieworg[2] = s_cg.refdef.vieworg[2] + AppVars.camOffset[1] * s_cg.refdef.viewaxis[2][2];
}

void Gfx_UpdateView() // original name unknown
{
	if (s_viewChanged)
	{
		s_viewChanged = false;
		Gfx_UpdateCamera();
		Gfx_UpdateFov();
	}
}
