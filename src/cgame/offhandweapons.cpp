#include "cg_local.h"
#include <string.h>
extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];
extern scr_const_t scr_const;

extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern int BG_GetFirstAvailableOffhand(const playerState_t *ps, int offhandClass);
extern int BG_GetFirstEquippedOffhand(const playerState_t *ps, int offhandClass);
extern bool CG_IsHudHidden(void);
extern float CG_FadeHudMenu(const dvar_t *fadeDvar, int displayStartTime, int duration);
extern void UI_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style);
extern const char *UI_SafeTranslateString(const char *str);
extern int CG_PlayEntitySoundAlias(int entNum, snd_alias_list_t *aliasList);
extern int CG_PlaySoundAlias(int entNum, const float *origin, snd_alias_list_t *aliasList);
extern int CG_DObjGetViewModelTagPos(struct DObj_s *dobj, unsigned int tag, float *origin);
extern void BG_EvaluateTrajectory( const trajectory_t *tr, int atTime, vec3_t result );
extern WeaponDef * BG_GetWeaponDef(int iWeapon);
extern int BG_GetNumWeapons(void);
extern int BG_ClipForWeapon(int weaponIndex);
extern void CG_MenuShowNotify(int type);
extern void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const float *color, Material *material);
extern float floorf(float x);
extern float cosf(float x);
extern "C" char *va( const char *format, ... );
extern void Com_Printf(const char *fmt, ...);

extern const dvar_t *hud_fade_offhand;

static const char *offhandStrings[3] = {
    "",
    "WEAPON_FRAGGRENADE",
    "WEAPON_SMOKEGRENADE",
};
static const dvar_t *hud_flash_time_offhand;
static const dvar_t *hud_flash_period_offhand;
// original name unknown
int offUnref30, offUnref2, offUnref5, offUnref10;

void CG_OffhandRegisterDvars(void);
void CG_DrawOffHandName(UiRectangle *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, int weaponType);
void CG_PrepOffHand(entityState_t *ent, int event, int eventParam);
void CG_UseOffHand(entityState_t *ent, int event, int eventParam);
void CG_SetEquippedOffHand(int offHandIndex);
void CG_SwitchOffHandCmd(void);
void CG_DrawOffHandIcon(UiRectangle *rect, float scale, vec_t *color, Material *material, int weaponType);
void CG_DrawOffHandHighlight(UiRectangle *rect, float scale, vec_t *color, Material *material, int weaponType);
void CG_DrawOffHandAmmo(UiRectangle *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, int weaponType);

void CG_OffhandRegisterDvars(void)
{
    hud_flash_time_offhand = Dvar_RegisterFloat("hud_flash_time_offhand", 2.0f, 0.0f, 30.0f, 0x1001);
    hud_flash_period_offhand = Dvar_RegisterFloat("hud_flash_period_offhand", 0.5f, 0.0f, 30.0f, 0x1001);
}

static int GetBestOffhand(int offhandClass)
{
    int newOffhand;

    newOffhand = BG_GetFirstAvailableOffhand(&cg->predictedPlayerState, offhandClass);
    if (!newOffhand)
        newOffhand = BG_GetFirstEquippedOffhand(&cg->predictedPlayerState, offhandClass);
    return newOffhand;
}

static bool IsOffHandDisplayVisible(void)
{
    if (cg->predictedPlayerState.pm_type >= 4)
        return 0;
    if ((cg->predictedPlayerState.eFlags & 0x20000) && !(cg->predictedPlayerState.eFlags & 0x80000))
        return 0;
    if (CG_IsHudHidden())
        return 0;
    if (!cg->offhandFadeTime)
        return 0;
    return 1;
}

