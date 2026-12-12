/* Renderer glue: loads gfx_d3d_tools.dll and hands it the engine functions.
 * The editor has no console, debug draw or cinematics, so many of those are empty.
 *
 *
 */
#include "stdafx.h"
#include "../src/universal/assertive.h"
#include <mmsystem.h>
#include <stdarg.h>
#include <stdio.h>
#include "refexport.h"
#include "../src/universal/com_files.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"

#include "../src/qcommon/qcommon.h"

extern "C" void Renderer_Printf(int, const char *fmt, ...)
{
    char text[4096];
    va_list args;
    va_start(args, fmt);
    vsprintf(text, fmt, args);
    va_end(args);
    Sys_Printf("%s", text);
}

extern "C" int Renderer_Milliseconds() { return timeGetTime(); }









extern "C" int SEH_ReadCharFromString(char **text)
#line 36
{
    assert(text);
    assert(*text);
    int letter = **text;
    if (letter)
        ++*text;
    return letter;
}

extern "C" void CL_UpdateDebugData() {}
extern "C" void CL_FlushDebugData() {}
extern "C" void StatMon_Warning() {}
void Cmd_AddCommand(const char *cmd_name, xcommand_t function) {}
extern "C" void Cmd_RemoveCommand() {}
extern "C" int Cmd_Argc() { return 0; }
extern "C" const char *Cmd_Argv() { return ""; }
extern "C" void Cbuf_ExecuteText() {}
extern "C" void Renderer_Stub() {}
extern "C" void Sys_DirectXFatalError() { Com_Error(ERR_FATAL, "DirectX error during startup"); }
extern "C" void Sys_ShowSplashWindow() {}
extern "C" void Sys_HideSplashWindow() {}
extern "C" void Sys_LoadingKeepAlive() {}

#line 119
extern "C" void CM_SaveLump()
{
	assertFailMsg(0, "not handled");
}

#line 125
extern "C" int CM_GetPlaneNum()
{
	assertFailMsg(0, "not handled");
	return 0;
}

#line 132
extern "C" void CM_BoxTrace(float *out)
{
	assertFailMsg(0, "not handled");
	*out = 1.0f;
}

#line 139
extern "C" int CM_BoxSightTrace()
{
	assertFailMsg(0, "not handled");
	return 0;
}

extern "C" int Renderer_StubZero() { return 0; }

#line 152
extern "C" void CIN_UploadCinematic()
{
	assertFailMsg(0, "not handled");
}

#line 158
extern "C" int CIN_PlayCinematic()
{
	assertFailMsg(0, "not handled");
	return 0;
}

#line 165
extern "C" int CIN_RunCinematic()
{
	assertFailMsg(0, "not handled");
	return 2;
}

#line 172
extern "C" void CG_DObjCalcPose()
{
	assertFailMsg(0, "not handled");
}

#include "refimport.h"


HMODULE gfxDll;
refexport_t re;



// 0x00410540 (21 B)
void BrushList_InvalidateVis(brush_t *b, brush_t *end)
{
	for (; b != end; b = b->next)
		Brush_InvalidateVis(b);
}

// 0x00410560 (25 B)
void EntityList_InvalidateVis(entityInst_t *e, entityInst_t *end)
{
	for (; e != end; e = e->next)
		Entity_InvalidateVis(e);
}


// 0x00410580 (107 B)
void Editor_LostVisuals()
{
	BrushList_InvalidateVis(active_brushes.next, &active_brushes);
	BrushList_InvalidateVis(selected_brushes.next, &selected_brushes);
	EntityList_InvalidateVis(entityInsts.next, &entityInsts);
	Map_InvalidateVisuals();
}

