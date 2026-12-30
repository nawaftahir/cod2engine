extern void Com_Printf(const char *fmt, ...);
#include "cg_local.h"
#include "../client/client.h"

extern ALIGNED(128) weaponInfo_t cg_weaponsArray[];
extern displayContextDef_t cgDC;

extern clientStatic_t cls;
extern const dvar_t *cg_hudDamageIconHeight;
extern const dvar_t *cg_hudDamageIconInScope;
extern const dvar_t *cg_hudDamageIconOffset;
extern const dvar_t *cg_hudDamageIconWidth;
extern const dvar_t *cg_hudGrenadeIconHeight;
extern const dvar_t *cg_hudGrenadeIconInScope;
extern const dvar_t *cg_hudGrenadeIconMaxHeight;
extern const dvar_t *cg_hudGrenadeIconMaxRange;
extern const dvar_t *cg_hudGrenadeIconOffset;
extern const dvar_t *cg_hudGrenadeIconWidth;
extern const dvar_t *cg_hudGrenadePointerHeight;
extern const dvar_t *cg_hudGrenadePointerPivot;
extern const dvar_t *cg_hudGrenadePointerPulseFreq;
extern const dvar_t *cg_hudGrenadePointerPulseMax;
extern const dvar_t *cg_hudGrenadePointerPulseMin;
extern const dvar_t *cg_hudGrenadePointerWidth;
extern void CalcScreenX(float *x, int align);
extern void CalcScreenY(float *y, int align);
extern const dvar_t *cg_centertime;
extern const dvar_t *cg_crosshairAlpha;
extern const dvar_t *cg_crosshairAlphaMin;
extern const dvar_t *cg_crosshairDynamic;
extern const dvar_t *cg_crosshairEnemyColor;
extern const dvar_t *cg_draw2D;
extern const dvar_t *cg_drawCrosshair;
extern const dvar_t *cg_drawFPS;
extern const dvar_t *cg_drawGun;
extern const dvar_t *cg_drawMaterial;
extern const dvar_t *cg_drawScriptUsage;
extern const dvar_t *cg_drawSoundOverlay;
extern const dvar_t *cg_drawTurretCrosshair;
extern const dvar_t *cg_minicon;
extern const dvar_t *cg_paused;
extern const dvar_t *cg_drawpaused;
extern const dvar_t *cg_drawHUD;
extern const dvar_t *cg_subtitleCharHeight;
extern const dvar_t *cg_subtitlePosX;
extern const dvar_t *cg_subtitlePosY;
extern const dvar_t *cg_subtitles;

extern const dvar_t *hud_fade_ammodisplay;
extern const dvar_t *hud_fade_compass;
extern const dvar_t *hud_fade_healthbar;
extern const dvar_t *hud_fade_offhand;
extern const dvar_t *hud_fade_stance;
extern const dvar_t *hud_health_startpulse_injured;

extern void CG_DrawHudElems(qboolean foreground);
extern qboolean CG_DrawScoreboard(void);
extern void CL_TrackStatistics(trStatistics_t *pStats);
extern void Con_DrawMiniConsole(int xPos, int yPos, float alpha);
extern void Con_DrawNotify(int xPos, int yPos, float alpha, msgwnd_mode_t mode);
extern void Con_DrawSubtitles(int xPos, int yPos, int charHeight, float alpha, msgwnd_mode_t mode);
extern void Menu_PaintAll(displayContextDef_t *dc);
extern const char *CL_GetConfigString(int index);
extern void Com_SetTimeScale(float timescale);
extern float CG_FadeObjectives(void);
extern void CG_HudMenuShowAllTimed(void);
extern "C" int I_strncmp(const char *s1, const char *s2, int n);
extern float floorf(float x);
extern int stricmp(const char *s1, const char *s2);

static struct trStatistics_t rendererStats;
static int fps_previousTimes[32];
static int fps_index;
static const float cg_statsTextX = 620.0f;
static const vec4_t colorWhiteFaded = { 1.0f, 1.0f, 1.0f, 0.75f };
static const vec4_t colorGreenFaded = { 0.0f, 1.0f, 0.0f, 0.75f };
static const vec4_t colorRedFaded = { 0.75f, 0.25f, 0.0f, 0.75f };

extern const vec_t colorWhite[4];
extern void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material);
extern void CG_DrawStringExt(float x, float y, const char *string, const vec_t *setColor, qboolean forceColor, qboolean shadow, float charHeight, qboolean adjust);
extern void CL_LookupColor(unsigned char c, vec_t *color);
extern "C" char *va( const char *format, ... );
extern unsigned int Scr_GetNumScriptVars(void);
extern unsigned int Scr_GetNumScriptThreads(void);
extern int Scr_GetStringUsage(void);
extern int Sys_Milliseconds(void);
extern int CL_GetCurrentCmdNumber(void);
extern qboolean CL_GetUserCmd(int cmdNumber, usercmd_t *ucmd);
extern void CL_SetUserCmdAimValues(float gunPitch, float gunYaw, float gunXOfs, float gunYOfs, float gunZOfs);
extern void CL_SetUserCmdValue(int weapon, int offHandIndex, float sensitivity);
extern void CL_RenderScene(const refdef_t *fd);
extern qboolean CG_DrawShellShockSavedScreenBlend(const shellshock_parms_t *parms, int start, int duration);
extern void CG_TileClear(void);
extern const char *UI_SafeTranslateString(const char *ref);
extern const char *SEH_LocalizeTextMessage(const char *msg, const char *context, msgLocErrType_t errType);
extern Font_s *UI_GetFontHandle(int fontEnum, float scale);
extern int UI_TextWidth(const char *text, int maxChars, Font_s *font, float scale);
extern int UI_TextHeight(Font_s *font, float fontScale);
extern void UI_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style);
extern int BG_GetViewmodelWeaponIndex(const playerState_t *ps);
extern WeaponDef * BG_GetWeaponDef(int iWeapon);
extern void CL_DrawStretchPic(float x, float y, float w, float h, int horzAlign, int vertAlign, float s1, float t1, float s2, float t2, const vec_t *color, Material *material);
extern void CL_DrawStretchPicPhysical(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const vec_t *color, Material *material);
extern void CalcScreenPlacement(float *x, float *y, float *w, float *h, int horzAlign, int vertAlign);
extern void CG_DrawRotatedPic(float x, float y, float width, float height, int horzAlign, int vertAlign, float angle, const vec_t *color, Material *material);
extern void Con_DrawBoldMessages(int xPos, int yPos, float alpha, msgwnd_mode_t mode);
extern float *CG_FadeColor(int startMsec, int totalMsec, int fadeMsec);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern unsigned int SEH_ReadCharFromString(const char **ppsText, qboolean *pbIsTrailingPunctuation);
extern qboolean CL_PickMaterial(const vec_t *org, const vec_t *dir, char *pszName, char *pszSurfaceFlags, char *pszContents, int iMaxChars);
extern int CG_DrawSmallDevStringColor(float x, float y, const char *s, const vec_t *color, int align);
extern int CG_DrawBigDevStringColor(float x, float y, const char *s, const vec_t *color, int align);
extern int SND_GetSoundOverlay(snd_overlay_type_t type, snd_overlay_info_t *info, int maxcount, int *cpu);
extern const char* Dvar_GetString(const char *dvarName);
extern int Dvar_GetInt(const char *dvarName);
extern bool Dvar_GetBool(const char *dvarName);
extern "C" void AngleVectors( const vec3_t angles, vec3_t forward, vec3_t right, vec3_t up );
extern void VectorSet(vec3_t v, const float x, const float y, const float z);
extern "C" float Vec3Distance(const vec3_t v1, const vec3_t v2);
extern float crandom(void);
extern double sin(double);
extern double tan(double);
extern float GetRealWidthFromVirtualWidth(float width);
extern float GetRealHeightFromVirtualHeight(float height);
extern float GetVirtualWidthFromRealWidth(float width);
extern float GetVirtualHeightFromRealHeight(float height);
extern void BG_GetSpreadForWeapon(const playerState_t *ps, int weaponIndex, float *minSpread, float *maxSpread);
extern void UI_FillRectPhysical(float x, float y, float width, float height, const vec_t *color);
extern void StatMon_GetStatsArray(const statmonitor_t **array, int *count);
extern void CG_DrawRotatedQuadPic(float x, float y, vec2_t *verts, float angle, const vec_t *color, Material *material);
extern void CL_DrawQuadPic(vec2_t *verts, const vec_t *color, Material *material);
extern float vectoyaw( const vec3_t vec );
extern float AngleNormalize360( float angle );
extern float sinf(float);
extern float cosf(float);
extern float fabsf(float);

extern void Menus_CloseByName(displayContextDef_t *dc, const char *p);
extern menuDef_t *Menus_FindByName(displayContextDef_t *dc, const char *name);
extern void Window_AddDynamicFlags(Window *w, const int newFlags);
/* Declared int here, but the real function returns void and takes a Window*. A caller
   does `return Window_RemoveDynamicFlags(..)`, so correcting the signature would change
   that caller's return value -- needs care. */
extern void Window_RemoveDynamicFlags(Window *w, const int newFlags);
extern void CG_MenuShowNotify(int menuToShow);
extern float CG_CalcPlayerHealth(void);
extern byte CG_CheckPlayerForLowAmmo(void);
extern byte CG_CheckPlayerForLowClip(void);

