#include "client.h"
#include "../universal/memfile.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct SaveGame;

extern dvar_t *cl_paused;
extern dvar_t *loc_warnings;
extern dvar_t *loc_warningsAsErrors;
extern const dvar_t *com_statmon;
extern int com_time;
extern clientConnection_t * const clc;
extern clientStatic_t cls;
extern clientActive_t * const cl;
extern refexport_t re;
extern const vec4_t g_color_table[];

extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern void Com_Printf(const char *fmt, ...);
extern void Com_DPrintf(const char *fmt, ...);
extern "C" int Com_sprintf(char *dest, size_t size, const char *fmt, ...);
extern "C" char *va(const char *format, ...);
extern "C" char *Com_Parse(const char *(*data_p));
extern "C" void Com_TouchMemory(void);
extern void Com_SetWeaponInfoMemory(int iSource);
extern void Com_FreeWeaponInfoMemory(int iSource);
extern void Com_UnloadSoundAliases(snd_alias_system_t system);
extern void Com_LoadSoundAliases(const char *loadspec, const char *zone, snd_alias_system_t flag);
extern snd_alias_t *Com_PickSoundAlias(const char *aliasname);
extern const char *Cmd_Argv(int arg);
extern void Cmd_TokenizeString(const char *text);
extern void Cmd_TokenizeString2(const char *text_in, int max_tokens);
extern void Cmd_AddCommand(const char *cmd, void (*func)(void));
extern "C" int I_stricmp(const char *s1, const char *s2);
extern "C" int I_strnicmp(const char *s1, const char *s2, int n);
extern "C" void I_strncat(char *dest, int size, const char *src);
extern const char *Info_ValueForKey(const char *s, const char *key);
extern const char *GetBspExtension(void);
extern unsigned char ColorIndex(unsigned char c);
extern const char *SL_ConvertToString(unsigned int stringValue);
extern "C" unsigned int SL_GetString_(const char *str, unsigned int user, int type);
extern void SL_RemoveRefToString(unsigned int stringValue);
extern const char *SEH_StringEd_GetString(const char *pszReference);
extern const char *Dvar_GetString(const char *dvarName);
extern void Dvar_SetInt(dvar_t *dvar, int value);
extern int FS_FOpenFileByMode(const char *qpath, fileHandle_t *f, fsMode_t mode);
extern fileHandle_t FS_FOpenFileWrite(const char *filename);
extern int FS_Read(void *buffer, int len, int handle);
extern int FS_Write(const void *buffer, int len, int handle);
extern void FS_FCloseFile(fileHandle_t handle);
extern void FS_Printf(int handle, const char *fmt, ...);
extern "C" int Hunk_Used(void);
extern "C" void *Z_MallocInternal(int size);
extern "C" void Z_FreeInternal(void *ptr);
extern int Sys_Milliseconds(void);
extern void StatMon_Warning(int type, int threshold, const char *msg);
extern void SaveMemory_LoadRead(void *buffer, int len, SaveGame *handle);
extern int SV_GetPartialFrametime(void);
extern void SV_SetCheckSum(int checksum);
extern void SND_ResetPauseSettingsToDefaults(void);
extern void SND_Save(MemoryFile *memFile);
extern void SND_RestoreEventually(int size, const void *data);
extern int FX_Save(MemoryFile *memFile);
extern int FX_Restore(MemoryFile *memFile);
extern void FX_AdjustCamera(const refdef_t *refdef, float zfar);
extern void DObjCreate(struct DObjModel_s *dobjModels, unsigned int numModels, struct XAnimTree_s *tree, struct DObj_s *buf, unsigned int entnum);
extern int DObjSkelExists(struct DObj_s *obj, int timeStamp);
extern int DObjSkelIsBoneUpToDate(DObj_s *obj, int boneIndex);
extern int DObjSkelAreBonesUpToDate(const struct DObj_s *obj, int *partBits);
extern int DObjGetAllocSkelSize(const struct DObj_s *obj);
extern void DObjCreateSkel(struct DObj_s *obj, struct DSkel_t *buf, int timeStamp);
extern XModel *DObjGetModel(const DObj_s *obj, int modelIndex);
extern DObjAnimMat *XModelGetBasePose(const XModel *model);
extern void CG_Init(void);
extern void CG_Shutdown(void);
extern qboolean CG_ConsoleCommand(void);
extern void CG_ArchiveState(MemoryFile *memFile);
extern void CG_MapInit(qboolean restart);
extern void CG_ParseSunLight(void);
extern void CG_FirstSnapshot(void);
extern void CG_CreateNextSnap(float dtime, qboolean readNext);
extern void CL_SystemInfoChanged(void);
extern void CL_StartHunkUsers(void);
extern void CL_StartPlayingDemo(void);
extern void CL_ReadDemoMessage(void);
extern int CL_GetSkelTimeStamp(void);
extern char *CL_AllocSkelMemory(unsigned int size);
extern void CL_ResetSkeletonCache(void);
extern void CL_SaveSettings(MemoryFile *memFile);
extern void CL_RestoreSettings(MemoryFile *memFile);
extern void CL_SaveMessages(MemoryFile *memFile);
extern void CL_RestoreMessages(MemoryFile *memFile);
extern void CL_ConsolePrint(print_msg_type_t type, const char *txt, int duration, int linewidth, int flags);
extern void Con_ClearNotify(void);
extern void Con_ClearSubtitles(void);
extern void UI_DrawConnectScreen(void);
extern qboolean UI_SetActiveMenu(int menu);
extern uiMenuCommand_t UI_GetActiveMenu(void);
extern void UI_CloseFocusedMenu(void);
extern void CalcScreenPlacement(float *x, float *y, float *w, float *h, int horzAlign, int vertAlign);
extern void SetScreenScaling(float scaleX, float scaleY, float x, float y, float w, float h);

