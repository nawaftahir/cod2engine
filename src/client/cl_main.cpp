#include <windows.h>
#include "client.h"
#include "../universal/memfile.h"
#include "../universal/profile.h"
#include <float.h>

void CL_StopLogo(void);

extern "C" unsigned int __cdecl _controlfp(unsigned int newval, unsigned int mask);
#ifndef _PC_24
#define _PC_24 0x00020000
#endif
#ifndef _MCW_PC
#define _MCW_PC 0x00030000
#endif
#ifndef _MCW_EM
#define _MCW_EM 0x0008001f
#endif

const dvar_t *cl_noprint;
dvar_t *cl_shownet = NULL;
const dvar_t *cl_avidemo;
const dvar_t *cl_forceavidemo;
const dvar_t *cl_freelook;
const dvar_t *cl_sensitivity;
const dvar_t *cl_mouseAccel;
const dvar_t *cl_showMouseRate;
const dvar_t *m_pitch;
const dvar_t *m_yaw;
const dvar_t *m_forward;
const dvar_t *m_side;
const dvar_t *m_filter;
static const dvar_t *input_viewSensitivity;
const dvar_t *cl_inGameVideo;

dvar_t *fx_enable;
dvar_t *fx_draw;
dvar_t *fx_cull;
dvar_t *fx_sort;
const dvar_t *fx_debug;
const dvar_t *fx_debugBolt;
dvar_t *fx_freeze;
const dvar_t *fx_count;
dvar_t *fx_visMinTraceDist;
dvar_t *fx_profile;

const dvar_t *cl_freemove;
const dvar_t *nextdemo;
dvar_t *safeArea_horizontal;
dvar_t *safeArea_vertical;

static ALIGNED(128) clientActive_t clArray[1];
extern clientActive_t * const cl;
clientActive_t * const cl = &clArray[0];
static ALIGNED(128) clientConnection_t clcArray[1];
extern clientConnection_t * const clc;
clientConnection_t * const clc = clcArray;
clientStatic_t cls;
refexport_t re;
const dvar_t *cl_testAnimWeight;
// original name unknown
int marker_cl_main;

extern const dvar_t *cg_drawCrosshair;
extern const dvar_t *cg_subtitles;
extern const dvar_t *cl_yawspeed;
extern const dvar_t *cl_pitchspeed;
extern const dvar_t *cl_anglespeedkey;
extern dvar_t *loc_language;
extern dvar_t *cl_paused;
extern dvar_t *com_expectedHunkUsage;
extern dvar_t *com_sv_running;
extern dvar_t *nextmap;
extern float com_timescaleValue;
extern int com_time;
extern int g_console_field_width;
extern float g_console_char_height;
extern ALIGNED(128) field_t g_consoleField;
extern LegacyHacks *legacyHacks;

typedef refexport_t *(*GetRefAPI_t)(int apiVersion, refimport_t *rimp);
extern GetRefAPI_t Sys_LoadRenderer(void);
extern void Sys_UnloadRenderer(void);
extern void Sys_StartProcess(const char *exeName, int doexit);
extern void Sys_OpenURL(const char *url, qboolean doexit);
extern void Sys_DirectXFatalError(void);
extern void Sys_ShowSplashWindow(void);
extern void Sys_HideSplashWindow(void);
extern void Sys_LoadingKeepAlive(void);
extern int Sys_Milliseconds(void);
extern int Sys_MillisecondsRaw(void);
extern void *Sys_GetValue(int valueIndex);
extern int Sys_IsMainThread(void);
extern int Sys_IsRenderThread(void);
extern void Sys_ResumeThread(int index);
extern byte Sys_SpawnRenderThread(void (*threadMain)(void));
extern void Sys_FrontEndSleep(void);
extern void Sys_ReleaseThreadOwnership(void);
extern void Sys_WakeRenderer(int value);
extern void Sys_WaitRenderer(void);
extern void Sys_StopRenderer(void);
extern long Sys_RendererSleep(void);
extern int Sys_FinishRenderer(void);
extern void Sys_WaitBackendEvent(void);
extern void Sys_RenderCompleted(void);

extern void Com_Printf(const char *fmt, ...);
extern void Com_DPrintf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern void Com_Restart(void);
extern void Com_SetRecommended(int restart);
extern void Com_DvarDump(print_msg_type_t type);
extern "C" void Com_TouchMemory(void);
extern void Com_ClientDObjClearAllSkel(void);
extern void Com_WriteLocalizedSoundAliasFiles(void);
extern int Com_SaveDvarsToBuffer(const char **dvar_names, int count, char *buf, int bufsize);
extern int Com_LoadDvarsFromBuffer(const char **dvar_names, int count, const char *buf, const char *path);
extern void *Com_GetBsp(int *fileSize, int *checksum);
extern void *Hunk_AllocInternal(int size);
extern void *Hunk_AllocAlignInternal(int size, int alignment);
extern "C" void *Hunk_AllocateTempMemoryInternal(int size);
extern "C" void Hunk_FreeTempMemory(void *buf);
extern void Hunk_ClearTempMemory(void);
extern "C" void *Hunk_AllocateTempMemoryHighInternal(int size);
extern void Hunk_ClearTempMemoryHigh(void);
extern "C" void Hunk_OverrideDataForFile(int type, const char *name, void *data);
extern int LargeLocalBegin(int size);
extern void LargeLocalEnd(int startPos);
extern void *LargeLocalGetBuf(int startPos);
extern "C" void *Z_MallocInternal(int size);
extern "C" void Z_FreeInternal(void *ptr);
extern "C" void *Z_VirtualReserveInternal(int size);
extern "C" void Z_VirtualCommitInternal(void *ptr, int size);
extern "C" void Z_VirtualDecommitInternal(void *ptr, int size);
extern "C" void Z_VirtualFreeInternal(void *ptr);
extern "C" int FS_ReadFile(const char *qpath, void **buffer);
extern "C" void FS_FreeFile(void *buffer);
extern int FS_FOpenFileRead(const char *filename, fileHandle_t *file, int uniqueFILE);
extern fileHandle_t FS_FOpenFileWrite(const char *filename);
extern "C" char **FS_ListFiles(const char *path, const char *extension, enum FsListBehavior_e behavior, int *numfiles, int allocTrackType);
extern "C" void FS_FreeFileList(char **list, int allocTrackType);
extern int FS_FileExists(const char *path);
extern int FS_WriteFile(const char *path, const void *buffer, int size);
extern int FS_FOpenFileByMode(const char *qpath, fileHandle_t *f, fsMode_t mode);
extern void FS_FCloseFile(fileHandle_t h);
extern int FS_Read(void *buffer, int len, fileHandle_t h);
extern int FS_Write(const void *buf, int len, fileHandle_t fh);
extern void FS_Printf(fileHandle_t h, const char *fmt, ...);
extern qboolean FS_ConditionalRestart(int checksumFeed);
extern void CM_SaveLump(int lumpnum, const void *newLump, int size, int *checksum);
extern void CM_BoxTrace(trace_t *results, const vec_t *start, const vec_t *end, const vec_t *mins, const vec_t *maxs, clipHandle_t model, int brushmask);
extern int CM_BoxSightTrace(int oldHitNum, const vec3_t start, const vec3_t end, const vec3_t mins, const vec3_t maxs, clipHandle_t model, int brushmask);
extern bool CM_RayTriangleIntersect(const float *orig, const float *dir, const float *vert0, const float *vert1, const float *vert2, float *pt, float *pu, float *pv);
extern cplane_t *CM_GetPlaneNum(int planeNum);