static void CG_DrawScriptUsage(void);
bool CG_GetWeapReticleZoom(float *pfZoom);
void CG_DrawFrameOverlay(float innerLeft, float innerRight, float innerTop, float innerBottom, const vec_t *color, Material *material);
void CG_CheckTimedMenus(void);
static void CG_DrawSoundOverlay(void);
static void CG_DrawMaterial(void);
void CG_ShakeCamera(void);
void CG_DrawActive(void);
static void CG_CalcCrosshairPosition(float *x, float *y);
static float CG_DrawFPS(float y);
void CG_DrawBoldGameMessages(void);
void CG_DrawTurretCrossHair(void);
void CG_StartShakeCamera(float p, int duration, const vec_t *src, float radius);
static float CG_DrawWeapReticle(void);
void CG_DrawCrosshair(void);
void CG_Draw2D(void);

// x87 round with half-way ties broken upward; a macro, the original has no separate function for it
#define CG_ROUND_FPS(dst, x) { float value = (x); const double roundEpsilon = 1.0 / 1073741824.0; int result; __asm fld value __asm fadd roundEpsilon __asm { fistp result } dst = result; }

void CG_DrawScriptUsage(void)
{
    CG_DrawStringExt(480.0f, 80.0f, va("num vars:    %d", Scr_GetNumScriptVars()), colorWhite, 1, 1, 16.0f, 1);
    CG_DrawStringExt(480.0f, 96.0f, va("num threads: %d", Scr_GetNumScriptThreads()), colorWhite, 1, 1, 16.0f, 1);
    CG_DrawStringExt(480.0f, 112.0f, va("string usage: %d", Scr_GetStringUsage()), colorWhite, 1, 1, 16.0f, 1);
}

static float CG_DrawFPS(float y)
{
    const char *s;
    int total;
    int fpsMin;
    int fpsMax;
    int minTime;
    int maxTime;
    static int previous;
    int t, frameTime;
    float variance;
    float average;
    const float *color;
    int i;

    t = Sys_Milliseconds();
    frameTime = t - previous;
    previous = t;

    minTime = 0x7fffffff;
    maxTime = 0;

    fps_previousTimes[fps_index % 32] = frameTime;
    fps_index++;
    if (fps_index >= 32) {
        total = 0;

        for (i = 0; i < 32; ++i) {
            total += fps_previousTimes[i];

            if (minTime > fps_previousTimes[i])
                minTime = fps_previousTimes[i];

            if (maxTime < fps_previousTimes[i])
                maxTime = fps_previousTimes[i];
        }

        average = (float)total * (1.0f / 32.0f);

        variance = 0.0f;

        for (i = 0; i < 32; ++i)
            variance += fabsf((float)fps_previousTimes[i] - average);

        variance *= 1.0f / 32.0f;

        if (!total)
            total = 1;

        if (minTime <= 0)
            minTime = 1;

        fpsMin = I_fround(1000.0f / (float)maxTime);
        fpsMax = I_fround(1000.0f / (float)minTime);

        if (cg_drawFPS->current.integer > 2)
            s = va("%1.2fmspf(%i-%i)", (float)total * (1.0f / 32.0f), minTime, maxTime);
        else {
            int fpsAvg, fpsVar;

            fpsAvg = I_fround(32000.0f / (float)total);
            fpsVar = I_fround(variance);

            s = va("%ifps(%i-%i,%i)", fpsAvg, fpsMin, fpsMax, fpsVar);
        }

        y += (float)CG_DrawBigDevStringColor(cg_statsTextX, y, s, colorWhiteFaded, 6);

        if (cg_drawFPS->current.integer > 1) {
            if (!stricmp(Dvar_GetString("gfx_driver"), "ogl"))
                return y + (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, "use d3d for stats", colorWhiteFaded, 6);

            CL_TrackStatistics(&rendererStats);
            y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, "scene", colorGreenFaded, 6);

            CG_DrawSmallDevStringColor(cg_statsTextX, y, va("view tris          "), colorWhiteFaded, 6);
            y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, va("%i", rendererStats.c_viewIndexes / 3), colorWhiteFaded, 6);

            if (rendererStats.c_shadowIndexes) {
                CG_DrawSmallDevStringColor(cg_statsTextX, y, va("shadow tris          "), colorWhiteFaded, 6);
                y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, va("%i", rendererStats.c_shadowIndexes / 3), colorWhiteFaded, 6);
            }

            CG_DrawSmallDevStringColor(cg_statsTextX, y, va("raw geo tris          "), colorWhiteFaded, 6);
            y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, va("%i", rendererStats.c_indexes / 3), colorWhiteFaded, 6);

            CG_DrawSmallDevStringColor(cg_statsTextX, y, va("raw fx tris          "), colorWhiteFaded, 6);
            y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, va("%i", rendererStats.c_fxIndexes / 3), colorWhiteFaded, 6);

            CG_DrawSmallDevStringColor(cg_statsTextX, y, va("prim          "), colorWhiteFaded, 6);
            y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, va("%i", rendererStats.c_batches), colorWhiteFaded, 6);

            y += (float)CG_DrawSmallDevStringColor(cg_statsTextX, y, "level", colorGreenFaded, 6);

            CG_DrawSmallDevStringColor(cg_statsTextX, y, va("tex      "), colorWhiteFaded, 6);
            y += (float)CG_DrawSmallDevStringColor(
                cg_statsTextX, y, va("%d", rendererStats.c_imageUsage.total / (1024 * 1024)), colorWhiteFaded, 6);

            if (rendererStats.c_imageUsage.minspec <= 48 * 1024 * 1024) {
                color = colorWhiteFaded;
                s = va("min pc tex      ");
            } else {
                color = colorRedFaded;
                s = va("min pc tex (%g)      ", 48.0);
            }

            CG_DrawSmallDevStringColor(cg_statsTextX, y, s, color, 6);
            y += (float)CG_DrawSmallDevStringColor(
                cg_statsTextX, y, va("%d", rendererStats.c_imageUsage.minspec / (1024 * 1024)), color, 6);

            CG_DrawSmallDevStringColor(cg_statsTextX, y, va("lightmap      "), colorWhiteFaded, 6);
            y += (float)CG_DrawSmallDevStringColor(
                cg_statsTextX, y, va("%d", rendererStats.c_imageUsage.lightmap / (1024 * 1024)), colorWhiteFaded, 6);
        }
    }

    return y;
}

static void CG_DrawUpperRight(void)
{
    float y;

    CL_TrackStatistics(0);
    y = 0.0f;
    if (cg_drawFPS->current.integer)
        y = CG_DrawFPS(y);
}

void CG_CenterPrint(const char *str, int charWidth)
{
    const char *s;
    const char *translation;
    unsigned int uiLetter;

    translation = SEH_LocalizeTextMessage(str, "Center Print", (msgLocErrType_t)0);
    I_strncpyz(cg->centerPrint, translation, sizeof(cg->centerPrint));

    cg->centerPrintTime = cg->time;
    cg->centerPrintCharWidth = charWidth;
    cg->centerPrintLines = 1;

    s = cg->centerPrint;
    while (*s) {
        uiLetter = SEH_ReadCharFromString(&s, 0);
        if (uiLetter == '\n') {
            ++cg->centerPrintLines;
            continue;
        }

        if (uiLetter == '\\' && *s == 'n') {
            ++cg->centerPrintLines;
            ++s;
        }
    }
}

static void CG_DrawCenterString(void)
{
    char *start;
    int l;
    int h;
    float x;
    float lineHeight;
    float y;
    float scale;
    float *color;
    Font_s *font;
    char linebuffer[1024];

    if (!cg->centerPrintTime)
        return;
    if (cg_paused->current.integer)
        return;

    color = CG_FadeColor(cg->centerPrintTime, (int)(cg_centertime->current.decimal * 1000.0f), 100);
    if (!color)
        return;

    start = cg->centerPrint;

    scale = cg->centerPrintCharWidth / 32.0f;
    h = UI_TextHeight(UI_GetFontHandle(0, scale), scale);

    y = -(cg->centerPrintLines * (h * 0.5f) + h);
    lineHeight = h * 1.2f;

    while (1)
    {
        for (l = 0; l < 40; l++)
        {
            if (!start[l] || start[l] == '\n' || !I_strncmp(&start[l], "\\n", 1))
                break;
            linebuffer[l] = start[l];
        }
        linebuffer[l] = 0;

        font = UI_GetFontHandle(0, scale);
        x = UI_TextWidth(linebuffer, 0, font, scale);
        x = -(x * 0.5f);
        UI_DrawText(linebuffer, 0x7fffffff, font, x, y, 2, 2, scale, color, 3);

        y += lineHeight;

        while (*start && *start != '\n')
        {
            if (!I_strncmp(start, "\\n", 1))
            {
                start++;
                break;
            }
            start++;
        }
        if (!*start)
            break;
        start++;
    }
}

