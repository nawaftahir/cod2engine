#include <ctype.h>
#include "ui_local.h"
#include "../client/client.h"
#include "ui_utils.h"
#include "../game/saveheader.h"
#include "../game/savedevice.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

uiInfo_t uiInfo;
sharedUiInfo_t sharedUiInfo;

static char g_mapname[64];
static byte g_ingameMenusLoaded;
// Unused; original names unknown.
int uiUnrefEnd0 = 0, uiUnrefEnd1 = 0;
static uiMenuCommand_t g_currentMenuType = UIMENU_NONE;

static const char *MonthAbbrev[12] = { "EXE_MONTH_ABV_JANUARY", "EXE_MONTH_ABV_FEBRUARY", "EXE_MONTH_ABV_MARCH", "EXE_MONTH_ABV_APRIL", "EXE_MONTH_ABV_MAY", "EXE_MONTH_ABV_JUN", "EXE_MONTH_ABV_JULY", "EXE_MONTH_ABV_AUGUST", "EXE_MONTH_ABV_SEPTEMBER", "EXE_MONTH_ABV_OCTOBER", "EXE_MONTH_ABV_NOVEMBER", "EXE_MONTH_ABV_DECEMBER" };

const dvar_t *ui_smallFont;
const dvar_t *ui_bigFont;
// Unused; original name unknown.
int uiUnref5, uiUnref6, uiUnref9, uiUnref19, uiUnref35;
const dvar_t *ui_extraBigFont;
const dvar_t *ui_menuFiles;
const dvar_t *ui_savegame;
const dvar_t *ui_campaign;
const dvar_t *ui_nextMission;
const dvar_t *ui_autoContinue;
const dvar_t *ui_playerProfileCount;
const dvar_t *ui_playerProfileSelected;
const dvar_t *ui_playerProfileNameNew;

extern clientActive_t * const cl;
extern clientStatic_t cls;
extern LegacyHacks *legacyHacks;

extern const dvar_t *com_playerProfile;
extern dvar_t *loc_warnings;
extern dvar_t *loc_warningsAsErrors;

extern "C" char *va( const char *format, ... );
extern "C" int Com_sprintf(char *dest, size_t size, const char *fmt, ...);
extern void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t level, const char *fmt, ...);
extern "C" void I_strncpyz(char *dest, const char *src, int len);
extern "C" void I_strncat(char *dest, int len, const char *src);
extern "C" int I_stricmp(const char *s1, const char *s2);
extern "C" int I_strnicmp(const char *s1, const char *s2, int n);
extern char *I_strupr(char *str);
extern void Cbuf_ExecuteText(int execWhen, const char *text);
extern void Cmd_AddCommand(const char *cmdName, void (*function)(void));
extern void Cmd_RemoveCommand(const char *cmdName);
extern char *Cmd_Args(int startIndex);
extern int Sys_Milliseconds(void);

extern int FS_GetFileList(const char *path, const char *ext, FsListBehavior_e behavior, char *buf, int bufSize);
extern "C" char **FS_ListFiles(const char *path, const char *ext, FsListBehavior_e behavior, int *numFiles, int allocTrackType);
extern "C" void FS_FreeFileList(char **list, int allocTrackType);
extern qboolean FS_Delete(const char *filename);
extern int Com_BuildPlayerProfilePath(char *path, int pathSize, const char *format, ...);
extern void Com_ChangePlayerProfile(const char *profileName);
extern bool Com_DeletePlayerProfile(const char *profileName);
extern bool Com_NewPlayerProfile(const char *name);
extern int SV_AddPendingSave(const char *filename, const char *description, const char *screenshot, SaveType saveType, unsigned int commitLevel);

extern dvar_t *Dvar_RegisterBool(const char *dvarName, bool value, unsigned short flags);
extern dvar_t *Dvar_RegisterInt(const char *dvarName, int value, int min, int max, unsigned short flags);
extern dvar_t *Dvar_RegisterFloat(const char *dvarName, float value, float min, float max, unsigned short flags);
extern dvar_t *Dvar_RegisterString(const char *dvarName, const char *value, unsigned short flags);
extern dvar_t *Dvar_FindVar(const char *dvarName);
extern int Dvar_GetInt(const char *name);
extern bool Dvar_GetBool(const char *dvarName);
extern float Dvar_GetFloat(const char *name);
extern const char *Dvar_GetString(const char *dvarName);
extern const char *Dvar_GetVariantString(const char *name);
extern void Dvar_SetInt(dvar_t *dvar, int value);
extern void Dvar_SetString(dvar_t *dvar, const char *value);
extern void Dvar_SetIntByName(const char *name, int value);
extern void Dvar_SetBoolByName(const char *dvarName, bool value);
extern void Dvar_SetFloatByName(const char *name, float value);
extern void Dvar_SetStringByName(const char *name, const char *value);

extern int SEH_VerifyLanguageSelection(int lang);
extern const char *SEH_StringEd_GetString(const char *ref);

extern Material *CL_RegisterMaterialNoMip(const char *name, int imageTrack);
extern Material *CL_RegisterRawImageNoMip(const char *name, int imageTrack);
extern Font_s *CL_RegisterFont(const char *name, int flags);
extern void CL_DrawStretchPic(float x, float y, float w, float h, int horzAlign, int vertAlign, float s0, float t0, float s1, float t1, const vec_t *color, Material *material);
extern float CL_NormalizedTextScale(Font_s *font, float scale);
extern int CL_TextWidth(const char *text, int maxChars, Font_s *font);
extern int CL_TextHeight(Font_s *font);
extern void CL_DrawTextPhysical(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const vec_t *color, int style);
extern void CL_DrawTextPhysicalWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const vec_t *color, int style, int cursorPos, int cursor);
extern void CL_GetScreenDimensions(int *width, int *height, float *aspect);
extern float GetRealHeightFromVirtualHeight(float scale);
extern void CalcScreenPlacement(float *x, float *y, float *xScale, float *yScale, int horzAlign, int vertAlign);
extern void SCR_UpdateScreen(void);
extern e_status CIN_StopCinematic(int handle);
extern MenuList *UI_LoadMenu(const char *name, int imageTrack);
extern MenuList *UI_LoadMenus(const char *name, int imageTrack);
extern void UI_AddMenuList(displayContextDef_t *dc, MenuList *menuList);
extern void UI_MapLoadInfo(const char *csv);
extern const char *String_Alloc(const char *s);
extern void String_Init(void);
extern qboolean String_Parse(const char **p, char *out, int len);
extern int Int_Parse(const char **args, int *out);
extern void Controls_GetConfig(void);
extern void Controls_SetConfig(int apply);
extern int Display_KeyBindPending(void);
extern qboolean Display_MouseMove(displayContextDef_t *dc, void *capture, int x, int y);
extern void Menu_Setup(displayContextDef_t *dc);
extern int Menu_Count(displayContextDef_t *dc);
extern menuDef_t *Menu_GetFocused(displayContextDef_t *dc);
extern void Menu_HandleKey(displayContextDef_t *dc, menuDef_t *menu, int key, qboolean down);
extern void Menu_PaintAll(displayContextDef_t *dc);
extern void Menu_SetFeederSelection(displayContextDef_t *dc, menuDef_t *menu, int feeder, int index, const char *name);
extern qboolean Menus_OpenByName(displayContextDef_t *dc, const char *name);
extern void Menus_CloseByName(displayContextDef_t *dc, const char *p);
extern void Menus_CloseAll(displayContextDef_t *dc);
extern qboolean Menus_AnyFullScreenVisible(displayContextDef_t *dc);

extern void Key_SetCatcher(int catcher);
extern int Key_GetCatcher(void);
extern void Key_ClearStates(void);

extern snd_alias_list_t *Com_FindSoundAlias(const char *name);
extern void SND_FadeAllSounds(float gain, int time);
extern void UI_LoadSoundAliases(void);

extern void UI_FillRect(float x, float y, float width, float height, int horzAlign, int vertAlign, const vec_t *color);
extern void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material);
extern void CG_OwnerDraw(float x, float y, float w, float h, int horzAlign, int vertAlign, float text_x, float text_y, int ownerDraw, int ownerDrawFlags, int align, float special, Font_s *font, float scale, vec_t *color, Material *material, int textStyle);

static int UI_SavegamesQsortCompare(const void *arg1, const void *arg2);
static int UI_PlayerProfilesQsortCompare(const void *arg1, const void *arg2);
void UI_FeederSelection(float feederID, int index);
qboolean UI_SetActiveMenu(int menu);
const char *UI_SafeTranslateString(const char *reference);
const char *UI_ReplaceConversions(const char *sourceString, ConversionArguments *arguments);

