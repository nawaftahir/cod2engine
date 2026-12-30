#include "cg_local.h"
#include "../universal/memfile.h"
#include <math.h>
#include <string.h>
#include <stdio.h>
extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];

extern const dvar_t *cg_drawHealth;
extern const dvar_t *cg_hudCompassSize;
extern const dvar_t *cg_hudStanceFlash;
extern const dvar_t *cg_hudStanceHintPrints;

extern const dvar_t *cg_cursorHints;
extern const dvar_t *cg_drawBreathHint;
extern const dvar_t *cg_drawMantleHint;
extern const dvar_t *cg_hintFadeTime;
extern const dvar_t *cg_drawHUD;
extern const dvar_t *cg_drawpaused;
extern const dvar_t *cg_paused;
extern const dvar_t *cg_invalidCmdHintDuration;
extern const dvar_t *cg_invalidCmdHintBlinkInterval;
extern scr_const_t scr_const;

const dvar_t *hud_fade_ammodisplay;
// Unused; original name unknown.
int hudUnref1, marker_cg_newDraw, hudUnref13;
const dvar_t *hud_fade_healthbar;
const dvar_t *hud_fade_compass;
const dvar_t *hud_fade_stance;
const dvar_t *hud_fade_offhand;
const dvar_t *hud_health_startpulse_injured;
const dvar_t *hud_health_startpulse_critical;
const dvar_t *hud_health_pulserate_injured;
const dvar_t *hud_health_pulserate_critical;
const dvar_t *hud_deathQuoteFadeTime;
static const dvar_t *hud_fadeout_speed;
static const dvar_t *hud_healthOverlay_pulseStart;
static const dvar_t *hud_healthOverlay_pulseStop;
static const dvar_t *hud_healthOverlay_phaseOne_toAlphaAdd;
static const dvar_t *hud_healthOverlay_phaseOne_pulseDuration;
static const dvar_t *hud_healthOverlay_phaseTwo_toAlphaMultiplier;
static const dvar_t *hud_healthOverlay_phaseTwo_pulseDuration;
static const dvar_t *hud_healthOverlay_phaseThree_toAlphaMultiplier;
static const dvar_t *hud_healthOverlay_phaseThree_pulseDuration;
static const dvar_t *hud_healthOverlay_phaseEnd_fromAlpha;
static const dvar_t *hud_healthOverlay_phaseEnd_toAlpha;
static const dvar_t *hud_healthOverlay_phaseEnd_pulseDuration;

typedef void (*MemoryFileArchiveProc)(MemoryFile *memFile, int size, void *data);

extern "C" char *va( const char *format, ... );
extern const char *CL_GetConfigString(int index);
extern Material *CL_RegisterMaterialNoMip(const char *name, int imageTrack);
extern void CL_DrawStretchPic(float x, float y, float w, float h, int horzAlign, int vertAlign, float s1, float t1, float s2, float t2, const vec_t *color, Material *material);
extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
extern void Controls_GetConfig(void);
extern int BG_GetNumWeapons(void);
extern int GetKeyBindingLocalizedString(const char *command, char *keys);
extern int BG_GetViewmodelWeaponIndex(const playerState_t *ps);
extern WeaponDef * BG_GetWeaponDef(int iWeapon);
extern int BG_AmmoForWeapon(int weapon);
extern int BG_GetTotalAmmoReserve(const playerState_t *ps, int weaponIndex);
extern int BG_GetAmmoTypeMax(int iAmmoIndex);
extern qboolean BG_WeaponIsClipOnly(int weapon);
extern int BG_ClipForWeapon(int weapon);
extern int BG_GetAmmoClipSize(int iClipIndex);
extern bool BG_DoesWeaponNeedSlot(int weapon);
extern int BG_GetEmptySlotForWeapon(playerState_t *pPS, int iWeaponIndex);
extern float sinf(float x);
extern const char *SEH_LocalizeTextMessage(const char *msg, const char *context, msgLocErrType_t errType);
extern const char *UI_ReplaceConversionString(const char *sourceString, const char *replaceString);
extern const char *UI_SafeTranslateString(const char *ref);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern int UI_TextWidth(const char *text, int maxChars, Font_s *font, float fontScale);
extern int UI_TextHeight(Font_s *font, float fontScale);
extern void UI_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style);
extern void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material);
extern float *CG_FadeColor(int startMsec, int totalMsec, int fadeMsec);
extern qboolean GetCommandHasBinding(const char *command);
extern void Dvar_GetUnpackedColor(const dvar_t *dvar, vec_t *expandedColor);
extern void CG_UpdateCompassOrientation(void);
extern void CG_UpdateCompPointerOrientation(void);
extern void CG_DrawRotatedPic(float x, float y, float width, float height, int horzAlign, int vertAlign, float angle, const vec_t *color, Material *material);
extern void CG_DrawCompassActors(const rectDef_t *rect, Material *material, vec_t *color);
extern void CG_DrawCompassTanks(const rectDef_t *rect, Material *material, vec_t *color);
extern void CG_DrawObjectiveBackdrop(vec_t *color);
extern void CG_DrawObjectiveHeader(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle);
extern void CG_DrawObjectiveList(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle);
extern void CG_DrawPausedMenuLine(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle);
extern void CG_DrawRotatedQuadPic(float x, float y, vec2_t *verts, float angle, const vec_t *color, Material *material);
extern void CG_MenuShowNotify(int menuToShow);
extern struct DObj_s *Com_GetClientDObj(int handle, int localClientNum);
extern qboolean CG_DObjGetWorldTagMatrix(const centity_t *cent, struct DObj_s *obj, unsigned int tagName, float tagMat[4][3]);
extern void CalcScreenPlacement(float *x, float *y, float *w, float *h, int horzAlign, int vertAlign);
extern dvar_t *Dvar_FindMalleableVar(const char *dvarName);
extern void UI_DrawWrappedText(const char *text, const rectDef_s *rect, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style, int textAlign, rectDef_s *textRect);
extern void CG_DrawOffHandName(rectDef_s *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, int weaponType);
extern void CG_DrawOffHandIcon(rectDef_s *rect, float scale, vec_t *color, Material *material, int weaponType);
extern void CG_DrawOffHandHighlight(rectDef_s *rect, float scale, vec_t *color, Material *material, int weaponType);
extern void CG_DrawOffHandAmmo(rectDef_s *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, int weaponType);

enum {
    CG_PLAYER_AMMO_VALUE = 5,
    CG_PLAYER_AMMO_BACKDROP = 6,
    CG_PLAYER_STANCE = 20,
    CG_PLAYER_AMMOCLIP_VALUE = 70,
    CG_HOLD_BREATH_HINT = 71,
    CG_CURSORHINT = 72,
    CG_PLAYER_BAR_HEALTH = 79,
    CG_MANTLE_HINT = 80,
    CG_PLAYER_WEAPON_NAME = 81,
    CG_PLAYER_WEAPON_NAME_BACK = 82,
    CG_PLAYER_WEAPON_MODE_ICON = 83,
    CG_PLAYER_COMPASS = 84,
    CG_PLAYER_COMPASS_BACK = 85,
    CG_PLAYER_COMPASS_POINTERS = 86,
    CG_PLAYER_COMPASS_ACTORS = 87,
    CG_PLAYER_COMPASS_TANKS = 88,
    CG_TANK_BODY_DIR = 90,
    CG_TANK_BARREL_DIR = 91,
    CG_DEADQUOTE = 92,
    CG_DRAW_SHADER = 94,
    CG_PLAYER_BAR_HEALTH_BACK = 95,
    CG_MISSION_OBJECTIVE_HEADER = 96,
    CG_MISSION_OBJECTIVE_LIST = 97,
    CG_MISSION_OBJECTIVE_BACKDROP = 98,
    CG_PAUSED_MENU_LINE = 99,
    CG_OFFHAND_WEAPON_ICON_FRAG = 100,
    CG_OFFHAND_WEAPON_ICON_SMOKE = 101,
    CG_OFFHAND_WEAPON_AMMO_FRAG = 102,
    CG_OFFHAND_WEAPON_AMMO_SMOKE = 103,
    CG_OFFHAND_WEAPON_NAME_FRAG = 104,
    CG_OFFHAND_WEAPON_NAME_SMOKE = 105,
    CG_OFFHAND_WEAPON_SELECT_FRAG = 106,
    CG_OFFHAND_WEAPON_SELECT_SMOKE = 107,
    CG_SAVING = 108,
    CG_PLAYER_LOW_HEALTH_OVERLAY = 109,
    CG_INVALID_CMD_HINT = 110
};