extern float Vec3Dot(const vec3_t a, const vec3_t b);
#pragma optimize("p", on)
static void CG_CalcCrosshairPosition(float *x, float *y)
{
    vec3_t gunAng;
    vec3_t gunDir;
    float forward;

    // dead reads; they set the dot term order
    forward = cg->refdef.viewaxis[0][2];
    forward = cg->refdef.viewaxis[1][2];
    forward = cg->refdef.viewaxis[2][2];
    gunAng[0] = cg->gunPitch;
    gunAng[1] = cg->gunYaw;
    gunAng[2] = cg->refdefViewAngles[2];
    {
        const float *angles = gunAng;
        float *dir = gunDir;
        float *right = NULL;
        float *up = NULL;
        float angle;
        float sr, sp, sy, cr, cp, cy;

        angle = cg->gunYaw * (float)(3.14159265358979323846 * 2 / 360);
        FastSinCos(angle, &sy, &cy);
        angle = angles[0] * (float)(3.14159265358979323846 * 2 / 360);
        FastSinCos(angle, &sp, &cp);
        dir[0] = cp * cy;
        dir[1] = cp * sy;
        dir[2] = -sp;
        if (right || up) {
            angle = angles[2] * (float)(3.14159265358979323846 * 2 / 360);
            FastSinCos(angle, &sr, &cr);
            if (right) {
                right[0] = -1 * sr * sp * cy + -1 * cr * -sy;
                right[1] = -1 * sr * sp * sy + -1 * cr * cy;
                right[2] = -1 * sr * cp;
            }
            if (up) {
                up[0] = cr * sp * cy + -sr * -sy;
                up[1] = cr * sp * sy + -sr * cy;
                up[2] = cr * cp;
            }
        }
    }

    forward = Vec3Dot(gunDir, cg->refdef.viewaxis[0]);
    if (forward <= 0.0f || cg->refdef.fov_x <= 0.0f || cg->refdef.fov_y <= 0.0f) {
        *x = 0.0f;
        *y = 0.0f;
        return;
    }

    *x = Vec3Dot(gunDir, cg->refdef.viewaxis[1]) / (forward * tan(cg->refdef.fov_x * 0.0087266462f)) * -320.0f;
    *y = Vec3Dot(gunDir, cg->refdef.viewaxis[2]) / (forward * tan(cg->refdef.fov_y * 0.0087266462f)) * -240.0f;
}
#pragma optimize("", on)

bool CG_GetWeapReticleZoom(float *pfZoom)
{
    WeaponDef *weaponDef;
    float zoom;

    weaponDef = (WeaponDef *)BG_GetWeaponDef(BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState));
    zoom = cg->predictedPlayerState.fWeaponPosFrac;
    *pfZoom = 0.0f;

    if (!weaponDef->adsOverlayShader[0] && !weaponDef->adsOverlayReticle)
    {
        return 0;
    }

    if (zoom == 0.0f) {
        return 0;
    }

    if (cg->playerEntity.bPositionToADS) {
        *pfZoom = zoom - (1.0f - weaponDef->adsZoomInFrac);
        if (*pfZoom > 0.0f) {
            *pfZoom /= weaponDef->adsZoomInFrac;
        }
    } else {
        *pfZoom = zoom - (1.0f - weaponDef->adsZoomOutFrac);
        if (*pfZoom > 0.0f) {
            *pfZoom /= weaponDef->adsZoomOutFrac;
        }
    }

    if (*pfZoom <= 0.01f) {
        return 0;
    }

    if (*pfZoom > 1.0f) {
        *pfZoom = 1.0f;
    }

    return 1;
}

void CG_DrawFrameOverlay(float innerLeft, float innerRight, float innerTop, float innerBottom, const vec_t *color, Material *material)
{
    float screenWidth;
    float screenHeight;

    screenWidth = (float)cls.vidConfig.width ;
    screenHeight = (float)cls.vidConfig.height ;

    if (innerLeft > 0.0f) {
        CL_DrawStretchPicPhysical(0.0f, 0.0f, innerLeft, screenHeight, 0.0f, 0.0f, 0.0f, 1.0f, color, material);
    }

    if (innerRight < screenWidth) {
        CL_DrawStretchPicPhysical(innerRight, 0.0f, screenWidth - innerRight, screenHeight, 0.0f, 0.0f, 0.0f, 1.0f, color, material);
    }

    if (innerTop > 0.0f) {
        CL_DrawStretchPicPhysical(innerLeft, 0.0f, innerRight - innerLeft, innerTop, 0.0f, 0.0f, 1.0f, 0.0f, color, material);
    }

    if (innerBottom < screenHeight) {
        CL_DrawStretchPicPhysical(innerLeft, innerBottom, innerRight - innerLeft, screenHeight - innerBottom, 0.0f, 0.0f, 1.0f, 0.0f, color, material);
    }
}

static void CG_DrawAdsOverlay(const WeaponDef *weapDef, int weapIndex, const float *color, const float *crosshairPos)
{
    Material *material;
    vec2_t drawPos;
    vec2_t drawSize;
    int horzAlign;
    int vertAlign;

    material = cg_weaponsArray[weapIndex].hADSOverlay;
    if (!material)
        return;

    horzAlign = 2;
    vertAlign = 2;
    drawSize[0] = weapDef->adsOverlayWidth;
    drawSize[1] = weapDef->adsOverlayHeight;
    if (!(drawSize[0] > 320.0f) && !(drawSize[1] > 240.0f)) {
        drawPos[0] = crosshairPos[0] - drawSize[0];
        drawPos[1] = crosshairPos[1] - drawSize[1];
        CL_DrawStretchPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign,
                          0.0f, 0.0f, 1.0f, 1.0f, color, material);

        drawPos[0] = crosshairPos[0];
        drawPos[1] = crosshairPos[1] - drawSize[1];
        CL_DrawStretchPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign,
                          1.0f, 0.0f, 0.0f, 1.0f, color, material);

        drawPos[0] = crosshairPos[0] - drawSize[0];
        drawPos[1] = crosshairPos[1];
        CL_DrawStretchPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign,
                          0.0f, 1.0f, 1.0f, 0.0f, color, material);

        drawPos[0] = crosshairPos[0];
        drawPos[1] = crosshairPos[1];
        CL_DrawStretchPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign,
                          1.0f, 1.0f, 0.0f, 0.0f, color, material);

        drawPos[0] = crosshairPos[0] - drawSize[0];
        drawPos[1] = crosshairPos[1] - drawSize[1];
        CalcScreenPlacement(&drawPos[0], &drawPos[1], &drawSize[0], &drawSize[1], horzAlign, vertAlign);
        CG_DrawFrameOverlay(drawPos[0], drawPos[0] + drawSize[0] * 2.0f,
                            drawPos[1], drawPos[1] + drawSize[1] * 2.0f, color, material);
    } else {
        drawPos[0] = crosshairPos[0] - (drawSize[0] * 0.5f);
        drawPos[1] = crosshairPos[1] - drawSize[1] * 0.5f;
        CL_DrawStretchPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign,
                          0.0f, 0.0f, 1.0f, 1.0f, color, material);

        CalcScreenPlacement(&drawPos[0], &drawPos[1], &drawSize[0], &drawSize[1], horzAlign, vertAlign);
        CG_DrawFrameOverlay(drawPos[0], drawPos[0] + drawSize[0],
                            drawPos[1], drawPos[1] + drawSize[1], color, material);
    }
}

float CG_DrawWeapReticle(void)
{
    int weapIndex;
    WeaponDef *weapDef;
    float zoomFrac;
    vec4_t color;
    vec2_t crosshairPos;

    if (!CG_GetWeapReticleZoom(&zoomFrac))
        return 1.0f;

    weapIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    weapDef = (WeaponDef *)BG_GetWeaponDef(weapIndex);
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = zoomFrac;
    CG_CalcCrosshairPosition(&crosshairPos[0], &crosshairPos[1]);
    CG_DrawAdsOverlay(weapDef, weapIndex, color, crosshairPos);
    return 1.0f - zoomFrac;
}

static void CG_CalcCrosshairColor(float alpha, float *color)
{
    if (cg->predictedPlayerState.pm_flags & 0x100000) {
        VectorSet(color, 0.25f, 1.0f, 0.25f);
    } else if ((cg->predictedPlayerState.pm_flags & 0x200000) && cg_crosshairEnemyColor->current.boolean) {
        VectorSet(color, 1.0f, 0.25f, 0.25f);
    } else {
        VectorSet(color, 1.0f, 1.0f, 1.0f);
    }
    color[3] = alpha * cg_crosshairAlpha->current.decimal;
}

void CG_DrawTurretCrossHair(void)
{
    int weapIndex;
    weaponInfo_s *weapInfo;
    WeaponDef *weapDef;
    vec4_t color;
    float size;
    float x;
    float y;
    float w;
    float h;
    int horzAlign;
    int vertAlign;

    if (!cg_drawTurretCrosshair->current.boolean || (cg_paused->current.integer && cg_drawpaused->current.boolean))
        return;

    weapIndex = cg_entities[cg->predictedPlayerState.viewlocked_entNum].nextState.weapon;
    if (!weapIndex)
        return;
    weapInfo = &cg_weaponsArray[weapIndex];
    if (!weapInfo->hReticleCenter)
        return;
    if (cg_crosshairAlpha->current.decimal < 0.01f)
        return;

    CG_CalcCrosshairColor(1.0f, color);
    weapDef = (WeaponDef *)BG_GetWeaponDef(weapIndex);
    horzAlign = 2;
    vertAlign = 2;
    size = (float)weapDef->reticleCenterSize;
    h = size;
    w = size;
    y = size * -0.5f;
    x = y;
    CalcScreenPlacement(&x, &y, &w, &h, horzAlign, vertAlign);
    CL_DrawStretchPicPhysical(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color, weapInfo->hReticleCenter);
}