void UI_RegisterDvars(void)
{
    Dvar_RegisterBool("cg_brass", 1, 0x1001);
    Dvar_RegisterBool("cg_marks", 1, 0x1001);
    {
        bool invertPitch = Dvar_GetFloat("m_pitch") < 0.0f;
        Dvar_RegisterBool("ui_mousePitch", invertPitch, 0x1201);
    }

    ui_smallFont = Dvar_RegisterFloat("ui_smallFont", 0.25f, 0.0f, 1.0f, 0x1001);
    ui_bigFont = Dvar_RegisterFloat("ui_bigFont", 0.4f, 0.0f, 1.0f, 0x1001);
    ui_extraBigFont = Dvar_RegisterFloat("ui_extraBigFont", 0.55f, 0.0f, 1.0f, 0x1001);
    ui_menuFiles = Dvar_RegisterString("ui_menuFiles", "ui/menus.txt", 0x1000);

    legacyHacks->ui_newScriptMenu[0] = 0;
    legacyHacks->ui_newScriptMenuIndex = -1;
    legacyHacks->ui_scriptMenu[0] = 0;
    legacyHacks->ui_scriptMenuIndex = -1;
    legacyHacks->ui_scriptMenuAllowResponse = 1;
    legacyHacks->ui_waitingScriptMenu[0] = 0;
    legacyHacks->ui_waitingScriptMenuIndex = -1;
    legacyHacks->ui_waitingScriptMenuNoMouse = 0;

    ui_campaign = Dvar_RegisterString("ui_campaign", "american", 0x1400);
    ui_nextMission = Dvar_RegisterInt("ui_nextMission", 0, 0, 3, 0x1400);
    ui_savegame = Dvar_RegisterString("ui_savegame", "", 0x1000);
    ui_autoContinue = Dvar_RegisterBool("ui_autoContinue", 0, 0x1000);
    ui_playerProfileCount = Dvar_RegisterInt("ui_playerProfileCount", 0, (int)0x80000000, 0x7fffffff, 0x1040);
    ui_playerProfileSelected = Dvar_RegisterString("ui_playerProfileSelected", "", 0x1040);
    ui_playerProfileNameNew = Dvar_RegisterString("ui_playerProfileNameNew", "", 0x1000);
}

void UI_AssetCache(void)
{
    sharedUiInfo.assets.whiteMaterial = CL_RegisterMaterialNoMip("white", 0);
    sharedUiInfo.assets.scrollBar = CL_RegisterMaterialNoMip("ui/assets/scrollbar.tga", 3);
    sharedUiInfo.assets.scrollBarArrowDown = CL_RegisterMaterialNoMip("ui/assets/scrollbar_arrow_dwn_a.tga", 3);
    sharedUiInfo.assets.scrollBarArrowUp = CL_RegisterMaterialNoMip("ui/assets/scrollbar_arrow_up_a.tga", 3);
    sharedUiInfo.assets.scrollBarArrowLeft = CL_RegisterMaterialNoMip("ui/assets/scrollbar_arrow_left.tga", 3);
    sharedUiInfo.assets.scrollBarArrowRight = CL_RegisterMaterialNoMip("ui/assets/scrollbar_arrow_right.tga", 3);
    sharedUiInfo.assets.scrollBarThumb = CL_RegisterMaterialNoMip("ui/assets/scrollbar_thumb.tga", 3);
    sharedUiInfo.assets.sliderBar = CL_RegisterMaterialNoMip("ui/assets/slider2.tga", 3);
    sharedUiInfo.assets.sliderThumb = CL_RegisterMaterialNoMip("ui/assets/sliderbutt_1", 3);
    sharedUiInfo.assets.cursor = CL_RegisterMaterialNoMip("$cursor", 0);
    sharedUiInfo.assets.bigFont = CL_RegisterFont("$bigfont", 0);
    sharedUiInfo.assets.smallFont = CL_RegisterFont("$smallfont", 0);
    sharedUiInfo.assets.consoleFont = CL_RegisterFont("$consolefont", 0);
    sharedUiInfo.assets.boldFont = CL_RegisterFont("$boldfont", 0);
    sharedUiInfo.assets.textFont = CL_RegisterFont("$font", 0);
    sharedUiInfo.assets.extraBigFont = CL_RegisterFont("$extrabigfont", 0);
    sharedUiInfo.assets.itemFocusSound = (snd_alias_list_t *)Com_FindSoundAlias("$itemfocussound");
}

void UI_DrawSides(float x, float y, float w, float h, int horzAlign, int vertAlign, float size, const vec_t *color)
{
    CL_DrawStretchPic(x, y, size, h, horzAlign, vertAlign, 0, 0, 0, 0, color, sharedUiInfo.assets.whiteMaterial);
    CL_DrawStretchPic(x + w - size, y, size, h, horzAlign, vertAlign, 0, 0, 0, 0, color, sharedUiInfo.assets.whiteMaterial);
}

void UI_DrawTopBottom(float x, float y, float w, float h, int horzAlign, int vertAlign, float size, const vec_t *color)
{
    CL_DrawStretchPic(x, y, w, size, horzAlign, vertAlign, 0, 0, 0, 0, color, sharedUiInfo.assets.whiteMaterial);
    CL_DrawStretchPic(x, y + h - size, w, size, horzAlign, vertAlign, 0, 0, 0, 0, color, sharedUiInfo.assets.whiteMaterial);
}

void UI_DrawRect(float x, float y, float width, float height, int horzAlign, int vertAlign, float size, const vec_t *color)
{
    UI_DrawTopBottom(x, y, width, height, horzAlign, vertAlign, size, color);
    UI_DrawSides(x, y, width, height, horzAlign, vertAlign, size, color);
}

int UI_TextWidth(const char *text, int maxChars, Font_s *font, float scale)
{
    float actualScale = CL_NormalizedTextScale(font, scale);
    return (int)((float)CL_TextWidth(text, maxChars, font) * actualScale);
}

int UI_TextHeight(Font_s *font, float scale)
{
    float actualScale = CL_NormalizedTextScale(font, scale);
    return (int)((float)CL_TextHeight(font) * actualScale);
}

void UI_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style)
{
    float xScale;
    float yScale;

    xScale = CL_NormalizedTextScale(font, scale);
    yScale = xScale;
    CalcScreenPlacement(&x, &y, &xScale, &yScale, horzAlign, vertAlign);

    x = (float)I_fround(x);
    y = (float)I_fround(y);

    CL_DrawTextPhysical(text, maxChars, font, x, y, xScale, yScale, color, style);
}

void UI_DrawTextWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style, int cursorPos, char cursor)
{
    float xScale;
    float yScale;

    xScale = CL_NormalizedTextScale(font, scale);
    yScale = xScale;
    CalcScreenPlacement(&x, &y, &xScale, &yScale, horzAlign, vertAlign);

    x = (float)I_fround(x);
    y = (float)I_fround(y);

    CL_DrawTextPhysicalWithCursor(text, maxChars, font, x, y, xScale, yScale, color, style, cursorPos, cursor);
}

Font_s *UI_GetFontHandle(int fontEnum, float scale)
{
    if (fontEnum == 2)
        return sharedUiInfo.assets.bigFont;
    if (fontEnum == 3)
        return sharedUiInfo.assets.smallFont;
    if (fontEnum == 5)
        return sharedUiInfo.assets.consoleFont;

    scale = GetRealHeightFromVirtualHeight(scale);

    if (fontEnum == 4) {
        if (scale <= ui_smallFont->current.decimal)
            return sharedUiInfo.assets.smallFont;
        if (scale >= ui_bigFont->current.decimal)
            return sharedUiInfo.assets.boldFont;
        return sharedUiInfo.assets.textFont;
    }

    if (scale <= ui_smallFont->current.decimal)
        return sharedUiInfo.assets.smallFont;
    if (scale >= ui_extraBigFont->current.decimal)
        return sharedUiInfo.assets.extraBigFont;
    if (scale >= ui_bigFont->current.decimal)
        return sharedUiInfo.assets.bigFont;
    return sharedUiInfo.assets.textFont;
}

