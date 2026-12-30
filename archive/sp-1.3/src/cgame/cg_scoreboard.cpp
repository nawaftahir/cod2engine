#include "cg_local.h"
#include "../client/client.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern const dvar_t *cg_paused;
extern const dvar_t *cg_drawpaused;
extern const dvar_t *cg_objectiveListWrapCountStandard;
extern const dvar_t *cg_objectiveListWrapCountWidescreen;
extern clientStatic_t cls;

extern const char *CL_GetConfigString(int index);
extern void CL_DrawStretchPic(float x, float y, float w, float h, int horzAlign, int vertAlign, float s0, float t0, float s1, float t1, const vec_t *color, Material *material);
extern const char *Info_ValueForKey(const char *s, const char *key);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern float *CG_FadeColor(int startMsec, int totalMsec, int fadeMsec);
extern void CG_HudMenuShowAllTimed(void);
extern Material *CG_ObjectiveIcon(int icon, int type);
extern float GetRealWidthFromVirtualWidth(float width);
extern float GetRealHeightFromVirtualHeight(float height);
extern void CalcScreenX(float *x, int horzAlign);
extern void CalcScreenY(float *y, int vertAlign);
extern const char *UI_SafeTranslateString(const char *key);
extern int UI_TextWidth(const char *text, int maxChars, Font_s *font, float scale);
extern int UI_TextHeight(Font_s *font, float scale);
extern void UI_DrawText(const char *text, int maxChars, Font_s *font, float x, float y, int horzAlign, int vertAlign, float scale, const vec_t *color, int style);
extern void UI_FillRect(float x, float y, float width, float height, int horzAlign, int vertAlign, const vec_t *color);
extern void UI_FillRectPhysical(float x, float y, float width, float height, const vec_t *color);
extern const char *SEH_LocalizeTextMessage(const char *msg, const char *context, msgLocErrType_t errType);
extern qboolean Language_IsAsian(void);
extern unsigned int SEH_ReadCharFromString(const char **ppsText, qboolean *pbIsTrailingPunctuation);

float CG_FadeObjectives(void);
void CG_DrawObjectiveBackdrop(vec_t *color);
void CG_DrawObjectiveHeader(const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle);
void CG_DrawObjectiveList(const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle);
void CG_DrawPausedMenuLine(const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle);
qboolean CG_DrawScoreboard(void);
void CG_ParseObjectiveChange(int num);

float CG_FadeObjectives(void)
{
    float *fadeColor;

    if (!cg_drawpaused->current.boolean)
        return 0.0f;
    if (cg->showScores)
        return 1.0f;

    fadeColor = CG_FadeColor(cg->scoreFadeTime, 300, 300);
    if (!fadeColor)
        return 0.0f;
    else
        return fadeColor[3];
}

void CG_DrawObjectiveBackdrop(vec_t *color)
{
    if (CG_FadeObjectives() == 0.0f)
        return;
    UI_FillRectPhysical(0.0f, 0.0f, (float)cls.vidConfig.width, (float)cls.vidConfig.height, color);
}

void CG_DrawObjectiveHeader(const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle)
{
    const char *translation;
    float fadeAlpha;
    float scaledVPixel;
    float lineWidth;
    float y;
    float x;
    vec4_t shadowColor = { 0.0f, 0.0f, 0.0f, 1.0f };

    fadeAlpha = CG_FadeObjectives();
    if (fadeAlpha == 0.0f)
        return;

    color[3] = fadeAlpha;
    shadowColor[3] = fadeAlpha;

    translation = UI_SafeTranslateString("CGAME_MISSIONOBJECTIVES");
    UI_DrawText(translation, 0x7fffffff, font, rect->x, rect->y, rect->horzAlign, rect->vertAlign, scale, color, textStyle);

    x = rect->x;
    lineWidth = -x;
    CalcScreenX(&x, rect->horzAlign);
    CalcScreenX(&lineWidth, 3);
    lineWidth -= x;

    int scaledHPixel = I_fround(GetRealWidthFromVirtualWidth(1.0f));
    scaledVPixel = (float)I_fround(GetRealHeightFromVirtualHeight(1.0f));

    y = rect->y;
    CalcScreenY(&y, rect->vertAlign);

    UI_FillRectPhysical((float)((double)scaledHPixel + (double)x), y + (scaledVPixel + scaledVPixel), lineWidth, 1.0f, shadowColor);
    UI_FillRectPhysical(x, y + scaledVPixel, lineWidth, scaledVPixel, color);
}

/* Draws every full line of the text, moves *objectivePos down and returns the last line.
   Name unknown (the Mac demo has it inlined). */