void CG_DrawOffHandIcon(UiRectangle *rect, float scale, vec_t *color, Material *material, int weaponType)
{
    float drawColor[4];
    int weapIndex;
    Material *iconMaterial;

    if (!IsOffHandDisplayVisible())
        return;
    {
        int newOffhand;

        newOffhand = GetBestOffhand(weaponType);
        if (!newOffhand)
            return;
    }

    drawColor[3] = CG_FadeHudMenu(hud_fade_offhand, cg->offhandFadeTime, I_fround(hud_fade_offhand->current.value * 1000.0f));
    if (drawColor[3] == 0.0f)
        return;

    *(int *)&drawColor[0] = *(int *)&color[0];
    *(int *)&drawColor[1] = *(int *)&color[1];
    *(int *)&drawColor[2] = *(int *)&color[2];

    weapIndex = cg->equippedOffHand;
    if (weapIndex && BG_GetWeaponDef(weapIndex)->offhandClass != weaponType)
        weapIndex = 0;
    if (!weapIndex) {
        weapIndex = GetBestOffhand(weaponType);
        if (!weapIndex)
            return;
    }

    iconMaterial = ((cg_weaponsArray))[weapIndex].hHudIcon;

    UI_DrawHandlePic(rect->x, rect->y, rect->w,
                     rect->h, rect->horzAlign, rect->vertAlign,
                     drawColor, iconMaterial);
}

static void OffHandFlash(const float *baseColor, float *outColor)
{
    float flashTime;

    outColor[0] = baseColor[0];
    outColor[1] = baseColor[1];
    outColor[2] = baseColor[2];
    outColor[3] = baseColor[3];
    flashTime = (float)(cg->time - cg->offhandFlashTime) * 0.001f;
    if (flashTime < hud_flash_time_offhand->current.value)
        outColor[3] = baseColor[3] * ((cos(flashTime / hud_flash_period_offhand->current.value * 6.2831855f) + 1.0f) * 0.5f);
}

static int CalcOffHandAmmo(int weaponType)
{
    int ammoCount;
    int weapCount;
    int i;

    ammoCount = 0;
    weapCount = BG_GetNumWeapons();
    for (i = 1; i <= weapCount; i++) {
        if ((cg->predictedPlayerState.weapons[i >> 5] & (1 << (i & 0x1f)))
            && ((WeaponDef *)BG_GetWeaponDef(i))->offhandClass == weaponType)
            ammoCount += cg->predictedPlayerState.ammoclip[BG_ClipForWeapon(i)];
    }
    return ammoCount;
}

void CG_DrawOffHandHighlight(UiRectangle *rect, float scale, vec_t *color, Material *material, int weaponType)
{
    float drawColor[4];
    float flashColor[4];

    if (!IsOffHandDisplayVisible())
        return;
    {
        int newOffhand;

        newOffhand = GetBestOffhand(weaponType);
        if (!newOffhand)
            return;
    }
    if (!cg->equippedOffHand)
        return;

    drawColor[3] = CG_FadeHudMenu(hud_fade_offhand, cg->offhandFadeTime, I_fround(hud_fade_offhand->current.value * 1000.0f));
    if (drawColor[3] == 0.0f)
        return;
    if (weaponType != ((WeaponDef *)BG_GetWeaponDef(cg->equippedOffHand))->offhandClass)
        return;

    if (!CalcOffHandAmmo(weaponType)) {
        drawColor[0] = 0.89f;
        drawColor[1] = 0.18f;
        drawColor[2] = 0.01f;
    } else {
        *(int *)&drawColor[0] = *(int *)&color[0];
        *(int *)&drawColor[1] = *(int *)&color[1];
        *(int *)&drawColor[2] = *(int *)&color[2];
    }
    OffHandFlash(drawColor, flashColor);
    UI_DrawHandlePic(rect->x, rect->y, rect->w,
                     rect->h, rect->horzAlign, rect->vertAlign,
                     flashColor, material);
}