void UI_UpdateTime(int realtime)
{
    int slot, sum, i;

    uiInfo.uiDC.frameTime = realtime - uiInfo.uiDC.realTime;
    uiInfo.uiDC.realTime = realtime;

    slot = uiInfo.timeIndex % 4;
    uiInfo.previousTimes[slot] = uiInfo.uiDC.frameTime;
    uiInfo.timeIndex += 1;

    if (uiInfo.timeIndex <= 4)
        return;

    sum = 0;
    for (i = 0; i < 4; i++) {
        sum += uiInfo.previousTimes[i];
    }
    if (sum == 0)
        sum = 1;
    uiInfo.uiDC.FPS = (float)(4000 / sum);
}

void UI_Refresh(void)
{
    if (Menu_Count(&uiInfo.uiDC) <= 0)
        return;

    Menu_PaintAll(&uiInfo.uiDC);

    if (g_currentMenuType != UIMENU_BRIEFING)
        UI_DrawHandlePic((float)uiInfo.uiDC.cursorx - 16.0f,
                         (float)uiInfo.uiDC.cursory - 16.0f,
                         32.0f, 32.0f, 4, 4, 0,
                         sharedUiInfo.assets.cursor);
}

void UI_Shutdown(void)
{
    Menus_CloseAll(&uiInfo.uiDC);
    Cmd_RemoveCommand("openmenu");
    Cmd_RemoveCommand("closemenu");
}

MenuList *Load_ScriptMenuInternal(const char *pszMenu, int imageTrack)
{
    char szMenuFile[256];

    strcpy(szMenuFile, "ui/scriptmenus/");
    strcat(szMenuFile, pszMenu);
    strcat(szMenuFile, ".menu");

    return UI_LoadMenu(szMenuFile, imageTrack);
}

qboolean Load_ScriptMenu(const char *pszMenu, int imageTrack)
{
    MenuList *menuList;

    menuList = Load_ScriptMenuInternal(pszMenu, imageTrack);
    if (!menuList)
        return 0;

    UI_AddMenuList(&uiInfo.uiDC, menuList);
    return 1;
}

static int UI_SavegameIndexFromFilename(const char *filename)
{
    int i;

    for (i = 0; i < uiInfo.savegameCount; i++) {
        if (!I_stricmp(filename, uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[i]].savegameFile))
            return i;
    }
    return -1;
}

static int UI_SavegameIndexFromFilename2(const char *filename)
{
    int i;

    i = UI_SavegameIndexFromFilename(filename);
    if (i >= 0)
        return uiInfo.savegameStatus.displaySavegames[i];
    return -1;
}

static void UI_DrawSaveGameShot(rectDef_t *rect, const vec_t *color)
{
    int index;
    Material *image;

    index = UI_SavegameIndexFromFilename2(legacyHacks->ui_savegameName);
    if (index < 0) {
        image = CL_RegisterMaterialNoMip("unknownsave", 3);
    } else {
        if (!uiInfo.sshotImage || !uiInfo.savegameList[index].imageName
            || I_strnicmp(uiInfo.savegameList[index].imageName, uiInfo.sshotImageName, sizeof(uiInfo.sshotImageName))) {
            if (uiInfo.savegameList[index].imageName)
                uiInfo.sshotImage = CL_RegisterRawImageNoMip(uiInfo.savegameList[index].imageName, 3);
            if (!uiInfo.savegameList[index].imageName || !uiInfo.sshotImage)
                uiInfo.sshotImage = CL_RegisterMaterialNoMip("unknownsave", 3);
            I_strncpyz(uiInfo.sshotImageName, uiInfo.savegameList[index].imageName, sizeof(uiInfo.sshotImageName));
        }
        image = uiInfo.sshotImage;
    }

    UI_DrawHandlePic(rect->x, rect->y, rect->w, rect->h, rect->horzAlign, rect->vertAlign, color, image);
}

#define BAR_LEFT 0x0001
#define BAR_CENTER 0x0002
#define BAR_VERT 0x0004
#define BAR_BG 0x0010
#define BAR_BGSPACING_X0Y5 0x0020
#define BAR_BGSPACING_X0Y0 0x0040
#define BAR_LERP_COLOR 0x0100
#define BAR_BORDERSIZE 2

// unreferenced; name unknown, CG_FilledBar with alignment
void UI_FilledBar(float x, float y, float w, float h, int horzAlign, int vertAlign, const float *startColor, const float *endColor, const float *bgColor, float frac, int flags)
{
    vec4_t backgroundcolor = {1, 1, 1, 0.25f}, colorAtPos;
    int indent = BAR_BORDERSIZE;

    if ((flags & BAR_BG) && bgColor) {
        backgroundcolor[0] = bgColor[0];
        backgroundcolor[1] = bgColor[1];
        backgroundcolor[2] = bgColor[2];
        backgroundcolor[3] = bgColor[3];
    }

    if (flags & BAR_LERP_COLOR) {
        colorAtPos[0] = (endColor[0] - startColor[0]) * frac + startColor[0];
        colorAtPos[1] = (endColor[1] - startColor[1]) * frac + startColor[1];
        colorAtPos[2] = (endColor[2] - startColor[2]) * frac + startColor[2];
        colorAtPos[3] = (endColor[3] - startColor[3]) * frac + startColor[3];
    }

    if (flags & BAR_BG) {
        UI_FillRect(x, y, w, h, horzAlign, vertAlign, backgroundcolor);

        if (flags & BAR_BGSPACING_X0Y0) {
        } else if (flags & BAR_BGSPACING_X0Y5) {
            indent *= 3;
            y += indent;
            h -= (2 * indent);
        } else {
            x += indent;
            y += indent;
            w -= (2 * indent);
            h -= (2 * indent);
        }
    }

    if (flags & BAR_VERT) {
        if (flags & BAR_LEFT)
            y += (h * (1 - frac));
        else if (flags & BAR_CENTER)
            y += (h * (1 - frac) / 2);

        if (flags & BAR_LERP_COLOR)
            UI_FillRect(x, y, w, h * frac, horzAlign, vertAlign, colorAtPos);
        else
            UI_FillRect(x, y, w, h * frac, horzAlign, vertAlign, startColor);
    } else {
        if (flags & BAR_LEFT)
            x += (w * (1 - frac));
        else if (flags & BAR_CENTER)
            x += (w * (1 - frac) / 2);

        if (flags & BAR_LERP_COLOR)
            UI_FillRect(x, y, w * frac, h, horzAlign, vertAlign, colorAtPos);
        else
            UI_FillRect(x, y, w * frac, h, horzAlign, vertAlign, startColor);
    }
}

int UI_OwnerDrawWidth(int ownerDraw, Font_s *font, float scale)
{
    const char *s = NULL;

    switch (ownerDraw) {
    case 250:
        if (Display_KeyBindPending())
            s = UI_SafeTranslateString("EXE_KEYWAIT");
        else
            s = UI_SafeTranslateString("EXE_KEYCHANGE");
        break;
    default:
        break;
    }

    if (s)
        return UI_TextWidth(s, 0, font, scale);

    return 0;
}

static void UI_DrawKeyBindStatus(rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle)
{
    const char *string;

    if (Display_KeyBindPending())
        string = "EXE_KEYWAIT";
    else
        string = "EXE_KEYCHANGE";
    UI_DrawText(UI_SafeTranslateString(string), 0x7fffffff, font, rect->x, rect->y, rect->horzAlign, rect->vertAlign, scale, color, textStyle);
}

void UI_LoadIngameMenus(void)
{
    MenuList *menuList;

    g_ingameMenusLoaded = 1;

    menuList = UI_LoadMenus("ui/ingame.txt", 3);
    UI_AddMenuList(&uiInfo.uiDC, menuList);
}

void UI_SetMap(const char *mapname)
{
    I_strncpyz(g_mapname, mapname, sizeof(g_mapname));
    if (g_mapname[0])
        UI_MapLoadInfo(va("maps/%s.csv", g_mapname));
}

void UI_OwnerDraw(float x, float y, float w, float h, int horzAlign, int vertAlign, float text_x, float text_y, int ownerDraw, int ownerDrawFlags, int align, float special, Font_s *font, float scale, vec_t *color, Material *material, int textStyle)
{
    rectDef_t rect;

    if (cl->cgameInitialized)
        CG_OwnerDraw(x, y, w, h, horzAlign, vertAlign, text_x, text_y, ownerDraw, ownerDrawFlags, align, special, font, scale, color, material, textStyle);

    rect.x = x + text_x;
    rect.y = y + text_y;
    rect.w = w;
    rect.h = h;
    rect.horzAlign = horzAlign;
    rect.vertAlign = vertAlign;

    switch (ownerDraw) {
    case 250:
        UI_DrawKeyBindStatus(&rect, font, scale, color, textStyle);
        break;
    case 258:
        UI_DrawSaveGameShot(&rect, color);
        break;
    default:
        return;
    }
}

