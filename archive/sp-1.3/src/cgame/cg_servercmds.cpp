#include "cg_local.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

extern displayContextDef_t cgDC;
extern const dvar_t *con_typewriter_printspeed;

extern const char *CL_GetConfigString(int index);
extern const char *Info_ValueForKey( const char *s, const char *key );
extern void Dvar_SetFromStringByName(const char *dvarName, const char *value);
extern const char *GetBspExtension(void);
extern "C" int Com_sprintf(char *dest, size_t size, const char *fmt, ...);
extern void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern const char *CG_Argv(int arg);
extern int Cmd_Argc(void);
extern void Cbuf_AddText(const char *text);
extern "C" char *va( const char *format, ... );
extern "C" int I_stricmp(const char *s1, const char *s2);
extern int stricmp(const char *s1, const char *s2);
extern qboolean CL_Popup(const char *menu);
extern void CL_ClosePopup(const char *menuName);
extern int CL_GetServerCommand(int seq);
extern void CL_SetCullDist(float dist);
extern void CL_SetSunLightOverride(const float *sunColor);
extern void CL_ResetSunLightOverride(void);
extern void CL_SwitchFog(int fogIndex, int serverTime, int transitionTime);
extern void CL_SetFog(int fogIndex, float start, float halfDist, int r, int g, int b, float density);
extern void SND_DeactivateChannelVolumes(int prio, int fadeTime);
extern void SND_SetChannelVolumes(int prio, const float *volumes, int fadeTime);
extern void SND_DeactivateEnvironmentEffects(int prio, int fadeTime);
extern void SND_SetEnvironmentEffects(int priority, const char *roomstring, float drylevel, float wetlevel, int fademsec);
extern void SND_SetPauseSettings(const byte *pauseSettings);
extern void SND_PlayMusicAlias(const snd_alias_t *pAlias, snd_alias_system_t system);
extern void SND_StopMusic(int fadetime);
extern void SND_FadeAllSounds(float volume, int fadetime);
extern void SND_StopSounds(snd_stopsounds_arg_t mode);
extern snd_alias_t *CL_PickSoundAlias(const char *aliasname);
extern int Load_ScriptMenu(const char *name, int flags);
extern Material *CL_RegisterMaterialNoMip(const char *name, int imageTrack);
extern struct XModel *CL_RegisterModel(const char *name);
extern EffectTemplate *FX_RegisterEffect(const char *fileName);
extern void FX_FreeActive(void);
extern const char *SEH_LocalizeTextMessage(const char *msg, const char *context, msgLocErrType_t errType);
extern menuDef_t *Menus_FindByName(displayContextDef_t *dc, const char *name);
extern void Window_AddDynamicFlags(Window *w, const int newFlags);
extern void CG_InitLocalEntities(void);
extern void CG_InitMarkPolys(void);
extern void CG_StartAmbient(void);
extern void CG_GameMessage(const char *msg, int flags);
extern void CG_BoldGameMessage(const char *msg, int flags);
extern int CG_PlayClientSoundAliasByName(const char *aliasname);
extern void CG_SetEquippedOffHand(int offHandIndex);
extern void CG_SelectWeaponIndex(int weaponIndex);
extern void CG_RegisterItems(void);
extern void CG_NorthDirectionChanged(void);
extern qboolean CG_LoadShellShockDvars(const char *name);
extern void CG_SetShellShockParmsFromDvars(shellshock_parms_t *parms);
extern void CG_ParseObjectiveChange(int num);
extern void CG_CenterPrint(const char *str, int charWidth);
extern void CG_Blur(int time, float endBlur, BlurTime timeType, BlurPriority priority);
extern void CG_ClearBlur(void);
extern void CG_AlterTimescale(int time, float startScale, float endScale);
extern void CG_Fade(int r, int g, int b, int a, int time, int duration);

#ifdef __cplusplus
extern "C" {
#endif
extern LegacyHacks *legacyHacks;
#ifdef __cplusplus
}
#endif

void CG_CloseScriptMenu(void);

void CG_ParseServerinfo(void)
{
    const char *info;
    const char *mapname;

    info = CL_GetConfigString(0);
    cgs->maxclients = 1;
    mapname = Info_ValueForKey(info, "mapname");
    Com_sprintf(cgs->mapname, 0x40, "maps/%s.%s", mapname, GetBspExtension());
}