static ALIGNED(128) char bigConfigString[8192];

#define RE (&re)
#define CLS ((&::cls))

void CL_GetScreenDimensions(int *width, int *height, float *aspect)
{
    clientStatic_t *cls = CLS;
    *width = cls->vidConfig.width;
    *height = cls->vidConfig.height;
    *aspect = cls->vidConfig.aspectRatioWindow;
}

qboolean CL_GetUserCmd(int cmdNumber, usercmd_t *ucmd)
{
    int currentCmd = cl->cmdNumber;

    if (cmdNumber > currentCmd) {
        Com_Error(ERR_DROP, "\025CL_GetUserCmd: %i >= %i", cmdNumber, currentCmd);
        currentCmd = cl->cmdNumber;
    }

    if (cmdNumber <= currentCmd - 64) {
        return 0;
    }

    if (cmdNumber <= 0) {
        return 0;
    }

    *ucmd = cl->cmds[cmdNumber & 0x3f];
    return 1;
}

int CL_GetCurrentCmdNumber(void)
{
    return cl->cmdNumber;
}

void CL_GetCurrentSnapshotNumber(int *snapshotNumber, int *serverTime)
{
    *snapshotNumber = cl->snap.messageNum;
    *serverTime = cl->snap.serverTime;
}

void CL_GetSnapshot(snapshot_t *snapshot)
{
    clSnapshot_t *clSnap = &cl->snapshots[0];
    int count;
    int i;

    snapshot->snapFlags = clSnap->snapFlags;
    snapshot->serverCommandSequence = clSnap->serverCommandNum;
    snapshot->serverTime = clSnap->serverTime;

    memcpy(&snapshot->ps, &clSnap->ps, sizeof(playerState_t));

    count = clSnap->numEntities;
    if (count > 2048) {
        if ((com_statmon)->current.boolean) {
            StatMon_Warning(4, 3000, "gfx/2d/warning@snapshotents.jpg");
        } else {
            Com_DPrintf("CL_GetSnapshot: truncated %i entities to %i\n", count, 2048);
        }
        count = 2048;
    }

    snapshot->numEntities = count;

    for (i = 0; i < count; i++)
        snapshot->entityNums[i] = cl->parseEntityNums[(i + clSnap->parseEntitiesNum) & 0x7ff];
}

void CL_SetUserCmdValue(int userCmdValue, int holdableValue, float sensitivityScale)
{
    cl->cgameUserCmdValue = userCmdValue;
    cl->cgameUserHoldableValue = holdableValue;
    cl->cgameSensitivity = sensitivityScale;
}

void CL_SetUserCmdAimValues(float gunPitch, float gunYaw, float gunXOfs, float gunYOfs, float gunZOfs)
{
    cl->cgameGunPitch = gunPitch;
    cl->cgameGunYaw = gunYaw;
    cl->cgameGunXOfs = gunXOfs;
    cl->cgameGunYOfs = gunYOfs;
    cl->cgameGunZOfs = gunZOfs;
}