qboolean UI_OwnerDrawVisible(int flags)
{
    return 1;
}

qboolean UI_OwnerDrawHandleKey(int ownerDraw, int flags, float *special, int key)
{
    return 0;
}

static int UI_CompareTimes(const qtime_t *tm1, const qtime_t *tm2)
{
    int diff;

    diff = tm1->tm_year - tm2->tm_year;
    if (diff)
        return diff;
    diff = tm1->tm_yday - tm2->tm_yday;
    if (diff)
        return diff;
    diff = tm1->tm_hour - tm2->tm_hour;
    if (diff)
        return diff;
    diff = tm1->tm_min - tm2->tm_min;
    if (diff)
        return diff;
    return tm1->tm_sec - tm2->tm_sec;
}

static int UI_SavegamesQsortCompare(const void *arg1, const void *arg2)
{
    int ret;
    savegameInfo *sg;
    savegameInfo *sg2;

    if (*(const int *)arg1 == *(const int *)arg2)
        return 0;

    sg2 = &uiInfo.savegameList[*(const int *)arg2];
    sg = &uiInfo.savegameList[*(const int *)arg1];

    if (uiInfo.savegameStatus.sortKey == 0)
        ret = I_stricmp(sg2->savegameName, sg->savegameName);
    else if (uiInfo.savegameStatus.sortKey == 1)
        ret = UI_CompareTimes(&sg2->tm, &sg->tm);
    else
        ret = 0;

    if (!uiInfo.savegameStatus.sortDir)
        ret = -ret;

    return ret;
}

static void UI_SavegameSort(int column, qboolean force)
{
    int cursel;
    const char *filename;

    if (!force && uiInfo.savegameStatus.sortKey == column)
        return;
    uiInfo.savegameStatus.sortKey = column;

    if (uiInfo.savegameCount) {
        qsort(uiInfo.savegameStatus.displaySavegames, uiInfo.savegameCount, sizeof(int), UI_SavegamesQsortCompare);

        filename = legacyHacks->ui_savegameName;
        if (filename[0])
            cursel = UI_SavegameIndexFromFilename(filename);
        else
            cursel = 0;
        if (cursel >= 0) {
            UI_FeederSelection(16.0f, cursel);
            Menu_SetFeederSelection(&uiInfo.uiDC, NULL, 16, cursel, NULL);
        }
    } else {
        Dvar_SetString((dvar_t *)ui_savegame, "");
        legacyHacks->ui_savegameName[0] = 0;
        strcpy(legacyHacks->ui_savegameInfo, "EXE_NOSAVEGAMES");
    }
}

static void UI_LoadMods(void)
{
    int numdirs;
    char dirlist[2048];
    char *dirptr;
    char *descptr;
    int i;
    int dirlen;

    sharedUiInfo.modCount = 0;
    numdirs = FS_GetFileList("$modlist", "", FS_LIST_ALL, dirlist, sizeof(dirlist));
    dirptr = dirlist;
    for (i = 0; i < numdirs; i++) {
        dirlen = strlen(dirptr) + 1;
        descptr = dirptr + dirlen;
        sharedUiInfo.modList[sharedUiInfo.modCount].modName = String_Alloc(dirptr);
        sharedUiInfo.modList[sharedUiInfo.modCount].modDescr = String_Alloc(descptr);
        dirptr += dirlen + strlen(descptr) + 1;
        sharedUiInfo.modCount++;
        if (sharedUiInfo.modCount >= 64)
            break;
    }
}

static void UI_DelSavegame(void)
{
    int index;
    int cursel;
    char path[64];

    index = UI_SavegameIndexFromFilename2(legacyHacks->ui_savegameName);
    if (index < 0)
        return;

    Com_BuildPlayerProfilePath(path, sizeof(path), "save/%s.svg", uiInfo.savegameList[index].savegameFile);
    if (FS_Delete(path)) {
        Com_Printf("Deleted savegame: %s.svg\n", uiInfo.savegameList[index].savegameName);
        Com_BuildPlayerProfilePath(path, sizeof(path), "save/%s.jpg", uiInfo.savegameList[index].savegameFile);
        FS_Delete(path);

        cursel = UI_SavegameIndexFromFilename(legacyHacks->ui_savegameName);
        if (cursel >= 0) {
            if (cursel < uiInfo.savegameCount - 1)
                cursel++;
            else if (cursel)
                cursel--;
            UI_FeederSelection(16.0f, cursel);
            Menu_SetFeederSelection(&uiInfo.uiDC, NULL, 16, cursel, NULL);
        }
    } else {
        Com_Printf("Unable to delete savegame: %s.svg\n", uiInfo.savegameList[index].savegameName);
    }

    UI_SavegameSort(uiInfo.savegameStatus.sortKey, 1);
}

static void UI_ParseSavegame(const char *dirName, const char *sgname)
{
    int low;
    int high;
    int index;
    char savegameFile[64];
    char fullPath[64];
    int size;
    fileHandle_t fileHandle;
    int readBytes;
    char infoString[256];
    char difficultystr[64];
    SaveHeader header;

    if (dirName)
        Com_sprintf(savegameFile, sizeof(savegameFile), "%s/%s", dirName, sgname);
    else
        I_strncpyz(savegameFile, sgname, sizeof(savegameFile));

    Com_BuildPlayerProfilePath(fullPath, sizeof(fullPath), "save/%s.svg", savegameFile);
    size = OpenDevice(fullPath, &fileHandle);
    if (size < 0)
        return;
    readBytes = ReadFromDevice(&header, sizeof(header), fileHandle);
    CloseDevice(fileHandle);
    if (readBytes != sizeof(header))
        return;

    // older saves stay listed
    if (header.saveVersion < 117 || header.saveVersion > SAVE_VERSION)
        return;

    // newest first
    low = 0;
    high = uiInfo.savegameCount;
    while (low < high) {
        index = (low + high) / 2;
        if (UI_CompareTimes(&header.time, &uiInfo.savegameList[index].tm) >= 0)
            high = index;
        else
            low = index + 1;
    }
    if (low >= 256)
        return;

    if (uiInfo.savegameCount == 256)
        uiInfo.savegameCount--;
    memmove(&uiInfo.savegameList[low + 1], &uiInfo.savegameList[low], (uiInfo.savegameCount - low) * sizeof(uiInfo.savegameList[0]));
    uiInfo.savegameCount++;
    for (index = low; index < uiInfo.savegameCount; index++)
        uiInfo.savegameStatus.displaySavegames[index] = index;

    if (!header.description[0])
        Com_sprintf(header.description, sizeof(header.description), "\x15%s", header.mapName);

    switch (header.skill) {
    case 0:
        strcpy(difficultystr, "GAME_DIFFICULTY_EASY");
        break;
    case 1:
        strcpy(difficultystr, "GAME_DIFFICULTY_MEDIUM");
        break;
    case 2:
        strcpy(difficultystr, "GAME_DIFFICULTY_HARD");
        break;
    case 3:
        strcpy(difficultystr, "GAME_DIFFICULTY_FU");
        break;
    default:
        strcpy(difficultystr, "GAME_DIFFICULTY_UNKNOWN");
        break;
    }

    Com_sprintf(infoString, sizeof(infoString), "%s\x15\n\x14%s\x15: %s\n\x14%s\x15\n\x14%s\x15: %i",
                header.description,
                "GAME_LEVELTIME",
                va("%2i:%s%i:%s%i", header.time.tm_hour,
                   header.time.tm_min > 9 ? "" : "0", header.time.tm_min,
                   header.time.tm_sec > 9 ? "" : "0", header.time.tm_sec),
                difficultystr,
                "GAME_HEALTH", header.health);

    {
        savegameInfo *save = &uiInfo.savegameList[low];
        save->savegameFile = String_Alloc(savegameFile);
        save->savegameName = String_Alloc(sgname);
        save->mapName = String_Alloc(header.mapName);
        save->imageName = String_Alloc(header.screenShotName);
        save->savegameInfoText = String_Alloc(infoString);
        save->tm = header.time;

        if (header.saveVersion == SAVE_VERSION)
            save->time = String_Alloc(va("%s %i, %i   %02i:%02i",
                                         UI_SafeTranslateString(MonthAbbrev[header.time.tm_mon]), header.time.tm_mday,
                                         header.time.tm_year + 1900, header.time.tm_hour, header.time.tm_min));
        else
            save->time = String_Alloc(va("(old save ver: %d)", header.saveVersion));
    }
}