extern dvar_t *Dvar_FindVar(const char *dvarName);
extern dvar_t *Dvar_RegisterBool(const char *dvarName, bool value, unsigned short flags);
extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterString(const char *dvarName, const char *value, unsigned short flags);
extern dvar_t *Dvar_RegisterEnum(const char *dvarName, const char **valueList, int defaultIndex, unsigned short flags);
extern dvar_t *Dvar_RegisterColor(const char *dvarName, float r, float g, float b, float a, unsigned short flags);
extern dvar_t *Dvar_RegisterVec2(const char *dvarName, float x, float y, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterVec3(const char *dvarName, float x, float y, float z, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterVec4(const char *dvarName, float x, float y, float z, float w, float min, float max, unsigned short flags);
extern void Dvar_UnregisterSystem(int sysFlag);
extern void Dvar_ChangeResetValue(dvar_t *dvar, DvarValue value);
extern bool Dvar_IsAtDefaultValue(const dvar_t *dvar);
extern void Dvar_ClearModified(dvar_t *dvar);
extern void Dvar_SetModified(dvar_t *dvar);
extern void Dvar_UpdateEnumDomain(const dvar_t *dvar, const char **stringTable);
extern void Dvar_SetBool(dvar_t *dvar, bool value);
extern void Dvar_SetInt(dvar_t *dvar, int value);
extern void Dvar_SetFloat(dvar_t *dvar, float value);
extern void Dvar_SetString(dvar_t *dvar, const char *value);
extern void Dvar_SetColor(dvar_t *dvar, float r, float g, float b, float a);
extern void Dvar_SetVec2(dvar_t *dvar, float x, float y);
extern void Dvar_SetVec3(dvar_t *dvar, float x, float y, float z);
extern void Dvar_SetVec4(dvar_t *dvar, float x, float y, float z, float w);
extern void Dvar_SetFromString(dvar_t *dvar, const char *string);
extern void Dvar_SetBoolByName(const char *name, bool value);
extern void Dvar_SetIntByName(const char *name, int value);
extern void Dvar_SetFloatByName(const char *name, float value);
extern void Dvar_SetStringByName(const char *dvarName, const char *value);
extern void Dvar_SetColorByName(const char *dvarName, unsigned char r, unsigned char g, unsigned char b, unsigned char a);
extern void Dvar_SetVec2ByName(const char *dvarName, float x, float y);
extern void Dvar_SetVec3ByName(const char *dvarName, float x, float y, float z);
extern void Dvar_SetVec4ByName(const char *dvarName, float x, float y, float z, float w);
extern void Dvar_SetFromStringByName(const char *dvarName, const char *value);
extern bool Dvar_GetBool(const char *dvarName);
extern int Dvar_GetInt(const char *dvarName);
extern float Dvar_GetFloat(const char *name);
extern const char *Dvar_GetString(const char *dvarName);
extern const char *Dvar_GetVariantString(const char *dvarName);
extern const char *Dvar_EnumToString(const dvar_t *dvar);
extern void Dvar_Reset(dvar_t *dvar, enum DvarSetSource source);

extern void Cmd_AddCommand(const char *name, void (*cmd)(void));
extern void Cmd_AddServerCommand(const char *name, void (*cmd)(void));
extern void Cmd_RemoveCommand(const char *name);
extern void Cmd_SetAutoComplete(const char *cmd, const char *dir, const char *ext);
extern int Cmd_Argc(void);
extern const char *Cmd_Argv(int arg);
extern char *Cmd_Args(int start);
extern void Cbuf_Execute(void);
extern void Cbuf_ExecuteText(int exec_when, const char *text);

extern unsigned int SEH_ReadCharFromString(const char **ppsText, int *pbIsTrailingPunctuation);
extern void SEH_UpdateLanguageInfo(void);
extern void StatMon_Warning(int type, int duration, const char *materialName);
extern void StatMon_Reset(void);
extern void SL_RemoveRefToString(unsigned int stringValue);

extern struct XModel *XModelPrecache(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int));
extern int XModelGetSurfaces(const XModel *model, struct XSurface_s ***surfaces, int lod, int **partBits);
extern int XModelBad(XModel *model);
extern int XModelGetNumLods(const XModel *model);
extern void XModelSetTestLods(int lodLevel, float dist);
extern int XModelGetLodForDist(const XModel *model, float dist);
extern float XModelGetLodOutDist(const XModel *model);
extern const char *XModelGetSurfaceName(const XModel *model, int subMatIndex, int lod);
extern const char *XModelGetName(const XModel *model);
extern unsigned char XModelGetFlags(const XModel *model);
extern int XModelNumBones(const XModel *model);
extern const trXSkin_t *XModelGetSkins(const XModel *model);
extern int XModelGetMemUsage(const XModel *model);
extern const char *XModelGetLodName(const XModel *model, int lod);
extern DObjAnimMat *XModelGetBasePose(const XModel *model);
extern char *XModelGetBasePoseBone(const XModel *model, int skelMatBoneOffset);
extern int DObjBad(const DObj *obj);
extern void DObjGetBounds(const DObj *obj, vec_t *mins, vec_t *maxs);
extern void *DObjGetSurface(const DObj *obj, int modelIndex, int subMatIndex, int lod);
extern int DObjGetNumModels(const DObj *obj);
extern int DObjGetNumSurfaces(const DObj *obj, const char *lods);
extern int DObjGetSurfaces(const DObj *obj, struct DSurface_s *surfaces, unsigned int *partBits, const char *lods);
extern DObjAnimMat *DObjGetRotTransArray(const DObj *obj);
extern int DObjSkelAreBonesUpToDate(const DObj *obj, int *partBits);
extern int DObjGetMatOffset(const DObj *obj, int modelIndex);
extern struct XModel *DObjGetModel(const DObj *obj, int modelIndex);
extern const char *DObjGetSurfaceName(const DObj *obj, int modelIndex, int subMatIndex, int lod);
extern void DObjCreate(DObjModel_s *dobjModels, unsigned int numModels, XAnimTree_s *tree, DObj *buf, unsigned int entnum);
extern int DObjGetAllocSkelSize(const DObj *obj);
extern void DObjCreateSkel(DObj *obj, struct DSkel_t *buf, int timeStamp);
extern void DObjCalcAnim(const DObj *obj, int *partBits);
extern void DObjCalcSkel(DObj *obj, int *partBits);
extern int DObjNumBones(const DObj *obj);
extern void DObjGetBoneInfo(const DObj *obj, struct XBoneInfo **boneInfo);
extern int DObjGetLodForDist(const DObj *obj, int modelIndex, float dist);
extern float DObjGetLodOutDist(const DObj *obj);
extern void DObjCompleteHierarchyBits(DObj *obj, int *partBits);
extern void DObjSetModel(DObj *obj, XModel *model);
extern void DB_EnumXAssets(enum XAssetType type, void (*func)(union XAssetHeader, void *), void *data, bool overrides);

extern void CIN_UploadCinematic(int handle);
extern int CIN_PlayCinematic(const char *arg, int x, int y, int w, int h, int systemBits);
extern e_status CIN_RunCinematic(int handle);
extern void CG_DObjCalcPose(const centity_s *cent, DObj_s *obj, int *partBits);
extern void CG_CullIn(const centity_s *cent);
extern void CG_UsedDObjCalcPose(const centity_s *cent);
extern void CG_AddMarks(void);
extern void CG_CreateNextSnap(float dtime, qboolean readNext);
extern void CG_SetNextSnap(void);
extern void FX_UpdateScheduledEffectsNonBolt(void);
extern void FX_UpdateScheduledEffectsBolt(void);
extern void FX_DrawScheduledEffects(void);
extern float GetRealWidthFromVirtualWidth(float width);
extern float GetRealHeightFromVirtualHeight(float height);
extern float GetVirtualWidthFromRealWidth(float width);
extern float GetVirtualHeightFromRealHeight(float height);
extern void SetScreenScaling(float safeAreaH, float safeAreaV, float vpX, float vpY, float vpW, float vpH);
extern void CalcScreenPlacement(float *x, float *y, float *w, float *h, int horzAlign, int vertAlign);

extern void SND_Init(void);
extern void SND_Shutdown(void);
extern void SND_StopSounds(snd_stopsounds_arg_t which);
extern void SND_FadeAllSounds(float volume, int fadetime);
extern void SND_ResetPauseSettingsToDefaults(void);
extern void SND_DisconnectListener(void);

extern int UI_IsFullscreen(void);
extern qboolean UI_SetActiveMenu(int menu);
extern void UI_DrawConnectScreen(void);
extern void UI_SetMap(const char *mapname);
extern void Campaign_RegisterDvars(void);
extern void CL_SetCGameTime(void);
extern void CL_InitUI(void);
extern qboolean CL_ShutdownUI(void);
extern void CL_ShutdownCGame(void);
extern void CL_InitInput(void);
extern void CL_ShutdownInput(void);
extern void IN_Frame(void);
extern void Con_Init(void);
extern void Con_Close(void);
extern void SCR_Init(void);
extern void SCR_UpdateScreen(void);
extern void SCR_StopCinematic(void);
extern void CL_PlayCinematic_f(void);
extern void CL_PlayUnskippableCinematic_f(void);
extern void CL_UpdateLevelHunkUsage(void);
extern void CL_CubemapShot_f(void);
extern void CL_PlayDemo_f(void);
extern void CL_Record_f(void);
extern void CL_StopRecord_f(void);
extern void CL_WriteDemoMessage(msg_t *msg, int headerBytes);
extern void CL_WriteDemoSnapshotData(void);
extern void CL_ReadDemoMessage(void);
extern void CL_ParseServerMessage(msg_t *msg);
extern void MSG_BeginReading(msg_t *msg);
extern qboolean G_DemoPlaying(void);
extern void G_ClearDemoEntities(void);
extern bool SV_Loaded(void);
void SV_Vid_Restart(void);
void SV_Snd_Restart(void);

extern "C" int I_stricmp(const char *a, const char *b);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern "C" char *va(const char *format, ...);
extern int atoi(const char *s);
extern double atof(const char *s);
extern void srand(unsigned int seed);
extern int printf(const char *fmt, ...);

void CL_InitRef(void);
void CL_ShutdownDebugData(void);
void CL_UpdateDebugData(void);
void CL_FlushDebugData(qboolean fromServer);
void CL_SyncGpu(void);

void CL_SetFPUControl(void) // original name unknown
{
    _controlfp(_PC_24, _MCW_PC);
    _controlfp(_MCW_EM, _MCW_EM);
}

void CL_SwitchToLocalClient(int clientNum)
{
}

qboolean CL_GetLocalClientActive(int clientNum)
{
    return clientNum == 0;
}

void CL_Stub(void) // original name unknown
{
}

void CL_RunOncePerClientFrame(int msec)
{
    if (UI_IsFullscreen())
        CL_SyncGpu();
    IN_Frame();
}

void CL_AddReliableCommand(const char *cmd)
{
    if (G_DemoPlaying())
        return;
    if (!SV_Loaded())
        return;
    if (clc->reliableSequence - clc->reliableAcknowledge > 256)
        Com_Error(ERR_DROP, "EXE_ERR_CLIENT_CMD_OVERFLOW");
    clc->reliableSequence++;
    I_strncpyz(clc->reliableCommands[clc->reliableSequence & 0xff], cmd, 1024);
}

void CL_ShutdownHunkUsers(void)
{
    CL_ShutdownCGame();
    CL_ShutdownUI();
    cls.whiteMaterial = 0;
    cls.consoleMaterial = 0;
    cls.consoleFont = 0;
}

void CL_ShutdownAll(void)
{
    if (re.SyncRenderThread)
        re.SyncRenderThread();
    CL_ShutdownHunkUsers();
    if (re.Shutdown)
        ((void (*)(int))re.Shutdown)(0);
    cls.rendererStarted = 0;
}

void CL_ShutdownDemo(void)
{
    if (!cls.demofile)
        return;
    if (cls.demoplaying)
        G_ClearDemoEntities();
    FS_FCloseFile(cls.demofile);
    cls.demofile = 0;
    cls.demoplaying = 0;
    if (cls.demorecording) {
        cls.demorecording = 0;
        Z_VirtualFreeInternal(cls.demobuf);
        cls.demobuf = 0;
    }
}

void CL_SaveSettings(MemoryFile *memFile)
{
    byte value = cl->usingAds;
    MemFile_WriteData(memFile, 1, &value);
}

void CL_RestoreSettings(MemoryFile *memFile)
{
    int value = MemFile_ReadByte(memFile);
    if (value < 0 || value > 1)
        Com_Error(ERR_DROP, "GAME_ERR_SAVEGAME_BAD");
    cl->usingAds = value > 0;
}

void CL_MapLoading(const char *mapname)
{
    Con_Close();
    cl->keyCatchers = 0;
    cl->displayHUDWithKeycatchUI = 0;
    I_strncpyz(cls.servername, "localhost", sizeof(cls.servername));
    clc->state = CA_LOADING;
    UI_DrawConnectScreen();
    SND_FadeAllSounds(0.0f, 0);
}

int CL_GetSkelTimeStamp(void)
{
    return cl->skelTimeStamp;
}

void CL_ResetSkeletonCache(void)
{
    cl->skelTimeStamp++;
    if (!cl->skelTimeStamp)
        cl->skelTimeStamp = 1;
    cl->skelMemoryStart = (char *)(((unsigned int)cl->skelMemory + 15) & ~15);
    cl->skelMemPos = 0;
}

char *CL_AllocSkelMemory(unsigned int size)
{
    char *result;
    unsigned int skelMemPos;

    result = cl->skelMemoryStart + cl->skelMemPos;
    skelMemPos = ((size + 15) & ~15) + cl->skelMemPos;
    cl->skelMemPos = skelMemPos;
    if (skelMemPos > 0x7fff0)
        return NULL;
    return result;
}

void CL_ClearState(void)
{
    int i;
    byte cgameInitialized;
    byte cgameInitCalled;
    byte isLoadComplete;
    int keyCatchers;
    byte displayHUDWithKeycatchUI;
    connstate_t clientState;

    CG_CreateNextSnap(0.0f, 0);
    CG_SetNextSnap();
    SND_StopSounds((snd_stopsounds_arg_t)0);

    for (i = 0; i < 2048; i++) {
        if (cl->configstrings[i])
            SL_RemoveRefToString(cl->configstrings[i]);
    }

    cgameInitialized = cl->cgameInitialized;
    cgameInitCalled = cl->cgameInitCalled;
    isLoadComplete = cl->isLoadComplete;
    keyCatchers = cl->keyCatchers;
    displayHUDWithKeycatchUI = cl->displayHUDWithKeycatchUI;
    memset(cl, 0, sizeof(*cl));
    cl->cgameInitialized = cgameInitialized;
    cl->cgameInitCalled = cgameInitCalled;
    cl->keyCatchers = keyCatchers;
    cl->isLoadComplete = isLoadComplete;
    cl->displayHUDWithKeycatchUI = displayHUDWithKeycatchUI;

    Com_ClientDObjClearAllSkel();

    clientState = clc->state;
    memset(clc, 0, sizeof(*clc));
    clc->state = clientState;

    if (re.ClearFlares)
        re.ClearFlares();
}

void CL_Disconnect(void)
{
    if (!legacyHacks->cl_running)
        return;
    SCR_StopCinematic();
    clc->state = CA_DISCONNECTED;
    SND_DisconnectListener();
}

void CL_ForwardCommandToServer(const char *string)
{
    const char *cmd = Cmd_Argv(0);
    if (cmd[0] == '-')
        return;
    if (cls.demoplaying || clc->state == CA_DISCONNECTED || cmd[0] == '+') {
        Com_Printf("Unknown command \"%s\"\n", cmd);
        return;
    }
    if (Cmd_Argc() > 1)
        CL_AddReliableCommand(string);
    else
        CL_AddReliableCommand(cmd);
}

void CL_ForwardToServer_f(void)
{
    if (clc->state != CA_ACTIVE || cls.demoplaying) {
        Com_Printf("Not connected to a server.\n");
        return;
    }
    if (Cmd_Argc() > 1)
        CL_AddReliableCommand(Cmd_Args(1));
}

void CL_Disconnect_f(void)
{
    SND_ResetPauseSettingsToDefaults();
    if (clc->state == CA_CINEMATIC)
        SCR_StopCinematic();
    else if (clc->state == CA_LOGO)
        CL_StopLogo();
    Dvar_SetIntByName("g_reloading", 0);
    if (clc->state != CA_DISCONNECTED && clc->state != CA_CINEMATIC && clc->state != CA_LOGO)
        Com_Error(ERR_DISCONNECT, "EXE_DISCONNECTED");
}

void CL_StartHunkUsers(void);
void CL_ShutdownRef(void);

void CL_Vid_Restart_f(void)
{
    if (com_sv_running->current.enabled) {
        SV_Vid_Restart();
        return;
    }
    SND_StopSounds((snd_stopsounds_arg_t)0);
    CL_ShutdownHunkUsers();
    CL_ShutdownRef();
    cls.rendererStarted = 0;
    Com_Restart();
    Dvar_RegisterInt("loc_language", 0, 0, 14, 0x1021);
    Dvar_RegisterBool("loc_translate", 1, 0x1020);
    Dvar_RegisterBool("fs_ignoreLocalized", 0, 0x10a0);
    FS_ConditionalRestart(0);
    SEH_UpdateLanguageInfo();
    Dvar_SetInt(cl_paused, 0);
    CL_InitRef();
    CL_StartHunkUsers();
}

void CL_Snd_Restart_f(void)
{
    if (com_sv_running->current.enabled) {
        SV_Snd_Restart();
        return;
    }
    SND_Shutdown();
    SND_Init();
    CL_Vid_Restart_f();
}

void CL_ConnectResponse(void)
{
    clc->state = cl->cgameInitialized ? CA_MAP_RESTART : CA_LOADING;
}

void CL_InitLoad(const char *mapname)
{
    Dvar_SetInt(com_expectedHunkUsage, 0);
    Dvar_SetString(nextmap, "");
    CL_Disconnect();
    UI_SetMap(mapname);
    clc->state = CA_MAP_RESTART;
}

void CL_PacketEvent(msg_t *msg, int serverMessageSequence)
{
    int headerBytes;
    int snapMessageNum;

    clc->lastPacketTime = cls.realtime;
    MSG_BeginReading(msg);
    snapMessageNum = cl->snap.messageNum;
    headerBytes = msg->readcount;
    clc->serverMessageSequence = serverMessageSequence;
    clc->lastPacketTime = cls.realtime;
    CL_ParseServerMessage(msg);
    if (cls.demorecording) {
        CL_WriteDemoMessage(msg, headerBytes);
        if (snapMessageNum != cl->snap.messageNum)
            CL_WriteDemoSnapshotData();
    }
}

void CL_SetFrametime(int frametime, int animFrametime)
{
    cls.frametime = frametime;
    cls.animFrametime = animFrametime;
}

void CL_Frame(int msec)
{
    if (!legacyHacks->cl_running)
        return;

    if (safeArea_horizontal->modified || safeArea_vertical->modified) {
        SetScreenScaling(safeArea_horizontal->current.value, safeArea_vertical->current.value,
                         0.0f, 0.0f, (float)cls.vidConfig.width, (float)cls.vidConfig.height);
        Dvar_ClearModified(safeArea_horizontal);
        Dvar_ClearModified(safeArea_vertical);
    }

    if (clc->state == CA_DISCONNECTED && !(cl->keyCatchers & 8) && !com_sv_running->current.enabled) {
        SND_StopSounds((snd_stopsounds_arg_t)0);
        UI_SetActiveMenu(1);
    }

    if (cl_avidemo->current.integer && msec) {
        if (clc->state == CA_ACTIVE || cl_forceavidemo->current.enabled)
            Cbuf_ExecuteText(0, "screenshot silent\n");
        msec = (int)((1000.0f / (float)cl_avidemo->current.integer) * com_timescaleValue);
        if (!msec)
            msec = 1;
    }

    cls.realFrametime = msec;
    cls.realtime += cls.frametime;

    CL_SetCGameTime();
}

qboolean CL_IsLocalClientInGame(void)
{
    return clc->state == CA_ACTIVE;
}

void CL_SetRecommended_f(void)
{
    Com_SetRecommended(1);
}

void CL_RefPrintf(int print_level, const char *fmt, ...)
{
    va_list argptr;
    char msg[4096];

    va_start(argptr, fmt);
    vsnprintf(msg, sizeof(msg), fmt, argptr);
    va_end(argptr);

    if (print_level == 0)
        Com_Printf("%s", msg);
    else if (print_level == 2)
        Com_Printf("^3%s", msg);
    else if (print_level == 3)
        Com_Printf("^1%s", msg);
    else if (print_level == 1)
        Com_DPrintf("%s", msg);
}

void CL_ShutdownRef(void)
{
    if (re.SyncRenderThread)
        re.SyncRenderThread();
    if (re.Shutdown) {
        ((void (*)(int))re.Shutdown)(1);
        memset(&re, 0, sizeof(re));
    }
    StatMon_Reset();
    Sys_UnloadRenderer();
}

void CL_InitRenderer(void)
{
    int fieldWidth;

    re.BeginRegistration(&cls.vidConfig);
    _controlfp(_PC_24, _MCW_PC);
    _controlfp(_MCW_EM, _MCW_EM);
    SetScreenScaling(1.0f, 1.0f, 0.0f, 0.0f, (float)cls.vidConfig.width, (float)cls.vidConfig.height);
    cls.whiteMaterial = re.RegisterMaterial("white", 3, 3);
    cls.consoleMaterial = re.RegisterMaterial("console", 3, 3);
    switch (loc_language->current.integer) {
    case 6:
        cls.consoleFont = re.RegisterFont("fonts/russian/consoleFont", 3);
        break;
    case 7:
        cls.consoleFont = re.RegisterFont("fonts/polish/consoleFont", 3);
        break;
    case 8:
        cls.consoleFont = re.RegisterFont("fonts/korean/consoleFont", 3);
        break;
    case 9:
        cls.consoleFont = re.RegisterFont("fonts/taiwanese/consoleFont", 3);
        break;
    case 10:
        cls.consoleFont = re.RegisterFont("fonts/japanese/consoleFont", 3);
        break;
    case 11:
        cls.consoleFont = re.RegisterFont("fonts/chinese/consoleFont", 3);
        break;
    case 12:
        cls.consoleFont = re.RegisterFont("fonts/thai/consoleFont", 3);
        break;
    case 14:
        cls.consoleFont = re.RegisterFont("fonts/czech/consoleFont", 3);
        break;
    default:
        cls.consoleFont = re.RegisterFont("fonts/consoleFont", 3);
        break;
    }
    fieldWidth = cls.vidConfig.width - 32;
    g_console_field_width = fieldWidth;
    g_consoleField.widthInPixels = fieldWidth;
    *(float *)&g_consoleField.charHeight = g_console_char_height;
    g_consoleField.fixedSize = 1;
    StatMon_Reset();
}

void CL_ClearRendererAssets(void) // original name unknown
{
    cls.whiteMaterial = 0;
    cls.consoleMaterial = 0;
    cls.consoleFont = 0;
}

void CL_StartHunkUsers(void)
{
    if (!legacyHacks->cl_running)
        return;

    if (!cls.rendererStarted) {
        cls.rendererStarted = 1;
        CL_InitRenderer();
        Sys_LoadingKeepAlive();
    }
    if (!cls.soundStarted) {
        cls.soundStarted = 1;
        SND_Init();
        Sys_LoadingKeepAlive();
    }
    if (!cls.uiStarted) {
        CL_InitUI();
        Sys_LoadingKeepAlive();
    }
    Com_DvarDump(PMSG_LOGFILE);
}

int CL_ScaledMilliseconds(void)
{
    return cls.realtime;
}

void CL_InitRef(void)
{
    refimport_t ri_local;

    Com_Printf("----- Initializing Renderer ----\n");

    *(void **)&ri_local.Cmd_AddCommand = (void *)Cmd_AddCommand;
    *(void **)&ri_local.Cmd_RemoveCommand = (void *)Cmd_RemoveCommand;
    *(void **)&ri_local.Cmd_Argc = (void *)Cmd_Argc;
    *(void **)&ri_local.Cmd_Argv = (void *)Cmd_Argv;
    *(void **)&ri_local.Cbuf_ExecuteText = (void *)Cbuf_ExecuteText;
    *(void **)&ri_local.Printf = (void *)CL_RefPrintf;
    *(void **)&ri_local.Error = (void *)Com_Error;
    *(void **)&ri_local.Milliseconds = (void *)CL_ScaledMilliseconds;
    *(void **)&ri_local.Hunk_AllocInternal = (void *)Hunk_AllocInternal;
    *(void **)&ri_local.Hunk_AllocateTempMemoryInternal = (void *)Hunk_AllocateTempMemoryInternal;
    *(void **)&ri_local.Z_MallocInternal = (void *)Z_MallocInternal;
    *(void **)&ri_local.Z_FreeInternal = (void *)Z_FreeInternal;
    *(void **)&ri_local.Hunk_AllocAlignInternal = (void *)Hunk_AllocAlignInternal;
    *(void **)&ri_local.Z_VirtualReserveInternal = (void *)Z_VirtualReserveInternal;
    *(void **)&ri_local.Z_VirtualCommitInternal = (void *)Z_VirtualCommitInternal;
    *(void **)&ri_local.Z_VirtualDecommitInternal = (void *)Z_VirtualDecommitInternal;
    *(void **)&ri_local.Z_VirtualFreeInternal = (void *)Z_VirtualFreeInternal;
    *(void **)&ri_local.Hunk_FreeTempMemory = (void *)Hunk_FreeTempMemory;
    *(void **)&ri_local.Hunk_AllocateTempMemoryHighInternal = (void *)Hunk_AllocateTempMemoryHighInternal;
    *(void **)&ri_local.Hunk_ClearTempMemory = (void *)Hunk_ClearTempMemory;
    *(void **)&ri_local.Hunk_ClearTempMemoryHigh = (void *)Hunk_ClearTempMemoryHigh;
    *(void **)&ri_local.HiAlloc = (void *)LargeLocalBegin;
    *(void **)&ri_local.HiSetOffset = (void *)LargeLocalEnd;
    *(void **)&ri_local.HiOffToPtr = (void *)LargeLocalGetBuf;
    *(void **)&ri_local.Sys_DirectXFatalError = (void *)Sys_DirectXFatalError;
    *(void **)&ri_local.Sys_ShowSplashWindow = (void *)Sys_ShowSplashWindow;
    *(void **)&ri_local.Sys_HideSplashWindow = (void *)Sys_HideSplashWindow;
    *(void **)&ri_local.Sys_LoadingKeepAlive = (void *)Sys_LoadingKeepAlive;
    *(void **)&ri_local.FS_ReadFile = (void *)FS_ReadFile;
    *(void **)&ri_local.FS_FreeFile = (void *)FS_FreeFile;
    *(void **)&ri_local.FS_FOpenFileRead = (void *)FS_FOpenFileRead;
    *(void **)&ri_local.FS_WriteFile = (void *)FS_WriteFile;
    *(void **)&ri_local.FS_FreeFileList = (void *)FS_FreeFileList;
    *(void **)&ri_local.FS_ListFiles = (void *)FS_ListFiles;
    *(void **)&ri_local.FS_FileExists = (void *)FS_FileExists;
    *(void **)&ri_local.FS_FOpenFileByMode = (void *)FS_FOpenFileByMode;
    *(void **)&ri_local.FS_FCloseFile = (void *)FS_FCloseFile;
    *(void **)&ri_local.FS_Read = (void *)FS_Read;
    *(void **)&ri_local.FS_Write = (void *)FS_Write;
    *(void **)&ri_local.CM_SaveLump = (void *)CM_SaveLump;
    *(void **)&ri_local.CM_BoxTrace = (void *)CM_BoxTrace;
    *(void **)&ri_local.CM_BoxSightTrace = (void *)CM_BoxSightTrace;
    *(void **)&ri_local.CM_RayTriangleIntersect = (void *)CM_RayTriangleIntersect;
    *(void **)&ri_local.Dvar_FindVar = (void *)Dvar_FindVar;
    *(void **)&ri_local.Dvar_RegisterBool = (void *)Dvar_RegisterBool;
    *(void **)&ri_local.Dvar_RegisterInt = (void *)Dvar_RegisterInt;
    *(void **)&ri_local.Dvar_RegisterFloat = (void *)Dvar_RegisterFloat;
    *(void **)&ri_local.Dvar_RegisterString = (void *)Dvar_RegisterString;
    *(void **)&ri_local.Dvar_RegisterEnum = (void *)Dvar_RegisterEnum;
    *(void **)&ri_local.Dvar_RegisterColor = (void *)Dvar_RegisterColor;
    *(void **)&ri_local.Dvar_RegisterVec2 = (void *)Dvar_RegisterVec2;
    *(void **)&ri_local.Dvar_RegisterVec3 = (void *)Dvar_RegisterVec3;
    *(void **)&ri_local.Dvar_RegisterVec4 = (void *)Dvar_RegisterVec4;
    *(void **)&ri_local.Dvar_ClearModified = (void *)Dvar_ClearModified;
    *(void **)&ri_local.Dvar_SetModified = (void *)Dvar_SetModified;
    *(void **)&ri_local.Dvar_UpdateEnumDomain = (void *)Dvar_UpdateEnumDomain;
    *(void **)&ri_local.Dvar_UnregisterSystem = (void *)Dvar_UnregisterSystem;
    *(void **)&ri_local.Dvar_ChangeResetValue = (void *)Dvar_ChangeResetValue;
    *(void **)&ri_local.Dvar_IsAtDefaultValue = (void *)Dvar_IsAtDefaultValue;
    *(void **)&ri_local.Dvar_SetBool = (void *)Dvar_SetBool;
    *(void **)&ri_local.Dvar_SetInt = (void *)Dvar_SetInt;
    *(void **)&ri_local.Dvar_SetFloat = (void *)Dvar_SetFloat;
    *(void **)&ri_local.Dvar_SetString = (void *)Dvar_SetString;
    *(void **)&ri_local.Dvar_SetColor = (void *)Dvar_SetColor;
    *(void **)&ri_local.Dvar_SetVec2 = (void *)Dvar_SetVec2;
    *(void **)&ri_local.Dvar_SetVec3 = (void *)Dvar_SetVec3;
    *(void **)&ri_local.Dvar_SetVec4 = (void *)Dvar_SetVec4;
    *(void **)&ri_local.Dvar_SetFromString = (void *)Dvar_SetFromString;
    *(void **)&ri_local.Dvar_SetBoolByName = (void *)Dvar_SetBoolByName;
    *(void **)&ri_local.Dvar_SetIntByName = (void *)Dvar_SetIntByName;
    *(void **)&ri_local.Dvar_SetFloatByName = (void *)Dvar_SetFloatByName;
    *(void **)&ri_local.Dvar_SetStringByName = (void *)Dvar_SetStringByName;
    *(void **)&ri_local.Dvar_SetColorByName = (void *)Dvar_SetColorByName;
    *(void **)&ri_local.Dvar_SetVec2ByName = (void *)Dvar_SetVec2ByName;
    *(void **)&ri_local.Dvar_SetVec3ByName = (void *)Dvar_SetVec3ByName;
    *(void **)&ri_local.Dvar_SetVec4ByName = (void *)Dvar_SetVec4ByName;
    *(void **)&ri_local.Dvar_SetFromStringByName = (void *)Dvar_SetFromStringByName;
    *(void **)&ri_local.Dvar_GetBool = (void *)Dvar_GetBool;
    *(void **)&ri_local.Dvar_GetInt = (void *)Dvar_GetInt;
    *(void **)&ri_local.Dvar_GetFloat = (void *)Dvar_GetFloat;
    *(void **)&ri_local.Dvar_GetString = (void *)Dvar_GetString;
    *(void **)&ri_local.Dvar_GetVariantString = (void *)Dvar_GetVariantString;
    *(void **)&ri_local.Dvar_EnumToString = (void *)Dvar_EnumToString;
    *(void **)&ri_local.Dvar_Reset = (void *)Dvar_Reset;
    *(void **)&ri_local.Com_SaveDvarsToBuffer = (void *)Com_SaveDvarsToBuffer;
    *(void **)&ri_local.Com_LoadDvarsFromBuffer = (void *)Com_LoadDvarsFromBuffer;
    *(void **)&ri_local.Com_GetBsp = (void *)Com_GetBsp;
    *(void **)&ri_local.SEH_ReadCharFromString = (void *)SEH_ReadCharFromString;
    *(void **)&ri_local.CL_UpdateDebugData = (void *)CL_UpdateDebugData;
    *(void **)&ri_local.CL_FlushDebugData = (void *)CL_FlushDebugData;
    *(void **)&ri_local.StatMon_Warning = (void *)StatMon_Warning;
    *(void **)&ri_local.XModelPrecache = (void *)XModelPrecache;
    ri_local.XModelGetSurfaces = XModelGetSurfaces;
    *(void **)&ri_local.XModelBad = (void *)XModelBad;
    *(void **)&ri_local.Hunk_OverrideDataForFile = (void *)Hunk_OverrideDataForFile;
    *(void **)&ri_local.XModelGetNumLods = (void *)XModelGetNumLods;
    *(void **)&ri_local.XModelSetTestLods = (void *)XModelSetTestLods;
    *(void **)&ri_local.XModelGetLodForDist = (void *)XModelGetLodForDist;
    *(void **)&ri_local.XModelGetLodOutDist = (void *)XModelGetLodOutDist;
    *(void **)&ri_local.XModelGetSurfaceName = (void *)XModelGetSurfaceName;
    *(void **)&ri_local.XModelGetName = (void *)XModelGetName;
    *(void **)&ri_local.XModelGetFlags = (void *)XModelGetFlags;
    *(void **)&ri_local.XModelNumBones = (void *)XModelNumBones;
    ri_local.XModelGetSkins = XModelGetSkins;
    *(void **)&ri_local.XModelGetMemUsage = (void *)XModelGetMemUsage;
    *(void **)&ri_local.XModelGetLodName = (void *)XModelGetLodName;
    *(void **)&ri_local.XModelGetBasePose = (void *)XModelGetBasePose;
    *(void **)&ri_local.XModelGetBasePoseBone = (void *)XModelGetBasePoseBone;
    *(void **)&ri_local.DObjBad = (void *)DObjBad;
    *(void **)&ri_local.DObjGetBounds = (void *)DObjGetBounds;
    *(void **)&ri_local.DObjGetSurface = (void *)DObjGetSurface;
    *(void **)&ri_local.DObjGetNumModels = (void *)DObjGetNumModels;
    *(void **)&ri_local.DObjGetNumSurfaces = (void *)DObjGetNumSurfaces;
    *(void **)&ri_local.DObjGetSurfaces = (void *)DObjGetSurfaces;
    *(void **)&ri_local.DObjGetModel = (void *)DObjGetModel;
    *(void **)&ri_local.DObjGetSurfaceName = (void *)DObjGetSurfaceName;
    *(void **)&ri_local.DObjCreate = (void *)DObjCreate;
    *(void **)&ri_local.DObjGetAllocSkelSize = (void *)DObjGetAllocSkelSize;
    *(void **)&ri_local.DObjCreateSkel = (void *)DObjCreateSkel;
    *(void **)&ri_local.DObjCalcAnim = (void *)DObjCalcAnim;
    *(void **)&ri_local.DObjCalcSkel = (void *)DObjCalcSkel;
    *(void **)&ri_local.DObjGetRotTransArray = (void *)DObjGetRotTransArray;
    *(void **)&ri_local.DObjSkelAreBonesUpToDate = (void *)DObjSkelAreBonesUpToDate;
    *(void **)&ri_local.DObjGetMatOffset = (void *)DObjGetMatOffset;
    *(void **)&ri_local.DObjNumBones = (void *)DObjNumBones;
    *(void **)&ri_local.DObjGetBoneInfo = (void *)DObjGetBoneInfo;
    *(void **)&ri_local.DObjGetLodForDist = (void *)DObjGetLodForDist;
    *(void **)&ri_local.DObjGetLodOutDist = (void *)DObjGetLodOutDist;
    *(void **)&ri_local.DObjCompleteHierarchyBits = (void *)DObjCompleteHierarchyBits;
    *(void **)&ri_local.DObjSetModel = (void *)DObjSetModel;
    *(void **)&ri_local.CIN_UploadCinematic = (void *)CIN_UploadCinematic;
    *(void **)&ri_local.CIN_PlayCinematic = (void *)CIN_PlayCinematic;
    *(void **)&ri_local.CIN_RunCinematic = (void *)CIN_RunCinematic;
    *(void **)&ri_local.CG_DObjCalcPose = (void *)CG_DObjCalcPose;
    *(void **)&ri_local.CG_CullIn = (void *)CG_CullIn;
    *(void **)&ri_local.CG_UsedDObjCalcPose = (void *)CG_UsedDObjCalcPose;
    *(void **)&ri_local.CG_AddMarks = (void *)CG_AddMarks;
    *(void **)&ri_local.FX_UpdateNonBolt = (void *)FX_UpdateScheduledEffectsNonBolt;
    *(void **)&ri_local.FX_UpdateBolt = (void *)FX_UpdateScheduledEffectsBolt;
    *(void **)&ri_local.FX_UpdateAndDraw = (void *)FX_DrawScheduledEffects;
    *(void **)&ri_local.GetRealWidthFromVirtualWidth = (void *)GetRealWidthFromVirtualWidth;
    *(void **)&ri_local.GetRealHeightFromVirtualHeight = (void *)GetRealHeightFromVirtualHeight;
    *(void **)&ri_local.GetVirtualWidthFromRealWidth = (void *)GetVirtualWidthFromRealWidth;
    *(void **)&ri_local.GetVirtualHeightFromRealHeight = (void *)GetVirtualHeightFromRealHeight;
    *(void **)&ri_local.CM_GetPlaneNum = (void *)CM_GetPlaneNum;
    *(void **)&ri_local.DB_EnumXAssets = (void *)DB_EnumXAssets;
    *(void **)&ri_local.Sys_GetValue = (void *)Sys_GetValue;
    *(void **)&ri_local.Sys_IsMainThread = (void *)Sys_IsMainThread;
    *(void **)&ri_local.Sys_IsRenderThread = (void *)Sys_IsRenderThread;
    *(void **)&ri_local.Sys_ResumeThread = (void *)Sys_ResumeThread;
    *(void **)&ri_local.Sys_SpawnRenderThread = (void *)Sys_SpawnRenderThread;
    *(void **)&ri_local.Sys_FrontEndSleep = (void *)Sys_FrontEndSleep;
    *(void **)&ri_local.Sys_ReleaseThreadOwnership = (void *)Sys_ReleaseThreadOwnership;
    *(void **)&ri_local.Sys_WakeRenderer = (void *)Sys_WakeRenderer;
    *(void **)&ri_local.Sys_WaitRenderer = (void *)Sys_WaitRenderer;
    *(void **)&ri_local.Sys_StopRenderer = (void *)Sys_StopRenderer;
    *(void **)&ri_local.Sys_RendererSleep = (void *)Sys_RendererSleep;
    *(void **)&ri_local.Sys_FinishRenderer = (void *)Sys_FinishRenderer;
    *(void **)&ri_local.Sys_WaitBackendEvent = (void *)Sys_WaitBackendEvent;
    *(void **)&ri_local.Sys_RenderCompleted = (void *)Sys_RenderCompleted;

    {
        GetRefAPI_t getRefAPI;
        refexport_t *ret;

        getRefAPI = Sys_LoadRenderer();
        if (!getRefAPI)
            Com_Error(ERR_FATAL, "Failed to load renderer.");
        ret = getRefAPI(0x3c, &ri_local);
        Com_Printf("-------------------------------\n");
        if (!ret) {
            Sys_UnloadRenderer();
            Com_Error(ERR_FATAL, "Failed to initialize renderer: version mismatch.");
        }
        memcpy(&re, ret, sizeof(re));
    }

    Dvar_SetInt(cl_paused, 0);
}

void CL_SoundLengthCommand(void)
{
}

void CL_startMultiplayer_f(void)
{
    Sys_StartProcess("cod2mp_s.exe", 1);
}

void CL_ShellExecute_URL_f(void)
{
    qboolean doexit;

    Com_DPrintf("CL_ShellExecute_URL_f\n");
    if (I_stricmp(Cmd_Argv(1), "open") != 0) {
        Com_DPrintf("invalid CL_ShellExecute_URL_f syntax (shellExecute \"open\" <url> <doExit>)\n");
        return;
    }
    doexit = (Cmd_Argc() < 4) ? 1 : atoi(Cmd_Argv(3));
    Sys_OpenURL(Cmd_Argv(2), doexit);
}

void CL_IncAnimWeight_f(void)
{
    float test_anim_weight = ((float)cls.frametime / com_timescaleValue) * 0.002f + cl_testAnimWeight->current.value;
    if (test_anim_weight > 1.0f)
        test_anim_weight = 1.0f;
    Dvar_SetFloat((dvar_t *)cl_testAnimWeight, test_anim_weight);
    Com_Printf("anim weight: %f\n", test_anim_weight);
}

void CL_DecAnimWeight_f(void)
{
    float test_anim_weight = cl_testAnimWeight->current.value - ((float)cls.frametime / com_timescaleValue) * 0.002f;
    if (test_anim_weight < 0.0f)
        test_anim_weight = 0.0f;
    Dvar_SetFloat((dvar_t *)cl_testAnimWeight, test_anim_weight);
    Com_Printf("anim weight: %f\n", test_anim_weight);
}

void CL_DrawLogo(void)
{
    int time;
    float fade;
    vec4_t color;
    float w, h, h0, h1;

    time = cls.realtime - cls.logo.startTime;
    if (time < cls.logo.fadein) {
        fade = (float)time / (float)cls.logo.fadein;
    } else if (time <= cls.logo.duration - cls.logo.fadeout) {
        fade = 1.0f;
    } else {
        fade = (float)(cls.logo.duration - time) / (float)cls.logo.fadeout;
    }

    if (fade < 0.0f)
        fade = 0.0f;
    else if (fade > 1.0f)
        fade = 1.0f;

    color[0] = fade;
    color[1] = fade;
    color[2] = fade;
    color[3] = 1.0f;

    w = (float)cls.vidConfig.width;
    h = (float)cls.vidConfig.height;
    h0 = (h + h) / 3.0f;
    h1 = (float)cls.vidConfig.height - h0;

    re.DrawStretchPic(0.0f, 0.0f, w, h0, 0.0f, 0.0f, 1.0f, 1.0f, color, cls.logo.material[0]);
    re.DrawStretchPic(0.0f, h0, w, h1, 0.0f, 0.0f, 1.0f, 1.0f, color, cls.logo.material[1]);

    if (time > cls.logo.duration)
        CL_StopLogo();
}

void CL_StopLogo(void)
{
    if (clc->state == CA_LOGO) {
        clc->state = CA_DISCONNECTED;
        if (nextmap->current.string[0]) {
            Cbuf_ExecuteText(2, va("%s\n", nextmap->current.string));
            Dvar_SetString(nextmap, "");
        }
    }
}

void CL_PlayLogo_f(void)
{
    const char *name;

    if (Cmd_Argc() != 5) {
        Com_Printf("USAGE: logo <image name> <fadein seconds> <full duration seconds> <fadeout seconds>\n");
        return;
    }
    Com_DPrintf("CL_PlayLogo_f\n");
    if (clc->state == CA_CINEMATIC)
        SCR_StopCinematic();
    else if (clc->state == CA_LOGO)
        CL_StopLogo();
    else if (clc->state != CA_DISCONNECTED)
        return;

    clc->state = CA_LOGO;
    if (cls.uiStarted)
        UI_SetActiveMenu(0);

    SND_StopSounds((snd_stopsounds_arg_t)0);
    SND_FadeAllSounds(1.0f, 0);

    name = Cmd_Argv(1);
    cls.logo.fadein = I_fround((float)atof(Cmd_Argv(2)) * 1000.0f);
    cls.logo.duration = I_fround((float)atof(Cmd_Argv(3)) * 1000.0f);
    cls.logo.fadeout = I_fround((float)atof(Cmd_Argv(4)) * 1000.0f);
    cls.logo.duration += cls.logo.fadeout + cls.logo.fadein;
    cls.logo.material[0] = re.RegisterMaterial(va("%s1", name), 0x30, 3);
    cls.logo.material[1] = re.RegisterMaterial(va("%s2", name), 0x30, 3);
    cls.logo.startTime = cls.realtime + 100;
}

void CL_StopLogoOrCinematic(void)
{
    if (clc->state == CA_CINEMATIC)
        SCR_StopCinematic();
    else
        CL_StopLogo();
    SND_StopSounds((snd_stopsounds_arg_t)0);
    if (clc->state == CA_DISCONNECTED)
        UI_SetActiveMenu(1);
    else
        UI_SetActiveMenu(0);
}

void CL_Init(int localClientNum)
{
}

void CL_InitOnceForAllClients(void)
{
    Com_Printf("----- Client Initialization -----\n");
    srand(Sys_MillisecondsRaw());
    Con_Init();
    clc->state = CA_DISCONNECTED;
    cls.realtime = 0;
    CL_InitInput();

    cl_noprint = Dvar_RegisterBool("cl_noprint", 0, 0x1000);
    cl_shownet = Dvar_RegisterInt("cl_shownet", 0, -2, 4, 0x1000);
    cl_avidemo = Dvar_RegisterInt("cl_avidemo", 0, 0, 0x7fffffff, 0x1000);
    cl_forceavidemo = Dvar_RegisterBool("cl_forceavidemo", 0, 0x1000);
    cl_yawspeed = Dvar_RegisterFloat("cl_yawspeed", 140.0f, -FLT_MAX, FLT_MAX, 0x1001);
    cl_pitchspeed = Dvar_RegisterFloat("cl_pitchspeed", 140.0f, -FLT_MAX, FLT_MAX, 0x1001);
    cl_anglespeedkey = Dvar_RegisterFloat("cl_anglespeedkey", 1.5f, 0.0f, FLT_MAX, 0x1000);
    cl_sensitivity = Dvar_RegisterFloat("sensitivity", 5.0f, 0.00999999978f, 100.0f, 0x1001);
    cl_mouseAccel = Dvar_RegisterFloat("cl_mouseAccel", 0.0f, 0.0f, 100.0f, 0x1001);
    cl_freelook = Dvar_RegisterBool("cl_freelook", 1, 0x1001);
    cl_showMouseRate = Dvar_RegisterBool("cl_showmouserate", 0, 0x1000);
    cl_inGameVideo = Dvar_RegisterBool("r_inGameVideo", 1, 0x1001);
    m_pitch = Dvar_RegisterFloat("m_pitch", 0.0219999999f, -1.0f, 1.0f, 0x1001);
    m_yaw = Dvar_RegisterFloat("m_yaw", 0.0219999999f, -1.0f, 1.0f, 0x1001);
    m_forward = Dvar_RegisterFloat("m_forward", 0.25f, -1.0f, 1.0f, 0x1001);
    m_side = Dvar_RegisterFloat("m_side", 0.25f, -1.0f, 1.0f, 0x1001);
    m_filter = Dvar_RegisterBool("m_filter", 0, 0x1001);
    input_viewSensitivity = Dvar_RegisterFloat("input_viewSensitivity", 1.0f, 0.0000999999975f, 5.0f, 0x1001);
    cg_drawCrosshair = Dvar_RegisterBool("cg_drawCrosshair", 1, 0x1001);
    cg_subtitles = Dvar_RegisterBool("cg_subtitles", 1, 0x1001);
    Dvar_RegisterInt("takeCoverWarnings", -1, -1, 50, 0x4001);
    fx_enable = Dvar_RegisterBool("fx_enable", 1, 0x1080);
    fx_draw = Dvar_RegisterBool("fx_draw", 1, 0x1080);
    fx_cull = Dvar_RegisterBool("fx_cull", 1, 0x1000);
    fx_sort = Dvar_RegisterBool("fx_sort", 1, 0x1000);
    fx_freeze = Dvar_RegisterBool("fx_freeze", 0, 0x1080);
    fx_debug = Dvar_RegisterBool("fx_debug", 0, 0x1080);
    fx_debugBolt = Dvar_RegisterFloat("fx_debugBolt", 0.0f, 0.0f, 100.0f, 0x1080);
    fx_count = Dvar_RegisterBool("fx_count", 0, 0x1080);
    fx_visMinTraceDist = Dvar_RegisterFloat("fx_visMinTraceDist", 80.0f, 0.0f, 1000.0f, 0x1080);
    fx_profile = Dvar_RegisterBool("fx_profile", 0, 0x1080);
    nextmap = Dvar_RegisterString("nextmap", "", 0x1000);
    nextdemo = Dvar_RegisterString("nextdemo", "", 0x1000);
    Dvar_RegisterBool("cg_blood", 1, 0x1001);
    safeArea_horizontal = Dvar_RegisterFloat("safeArea_horizontal", 0.850000024f, 0.0f, 1.0f, 0x1001);
    safeArea_vertical = Dvar_RegisterFloat("safeArea_vertical", 0.850000024f, 0.0f, 1.0f, 0x1001);
    Campaign_RegisterDvars();

    Cmd_AddCommand("cmd", CL_ForwardToServer_f);
    Cmd_AddServerCommand("vid_restart", CL_Vid_Restart_f);
    Cmd_AddServerCommand("snd_restart", CL_Snd_Restart_f);
    Cmd_AddServerCommand("disconnect", CL_Disconnect_f);
    Cmd_AddServerCommand("demo", CL_PlayDemo_f);
    Cmd_AddServerCommand("timedemo", CL_PlayDemo_f);
    Cmd_SetAutoComplete("demo", "demos", "spd");
    Cmd_SetAutoComplete("timedemo", "demos", "spd");
    Cmd_AddCommand("record", CL_Record_f);
    Cmd_AddCommand("stoprecord", CL_StopRecord_f);
    Cmd_AddCommand("logo", CL_PlayLogo_f);
    Cmd_AddCommand("cinematic", CL_PlayCinematic_f);
    Cmd_AddCommand("unskippablecinematic", CL_PlayUnskippableCinematic_f);
    Cmd_SetAutoComplete("cinematic", "video", "roq");
    Cmd_AddCommand("updatehunkusage", CL_UpdateLevelHunkUsage);
    Cmd_AddCommand("updatescreen", SCR_UpdateScreen);
    Cmd_AddCommand("sl", CL_SoundLengthCommand);
    Cmd_AddCommand("startMultiplayer", CL_startMultiplayer_f);
    Cmd_AddCommand("shellExecute", CL_ShellExecute_URL_f);
    Cmd_AddCommand("setRecommended", CL_SetRecommended_f);
    Cmd_AddCommand("+incAnimWeight", CL_IncAnimWeight_f);
    Cmd_AddCommand("+decAnimWeight", CL_DecAnimWeight_f);
    cl_testAnimWeight = Dvar_RegisterFloat("cl_testAnimWeight", 0.0f, 0.0f, 1.0f, 0x1000);
    Cmd_AddCommand("cubemapShot", CL_CubemapShot_f);
    Cmd_AddCommand("localizeSoundAliasFiles", Com_WriteLocalizedSoundAliasFiles);

    CL_InitRef();
    SCR_Init();
    Cbuf_Execute();
    legacyHacks->cl_running = 1;
    cl->usingAds = 0;
    Com_Printf("----- Client Initialization Complete -----\n");
}

void CL_Shutdown(void)
{
    static int recursive = 0;

    Com_Printf("----- CL_Shutdown -----\n");
    if (recursive) {
        printf("recursive shutdown\n");
        return;
    }
    recursive = 1;

    CL_ShutdownDebugData();
    CL_Disconnect();
    CL_ShutdownHunkUsers();
    SND_Shutdown();
    CL_ShutdownRef();
    CL_ShutdownInput();

    Cmd_RemoveCommand("cmd");
    Cmd_RemoveCommand("vid_restart");
    Cmd_RemoveCommand("snd_restart");
    Cmd_RemoveCommand("disconnect");
    Cmd_RemoveCommand("record");
    Cmd_RemoveCommand("demo");
    Cmd_RemoveCommand("cinematic");
    Cmd_RemoveCommand("logo");
    Cmd_RemoveCommand("stoprecord");
    Cmd_RemoveCommand("setenv");
    Cmd_RemoveCommand("fs_openedList");
    Cmd_RemoveCommand("fs_referencedList");
    Cmd_RemoveCommand("updatehunkusage");
    Cmd_RemoveCommand("updatescreen");
    Cmd_RemoveCommand("sl");
    Cmd_RemoveCommand("startMultiplayer");
    Cmd_RemoveCommand("shellExecute");
    Cmd_RemoveCommand("setRecommended");
    Cmd_RemoveCommand("+incAnimWeight");
    Cmd_RemoveCommand("+decAnimWeight");
    Cmd_RemoveCommand("cubemapShot");

    legacyHacks->cl_running = 0;
    recursive = 0;
    memset(&cls, 0, sizeof(cls));
    Com_Printf("-----------------------\n");
}

void CL_AddDebugString(const float *xyz, const float *color, float scale, const char *text, qboolean fromServer, int duration)
{
    trDebugString_t *string;

    if (!cls.rendererStarted)
        return;

    cls.debug.maxStrings = 256;
    if (cls.debug.numStrings + 1 > 256)
        return;

    if (!cls.debug.strings) {
        cls.debug.strings = (trDebugString_t *)Z_MallocInternal(sizeof(trDebugString_t) * cls.debug.maxStrings);
        cls.debug.stringFromServer = (byte *)Z_MallocInternal(cls.debug.maxStrings);
        cls.debug.stringDuration = (int *)Z_MallocInternal(cls.debug.maxStrings * sizeof(int));
        cls.debug.numStrings = 0;
    }

    string = &cls.debug.strings[cls.debug.numStrings];
    VectorCopy(xyz, string->xyz);
    VectorCopy4(color, string->color);
    string->scale = scale;
    strncpy(string->text, text, 95);
    string->text[95] = '\0';
    cls.debug.stringFromServer[cls.debug.numStrings] = (byte)fromServer;
    cls.debug.stringDuration[cls.debug.numStrings] = duration;
    cls.debug.numStrings++;
    if (fromServer)
        cls.debug.fromServer = 1;
}

void CL_AddDebugLine(const float *start, const float *end, const float *color, qboolean depthTest, int duration, qboolean fromServer)
{
    trDebugLine_t *pLine;

    if (!cls.rendererStarted)
        return;

    cls.debug.maxLines = 4096;
    if (cls.debug.numLines + 1 > 4096)
        return;

    if (!cls.debug.lines) {
        cls.debug.lines = (trDebugLine_t *)Z_MallocInternal(sizeof(trDebugLine_t) * cls.debug.maxLines);
        cls.debug.lineFromServer = (byte *)Z_MallocInternal(cls.debug.maxLines);
        cls.debug.lineDuration = (int *)Z_MallocInternal(cls.debug.maxLines * sizeof(int));
        cls.debug.numLines = 0;
    }

    pLine = &cls.debug.lines[cls.debug.numLines];
    pLine->start[0] = start[0];
    pLine->start[1] = start[1];
    pLine->start[2] = start[2];
    pLine->end[0] = end[0];
    pLine->end[1] = end[1];
    pLine->end[2] = end[2];
    pLine->color[0] = color[0];
    pLine->color[1] = color[1];
    pLine->color[2] = color[2];
    pLine->color[3] = color[3];
    pLine->depthTest = depthTest;
    cls.debug.lineFromServer[cls.debug.numLines] = (byte)fromServer;
    cls.debug.lineDuration[cls.debug.numLines] = duration;
    cls.debug.numLines++;
    if (fromServer)
        cls.debug.fromServer = 1;
}

void CL_RecordServerDebugData(void)
{
    cls.debug.prevFromServer = cls.debug.fromServer;
    cls.debug.fromServer = 0;
}

void CL_FlushDebugData(qboolean fromServer)
{
    int i;

    if (!cls.rendererStarted)
        return;

    if (cls.debug.strings) {
        i = 0;
        while (i < cls.debug.numStrings) {
            if (cls.debug.stringFromServer[i] == fromServer) {
                cls.debug.stringDuration[i]--;
                if (cls.debug.stringDuration[i] <= 0) {
                    cls.debug.numStrings--;
                    cls.debug.stringFromServer[i] = cls.debug.stringFromServer[cls.debug.numStrings];
                    cls.debug.stringDuration[i] = cls.debug.stringDuration[cls.debug.numStrings];
                    cls.debug.strings[i] = cls.debug.strings[cls.debug.numStrings];
                } else {
                    if (fromServer)
                        cls.debug.fromServer = 1;
                    i++;
                }
            } else {
                i++;
            }
        }
        re.LocateDebugStrings(cls.debug.strings, cls.debug.numStrings, cls.debug.maxStrings);
    }

    if (cls.debug.lines) {
        i = 0;
        while (i < cls.debug.numLines) {
            if (cls.debug.lineFromServer[i] == fromServer) {
                cls.debug.lineDuration[i]--;
                if (cls.debug.lineDuration[i] <= 0) {
                    cls.debug.numLines--;
                    cls.debug.lineFromServer[i] = cls.debug.lineFromServer[cls.debug.numLines];
                    cls.debug.lineDuration[i] = cls.debug.lineDuration[cls.debug.numLines];
                    cls.debug.lines[i] = cls.debug.lines[cls.debug.numLines];
                } else {
                    if (fromServer)
                        cls.debug.fromServer = 1;
                    i++;
                }
            } else {
                i++;
            }
        }
        re.LocateDebugLines(cls.debug.lines, cls.debug.numLines, cls.debug.maxLines);
    }
}

qboolean CL_DebugDataExists(void)
{
    return cls.debug.prevFromServer;
}

void CL_UpdateDebugData(void)
{
    if (!cls.rendererStarted)
        return;
    if (cls.debug.strings)
        re.LocateDebugStrings(cls.debug.strings, cls.debug.numStrings, cls.debug.maxStrings);
    if (cls.debug.lines)
        re.LocateDebugLines(cls.debug.lines, cls.debug.numLines, cls.debug.maxLines);
}

void CL_ShutdownDebugData(void)
{
    void (*shutdownDebug)(void);

    if (cls.debug.lines) {
        Z_FreeInternal(cls.debug.lines);
        cls.debug.lines = 0;
    }
    if (cls.debug.lineFromServer) {
        Z_FreeInternal(cls.debug.lineFromServer);
        cls.debug.lineFromServer = 0;
    }
    if (cls.debug.lineDuration) {
        Z_FreeInternal(cls.debug.lineDuration);
        cls.debug.lineDuration = 0;
    }
    if (cls.debug.strings) {
        Z_FreeInternal(cls.debug.strings);
        cls.debug.strings = 0;
    }
    if (cls.debug.stringFromServer) {
        Z_FreeInternal(cls.debug.stringFromServer);
        cls.debug.stringFromServer = 0;
    }
    if (cls.debug.stringDuration) {
        Z_FreeInternal(cls.debug.stringDuration);
        cls.debug.stringDuration = 0;
    }
    memset(&cls.debug, 0, sizeof(cls.debug));

    shutdownDebug = re.ShutdownDebug;
    if (shutdownDebug)
        shutdownDebug();
}

qboolean CL_IsGpuFenceFinished(void)
{
    return re.IsGpuFenceFinished();
}

void CL_SyncGpu(void)
{
    unsigned __int64 start, now;
    int limit, elapsed;

    start = Sys_Rdtsc();
    limit = re.GpuSyncDelay();
    if (re.IsGpuFenceFinished())
        return;
    do {
        now = Sys_Rdtsc();
        elapsed = (int)now - (int)start;
        if (elapsed < 0 || elapsed >= limit)
            break;
        Sleep(1);
    } while (!re.IsGpuFenceFinished());
}

int CL_GpuSyncDelay(void)
{
    return re.GpuSyncDelay();
}

void CL_IgnorePrecacheErrors(void)
{
    re.SetIgnorePrecacheErrors(1);
}

int CL_TextWidth(const char *text, int maxChars, Font_s *font)
{
    return re.TextWidth(text, maxChars, font);
}

int CL_TextHeight(Font_s *font)
{
    return re.TextHeight(font);
}

float CL_NormalizedTextScale(Font_s *font, float scale)
{
    return re.NormalizedTextScale(font, scale);
}

void CL_DrawTextPhysical(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const vec_t *color, int style)
{
    re.DrawText(text, maxChars, font, x, y, xScale, yScale, color, style);
}

void CL_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float xScale, float yScale, const vec_t *color, int style)
{
    CalcScreenPlacement(&x, &y, &xScale, &yScale, horzAlign, vertAlign);
    re.DrawText(text, maxChars, font, x, y, xScale, yScale, color, style);
}

void CL_DrawTextPhysicalWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const vec_t *color, int style, int cursorPos, int cursor)
{
    re.DrawTextWithCursor(text, maxChars, font, x, y, xScale, yScale, color, style, cursorPos, cursor);
}

void CL_DrawTextWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float xScale, float yScale, const vec_t *color, int style, int cursorPos, char cursor)
{
    CalcScreenPlacement(&x, &y, &xScale, &yScale, horzAlign, vertAlign);
    re.DrawTextWithCursor(text, maxChars, font, x, y, xScale, yScale, color, style, cursorPos, cursor);
}

Font_s *CL_RegisterFont(const char *fontName, int imageTrack)
{
    return re.RegisterFont(fontName, imageTrack);
}

const char *CL_ParseSunLight(void *params, const char *text)
{
    return re.ParseSunLight(params, text);
}

Material *CL_RegisterMaterialWithFlags(const char *name, int baseImageFlags, int imageTrack)
{
    return re.RegisterMaterial(name, baseImageFlags, imageTrack);
}