// Original name unknown.
static void CG_DrawVehicleCrossHair(void)
{
    int weapIndex;
    centity_t *cent;
    weaponInfo_s *weapInfo;
    WeaponDef *weapDef;
    vec4_t color;
    float size;
    float x;
    float y;
    float w;
    float h;
    int horzAlign;
    int vertAlign;

    if (cg->predictedPlayerState.weaponstate >= 17 && cg->predictedPlayerState.weaponstate <= 22) {
        CG_DrawWeapReticle();
        return;
    }

    cent = &cg_entities[cg->predictedPlayerState.viewlocked_entNum];
    if (!cent->nextState.weapon)
        return;
    weapIndex = cent->nextState.weapon;
    weapInfo = &cg_weaponsArray[weapIndex];
    if (!weapInfo->hReticleCenter)
        return;
    if (cg_crosshairAlpha->current.decimal < 0.01f)
        return;

    CG_CalcCrosshairColor(1.0f, color);
    weapDef = (WeaponDef *)BG_GetWeaponDef(weapIndex);
    horzAlign = 2;
    vertAlign = 2;
    size = (float)weapDef->reticleCenterSize;
    h = size;
    w = size;
    y = size * -0.5f;
    x = y;
    CalcScreenPlacement(&x, &y, &w, &h, horzAlign, vertAlign);
    CL_DrawStretchPicPhysical(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, color, weapInfo->hReticleCenter);
}

// Unused; original name unknown.
byte CG_CrosshairDisabled(void)
{
    return !cg_drawCrosshair->current.boolean;
}

static bool AllowedToDrawCrosshair(void)
{
    if (cg_paused->current.integer && cg_drawpaused->current.boolean)
        return 0;
    if (!cg_drawCrosshair->current.boolean)
        return 0;
    if (cg->predictedPlayerState.weaponstate == 10 || cg->predictedPlayerState.weaponstate == 11
        || cg->predictedPlayerState.weaponstate == 5 || cg->predictedPlayerState.weaponstate == 1
        || cg->predictedPlayerState.weaponstate == 2)
        return 0;
    return 1;
}

static void CG_DrawAdsAimIndicator(int weapIndex, const WeaponDef *weapDef, const float *color, float centerX, float centerY, float transScale)
{
    Material *material;
    float w;
    int horzAlign;
    int vertAlign;

    if (!cg_drawGun->current.boolean && !(transScale >= 1.0f)) {
        material = cg_weaponsArray[weapIndex].hReticleCenter;
        if (material) {
            horzAlign = 2;
            vertAlign = 2;
            w = 1.5f - transScale; w = w * ((float)weapDef->reticleCenterSize);
            CL_DrawStretchPic(centerX - w * 0.5f, centerY - w * 0.5f, w, w, horzAlign, vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);
        }
    }
}

static void CG_TransitionToAds(const WeaponDef *weapDef, float posLerp, float *transScale, float *transShift)
{
    float f;

    if (cg->playerEntity.bPositionToADS) {
        f = posLerp - (1.0f - weapDef->adsCrosshairInFrac);
        if (!(f > 0.0f))
            return;
        f = f / weapDef->adsCrosshairInFrac;
    } else {
        f = posLerp - (1.0f - weapDef->adsCrosshairOutFrac);
        if (!(f > 0.0f))
            return;
        f = f / weapDef->adsCrosshairOutFrac;
    }

    if (f > 0.0f) {
        *transScale = 1.0f - f * 0.5f;
        float pitchScale = 480.0f / cg->refdef.fov_y;
        *transShift = pitchScale * weapDef->adsAimPitch * f;
    }
}

static void CG_DrawReticleCenter(const WeaponDef *weapDef, int weapIndex, const float *color, float centerX, float centerY, float transScale)
{
    Material *material;
    float drawSize;
    int horzAlign;
    int vertAlign;

    material = cg_weaponsArray[weapIndex].hReticleCenter;
    if (material) {
        horzAlign = 2;
        vertAlign = 2;
        drawSize = (float)weapDef->reticleCenterSize;
        if (weapDef->weaponType == WEAPTYPE_GRENADE && cg->predictedPlayerState.grenadeTimeLeft && weapDef->cookOffHold)
            drawSize = (float)(cg->predictedPlayerState.grenadeTimeLeft % 1000) * 0.01f + drawSize;
        drawSize = drawSize * transScale;
        CL_DrawStretchPic(centerX - drawSize * 0.5f, centerY - drawSize * 0.5f, drawSize, drawSize, horzAlign, vertAlign,
                          0.0f, 0.0f, 1.0f, 1.0f, color, material);
    }
}

static void CG_CalcReticleSpread(const WeaponDef *weapDef, int weapIndex, const float *drawSize, float transScale, float *spread)
{
    float minSpread;
    float maxSpread;
    float f;
    float scale;

    BG_GetSpreadForWeapon(&cg->predictedPlayerState, weapIndex, &minSpread, &maxSpread);
    f = ((maxSpread - minSpread) * (cg->predictedPlayerState.aimSpreadScale * (1.0f / 255.0f)) + minSpread);
    f = f * transScale;
    scale = tan(f * 0.017453292f) / tan(0.5f * (cg->refdef.fov_y * 0.017453292f)) * 240.0f;
    if (scale < (float)weapDef->reticleMinOfs)
        scale = (float)weapDef->reticleMinOfs;
    spread[0] = scale - weapDef->hipReticleSidePos * drawSize[0];
    spread[1] = scale - weapDef->hipReticleSidePos * drawSize[1];
}

static void CG_CalcReticleColor(const float *baseColor, float alpha, float *reticleColor)
{
    VectorCopy(baseColor, reticleColor);
    reticleColor[3] = (1.0f - cg->predictedPlayerState.aimSpreadScale * (1.0f / 255.0f)) * cg_crosshairAlpha->current.decimal * alpha;
    if (reticleColor[3] < cg_crosshairAlphaMin->current.decimal)
        reticleColor[3] = cg_crosshairAlphaMin->current.decimal;
}

static void CG_CalcReticleImageOffset(const float *drawSize, float *imageTexelOffset)
{
    vec2_t realSize;
    vec2_t screenSize;

    realSize[0] = GetRealWidthFromVirtualWidth(drawSize[0]);
    realSize[1] = GetRealHeightFromVirtualHeight(drawSize[1]);
    screenSize[0] = (float)cgs->viewWidth;
    realSize[0] = realSize[0] / screenSize[0];
    screenSize[1] = (float)cgs->viewHeight;
    realSize[1] = realSize[1] / screenSize[1];
    realSize[0] = realSize[0] * 0.125f;
    realSize[1] = realSize[1] * 0.125f;
    realSize[0] = realSize[0] * screenSize[0];
    realSize[1] = realSize[1] * screenSize[1];
    imageTexelOffset[0] = GetVirtualWidthFromRealWidth(realSize[0]);
    imageTexelOffset[1] = GetVirtualHeightFromRealHeight(realSize[1]);
}

static void CG_DrawReticleSides(const WeaponDef *weapDef, int weapIndex, const float *baseColor, float centerX, float centerY, float transScale)
{
    Material *material;
    vec4_t reticleColor;
    vec2_t drawSize;
    vec2_t drawPos;
    vec2_t spread;
    vec2_t imageTexelOffset;
    float reticleAlpha;
    int horzAlign;
    int vertAlign;

    material = cg_weaponsArray[weapIndex].hReticleSide;
    if (!material)
        return;

    horzAlign = 2;
    vertAlign = 2;
    reticleAlpha = CG_DrawWeapReticle();
    CG_CalcReticleColor(baseColor, reticleAlpha, reticleColor);
    drawSize[0] = (float)weapDef->reticleSideSize * transScale;
    drawSize[1] = drawSize[0];
    CG_CalcReticleSpread(weapDef, weapIndex, drawSize, transScale, spread);
    CG_CalcReticleImageOffset(drawSize, imageTexelOffset);

    drawPos[0] = centerX - drawSize[0] * 0.5f;
    drawPos[1] = centerY - drawSize[1] - spread[1] - imageTexelOffset[1];
    CG_DrawRotatedPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign, 0.0f, reticleColor, material);

    drawPos[0] = centerX + spread[0];
    drawPos[1] = centerY - drawSize[1] * 0.5f;
    CG_DrawRotatedPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign, 90.0f, reticleColor, material);

    drawPos[0] = centerX - drawSize[0] * 0.5f - imageTexelOffset[0];
    drawPos[1] = centerY + spread[1];
    CG_DrawRotatedPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign, 180.0f, reticleColor, material);

    drawPos[0] = centerX - drawSize[0] - spread[0] - imageTexelOffset[0];
    drawPos[1] = centerY - drawSize[1] * 0.5f - imageTexelOffset[1];
    CG_DrawRotatedPic(drawPos[0], drawPos[1], drawSize[0], drawSize[1], horzAlign, vertAlign, 270.0f, reticleColor, material);
}