static void UI_AddSaveGamesToList(int count, char *list, const char *dirName)
{
    int i;
    int len;
    char *sgname;

    if (uiInfo.savegameCount + count > 512)
        count = 512 - uiInfo.savegameCount;

    if (count <= 0)
        return;

    sgname = list;
    for (i = 0; i < count; i++) {
        len = strlen(sgname);
        if (!I_stricmp(sgname + len - 4, ".svg"))
            sgname[len - 4] = 0;
        UI_ParseSavegame(dirName, sgname);
        sgname += len + 1;
    }
}

static void UI_LoadSavegames(const char *dirName)
{
    int fileCount;
    char searchPath[64];
    char sglist[4096];

    uiInfo.savegameCount = 0;

    if (dirName) {
        Com_BuildPlayerProfilePath(searchPath, sizeof(searchPath), "save/%s", dirName);
        fileCount = FS_GetFileList(searchPath, "svg", FS_LIST_ALL, sglist, sizeof(sglist));
        UI_AddSaveGamesToList(fileCount, sglist, dirName);
    }

    Com_BuildPlayerProfilePath(searchPath, sizeof(searchPath), "save");
    fileCount = FS_GetFileList(searchPath, "svg", FS_LIST_ALL, sglist, sizeof(sglist));
    UI_AddSaveGamesToList(fileCount, sglist, NULL);

    if (uiInfo.savegameCount) {
        uiInfo.savegameStatus.sortDir = 1;
        UI_SavegameSort(1, 1);
    } else {
        Dvar_SetString((dvar_t *)ui_savegame, "");
        strcpy(legacyHacks->ui_savegameInfo, "EXE_NOSAVEGAMES");
    }
}

static int UI_GetPlayerProfileListIndexFromName(const char *name)
{
    int profileIndex;

    for (profileIndex = 0; profileIndex < uiInfo.playerProfileCount; profileIndex++) {
        if (!I_stricmp(name, uiInfo.playerProfileName[uiInfo.playerProfileStatus.displayProfile[profileIndex]]))
            return profileIndex;
    }
    return -1;
}

static int UI_PlayerProfilesQsortCompare(const void *arg1, const void *arg2)
{
    int idx1 = *(const int *)arg1;
    int idx2 = *(const int *)arg2;
    int result;

    if (idx1 == idx2)
        return 0;

    result = I_stricmp(
        uiInfo.playerProfileName[idx1],
        uiInfo.playerProfileName[idx2]);

    if (uiInfo.playerProfileStatus.sortDir == 0)
        result = -result;

    return result;
}

static void UI_SelectPlayerProfileIndex(int index)
{
    int menuIndex;

    for (menuIndex = uiInfo.uiDC.openMenuCount - 1; menuIndex >= 0; menuIndex--) {
        if (Window_IsVisible(&uiInfo.uiDC.menuStack[menuIndex]->window))
            Menu_SetFeederSelection(&uiInfo.uiDC, uiInfo.uiDC.menuStack[menuIndex], 24, index, 0);
    }
}

static void UI_SortPlayerProfiles(int selectIndex)
{
    int profileIndex;

    if (!uiInfo.playerProfileCount)
        return;
    for (profileIndex = 0; profileIndex < uiInfo.playerProfileCount; profileIndex++)
        uiInfo.playerProfileStatus.displayProfile[profileIndex] = profileIndex;
    qsort(uiInfo.playerProfileStatus.displayProfile, uiInfo.playerProfileCount, sizeof(int), UI_PlayerProfilesQsortCompare);
    UI_SelectPlayerProfileIndex(selectIndex);
}

static void UI_AddPlayerProfiles(void)
{
    char **profileList;
    int profileCount;
    int profileIndex;

    uiInfo.playerProfileCount = 0;
    uiInfo.playerProfileStatus.sortDir = 1;
    profileList = FS_ListFiles("players", "/", FS_LIST_ALL, &profileCount, 3);
    for (profileIndex = 0; profileIndex < profileCount; profileIndex++)
        uiInfo.playerProfileName[uiInfo.playerProfileCount++] = String_Alloc(profileList[profileIndex]);
    FS_FreeFileList(profileList, 3);
    UI_SortPlayerProfiles(0);
    Dvar_SetInt((dvar_t *)ui_playerProfileCount, uiInfo.playerProfileCount);
}

static void UI_SelectActivePlayerProfile(void)
{
    int selIndex;

    selIndex = UI_GetPlayerProfileListIndexFromName(com_playerProfile->current.string);
    if (selIndex >= 0 && selIndex < uiInfo.playerProfileCount)
        UI_SelectPlayerProfileIndex(selIndex);
}

static void UI_CreatePlayerProfile(void)
{
    char name[32];
    int profileIndex;

    if (!strlen(ui_playerProfileNameNew->current.string))
        return;
    I_strncpyz(name, ui_playerProfileNameNew->current.string, sizeof(name));
    Dvar_SetString((dvar_t *)ui_playerProfileNameNew, "");
    if (uiInfo.playerProfileCount == 64) {
        Menus_OpenByName(&uiInfo.uiDC, "profile_create_too_many_popmenu");
        return;
    }
    for (profileIndex = 0; profileIndex < uiInfo.playerProfileCount; profileIndex++) {
        if (!I_stricmp(name, uiInfo.playerProfileName[profileIndex])) {
            Menus_OpenByName(&uiInfo.uiDC, "profile_exists_popmenu");
            return;
        }
    }
    if (!Com_NewPlayerProfile(name)) {
        Menus_OpenByName(&uiInfo.uiDC, "profile_create_fail_popmenu");
        return;
    }
    uiInfo.playerProfileName[uiInfo.playerProfileCount++] = String_Alloc(name);
    UI_SortPlayerProfiles(0);
    Dvar_SetInt((dvar_t *)ui_playerProfileCount, uiInfo.playerProfileCount);
    UI_SelectPlayerProfileIndex(UI_GetPlayerProfileListIndexFromName(name));
}

static void UI_DeletePlayerProfile(void)
{
    int curSelected;
    int nameIndex;

    if (!uiInfo.playerProfileCount)
        return;
    if (!Com_DeletePlayerProfile(ui_playerProfileSelected->current.string)) {
        Menus_OpenByName(&uiInfo.uiDC, "profile_delete_fail_popmenu");
        return;
    }
    curSelected = UI_GetPlayerProfileListIndexFromName(ui_playerProfileSelected->current.string);
    nameIndex = uiInfo.playerProfileStatus.displayProfile[curSelected];
    if (--uiInfo.playerProfileCount == 0) {
        Dvar_SetString((dvar_t *)ui_playerProfileSelected, "");
    } else {
        uiInfo.playerProfileName[nameIndex] = uiInfo.playerProfileName[uiInfo.playerProfileCount];
        if (curSelected == uiInfo.playerProfileCount)
            curSelected--;
        UI_SortPlayerProfiles(curSelected);
    }
    Dvar_SetInt((dvar_t *)ui_playerProfileCount, uiInfo.playerProfileCount);
}

static void UI_LoadPlayerProfile(void)
{
    if (ui_playerProfileSelected->current.string[0])
        Com_ChangePlayerProfile(ui_playerProfileSelected->current.string);
}

static void UI_LoadMovies(void)
{
    char movielist[4096];
    char *moviename;
    int i;
    int len;

    sharedUiInfo.movieCount = FS_GetFileList("video", "roq", FS_LIST_PURE_ONLY, movielist, sizeof(movielist));
    if (!sharedUiInfo.movieCount)
        return;
    if (sharedUiInfo.movieCount > 256)
        sharedUiInfo.movieCount = 256;
    moviename = movielist;
    for (i = 0; i < sharedUiInfo.movieCount; i++) {
        len = strlen(moviename);
        if (!I_stricmp(moviename + len - 4, ".roq"))
            moviename[len - 4] = 0;
        I_strupr(moviename);
        sharedUiInfo.movieList[i] = String_Alloc(moviename);
        moviename += len + 1;
    }
}

static void UI_Update(const char *name)
{
    if (!I_stricmp(name, "ui_SetName")) {
        Dvar_SetStringByName("name", Dvar_GetString("ui_Name"));
    } else if (!I_stricmp(name, "ui_GetName")) {
        Dvar_SetStringByName("ui_Name", Dvar_GetString("name"));
    } else if (!I_stricmp(name, "ui_mousePitch")) {
        if (!Dvar_GetBool(name))
            Dvar_SetFloatByName("m_pitch", 0.022f);
        else
            Dvar_SetFloatByName("m_pitch", -0.022f);
    } else if (!I_stricmp(name, "ui_savegameListAutosave")) {
        if (!Dvar_GetBool(name))
            UI_LoadSavegames(NULL);
        else
            UI_LoadSavegames("autosave");
    }
}