void CL_SetUserCmdInShellshock(qboolean shocked)
{
    cl->cgameInShellshock = shocked;
}

// unreferenced; name unknown
qboolean CL_GetUserCmdInShellshock(void)
{
    return cl->cgameInShellshock;
}

void CL_AddCgameCommand(const char *cmdName)
{
    Cmd_AddCommand(cmdName, 0);
}

void CL_ConfigstringModified(void)
{
    const char *old, *s;
    int index;

    index = atoi(Cmd_Argv(1));
    if (index < 0 || index >= 0x800)
        Com_Error(ERR_DROP, "\x15" "configstring > MAX_CONFIGSTRINGS");
    s = Cmd_Argv(2);

    old = SL_ConvertToString(cl->configstrings[index]);
    if (!strcmp(old, s))
        return;

    SL_RemoveRefToString(cl->configstrings[index]);
    cl->configstrings[index] = SL_GetString_(s, 0, 0x12);

    if (index == 1)
        CL_SystemInfoChanged();
}

void CL_Restart(void)
{
    int i;

    SND_ResetPauseSettingsToDefaults();
    for (i = 0; i < 0x800; i++)
        cl->configstrings[i] = SL_GetString_("", 0, 0x12);

    Con_ClearNotify();
    Con_ClearSubtitles();
    RE->ClearFogs();
    CG_MapInit(1);
    CG_ParseSunLight();
}

// "bcs0" to "bcs2" carry a configstring that is too long for one command
qboolean CL_PreprocessServerCommand(const char *s)
{
    const char *cmd;

restart:
    Cmd_TokenizeString(s);
    cmd = Cmd_Argv(0);

    if (!strcmp(cmd, "disconnect"))
        Com_Error(ERR_SERVERDISCONNECT, "EXE_SERVER_DISCONNECTED");

    if (!strcmp(cmd, "bcs0")) {
        Cmd_TokenizeString2(s, 3);
        {
            const char *arg2 = Cmd_Argv(2);
            const char *arg1 = Cmd_Argv(1);
            Com_sprintf(bigConfigString, 0x2000, "cs %s %s", arg1, arg2);
        }
        return 0;
    }

    if (!strcmp(cmd, "bcs1")) {
        Cmd_TokenizeString2(s, 3);
        {
            const char *arg2 = Cmd_Argv(2);
            if (strlen(bigConfigString) + strlen(arg2) >= 0x2000)
                Com_Error(ERR_DROP, "\025bcs exceeded BIG_INFO_STRING");
            strcat(bigConfigString, arg2);
        }
        return 0;
    }

    if (!strcmp(cmd, "bcs2")) {
        Cmd_TokenizeString2(s, 3);
        {
            const char *arg2 = Cmd_Argv(2);
            if (strlen(bigConfigString) + strlen(arg2) + 1 >= 0x2000)
                Com_Error(ERR_DROP, "\025bcs exceeded BIG_INFO_STRING");
            strcat(bigConfigString, arg2);
        }
        s = bigConfigString;
        goto restart;
    }

    if (!strcmp(cmd, "cs")) {
        Cmd_TokenizeString2(s, 3);
        CL_ConfigstringModified();
        Cmd_TokenizeString2(s, 3);
    }
    return 1;
}

qboolean CL_GetServerCommand(int serverCommandNumber)
{
    const char *s;

    if (serverCommandNumber <= clc->serverCommands.header.sequence - 256)
        Com_Error(ERR_DROP, "\025CL_GetServerCommand: a reliable command was cycled out");

    if (serverCommandNumber > clc->serverCommands.header.sequence)
        Com_Error(ERR_DROP, "\025CL_GetServerCommand: requested a command not received");

    s = &clc->serverCommands.buf[clc->serverCommands.commands[serverCommandNumber & 0xff]];
    clc->serverCommands.header.sent = serverCommandNumber;
    return CL_PreprocessServerCommand(s);
}

void CL_ArchiveServerCommands(MemoryFile *memFile)
{
    int i;

    MemFile_ArchiveData(memFile, sizeof(clc->serverCommands.header), &clc->serverCommands.header);
    for (i = clc->serverCommands.header.sent + 1; i <= clc->serverCommands.header.sequence; i++)
        MemFile_ArchiveInt(memFile, &clc->serverCommands.commands[i & 0xff]);
    MemFile_ArchiveData(memFile, clc->serverCommands.header.rover, clc->serverCommands.buf);
}

