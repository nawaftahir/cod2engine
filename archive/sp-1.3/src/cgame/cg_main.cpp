#include "cg_local.h"
#include <float.h>

const dvar_t *cg_drawGun;
const dvar_t *cg_cursorHints;
const dvar_t *cg_hintFadeTime;
const dvar_t *cg_fov;
dvar_t *cg_viewsize;
const dvar_t *cg_viewVehicleInfluence;
const dvar_t *cg_draw2D;
const dvar_t *cg_drawHUD;
const dvar_t *cg_drawHealth;
const dvar_t *cg_drawBreathHint;
const dvar_t *cg_drawMantleHint;
const dvar_t *cg_drawFPS;
const dvar_t *cg_drawSoundOverlay;
const dvar_t *cg_drawScriptUsage;
const dvar_t *cg_drawMaterial;
const dvar_t *cg_drawCrosshair;
const dvar_t *cg_drawTurretCrosshair;
const dvar_t *cg_hudCompassSize;
const dvar_t *cg_hudCompassMaxRange;
const dvar_t *cg_hudCompassMinRange;
const dvar_t *cg_hudCompassMinRadius;
const dvar_t *cg_hudCompassSpringyPointers;
const dvar_t *cg_hudCompassSoundPingFadeTime;
const dvar_t *cg_hudObjectiveMinHeight;
const dvar_t *cg_hudObjectiveMaxRange;
const dvar_t *cg_hudObjectiveMinAlpha;
const dvar_t *cg_hudObjectiveNumRings;
const dvar_t *cg_hudObjectiveRingTime;
const dvar_t *cg_hudObjectiveRingSize;
const dvar_t *cg_hudStanceFlash;
const dvar_t *cg_hudStanceHintPrints;
const dvar_t *cg_hudDamageIconWidth;
const dvar_t *cg_hudDamageIconHeight;
const dvar_t *cg_hudDamageIconOffset;
const dvar_t *cg_hudDamageIconTime;
const dvar_t *cg_hudDamageIconInScope;
const dvar_t *cg_hudGrenadeIconMaxRange;
const dvar_t *cg_hudGrenadeIconMaxHeight;
const dvar_t *cg_hudGrenadeIconInScope;
const dvar_t *cg_hudGrenadeIconOffset;
const dvar_t *cg_hudGrenadeIconHeight;
const dvar_t *cg_hudGrenadeIconWidth;
const dvar_t *cg_hudGrenadePointerHeight;
const dvar_t *cg_hudGrenadePointerWidth;
const dvar_t *cg_hudGrenadePointerPivot;
const dvar_t *cg_hudGrenadePointerPulseFreq;
const dvar_t *cg_hudGrenadePointerPulseMax;
const dvar_t *cg_hudGrenadePointerPulseMin;
const dvar_t *cg_weaponCycleDelay;
const dvar_t *cg_crosshairAlpha;
const dvar_t *cg_crosshairAlphaMin;
const dvar_t *cg_crosshairDynamic;
const dvar_t *cg_crosshairEnemyColor;
const dvar_t *cg_brass;
// Unused; original name unknown.
int marker_cg_main, cgUnref109[7], cgUnref175;
const dvar_t *cg_marks;
const dvar_t *cg_marksLimit;
const dvar_t *cg_gun_x;
const dvar_t *cg_gun_y;
const dvar_t *cg_gun_z;
const dvar_t *cg_gun_move_f;
const dvar_t *cg_gun_move_r;
const dvar_t *cg_gun_move_u;
const dvar_t *cg_gun_ofs_f;
const dvar_t *cg_gun_ofs_r;
const dvar_t *cg_gun_ofs_u;
const dvar_t *cg_gun_rot_p;
const dvar_t *cg_gun_rot_y;
const dvar_t *cg_gun_rot_r;
const dvar_t *cg_gun_move_rate;
const dvar_t *cg_gun_move_minspeed;
const dvar_t *cg_gun_rot_rate;
const dvar_t *cg_gun_rot_minspeed;
const dvar_t *cg_centertime;
const dvar_t *cg_bobWeaponAmplitude;
const dvar_t *cg_bobWeaponRollAmplitude;
const dvar_t *cg_bobWeaponMax;
const dvar_t *cg_bobWeaponLag;
const dvar_t *cg_viewKickScale;
const dvar_t *cg_viewKickMax;
const dvar_t *cg_debugEvents;
const dvar_t *cg_errorDecay;
const dvar_t *cg_nopredict;
const dvar_t *cg_showmiss;
const dvar_t *cg_footsteps;
const dvar_t *cg_tracerChance;
const dvar_t *cg_tracerWidth;
const dvar_t *cg_tracerSpeed;
const dvar_t *cg_tracerLength;
const dvar_t *cg_tracerScale;
const dvar_t *cg_tracerScaleMinDist;
const dvar_t *cg_tracerScaleDistRange;
const dvar_t *cg_paused;
const dvar_t *cg_drawpaused;
const dvar_t *cg_objectiveListWrapCountStandard;
const dvar_t *cg_objectiveListWrapCountWidescreen;
const dvar_t *cg_dumpAnims;
const dvar_t *cg_developer;
const dvar_t *cg_minicon;
const dvar_t *cg_subtitles;
const dvar_t *cg_subtitleMinTime;
const dvar_t *cg_subtitleWidthStandard;
const dvar_t *cg_subtitleWidthWidescreen;
const dvar_t *cg_subtitlePosX;
const dvar_t *cg_subtitlePosY;
const dvar_t *cg_subtitleCharHeight;
const dvar_t *cg_gameMessageWidth;
const dvar_t *cg_gameBoldMessageWidth;
const dvar_t *cg_shock_screenBlendTime;
const dvar_t *cg_shock_screenBlendFadeTime;
const dvar_t *cg_shock_viewKickPeriod;
const dvar_t *cg_shock_viewKickRadius;
const dvar_t *cg_shock_viewKickFadeTime;
const dvar_t *cg_shock_sound;
const dvar_t *cg_shock_soundFadeInTime;
const dvar_t *cg_shock_soundFadeOutTime;
const dvar_t *cg_shock_soundLoopFadeTime;
const dvar_t *cg_shock_soundLoopEndDelay;
const dvar_t *cg_shock_soundRoomType;
const dvar_t *cg_shock_soundDryLevel;
const dvar_t *cg_shock_soundWetLevel;
const dvar_t *cg_shock_soundModEndDelay;
const dvar_t *cg_shock_volume_auto;
const dvar_t *cg_shock_volume_auto2d;
const dvar_t *cg_shock_volume_menu;
const dvar_t *cg_shock_volume_weapon;
const dvar_t *cg_shock_volume_voice;
const dvar_t *cg_shock_volume_item;
const dvar_t *cg_shock_volume_body;
const dvar_t *cg_shock_volume_local;
const dvar_t *cg_shock_volume_music;
const dvar_t *cg_shock_volume_announcer;
const dvar_t *cg_shock_volume_shellshock;
const dvar_t *cg_shock_mouse;
const dvar_t *cg_shock_mouse_maxpitchspeed;
const dvar_t *cg_shock_mouse_maxyawspeed;
const dvar_t *cg_shock_mouse_sensitivityscale;
const dvar_t *cg_shock_mouse_fadeTime;
const dvar_t *cg_blood;
const dvar_t *cg_small_dev_string_fontscale;
const dvar_t *cg_invalidCmdHintDuration;
const dvar_t *cg_invalidCmdHintBlinkInterval;