static void CG_ParseCullDist(void)
{
    CL_SetCullDist((float)atof(CL_GetConfigString(8)));
}

void CG_ParseSunLight(void)
{
    const char *info;
    vec3_t sunColor;

    info = CL_GetConfigString(9);
    if (!*info) {
        CL_ResetSunLightOverride();
    } else {
        sscanf(info, "%g %g %g", &sunColor[0], &sunColor[1], &sunColor[2]);
        CL_SetSunLightOverride(sunColor);
    }
}

void CG_ParseFog(void)
{
    const char *token;
    float start;
    float halfDist;
    float density;
    int r, g, b;
    int transitionTime;

    start = (float)atof(CG_Argv(1));

    token = CG_Argv(2);
    if (*token) {
        halfDist = (float)atof(token);
        density = (float)atof(CG_Argv(3));
        r = I_fround((float)atof(CG_Argv(4)) * 255.0f);
        g = I_fround((float)atof(CG_Argv(5)) * 255.0f);
        b = I_fround((float)atof(CG_Argv(6)) * 255.0f);
        transitionTime = atoi(CG_Argv(7));

        CL_SetFog(1, start, halfDist, r, g, b, density);
        CL_SwitchFog(1, cg->time, transitionTime);
    } else {
        CL_SwitchFog(0, cg->time, (int)start);
    }
}

void CG_PrecacheScriptMenu(int iConfigNum)
{
    const char *pszConfigString;

    pszConfigString = CL_GetConfigString(iConfigNum);
    if (!*pszConfigString)
        return;
    if (!Load_ScriptMenu(pszConfigString, 7))
        Com_Error(ERR_DROP, "\x15" "Could not load script menu file '%s'\n", pszConfigString);
}

static void CG_RegisterServerMaterial(int num)
{
    const char *str;

    str = CL_GetConfigString(num);
    if (*str)
        CL_RegisterMaterialNoMip(str, 7);
}

void CG_RegisterServerMaterials(void)
{
    int i;

    for (i = 0x6ee; i < 0x76d; i++)
        CG_RegisterServerMaterial(i);
}

void CG_ConfigStringModifiedInternal(int num)
{
    const char *str;

    str = CL_GetConfigString(num);

    if (num == 7) {
        CG_RegisterItems();
    } else if (num == 3) {
        CG_StartAmbient();
    } else if (num == 0) {
        CG_ParseServerinfo();
    } else if (num == 8) {
        CG_ParseCullDist();
    } else if (num == 9) {
        CG_ParseSunLight();
    } else if (num >= 0x1d && num < 0x11d) {
        CL_RegisterModel(str);
    } else if (num >= 0x31d && num < 0x35d) {
        cgs->fxs[num - 0x31d] = FX_RegisterEffect(str);
    } else if (num >= 0x45d && num < 0x46d) {
        if (*str && CG_LoadShellShockDvars(str))
            CG_SetShellShockParmsFromDvars(&cgs->shellshockParms[num - 0x45d]);
    } else if (num >= 0xd && num < 0x1d) {
        CG_ParseObjectiveChange(num);
    } else if (num >= 0x6ed && num < 0x76d) {
        CG_RegisterServerMaterial(num);
    } else if (num == 10) {
        CG_NorthDirectionChanged();
    }
}

static void CG_ConfigStringModified(void)
{
    CG_ConfigStringModifiedInternal(atoi(CG_Argv(1)));
}

void CG_MapInit(qboolean restart)
{
    int i;

    memset(cg, 0, sizeof(*cg));
    memset(cg_entities, 0, 2048 * sizeof(centity_t));

    cg->loaded = restart;
    cg->lastHealthLerpDelay = 1;

    CG_InitLocalEntities();
    CG_InitMarkPolys();

    CL_SwitchFog(0, cg->time, 0);

    for (i = 0xd; i < 0x1d; i++)
        CG_ParseObjectiveChange(i);

    CG_ParseCullDist();
    CG_NorthDirectionChanged();

    SND_StopSounds((snd_stopsounds_arg_t)0);
    CG_StartAmbient();
    FX_FreeActive();

    legacyHacks->ui_scriptMenuAllowResponse = 0;
    CG_CloseScriptMenu();
    legacyHacks->ui_scriptMenuAllowResponse = 1;

    cg->landTime = -1;
    cg->stepTime = -1;
    cg->holdBreathTime = -1;
    cg->holdBreathInTime = 0;
    cg->holdBreathDelay = 0;
    cg->vehicleInitView = 1;
    cg->holdBreathFrac = 0;
}