void CL_LoadServerCommands(SaveGame *save)
{
    int i;

    SaveMemory_LoadRead(&clc->serverCommands.header, sizeof(clc->serverCommands.header), save);
    for (i = clc->serverCommands.header.sent + 1; i <= clc->serverCommands.header.sequence; i++)
        SaveMemory_LoadRead(&clc->serverCommands.commands[i & 0xff], 4, save);
    SaveMemory_LoadRead(clc->serverCommands.buf, clc->serverCommands.header.rover, save);
}

void CL_ShutdownCGame(void)
{

    Com_UnloadSoundAliases(SASYS_CGAME);
    if (cl->cgameInitCalled) {
        CG_Shutdown();
        cl->cgameInitCalled = 0;
        cl->cgameInitialized = 0;
        cl->isLoadComplete = 0;
    }
}

qboolean CL_DObjCreateSkelForBone(struct DObj_s *obj, int boneIndex)
{
    static int warnCount;
    int timeStamp;
    void *mem;

    timeStamp = CL_GetSkelTimeStamp();

    if (DObjSkelExists((DObj_s *)obj, timeStamp)) {
        return DObjSkelIsBoneUpToDate(obj, boneIndex);
    }

    mem = CL_AllocSkelMemory(DObjGetAllocSkelSize(obj));
    if (mem) {
        DObjCreateSkel((DObj_s *)obj, (DSkel_t *)mem, timeStamp);
        return 0;
    }

    if (warnCount != timeStamp) {
        warnCount = timeStamp;
        Com_Printf("^3WARNING: CL_SKEL_MEMORY_SIZE exceeded - not calculating skeleton\n");
    }
    return 1;
}

qboolean CL_DObjCreateSkelForBones(const struct DObj_s *obj, int *partBits)
{
    static int warnCount;
    int timeStamp;
    void *mem;

    timeStamp = CL_GetSkelTimeStamp();

    if (DObjSkelExists((DObj_s *)obj, timeStamp)) {
        return DObjSkelAreBonesUpToDate(obj, partBits);
    }

    mem = CL_AllocSkelMemory(DObjGetAllocSkelSize(obj));
    if (mem) {
        DObjCreateSkel((DObj_s *)obj, (DSkel_t *)mem, timeStamp);
        return 0;
    }

    if (warnCount != timeStamp) {
        warnCount = timeStamp;
        Com_Printf("^3WARNING: CL_SKEL_MEMORY_SIZE exceeded - not calculating skeleton\n");
    }
    return 1;
}

void LoadWorld(const char *name)
{
    int checksum;

    RE->LoadWorld(name, &checksum);
    SV_SetCheckSum(checksum);
}

void CL_SubtitlePrint(const char *pszText, int duration, int lineWidth)
{
    const char *translated = SEH_StringEd_GetString(pszText);

    if (!translated) {
        if (loc_warnings->current.boolean) {
            if (loc_warningsAsErrors->current.boolean)
                Com_Error(ERR_LOCALIZATION, "Could not translate subtitle text: \"%s\"", pszText);
            else
                Com_Printf("^3WARNING: Could not translate subtitle text: \"%s\"\n", pszText);
            translated = va("^1UNLOCALIZED(^7%s^1)^7", pszText);
        } else {
            translated = pszText;
        }
    }

    CL_ConsolePrint(PMSG_SUBTITLE, translated, duration, lineWidth, 0);
}

const char *CL_GetConfigString(int index)
{
    return SL_ConvertToString(cl->configstrings[index]);
}

snd_alias_t *CL_PickSoundAlias(const char *aliasname)
{
    return Com_PickSoundAlias(aliasname);
}

// unreferenced
void CL_DObjCreate(struct DObjModel_s *dobjModels, unsigned short numModels, struct XAnimTree_s *tree, struct DObj_s *buf)
{
    DObjCreate(dobjModels, numModels, tree, buf, 0);
}

struct XModel *CL_RegisterModel(const char *name)
{
    return RE->RegisterModel(name);
}

struct GfxBrushModel *CL_RegisterInlineModel(int modelIndex)
{
    return RE->RegisterInlineModel(modelIndex);
}

void CL_FinishLoadingModels(void)
{
    RE->FinishLoadingModels();
}

// unreferenced
void CL_SetIgnorePrecacheErrors(qboolean ignore)
{
    RE->SetIgnorePrecacheErrors(ignore);
}

Material *CL_RegisterMaterial(const char *name, int imageTrack)
{
    return RE->RegisterMaterial(name, 3, imageTrack);
}