void CG_AntiBurnInHUD_RegisterDvars(void);
bool CG_IsHudHidden(void);
float CG_CalcPlayerHealth(void);
qboolean CG_ServerMaterialName(int index, char *materialName, int maxLen);
static const char *CG_GetUseString(void);
static void CG_DrawCursorhint(const rectDef_t *rect, struct Font_s *font, float fontscale, int textStyle);
void CG_DrawMantleHint(const rectDef_t *rect, struct Font_s *font, float fontscale, int textStyle);

static void CG_PulseLowHealthOverlay(float healthRatio);
void CG_ArchiveState(MemoryFile *memFile);
void CG_DrawHoldBreathHint(const rectDef_t *rect, struct Font_s *font, float fontscale, int textStyle);
float CG_FadeHudMenu(const dvar_t *fadeDvar, int displayStartTime, int duration);
byte CG_CheckPlayerForLowAmmo(void);
byte CG_CheckPlayerForLowClip(void);
void CG_DrawPlayerCompassBack(const rectDef_t *rect, Material *material, vec_t *color);
static void CG_DrawPlayerStance(const rectDef_t *rect, vec_t *color, struct Font_s *font, float scale, int textStyle);
static void CG_DrawPlayerAmmoValue(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle);
extern void CG_DrawPlayerCompassPointers(const rectDef_t *rect, vec_t *color);
void CG_OwnerDraw(float x, float y, float w, float h, int horzAlign, int vertAlign, float text_x, float text_y, int ownerDraw, int ownerDrawFlags, int align, float special, struct Font_s *font, float scale, vec_t *color, Material *material, int textStyle);

inline float I_fclamp(const float val, const float min, const float max);