static void CG_OpenScriptMenu(void)
{
    int menuIndex;
    const char *pszMenu;
    bool noMouseControl;

    menuIndex = atoi(CG_Argv(1));

    if (menuIndex < 0 || menuIndex >= 32) {
        Com_Printf("Server tried to open a bad script menu index: %i\n", menuIndex);
        Cbuf_AddText(va("cmd mr %i bad\n", menuIndex));
        return;
    }

    pszMenu = CL_GetConfigString(menuIndex + 0x4ad);
    if (!*pszMenu) {
        Com_Printf("Server tried to open a non-loaded script menu index: %i\n", menuIndex);
        Cbuf_AddText(va("cmd mr %i bad\n", menuIndex));
        return;
    }

    noMouseControl = true;
    if (Cmd_Argc() <= 2 || !CG_Argv(2) || !*CG_Argv(2))
        noMouseControl = false;

    strcpy(legacyHacks->ui_newScriptMenu, pszMenu);
    legacyHacks->ui_newScriptMenuIndex = menuIndex;

    if (!CL_Popup(noMouseControl ? "UIMENU_SCRIPT_POPUP_NO_MOUSE" : "UIMENU_SCRIPT_POPUP")) {
        legacyHacks->ui_newScriptMenu[0] = 0;
        legacyHacks->ui_newScriptMenuIndex = -1;
        if (legacyHacks->ui_waitingScriptMenu[0]) {
            if (!I_stricmp(pszMenu, legacyHacks->ui_waitingScriptMenu))
                return;
            Cbuf_AddText(va("cmd mr %i noop\n", legacyHacks->ui_waitingScriptMenuIndex));
        }
        strcpy(legacyHacks->ui_waitingScriptMenu, pszMenu);
        legacyHacks->ui_waitingScriptMenuIndex = menuIndex;
        legacyHacks->ui_waitingScriptMenuNoMouse = noMouseControl;
    }
}

void CG_CheckOpenWaitingScriptMenu(void)
{
    if (!legacyHacks->ui_waitingScriptMenu[0])
        return;

    strcpy(legacyHacks->ui_newScriptMenu, legacyHacks->ui_waitingScriptMenu);
    legacyHacks->ui_newScriptMenuIndex = legacyHacks->ui_waitingScriptMenuIndex;

    if (CL_Popup(legacyHacks->ui_waitingScriptMenuNoMouse ? "UIMENU_SCRIPT_POPUP_NO_MOUSE" : "UIMENU_SCRIPT_POPUP")) {
        legacyHacks->ui_waitingScriptMenu[0] = 0;
        legacyHacks->ui_waitingScriptMenuIndex = -1;
        legacyHacks->ui_waitingScriptMenuNoMouse = 0;
    } else {
        legacyHacks->ui_newScriptMenu[0] = 0;
        legacyHacks->ui_newScriptMenuIndex = -1;
    }
}

void CG_CloseScriptMenu(void)
{
    CL_ClosePopup("UIMENU_SCRIPT_POPUP");
    CL_ClosePopup("UIMENU_SCRIPT_POPUP_NO_MOUSE");

    legacyHacks->ui_scriptMenu[0] = 0;
    legacyHacks->ui_scriptMenuIndex = -1;
    legacyHacks->ui_newScriptMenu[0] = 0;
    legacyHacks->ui_newScriptMenuIndex = -1;
    legacyHacks->ui_waitingScriptMenu[0] = 0;
    legacyHacks->ui_waitingScriptMenuIndex = -1;
    legacyHacks->ui_waitingScriptMenuNoMouse = 0;
}