Material *CL_RegisterMaterialNoMip(const char *name, int imageTrack)
{
    return RE->RegisterMaterial(name, 0x30, imageTrack);
}

Material *CL_RegisterRawImageNoMip(const char *name, int imageTrack)
{
    return RE->RegisterRawImage(name, 0x30, imageTrack);
}

Material *CL_Material_Duplicate(Material *mtlCopy, const char *name)
{
    return RE->Material_Duplicate(mtlCopy, name);
}

void CL_DuplicateFont(Font_s *fontCopy, const char *name)
{
    RE->DuplicateFont(fontCopy, name);
}

const char *R_GetMaterialName(Material *handle)
{
    return RE->GetMaterialName(handle);
}

void CL_ClearScene(void)
{
    RE->ClearScene();
}

void R_SkinGfxEntityDelayed(GfxEntity *ent)
{
    RE->SkinGfxEntityDelayed(ent);
}

GfxEntity *R_AddRefEntityToScene(const GfxEntity *refEnt, GfxModel sceneModel, const centity_t *cent)
{
    return RE->AddRefEntityToScene(refEnt, sceneModel, cent);
}

void CL_DefaultVertexFrames(int vertCount, GfxWorldVertex *verts)
{
    RE->DefaultVertexFrames(vertCount, verts);
}

void CL_AddPolyToScene(Material *mtlHandle, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts)
{
    RE->AddPolyToScene(mtlHandle, lmapIndex, vertCount, verts);
}

void CL_AddLightToScene(const vec_t *org, float radius, float r, float g, float b)
{
    RE->AddLightToScene(org, radius, r, g, b);
}

void R_InterpretSunLightParseParams(struct SunLightParseParams *sunParse)
{
    // the slot is declared without parameters
    ((void (*)(struct SunLightParseParams *))RE->InterpretSunLightParseParams)(sunParse);
}

void R_ResetSunLightParseParams(void)
{
    RE->ResetSunLightParseParams();
}

void CL_SetCullDist(float dist)
{
    RE->SetCullDist(dist);
}

void CL_SetFog(int fogvar, float start, float end, int r, int g, int b, float density)
{
    RE->SetFog(fogvar, start, end, r, g, b, density);
}

void CL_SwitchFog(int fogvar, int startTime, int transitionTime)
{
    RE->SwitchFog(fogvar, startTime, transitionTime);
}

void CL_SetSunLightOverride(const vec_t *sunColor)
{
    RE->SetSunLightOverride(sunColor);
}

void CL_ResetSunLightOverride(void)
{
    RE->ResetSunLightOverride();
}

void CL_GetViewForward(float *forward)
{
    VectorCopy(CLS->renderForward, forward);
}

void CL_GetViewPos(float *pos)
{
    VectorCopy(CLS->renderPos, pos);
}

void CL_RenderScene(const refdef_t *fd)
{
    VectorCopy(fd->vieworg, CLS->renderPos);
    VectorCopy(fd->viewaxis[0], CLS->renderForward);
    RE->RenderScene(fd);
}

int CL_BeginDelayedDrawing(void)
{
    return RE->BeginDelayedDrawing();
}

void CL_EndDelayedDrawing(int marker)
{
    RE->EndDelayedDrawing(marker);
}

void CL_IssueDelayedDrawing(int marker)
{
    RE->IssueDelayedDrawing(marker);
}

void CL_SetFullScreenViewport(void)
{
    clientStatic_t *cls = CLS;

    RE->SetViewport(0, 0, cls->vidConfig.width, cls->vidConfig.height);
    SetScreenScaling(1.0f, 1.0f, 0, 0, cls->vidConfig.width, cls->vidConfig.height);
}

void CL_SetViewport(int x, int y, int width, int height)
{
    RE->SetViewport(x, y, width, height);
}

void CL_SaveScreen(void)
{
    RE->SaveScreen();
}

void CL_BlendSavedScreen(int fadeMsec)
{
    RE->BlendSavedScreen(fadeMsec);
}

void CL_DrawStretchPicPhysical(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const vec_t *color, Material *material)
{
    RE->DrawStretchPic(x, y, w, h, s1, t1, s2, t2, color, material);
}

void CL_DrawStretchPic(float x, float y, float w, float h, int horzAlign, int vertAlign, float s1, float t1, float s2, float t2, const vec_t *color, Material *material)
{
    CalcScreenPlacement(&x, &y, &w, &h, horzAlign, vertAlign);
    CL_DrawStretchPicPhysical(x, y, w, h, s1, t1, s2, t2, color, material);
}