void CG_DrawCrosshair(void)
{
    playerState_t *ps = &cg->predictedPlayerState;
    float posLerp;
    float reticleAlpha;
    float centerX;
    float centerY;
    int weapIndex;
    WeaponDef *weapDef;
    vec4_t color;
    float transScale;
    float transShift;

    posLerp = ps->fWeaponPosFrac;
    transScale = 1.0f;
    transShift = 0.0f;
    if (ps->eFlags & 0x300) {
        if (ps->viewlocked_entNum != 0x7ff)
            CG_DrawTurretCrossHair();
        return;
    }
    if ((ps->eFlags & 0x20000) && !(ps->eFlags & 0x80000)) {
        CG_DrawVehicleCrossHair();
        return;
    }

    weapIndex = BG_GetViewmodelWeaponIndex(ps);
    if (!weapIndex)
        return;

    weapDef = (WeaponDef *)BG_GetWeaponDef(weapIndex);
    reticleAlpha = CG_DrawWeapReticle();
    if (cg_paused->current.integer)
        return;

    CG_CalcCrosshairColor(reticleAlpha, color);
    if (color[3] < 0.01f)
        return;
    if ((posLerp != 1.0f || !cg_drawGun->current.boolean) && AllowedToDrawCrosshair()) {
        CG_CalcCrosshairPosition(&centerX, &centerY);
        if (posLerp != 0.0f) {
            CG_TransitionToAds(weapDef, posLerp, &transScale, &transShift);
            CG_DrawAdsAimIndicator(weapIndex, weapDef, color, centerX, centerY, transScale);
        }
        if (posLerp != 1.0f || cg_drawGun->current.boolean) {
            if (!cg_crosshairDynamic->current.boolean) {
                centerX = 0.0f;
                centerY = transShift;
            }
            CG_DrawReticleCenter(weapDef, weapIndex, color, centerX, centerY, transScale);
            CG_DrawReticleSides(weapDef, weapIndex, color, centerX, centerY, transScale);
        }
    }
}

// com_math.h
static bool CG_DrawFriendlyFire(void)
{
    float x;
    float y;
    float w;
    float h;
    float posLerp;
    int weaponIndex;

    posLerp = cg->predictedPlayerState.fWeaponPosFrac;
    if (cg->predictedPlayerState.eFlags & 0x20000)
        return 0;
    if (!(cg->predictedPlayerState.pm_flags & 0x100000))
        return 0;
    if (cg->predictedPlayerState.pm_flags & 0x8000000)
        return 0;
    if (cg_paused->current.integer)
        return 0;
    weaponIndex = BG_GetViewmodelWeaponIndex(&cg->predictedPlayerState);
    if (cg_weaponsArray[weaponIndex].hADSOverlay && cg->predictedPlayerState.fWeaponPosFrac > 0.0f)
        return 0;

    CG_CalcCrosshairPosition(&x, &y);
    x = x * posLerp;
    y = y * posLerp;
    w = 40.0f;
    h = 40.0f;
    CalcScreenPlacement(&x, &y, &w, &h, 2, 2);
    x = x - w * 0.5f;
    y = y - h * 0.5f;
    CL_DrawStretchPicPhysical(x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, 0, cgs->media.friendlyFireMaterial);
    return 1;
}

static void CG_DrawFlashFade(void)
{
    static int lastTime;
    int elapsed, time;
    vec4_t col;

    if (cg->scrFadeStartTime + cg->scrFadeDuration < cg->time)
    {
        cg->scrFadeAlphaCurrent = cg->scrFadeAlpha;
    }
    else if (cg->scrFadeAlphaCurrent != cg->scrFadeAlpha)
    {
        time = Sys_Milliseconds();
        elapsed = time - lastTime;
        lastTime = time;
        if (elapsed < 500 && elapsed > 0)
        {
            if (cg->scrFadeAlphaCurrent > cg->scrFadeAlpha)
            {
                cg->scrFadeAlphaCurrent -= (float)elapsed / cg->scrFadeDuration;
                if (cg->scrFadeAlphaCurrent < cg->scrFadeAlpha)
                    cg->scrFadeAlphaCurrent = cg->scrFadeAlpha;
            }
            else
            {
                cg->scrFadeAlphaCurrent += (float)elapsed / cg->scrFadeDuration;
                if (cg->scrFadeAlphaCurrent > cg->scrFadeAlpha)
                    cg->scrFadeAlphaCurrent = cg->scrFadeAlpha;
            }
        }
    }

    if (cg->scrFadeAlphaCurrent > 0.0)
    {
        col[0] = 0.0f;
        col[1] = 0.0f;
        col[2] = 0.0f;
        col[3] = cg->scrFadeAlphaCurrent;
        UI_FillRectPhysical(0.0f, 0.0f, (float)cls.vidConfig.width, (float)cls.vidConfig.height, col);
    }
}

static void CG_DrawFlashDamage(void)
{
    float redFlash;
    vec4_t col;

    if (!cg->nextSnap)
        return;

    if (cg->v_dmg_time > cg->time)
    {
        redFlash = I_fabs((float)(cg->v_dmg_time - cg->time) * cg->v_dmg_pitch * 0.002f);
        if (redFlash > 5.0f)
            redFlash = 5.0f;

        col[0] = 0.2f;
        col[1] = 0.0f;
        col[2] = 0.0f;
        col[3] = 0.7f * (redFlash / 5.0f);

        UI_FillRectPhysical(-10.0f, -10.0f, (float)cls.vidConfig.width + 10.0f, (float)cls.vidConfig.height + 10.0f, col);
    }
}

static void CG_DrawDamageDirectionIndicators(void)
{
    float centerY;
    float centerX;
    float halfWidth;
    float height;
    float radius;
    float xy[4][2];
    float color[4];
    int slot;
    int maxTime;
    float angle;
    int t;
    float alpha;

    if (!cg->nextSnap)
        return;

    if (CG_GetWeapReticleZoom(&angle))
    {
        if (!cg_hudDamageIconInScope->current.boolean)
            return;
        CG_CalcCrosshairPosition(&centerX, &centerY);
        centerX = centerX + 320.0f;
        centerY = centerY + 240.0f;
    }
    else
    {
        centerX = 320.0f;
        centerY = 240.0f;
    }

    halfWidth = cg_hudDamageIconWidth->current.decimal * 0.5f;
    height = cg_hudDamageIconHeight->current.decimal;
    ;
    xy[0][0] = halfWidth;
    xy[0][1] = height + cg_hudDamageIconOffset->current.decimal;
    xy[1][0] = -halfWidth;
    xy[1][1] = xy[0][1];
    xy[2][0] = xy[1][0];
    xy[2][1] = cg_hudDamageIconOffset->current.decimal;
    xy[3][0] = halfWidth;
    xy[3][1] = cg_hudDamageIconOffset->current.decimal;
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 1.0f;
    CalcScreenX(&centerX, 0);
    CalcScreenY(&centerY, 0);

    for (slot = 0; slot < 8; slot++)
    {
        maxTime = cg->viewDamage[slot].duration;
        t = cg->time - cg->viewDamage[slot].time;
        if (t > 0 && t < maxTime)
        {
            angle = vectoyaw(cg->refdef.viewaxis[0]) - cg->viewDamage[slot].yaw;
            alpha = 2.0f - ((float)t + (float)t) / maxTime;
            color[3] = I_fmin(1.0f, alpha);
            CG_DrawRotatedQuadPic(centerX, centerY, xy, angle, color, cgs->media.damageMaterial);
        }
    }
}

static void CG_DrawGrenadePointer(float centerX, float centerY, const float *grenadeOffset, const float *color)
{
    float width;
    float height;
    float radius;
    float pivot[2];
    float yaw;
    float sinYaw;
    float cosYaw;
    float pointerPos[2];
    vec2_t verts[4];

    // the grouping sets the order of the float operations
    width = (((GetRealWidthFromVirtualWidth(cg_hudGrenadePointerWidth->current.decimal))));
    height = GetRealHeightFromVirtualHeight(cg_hudGrenadePointerHeight->current.decimal);
    radius = GetRealHeightFromVirtualHeight(cg_hudGrenadeIconOffset->current.decimal);
    pivot[0] = cg_hudGrenadePointerPivot->current.vector[0];
    pivot[1] = cg_hudGrenadePointerPivot->current.vector[1];
    pivot[0] = GetRealWidthFromVirtualWidth(pivot[0]);
    pivot[1] = GetRealHeightFromVirtualHeight(pivot[1]);

    yaw = AngleNormalize360(vectoyaw(grenadeOffset) - cg->predictedPlayerState.viewangles[1]);
    FastSinCos(yaw * 0.017453292f, &sinYaw, &cosYaw);

    pointerPos[0] = centerX - sinYaw * radius;
    pointerPos[1] = centerY - cosYaw * radius;

    verts[0][0] = verts[3][0] = -pivot[0];
    verts[1][0] = verts[2][0] = width - pivot[0];
    verts[0][1] = verts[1][1] = -pivot[1];
    verts[2][1] = verts[3][1] = height - pivot[1];

    CG_DrawRotatedQuadPic(pointerPos[0], pointerPos[1], verts, -yaw, color, cgs->media.grenadePointer);
}