void CG_MenuShowNotify(int menuToShow)
{
    menuDef_t *menu;

    if ((unsigned int)menuToShow > 5) {
        return;
    }

    switch (menuToShow) {
    case 0:
        if (cg->healthFadeTime >= cg->time) {
            return;
        }
        cg->healthFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "Health");
        break;
    case 1:
        CG_MenuShowNotify(4);
        if (cg->ammoFadeTime >= cg->time) {
            return;
        }
        cg->ammoFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "weaponinfo");
        break;
    case 2:
        if (cg->compassFadeTime >= cg->time) {
            return;
        }
        cg->compassFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "Compass");
        break;
    case 3:
        if (cg->stanceFadeTime >= cg->time) {
            return;
        }
        cg->stanceFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "stance");
        break;
    case 4:
        if (cg->offhandFadeTime >= cg->time) {
            return;
        }
        cg->offhandFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "offhandinfo");
        break;
    case 5:
        if (cg->scoreFadeTime >= cg->time) {
            return;
        }
        cg->scoreFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "objectiveinfo");
        break;
    default:
        return;
    }

    if (menu != NULL) {
        Window_AddDynamicFlags((Window *)menu, 4);
    }
}

void CG_HudMenuShowAllTimed(void)
{
    menuDef_t *menu;

    if (cg->healthFadeTime < cg->time) {
        cg->healthFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "Health");
        if (menu)
            Window_AddDynamicFlags((Window *)menu, 4);
    }
    if (cg->ammoFadeTime < cg->time) {
        cg->ammoFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "weaponinfo");
        if (menu)
            Window_AddDynamicFlags((Window *)menu, 4);
    }
    if (cg->compassFadeTime < cg->time) {
        cg->compassFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "Compass");
        if (menu)
            Window_AddDynamicFlags((Window *)menu, 4);
    }
    if (cg->stanceFadeTime < cg->time) {
        cg->stanceFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "stance");
        if (menu)
            Window_AddDynamicFlags((Window *)menu, 4);
    }
    if (cg->offhandFadeTime < cg->time) {
        cg->offhandFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "offhandinfo");
        if (menu)
            Window_AddDynamicFlags((Window *)menu, 4);
    }
    if (cg->scoreFadeTime < cg->time) {
        cg->scoreFadeTime = cg->time;
        menu = Menus_FindByName(&cgDC, "objectiveinfo");
        if (menu)
            Window_AddDynamicFlags((Window *)menu, 4);
    }
}

static void CG_ReverbCmd(void)
{
    int prio;
    float dryLevel;
    float wetLevel;
    float fadeSeconds;
    const char *roomstring;
    int fadeTime;

    if (Cmd_Argc() != 6) {
        Com_Printf("ERROR: CG_ReverbCmd called with %i args (should be 6)\n", Cmd_Argc());
        return;
    }

    prio = atoi(CG_Argv(1));
    dryLevel = (float)atof(CG_Argv(3));
    wetLevel = (float)atof(CG_Argv(4));
    fadeSeconds = (float)atof(CG_Argv(5));
    roomstring = CG_Argv(2);
    fadeTime = I_fround(fadeSeconds * 1000.0f);

    SND_SetEnvironmentEffects(prio, roomstring, dryLevel, wetLevel, I_max(0, fadeTime));
}

static void CG_DeactivateReverbCmd(void)
{
    int prio;
    int fadeTime;

    if (Cmd_Argc() != 3) {
        Com_Printf("ERROR: CG_DeactivateReverbCmd called with %i args (should be 3)\n", Cmd_Argc());
        return;
    }

    prio = atoi(CG_Argv(1));
    fadeTime = I_fround((float)atof(CG_Argv(2)) * 1000.0f);

    SND_DeactivateEnvironmentEffects(prio, I_max(0, fadeTime));
}

static void CG_SetChannelVolCmd(void)
{
    int prio;
    int shockIndex;
    int fadeTime;

    if (Cmd_Argc() != 4) {
        Com_Printf("ERROR: CG_SetChannelVolCmd called with %i args (should be 4)\n", Cmd_Argc());
        return;
    }

    prio = atoi(CG_Argv(1));
    shockIndex = atoi(CG_Argv(2));
    fadeTime = I_fround((float)atof(CG_Argv(3)) * 1000.0f);

    SND_SetChannelVolumes(prio, cgs->shellshockParms[shockIndex].sound.channelvolume, I_max(0, fadeTime));
}