displayContextDef_t cgDC;
static ALIGNED(128) cgs_t cgsArray[1];
static ALIGNED(128) cg_t cgArray[1];
static ALIGNED(128) centity_t cg_entitiesArray[1][2048];
ALIGNED(128) weaponInfo_t cg_weaponsArray[128];
static ALIGNED(128) itemInfo_t cg_itemsArray[256];

cg_t * const cg = &cgArray[0];
cgs_t * const cgs = &cgsArray[0];
centity_t * const cg_entities = cg_entitiesArray[0];
extern weaponInfo_t * const cg_weapons;
weaponInfo_t * const cg_weapons = cg_weaponsArray;
extern itemInfo_t * const cg_items;
itemInfo_t * const cg_items = cg_itemsArray;

#define CG_MAX_ITEMS 256
#define CG_MAX_WEAPONS 128

static const char *cg_soundRoomTypes[27] = {
    "generic",
    "paddedcell",
    "room",
    "bathroom",
    "livingroom",
    "stoneroom",
    "auditorium",
    "concerthall",
    "cave",
    "arena",
    "hangar",
    "carpetedhallway",
    "hallway",
    "stonecorridor",
    "alley",
    "forest",
    "city",
    "mountains",
    "quarry",
    "plain",
    "parkinglot",
    "sewerpipe",
    "underwater",
    "drugged",
    "dizzy",
    "psychotic",
    NULL,
};

static const char *cg_drawFpsNames[5] = {
    "Off",
    "Simple",
    "Verbose",
    "Time",
    NULL,
};

static const char *cg_drawSoundOverlayStrings[5] = {
    "None",
    "3D",
    "Stream",
    "2D",
    NULL,
};

extern struct XModel *CL_RegisterModel(const char *name);
extern snd_alias_t *CL_PickSoundAlias(const char *aliasname);
extern const char *CL_GetConfigString(int index);
extern void CL_SubtitlePrint(const char *pszText, int duration, int lineWidth);
extern int atoi(const char *nptr);
extern int sprintf(char *str, const char *format, ...);
extern const char *Info_ValueForKey(const char *s, const char *key);
extern void SND_PlayAmbientAlias(const snd_alias_t *pAlias, int fadetime, snd_alias_system_t system);
extern int SND_PlaySoundAliasAsMaster(const snd_alias_t *pAlias, int entnum, const vec_t *org, int timeshift, snd_alias_system_t system);
extern int SND_PlaySoundAlias(const snd_alias_t *pAlias, int entnum, const vec_t *org, int timeshift, snd_alias_system_t system);
extern snd_alias_t *Com_PickSoundAliasFromList(snd_alias_list_t *aliasList);
extern snd_alias_list_t *Com_FindSoundAlias(const char *name);
extern const char *Com_SurfaceTypeToName(int surfaceType);
extern MenuList *UI_LoadMenus(const char *menuFile, int imageTrack);
extern void UI_AddMenuList(displayContextDef_t *dc, MenuList *menuList);
extern menuDef_t *Menus_FindByName(displayContextDef_t *dc, const char *p);
extern int CG_WeaponDObjHandle(int weaponNum);
extern void Com_SafeClientDObjFree(int handle);
extern void XAnimFreeTree(struct XAnimTree_s *tree, void (*Free)(void *, int));
extern int BG_GetNumWeapons(void);
extern "C" void AxisCopy(const vec3_t in[3], vec3_t out[3]);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern void *memcpy(void *dest, const void *src, unsigned int n);
extern void *memset(void *s, int c, unsigned int n);
extern void CL_TrackStatistics(trStatistics_t *pStats);
extern void SND_FadeAllSounds(float volume, int fadetime);
extern void CL_FreeWeaponInfoMemory(void);
extern void FX_FreeSystem(void);
extern void *Hunk_AllocAlignInternal(int size, int alignment);
extern void *Hunk_AllocLowAlignInternal(int size, int alignment);
extern void CL_ConsolePrint(print_msg_type_t type, const char *txt, int duration, int linewidth, int flags);
extern void SCR_UpdateScreen(void);
extern void Com_Printf(const char *fmt, ...);
extern int FX_InitSystem(bool rendererExists);
extern void FX_CreateDefaultEffect(void);
extern void CG_DrawInformation(void);
extern Material *CL_RegisterMaterial(const char *name, int flags);
extern Material *CL_RegisterMaterialNoMip(const char *name, int imageTrack);
extern void CG_RegisterItems(void);
extern int CM_NumInlineModels(void);
extern GfxBrushModel *CL_RegisterInlineModel(int index);
extern void CL_ModelBounds(GfxBrushModel *model, vec_t *mins, vec_t *maxs);
extern EffectTemplate *FX_RegisterEffect(const char *fileName);
extern void CG_SetShellShockParmsFromDvars(shellshock_parms_t *parms);
extern int CG_LoadShellShockDvars(const char *name);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern FxImpactTable *CG_RegisterImpactEffects(const char *mapname);
extern void Controls_GetConfig(void);
extern int GetKeyBindingLocalizedString(const char *binding, char *buf);
extern const char *UI_SafeTranslateString(const char *key);
extern "C" void AnglesToAxis(const vec3_t angles, vec3_t axis[3]);
extern void Cmd_ArgvBuffer(int arg, char *buffer, int bufferLength);
extern dvar_t *Dvar_RegisterBool(const char *dvarName, bool value, unsigned short flags);
extern dvar_t *Dvar_RegisterString(const char *dvarName, const char *value, unsigned short flags);
extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterEnum(const char *dvarName, const char **valueList, int defaultIndex, unsigned short flags);
extern dvar_t *Dvar_RegisterColor(const char *dvarName, float r, float g, float b, float a, unsigned short flags);
extern dvar_t *Dvar_RegisterVec2(const char *dvarName, float x, float y, float min, float max, unsigned short flags);
extern void CG_OffhandRegisterDvars(void);
extern void BG_RegisterDvars(void);
extern void CG_ParseServerinfo(void);
extern void CG_ParseSunLight(void);
extern void CG_PrecacheScriptMenu(int iConfigNum);
extern void CG_RegisterServerMaterials(void);
extern void CG_MapInit(qboolean restart);
extern Font_s *CL_RegisterFont(const char *fontName, int imageTrack);
extern void CG_AntiBurnInHUD_RegisterDvars(void);
extern void CG_InitConsoleCommands(void);
extern void CL_GetScreenDimensions(int *width, int *height, float *aspect);
extern void Menu_Setup(displayContextDef_t *dc);
extern void LoadWorld(const char *mapname);
extern void CL_LoadSoundAliases(const char *loadspec);
extern void Com_StripExtension(const char *in, char *out);
extern void CL_FinishLoadingModels(void);
extern void CL_SetADS(unsigned char ads);