static void UI_VerifyLanguage(void)
{
    int oldLanguage = Dvar_GetInt("loc_language");
    int newLanguage = Dvar_GetInt("ui_language");
    int verifiedLanguage = SEH_VerifyLanguageSelection(newLanguage);

    if (verifiedLanguage != newLanguage)
        Dvar_SetIntByName("ui_language", verifiedLanguage);

    if (newLanguage != oldLanguage)
        Dvar_SetBoolByName("ui_languagechanged", 1);
    else
        Dvar_SetBoolByName("ui_languagechanged", 0);
}

static byte UI_GetOpenOrCloseMenuOnDvarArgs(const char **args, const char *cmd,
                                     char *dvarName, char *testValue, char *menuName)
{
    if (!String_Parse(args, dvarName, 0x400)) {
        Com_Printf("%s: invalid dvar name.\n", cmd);
        return 0;
    }
    if (!String_Parse(args, testValue, 0x400)) {
        Com_Printf("%s: invalid test value.\n", cmd);
        return 0;
    }
    if (!String_Parse(args, menuName, 0x400)) {
        Com_Printf("%s: invalid menu name.\n", cmd);
        return 0;
    }
    return 1;
}

static bool UI_DvarValueTest(const char *cmd, const char *dvarName, const char *testValue, bool wantMatch)
{
    if (!Dvar_FindVar(dvarName)) {
        Com_Printf("%s: cannot find dvar %s\n", cmd, dvarName);
        return 0;
    }
    bool match = I_stricmp(testValue, Dvar_GetVariantString(dvarName)) == 0;
    return match == wantMatch;
}

static void UI_OpenMenuOnDvar(const char *cmd, const char *menuName, const char *dvarName, const char *testValue)
{
    bool wantMatch;

    wantMatch = I_stricmp(cmd, "openMenuOnDvar") == 0;
    if (UI_DvarValueTest(cmd, dvarName, testValue, wantMatch))
        Menus_OpenByName(&uiInfo.uiDC, menuName);
}

static void UI_CloseMenuOnDvar(const char *cmd, const char *menuName, const char *dvarName, const char *testValue)
{
    bool wantMatch;

    wantMatch = I_stricmp(cmd, "closeMenuOnDvar") == 0;
    if (UI_DvarValueTest(cmd, dvarName, testValue, wantMatch))
        Menus_CloseByName(&uiInfo.uiDC, menuName);
}

void UI_PlayerStart(void)
{
    Dvar_SetIntByName("cl_paused", 0);
    Cbuf_ExecuteText(2, "fade 0 0 0 0 3\n");
    legacyHacks->cg_norender = 0;
    Menus_CloseAll(&uiInfo.uiDC);
}

bool UI_AutoContinue(void)
{
    if (cls.demoplaying && cls.isTimeDemo)
        return 1;
    if (!ui_autoContinue->current.boolean)
        return false;
    return true;
}

void UI_RunMenuScript(const char **args)
{
    char name[1024];
    char name2[1024];
    char testValue[1024];
    char dvarName[1024];
    char menuName[1024];

    if (!String_Parse(args, name, 0x400))
        return;

    if (I_stricmp(name, "saveControls") == 0) {
        Controls_SetConfig(1);
    } else if (I_stricmp(name, "loadControls") == 0) {
        Controls_GetConfig();
    } else if (I_stricmp(name, "clearError") == 0) {
        Dvar_SetStringByName("com_errorMessage", "");
        Dvar_SetBoolByName("com_isNotice", 0);
    } else if (I_stricmp(name, "loadMissionDifficultyOffset") == 0) {
        int index;
        int offset;
        char missionDifficulty[128];
        char missionSetting[2];

        if (!String_Parse(args, name2, 0x400))
            return;
        offset = atoi(name2);
        memset(missionDifficulty, 0, sizeof(missionDifficulty));
        I_strncpyz(missionDifficulty, Dvar_GetVariantString("mis_difficulty"), sizeof(missionDifficulty));
        for (index = 0; index < 5; index++) {
            I_strncpyz(missionSetting, &missionDifficulty[offset + index], sizeof(missionSetting));
            Dvar_SetStringByName(va("ui_level0%d", index + 1), missionSetting);
        }
    } else if (I_stricmp(name, "LoadMovies") == 0) {
        UI_LoadMovies();
    } else if (I_stricmp(name, "LoadSaveGames") == 0) {
        UI_LoadSavegames(NULL);
    } else if (I_stricmp(name, "Loadgame") == 0) {
        int index = UI_SavegameIndexFromFilename2(legacyHacks->ui_savegameName);

        if (index >= 0) {
            Cbuf_ExecuteText(2, va("loadgame %s\n", uiInfo.savegameList[index].savegameFile));
            Menus_CloseAll(&uiInfo.uiDC);
        }
    } else if (I_stricmp(name, "Savegame") == 0) {
        int i;
        char name[32];

        name[0] = 0;
        I_strncpyz(name, ui_savegame->current.string, sizeof(name));
        if (!strlen(name)) {
            Menus_OpenByName(&uiInfo.uiDC, "save_name_popmenu");
        } else {
            for (i = 0; i < uiInfo.savegameCount; i++) {
                if (I_stricmp(name, uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[i]].savegameName) == 0) {
                    Menus_OpenByName(&uiInfo.uiDC, "save_overwrite_popmenu");
                    break;
                }
            }
            if (i == uiInfo.savegameCount) {
                Menus_CloseAll(&uiInfo.uiDC);
                SV_AddPendingSave(ui_savegame->current.string, "", "", SAVE_TYPE_CONSOLE, 6);
            }
        }
    } else if (I_stricmp(name, "forcesave") == 0) {
        if (!strlen(name)) {
            Menus_OpenByName(&uiInfo.uiDC, "save_name_popmenu");
        } else {
            Menus_CloseAll(&uiInfo.uiDC);
            SV_AddPendingSave(ui_savegame->current.string, "", "", SAVE_TYPE_CONSOLE, 6);
        }
    } else if (I_stricmp(name, "DelSavegame") == 0) {
        UI_DelSavegame();
    } else if (I_stricmp(name, "SavegameSort") == 0) {
        int sortColumn;

        if (!Int_Parse(args, &sortColumn))
            return;
        if (sortColumn == uiInfo.savegameStatus.sortKey)
            uiInfo.savegameStatus.sortDir = !uiInfo.savegameStatus.sortDir;
        UI_SavegameSort(sortColumn, 1);
    } else if (I_stricmp(name, "addPlayerProfiles") == 0) {
        UI_AddPlayerProfiles();
    } else if (I_stricmp(name, "sortPlayerProfiles") == 0) {
        uiInfo.playerProfileStatus.sortDir = uiInfo.playerProfileStatus.sortDir == 0;
        UI_SortPlayerProfiles(0);
    } else if (I_stricmp(name, "selectActivePlayerProfile") == 0) {
        UI_SelectActivePlayerProfile();
    } else if (I_stricmp(name, "createPlayerProfile") == 0) {
        UI_CreatePlayerProfile();
    } else if (I_stricmp(name, "deletePlayerProfile") == 0) {
        UI_DeletePlayerProfile();
    } else if (I_stricmp(name, "loadPlayerProfile") == 0) {
        UI_LoadPlayerProfile();
    } else if (I_stricmp(name, "playerstart") == 0) {
        UI_PlayerStart();
    } else if (I_stricmp(name, "LoadMods") == 0) {
        UI_LoadMods();
    } else if (I_stricmp(name, "playMovie") == 0) {
        if (sharedUiInfo.previewMovie >= 0)
            CIN_StopCinematic(sharedUiInfo.previewMovie);
        Cbuf_ExecuteText(2, va("cinematic %s 2\n", sharedUiInfo.movieList[sharedUiInfo.movieIndex]));
    } else if (I_stricmp(name, "RunMod") == 0) {
        Dvar_SetStringByName("fs_game", sharedUiInfo.modList[sharedUiInfo.modIndex].modName);
        Cbuf_ExecuteText(2, "vid_restart;");
    } else if (I_stricmp(name, "COD") == 0) {
        Dvar_SetStringByName("fs_game", "");
        Cbuf_ExecuteText(2, "vid_restart;");
    } else if (I_stricmp(name, "Quit") == 0) {
        Cbuf_ExecuteText(0, "quit");
    } else if (I_stricmp(name, "Controls") == 0) {
        Dvar_SetIntByName("cl_paused", 1);
        Key_SetCatcher(8);
        Menus_CloseAll(&uiInfo.uiDC);
        Menus_OpenByName(&uiInfo.uiDC, "setup_menu2");
    } else if (I_stricmp(name, "Leave") == 0) {
        Cbuf_ExecuteText(2, "disconnect\n");
        Key_SetCatcher(8);
        Menus_CloseAll(&uiInfo.uiDC);
        Menus_OpenByName(&uiInfo.uiDC, "main");
    } else if (I_stricmp(name, "closeingame") == 0) {
        Key_SetCatcher(Key_GetCatcher() & ~8);
        Key_ClearStates();
        Dvar_SetIntByName("cl_paused", 0);
        Menus_CloseAll(&uiInfo.uiDC);
    } else if (I_stricmp(name, "update") == 0) {
        if (String_Parse(args, name2, 0x400))
            UI_Update(name2);
    } else if (I_stricmp(name, "startSingleplayer") == 0) {
        Cbuf_ExecuteText(2, "startMultiplayer\n");
    } else if (I_stricmp(name, "startMultiplayer") == 0) {
        Cbuf_ExecuteText(2, "startMultiplayer\n");
    } else if (I_stricmp(name, "getLanguage") == 0) {
        Dvar_SetIntByName("ui_language", Dvar_GetInt("loc_language"));
        UI_VerifyLanguage();
    } else if (I_stricmp(name, "verifyLanguage") == 0) {
        UI_VerifyLanguage();
    } else if (I_stricmp(name, "updateLanguage") == 0) {
        Dvar_SetIntByName("loc_language", Dvar_GetInt("ui_language"));
        UI_VerifyLanguage();
        Cbuf_ExecuteText(2, "vid_restart\n");
    } else if (I_stricmp(name, "openMenuOnDvar") == 0 || I_stricmp(name, "openMenuOnDvarNot") == 0) {
        if (UI_GetOpenOrCloseMenuOnDvarArgs(args, name, dvarName, testValue, menuName))
            UI_OpenMenuOnDvar(name, menuName, dvarName, testValue);
    } else if (I_stricmp(name, "closeMenuOnDvar") == 0 || I_stricmp(name, "closeMenuOnDvarNot") == 0) {
        if (UI_GetOpenOrCloseMenuOnDvarArgs(args, name, dvarName, testValue, menuName))
            UI_CloseMenuOnDvar(name, menuName, dvarName, testValue);
    } else {
        Com_Printf("unknown UI script %s\n", name);
    }
}