static void CG_DeactivateChannelVolCmd(void)
{
    int prio;
    int fadeTime;

    if (Cmd_Argc() != 3) {
        Com_Printf("ERROR: CG_DeactivateChannelVolCmd called with %i args (should be 3)\n", Cmd_Argc());
        return;
    }

    prio = atoi(CG_Argv(1));
    fadeTime = I_fround((float)atof(CG_Argv(2)) * 1000.0f);

    SND_DeactivateChannelVolumes(prio, I_max(0, fadeTime));
}

static void CG_LocalSoundCmd(void)
{
    int soundIndex;

    if (Cmd_Argc() != 2) {
        Com_Printf("ERROR: CG_LocalSound called with %i args (should be 2)\n", Cmd_Argc());
        return;
    }

    soundIndex = atoi(CG_Argv(1));
    if (soundIndex > 0 && soundIndex <= 0x200) {
        CG_PlayClientSoundAliasByName(CL_GetConfigString(soundIndex + 0x11d));
        return;
    }

    Com_Printf("ERROR: CG_LocalSound called with index %i (should be in range[1,%i])\n", soundIndex, 0x200);
}

// The original names of the next functions are unknown.
void CG_GameSaveStart(void)
{
    cg->isSaving = 1;
}

static void CG_ReachedCheckpoint(void)
{
    cg->isSaving = 0;
    CG_GameMessage(va("^7%s", SEH_LocalizeTextMessage("EXE_GAMESAVED", "game message", LOCMSG_SAFE)), 0);
}

void CG_GameSaveFailed(void)
{
    cg->isSaving = 0;
}

static void CG_BlurServerCommand(void)
{
    int time;
    float endBlur;
    int timeType;
    int priority;

    time = atoi(CG_Argv(1));
    endBlur = (float)atof(CG_Argv(2));
    timeType = atoi(CG_Argv(3));
    priority = atoi(CG_Argv(4));

    CG_Blur(time, endBlur, (BlurTime)timeType, (BlurPriority)priority);
}

static void CG_SlowServerCommand(void)
{
    int time;
    float startScale;
    float endScale;

    time = atoi(CG_Argv(1));
    startScale = (float)atof(CG_Argv(2));
    endScale = (float)atof(CG_Argv(3));

    CG_AlterTimescale(time, startScale, endScale);
}

static void CG_SetClientDvarFromServer(const char *dvarname, const char *value)
{
    if (!stricmp(dvarname, "cg_drawHud"))
        Dvar_SetFromStringByName("cg_drawHud", value);
    else
        Com_Error(ERR_DROP, "\x15" "\"%s\" is not a valid dvar to set using setclientdvar", dvarname);
}

