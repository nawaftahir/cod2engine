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

extern "C" void Renderer_Printf(int, const char *fmt, ...) // original name unknown
{
    char text[4096];
    va_list args;
    va_start(args, fmt);
    vsprintf(text, fmt, args);
    va_end(args);
    Sys_Printf("%s", text);
}

extern "C" int Renderer_Milliseconds() { return timeGetTime(); } // original name unknown









extern "C" int SEH_ReadCharFromString(char **text)
{
#line 37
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
void Cmd_AddCommand(const char *cmdName, xcommand_t function) {}
extern "C" void Cmd_RemoveCommand() {}
extern "C" int Cmd_Argc() { return 0; }
extern "C" const char *Cmd_Argv() { return ""; }
extern "C" void Cbuf_ExecuteText() {}
extern "C" void Renderer_Stub() {} // original name unknown
extern "C" void Sys_DirectXFatalError() { Com_Error(ERR_FATAL, "DirectX error during startup"); }
extern "C" void Sys_ShowSplashWindow() {}
extern "C" void Sys_HideSplashWindow() {}
extern "C" void Sys_LoadingKeepAlive() {}

extern "C" void CM_SaveLump()
{
#line 121
	assertFailMsg(0, "not handled");
}

extern "C" int CM_GetPlaneNum()
{
#line 127
	assertFailMsg(0, "not handled");
	return 0;
}

extern "C" void CM_BoxTrace(float *out)
{
#line 134
	assertFailMsg(0, "not handled");
	*out = 1.0f;
}

extern "C" int CM_BoxSightTrace()
{
#line 141
	assertFailMsg(0, "not handled");
	return 0;
}

extern "C" int Renderer_StubZero() { return 0; } // original name unknown

extern "C" void CIN_UploadCinematic()
{
#line 154
	assertFailMsg(0, "not handled");
}

extern "C" int CIN_PlayCinematic()
{
#line 160
	assertFailMsg(0, "not handled");
	return 0;
}

extern "C" int CIN_RunCinematic()
{
#line 167
	assertFailMsg(0, "not handled");
	return 2;
}

extern "C" void CG_DObjCalcPose()
{
#line 174
	assertFailMsg(0, "not handled");
}

#include "../src/renderer/refimport.h"


HMODULE gfxDll;
refexport_t re;




void BrushList_InvalidateVis(brush_t *b, brush_t *end) // original name unknown
{
	for (; b != end; b = b->next)
		Brush_InvalidateVis(b);
}


void EntityList_InvalidateVis(entityInst_t *e, entityInst_t *end) // original name unknown
{
	for (; e != end; e = e->next)
		Entity_InvalidateVis(e);
}



void Editor_LostVisuals() // original name unknown
{
	BrushList_InvalidateVis(active_brushes.next, &active_brushes);
	BrushList_InvalidateVis(selected_brushes.next, &selected_brushes);
	EntityList_InvalidateVis(entityInsts.next, &entityInsts);
	Map_InvalidateVisuals();
}

extern "C" void Renderer_Load() // original name unknown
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
	ri.LostVisuals = (void *)Editor_LostVisuals;
	ri.AssertHandler = (void *)MyAssertHandler;
	ri.slot139 = 0;
	ri.slot140 = 0;
	ri.GetVirtualWidthFromRealWidth = 0;
	ri.slot142 = 0;
	ret = GetRefAPI(60, &ri);
	if (!ret)
	{
		FreeLibrary(gfxDll);
		QE_Error("couldn't init renderer");
	}
	re = *ret;
}





extern "C" void R_BeginRegistrationInternal()
{
	int config[11];

	Renderer_Load();
	Com_InitHunkMemory();
	re.BeginRegistration(config);
#line 439
	assert(g_qeglobals.d_hwndCamera);
	re.InitRendererForWindow(g_qeglobals.d_hwndCamera);

	assert(g_qeglobals.d_hwndXY);
	re.InitRendererForWindow(g_qeglobals.d_hwndXY);

	assert(g_qeglobals.d_hwndZ);
	re.InitRendererForWindow(g_qeglobals.d_hwndZ);

	assert(g_qeglobals.d_hwndTexture);
	re.InitRendererForWindow(g_qeglobals.d_hwndTexture);
	g_qeglobals.d_font_list = re.RegisterFont("fonts/qerfont", 7);
	g_qeglobals.d_white = re.RegisterMaterial("white", 3, 0);
	g_qeglobals.d_opaque = re.RegisterMaterial("$opaque", 3, 0);
	g_qeglobals.d_additive = re.RegisterMaterial("$additive", 3, 0);
}


extern "C" void Renderer_Unload() // original name unknown
{
	if (re.Shutdown)
	{
		re.Shutdown(1);
		FreeLibrary(gfxDll);
		memset(&re, 0, sizeof(re));
		Hunk_Shutdown();
	}
}