extern "C" void Renderer_Load()
{
	char cwd[1024];
	refimport_t ri;
	refexport_t *(*GetRefAPI)(int, refimport_t *);
	refexport_t *ret;

	GetCurrentDirectoryA(sizeof(cwd), cwd);
	gfxDll = LoadLibraryA("gfx_d3d_tools.dll");
	if (!gfxDll)
		QE_Error("couldn't load gfx_d3d_tools.dll in [%s]", cwd);
	GetRefAPI = (refexport_t *(*)(int, refimport_t *))GetProcAddress(gfxDll, "GetRefAPI");
	if (!GetRefAPI)
	{
		FreeLibrary(gfxDll);
		QE_Error("couldn't get renderer API");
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
	ri.Z_VirtualReserve = (void *)Z_VirtualReserve;
	ri.Z_VirtualCommitInternal = (void *)Z_VirtualCommitInternal;
	ri.Z_VirtualDecommit = (void *)Z_VirtualDecommit;
	ri.Z_VirtualFreeInternal = (void *)Z_VirtualFreeInternal;
	ri.Hunk_FreeTempMemory = (void *)Hunk_FreeTempMemory;
	ri.Hunk_ClearTempMemoryInternal = (void *)Hunk_ClearTempMemoryInternal;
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
	ri.Dvar_ClearFlagsFromAll = (void *)Dvar_ClearFlagsFromAll;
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
	ri.Com_GetBsp = 0;
	ri.SEH_ReadCharFromString = (void *)SEH_ReadCharFromString;
	ri.CL_UpdateDebugData = (void *)CL_UpdateDebugData;
	ri.CL_FlushDebugData = (void *)CL_FlushDebugData;
	ri.StatMon_Warning = (void *)StatMon_Warning;
	ri.XModelPrecache = (void *)XModelPrecache;
	ri.XModelGetSurfaces = (void *)XModelGetSurfaces;
	ri.XModelBad = (void *)XModelBad;
	ri.Hunk_OverrideDataForFile = (void *)Hunk_OverrideDataForFile;
	ri.XModelGetNumLods = (void *)XModelGetNumLods;
	ri.XModelSetLodOverride = (void *)XModelSetLodOverride;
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
	ri.XModelGetBasePoseOffset = (void *)XModelGetBasePoseOffset;
	ri.DObjBad = (void *)DObjBad;
	ri.DB_EnumXAssets = (void *)DB_EnumXAssets;
	ri.Sys_GetValue = (void *)Sys_GetValue;
	ri.Sys_IsMainThread = (void *)Sys_IsMainThread;
	ri.Sys_IsRenderThread = (void *)Sys_IsRenderThread;
	ri.DObjGetBounds = (void *)DObjGetBounds;
	ri.DObjGetModelSurface = (void *)DObjGetModelSurface;
	ri.DObjGetNumModels = (void *)DObjGetNumModels;
	ri.DObjGetSurfaceCount = (void *)DObjGetSurfaceCount;
	ri.DObjGetSurfaceList = (void *)DObjGetSurfaceList;
	ri.DObjGetModel = (void *)DObjGetModel;
	ri.DObjGetModelSurfaceName = (void *)DObjGetModelSurfaceName;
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
	ri.DObjGetModelLodForDist = (void *)DObjGetModelLodForDist;
	ri.DObjGetMaxLodOutDist = (void *)DObjGetMaxLodOutDist;
	ri.DObjCompleteHierarchyBits = (void *)DObjCompleteHierarchyBits;
	ri.DObjSetModel = (void *)DObjSetModel;
	ri.CIN_UploadCinematic = (void *)CIN_UploadCinematic;
	ri.CIN_PlayCinematic = (void *)CIN_PlayCinematic;
	ri.CIN_RunCinematic = (void *)CIN_RunCinematic;
	ri.CG_DObjCalcPose = (void *)CG_DObjCalcPose;
	ri.Editor_LostVisuals = (void *)Editor_LostVisuals;
	ri.AssertHandler = (void *)MyAssertHandler;
	ri.unused139 = 0;
	ri.unused140 = 0;
	ri.unused141 = 0;
	ri.unused142 = 0;
	ret = GetRefAPI(60, &ri);
	if (!ret)
	{
		FreeLibrary(gfxDll);
		QE_Error("couldn't init renderer");
	}
	re = *ret;
}






// 0x00410c40 (445 B): load the renderer DLL and hand it the editor windows
extern "C" void R_BeginRegistrationInternal()
{
	int config[11];

	Renderer_Load();
	Com_InitHunkMemory();
	re.R_BeginRegistration(config);
#line 439
	assert(g_qeglobals.d_hwndCamera);
	re.R_InitRendererForWindow(g_qeglobals.d_hwndCamera);
#line 442
	assert(g_qeglobals.d_hwndXY);
	re.R_InitRendererForWindow(g_qeglobals.d_hwndXY);
#line 445
	assert(g_qeglobals.d_hwndZ);
	re.R_InitRendererForWindow(g_qeglobals.d_hwndZ);
#line 448
	assert(g_qeglobals.d_hwndTexture);
	re.R_InitRendererForWindow(g_qeglobals.d_hwndTexture);
	g_qeglobals.d_font_list = re.R_RegisterFont("fonts/qerfont", 7);
	g_qeglobals.d_white = re.Material_RegisterHandle("white", 3, 0);
	g_qeglobals.d_opaque = re.Material_RegisterHandle("$opaque", 3, 0);
	g_qeglobals.d_additive = re.Material_RegisterHandle("$additive", 3, 0);
}


extern "C" void Renderer_Unload()
{
	if (re.shutdown)
	{
		re.shutdown(1);
		FreeLibrary(gfxDll);
		memset(&re, 0, sizeof(re));
		Hunk_Shutdown();
	}
}