static void CG_SubtitlePrint(int msec, const snd_alias_t *pAlias);
int CG_PlaySoundAlias(int entitynum, const vec_t *origin, snd_alias_list_t *aliasList);
int CG_PlaySoundAliasByName(int entitynum, const vec_t *origin, const char *aliasname);
void CG_FreeWeapons(void);

static void CG_RegisterDvars(void)
{
    cg_drawGun = Dvar_RegisterBool("cg_drawGun", 1, 0x1080);
    cg_cursorHints = Dvar_RegisterInt("cg_cursorHints", 3, 0, 4, 0x1001);
    cg_hintFadeTime = Dvar_RegisterInt("cg_hintFadeTime", 100, 0, 0x7fffffff, 0x1001);
    cg_fov = Dvar_RegisterFloat("cg_fov", 80.0f, 1.0f, 160.0f, 0x1400);
    cg_viewsize = Dvar_RegisterInt("cg_viewsize", 100, 30, 100, 0x1001);
    cg_viewVehicleInfluence = Dvar_RegisterFloat("cg_viewVehicleInfluence", 1.0f, 0.0f, 1.0f, 0x1480);
    cg_draw2D = Dvar_RegisterBool("cg_draw2D", 1, 0x1000);
    cg_drawHUD = Dvar_RegisterBool("cg_drawHUD", 1, 0x1400);
    cg_drawHealth = Dvar_RegisterBool("cg_drawHealth", 0, 0x1080);
    cg_drawBreathHint = Dvar_RegisterBool("cg_drawBreathHint", 1, 0x1001);
    cg_drawMantleHint = Dvar_RegisterBool("cg_drawMantleHint", 1, 0x1001);
    cg_drawFPS = Dvar_RegisterEnum("cg_drawFPS", cg_drawFpsNames, 0, 0x1001);
    cg_drawSoundOverlay = Dvar_RegisterEnum("cg_drawSoundOverlay", cg_drawSoundOverlayStrings, 0, 0x1000);
    cg_drawScriptUsage = Dvar_RegisterBool("cg_drawScriptUsage", 0, 0x1000);
    cg_drawMaterial = Dvar_RegisterBool("cg_drawMaterial", 0, 0x1080);
    cg_drawTurretCrosshair = Dvar_RegisterBool("cg_drawTurretCrosshair", 1, 0x1001);
    cg_hudCompassSize = Dvar_RegisterFloat("cg_hudCompassSize", 1.0f, 0.0f, FLT_MAX, 0x1001);
    cg_hudCompassMaxRange = Dvar_RegisterFloat("cg_hudCompassMaxRange", 1500.0f, 0.0f, FLT_MAX, 0x1401);
    cg_hudCompassMinRange = Dvar_RegisterFloat("cg_hudCompassMinRange", 0.0f, 0.0f, FLT_MAX, 0x1001);
    cg_hudCompassMinRadius = Dvar_RegisterFloat("cg_hudCompassMinRadius", 0.0f, 0.0f, FLT_MAX, 0x1001);
    cg_hudCompassSpringyPointers = Dvar_RegisterBool("cg_hudCompassSpringyPointers", 0, 0x1001);
    cg_hudCompassSoundPingFadeTime = Dvar_RegisterFloat("cg_hudCompassSoundPingFadeTime", 2.0f, 0.0f, 10.0f, 0x1081);
    cg_hudObjectiveMinHeight = Dvar_RegisterFloat("cg_hudObjectiveMinHeight", -4000.0f, -FLT_MAX, 0.0f, 0x1001);
    cg_hudObjectiveMaxRange = Dvar_RegisterFloat("cg_hudObjectiveMaxRange", 2048.0f, 0.0f, FLT_MAX, 0x1001);
    cg_hudObjectiveMinAlpha = Dvar_RegisterFloat("cg_hudObjectiveMinAlpha", 1.0f, 0.0f, 1.0f, 0x1001);
    cg_hudObjectiveNumRings = Dvar_RegisterInt("cg_hudObjectiveNumRings", 10, 0, 20, 0x1001);
    cg_hudObjectiveRingTime = Dvar_RegisterInt("cg_hudObjectiveRingTime", 10000, 0, 0x7fffffff, 0x1001);
    cg_hudObjectiveRingSize = Dvar_RegisterFloat("cg_hudObjectiveRingSize", 64.0f, 0.0f, FLT_MAX, 0x1001);
    cg_hudStanceFlash = Dvar_RegisterColor("cg_hudStanceFlash", 1.0f, 1.0f, 1.0f, 1.0f, 0x1000);
    cg_hudStanceHintPrints = Dvar_RegisterBool("cg_hudStanceHintPrints", 0, 0x1001);
    cg_hudDamageIconWidth = Dvar_RegisterFloat("cg_hudDamageIconWidth", 128.0f, 0.0f, 512.0f, 0x1001);
    cg_hudDamageIconHeight = Dvar_RegisterFloat("cg_hudDamageIconHeight", 64.0f, 0.0f, 512.0f, 0x1001);
    cg_hudDamageIconOffset = Dvar_RegisterFloat("cg_hudDamageIconOffset", 128.0f, 0.0f, 512.0f, 0x1001);
    cg_hudDamageIconTime = Dvar_RegisterInt("cg_hudDamageIconTime", 2000, 0, 0x7fffffff, 0x1001);
    cg_hudDamageIconInScope = Dvar_RegisterBool("cg_hudDamageIconInScope", 0, 0x1001);
    cg_hudGrenadeIconMaxRange = Dvar_RegisterFloat("cg_hudGrenadeIconMaxRange", 250.0f, 0.0f, 1000.0f, 0x1001);
    cg_hudGrenadeIconMaxHeight = Dvar_RegisterFloat("cg_hudGrenadeIconMaxHeight", 104.0f, 0.0f, 1000.0f, 0x1001);
    cg_hudGrenadeIconInScope = Dvar_RegisterBool("cg_hudGrenadeIconInScope", 0, 0x1001);
    cg_hudGrenadeIconOffset = Dvar_RegisterFloat("cg_hudGrenadeIconOffset", 50.0f, 0.0f, 512.0f, 0x1001);
    cg_hudGrenadeIconHeight = Dvar_RegisterFloat("cg_hudGrenadeIconHeight", 25.0f, 0.0f, 512.0f, 0x1001);
    cg_hudGrenadeIconWidth = Dvar_RegisterFloat("cg_hudGrenadeIconWidth", 25.0f, 0.0f, 512.0f, 0x1001);
    cg_hudGrenadePointerHeight = Dvar_RegisterFloat("cg_hudGrenadePointerHeight", 12.0f, 0.0f, 512.0f, 0x1001);
    cg_hudGrenadePointerWidth = Dvar_RegisterFloat("cg_hudGrenadePointerWidth", 25.0f, 0.0f, 512.0f, 0x1001);
    cg_hudGrenadePointerPivot = Dvar_RegisterVec2("cg_hudGrenadePointerPivot", 12.0f, 27.0f, 0.0f, 512.0f, 0x1001);
    cg_hudGrenadePointerPulseFreq = Dvar_RegisterFloat("cg_hudGrenadePointerPulseFreq", 1.70000005f, 0.100000001f, 50.0f, 0x1000);
    cg_hudGrenadePointerPulseMax = Dvar_RegisterFloat("cg_hudGrenadePointerPulseMax", 1.85000002f, 0.0f, 3.0f, 0x1000);
    cg_hudGrenadePointerPulseMin = Dvar_RegisterFloat("cg_hudGrenadePointerPulseMin", 0.300000012f, -3.0f, 1.0f, 0x1000);
    cg_weaponCycleDelay = Dvar_RegisterInt("cg_weaponCycleDelay", 0, 0, 0x7fffffff, 0x1001);
    cg_crosshairAlpha = Dvar_RegisterFloat("cg_crosshairAlpha", 1.0f, 0.0f, 1.0f, 0x1081);
    cg_crosshairAlphaMin = Dvar_RegisterFloat("cg_crosshairAlphaMin", 0.0f, 0.0f, 1.0f, 0x1081);
    cg_crosshairDynamic = Dvar_RegisterBool("cg_crosshairDynamic", 0, 0x1081);
    cg_crosshairEnemyColor = Dvar_RegisterBool("cg_crosshairEnemyColor", 1, 0x1081);
    cg_brass = Dvar_RegisterBool("cg_brass", 1, 0x1001);
    cg_marks = Dvar_RegisterBool("cg_marks", 1, 0x1001);
    cg_marksLimit = Dvar_RegisterInt("cg_marksLimit", 1024, 0, 1024, 0x1001);
    cg_gun_x = Dvar_RegisterFloat("cg_gun_x", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_y = Dvar_RegisterFloat("cg_gun_y", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_z = Dvar_RegisterFloat("cg_gun_z", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_move_f = Dvar_RegisterFloat("cg_gun_move_f", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_move_r = Dvar_RegisterFloat("cg_gun_move_r", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_move_u = Dvar_RegisterFloat("cg_gun_move_u", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_ofs_f = Dvar_RegisterFloat("cg_gun_ofs_f", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_ofs_r = Dvar_RegisterFloat("cg_gun_ofs_r", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_ofs_u = Dvar_RegisterFloat("cg_gun_ofs_u", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_rot_p = Dvar_RegisterFloat("cg_gun_rot_p", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_rot_y = Dvar_RegisterFloat("cg_gun_rot_y", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_rot_r = Dvar_RegisterFloat("cg_gun_rot_r", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_move_rate = Dvar_RegisterFloat("cg_gun_move_rate", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_move_minspeed = Dvar_RegisterFloat("cg_gun_move_minspeed", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_rot_rate = Dvar_RegisterFloat("cg_gun_rot_rate", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_gun_rot_minspeed = Dvar_RegisterFloat("cg_gun_rot_minspeed", 0.0f, -FLT_MAX, FLT_MAX, 0x1080);
    cg_centertime = Dvar_RegisterFloat("cg_centertime", 3.0f, 0.0f, FLT_MAX, 0x1080);
    cg_bobWeaponAmplitude = Dvar_RegisterFloat("cg_bobWeaponAmplitude", 0.16f, 0.0f, 1.0f, 0x1000);
    cg_bobWeaponRollAmplitude = Dvar_RegisterFloat("cg_bobWeaponRollAmplitude", 1.5f, 0.0f, 90.0f, 0x1000);
    cg_bobWeaponMax = Dvar_RegisterFloat("cg_bobWeaponMax", 10.0f, 0.0f, 36.0f, 0x1000);
    cg_bobWeaponLag = Dvar_RegisterFloat("cg_bobWeaponLag", 0.25f, -1.0f, 1.0f, 0x1000);
    cg_viewKickScale = Dvar_RegisterFloat("cg_viewKickScale", 0.600000024f, 0.0f, 10.0f, 0x1080);
    cg_viewKickMax = Dvar_RegisterFloat("cg_viewKickMax", 90.0f, 0.0f, 90.0f, 0x1080);
    cg_debugEvents = Dvar_RegisterBool("cg_debugevents", 0, 0x1080);
    cg_errorDecay = Dvar_RegisterFloat("cg_errordecay", 100.0f, 0.0f, FLT_MAX, 0x1000);
    cg_nopredict = Dvar_RegisterBool("cg_nopredict", 0, 0x1001);
    cg_showmiss = Dvar_RegisterInt("cg_showmiss", 0, 0, 2, 0x1000);
    cg_footsteps = Dvar_RegisterBool("cg_footsteps", 1, 0x1080);
    cg_tracerChance = Dvar_RegisterFloat("cg_tracerchance", 0.400000006f, 0.0f, 1.0f, 0x1080);
    cg_tracerWidth = Dvar_RegisterFloat("cg_tracerwidth", 0.800000012f, 0.0f, 8.0f, 0x1080);
    cg_tracerSpeed = Dvar_RegisterFloat("cg_tracerSpeed", 5200.0f, 0.0f, FLT_MAX, 0x1080);
    cg_tracerLength = Dvar_RegisterFloat("cg_tracerlength", 300.0f, 0.0f, FLT_MAX, 0x1080);
    cg_tracerScale = Dvar_RegisterFloat("cg_tracerScale", 50.0f, 1.0f, FLT_MAX, 0x1080);
    cg_tracerScaleMinDist = Dvar_RegisterFloat("cg_tracerScaleMinDist", 5000.0f, 0.0f, FLT_MAX, 0x1080);
    cg_tracerScaleDistRange = Dvar_RegisterFloat("cg_tracerScaleDistRange", 25000.0f, 0.0f, FLT_MAX, 0x1080);
    cg_paused = Dvar_RegisterInt("cl_paused", 0, 0, 2, 0x1000);
    cg_drawpaused = Dvar_RegisterBool("cg_drawpaused", 1, 0x1000);
    cg_objectiveListWrapCountStandard = Dvar_RegisterInt("cg_objectiveListWrapCountStandard", 600, 100, 640, 0x1000);
    cg_objectiveListWrapCountWidescreen = Dvar_RegisterInt("cg_objectiveListWrapCountWidescreen", 530, 100, 640, 0x1000);
    cg_dumpAnims = Dvar_RegisterInt("cg_dumpAnims", -1, -1, 0x7ff, 0x1080);
    cg_developer = Dvar_RegisterInt("developer", 0, 0, 2, 0x1000);
    cg_minicon = Dvar_RegisterBool("con_minicon", 0, 0x1001);
    cg_subtitleMinTime = Dvar_RegisterFloat("cg_subtitleMinTime", 3.0f, 0.0f, FLT_MAX, 0x1001);
    cg_subtitleWidthStandard = Dvar_RegisterInt("cg_subtitleWidthStandard", 80, 20, 256, 0x1001);
    cg_subtitleWidthWidescreen = Dvar_RegisterInt("cg_subtitleWidthWidescreen", 80, 20, 256, 0x1001);
    cg_subtitlePosX = Dvar_RegisterInt("cg_subtitlePosX", 120, 0, 640, 0x1001);
    cg_subtitlePosY = Dvar_RegisterInt("cg_subtitlePosY", 400, 0, 480, 0x1001);
    cg_subtitleCharHeight = Dvar_RegisterInt("cg_subtitleCharHeight", 12, 1, 480, 0x1001);
    cg_gameMessageWidth = Dvar_RegisterInt("cg_gameMessageWidth", 70, 20, 256, 0x1001);
    cg_gameBoldMessageWidth = Dvar_RegisterInt("cg_gameBoldMessageWidth", 60, 20, 256, 0x1001);
    cg_shock_screenBlendTime = Dvar_RegisterFloat("cg_shock_screenBlendTime", 0.400000006f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_screenBlendFadeTime = Dvar_RegisterFloat("cg_shock_screenBlendFadeTime", 1.0f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_viewKickPeriod = Dvar_RegisterFloat("cg_shock_viewKickPeriod", 0.75f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_viewKickRadius = Dvar_RegisterFloat("cg_shock_viewKickRadius", 0.0500000007f, 0.0f, 1.0f, 0x1080);
    cg_shock_viewKickFadeTime = Dvar_RegisterFloat("cg_shock_viewKickFadeTime", 3.0f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_sound = Dvar_RegisterBool("cg_shock_sound", 1, 0x1080);
    cg_shock_soundFadeInTime = Dvar_RegisterFloat("cg_shock_soundFadeInTime", 0.25f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_soundFadeOutTime = Dvar_RegisterFloat("cg_shock_soundFadeOutTime", 2.5f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_soundLoopFadeTime = Dvar_RegisterFloat("cg_shock_soundLoopFadeTime", 1.5f, 0.00100000005f, 10.0f, 0x1080);
    cg_shock_soundLoopEndDelay = Dvar_RegisterFloat("cg_shock_soundLoopEndDelay", -3.0f, -10.0f, 10.0f, 0x1080);
    cg_shock_soundRoomType = Dvar_RegisterEnum("cg_shock_soundRoomType", cg_soundRoomTypes, 0, 0x1080);
    cg_shock_soundDryLevel = Dvar_RegisterFloat("cg_shock_soundDryLevel", 1.0f, 0.0f, 1.0f, 0x1080);
    cg_shock_soundWetLevel = Dvar_RegisterFloat("cg_shock_soundWetLevel", 0.5f, 0.0f, 1.0f, 0x1080);
    cg_shock_soundModEndDelay = Dvar_RegisterFloat("cg_shock_soundModEndDelay", 2.0f, -10.0f, 10.0f, 0x1080);
    cg_shock_volume_auto = Dvar_RegisterFloat("cg_shock_volume_auto", 0.100000001f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_auto2d = Dvar_RegisterFloat("cg_shock_volume_auto2d", 0.100000001f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_menu = Dvar_RegisterFloat("cg_shock_volume_menu", 1.0f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_weapon = Dvar_RegisterFloat("cg_shock_volume_weapon", 0.5f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_voice = Dvar_RegisterFloat("cg_shock_volume_voice", 0.200000003f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_item = Dvar_RegisterFloat("cg_shock_volume_item", 0.100000001f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_body = Dvar_RegisterFloat("cg_shock_volume_body", 0.100000001f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_local = Dvar_RegisterFloat("cg_shock_volume_local", 1.0f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_music = Dvar_RegisterFloat("cg_shock_volume_music", 1.0f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_announcer = Dvar_RegisterFloat("cg_shock_volume_announcer", 1.0f, 0.0f, 1.0f, 0x1080);
    cg_shock_volume_shellshock = Dvar_RegisterFloat("cg_shock_volume_shellshock", 1.0f, 0.0f, 1.0f, 0x1080);
    cg_shock_mouse = Dvar_RegisterBool("cg_shock_mouse", 1, 0x1080);
    cg_shock_mouse_maxpitchspeed = Dvar_RegisterFloat("cg_shock_mouse_maxpitchspeed", 90.0f, 0.0f, FLT_MAX, 0x1080);
    cg_shock_mouse_maxyawspeed = Dvar_RegisterFloat("cg_shock_mouse_maxyawspeed", 90.0f, 0.0f, FLT_MAX, 0x1080);
    cg_shock_mouse_sensitivityscale = Dvar_RegisterFloat("cg_shock_mouse_sensitivityscale", 0.5f, 0.0f, 2.0f, 0x1080);
    cg_shock_mouse_fadeTime = Dvar_RegisterFloat("cg_shock_mouse_fadeTime", 2.0f, 0.00100000005f, 10.0f, 0x1080);
    cg_blood = Dvar_RegisterBool("cg_blood", 1, 0x1001);
    cg_small_dev_string_fontscale = Dvar_RegisterFloat("cg_small_dev_string_fontscale", 1.0f, 0.0f, FLT_MAX, 0x1001);
    CG_OffhandRegisterDvars();
    BG_RegisterDvars();
    cg_invalidCmdHintDuration = Dvar_RegisterInt("cg_invalidCmdHintDuration", 1800, 0, 0x7fffffff, 0x1001);
    cg_invalidCmdHintBlinkInterval = Dvar_RegisterInt("cg_invalidCmdHintBlinkInterval", 600, 1, 0x7fffffff, 0x1001);
}

void CG_GetDObjOrientation(int dobjHandle, float (*axis_out)[3])
{
    centity_t *cent;

    if (dobjHandle >= 0 && dobjHandle < 2048) {
        cent = &cg_entities[dobjHandle];
        axis_out[3][0] = cent->lerpOrigin[0];
        axis_out[3][1] = cent->lerpOrigin[1];
        axis_out[3][2] = cent->lerpOrigin[2];
        AnglesToAxis(cent->lerpAngles, axis_out);
    } else if (dobjHandle >= 2048 && dobjHandle - 2048 < 128) {
        axis_out[3][0] = cg->viewModelOrigin[0];
        axis_out[3][1] = cg->viewModelOrigin[1];
        axis_out[3][2] = cg->viewModelOrigin[2];
        AxisCopy(cg->viewModelAxis, axis_out);
    }
}

void CG_GetEntityOrientation(int entnum, vec_t *origin_out, vec3_t *axis_out)
{
    origin_out[0] = cg_entities[entnum].lerpOrigin[0];
    origin_out[1] = cg_entities[entnum].lerpOrigin[1];
    origin_out[2] = cg_entities[entnum].lerpOrigin[2];
    AnglesToAxis(cg_entities[entnum].lerpAngles, axis_out);
}

void CG_SetTime(int serverTime)
{
    cg->time = serverTime;
    cg->oldTime = serverTime;
}

void CG_SetServerCommandSequence(int reliableSent)
{
    cg->serverCommandSequence = reliableSent;
}

int CG_CrosshairPlayer(void)
{
    if (cg->time > cg->crosshairClientTime + 1000)
        return -1;
    return cg->crosshairClientNum;
}

void CG_GameMessage(const char *msg, int flags)
{
    CL_ConsolePrint((print_msg_type_t)1, msg, 0, cg_gameMessageWidth->current.integer, flags);
}

void CG_BoldGameMessage(const char *msg, int flags)
{
    CL_ConsolePrint((print_msg_type_t)2, msg, 0, cg_gameBoldMessageWidth->current.integer, flags);
}

const char *CG_Argv(int arg)
{
    static char buffer[1024];
    Cmd_ArgvBuffer(arg, buffer, 0x400);
    return buffer;
}

static void CG_RegisterSurfaceTypeSounds(const char *aliasBase, snd_alias_list_t **dest)
{
    char aliasName[256];
    int surfaceType;

    for (surfaceType = 0; surfaceType < 23; surfaceType++) {
        sprintf(aliasName, "%s_%s", aliasBase, Com_SurfaceTypeToName(surfaceType));
        dest[surfaceType] = Com_FindSoundAlias(aliasName);
    }
}

static void CG_RegisterSounds(void)
{
    cgs->media.noAmmoSound = Com_FindSoundAlias("player_out_of_ammo");
    cgs->media.landDmgSound = Com_FindSoundAlias("land_damage");

    if (!stricmp(cgs->mapname, "maps/moscow.d3dbsp"))
        CG_RegisterSurfaceTypeSounds("potato_bounce", cgs->media.potatoBounceSound);

    CG_RegisterSurfaceTypeSounds("grenade_bounce", cgs->media.grenadeBounceSound);
    CG_RegisterSurfaceTypeSounds("grenade_explode", cgs->media.grenadeExplodeSound);
    CG_RegisterSurfaceTypeSounds("rocket_explode", cgs->media.rocketExplodeSound);
    CG_RegisterSurfaceTypeSounds("bullet_small", cgs->media.bulletHitSmallSound);
    CG_RegisterSurfaceTypeSounds("bullet_large", cgs->media.bulletHitLargeSound);
    CG_RegisterSurfaceTypeSounds("bullet_ap", cgs->media.bulletHitAPSound);
    CG_RegisterSurfaceTypeSounds("step_run", cgs->media.stepRunSound);
    CG_RegisterSurfaceTypeSounds("step_run_plr", cgs->media.stepRunSoundPlayer);
    CG_RegisterSurfaceTypeSounds("step_walk", cgs->media.stepWalkSound);
    CG_RegisterSurfaceTypeSounds("step_walk_plr", cgs->media.stepWalkSoundPlayer);
    CG_RegisterSurfaceTypeSounds("step_prone", cgs->media.stepProneSound);
    CG_RegisterSurfaceTypeSounds("step_prone_plr", cgs->media.stepProneSoundPlayer);
    CG_RegisterSurfaceTypeSounds("land", cgs->media.landSound);
    CG_RegisterSurfaceTypeSounds("land_plr", cgs->media.landSoundPlayer);

    cgs->media.runningEquipmentSound = Com_FindSoundAlias("gear_rattle_run");
    cgs->media.runningEquipmentSoundPlayer = Com_FindSoundAlias("gear_rattle_plr_run");
    cgs->media.walkingEquipmentSound = Com_FindSoundAlias("gear_rattle_walk");
    cgs->media.walkingEquipmentSoundPlayer = Com_FindSoundAlias("gear_rattle_plr_walk");
    cgs->media.foliageMovement = Com_FindSoundAlias("movement_foliage");
    cgs->media.bulletWhizby = Com_FindSoundAlias("whizby");
    cgs->media.meleeSwingLarge = Com_FindSoundAlias("melee_swing_large");
    cgs->media.meleeSwingSmall = Com_FindSoundAlias("melee_swing_small");
    cgs->media.meleeHit = Com_FindSoundAlias("melee_hit");
    cgs->media.meleeHitOther = Com_FindSoundAlias("melee_hit_other");
    cgs->media.playerHeartBeatSound = Com_FindSoundAlias("weap_sniper_heartbeat");
    cgs->media.playerBreathInSound = Com_FindSoundAlias("weap_sniper_breathin");
    cgs->media.playerBreathOutSound = Com_FindSoundAlias("weap_sniper_breathout");
    cgs->media.playerBreathGaspSound = Com_FindSoundAlias("weap_sniper_breathgasp");
    cgs->media.playerSwapOffhand = Com_FindSoundAlias("weap_offhand_select");
}

static void CG_LoadWorld(void)
{
    int i, j;
    vec3_t mins, maxs;

    LoadWorld(cgs->mapname);
    SCR_UpdateScreen();
    CG_ParseSunLight();
    cgs->numInlineModels = CM_NumInlineModels();

    for (i = 1; i < cgs->numInlineModels; i++) {
        cgs->inlineDrawModel[i] = CL_RegisterInlineModel(i);
        CL_ModelBounds(cgs->inlineDrawModel[i], mins, maxs);

        for (j = 0; j < 3; j++) {
            cgs->inlineModelMidpoints[i][j] = mins[j] + (maxs[j] - mins[j]) * 0.5f;
        }
    }

    SCR_UpdateScreen();
}

static void CG_RegisterGraphics(const char *mapname)
{
    int i;
    const char *str;

    CG_DrawInformation();
    SCR_UpdateScreen();
    Com_Printf("^5---------- Fx System Initialization ---------\n");
    FX_InitSystem(1);
    FX_CreateDefaultEffect();
    Com_Printf("^5----- Fx System Initialization Complete -----\n");
    SCR_UpdateScreen();

    cgs->media.tracerMaterial = CL_RegisterMaterial("gfx/misc/tracer", 6);
    cgs->media.hintMaterials[2] = CL_RegisterMaterial("gfx/icons/hint_usable", 7);
    cgs->media.hintMaterials[3] = CL_RegisterMaterial("hint_health", 7);
    cgs->media.hintMaterials[4] = CL_RegisterMaterial("hint_friendly", 7);
    cgs->media.stanceMaterials[0] = CL_RegisterMaterial("stance_stand", 7);
    cgs->media.stanceMaterials[1] = CL_RegisterMaterial("stance_crouch", 7);
    cgs->media.stanceMaterials[2] = CL_RegisterMaterial("stance_prone", 7);
    cgs->media.stanceMaterials[3] = CL_RegisterMaterial("stance_flash", 7);
    cgs->media.objectiveMaterials[0] = CL_RegisterMaterial("objective", 7);
    cgs->media.objectiveMaterials[1] = CL_RegisterMaterial("objective_ring", 7);
    cgs->media.damageMaterial = CL_RegisterMaterial("hit_direction", 7);
    cgs->media.mantleHint = CL_RegisterMaterial("hint_mantle", 7);
    cgs->media.checkbox_active = CL_RegisterMaterialNoMip("checkbox_active", 7);
    cgs->media.checkbox_current = CL_RegisterMaterialNoMip("checkbox_current", 7);
    cgs->media.checkbox_done = CL_RegisterMaterialNoMip("checkbox_done", 7);
    cgs->media.checkbox_fail = CL_RegisterMaterialNoMip("ui/assets/checkbox_fail", 7);
    cgs->media.objective_backdrop = CL_RegisterMaterialNoMip("menu_screenbg", 7);
    cgs->media.compassping_friendlyfiring = CL_RegisterMaterialNoMip("compassping_friendlyfiring", 7);
    cgs->media.compassping_friendlyyelling = CL_RegisterMaterialNoMip("compassping_friendlyyelling", 7);
    cgs->media.compassping_enemyfiring = CL_RegisterMaterialNoMip("compassping_enemyfiring", 7);
    cgs->media.compassping_enemyyelling = CL_RegisterMaterialNoMip("compassping_enemyyelling", 7);
    cgs->media.compassping_grenade = CL_RegisterMaterialNoMip("compassping_grenade", 7);
    cgs->media.compassping_explosion = CL_RegisterMaterialNoMip("compassping_explosion", 7);
    cgs->media.grenadeIcon = CL_RegisterMaterialNoMip("hud_grenadeicon", 7);
    cgs->media.grenadePointer = CL_RegisterMaterialNoMip("hud_grenadepointer", 7);
    SCR_UpdateScreen();

    memset(cg_itemsArray, 0, CG_MAX_ITEMS * sizeof(itemInfo_t));
    memset(cg_weaponsArray, 0, CG_MAX_WEAPONS * sizeof(weaponInfo_t));
    SCR_UpdateScreen();

    CG_RegisterItems();
    SCR_UpdateScreen();

    for (i = 0x1e; i < 0x11d; i++) {
        str = CL_GetConfigString(i);
        if (str[0] == '\0')
            break;
        CG_DrawInformation();
        SCR_UpdateScreen();
        CL_RegisterModel(str);
    }
    SCR_UpdateScreen();

    for (i = 1; i < 64; i++) {
        str = CL_GetConfigString(0x31d + i);
        if (str[0] == '\0')
            break;
        cgs->fxs[i] = FX_RegisterEffect(str);
    }

    for (i = 1; i < 16; i++) {
        str = CL_GetConfigString(0x45d + i);
        if (str[0] == '\0')
            break;
        if (!CG_LoadShellShockDvars(str)) {
            Com_Error(ERR_DROP, "\025couldn't register shell shock '%s' -- see console\n", str);
        }
        CG_SetShellShockParmsFromDvars(&cgs->shellshockParms[i]);
    }

    if (!CG_LoadShellShockDvars("hold_breath")) {
        Com_Error(ERR_DROP, "Couldn't find shock file [hold_breath.shock]\n");
    }
    CG_SetShellShockParmsFromDvars(&cgs->holdBreathParams);

    cgs->media.fx = CG_RegisterImpactEffects(mapname);
    if (!cgs->media.fx) {
        Com_Error(ERR_DROP, "\025Error reading CSV files in the fx directory to identify impact effects");
    }
    cgs->media.fxNoBloodFleshHit = FX_RegisterEffect("fx/impacts/flesh_hit_noblood.efx");
    SCR_UpdateScreen();
}

void CG_StartAmbient(void)
{
    const char *infoString;
    const snd_alias_t *alias;
    int fadeTime;
    int diff;

    infoString = CL_GetConfigString(3);
    alias = CL_PickSoundAlias(Info_ValueForKey(infoString, "n"));
    fadeTime = atoi(Info_ValueForKey(infoString, "t"));
    diff = fadeTime - cg->time;
    if (diff < 0)
        diff = 0;
    SND_PlayAmbientAlias(alias, diff, (snd_alias_system_t)1);
}

int CG_PlayClientSoundAlias(snd_alias_list_t *aliasList)
{
    return CG_PlaySoundAlias(cg->nextSnap->ps.clientNum, cg->nextSnap->ps.origin, aliasList);
}

int CG_PlayClientSoundAliasByName(const char *aliasname)
{
    return CG_PlaySoundAliasByName(cg->nextSnap->ps.clientNum, cg->nextSnap->ps.origin, aliasname);
}

int CG_PlayEntitySoundAlias(int entitynum, snd_alias_list_t *aliasList)
{
    return CG_PlaySoundAlias(entitynum, cg_entities[entitynum].nextState.pos.trBase, aliasList);
}

int CG_PlayEntitySoundAliasByName(int entitynum, const char *aliasname)
{
    return CG_PlaySoundAliasByName(entitynum, cg_entities[entitynum].nextState.pos.trBase, aliasname);
}

static void CG_SubtitlePrint(int msec, const snd_alias_t *pAlias)
{
    int minMsec;
    int subtitleWidth;

    if (msec && pAlias->subtitle) {
        if (cgs->viewAspect > 1.3333334f)
            subtitleWidth = cg_subtitleWidthWidescreen->current.integer;
        else
            subtitleWidth = cg_subtitleWidthStandard->current.integer;

        minMsec = I_fround(cg_subtitleMinTime->current.decimal * 1000.0f);
        CL_SubtitlePrint(pAlias->subtitle, minMsec - msec < 0 ? msec : minMsec, subtitleWidth);
    }
}

int CG_PlaySoundAlias(int entitynum, const vec_t *origin, snd_alias_list_t *aliasList)
{
    const snd_alias_t *alias;
    int msec;

    alias = Com_PickSoundAliasFromList(aliasList);
    if (!alias)
        return 0;

    msec = SND_PlaySoundAlias(alias, entitynum, origin, 0, SASYS_CGAME);
    CG_SubtitlePrint(msec, alias);
    return msec;
}

int CG_PlaySoundAliasByName(int entitynum, const vec_t *origin, const char *aliasname)
{
    const snd_alias_t *alias;
    int msec;

    alias = CL_PickSoundAlias(aliasname);
    if (!alias)
        return 0;

    msec = SND_PlaySoundAlias(alias, entitynum, origin, 0, SASYS_CGAME);
    CG_SubtitlePrint(msec, alias);
    return msec;
}

int CG_PlaySoundAliasAsMasterByName(int entitynum, const vec_t *origin, const char *aliasname)
{
    const snd_alias_t *alias;
    int msec;

    alias = CL_PickSoundAlias(aliasname);
    if (!alias)
        return 0;

    msec = SND_PlaySoundAliasAsMaster(alias, entitynum, origin, 0, SASYS_CGAME);
    CG_SubtitlePrint(msec, alias);
    return msec;
}

static byte CG_ReplaceDirective(int *searchPos, int *dstLen, char *dstString)
{
    char keyBinding[0x100];
    char directive[0x100];
    char srcString[0x100];
    char *pFound;
    char *pEnd;
    int directiveLen;
    int bindingLen;
    int newStringLen;
    int beginLen;
    int endLen;

    memcpy(srcString, dstString, *dstLen);
    srcString[*dstLen] = '\0';

    pFound = (char *)strstr(srcString + *searchPos, "[{");
    if (!pFound)
        return 0;

    pEnd = (char *)strstr(pFound, "}]");
    if (!pEnd)
        return 0;

    directiveLen = (int)(pEnd - pFound) - 2;
    if (directiveLen == 0)
        return 0;

    Controls_GetConfig();

    memcpy(directive, pFound + 2, directiveLen);
    directive[directiveLen] = '\0';

    if (!GetKeyBindingLocalizedString(directive, keyBinding)) {
        I_strncpyz(keyBinding, UI_SafeTranslateString("KEY_UNBOUND"), 0x100);
    }

    bindingLen = (int)strlen(keyBinding);
    newStringLen = *dstLen - directiveLen + bindingLen - 4;
    if (newStringLen + 1 > 0x100)
        return 0;

    beginLen = (int)(pFound - srcString);
    dstString += beginLen;
    memcpy(dstString, keyBinding, bindingLen);
    dstString += bindingLen;

    endLen = newStringLen - beginLen - bindingLen;
    memcpy(dstString, pEnd + 2, endLen);
    dstString[endLen] = '\0';

    *searchPos = bindingLen + beginLen;
    *dstLen = newStringLen;

    return 1;
}

void CG_LocalizeHudElemString(const char *message, char *hudElemString)
{
    const char *localizedString;
    int searchPos;
    int stringLen;

    localizedString = UI_SafeTranslateString(message);
    stringLen = (int)strlen(localizedString);
    if (stringLen + 1 > 0x100)
        return;

    memcpy(hudElemString, localizedString, stringLen);
    hudElemString[stringLen] = '\0';

    searchPos = 0;
    while (CG_ReplaceDirective(&searchPos, &stringLen, hudElemString)) {
    }
}

void CG_SafeTranslateHudElemString(int index, char *hudElemString)
{
    if (index == 0)
        return;

    CG_LocalizeHudElemString(CL_GetConfigString(index + 0x4ed), hudElemString);
}

static void CG_LoadHudMenu(void)
{
    MenuList *menuList;
    menuDef_t *menu;

    menuList = UI_LoadMenus("ui/hud.txt", 7);
    UI_AddMenuList(&cgDC, menuList);

    menu = Menus_FindByName(&cgDC, "Compass");
    if (menu != NULL) {
        cgs->compassWidth = menu->window.rect[0].w;
        cgs->compassHeight = menu->window.rect[0].h;
    }
}

void CG_InitViewDimensions(void)
{
    cgs->viewX = 0;
    CL_GetScreenDimensions((int *)&cgs->viewWidth, (int *)&cgs->viewHeight, (float *)&cgs->viewAspect);
}

void CG_Init(void)
{
    int i;
    char mapname[64];
    const char *game;

    memset((void *)cgs, 0, sizeof(cgs_t));
    memset(&cgDC, 0, sizeof(displayContextDef_t));
    memset((void *)cg_weaponsArray, 0, CG_MAX_WEAPONS * sizeof(weaponInfo_t));
    memset((void *)cg_itemsArray, 0, CG_MAX_ITEMS * sizeof(itemInfo_t));

    CG_RegisterDvars();
    CG_DrawInformation();
    SCR_UpdateScreen();

    cgs->media.whiteMaterial = CL_RegisterMaterial("white", 7);
    cgs->media.softLineMaterial = CL_RegisterMaterial("hudsoftline", 7);
    cgs->media.softLineHMaterial = CL_RegisterMaterial("hudsoftlineh", 7);
    cgs->media.friendlyFireMaterial = CL_RegisterMaterial("hudfriendlyfire", 7);
    cgs->media.smallDevFont = CL_RegisterFont("fonts/smalldevfont", 1);
    cgs->media.bigDevFont = CL_RegisterFont("fonts/bigdevfont", 1);

    CG_InitConsoleCommands();
    CG_InitViewDimensions();

    game = CL_GetConfigString(2);
    if (strcmp(game, "cod-sp"))
        Com_Error(ERR_DROP, "\x15" "Client/Server game mismatch: %s/%s", "cod-sp", game);

    CG_ParseServerinfo();
    SCR_UpdateScreen();
    Menu_Setup(&cgDC);
    SCR_UpdateScreen();
    memset(&cg->refdef, 0, 0x58);
    SCR_UpdateScreen();

    CG_LoadWorld();
    CL_LoadSoundAliases(cgs->mapname);
    SCR_UpdateScreen();
    CG_RegisterSounds();
    SCR_UpdateScreen();

    Com_StripExtension(&cgs->mapname[5], mapname);
    CG_RegisterGraphics(mapname);
    SCR_UpdateScreen();

    CG_LoadHudMenu();
    SCR_UpdateScreen();

    for (i = 0; i < 32; i++) {
        CG_PrecacheScriptMenu(0x4ad + i);
    }
    SCR_UpdateScreen();

    CG_RegisterServerMaterials();
    SCR_UpdateScreen();

    CL_FinishLoadingModels();
    SCR_UpdateScreen();

    CG_MapInit(0);
    SCR_UpdateScreen();

    CG_AntiBurnInHUD_RegisterDvars();
    CL_SetADS(0);
}

void CG_FreeWeapons(void)
{
    weaponInfo_t *weapons = (weaponInfo_t *)cg_weaponsArray;
    int i;

    for (i = 1; i <= BG_GetNumWeapons(); ++i) {
        Com_SafeClientDObjFree(CG_WeaponDObjHandle(i));
        if (weapons[i].tree) {
            XAnimFreeTree(weapons[i].tree, 0);
            weapons[i].tree = NULL;
        }
    }

    memset((void *)cg_itemsArray, 0, CG_MAX_ITEMS * sizeof(itemInfo_t));
    memset((void *)cg_weaponsArray, 0, CG_MAX_WEAPONS * sizeof(weaponInfo_t));
}

void CG_Shutdown(void)
{
    CL_TrackStatistics(0);
    SND_FadeAllSounds(1.0f, 0);
    CG_FreeWeapons();
    CL_FreeWeaponInfoMemory();
    FX_FreeSystem();
}

void *Hunk_AllocXAnimPrecache(int size)
{
    return Hunk_AllocAlignInternal(size, 4);
}

void *Hunk_AllocXAnimClient(int size)
{
    return Hunk_AllocLowAlignInternal(size, 4);
}