static void CG_DrawGrenadeIcon(float centerX, float centerY, const float *grenadeOffset, const float *color)
{
    float width;
    float height;
    float radius;
    float yaw;
    float sinYaw;
    float cosYaw;
    vec2_t verts[4];

    width = GetRealWidthFromVirtualWidth(cg_hudGrenadeIconWidth->current.decimal);
    height = GetRealHeightFromVirtualHeight(cg_hudGrenadeIconHeight->current.decimal);
    radius = GetRealHeightFromVirtualHeight(cg_hudGrenadeIconOffset->current.decimal);

    yaw = AngleNormalize360(vectoyaw(grenadeOffset) - cg->predictedPlayerState.viewangles[1]);
    FastSinCos(yaw * 0.017453292f, &sinYaw, &cosYaw);

    verts[0][0] = verts[3][0] = centerX - width * 0.5f - sinYaw * radius;
    verts[1][0] = verts[2][0] = centerX + width * 0.5f - sinYaw * radius;
    verts[0][1] = verts[1][1] = centerY - height * 0.5f - cosYaw * radius;
    verts[2][1] = verts[3][1] = centerY + height * 0.5f - cosYaw * radius;

    CL_DrawQuadPic(verts, color, cgs->media.grenadeIcon);
}

// Original name unknown.
static bool CG_ShouldDrawGrenadeIndicator(const entityState_t *es)
{
    vec3_t offset;
    float maxRange;

    if (es->eType != ET_MISSILE)
        return false;
    if (es->pos.trDelta[0] * es->pos.trDelta[0] + es->pos.trDelta[1] * es->pos.trDelta[1] + es->pos.trDelta[2] * es->pos.trDelta[2] > 1.0f)
        return false;
    if (BG_GetWeaponDef(es->weapon)->projExplosionType)
        return false;

    offset[0] = es->pos.trBase[0] - cg->predictedPlayerState.origin[0];
    offset[1] = es->pos.trBase[1] - cg->predictedPlayerState.origin[1];
    offset[2] = es->pos.trBase[2] - cg->predictedPlayerState.origin[2];
    if (offset[2] < 0.0f)
    {
        if (offset[2] < -cg_hudGrenadeIconMaxHeight->current.decimal)
            return false;
    }
    else if (offset[2] > cg->predictedPlayerState.viewHeightCurrent + cg_hudGrenadeIconMaxHeight->current.decimal)
    {
        return false;
    }

    maxRange = cg_hudGrenadeIconMaxRange->current.decimal;
    if (offset[2] * offset[2] + (offset[0] * offset[0] + offset[1] * offset[1]) > maxRange * maxRange)
        return false;
    return true;
}

static void CG_DrawGrenadeIndicators(void)
{
    float centerX;
    float centerY;
    float zoom;
    int i;
    const centity_t *cent;
    vec3_t grenadeOffset;
    vec4_t color;
    float amplitude;

    if (!cg->nextSnap)
        return;

    if (CG_GetWeapReticleZoom(&zoom))
    {
        if (!cg_hudGrenadeIconInScope->current.boolean)
            return;
        CG_CalcCrosshairPosition(&centerX, &centerY);
    }
    else
    {
        centerX = 0.0f;
        centerY = 0.0f;
    }
    CalcScreenX(&centerX, 2);
    CalcScreenY(&centerY, 2);

    for (i = 0; i < cg->nextSnap->numEntities; i++)
    {
        cent = &cg_entities[cg->nextSnap->entityNums[i]];
        if (!CG_ShouldDrawGrenadeIndicator(&cent->nextState))
            continue;

        grenadeOffset[0] = cent->nextState.pos.trBase[0] - cg->predictedPlayerState.origin[0];
        grenadeOffset[1] = cent->nextState.pos.trBase[1] - cg->predictedPlayerState.origin[1];
        grenadeOffset[2] = cent->nextState.pos.trBase[2] - cg->predictedPlayerState.origin[2];

        color[0] = 1.0f;
        color[1] = 1.0f;
        color[2] = 1.0f;
        color[3] = 1.0f;

        amplitude = (cg_hudGrenadePointerPulseMax->current.decimal - cg_hudGrenadePointerPulseMin->current.decimal) * 0.5f;
        color[3] = (float)sin((float)cg->time * cg_hudGrenadePointerPulseFreq->current.decimal * 0.0062831853f) * amplitude
            + (cg_hudGrenadePointerPulseMin->current.decimal + amplitude);
        color[3] = I_fclamp(color[3], 0.0f, 1.0f);

        CG_DrawGrenadePointer(centerX, centerY, grenadeOffset, color);
        CG_DrawGrenadeIcon(centerX, centerY, grenadeOffset, color);
    }
}

int CG_CheckPlayerMovement(usercmd_t oldCmd, usercmd_t newCmd)
{
    if (memcmp(oldCmd.angles, newCmd.angles, sizeof(oldCmd.angles)))
        return 1;
    return newCmd.forwardmove || newCmd.rightmove;
}

int CG_CheckPlayerStanceChange(int newButtons, int changedButtons)
{
    if (changedButtons & 0x2300)
    {
        CG_MenuShowNotify(3);
        return 1;
    }
    if (newButtons & 0x2300)
        CG_MenuShowNotify(3);
    return 0;
}

int CG_CheckPlayerTryReload(int buttons)
{
    return (buttons & 0x30)
        && !(cg->predictedPlayerState.pm_flags & 4)
        && !(cg->snap->ps.cursorHint & 2)
        && !(cg->predictedPlayerState.eFlags & 0x300);
}

int CG_CheckPlayerFireNonTurret(int buttons)
{
    return (buttons & 1) && !(cg->predictedPlayerState.eFlags & 0x300);
}

int CG_CheckPlayerWeaponUsage(int buttons)
{
    if (!CG_CheckPlayerFireNonTurret(buttons) && !CG_CheckPlayerTryReload(buttons))
        return 0;
    CG_MenuShowNotify(1);
    return 1;
}

int CG_CheckPlayerOffHandUsage(int buttons)
{
    if (buttons & 0x30000)
    {
        CG_MenuShowNotify(4);
        return 1;
    }
    return 0;
}

int CG_CheckPlayerMiscInput(int buttons)
{
    return buttons & 0xffffd4ff;
}

void CG_CheckForPlayerInput(void)
{
    usercmd_t oldCmd;
    usercmd_t newCmd;
    int newCmdIndex;
    int changedButtons;
    int newInput;

    newCmdIndex = CL_GetCurrentCmdNumber();
    if (CL_GetCurrentCmdNumber() > 1)
    {
        CL_GetUserCmd(CL_GetCurrentCmdNumber() - 1, &oldCmd);
        CL_GetUserCmd(newCmdIndex, &newCmd);
        changedButtons = oldCmd.buttons ^ newCmd.buttons;
        newInput = CG_CheckPlayerMovement(oldCmd, newCmd);
        if (CG_CheckPlayerWeaponUsage(newCmd.buttons))
            newInput = 1;
        if (CG_CheckPlayerOffHandUsage(newCmd.buttons))
            newInput = 1;
        if (CG_CheckPlayerStanceChange(newCmd.buttons, changedButtons))
            newInput = 1;
        if (newInput || CG_CheckPlayerMiscInput(changedButtons))
            CG_MenuShowNotify(2);
    }
}

void CG_CheckHudHealthDisplay(void)
{
    menuDef_t *menu;

    if (CG_CalcPlayerHealth() < hud_health_startpulse_injured->current.decimal)
    {
        CG_MenuShowNotify(0);
    }
    else
    {
        if (hud_fade_healthbar->current.decimal != 0.0f
            && cg->healthFadeTime
            && (float)(cg->time - cg->healthFadeTime) > hud_fade_healthbar->current.decimal * 1000.0f)
        {
            menu = Menus_FindByName(&cgDC, "Health");
            if (menu)
                Window_RemoveDynamicFlags((Window *)menu, 4);
            cg->healthFadeTime = 0;
        }
    }
}

void CG_CheckHudAmmoDisplay(void)
{
    menuDef_t *menu;

    if (CG_CheckPlayerForLowAmmo() || CG_CheckPlayerForLowClip())
        CG_MenuShowNotify(1);
    if (hud_fade_ammodisplay->current.decimal != 0.0f
        && cg->ammoFadeTime
        && (float)(cg->time - cg->ammoFadeTime) > hud_fade_ammodisplay->current.decimal * 1000.0f)
    {
        menu = Menus_FindByName(&cgDC, "weaponinfo");
        if (menu)
            Window_RemoveDynamicFlags((Window *)menu, 4);
        cg->ammoFadeTime = 0;
    }
}

void CG_CheckHudCompassDisplay(void)
{
    menuDef_t *menu;

    if (hud_fade_compass->current.decimal != 0.0f
        && cg->compassFadeTime
        && (float)(cg->time - cg->compassFadeTime) > hud_fade_compass->current.decimal * 1000.0f)
    {
        menu = Menus_FindByName(&cgDC, "Compass");
        if (menu)
            Window_RemoveDynamicFlags((Window *)menu, 4);
        cg->compassFadeTime = 0;
    }
}