static const char *CG_WrapObjective(const char *text, float *objectivePos, float x, float stringHeight, float objectiveHeight,
                                           const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle)
{
    char subString[1024];
    int subStringLen;
    int maxObjLineWidth;
    const char *textEnd;
    int lineCharacters;

    if (cgs->viewAspect > 4.0f / 3.0f)
        maxObjLineWidth = cg_objectiveListWrapCountWidescreen->current.integer;
    else
        maxObjLineWidth = cg_objectiveListWrapCountStandard->current.integer;

    if (Language_IsAsian()) {
        // no spaces to break at, count characters
        textEnd = text;
        lineCharacters = 0;
        while (UI_TextWidth(text, 0, font, scale) > maxObjLineWidth) {
            if (UI_TextWidth(text, lineCharacters + 1, font, scale) > maxObjLineWidth) {
                UI_DrawText(text, lineCharacters, font, x, (stringHeight - rect->h) * 0.5f + *objectivePos, rect->horzAlign, rect->vertAlign, scale, color, textStyle);
                *objectivePos += objectiveHeight + 4.0f;
                text = textEnd;
                lineCharacters = 0;
            }
            SEH_ReadCharFromString(&textEnd, NULL);
            lineCharacters++;
        }
    } else {
    while (UI_TextWidth(text, 0, font, scale) > maxObjLineWidth) {
        subStringLen = strlen(text);
        do {
            subStringLen--;
            while (text[subStringLen] != ' ') {
                subStringLen--;
                if (!subStringLen)
                    return text;
            }
            strncpy(subString, text, subStringLen);
            subString[subStringLen] = 0;
        } while (UI_TextWidth(subString, 0, font, scale) > maxObjLineWidth);

        UI_DrawText(subString, 0x7fffffff, font, x, (stringHeight - rect->h) * 0.5f + *objectivePos, rect->horzAlign, rect->vertAlign, scale, color, textStyle);
        *objectivePos += objectiveHeight + 4.0f;
        text += subStringLen + 1;
    }
    }
    return text;
}

void CG_DrawObjectiveList(const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle)
{
    const char *translation;
    int objectiveIndex;
    float fadeAlpha;
    float stringHeight;
    float objectiveHeight;
    float objectivePos;
    float textPos;
    float lineTop;
    float lineHeight;
    float lineWidth;
    float x;
    Material *material;
    objectiveInfo_t *objectiveInfo;
    fadeAlpha = CG_FadeObjectives();
    if (fadeAlpha == 0.0f)
        return;

    vec4_t shadowColor = { 0.0f, 0.0f, 0.0f, fadeAlpha };
    vec4_t activeColor = { 0.6f, 0.6f, 0.6f, fadeAlpha };
    vec4_t currentColor = { 1.0f, 1.0f, 1.0f, fadeAlpha };
    vec4_t doneColor = { 0.35f, 0.35f, 0.35f, fadeAlpha };
    vec4_t failedColor = { 0.4f, 0.3f, 0.3f, fadeAlpha };

    stringHeight = (float)UI_TextHeight(font, scale);
    objectiveHeight = stringHeight > rect->h ? stringHeight : rect->h;
    objectivePos = rect->y;
    lineTop = objectivePos - stringHeight;
    textPos = 0.0f;

    for (objectiveIndex = 0; objectiveIndex < 16; objectiveIndex++) {
        objectiveInfo = &cg->objectives[objectiveIndex];

        switch (objectiveInfo->state) {
        case OBJST_ACTIVE:
            if (objectiveInfo->icon)
                material = CG_ObjectiveIcon(objectiveInfo->icon, 0);
            else
                material = cgs->media.checkbox_active;
            color = activeColor;
            break;
        case OBJST_INVISIBLE:
            objectivePos += objectiveHeight + 4.0f;
            continue;
        case OBJST_DONE:
            material = cgs->media.checkbox_done;
            color = doneColor;
            break;
        case OBJST_CURRENT:
            if (objectiveInfo->icon)
                material = CG_ObjectiveIcon(objectiveInfo->icon, 0);
            else
                material = cgs->media.checkbox_current;
            color = currentColor;
            break;
        case OBJST_FAILED:
            material = cgs->media.checkbox_fail;
            color = failedColor;
            break;
        default:
            continue;
        }

        if (material)
            CL_DrawStretchPic(rect->x, objectivePos - rect->h, rect->w, rect->h, rect->horzAlign, rect->vertAlign, 0.0f, 0.0f, 1.0f, 1.0f, color, material);

        translation = SEH_LocalizeTextMessage(objectiveInfo->string, "objective text", LOCMSG_SAFE);
        x = rect->x + rect->w + 12.0f;
        translation = CG_WrapObjective(translation, &objectivePos, x, stringHeight, objectiveHeight, rect, font, scale, color, textStyle);

        textPos = ((stringHeight - rect->h) * 0.5f) + objectivePos;
        UI_DrawText(translation, 0x7fffffff, font, x, textPos, rect->horzAlign, rect->vertAlign, scale, color, textStyle);
        objectivePos += objectiveHeight + 4.0f;
    }

    if (textPos == 0.0f)
        return;
    if (textPos - lineTop == 0.0f)
        return;

    // line between the checkboxes and the text
    lineWidth = (float)I_fround(GetRealWidthFromVirtualWidth(1.0f));
    lineHeight = textPos - lineTop;
    x = (12.0f - lineWidth) * 0.5f + rect->w + rect->x;
    CalcScreenX(&x, rect->horzAlign);
    UI_FillRect(x + lineWidth, lineTop + 1.0f, 1.0f, lineHeight, 5, rect->vertAlign, shadowColor);
    UI_FillRect(x, lineTop, lineWidth, lineHeight, 5, rect->vertAlign, color);
}