void CG_AntiBurnInHUD_RegisterDvars(void)
{
    hud_fadeout_speed = Dvar_RegisterFloat("hud_fadeout_speed", 0.1f, 0.0f, 1.0f, 0x1001);

    hud_fade_ammodisplay = Dvar_RegisterFloat("hud_fade_ammodisplay", 3.0f, 0.0f, 30.0f, 0x1001);
    hud_fade_healthbar = Dvar_RegisterFloat("hud_fade_healthbar", 2.0f, 0.0f, 30.0f, 0x1001);
    hud_fade_compass = Dvar_RegisterFloat("hud_fade_compass", 8.0f, 0.0f, 30.0f, 0x1001);
    hud_fade_stance = Dvar_RegisterFloat("hud_fade_stance", 1.7f, 0.0f, 30.0f, 0x1001);
    hud_fade_offhand = Dvar_RegisterFloat("hud_fade_offhand", 3.0f, 0.0f, 30.0f, 0x1001);

    hud_health_startpulse_injured = Dvar_RegisterFloat("hud_health_startpulse_injured", 1.0f, 0.0f, 1.1f, 0x1001);
    hud_health_startpulse_critical = Dvar_RegisterFloat("hud_health_startpulse_critical", 0.33f, 0.0f, 1.1f, 0x1001);
    hud_health_pulserate_injured = Dvar_RegisterFloat("hud_health_pulserate_injured", 1.0f, 0.1f, 3.0f, 0x1001);
    hud_health_pulserate_critical = Dvar_RegisterFloat("hud_health_pulserate_critical", 0.5f, 0.1f, 3.0f, 0x1001);

    hud_deathQuoteFadeTime = Dvar_RegisterInt("hud_deathQuoteFadeTime", 1000, 0, 100000, 0x1001);

    hud_healthOverlay_pulseStart = Dvar_RegisterFloat("hud_healthOverlay_pulseStart", 0.35f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_pulseStop = Dvar_RegisterFloat("hud_healthOverlay_pulseStop", 0.9f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_phaseOne_toAlphaAdd = Dvar_RegisterFloat("hud_healthOverlay_phaseOne_toAlphaAdd", 0.3f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_phaseOne_pulseDuration = Dvar_RegisterInt("hud_healthOverlay_phaseOne_pulseDuration", 150, 0, 1000, 0x1000);
    hud_healthOverlay_phaseTwo_toAlphaMultiplier = Dvar_RegisterFloat("hud_healthOverlay_phaseTwo_toAlphaMultiplier", 0.7f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_phaseTwo_pulseDuration = Dvar_RegisterInt("hud_healthOverlay_phaseTwo_pulseDuration", 320, 0, 1000, 0x1000);
    hud_healthOverlay_phaseThree_toAlphaMultiplier = Dvar_RegisterFloat("hud_healthOverlay_phaseThree_toAlphaMultiplier", 0.6f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_phaseThree_pulseDuration = Dvar_RegisterInt("hud_healthOverlay_phaseThree_pulseDuration", 400, 0, 1000, 0x1000);
    hud_healthOverlay_phaseEnd_fromAlpha = Dvar_RegisterFloat("hud_healthOverlay_phaseEnd_fromAlpha", 0.2f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_phaseEnd_toAlpha = Dvar_RegisterFloat("hud_healthOverlay_phaseEnd_toAlpha", 0.0f, 0.0f, 1.0f, 0x1000);
    hud_healthOverlay_phaseEnd_pulseDuration = Dvar_RegisterInt("hud_healthOverlay_phaseEnd_pulseDuration", 700, 0, 1000, 0x1000);
}

float CG_FadeHudMenu(const dvar_t *fadeDvar, int displayStartTime, int duration)
{
    float *fadeColor;

    if (CG_IsHudHidden()) {
        return 0.0f;
    }

    if (fadeDvar->current.decimal == 0.0f) {
        return 1.0f;
    }

    fadeColor = CG_FadeColor(displayStartTime, duration, 700);
    if (!fadeColor)
        return 0.0f;
    else
        return fadeColor[3];
}

static int CG_GetSelectedWeaponIndex(void)
{
    playerState_t *ps;
    int weaponIndex;

    ps = &cg->predictedPlayerState;
    weaponIndex = cg->weaponSelect;
    if (weaponIndex >= 0 && weaponIndex < BG_GetNumWeapons() && Com_BitCheck(ps->weapons, weaponIndex)) {
        return weaponIndex;
    }
    return ps->weapon;
}

bool CG_IsHudHidden(void)
{
    return !cg_drawpaused->current.boolean;
}

byte CG_CheckPlayerForLowAmmo(void)
{
    playerState_t *ps;
    int weaponIndex;
    int ammoIndex;
    int currentAmmo;
    int maxAmmo;

    ps = &cg->predictedPlayerState;
    weaponIndex = CG_GetSelectedWeaponIndex();

    if (!weaponIndex) {
        return 0;
    }

    ammoIndex = BG_AmmoForWeapon(weaponIndex);
    currentAmmo = BG_GetTotalAmmoReserve(ps, weaponIndex);
    if (currentAmmo > 999) {
        currentAmmo = 999;
    }

    maxAmmo = BG_GetAmmoTypeMax(ammoIndex);
    if (maxAmmo > 999) {
        maxAmmo = 999;
    } else if (maxAmmo < 0) {
        return 0;
    }

    if ((float)currentAmmo <= (float)maxAmmo * 0.2f) {
        return 1;
    }
    return 0;
}

byte CG_CheckPlayerForLowClip(void)
{
    playerState_t *ps;
    int weaponIndex;
    int clipIndex;
    int currentClip;
    int clipSize;

    ps = &cg->predictedPlayerState;
    weaponIndex = CG_GetSelectedWeaponIndex();

    if (!weaponIndex || BG_WeaponIsClipOnly(weaponIndex)) {
        return 0;
    }

    clipIndex = BG_ClipForWeapon(weaponIndex);
    currentClip = ps->ammoclip[clipIndex];
    if (currentClip < 0) {
        return 0;
    }
    if (currentClip > 999) {
        currentClip = 999;
    }

    clipSize = BG_GetAmmoClipSize(clipIndex);
    if (clipSize > 999) {
        clipSize = 999;
    } else if (clipSize <= 0) {
        return 0;
    }

    if ((float)currentClip <= 0.330000013f * (float)clipSize) {
        return 1;
    }
    return 0;
}

static void CG_DrawPlayerAmmoBackdrop(const rectDef_t *rect, vec_t *color, Material *material)
{
    vec_t drawColor[4];

    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;
    if (!CG_GetSelectedWeaponIndex())
        return;

    drawColor[3] = CG_FadeHudMenu(hud_fade_ammodisplay, cg->ammoFadeTime,
                                      I_fround(hud_fade_ammodisplay->current.decimal * 1000.0f));
    if (drawColor[3] == 0.0f)
        return;

    if (!material)
        material = CL_RegisterMaterialNoMip("$default", 3);

    if (CG_CheckPlayerForLowAmmo())
    {
        drawColor[0] = 0.89f;
        drawColor[1] = 0.18f;
        drawColor[2] = 0.01f;
    }
    else
    {
        drawColor[0] = color[0];
        drawColor[1] = color[1];
        drawColor[2] = color[2];
    }
    UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, rect->horzAlign, rect->vertAlign, drawColor, material);
}

static void CG_DrawPlayerAmmoValue(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle)
{
    vec_t ammoColor[4];
    int ammoVal;
    bool drawAmmo;
    char clipString[256];
    char ammoString[256];
    byte lowAmmo;
    byte lowClip;
    bool drawClip;
    vec_t flashColor[4];
    int weapIndex;
    float x;
    int clipVal;

    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;

    color[3] = CG_FadeHudMenu(hud_fade_ammodisplay, cg->ammoFadeTime,
                                  I_fround(hud_fade_ammodisplay->current.decimal * 1000.0f));
    if (color[3] == 0.0f)
        return;

    weapIndex = CG_GetSelectedWeaponIndex();
    if (!weapIndex)
        return;

    drawAmmo = 1;
    drawClip = 1;
    lowAmmo = 0;
    lowClip = 0;
    ammoVal = BG_GetTotalAmmoReserve(&cg->predictedPlayerState, weapIndex);
    if (BG_WeaponIsClipOnly(weapIndex))
        clipVal = -1;
    else
        clipVal = cg->predictedPlayerState.ammoclip[BG_ClipForWeapon(weapIndex)];
    if (clipVal < 0)
        drawClip = 0;
    if (clipVal > 999)
        clipVal = 999;
    if (ammoVal < 0)
        drawAmmo = 0;
    if (ammoVal > 999)
        ammoVal = 999;

    if (drawClip)
    {
        sprintf(clipString, "%2i", clipVal);
        lowClip = CG_CheckPlayerForLowClip();
    }
    if (drawAmmo)
    {
        sprintf(ammoString, "%3i", ammoVal);
        lowAmmo = CG_CheckPlayerForLowAmmo();
    }

    if (lowClip)
    {
        if (cg->lastClipFlashTime > cg->time || cg->lastClipFlashTime + 800 < cg->time)
            cg->lastClipFlashTime = cg->time;
        flashColor[0] = 0.89f;
        flashColor[1] = 0.18f;
        flashColor[2] = 0.01f;
        flashColor[3] = (float)(cg->lastClipFlashTime + 800 - cg->time); flashColor[3] = flashColor[3] * 0.00125f;
        if (color[3] < flashColor[3])
            flashColor[3] = color[3];
    }

    if (lowAmmo)
    {
        ammoColor[0] = 0.89f;
        ammoColor[1] = 0.18f;
        ammoColor[2] = 0.01f;
    }
    else
    {
        ammoColor[0] = color[0];
        ammoColor[1] = color[1];
        ammoColor[2] = color[2];
    }
    ammoColor[3] = color[3];

    if (drawClip)
    {
        if (drawAmmo)
        {
            UI_DrawText(clipString, 0x7fffffff, font, rect->x, rect->y, rect->horzAlign, rect->vertAlign, scale, color, textStyle);
            if (lowClip)
                UI_DrawText(clipString, 0x7fffffff, font, rect->x, rect->y, rect->horzAlign, rect->vertAlign, scale, flashColor, textStyle);
            x = rect->x + rect->w - (float)UI_TextWidth(ammoString, 0, font, scale);
            UI_DrawText(ammoString, 0x7fffffff, font, x, rect->y, rect->horzAlign, rect->vertAlign, scale, ammoColor, textStyle);
            x = (rect->w - (float)UI_TextWidth("|", 0, font, scale)) * 0.5f + rect->x - 5.0f;
            UI_DrawText("|", 0x7fffffff, font, x, rect->y, rect->horzAlign, rect->vertAlign, scale, ammoColor, textStyle);
        }
        else
        {
            x = (rect->w - (float)UI_TextWidth(clipString, 0, font, scale)) * 0.5f + rect->x;
            UI_DrawText(clipString, 0x7fffffff, font, x, rect->y, rect->horzAlign, rect->vertAlign, scale, color, textStyle);
            if (lowClip)
                UI_DrawText(clipString, 0x7fffffff, font, x, rect->y, rect->horzAlign, rect->vertAlign, scale, flashColor, textStyle);
        }
    }
    else if (drawAmmo)
    {
        x = (rect->w - (float)UI_TextWidth(ammoString, 0, font, scale)) * 0.5f + rect->x;
        UI_DrawText(ammoString, 0x7fffffff, font, x, rect->y, rect->horzAlign, rect->vertAlign, scale, ammoColor, textStyle);
    }
}

static void CG_DrawPlayerWeaponName(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle)
{
    weaponInfo_t *weapInfo;
    const char *string;
    vec_t drawColor[4];
    int weapIndex;
    WeaponDef *weapDef;
    float x;

    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;

    drawColor[3] = CG_FadeHudMenu(hud_fade_ammodisplay, cg->weaponSelectTime, 1800);
    if (drawColor[3] == 0.0f)
        return;

    drawColor[0] = color[0];
    drawColor[1] = color[1];
    drawColor[2] = color[2];
    weapIndex = CG_GetSelectedWeaponIndex();
    if (weapIndex)
    {
        weapInfo = &cg_weaponsArray[weapIndex];
        weapDef = BG_GetWeaponDef(weapIndex);
        if (*weapDef->modeName)
            string = va("%s / %s", weapInfo->translatedDisplayName, weapInfo->translatedModename);
        else
            string = va("%s", weapInfo->translatedDisplayName);
        x = rect->x + rect->w - (float)UI_TextWidth(string, 0, font, scale) - 28.0f;
        UI_DrawText(string, 0x7fffffff, font, x, rect->y, rect->horzAlign, rect->vertAlign, scale, drawColor, textStyle);
    }
}

static void CG_DrawPlayerWeaponNameBack(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, Material *material)
{
    weaponInfo_t *weapInfo;
    const char *string;
    vec_t drawColor[4];
    int weapIndex;
    WeaponDef *weapDef;
    float x;
    float w;

    if (CG_IsHudHidden())
        return;
    if (!material)
        material = CL_RegisterMaterialNoMip("$default", 3);
    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;

    drawColor[3] = CG_FadeHudMenu(hud_fade_ammodisplay, cg->weaponSelectTime, 1800);
    if (drawColor[3] != 0.0f)
    {
        drawColor[0] = color[0];
        drawColor[1] = color[1];
        drawColor[2] = color[2];
        weapIndex = CG_GetSelectedWeaponIndex();
        if (weapIndex)
        {
            weapInfo = &cg_weaponsArray[weapIndex];
            weapDef = BG_GetWeaponDef(weapIndex);
            if (*weapDef->modeName)
                string = va("%s / %s", weapInfo->translatedDisplayName, weapInfo->translatedModename);
            else
                string = va("%s", weapInfo->translatedDisplayName);
            w = (float)UI_TextWidth(string, 0, font, scale) + 36.0f;
            x = rect->x + rect->w - w;
            UI_DrawHandlePic(x, rect->y, w, rect->h, rect->horzAlign, rect->vertAlign, drawColor, material);
        }
    }
}

static void CG_DrawPlayerWeaponModeIcon(const rectDef_t *rect, vec_t *color)
{
    int weapIndex;
    weaponInfo_t *weapInfo;

    if (cg->predictedPlayerState.eFlags & 0x20000)
        return;

    color[3] = CG_FadeHudMenu(hud_fade_ammodisplay, cg->weaponSelectTime, 1800);
    if (color[3] != 0.0f)
    {
        weapIndex = CG_GetSelectedWeaponIndex();
        weapInfo = &cg_weaponsArray[weapIndex];
        if (weapInfo->hModeIcon)
            UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, rect->horzAlign, rect->vertAlign, color, weapInfo->hModeIcon);
    }
}

static void CG_DrawStanceIcon(const rectDef_t *rect, vec_t *drawColor, float x, float y, float fadeAlpha)
{
    Material *icon;
    float width;
    float height;
    float flashAlpha;

    width = rect->w;
    height = rect->h;

    if (cg->lastStance & 1) {
        icon = cgs->media.stanceMaterials[2];
    } else if (cg->lastStance & 2) {
        icon = cgs->media.stanceMaterials[1];
    } else {
        icon = cgs->media.stanceMaterials[0];
    }

    UI_DrawHandlePic(
        x, y, width, height,
        rect->horzAlign, rect->vertAlign,
        drawColor, icon);

    if (cg->lastStanceChangeTime + 1000 > cg->time) {
        Dvar_GetUnpackedColor(cg_hudStanceFlash, drawColor);

        flashAlpha = (float)(cg->lastStanceChangeTime - cg->time + 1000) / 1000.0f;
        drawColor[3] = flashAlpha * 0.8f;
        if (fadeAlpha < drawColor[3]) {
            drawColor[3] = fadeAlpha;
        }

        UI_DrawHandlePic(
            x, y, width, height,
            rect->horzAlign, rect->vertAlign,
            drawColor, cgs->media.stanceMaterials[3]);
    }
}

static void CG_DrawPlayerStance(const rectDef_t *rect, vec_t *color, struct Font_s *font, float scale, int textStyle)
{
    float x;
    float y;
    float fadeAlpha;
    vec4_t drawColor;
    int duration;

    duration = I_fround(1000.0f * hud_fade_stance->current.decimal);
    fadeAlpha = CG_FadeHudMenu(hud_fade_stance, cg->stanceFadeTime, duration);

    if (fadeAlpha == 0.0f) {
        return;
    }

    if ((cg->predictedPlayerState.eFlags & 0x20000) && !(cg->predictedPlayerState.eFlags & 0x80000)) {
        return;
    }

    if (cg->lastStanceChangeTime > cg->time || cg->lastStance != (cg->predictedPlayerState.pm_flags & 3)) {
        cg->lastStanceChangeTime = cg->time;
    }

    cg->lastStance = cg->predictedPlayerState.pm_flags & 3;

    x = rect->x + (cg_hudCompassSize->current.decimal - 1.0f) * cgs->compassWidth * 0.7f;
    y = rect->y;

    drawColor[0] = color[0];
    drawColor[1] = color[1];
    drawColor[2] = color[2];

    if (cg_hudStanceHintPrints->current.boolean && cg->lastStanceChangeTime + 3000 > cg->time) {
        int i;
        int commandIndex;
        int numHintLines;
        float height;
        float hintY = 0.0f;
        const char *string;
        const char *binding;
        const char *hintLineCmds[3];
        char keyBinding[256];
        const char *standCmds[3][6] = {
            { NULL },
            { "gocrouch", "togglecrouch", "lowerstance", "+movedown", NULL, NULL },
            { "goprone", "+prone", NULL }
        };
        const char *duckCmds[3][6] = {
            { "+gostand", "raisestance", "+moveup", NULL },
            { NULL },
            { "goprone", "lowerstance", "toggleprone", "+prone", NULL, NULL }
        };
        const char *proneCmds[3][6] = {
            { "+gostand", "toggleprone", NULL },
            { "gocrouch", "togglecrouch", "raisestance", "+movedown", "+moveup", NULL },
            { NULL }
        };
        const char *hintTypeStrings[3] = {
            "PLATFORM_STANCEHINT_STAND",
            "PLATFORM_STANCEHINT_CROUCH",
            "PLATFORM_STANCEHINT_PRONE"
        };

        Controls_GetConfig();

        if (cg->lastStanceChangeTime + 2000 > cg->time) {
            drawColor[3] = 1.0f;
        } else {
            drawColor[3] = (float)(cg->lastStanceChangeTime - cg->time + 3000) / 1000.0f;
        }

        height = (float)UI_TextHeight(font, scale);
        numHintLines = 0;

        for (i = 0; i < 3; ++i) {
            hintLineCmds[i] = NULL;

            commandIndex = 0;
            if (cg->lastStance & 1) {
                binding = proneCmds[i][commandIndex];
            } else if (cg->lastStance & 2) {
                binding = duckCmds[i][commandIndex];
            } else {
                binding = standCmds[i][commandIndex];
            }
            while (commandIndex < 6 && binding) {
                if (GetCommandHasBinding(binding)) {
                    hintLineCmds[i] = binding;
                    ++numHintLines;
                    break;
                }
                ++commandIndex;
                if (cg->lastStance & 1) {
                    binding = proneCmds[i][commandIndex];
                } else if (cg->lastStance & 2) {
                    binding = duckCmds[i][commandIndex];
                } else {
                    binding = standCmds[i][commandIndex];
                }
            }
        }

        hintY = rect->y + rect->h * 0.5f - 1.5f;

        switch (numHintLines) {
        case 1:
            hintY += height * 0.5f;
            break;
        case 3:
            hintY -= height * 0.5f + 1.5f;
            break;
        }

        if (fadeAlpha < drawColor[3]) {
            drawColor[3] = fadeAlpha;
        }

        for (i = 0; i < 3; ++i) {
            if (!hintLineCmds[i]) {
                continue;
            }

            GetKeyBindingLocalizedString(hintLineCmds[i], keyBinding);
            string = UI_ReplaceConversionString(UI_SafeTranslateString(hintTypeStrings[i]), keyBinding);

            UI_DrawText(
                string,
                0x7fffffff,
                font,
                x + rect->w,
                hintY,
                rect->horzAlign,
                rect->vertAlign,
                scale,
                drawColor,
                textStyle);

            hintY += height + 1.5f;
        }
    }

    drawColor[3] = fadeAlpha;
    CG_DrawStanceIcon(rect, drawColor, x, y, fadeAlpha);
}

float CG_CalcPlayerHealth(void)
{
    playerState_t *ps;
    float healthRatio;

    ps = &cg->nextSnap->ps;
    if (ps->stats[0] == 0 || ps->stats[2] == 0 || ps->pm_type == 4) {
        return 0.0f;
    }

    healthRatio = (float)ps->stats[0] / (float)ps->stats[2];
    if (healthRatio < 0.0f) {
        return 0.0f;
    }
    if (healthRatio > 1.0f) {
        return 1.0f;
    }
    return healthRatio;
}

void CG_DrawPlayerBarHealth(const rectDef_t *rect, Material *material, vec_t *color)
{
    float health;
    float fadeAlpha;
    float frac;
    float scale;
    float x;
    float y;
    float w;
    float h;

    if (!cg_drawHealth->current.boolean)
        return;

    health = CG_CalcPlayerHealth();
    fadeAlpha = CG_FadeHudMenu(hud_fade_healthbar, cg->healthFadeTime, I_fround(hud_fade_healthbar->current.decimal * 1000.0f));
    if (fadeAlpha == 0.0f)
        return;
    color[3] = fadeAlpha;

    frac = I_fclamp(health, 0.0f, 1.0f);

    if (health > 0.0f)
    {
        x = rect->x;
        y = rect->y;
        w = health * rect->w;
        h = rect->h;
        if (frac > 0.5f)
        {
            scale = 1.0f - frac;
            color[0] = scale * color[0] + scale * color[0];
            color[2] = scale * color[2] + scale * color[2];
        }
        else
        {
            color[1] = (frac + 0.2f) * color[1] + 0.3f;
        }
        CL_DrawStretchPic(x, y, w, h, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, health, 1.0f, color, material);
    }

    if (health < cg->lastHealth)
    {
        if (cg->lastHealthLerpDelay)
        {
            cg->lastHealthLerpDelay -= cg->frametime;
            if (cg->lastHealthLerpDelay < 0)
                cg->lastHealthLerpDelay = 0;
        }
        else
        {
            cg->lastHealth = cg->lastHealth - (float)cg->frametime * 0.0012f;
            if (cg->lastHealth <= health)
            {
                cg->lastHealth = health;
                cg->lastHealthLerpDelay = 1;
            }
        }
    }
    else
    {
        cg->lastHealth = health;
        cg->lastHealthLerpDelay = 1;
    }

    if (cg->lastHealth > health)
    {
        x = (health * rect->w) + rect->x;
        y = rect->y;
        w = (cg->lastHealth - health) * rect->w;
        h = rect->h;
        color[0] = 1.0f;
        color[1] = 0.0f;
        color[2] = 0.0f;
        CL_DrawStretchPic(x, y, w, h, rect->horzAlign, rect->vertAlign, health, 0.0f, cg->lastHealth, 1.0f, color, material);
    }
}

void CG_DrawPlayerBarHealthBack(const rectDef_t *rect, Material *material, vec_t *color)
{
    int flashTime;
    float health;
    float fadeAlpha;
    float x;
    float y;
    float w;
    float h;

    if (!cg_drawHealth->current.boolean)
        return;

    fadeAlpha = CG_FadeHudMenu(hud_fade_healthbar, cg->healthFadeTime, I_fround(hud_fade_healthbar->current.decimal * 1000.0f));
    if (fadeAlpha == 0.0f)
        return;

    color[3] = fadeAlpha;
    x = rect->x;
    y = rect->y;
    w = rect->w;
    h = rect->h;
    CL_DrawStretchPic(x, y, w, h, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);

    health = CG_CalcPlayerHealth();
    if (health == 0.0f)
        return;

    if (health < hud_health_startpulse_critical->current.decimal)
        flashTime = I_fround(hud_health_pulserate_critical->current.decimal * 1000.0f);
    else if (health < hud_health_startpulse_injured->current.decimal)
        flashTime = I_fround(hud_health_pulserate_injured->current.decimal * 1000.0f);
    else
        return;

    if (flashTime)
    {
        if (cg->lastHealthPulseTime > cg->time || flashTime + cg->lastHealthPulseTime < cg->time)
            cg->lastHealthPulseTime = cg->time;
        color[0] = 0.89f;
        color[1] = 0.18f;
        color[2] = 0.01f;
        color[3] = (float)(cg->lastHealthPulseTime - cg->time + flashTime) / (float)flashTime;
        if (fadeAlpha < color[3])
            color[3] = fadeAlpha;
        CL_DrawStretchPic(x, y, w, h, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);
    }
}

float CG_FadeLowHealthOverlay(void)
{
    int elapsed;

    elapsed = cg->time - cg->healthOverlayPulseTime;
    if (elapsed < 0)
        elapsed = 0;

    if (cg->healthOverlayPulseDuration <= 0 || elapsed >= cg->healthOverlayPulseDuration)
        return cg->healthOverlayToAlpha;

    return ((float)elapsed / (float)cg->healthOverlayPulseDuration) * (cg->healthOverlayToAlpha - cg->healthOverlayFromAlpha)
        + cg->healthOverlayFromAlpha;
}

void CG_PulseLowHealthOverlay(float healthRatio)
{
    if (cg->healthOverlayPulseTime + cg->healthOverlayPulseDuration > cg->time)
        return;

    if (healthRatio < hud_healthOverlay_pulseStart->current.decimal || cg->healthOverlayHurt) {
        if (!cg->healthOverlayHurt)
            cg->healthOverlayHurt = 1;
        cg->healthOverlayPulseTime = cg->time;
        cg->healthOverlayFromAlpha = cg->healthOverlayToAlpha;
        switch (cg->healthOverlayPulsePhase) {
        case 0:
            cg->healthOverlayToAlpha = I_fclamp(1.0f - healthRatio * 0.3f + hud_healthOverlay_phaseOne_toAlphaAdd->current.decimal, 0.0f, 1.0f);
            cg->healthOverlayPulseDuration = hud_healthOverlay_phaseOne_pulseDuration->current.integer;
            cg->healthOverlayPulsePhase = 1;
            break;
        case 1:
            cg->healthOverlayToAlpha = I_fclamp(cg->healthOverlayToAlpha * hud_healthOverlay_phaseTwo_toAlphaMultiplier->current.decimal, 0.0f, 1.0f);
            cg->healthOverlayPulseDuration = hud_healthOverlay_phaseTwo_pulseDuration->current.integer;
            cg->healthOverlayPulsePhase = 2;
            break;
        case 2:
            cg->healthOverlayToAlpha = I_fclamp(cg->healthOverlayToAlpha * hud_healthOverlay_phaseThree_toAlphaMultiplier->current.decimal, 0.0f, 1.0f);
            cg->healthOverlayPulseDuration = hud_healthOverlay_phaseThree_pulseDuration->current.integer;
            cg->healthOverlayPulsePhase = 0;
            break;
        }
    }

    if (healthRatio > hud_healthOverlay_pulseStop->current.decimal && cg->healthOverlayHurt) {
        cg->healthOverlayHurt = 0;
        cg->healthOverlayPulseTime = cg->time;
        cg->healthOverlayFromAlpha = hud_healthOverlay_phaseEnd_fromAlpha->current.decimal;
        cg->healthOverlayToAlpha = hud_healthOverlay_phaseEnd_toAlpha->current.decimal;
        cg->healthOverlayPulseDuration = hud_healthOverlay_phaseEnd_pulseDuration->current.integer;
        cg->healthOverlayPulsePhase = 0;
    }
}

void CG_DrawPlayerLowHealthOverlay(const rectDef_t *rect, Material *material, vec_t *color)
{
    float healthRatio;

    healthRatio = CG_CalcPlayerHealth();
    if (healthRatio == 0.0f)
        return;

    CG_PulseLowHealthOverlay(healthRatio);
    color[3] = CG_FadeLowHealthOverlay();
    if (color[3] == 0.0f)
        return;

    CL_DrawStretchPic(rect->x, rect->y, rect->w, rect->h, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);
}

qboolean CG_ServerMaterialName(int index, char *materialName, int maxLen)
{
    const char *string;

    if (index <= 0 || index >= 128) {
        return 0;
    }

    string = CL_GetConfigString(index + 0x6ed);
    if (string[0] == '\0') {
        return 0;
    }

    if (strlen(string) >= (unsigned int)maxLen) {
        return 0;
    }

    strcpy(materialName, string);
    return 1;
}

Material *CG_ObjectiveIcon(int icon, int type)
{
    char shaderName[64];

    if (icon && CG_ServerMaterialName(icon, shaderName, 64))
        return CL_RegisterMaterialNoMip(shaderName, 7);

    return cgs->media.objectiveMaterials[type];
}

// Unused.
void CG_CompassCalcDimensions(const rectDef_t *rect, float *x, float *y, float *w, float *h)
{
    *x = rect->x;
    *y = rect->y - (cg_hudCompassSize->current.decimal - 1.0f) * rect->h;
    *w = rect->w * cg_hudCompassSize->current.decimal;
    *h = rect->h * cg_hudCompassSize->current.decimal;
}

void CG_DrawPlayerCompass(const rectDef_t *rect, Material *material, vec_t *color)
{
    int duration;
    int displayStartTime;
    float alpha;
    float x;
    float y;
    float w;
    float h;

    duration = I_fround(1000.0f * hud_fade_compass->current.decimal);
    displayStartTime = cg->compassFadeTime;
    alpha = CG_FadeHudMenu(hud_fade_compass, displayStartTime, duration);
    color[3] = alpha;
    if (color[3] == 0.0f) {
        return;
    }

    x = rect->x;
    y = rect->y - (cg_hudCompassSize->current.decimal - 1.0f) * rect->h;
    w = rect->w * cg_hudCompassSize->current.decimal;
    h = rect->h * cg_hudCompassSize->current.decimal;
    CG_UpdateCompassOrientation();
    CG_DrawRotatedPic(x, y, w, h, rect->horzAlign, rect->vertAlign, cg->compassYaw, color, material);
}

void CG_DrawPlayerCompassBack(const rectDef_t *rect, Material *material, vec_t *color)
{
    int duration;
    int displayStartTime;
    float alpha;

    duration = I_fround((1000.0f * hud_fade_compass->current.decimal));
    displayStartTime = cg->compassFadeTime;
    alpha = CG_FadeHudMenu(hud_fade_compass, displayStartTime, duration);
    color[3] = alpha;
    if (alpha == 0.0f) {
        return;
    }

    const float *size = &cg_hudCompassSize->current.decimal;

    CL_DrawStretchPic(
        rect->x,
        rect->y - rect->h * (*size - 1.0f),
        rect->w * *size,
        rect->h * *size,
        rect->horzAlign,
        rect->vertAlign,
        0.0f,
        0.0f,
        1.0f,
        1.0f,
        color,
        material);
}

extern const dvar_t *cg_hudCompassMinRange;
extern const dvar_t *cg_hudCompassMinRadius;
extern const dvar_t *cg_hudCompassMaxRange;
extern const dvar_t *cg_hudObjectiveMaxRange;
extern const dvar_t *cg_hudObjectiveMinAlpha;
extern const dvar_t *cg_hudObjectiveNumRings;
extern const dvar_t *cg_hudObjectiveRingTime;
extern const dvar_t *cg_hudObjectiveRingSize;

extern float vectoyaw( const vec3_t vec );
extern float AngleNormalize360( float angle );
extern float AngleSubtract( float a1, float a2 );
extern "C" void AxisToAngles( vec3_t axis[3], vec3_t angles );

#pragma optimize("p", on)

void CG_CompassApplyPointerRadiusScale(float *radiusScale);

void CG_DrawPlayerCompassPointers(const rectDef_t *rect, vec_t *color)
{
    float fadeAlpha;
    float centerX;
    float centerY;
    int objectiveIndex;
    int i;
    objectiveInfo_t *obj;
    vec3_t delta;
    float objectiveYaw;
    float dist;
    float radiusScale;
    float s;
    float c;
    float x;
    float y;
    float w;
    float h;
    vec4_t newColor;
    Material *icon;
    int numRings;
    int totalRingTime;
    float ringLen;
    float ringTime;
    float ringSize;
    float ringFrac;
    int curRing;

    fadeAlpha = CG_FadeHudMenu(hud_fade_compass, cg->compassFadeTime, I_fround(hud_fade_compass->current.decimal * 1000.0f));
    if (fadeAlpha == 0.0f)
        return;

    CG_UpdateCompPointerOrientation();

    centerX = (rect->w * cg_hudCompassSize->current.decimal * 0.5f) + rect->x;
    centerY = (cg_hudCompassSize->current.decimal * 0.5f) * rect->h - (cg_hudCompassSize->current.decimal - 1.0f) * rect->h + rect->y;

    for (objectiveIndex = 0; objectiveIndex < 16; objectiveIndex++)
    {
        obj = &cg->objectives[objectiveIndex];
        if (obj->state != OBJST_CURRENT)
            continue;

        for (i = 0; i < 8; i++)
        {
            const float *pos = obj->origin[i];

            if (pos[0] == 0.0f && pos[1] == 0.0f && pos[2] == 0.0f)
                continue;

            delta[0] = pos[0] - cg->refdef.vieworg[0];
            delta[1] = pos[1] - cg->refdef.vieworg[1];
            delta[2] = 0.0f;
            objectiveYaw = AngleNormalize360(vectoyaw(delta) - cg->compPointerYaw);
            dist = Vec3Length(delta);

            newColor[0] = color[0];
            newColor[1] = color[1];
            newColor[2] = color[2];
            newColor[3] = dist;
            if (newColor[3] > cg_hudObjectiveMaxRange->current.decimal)
                newColor[3] = cg_hudObjectiveMaxRange->current.decimal;
            else if (newColor[3] < cg_hudCompassMaxRange->current.decimal)
                newColor[3] = cg_hudCompassMaxRange->current.decimal;
            if (cg_hudObjectiveMaxRange->current.decimal - cg_hudCompassMaxRange->current.decimal != 0.0f)
            {
                newColor[3] -= cg_hudCompassMaxRange->current.decimal;
                newColor[3] /= cg_hudObjectiveMaxRange->current.decimal - cg_hudCompassMaxRange->current.decimal;
                newColor[3] = (cg_hudObjectiveMinAlpha->current.decimal - 1.0f) * newColor[3] + 1.0f;
            }
            else
            {
                newColor[3] = 0.0f;
            }

            if (dist > cg_hudCompassMaxRange->current.decimal)
                dist = cg_hudCompassMaxRange->current.decimal;
            else if (dist < cg_hudCompassMinRange->current.decimal)
                dist = cg_hudCompassMinRange->current.decimal;
            if (cg_hudCompassMaxRange->current.decimal - cg_hudCompassMinRange->current.decimal != 0.0f)
            {
                radiusScale = (dist - cg_hudCompassMinRange->current.decimal) / (cg_hudCompassMaxRange->current.decimal - cg_hudCompassMinRange->current.decimal);
                radiusScale = (1.0f - cg_hudCompassMinRadius->current.decimal) * radiusScale;
                radiusScale = radiusScale + cg_hudCompassMinRadius->current.decimal;
                CG_CompassApplyPointerRadiusScale(&radiusScale);
            }
            else
            {
                radiusScale = 0.0f;
            }

            FastSinCos((objectiveYaw * 0.017453292f), &s, &c);
            w = cg_hudCompassSize->current.decimal * 16.0f;
            h = cg_hudCompassSize->current.decimal * 16.0f;
            x = centerX - w * 0.5f - s * radiusScale;
            y = centerY - h * 0.5f - c * radiusScale;

            icon = CG_ObjectiveIcon(obj->icon, 0);
            if (fadeAlpha < newColor[3])
                newColor[3] = fadeAlpha;
            UI_DrawHandlePic(x, y, w, h, rect->horzAlign, rect->vertAlign, newColor, icon);

            numRings = cg_hudObjectiveNumRings->current.integer;
            if (numRings <= 0)
                continue;
            totalRingTime = cg_hudObjectiveRingTime->current.integer;
            if (totalRingTime <= 0)
                continue;
            if (obj->ringTime <= -1 || obj->ringTime + totalRingTime <= cg->time)
                continue;

            ringLen = (float)totalRingTime / (float)numRings;
            ringTime = (float)(cg->time - obj->ringTime);
            CG_MenuShowNotify(2);
            curRing = 0;
            while (ringTime > ringLen)
            {
                ringTime -= ringLen;
                curRing++;
            }
            ringFrac = ringTime / ringLen;
            if (ringFrac > 0.5f)
                newColor[3] = 1.0f - (ringFrac - 0.5f) * 2.0f;
            else
                newColor[3] = ringFrac * 2.0f;
            if (fadeAlpha < newColor[3])
                newColor[3] = fadeAlpha;
            ringSize = cg_hudObjectiveRingSize->current.decimal * ringFrac;
            if (curRing)
                ringSize *= 0.5f;
            w = cg_hudCompassSize->current.decimal * ringSize;
            h = cg_hudCompassSize->current.decimal * ringSize;
            x = centerX - w * 0.5f - s * radiusScale;
            y = centerY - h * 0.5f - c * radiusScale;
            UI_DrawHandlePic(x, y, w, h, rect->horzAlign, rect->vertAlign, newColor, CG_ObjectiveIcon(obj->icon, 1));
        }
    }
}
#pragma optimize("", on)

static void CG_UpdateCursorHints(void)
{
    if (cg->nextSnap->ps.cursorHint)
    {
        cg->cursorHintTime = cg->time;
        cg->cursorHintFade = cg_hintFadeTime->current.integer;
        cg->cursorHintIcon = cg->nextSnap->ps.cursorHint;
        cg->cursorHintString = cg->nextSnap->ps.cursorHintString;
    }
}

static const char *CG_GetWeaponUseString(void)
{
    WeaponDef *weapDef;
    int weaponIndex;
    const char *displayString;
    char binding[0x100];

    weapDef = (WeaponDef *)BG_GetWeaponDef(cg->cursorHintIcon - 4);
    weaponIndex = cg->cursorHintIcon - 4;
    GetKeyBindingLocalizedString("+activate", binding);

    if (BG_DoesWeaponNeedSlot(weaponIndex) && !BG_GetEmptySlotForWeapon(&cg->predictedPlayerState, weaponIndex))
    {
        if (((WeaponDef *)BG_GetWeaponDef(cg->predictedPlayerState.weapon))->weaponSlot == weapDef->weaponSlot)
        {
            if (cg->predictedPlayerState.weapon == weaponIndex)
                return NULL;
        }
        else if ((signed char)cg->predictedPlayerState.weaponslots[weapDef->weaponSlot] == weaponIndex)
        {
            return NULL;
        }
        displayString = UI_SafeTranslateString("PLATFORM_SWAPWEAPONS");
    }
    else
    {
        displayString = UI_SafeTranslateString("PLATFORM_PICKUPNEWWEAPON");
    }

    return UI_ReplaceConversionString(displayString, binding);
}

const char *CG_GetUseString(void)
{
    const char *displayString;
    char binding[0x100];

    displayString = CL_GetConfigString(cg->cursorHintString + 0x4cd);
    if (!displayString || !*displayString) {
        return 0;
    }

    if (!GetKeyBindingLocalizedString("+activate", binding)) {
        I_strncpyz(binding, UI_SafeTranslateString("KEY_USE"), sizeof(binding));
    }

    return UI_ReplaceConversionString(SEH_LocalizeTextMessage(displayString, "Hint String", (msgLocErrType_t)0), binding);
}

static void CG_DrawCursorhint(const rectDef_t *rect, struct Font_s *font, float fontscale, int textStyle)
{
    Material *hintIcon;
    float *fadeColor;
    float scale;
    float halfscale;
    float widthScale;
    float widthOfs;
    const char *text;
    float textWidth;
    float textHeight;
    float x;
    float y;
    char binding[0x100];

    if (!cg_cursorHints->current.integer)
        return;

    if (CG_IsHudHidden())
        return;

    CG_UpdateCursorHints();

    hintIcon = cgs->media.hintMaterials[cg->cursorHintIcon];
    if (!hintIcon)
        return;

    fadeColor = CG_FadeColor(cg->cursorHintTime, cg->cursorHintFade, 100);
    if (!fadeColor)
    {
        cg->cursorHintIcon = 0;
        return;
    }

    Controls_GetConfig();

    widthScale = 1.0f;
    widthOfs = 0.0f;

    if (cg_cursorHints->current.integer >= 3)
    {
        halfscale = 0.0f;
        scale = 0.0f;
    }
    else
    {
        if (cg_cursorHints->current.integer == 2)
            scale = (float)(cg->cursorHintTime % 1000) / 100.0f;
        else
            scale = 10.0f * ((sinf((float)cg->time / 150.0f) + 1.0f) * 0.5f);
        halfscale = scale * 0.5f;
    }

    if (cg->cursorHintIcon >= 5 && cg->cursorHintIcon <= 132)
    {
        if (((WeaponDef *)BG_GetWeaponDef(cg->cursorHintIcon - 4))->wideListIcon)
        {
            widthScale = 2.0f;
            widthOfs = rect->w * -0.5f;
        }

        if (((WeaponDef *)BG_GetWeaponDef(cg->cursorHintIcon - 4))->weaponClass == 7)
        {
            if (cg->cursorHintString < 0)
                goto draw_icon;
            text = CG_GetUseString();
        }
        else
        {
            text = CG_GetWeaponUseString();
        }
    }
    else if (cg->cursorHintString >= 0)
    {
        text = CG_GetUseString();
    }
    else if (cg->cursorHintIcon == 3)
    {
        const char *str;
        GetKeyBindingLocalizedString("+activate", binding);
        str = UI_SafeTranslateString("PLATFORM_PICKUPHEALTH");
        text = UI_ReplaceConversionString(str, binding);
    }
    else
    {
        goto draw_icon;
    }

    if (text && *text)
    {
        textWidth = (float)UI_TextWidth(text, 0, font, fontscale);
        textHeight = (float)UI_TextHeight(font, fontscale);
        x = (((widthScale * rect->w)) + textWidth + scale) * -0.5f;
        y = rect->y - rect->h * 0.5f;
        UI_DrawText(text, 0x7fffffff, font, x, textHeight * 0.5f + rect->y,
                    rect->horzAlign, rect->vertAlign, fontscale, fadeColor, textStyle);
        UI_DrawHandlePic(x + textWidth, y, widthScale * rect->w + scale, (float)((double)rect->h) + scale, 2, 2, fadeColor, hintIcon);
        return;
    }

draw_icon:
    UI_DrawHandlePic(rect->x - (halfscale + rect->w + widthOfs) * 0.5f, rect->y - halfscale, widthScale * rect->w + scale,
                     (float)((double)rect->h) + scale, rect->horzAlign, rect->vertAlign, fadeColor, hintIcon);
}

void CG_DrawHoldBreathHint(const rectDef_t *rect, struct Font_s *font, float fontscale, int textStyle)
{
    static const float color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    playerState_t *ps;
    WeaponDef *weaponDef;
    char binding[256];
    const char *text;
    int textWidth;
    float x;

    if (!cg_drawBreathHint->current.boolean) {
        return;
    }

    if (CG_IsHudHidden() || cg->showScores || cg_paused->current.integer) {
        return;
    }

    ps = &cg->predictedPlayerState;
    if (ps->pm_flags & 0x4000) {
        return;
    }

    weaponDef = (WeaponDef *)BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(ps));
    if (!weaponDef->adsOverlayReticle || weaponDef->weaponClass == 9) {
        return;
    }

    if (ps->fWeaponPosFrac != 1.0f) {
        return;
    }

    Controls_GetConfig();
    if (!GetKeyBindingLocalizedString("+holdbreath", binding)) {
        if (!GetKeyBindingLocalizedString("+melee_breath", binding)) {
            GetKeyBindingLocalizedString("+breath_binoculars", binding);
        }
    }

    text = UI_ReplaceConversionString(UI_SafeTranslateString("PLATFORM_HOLD_BREATH"), binding);
    textWidth = UI_TextWidth(text, 0, font, fontscale);
    x = rect->x - (float)I_fround(textWidth * 0.5f);

    UI_DrawText(
        text,
        0x7fffffff,
        font,
        x,
        rect->y,
        rect->horzAlign,
        rect->vertAlign,
        fontscale,
        color,
        textStyle);
}

void CG_DrawMantleHint(const rectDef_t *rect, struct Font_s *font, float fontscale, int textStyle)
{
    static const float color[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    char binding[0x100];
    const char *text;
    float length;
    float height;
    float x;

    if (!cg_drawMantleHint->current.boolean) {
        return;
    }

    if (CG_IsHudHidden() || cg->showScores || cg_paused->current.integer) {
        return;
    }

    if (!(*(byte *)&cg->predictedPlayerState.mantleState.flags & 8)) {
        return;
    }

    Controls_GetConfig();
    if (!GetKeyBindingLocalizedString("+gostand", binding)) {
        GetKeyBindingLocalizedString("+moveup", binding);
    }

    text = UI_ReplaceConversionString(UI_SafeTranslateString("PLATFORM_MANTLE"), binding);
    length = (float)UI_TextWidth(text, 0, font, fontscale);
    height = (float)UI_TextHeight(font, fontscale);
    x = (length + rect->w) * -0.5f + rect->x;

    UI_DrawText(
        text,
        0x7fffffff,
        font,
        x,
        height * 0.5f + rect->y,
        rect->horzAlign,
        rect->vertAlign,
        fontscale,
        color,
        textStyle);

    UI_DrawHandlePic(
        x + length,
        -(rect->h * 0.5f) + rect->y,
        rect->w,
        rect->h,
        2,
        2,
        color,
        cgs->media.mantleHint);
}

static void CG_DrawSaving(const rectDef_t *rect, vec_t *color, Material *material)
{
    if (!material)
        material = CL_RegisterMaterialNoMip("$default", 3);

    if (cg->isSaving)
        CL_DrawStretchPic(rect->x, rect->y, rect->w, rect->h, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);
}

// Unused; original name unknown.
int CG_Stub(void)
{
    return 0;
}

static void CG_DrawTankBody(const rectDef_t *rect, Material *material, vec_t *color)
{
    centity_t *cent;
    float angle;

    if (!(cg->predictedPlayerState.eFlags & 0x20000) || (cg->predictedPlayerState.eFlags & 0x80000))
        return;

    cent = &cg_entities[cg->predictedPlayerState.viewlocked_entNum];
    if (cent->nextState.eType != 12 || !(cent->nextState.eFlags & 0x10000))
        return;

    angle = AngleSubtract(cg->refdefViewAngles[1], cent->lerpAngles[1]);
    CG_DrawRotatedPic(rect->x + (cg_hudCompassSize->current.decimal - 1.0f) * cgs->compassWidth * 0.7f, rect->y, rect->w, rect->h,
                      rect->horzAlign, rect->vertAlign, angle, color, material);
}

static void CG_DrawDeadQuote(const rectDef_t *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, float text_x, float text_y)
{
    const dvar_t *deadquoteDvar;
    const char *unlocalizedQuote;
    const char *deadquote;
    float alpha;
    rectDef_s textRect;

    if (!cg->deadquoteStartTime || cg->deadquoteStartTime >= cg->time)
        return;

    if (cg->time <= cg->deadquoteStartTime + hud_deathQuoteFadeTime->current.integer && hud_deathQuoteFadeTime->current.integer > 0)
        alpha = (float)(cg->time - cg->deadquoteStartTime) / (float)hud_deathQuoteFadeTime->current.integer;
    else
        alpha = 1.0f;
    color[3] = alpha;

    deadquoteDvar = Dvar_FindMalleableVar("ui_deadquote");
    if (!deadquoteDvar)
        return;

    unlocalizedQuote = deadquoteDvar->current.string;
    if (*unlocalizedQuote == '@')
        unlocalizedQuote++;
    deadquote = SEH_LocalizeTextMessage(unlocalizedQuote, "game message", (msgLocErrType_t)0);
    UI_DrawWrappedText(deadquote, rect, 0, font, rect->x + text_x, rect->y + text_y, rect->horzAlign, rect->vertAlign,
                       scale, color, textStyle, 1, &textRect);
}

static void CG_DrawTankBarrel(const rectDef_t *rect, Material *material, vec_t *color)
{
    centity_t *cent;
    struct DObj_s *obj;
    float tagMtx[4][3];
    vec3_t angles;
    float x;
    float y;
    float h;
    float w;
    vec2_t xy[4];

    if (!(cg->predictedPlayerState.eFlags & 0x20000) || (cg->predictedPlayerState.eFlags & 0x80000))
        return;

    cent = &cg_entities[cg->predictedPlayerState.viewlocked_entNum];
    if (cent->nextState.eType != 12 || !(cent->nextState.eFlags & 0x10000))
        return;

    obj = Com_GetClientDObj(cent->nextState.number, 0);
    if (!obj)
        return;
    if (!CG_DObjGetWorldTagMatrix(cent, obj, scr_const.tag_turret, tagMtx))
        return;

    AxisToAngles(tagMtx, angles);

    x = rect->x + (cg_hudCompassSize->current.decimal - 1.0f) * cgs->compassWidth * 0.7f;
    y = rect->y;
    w = rect->w;
    h = rect->h;
    CalcScreenPlacement(&x, &y, &w, &h, rect->horzAlign, rect->vertAlign);

    xy[0][0] = w * 0.5f;
    xy[0][1] = -(h * 0.75f);
    xy[1][0] = -(w * 0.5f);
    xy[1][1] = -(h * 0.75f);
    xy[2][0] = -(w * 0.5f);
    xy[2][1] = h * 0.25f;
    xy[3][0] = w * 0.5f;
    xy[3][1] = h * 0.25f;
    CG_DrawRotatedQuadPic(x, y, xy, AngleSubtract(cg->refdefViewAngles[1], angles[1]), color, material);
}

static void CG_DrawHudPic(const rectDef_t *rect, Material *material, const vec_t *color)
{
    CL_DrawStretchPic(rect->x, rect->y, rect->w, rect->y, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);
}

static void CG_DrawInvalidCmdHint(const rectDef_t *rect, struct Font_s *font, float fontscale, vec_t *color, int textStyle)
{
    const char *string;
    int blinkInterval;

    string = NULL;

    if (cg->invalidCmdHintTime + cg_invalidCmdHintDuration->current.integer < cg->time)
        cg->invalidCmdHintType = INVALID_CMD_NONE;

    switch (cg->invalidCmdHintType)
    {
    case INVALID_CMD_NONE:
        return;
    case INVALID_CMD_NO_AMMO_BULLETS:
        string = UI_SafeTranslateString("WEAPON_NO_AMMO");
        break;
    case INVALID_CMD_NO_AMMO_FRAG_GRENADE:
        string = UI_SafeTranslateString("WEAPON_NO_FRAG_GRENADE");
        break;
    case INVALID_CMD_NO_AMMO_SMOKE_GRENADE:
        string = UI_SafeTranslateString("WEAPON_NO_SMOKE_GRENADE");
        break;
    case INVALID_CMD_STAND_BLOCKED:
        string = UI_SafeTranslateString("GAME_STAND_BLOCKED");
        break;
    case INVALID_CMD_CROUCH_BLOCKED:
        string = UI_SafeTranslateString("GAME_CROUCH_BLOCKED");
        break;
    }

    blinkInterval = cg_invalidCmdHintBlinkInterval->current.integer;
    color[3] = (float)((cg->time - cg->invalidCmdHintTime) % blinkInterval) / (float)blinkInterval;
    UI_DrawText(string, 0x7fffffff, font, rect->x - (float)I_fround(UI_TextWidth(string, 0, font, fontscale) * 0.5f), rect->y,
                rect->horzAlign, rect->vertAlign, fontscale, color, textStyle);
}

void CG_OwnerDraw(float x, float y, float w, float h, int horzAlign, int vertAlign, float text_x, float text_y, int ownerDraw, int ownerDrawFlags, int align, float special, struct Font_s *font, float scale, vec_t *color, Material *material, int textStyle)
{
    rectDef_t rect;

    if (!cg_drawHUD->current.boolean)
        return;

    rect.x = x;
    rect.y = y;
    rect.w = w;
    rect.h = h;
    rect.horzAlign = horzAlign;
    rect.vertAlign = vertAlign;

    switch (ownerDraw)
    {
    case CG_PLAYER_AMMO_BACKDROP:
        CG_DrawPlayerAmmoBackdrop(&rect, color, material);
        break;
    case CG_HOLD_BREATH_HINT:
        CG_DrawHoldBreathHint(&rect, font, scale, textStyle);
        break;
    case CG_DEADQUOTE:
        CG_DrawDeadQuote(&rect, font, scale, color, textStyle, text_x, text_y);
        break;
    case CG_MANTLE_HINT:
        CG_DrawMantleHint(&rect, font, scale, textStyle);
        break;
    case CG_SAVING:
        CG_DrawSaving(&rect, color, material);
        break;
    case CG_CURSORHINT:
        CG_DrawCursorhint(&rect, font, scale, textStyle);
        break;
    case CG_PLAYER_AMMO_VALUE:
    case CG_PLAYER_AMMOCLIP_VALUE:
        CG_DrawPlayerAmmoValue(&rect, font, scale, color, textStyle);
        break;
    case CG_PLAYER_STANCE:
        CG_DrawPlayerStance(&rect, color, font, scale, textStyle);
        break;
    case CG_PLAYER_WEAPON_NAME:
        CG_DrawPlayerWeaponName(&rect, font, scale, color, textStyle);
        break;
    case CG_PLAYER_WEAPON_NAME_BACK:
        CG_DrawPlayerWeaponNameBack(&rect, font, scale, color, material);
        break;
    case CG_PLAYER_WEAPON_MODE_ICON:
        CG_DrawPlayerWeaponModeIcon(&rect, color);
        break;
    case CG_PLAYER_COMPASS:
        CG_DrawPlayerCompass(&rect, material, color);
        break;
    case CG_PLAYER_COMPASS_BACK:
        CG_DrawPlayerCompassBack(&rect, material, color);
        break;
    case CG_PLAYER_COMPASS_POINTERS:
        CG_DrawPlayerCompassPointers(&rect, color);
        break;
    case CG_PLAYER_BAR_HEALTH:
        CG_DrawPlayerBarHealth(&rect, material, color);
        break;
    case CG_PLAYER_BAR_HEALTH_BACK:
        CG_DrawPlayerBarHealthBack(&rect, material, color);
        break;
    case CG_PLAYER_LOW_HEALTH_OVERLAY:
        CG_DrawPlayerLowHealthOverlay(&rect, material, color);
        break;
    case CG_PLAYER_COMPASS_ACTORS:
        CG_DrawCompassActors(&rect, material, color);
        break;
    case CG_PLAYER_COMPASS_TANKS:
        CG_DrawCompassTanks(&rect, material, color);
        break;
    case CG_TANK_BODY_DIR:
        CG_DrawTankBody(&rect, material, color);
        break;
    case CG_TANK_BARREL_DIR:
        CG_DrawTankBarrel(&rect, material, color);
        break;
    case CG_DRAW_SHADER:
        CG_DrawHudPic(&rect, material, color);
        break;
    case CG_OFFHAND_WEAPON_ICON_FRAG:
        CG_DrawOffHandIcon(&rect, scale, color, material, 1);
        break;
    case CG_OFFHAND_WEAPON_AMMO_FRAG:
        CG_DrawOffHandAmmo(&rect, font, scale, color, textStyle, 1);
        break;
    case CG_OFFHAND_WEAPON_NAME_FRAG:
        CG_DrawOffHandName(&rect, font, scale, color, textStyle, 1);
        break;
    case CG_OFFHAND_WEAPON_SELECT_FRAG:
        CG_DrawOffHandHighlight(&rect, scale, color, material, 1);
        break;
    case CG_OFFHAND_WEAPON_ICON_SMOKE:
        CG_DrawOffHandIcon(&rect, scale, color, material, 2);
        break;
    case CG_OFFHAND_WEAPON_AMMO_SMOKE:
        CG_DrawOffHandAmmo(&rect, font, scale, color, textStyle, 2);
        break;
    case CG_OFFHAND_WEAPON_NAME_SMOKE:
        CG_DrawOffHandName(&rect, font, scale, color, textStyle, 2);
        break;
    case CG_OFFHAND_WEAPON_SELECT_SMOKE:
        CG_DrawOffHandHighlight(&rect, scale, color, material, 2);
        break;
    case CG_MISSION_OBJECTIVE_BACKDROP:
        CG_DrawObjectiveBackdrop(color);
        break;
    case CG_MISSION_OBJECTIVE_HEADER:
        CG_DrawObjectiveHeader(&rect, font, scale, color, textStyle);
        break;
    case CG_MISSION_OBJECTIVE_LIST:
        CG_DrawObjectiveList(&rect, font, scale, color, textStyle);
        break;
    case CG_PAUSED_MENU_LINE:
        CG_DrawPausedMenuLine(&rect, font, scale, color, textStyle);
        break;
    case CG_INVALID_CMD_HINT:
        CG_DrawInvalidCmdHint(&rect, font, scale, color, textStyle);
        break;
    }
}

extern displayContextDef_t cgDC;
extern qboolean Menus_OpenByName(displayContextDef_t *dc, const char *p);

void CG_ShowResponseHead(void)
{
    Menus_OpenByName(&cgDC, "voiceMenu");
    cg->voiceTime = cg->time;
}

void CG_ArchiveState(MemoryFile *memFile)
{

    ((MemoryFileArchiveProc)memFile->archiveProc)(memFile, 4, (byte *)&cg->healthFadeTime);
    ((MemoryFileArchiveProc)memFile->archiveProc)(memFile, 4, (byte *)&cg->ammoFadeTime);
    ((MemoryFileArchiveProc)memFile->archiveProc)(memFile, 4, (byte *)&cg->stanceFadeTime);
    ((MemoryFileArchiveProc)memFile->archiveProc)(memFile, 4, (byte *)&cg->compassFadeTime);
    ((MemoryFileArchiveProc)memFile->archiveProc)(memFile, 4, (byte *)&cg->offhandFadeTime);
}