void CG_CheckHudStanceDisplay(void)
{
    menuDef_t *menu;

    if ((cg->nextSnap->ps.eFlags & 8) && (cg->nextSnap->ps.eFlags & 0x100))
        CG_MenuShowNotify(3);
    else if ((cg->nextSnap->ps.eFlags & 4) && (cg->nextSnap->ps.eFlags & 0x200))
        CG_MenuShowNotify(3);
    if (hud_fade_stance->current.decimal != 0.0f
        && cg->stanceFadeTime
        && (float)(cg->time - cg->stanceFadeTime) > hud_fade_stance->current.decimal * 1000.0f)
    {
        menu = Menus_FindByName(&cgDC, "stance");
        if (menu)
            Window_RemoveDynamicFlags((Window *)menu, 4);
        cg->stanceFadeTime = 0;
    }
}

void CG_CheckHudOffHandDisplay(void)
{
    menuDef_t *menu;

    if (hud_fade_offhand->current.decimal != 0.0f
        && cg->offhandFadeTime
        && (float)(cg->time - cg->offhandFadeTime) > hud_fade_offhand->current.decimal * 1000.0f)
    {
        menu = Menus_FindByName(&cgDC, "offhandinfo");
        if (menu)
            Window_RemoveDynamicFlags((Window *)menu, 4);
        cg->offhandFadeTime = 0;
    }
}

void CG_CheckHudObjectiveDisplay(void)
{
    menuDef_t *menu;

    if (cg->showScores)
    {
        if (cg->time - cg->scoreFadeTime > 300)
        {
            menu = Menus_FindByName(&cgDC, "objectiveinfo");
            if (menu)
                Window_RemoveDynamicFlags((Window *)menu, 4);
        }
    }
}

void CG_CheckTimedMenus(void)
{
    if (cg->voiceTime && cg->time - cg->voiceTime > 2500)
    {
        Menus_CloseByName(&cgDC, "voiceMenu");
        cg->voiceTime = 0;
    }
    CG_CheckForPlayerInput();
    CG_CheckHudHealthDisplay();
    CG_CheckHudAmmoDisplay();
    CG_CheckHudCompassDisplay();
    CG_CheckHudStanceDisplay();
    CG_CheckHudOffHandDisplay();
    CG_CheckHudObjectiveDisplay();
}

void CG_Blur(int time, float endBlur, BlurTime timeType, BlurPriority priority)
{
    if (priority < cg->blurPriority)
        return;

    cg->blurTimeStart = timeType == BLUR_TIME_ABSOLUTE ? Sys_Milliseconds() : cg->time;
    cg->blurTimeEnd = cg->blurTimeStart + time;
    cg->blurStart = cg->refdef.blurRadius;
    cg->blurEnd = endBlur;
    cg->blurTime = timeType;
    cg->blurPriority = priority;
}

void CG_ClearBlur(void)
{
    cg->blurTimeStart = 0;
    cg->blurTimeEnd = 0;
    cg->blurStart = 0.0f;
    cg->blurEnd = 0.0f;
    cg->blurRadius = 0.0f;
    cg->blurPriority = BLUR_PRIORITY_NONE;
}

void CG_AlterTimescale(int time, float startScale, float endScale)
{
    cg->timeScaleTimeStart = Sys_Milliseconds();
    cg->timeScaleTimeEnd = cg->timeScaleTimeStart + time;
    cg->timeScaleStart = startScale;
    cg->timeScaleEnd = endScale;
}

void CG_Fade(int r, int g, int b, int a, int time, int duration)
{
    cg->scrFadeAlpha = (float)a / 255.0f;
    cg->scrFadeStartTime = time;
    cg->scrFadeDuration = duration;
    if (cg->scrFadeStartTime + cg->scrFadeDuration <= cg->time)
        cg->scrFadeAlphaCurrent = cg->scrFadeAlpha;
}

static void CG_ScreenFade(void)
{
    int msec;
    int i;
    float t;
    float invt;
    vec4_t color;

    if (cg->fadeRate == 0.0f)
        return;

    msec = cg->fadeTime - cg->time;
    if (msec <= 0)
    {
        cg->fadeColor1[0] = cg->fadeColor2[0];
        cg->fadeColor1[1] = cg->fadeColor2[1];
        cg->fadeColor1[2] = cg->fadeColor2[2];
        cg->fadeColor1[3] = cg->fadeColor2[3];

        if (cg->fadeColor2[3] == 0.0f)
        {
            cg->fadeRate = 0.0f;
            return;
        }

        UI_FillRectPhysical(0.0f, 0.0f, (float)cls.vidConfig.width, (float)cls.vidConfig.height, cg->fadeColor1);
    }
    else
    {
        t = (float)msec * cg->fadeRate;
        invt = 1.0f - t;

        for (i = 0; i < 4; i++)
            color[i] = cg->fadeColor2[i] * invt + cg->fadeColor1[i] * t;

        if (color[3] != 0.0f)
            UI_FillRectPhysical(0.0f, 0.0f, (float)cls.vidConfig.width, (float)cls.vidConfig.height, color);
    }
}

static void CG_UpdateTimeScale(void)
{
    int time;
    float t;
    float timescale;

    time = Sys_Milliseconds();
    if (!cg->timeScaleTimeStart || cg->timeScaleTimeStart >= time)
        return;

    if (time < cg->timeScaleTimeEnd)
    {
        t = (float)(time - cg->timeScaleTimeStart) / (cg->timeScaleTimeEnd - cg->timeScaleTimeStart);
        timescale = (1.0f - t) * cg->timeScaleStart + t * cg->timeScaleEnd;
    }
    else
    {
        timescale = cg->timeScaleEnd;
        cg->timeScaleTimeStart = 0;
        cg->timeScaleTimeEnd = 0;
    }
    Com_SetTimeScale(timescale);
}

static void CG_ScreenBlur(void)
{
    int time;
    float t;
    float radius;

    if (cg->blurTime == BLUR_TIME_ABSOLUTE)
        time = Sys_Milliseconds();
    else
        time = cg->time;
    if (!cg->blurTimeStart)
        return;

    if (time < cg->blurTimeEnd)
    {
        t = (float)(time - cg->blurTimeStart) / (cg->blurTimeEnd - cg->blurTimeStart);
        radius = (1.0f - t) * cg->blurStart + t * cg->blurEnd;
    }
    else
    {
        radius = cg->blurEnd;
        cg->blurTimeStart = 0;
        cg->blurTimeEnd = 0;
        cg->blurPriority = BLUR_PRIORITY_NONE;
    }
    cg->blurRadius = radius;
}

static void CG_DrawSoundOverlay(void)
{
    snd_overlay_info_t info[64];
    const char *provider;
    const char *line;
    int cpu;
    int count;
    int bits;
    int khz;
    int channels;
    int i;
    float y;

    count = SND_GetSoundOverlay(
        (snd_overlay_type_t)cg_drawSoundOverlay->current.integer,
        info,
        (int)(sizeof(info) / sizeof(info[0])),
        &cpu);
    if (count <= 0)
        return;

    provider = Dvar_GetString("mss_3d_provider");
    bits = Dvar_GetInt("snd_bits");
    khz = Dvar_GetInt("snd_khz");
    channels = Dvar_GetBool("snd_stereo") ? 2 : 1;

    CG_DrawStringExt(
        2.0f,
        82.0f,
        va("CPU: ^3%%%i ^73D provider: ^3%s ^7bits: ^3%i ^7kHz: ^3%i ^7chan: ^3%i", cpu, provider, bits, khz, channels),
        colorWhite,
        0,
        1,
        10.0f,
        0);

    y = 92.0f;
    for (i = 0; i < count; ++i) {
        if (!info[i].pszSampleName) {
            line = va("%2i", i);
        } else {
            line = va(
                "%2i %-50s vol^3%04.2f ^7rvol^3%04.2f ^7dist^3%5i ^7pit^3%04.2f",
                i,
                info[i].pszSampleName,
                info[i].fBaseVolume,
                info[i].fCurVolume,
                info[i].dist,
                info[i].fPitch);
        }

        CG_DrawStringExt(2.0f, y, line, colorWhite, 0, 1, 10.0f, 0);
        y += 10.0f;
    }
}

static void CG_DrawGameMessages(void)
{
    float alpha;

    if (cg_paused->current.integer)
        return;

    alpha = 1.0f - CG_FadeObjectives();
    if (alpha == 0.0f)
        return;

    Con_DrawNotify(6, 100, alpha, MWM_BOTTOMUP);
}

void CG_DrawBoldGameMessages(void)
{
    float x;
    float y;
    float alpha;

    x = 0.0f;
    y = 180.0f;

    if (cg_paused->current.integer)
        return;

    alpha = 1.0f - CG_FadeObjectives();
    if (alpha == 0.0f)
        return;

    Con_DrawBoldMessages(I_fround(x), I_fround(y), alpha, MWM_BOTTOMUP_CENTERED);
}

static void CG_DrawMiniConsole(void)
{
    if (cg_minicon->current.boolean && !cg->showScores)
        Con_DrawMiniConsole(2, 4, 1.0f);
}

static void CG_DrawSubtitles(void)
{
    if (cg_paused->current.integer)
        return;
    if (cg->showScores)
        return;
    if (cg_subtitles->current.boolean)
        Con_DrawSubtitles(cg_subtitlePosX->current.integer, cg_subtitlePosY->current.integer,
                          cg_subtitleCharHeight->current.integer, 1.0f, MWM_BOTTOMUP);
}