void CG_ServerCommand(void)
{
    const char *cmd;
    byte pauseSettings[11];

    cmd = CG_Argv(0);
    if (!*cmd)
        return;

    if (!strcmp(cmd, "sw")) {
        CG_SelectWeaponIndex(atoi(CG_Argv(1)));
        return;
    }
    if (!strcmp(cmd, "cp")) {
        CG_CenterPrint(CG_Argv(1), 8);
        return;
    }
    if (!strcmp(cmd, "cs")) {
        CG_ConfigStringModified();
        return;
    }
    if (!strcmp(cmd, "print")) {
        Com_Printf("%s\n", SEH_LocalizeTextMessage(CG_Argv(1), "server print", LOCMSG_SAFE));
        return;
    }
    if (!strcmp(cmd, "gm")) {
        CG_GameMessage(SEH_LocalizeTextMessage(CG_Argv(1), "game message", LOCMSG_SAFE), 0);
        return;
    }
    if (!strcmp(cmd, "gmb")) {
        CG_BoldGameMessage(SEH_LocalizeTextMessage(CG_Argv(1), "bold game message", LOCMSG_SAFE), 0);
        return;
    }
    if (!strcmp(cmd, "obj_update")) {
        if (con_typewriter_printspeed->current.integer)
            CG_GameMessage(va("^2%s", SEH_LocalizeTextMessage(CG_Argv(1), "game message", LOCMSG_SAFE)), 1);
        else
            CG_GameMessage(va("^2%s", SEH_LocalizeTextMessage(CG_Argv(1), "game message", LOCMSG_SAFE)), 0);
        return;
    }
    if (!strcmp(cmd, "obj_complete")) {
        if (con_typewriter_printspeed->current.integer)
            CG_GameMessage(va("^2%s", SEH_LocalizeTextMessage(CG_Argv(1), "game message", LOCMSG_SAFE)), 1);
        else
            CG_GameMessage(va("^2%s", SEH_LocalizeTextMessage(CG_Argv(1), "game message", LOCMSG_SAFE)), 0);
        return;
    }
    if (!strcmp(cmd, "opendeadscreen")) {
        cg->deadquoteStartTime = cg->time;
        return;
    }
    if (!strcmp(cmd, "closedeadscreen")) {
        cg->deadquoteStartTime = 0;
        return;
    }
    if (!strcmp(cmd, "openvictoryscreen")) {
        memset(pauseSettings, 1, sizeof(pauseSettings));
        pauseSettings[2] = 0;
        pauseSettings[8] = 0;
        SND_SetPauseSettings(pauseSettings);
        SND_DeactivateChannelVolumes(1, 0);
        CL_Popup("victoryscreen");
        return;
    }
    if (!strcmp(cmd, "gamesavestart")) {
        CG_GameSaveStart();
        return;
    }
    if (!strcmp(cmd, "gamesaved")) {
        CG_ReachedCheckpoint();
        return;
    }
    if (!strcmp(cmd, "gamesavefailed")) {
        CG_GameSaveFailed();
        return;
    }
    if (!strcmp(cmd, "mu_play")) {
        SND_PlayMusicAlias(CL_PickSoundAlias(CG_Argv(1)), SASYS_CGAME);
        return;
    }
    if (!strcmp(cmd, "mu_stop")) {
        SND_StopMusic(atoi(CG_Argv(1)));
        return;
    }
    // this string is tested twice in the original
    if (!strcmp(cmd, "snd_fade")) {
        SND_FadeAllSounds((float)atof(CG_Argv(1)), atoi(CG_Argv(2)));
        return;
    }
    if (!strcmp(cmd, "snd_fade")) {
        SND_FadeAllSounds((float)atof(CG_Argv(1)), atoi(CG_Argv(2)));
        return;
    }
    if (!strcmp(cmd, "scr_blur")) {
        CG_BlurServerCommand();
        return;
    }
    if (!strcmp(cmd, "clear_blur")) {
        CG_ClearBlur();
        return;
    }
    if (!strcmp(cmd, "scr_fade")) {
        CG_Fade(0, 0, 0, (int)((float)atof(CG_Argv(1)) * 255.0f), atoi(CG_Argv(2)), atoi(CG_Argv(3)));
        return;
    }
    if (!strcmp(cmd, "time_slow")) {
        CG_SlowServerCommand();
        return;
    }
    if (!strcmp(cmd, "reverb")) {
        CG_ReverbCmd();
        return;
    }
    if (!strcmp(cmd, "deactivatereverb")) {
        CG_DeactivateReverbCmd();
        return;
    }
    if (!strcmp(cmd, "setchannelvol")) {
        CG_SetChannelVolCmd();
        return;
    }
    if (!strcmp(cmd, "deactivatechannelvol")) {
        CG_DeactivateChannelVolCmd();
        return;
    }
    if (!strcmp(cmd, "fog")) {
        CG_ParseFog();
        return;
    }
    if (!strcmp(cmd, "ls")) {
        CG_LocalSoundCmd();
        return;
    }
    if (!strcmp(cmd, "popupopen")) {
        CG_OpenScriptMenu();
        return;
    }
    if (!strcmp(cmd, "popupclose")) {
        CG_CloseScriptMenu();
        return;
    }
    if (!strcmp(cmd, "menu_show_notify")) {
        CG_MenuShowNotify(atoi(CG_Argv(1)));
        return;
    }
    if (!strcmp(cmd, "offhand")) {
        CG_SetEquippedOffHand(atoi(CG_Argv(1)));
        return;
    }
    if (!strcmp(cmd, "setclientdvar")) {
        CG_SetClientDvarFromServer(CG_Argv(1), CG_Argv(2));
        return;
    }

    Com_Printf("Unknown client game command: %s\n", cmd);
}

void CG_ExecuteNewServerCommands(int latestSequence)
{
    while (cg->serverCommandSequence < latestSequence) {
        cg->serverCommandSequence++;
        if (CL_GetServerCommand(cg->serverCommandSequence))
            CG_ServerCommand();
    }
}