// unreferenced; name unknown
void CL_DrawStretchPicPhysicalRotateXY(float x, float y, float w, float h, float s1, float t1, float s2, float t2, float angle, const vec_t *color, Material *material)
{
    RE->DrawStretchPicRotate(x, y, w, h, s1, t1, s2, t2, angle, color, material);
}

void CL_DrawQuadPic(vec2_t *verts, const vec_t *color, Material *material)
{
    RE->DrawQuadPic(verts, color, material);
}

void CL_DrawSprite(Material *material, const byte *rgbaColor, const vec_t *pos, float radius, float minScreenRadius, int renderFxFlags)
{
    RE->DrawSprite(material, rgbaColor, pos, radius, minScreenRadius, renderFxFlags);
}

void CL_ModelBounds(struct GfxBrushModel *model, vec_t *mins, vec_t *maxs)
{
    RE->ModelBounds(model, mins, maxs);
}

int CL_MarkFragments(const vec3_t *points, const vec_t *origin, const vec3_t *axis, float radius, int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragmentBuffer, Material *markMaterial)
{
    return RE->MarkFragments(points, origin, axis, radius, maxPoints, verts, maxFragments, fragmentBuffer, markMaterial);
}

void CL_TrackStatistics(trStatistics_t *pStats)
{
    RE->TrackStatistics(pStats);
}

qboolean CL_PickMaterial(const vec_t *org, const vec_t *dir, char *pszName, char *pszSurfaceFlags, char *pszContents, int iMaxChars)
{
    return RE->PickMaterial(org, dir, pszName, pszSurfaceFlags, pszContents, iMaxChars);
}

void CL_LoadSoundAliases(const char *loadspec)
{
    Com_LoadSoundAliases(loadspec, "all_sp", SASYS_CGAME);
}

qboolean CL_Popup(const char *menu)
{
    if (!I_stricmp(menu, "briefing"))
        return UI_SetActiveMenu(UIMENU_BRIEFING);

    if (clc->state != CA_ACTIVE || (cls.demoplaying && cls.isTimeDemo))
        return 1;

    if (!I_stricmp(menu, "deadscreen")) {
        UI_SetActiveMenu(UIMENU_DEADSCREEN);
        return 1;
    }
    if (!I_stricmp(menu, "victoryscreen")) {
        UI_SetActiveMenu(UIMENU_VICTORYSCREEN);
        return 1;
    }
    if (!I_strnicmp(menu, "UIMENU_SCRIPT_POPUP", 19)) {
        if (!I_stricmp(menu, "UIMENU_SCRIPT_POPUP_NO_MOUSE"))
            return UI_SetActiveMenu(UIMENU_SCRIPT_POPUP_NO_MOUSE);
        return UI_SetActiveMenu(UIMENU_SCRIPT_POPUP);
    }
    return 1;
}

void CL_ClosePopup(const char *menu)
{
    if (!menu)
        return;

    // SCRIPT_POPUP is tested for both names
    if ((!I_stricmp(menu, "UIMENU_SCRIPT_POPUP_NO_MOUSE") && UI_GetActiveMenu() == UIMENU_SCRIPT_POPUP)
        || (!I_stricmp(menu, "UIMENU_SCRIPT_POPUP") && UI_GetActiveMenu() == UIMENU_SCRIPT_POPUP))
        UI_CloseFocusedMenu();
}

DObjAnimMat *CL_XModelGetBasePose(DObj_s *obj, int model)
{
    return XModelGetBasePose(DObjGetModel(obj, model));
}

void CL_SetWeaponInfoMemory(void)
{
    Com_SetWeaponInfoMemory(2);
}

void CL_FreeWeaponInfoMemory(void)
{
    Com_FreeWeaponInfoMemory(2);
}

void CL_FX_AdjustCamera(refdef_t *refdef)
{
    float zfar = RE->GetFarPlaneDist();
    FX_AdjustCamera(refdef, zfar);
}

void CL_CapTurnRate(float maxPitchSpeed, float maxYawSpeed)
{
    cl->cgameMaxPitchSpeed = maxPitchSpeed;
    cl->cgameMaxYawSpeed = maxYawSpeed;
}

void CL_SetViewAngles(const vec_t *angles)
{
    vec_t *dst = cl->viewangles;
    VectorCopy(angles, dst);
}