static void CG_DrawPerformanceWarnings(void)
{
    int now;
    const void *statsArray;
    int statsCount;
    int i;
    float x;
    float y;

    now = Sys_Milliseconds();
    StatMon_GetStatsArray((const statmonitor_t **)&statsArray, &statsCount);

    x = 2.0f;
    y = 200.0f;
    for (i = 0; i < statsCount; i++)
    {
        const int *entry = (const int *)((const char *)statsArray + i * 8);
        if (entry[0] >= now)
            UI_DrawHandlePic(x, y, 32.0f, 32.0f, 1, 1, 0, (Material *)entry[1]);
        x += 34.0f;
        if (x + 32.0f > 68.0f)
        {
            x = 2.0f;
            y += 34.0f;
        }
    }
}

void CG_DrawMaterial(void)
{
    char szName[64];
    char szSurfaceFlags[0x1000];
    char szContents[0x1000];
    float y;

    if (!CL_PickMaterial((const vec_t *)cg->refdef.vieworg, (const vec_t *)cg->refdef.viewaxis, szName, szSurfaceFlags, szContents, 0x1000)) {
        return;
    }

    y = 240.0f;
    y += (float)CG_DrawSmallDevStringColor(8.0f, y, szName, colorWhite, 5);
    y += (float)CG_DrawSmallDevStringColor(8.0f, y, szSurfaceFlags, colorWhite, 5);
    CG_DrawSmallDevStringColor(8.0f, y, szContents, colorWhite, 5);
}

static void CG_DrawDebugOverlays(void)
{
    if (cg_drawSoundOverlay->current.integer)
        CG_DrawSoundOverlay();
    else if (cg_drawScriptUsage->current.boolean)
        CG_DrawScriptUsage();
    else if (cg_drawMaterial->current.boolean)
        CG_DrawMaterial();
}

static qboolean CG_UpdateCameraShakeStrength(cameraShake_t *shake)
{
    float elapsed;
    float distanceScale;
    float rumbleScale;

    int elapsedMs = cg->time - shake->time;
    if (elapsedMs < 0) {
        return 0;
    }
    elapsed = (float)elapsedMs;
    if (elapsed >= shake->length) {
        return 0;
    }

    distanceScale = 1.0f - Vec3Distance(shake->src, cg->refdef.vieworg) / shake->radius;
    rumbleScale = (1.0f - elapsed / shake->length) * shake->scale;
    if (rumbleScale <= 0.0f) {
        return 0;
    }

    shake->size = distanceScale >= 0.0f ? distanceScale * rumbleScale : distanceScale / rumbleScale;
    shake->rumbleScale = rumbleScale;
    return 1;
}

void CG_StartShakeCamera(float p, int duration, const vec_t *src, float radius)
{
    cameraShake_t temp;
    cameraShake_t *shake;
    int bestIndex;
    float bestSize;
    int i;

    temp.scale = p;
    temp.length = (float)duration;
    temp.time = cg->time;
    temp.src[0] = src[0];
    temp.src[1] = src[1];
    temp.src[2] = src[2];
    temp.radius = radius;
    CG_UpdateCameraShakeStrength(&temp);

    for (i = 0; i < 4; ++i) {
        shake = &cg->cameraShake[i];
        if (shake->time > cg->time) {
            cg->cameraShake[i] = temp;
            return;
        }
        if ((float)shake->time + shake->length <= (float)cg->time) {
            cg->cameraShake[i] = temp;
            return;
        }
    }

    bestIndex = i;
    bestSize = temp.size;
    for (i = 0; i < 4; ++i) {
        if (cg->cameraShake[i].size < bestSize) {
            bestIndex = i;
            bestSize = cg->cameraShake[i].size;
        }
    }
    if (bestIndex == 4)
        return;
    cg->cameraShake[bestIndex] = temp;
}

void CG_ShakeCamera(void)
{
    cameraShake_t *shake;
    float sx;
    float bestSize;
    float bestRumble;
    float angle;
    int i;

    sx = (float)cg->time / 600.0f;
    bestRumble = 0.0f;
    bestSize = 0.0f;

    for (i = 0; i < 4; ++i) {
        shake = &cg->cameraShake[i];
        if (!CG_UpdateCameraShakeStrength(shake)) {
            continue;
        }

        if (shake->size > bestSize) {
            bestSize = shake->size;
            bestRumble = shake->rumbleScale;
        }
    }

    if (cg->rumbleScale > bestSize) {
        bestSize = cg->rumbleScale;
        bestRumble = cg->rumbleScale;
    }

    if (bestSize <= 0.0f) {
        cg->cameraShakePhase = crandom() * 3.14159265358979323846f;
        return;
    }

    if (bestSize > 1.0f) {
        bestSize = 1.0f;
    }
    angle = (float)sin(sx * 25.132741228718345f + cg->cameraShakePhase) * bestSize * bestRumble * 18.0f;
    cg->refdefViewAngles[0] += angle;
    angle = (float)sin(sx * 47.12388980384689f + cg->cameraShakePhase) * bestSize * bestRumble * 16.0f;
    cg->refdefViewAngles[1] += angle;
    angle = (float)sin(sx * 37.69911184307752f + cg->cameraShakePhase) * bestSize * bestRumble * 10.0f;
    cg->refdefViewAngles[2] += angle;
}

static void CG_DrawFriendOverlay(void)
{
    Font_s *font;
    const char *s;
    vec4_t color;

    if (cg_paused->current.integer)
        return;

    s = CL_GetConfigString(CS_FRIEND_OVERLAY);
    if (!s || !s[0] || !stricmp(s, "none"))
        return;

    s = SEH_LocalizeTextMessage(s, "Friend Name", (msgLocErrType_t)0);
    color[0] = 0.0f;
    color[1] = 1.0f;
    color[2] = 0.0f;
    color[3] = 1.0f;
    font = UI_GetFontHandle(0, 1.0f / 3.0f);
    UI_DrawText(s, 0x7fffffff, font, 25.0f, -2.0f, 2, 2, 1.0f / 3.0f, color, 3);

    s = CL_GetConfigString(CS_FRIEND_OVERLAY + 1);
    if (!s || !s[0] || !stricmp(s, "none"))
        return;

    s = UI_SafeTranslateString(s);
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    color[3] = 0.7f;
    UI_DrawText(s, 0x7fffffff, font, 25.0f, 18.0f, 2, 2, 1.0f / 3.0f, color, 3);
}

static void CG_DrawPaused(void)
{
    if (cg_paused->current.integer && cg_drawpaused->current.boolean)
        CG_HudMenuShowAllTimed();
}

void CG_Draw2D(void)
{
    CG_UpdateTimeScale();

    if (cg->cubemapShot)
        return;

    if (!cg_draw2D->current.boolean)
    {
        if (cg->nextSnap->ps.pm_type < 4 && cg_drawHUD->current.boolean)
            CG_DrawHudElems(0);
        CG_DrawSubtitles();
        CG_DrawFlashFade();
        return;
    }

    CG_DrawFriendOverlay();
    CG_ScreenBlur();
    CG_ScreenFade();
    CG_DrawFlashDamage();
    CG_DrawDamageDirectionIndicators();
    if (cg->nextSnap->ps.pm_type < 4)
    {
        if (!CG_DrawFriendlyFire())
            CG_DrawCrosshair();
        CG_DrawGrenadeIndicators();
    }
    if (cg->nextSnap->ps.pm_type < 4 && cg_drawHUD->current.boolean)
    {
        CG_CheckTimedMenus();
        CG_DrawHudElems(0);
    }
    Menu_PaintAll(&cgDC);
    CG_DrawHudElems(1);
    CG_DrawPerformanceWarnings();
    CG_DrawDebugOverlays();
    CG_DrawUpperRight();
    if (!CG_DrawScoreboard())
        CG_DrawCenterString();
    CG_DrawGameMessages();
    CG_DrawBoldGameMessages();
    CG_DrawMiniConsole();
    CG_DrawSubtitles();
    CG_DrawFlashFade();
    CG_DrawPaused();
}

// Unused; original name unknown.
void CG_DrawShellShockBlend(void)
{
    CG_DrawShellShockSavedScreenBlend(cg->shellshock.parms, cg->shellshock.startTime, cg->shellshock.duration);
}

void CG_DrawActive(void)
{
    float sensitivity;

    cg->refdef.time = cg->time;
    cg->refdef.viewIndex = 0;

    sensitivity = cg->zoomSensitivity;
    if (cg->shellshock.sensitivity != 0.0f)
        sensitivity = cg->shellshock.sensitivity * cg->zoomSensitivity;

    CL_SetUserCmdValue(cg->weaponSelect, cg->equippedOffHand, sensitivity);
    CL_SetUserCmdAimValues(cg->gunPitch, cg->gunYaw, cg->gunXOfs, cg->gunYOfs, cg->gunZOfs);

    CL_RenderScene(&cg->refdef);

    CG_DrawShellShockSavedScreenBlend(cg->shellshock.parms, cg->shellshock.startTime, cg->shellshock.duration);
    CG_TileClear();
}