int UI_FeederCount(float feederID)
{
    if (feederID == 16.0f)
        return uiInfo.savegameCount;
    if (feederID == 9.0f)
        return sharedUiInfo.modCount;
    if (feederID == 24.0f)
        return uiInfo.playerProfileCount;
    return 0;
}

const char *UI_FeederItemText(float feederID, int index, int column, Material **handle)
{
    static int lastColumn = -1;
    static int lastTime = 0;
    static int lastSaveColumn = -1;
    static int lastSaveTime = 0;

    // the server browser columns, unused in SP
    (void)lastColumn;
    (void)lastTime;

    *handle = 0;

    if (feederID == 9.0f) {
        if (index >= 0 && index < sharedUiInfo.modCount) {
            if (sharedUiInfo.modList[index].modDescr && *sharedUiInfo.modList[index].modDescr)
                return sharedUiInfo.modList[index].modDescr;
            return sharedUiInfo.modList[index].modName;
        }
    }
    if (feederID == 16.0f) {
        if (index >= 0 && index < uiInfo.savegameCount) {
            if (lastSaveColumn != column) {
                lastSaveColumn = column;
                lastSaveTime = uiInfo.uiDC.realTime;
            }
            switch (column) {
            case 0:
                return uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].savegameName;
            case 1:
                return uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].time;
            }
        }
    }
    if (feederID == 24.0f) {
        if (index >= 0 && index < uiInfo.playerProfileCount)
            return uiInfo.playerProfileName[uiInfo.playerProfileStatus.displayProfile[index]];
    }
    return "";
}

Material *UI_FeederItemImage(const float feederID, int index)
{
    return 0;
}

void UI_FeederSelection(float feederID, int index)
{
    if (feederID == 9.0f) {
        sharedUiInfo.modIndex = index;
    } else if (feederID == 16.0f) {
        if (index >= 0 && index < uiInfo.savegameCount) {
            if (Dvar_GetInt("developer"))
                Com_Printf("setting sel save to: %s\n  (savename: %s)\n",
                           uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].savegameName,
                           uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].savegameFile);
            Dvar_SetString((dvar_t *)ui_savegame, uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].savegameName);
            strcpy(legacyHacks->ui_savegameName, uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].savegameFile);
            strcpy(legacyHacks->ui_savegameInfo, uiInfo.savegameList[uiInfo.savegameStatus.displaySavegames[index]].savegameInfoText);
        }
    } else if (feederID == 24.0f) {
        if (index >= 0 && index < uiInfo.playerProfileCount)
            Dvar_SetString((dvar_t *)ui_playerProfileSelected, uiInfo.playerProfileName[uiInfo.playerProfileStatus.displayProfile[index]]);
    }
}

void UI_Pause(qboolean b)
{
    if (b) {
        Dvar_SetIntByName("cl_paused", 1);
        Key_SetCatcher(8);
    } else {
        Key_SetCatcher(Key_GetCatcher() & ~8);
        Key_ClearStates();
        Dvar_SetIntByName("cl_paused", 0);
    }
}

void UI_OpenMenu_f(void)
{
    Menus_OpenByName(&uiInfo.uiDC, Cmd_Args(1));
}

void UI_CloseMenu_f(void)
{
    Menus_CloseByName(&uiInfo.uiDC, Cmd_Args(1));
}

void UI_Init(void)
{
    MenuList *menuList;

    memset(&uiInfo, 0, sizeof(uiInfo));
    g_currentMenuType = UIMENU_NONE;
    g_ingameMenusLoaded = 0;

    UI_LoadSoundAliases();
    UI_RegisterDvars();

    Cmd_AddCommand("openmenu", UI_OpenMenu_f);
    Cmd_AddCommand("closemenu", UI_CloseMenu_f);

    String_Init();
    Menu_Setup(&uiInfo.uiDC);

    CL_GetScreenDimensions(&uiInfo.uiDC.screenWidth, &uiInfo.uiDC.screenHeight, &uiInfo.uiDC.screenAspect);

    if (uiInfo.uiDC.screenWidth * 480 > uiInfo.uiDC.screenHeight * 640)
        uiInfo.uiDC.bias = ((float)uiInfo.uiDC.screenWidth - (float)uiInfo.uiDC.screenHeight * 1.3333333730697632f) * 0.5f;
    else
        uiInfo.uiDC.bias = 0;

    Sys_Milliseconds();

    menuList = UI_LoadMenus("ui/menus.txt", 3);
    UI_AddMenuList(&uiInfo.uiDC, menuList);

    if (g_mapname[0])
        UI_MapLoadInfo(va("maps/%s.csv", g_mapname));

    UI_AssetCache();
    Menus_CloseAll(&uiInfo.uiDC);

    sharedUiInfo.previewMovie = -1;

    Dvar_RegisterBool("ui_multiplayer", 0, 0x1040);
}

void UI_KeyEvent(int key, qboolean down)
{
    menuDef_t *menu;

    if (!Menu_Count(&uiInfo.uiDC))
        return;

    menu = Menu_GetFocused(&uiInfo.uiDC);
    if (menu) {
        if (key == 0x1b && down && !Menus_AnyFullScreenVisible(&uiInfo.uiDC) && menu->onESC == 0)
            Menus_CloseAll(&uiInfo.uiDC);
        else
            Menu_HandleKey(&uiInfo.uiDC, menu, key, down);

        if (Menu_GetFocused(&uiInfo.uiDC))
            return;
    }

    Key_SetCatcher(Key_GetCatcher() & ~8);
    Key_ClearStates();
    if (!legacyHacks->cg_norender)
        Dvar_SetIntByName("cl_paused", 0);
}

void UI_MouseEvent(int dx, int dy)
{
    int *cursorX = &uiInfo.uiDC.cursorx;
    int *cursorY = &uiInfo.uiDC.cursory;

    *cursorX += dx;
    if (*cursorX < 0)
        *cursorX = 0;
    else if (*cursorX > 640)
        *cursorX = 640;

    *cursorY += dy;
    if (*cursorY < 0)
        *cursorY = 0;
    else if (*cursorY > 480)
        *cursorY = 480;

    if (Menu_Count(&uiInfo.uiDC) > 0) {
        Display_MouseMove(&uiInfo.uiDC, 0, *cursorX, *cursorY);
    }
}

