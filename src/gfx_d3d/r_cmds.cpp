#include "r_local.h"

void R_ScreenshotCommand(int type);
void R_ImageList_f();
void Material_UpdatePicmipAll();
void R_Cmd_ReloadMaterialTextures();
void R_Cmd_LoadSun();
void R_Cmd_SaveSun();
void R_StaticModelCacheStats_f();
void R_StaticModelCacheFlush_f();

void R_Cmd_ApplyPicmip()
{
    Material_UpdatePicmipAll();
}

void R_Cmd_Screenshot()
{
    R_ScreenshotCommand(1);
}

void R_Cmd_ScreenshotJpeg()
{
    R_ScreenshotCommand(0);
}

void R_RegisterCmds()
{
    ri.Cmd_AddCommand("screenshot", R_Cmd_Screenshot);
    ri.Cmd_AddCommand("screenshotJpeg", R_Cmd_ScreenshotJpeg);
    ri.Cmd_AddCommand("imagelist", R_ImageList_f);
    ri.Cmd_AddCommand("r_applyPicmip", R_Cmd_ApplyPicmip);
    ri.Cmd_AddCommand("reloadmaterialtextures", R_Cmd_ReloadMaterialTextures);
    ri.Cmd_AddCommand("r_loadsun", R_Cmd_LoadSun);
    ri.Cmd_AddCommand("r_savesun", R_Cmd_SaveSun);
#ifndef GFX_TOOLS
    ri.Cmd_AddCommand("r_smc_stats", R_StaticModelCacheStats_f);
    ri.Cmd_AddCommand("r_smc_flush", R_StaticModelCacheFlush_f);
#endif
}

void R_UnregisterCmds()
{
    ri.Cmd_RemoveCommand("r_applyPicmip");
    ri.Cmd_RemoveCommand("r_vc_stats");
    ri.Cmd_RemoveCommand("screenshot");
    ri.Cmd_RemoveCommand("screenshotJpeg");
    ri.Cmd_RemoveCommand("imagelist");
    ri.Cmd_RemoveCommand("reloadmaterialtextures");
    ri.Cmd_RemoveCommand("r_loadsun");
    ri.Cmd_RemoveCommand("r_savesun");
#ifndef GFX_TOOLS
    ri.Cmd_RemoveCommand("r_smc_stats");
    ri.Cmd_RemoveCommand("r_smc_flush");
#endif
}

int marker_r_cmds;