void CG_DrawOffHandAmmo(UiRectangle *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, int weaponType)
{
    float drawColor[4];
    int ammoCount;
    char *ammoCountString;

    if (!IsOffHandDisplayVisible())
        return;
    {
        int newOffhand;

        newOffhand = GetBestOffhand(weaponType);
        if (!newOffhand)
            return;
    }

    drawColor[3] = CG_FadeHudMenu(hud_fade_offhand, cg->offhandFadeTime, I_fround(hud_fade_offhand->current.value * 1000.0f));
    if (drawColor[3] == 0.0f)
        return;

    ammoCount = CalcOffHandAmmo(weaponType);
    ammoCountString = va("%i", ammoCount);
    if (!ammoCount) {
        drawColor[0] = 0.89f;
        drawColor[1] = 0.18f;
        drawColor[2] = 0.01f;
    } else {
        *(int *)&drawColor[0] = *(int *)&color[0];
        *(int *)&drawColor[1] = *(int *)&color[1];
        *(int *)&drawColor[2] = *(int *)&color[2];
    }

    UI_DrawText(ammoCountString, 0x7fffffff, font,
                rect->x, rect->y,
                rect->horzAlign, rect->vertAlign,
                scale, drawColor, textStyle);
}

void CG_DrawOffHandName(UiRectangle *rect, struct Font_s *font, float scale, vec_t *color, int textStyle, int weaponType)
{
    const dvar_t *hud;
    float drawColor[4];
    const char *text;
    int weapon;
    int time;

    if (!IsOffHandDisplayVisible())
        return;

    weapon = BG_GetFirstAvailableOffhand( (const playerState_t *)((void *)&cg->predictedPlayerState), weaponType);
    if (weapon == 0) {
        weapon = BG_GetFirstEquippedOffhand( (const playerState_t *)((void *)&cg->predictedPlayerState), weaponType);
        if (weapon == 0)
            return;
    }

    hud = hud_fade_offhand;

    time = I_fround(hud->current.value * 1000.0f);
    drawColor[3] = CG_FadeHudMenu( (const dvar_t *)((void *)hud), cg->offhandFadeTime, time);

    if (drawColor[3] == 0.0f)
        return;

    *(int *)&drawColor[0] = *(int *)&color[0];
    *(int *)&drawColor[1] = *(int *)&color[1];
    *(int *)&drawColor[2] = *(int *)&color[2];

    text = UI_SafeTranslateString(offhandStrings[weaponType]);

    UI_DrawText(text, 0x7fffffff, font,
                rect->x, rect->y,
                rect->horzAlign, rect->vertAlign,
                scale, drawColor, textStyle);
}

void CG_SwitchOffHandCmd(void)
{
    int currentWeapon;
    void *weapDef;
    int newWeapon;

    currentWeapon = cg->equippedOffHand;

    if (currentWeapon == 0)
        return;

    weapDef = BG_GetWeaponDef(currentWeapon);
    newWeapon = BG_GetFirstAvailableOffhand( (const playerState_t *)((void *)&cg->predictedPlayerState), ((WeaponDef *)weapDef)->offhandClass);

    if (newWeapon == 0)
        return;

    CG_SetEquippedOffHand(newWeapon);
}

void CG_PrepOffHand(entityState_t *ent, int event, int eventParam)
{
    weaponInfo_s *weapInfo;

    weapInfo = &cg_weaponsArray[eventParam];
    if (weapInfo->pullbackSound)
        CG_PlayEntitySoundAlias(ent->number, weapInfo->pullbackSound);
}

void CG_UseOffHand(entityState_t *ent, int event, int eventParam)
{
    weaponInfo_s *weapInfo;
    struct DObj_s *obj;
    vec3_t origin;

    weapInfo = &cg_weaponsArray[eventParam];
    if (!weapInfo->flashSound)
        return;

    obj = weapInfo->viewModelDObj;
    if (!obj || !CG_DObjGetViewModelTagPos(obj, scr_const.tag_flash, origin))
        BG_EvaluateTrajectory(&ent->pos, cg->time, origin);

    CG_PlaySoundAlias(ent->number, origin, weapInfo->flashSound);
}

void CG_SetEquippedOffHand(int offHandIndex)
{
    cg->equippedOffHand = offHandIndex;
    CG_MenuShowNotify(4);
}