void CG_DrawPausedMenuLine(const rectDef_t *rect, Font_s *font, float scale, vec_t *color, int textStyle)
{
    float fadeAlpha;
    float fontHeight;
    float y;
    float x;

    fadeAlpha = CG_FadeObjectives();
    if (fadeAlpha == 0.0f)
        return;

    color[3] = fadeAlpha;
    fontHeight = (float)UI_TextHeight(font, scale);
    y = rect->y - fontHeight;
    int lineWidth = I_fround(GetRealWidthFromVirtualWidth(1.0f));
    fontHeight *= rect->h;
    x = rect->x - 6.0f;
    CalcScreenX(&x, rect->horzAlign);
    UI_FillRect(x, y, (float)lineWidth, fontHeight, 5, rect->vertAlign, color);
}

qboolean CG_DrawScoreboard(void)
{
    if (cg_paused->current.integer && cg_drawpaused->current.boolean)
        return 0;
    if (cg->predictedPlayerState.pm_type >= 4) // PM_DEAD
        return 0;
    if (!cg->showScores)
        return 0;

    CG_HudMenuShowAllTimed();
    return 1;
}

void CG_ParseObjectiveChange(int num)
{
    const char *configString;
    int prevRing;
    objectiveInfo_t *objectiveInfo;
    const char *keyValue;
    int i;
    char orgKeyName[8];
    objectiveState_t prevState;

    configString = CL_GetConfigString(num);
    objectiveInfo = &cg->objectives[num - CS_OBJECTIVES];

    if (!configString[0]) {
        objectiveInfo->state = OBJST_EMPTY;
    } else {
        prevState = objectiveInfo->state;
        keyValue = Info_ValueForKey(configString, "state");
        if (!keyValue[0])
            objectiveInfo->state = OBJST_EMPTY;
        else
            objectiveInfo->state = (objectiveState_t)atoi(keyValue);

        if (prevState != OBJST_CURRENT && objectiveInfo->state == OBJST_CURRENT)
            objectiveInfo->ringTime = cg->time;
    }

    if (objectiveInfo->state == OBJST_EMPTY) {
        for (i = 0; i < 8; i++) {
            VectorClear(objectiveInfo->origin[i]);
        }
        objectiveInfo->string[0] = 0;
        objectiveInfo->ringTime = -1;
        objectiveInfo->ringToggle = 0;
        objectiveInfo->icon = 0;
        return;
    }

    keyValue = Info_ValueForKey(configString, "str");
    if (!keyValue[0])
        objectiveInfo->string[0] = 0;
    else
        I_strncpyz(objectiveInfo->string, keyValue, sizeof(objectiveInfo->string));

    for (i = 0; i < 8; i++) {
        sprintf(orgKeyName, "org%d", i);
        keyValue = Info_ValueForKey(configString, orgKeyName);
        VectorClear(objectiveInfo->origin[i]);
        if (keyValue[0])
            sscanf(keyValue, "%f %f %f", &objectiveInfo->origin[i][0], &objectiveInfo->origin[i][1], &objectiveInfo->origin[i][2]);
    }

    prevRing = objectiveInfo->ringToggle;
    keyValue = Info_ValueForKey(configString, "ring");
    objectiveInfo->ringToggle = !keyValue[0] ? 0 : atoi(keyValue);
    if (prevRing != objectiveInfo->ringToggle)
        objectiveInfo->ringTime = cg->time;

    keyValue = Info_ValueForKey(configString, "icon");
    objectiveInfo->icon = !keyValue[0] ? 0 : atoi(keyValue);
}