void R_DObjGetSurfMaterials(struct DObj_s *obj, int lod, Material **matHandleArray)
{
    RE->DObjGetSurfMaterials(obj, lod, matHandleArray);
}

void R_DObjReplaceMaterial(struct DObj_s *obj, int lod, int surfaceIndex, Material *material)
{
    RE->DObjReplaceMaterial(obj, lod, surfaceIndex, material);
}

void CL_UpdateLevelHunkUsage(void)
{
    int handle;
    int len;
    int memusage;
    char *buf;
    char *outbuf;
    const char *buftrav;
    const char *token;
    char outstr[256];
    int buflen;

    memusage = Hunk_Used();

    len = FS_FOpenFileByMode("hunkusage.dat", &handle, FS_READ);
    if (len < 0)
        goto write_new;

    buflen = len + 1;
    buf = (char *)Z_MallocInternal(buflen);
    memset(buf, 0, buflen);
    outbuf = (char *)Z_MallocInternal(buflen);
    memset(outbuf, 0, buflen);

    FS_Read(buf, len, handle);
    FS_FCloseFile(handle);

    buftrav = buf;
    outbuf[0] = '\0';

    while (1) {
        token = Com_Parse(&buftrav);
        if (!token || *token == '\0')
            break;

        {
            if (I_stricmp(token, cl->mapname) == 0) {
                token = Com_Parse(&buftrav);
                if (!token || *token == '\0')
                    continue;
                if (atoi(token) == memusage) {
                    Z_FreeInternal(buf);
                    Z_FreeInternal(outbuf);
                    return;
                }
                continue;
            }
        }

        I_strncat(outbuf, buflen, token);
        I_strncat(outbuf, buflen, " ");

        token = Com_Parse(&buftrav);
        if (token && *token != '\0') {
            I_strncat(outbuf, buflen, token);
            I_strncat(outbuf, buflen, "\n");
        } else {
            Com_Error(ERR_DROP, "EXE_ERR_HUNGUSAGE_CORRUPT");
            continue;
        }
    }

    handle = FS_FOpenFileWrite("hunkusage.dat");
    if (!handle) {
        Com_Error(ERR_DROP, va("EXE_ERR_CANT_CREATE\x15%s", "hunkusage.dat"));
    }

    {
        int outLen = strlen(outbuf);
        if (FS_Write(outbuf, outLen, handle) != outLen) {
            Com_Error(ERR_DROP, "EXE_ERR_CANT_WRITE\x15%s", "hunkusage.dat");
        }
    }
    FS_FCloseFile(handle);

    Z_FreeInternal(buf);
    Z_FreeInternal(outbuf);

write_new:

    len = FS_FOpenFileByMode("hunkusage.dat", &handle, FS_APPEND);
    if (!handle) {
        Com_Error(ERR_DROP, "EXE_ERR_HUNKUSAGE_CANT_WRITE");
    }

    {
        Com_sprintf(outstr, 256, "%s %i\n", cl->mapname, memusage);
    }
    FS_Write(outstr, strlen(outstr), handle);
    FS_FCloseFile(handle);

    len = FS_FOpenFileByMode("hunkusage.dat", &handle, FS_READ);
    if (len >= 0) {
        FS_FCloseFile(handle);
    }
}

void CL_StartLoading(const char *mapname)
{
    SND_ResetPauseSettingsToDefaults();
    CL_StartHunkUsers();
    UI_DrawConnectScreen();
    Dvar_SetInt(cl_paused, 1);
}

void CL_InitCGame(void)
{
    const char *info;
    const char *mapname;
    int t1, t2;

    t1 = Sys_Milliseconds();

    info = CL_GetConfigString(0);
    mapname = Info_ValueForKey(info, "mapname");
    Com_sprintf(cl->mapname, 64, "maps/%s.%s", mapname, GetBspExtension());

    cl->isLoadComplete = 1;
    cl->cgameInitCalled = 1;
    CG_Init();

    t2 = Sys_Milliseconds();
    Com_Printf("CL_InitCGame: %5.2f seconds\n", (t2 - t1) / 1000.0);

    RE->EndRegistration();
    Com_TouchMemory();
    Con_ClearNotify();
    Con_ClearSubtitles();
    CL_UpdateLevelHunkUsage();
}

qboolean CL_GameCommand(void)
{
    if (!cl->cgameInitialized)
        return 0;
    return CG_ConsoleCommand();
}