uiMenuCommand_t UI_GetActiveMenu(void)
{
    return g_currentMenuType;
}

// Unused.
const char *UI_GetTopActiveMenuName(void)
{
    int topMenuStackIndex;

    topMenuStackIndex = uiInfo.uiDC.openMenuCount - 1;
    if (topMenuStackIndex < 0 || topMenuStackIndex >= uiInfo.uiDC.menuCount)
        return NULL;
    return uiInfo.uiDC.menuStack[topMenuStackIndex]->window.name;
}

qboolean UI_SetActiveMenu(int menu)
{
    char newMenu[256];
    const char *errorMsg;
    menuDef_t *pFocus;

    if (Menu_Count(&uiInfo.uiDC) <= 0)
        return 0;

    if (menu == UIMENU_BRIEFING && g_currentMenuType == UIMENU_BRIEFING)
        return 0;

    if (menu != UIMENU_SCRIPT_POPUP && menu != UIMENU_SCRIPT_POPUP_NO_MOUSE)
        g_currentMenuType = (uiMenuCommand_t)menu;

    switch (menu) {
    case UIMENU_NONE:
        Key_SetCatcher(Key_GetCatcher() & ~8);
        Key_ClearStates();
        Dvar_SetIntByName("cl_paused", 0);
        Menus_CloseAll(&uiInfo.uiDC);
        return 1;

    case UIMENU_MAIN:
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "main");
        errorMsg = Dvar_GetString("com_errorMessage");
        if (errorMsg[0])
            Menus_OpenByName(&uiInfo.uiDC, "error_popmenu");
        SND_FadeAllSounds(1.0f, 1000);
        return 1;

    case UIMENU_TEAM:
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "team");
        return 1;

    case UIMENU_NEED_CD:
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "needcd");
        return 1;

    case UIMENU_POSTGAME:
        Key_SetCatcher(8);
        Menus_CloseAll(&uiInfo.uiDC);
        Menus_OpenByName(&uiInfo.uiDC, "endofgame");
        return 1;

    case UIMENU_INGAME:
        Dvar_SetIntByName("cl_paused", 1);
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "main");
        return 1;

    case UIMENU_PREGAME:
        if (UI_AutoContinue()) {
            UI_PlayerStart();
            return 1;
        }
        Dvar_SetIntByName("cl_paused", 1);
        Key_SetCatcher(8);
        Menus_CloseAll(&uiInfo.uiDC);
        Menus_OpenByName(&uiInfo.uiDC, "pregame");
        return 1;

    case UIMENU_BRIEFING:
        Menus_CloseAll(&uiInfo.uiDC);
        Menus_OpenByName(&uiInfo.uiDC, "briefing");
        Menus_OpenByName(&uiInfo.uiDC, "loadbar");
        return 1;

    case UIMENU_DEADSCREEN:
        uiInfo.uiDC.cursorx = 320;
        uiInfo.uiDC.cursory = 448;
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "deadscreen");
        return 1;

    case UIMENU_VICTORYSCREEN:
        uiInfo.uiDC.cursorx = 320;
        uiInfo.uiDC.cursory = 448;
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "victoryscreen");
        return 1;

    case UIMENU_SCRIPT_POPUP:
    case UIMENU_SCRIPT_POPUP_NO_MOUSE:
        pFocus = Menu_GetFocused(&uiInfo.uiDC);
        if (pFocus && g_currentMenuType != UIMENU_SCRIPT_POPUP && g_currentMenuType != UIMENU_SCRIPT_POPUP_NO_MOUSE)
            return 0;
        strcpy(newMenu, legacyHacks->ui_newScriptMenu);
        if (!pFocus || I_stricmp(pFocus->window.name, newMenu)) {
            g_currentMenuType = UIMENU_SCRIPT_POPUP;
            if (menu == UIMENU_SCRIPT_POPUP_NO_MOUSE) {
                uiInfo.uiDC.cursorx = 639;
                uiInfo.uiDC.cursory = 479;
            } else {
                uiInfo.uiDC.cursorx = 320;
                uiInfo.uiDC.cursory = 240;
            }
            Key_SetCatcher(8);
            Menus_CloseAll(&uiInfo.uiDC);
            strcpy(legacyHacks->ui_scriptMenu, newMenu);
            legacyHacks->ui_scriptMenuIndex = legacyHacks->ui_newScriptMenuIndex;
            legacyHacks->ui_newScriptMenu[0] = 0;
            legacyHacks->ui_newScriptMenuIndex = -1;
            Menus_OpenByName(&uiInfo.uiDC, legacyHacks->ui_scriptMenu);
        }
        return 1;

    case UIMENU_PLAYER_PROFILE:
        Key_SetCatcher(8);
        Menus_OpenByName(&uiInfo.uiDC, "player_profile");
        SND_FadeAllSounds(1.0f, 1000);
        return 1;
    }

    return 0;
}

qboolean UI_IsFullscreen(void)
{
    return Menus_AnyFullScreenVisible(&uiInfo.uiDC);
}

void UI_DrawConnectScreen(void)
{
    UI_SetActiveMenu(UIMENU_BRIEFING);
    SCR_UpdateScreen();
}

float UI_GetBlurRadius(void)
{
    return uiInfo.uiDC.blurRadiusOut;
}

const char *UI_SafeTranslateString(const char *reference)
{
    static char errorString[1024];
    const char *translation;

    // 0x15-prefixed strings are already localized
    if (reference[0] == 0x15) {
        reference++;
    } else {
        translation = SEH_StringEd_GetString(reference);
        if (translation)
            return translation;
    }

    if ((loc_warnings)->current.boolean) {
        if ((loc_warningsAsErrors)->current.boolean) {
            Com_Error(ERR_LOCALIZATION, "Could not translate string \"%s\"", reference);
        } else {
            Com_Printf("^3WARNING: Could not translate string \"%s\"\n", reference);
        }

        strcpy(errorString, "^1UNLOCALIZED(^7");
        strcat(errorString, reference);
        strcat(errorString, "^1)^7");
        return errorString;
    }

    strcpy(errorString, reference);
    return errorString;
}

qboolean UI_AnyFullScreenMenuVisible(void)
{
    return Menus_AnyFullScreenVisible(&uiInfo.uiDC);
}

const char *UI_ReplaceConversionString(const char *sourceString, const char *replaceString)
{
    int convArgs[10];
    memset(convArgs, 0, sizeof(convArgs));
    convArgs[0] = 1;
    convArgs[1] = (int)replaceString;
    return UI_ReplaceConversions(sourceString, (ConversionArguments *)convArgs);
}

const char *UI_ReplaceConversionInt(const char *sourceString, int replaceInt)
{
    char tempString[32];
    int convArgs[10];
    memset(convArgs, 0, sizeof(convArgs));
    sprintf(tempString, "%d", replaceInt);
    convArgs[0] = 1;
    convArgs[1] = (int)tempString;
    return UI_ReplaceConversions(sourceString, (ConversionArguments *)convArgs);
}

const char *UI_ReplaceConversions(const char *sourceString, ConversionArguments *arguments)
{
    char outputString[0x400];
    int sourceStringLength;
    int index;
    int outputStringCounter;
    int argIndex;
    int argLen;
    int j;

    if (!strstr(sourceString, "&&"))
        return sourceString;

    sourceStringLength = strlen(sourceString);
    memset(outputString, 0, 0x400);
    outputStringCounter = 0;

    for (index = 0; index < sourceStringLength; ) {
        if (!strncmp(&sourceString[index], "&&", 2) && isdigit(sourceString[index + 2])) {
            argIndex = sourceString[index + 2] - '1';
            argLen = strlen(arguments->args[argIndex]);
            for (j = 0; j < argLen; j++) {
                outputString[outputStringCounter] = arguments->args[argIndex][j];
                outputStringCounter++;
            }
            index += 3;
        } else {
            outputString[outputStringCounter] = sourceString[index];
            outputStringCounter++;
            index++;
        }
    }

    return va(outputString);
}

void UI_CloseFocusedMenu(void)
{
    if (Menu_Count(&uiInfo.uiDC) <= 0)
        return;

    if (Menu_GetFocused(&uiInfo.uiDC) && !Menus_AnyFullScreenVisible(&uiInfo.uiDC))
        Menus_CloseAll(&uiInfo.uiDC);
}