void CL_FirstSnapshot(void)
{
    cl->serverTime = com_time;
    CL_ResetSkeletonCache();
    if (cls.demoplaying)
        CL_StartPlayingDemo();
    CG_FirstSnapshot();
    cl->cgameInitialized = 1;
}

void CL_SetActive(void)
{
    clc->state = CA_ACTIVE;
}

void CL_CreateNextSnap(void)
{
    int frametime;

    frametime = SV_GetPartialFrametime();
    CG_CreateNextSnap(frametime * 0.001f, 1);
}

char *CL_TimeDemoLogBaseName(void)
{
    char *mapname;
    char *base;
    char *ext;
    char *name;

    ext = NULL;
    base = cl->mapname;
    for (mapname = cl->mapname; *mapname; mapname++) {
        if (*mapname == '/' || *mapname == '\\') {
            base = mapname + 1;
            ext = NULL;
        } else if (*mapname == '.') {
            ext = mapname;
        }
    }
    if (!ext)
        return base;

    name = va("%s", base);
    name[ext - base] = 0;
    return name;
}

void CL_UpdateTimeDemo(void)
{
    int now;

    if (!cls.timeDemoLog)
        cls.timeDemoLog = FS_FOpenFileWrite(va("demos/timedemo_%s_mode_%s.csv", CL_TimeDemoLogBaseName(), Dvar_GetString("r_mode")));

    now = Sys_Milliseconds();
    if (!cls.timeDemoStart)
        cls.timeDemoStart = now;
    else if (cls.timeDemoLog)
        FS_Printf(cls.timeDemoLog, "%i,%i\n", cls.timeDemoFrames, now - cls.timeDemoPrev);

    cls.timeDemoFrames++;
    cls.timeDemoPrev = now;
    cl->serverTime = cls.timeDemoBaseTime + cls.timeDemoFrames * 50;
    Com_Printf("time %i (UpdateTimeDemo)\n", cl->serverTime);
}

void CL_SetCGameTime(void)
{
    if (clc->state != CA_ACTIVE)
        return;

    cl->serverTime = com_time;
    if (!cls.demoplaying)
        return;

    if (cls.isTimeDemo)
        CL_UpdateTimeDemo();

    while (cl->serverTime >= cl->snap.serverTime) {
        CL_ReadDemoMessage();
        if (!cls.demoplaying)
            return;
    }
}

// no callers
void CL_SetADS(unsigned char ads)
{
    cl->usingAds = ads;
}

void CL_ArchiveClientState(MemoryFile *memFile)
{
    int sndByteCount;
    int memFileBytesUsedPre;

    if (MemFile_IsWriting(memFile)) {
        memFileBytesUsedPre = memFile->bytesUsed;
        MemFile_SkipData(memFile, 4);
        SND_Save(memFile);
        sndByteCount = memFile->bytesUsed - memFileBytesUsedPre - 4;
        *(int *)(memFile->buffer + memFileBytesUsedPre) = sndByteCount;
        FX_Save(memFile);
        CL_SaveMessages(memFile);
        CL_SaveSettings(memFile);
    } else {
        sndByteCount = MemFile_ReadInt(memFile);
        SND_RestoreEventually(sndByteCount, memFile->buffer + memFile->bytesUsed);
        MemFile_SkipData(memFile, sndByteCount);
        FX_Restore(memFile);
        CL_RestoreMessages(memFile);
        CL_RestoreSettings(memFile);
    }

    CG_ArchiveState(memFile);
    RE->ArchiveFogState(memFile);
}

void CL_LookupColor(unsigned char c, vec_t *color)
{
    unsigned int index;
    const float *src;

    index = ColorIndex(c);
    if (index < 8) {
        src = g_color_table[index];
        VectorCopy4(src, color);
        return;
    }

    Vector4Set(color, 1.0f, 1.0f, 1.0f, 1.0f);
}

void CL_SetLodOrigin(const refdef_t *fd)
{
    RE->SetLodOrigin(fd);
}

void R_UpdateXModelBoundsDelayed(GfxEntity *ent)
{
    RE->UpdateXModelBoundsDelayed(ent);
}

void R_UpdateEffectsBolt(void)
{
    RE->UpdateEffectsBolt();
}

void R_UpdateEffectsNonBolt(void)
{
    RE->UpdateEffectsNonBolt();
}

// original name unknown
void CL_InitThreads(void)
{
    RE->InitThreads();
}
