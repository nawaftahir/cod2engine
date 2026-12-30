#include "ui_local_mp.h"

extern void CL_DrawStretchPic(float x, float y, float w, float h, int horzAlign, int vertAlign, float s0, float t0, float s1, float t1, const vec_t *color, Material *material);
extern void CL_DrawStretchPicPhysical(float x, float y, float w, float h, float s1, float t1, float s2, float t2, const vec_t *color, Material *material);
extern int Dvar_GetInt(const char *dvarName);
extern "C" int Hunk_Used(void);

extern sharedUiInfo_t sharedUiInfo;

void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material);
void UI_DrawLoadBar(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material);
void UI_FillRectPhysical(float x, float y, float width, float height, const vec_t *color);
void UI_FillRect(float x, float y, float width, float height, int horzAlign, int vertAlign, const vec_t *color);

float UI_ClampCvar(float min, float max, float val)
{
    if (val < min)
        return min;
    if (val > max)
        return max;
    return val;
}

void Cbuf_AddText(const char *text);

void UI_StartDemoLoop(void)
{
    Cbuf_AddText("d1\n");
}

void UI_DrawHandlePic(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material)
{
    float s0, t0, s1, t1;

    if (w < 0.0f) {

        w = -w;
        s0 = 1.0f;
        s1 = 0.0f;
    } else {
        s0 = 0.0f;
        s1 = 1.0f;
    }

    if (h < 0.0f) {

        h = -h;
        t0 = 1.0f;
        t1 = 0.0f;
    } else {
        t0 = 0.0f;
        t1 = 1.0f;
    }

    CL_DrawStretchPic(x, y, w, h, horzAlign, vertAlign, s0, t0, s1, t1, color, material);
}

void UI_DrawLoadBar(float x, float y, float w, float h, int horzAlign, int vertAlign, const vec_t *color, Material *material)
{
    int expectedHunk;
    float percentDone;

    expectedHunk = Dvar_GetInt("com_expectedHunkUsage");

    if (expectedHunk > 0) {

        percentDone = (float)Hunk_Used() / (float)expectedHunk;

        if (percentDone > 1.0f)
            percentDone = 1.0f;
    } else {
        percentDone = 0.0f;
    }

    CL_DrawStretchPic(x, y, percentDone * w, h, horzAlign, vertAlign, 0.0f, 0.0f, percentDone, 1.0f, color, material);
}

void UI_FillRectPhysical(float x, float y, float width, float height, const vec_t *color)
{
    Material *whiteMaterial;

    whiteMaterial = sharedUiInfo.assets.whiteMaterial;

    if (whiteMaterial) {

        CL_DrawStretchPicPhysical(x, y, width, height, 0.0f, 0.0f, 0.0f, 0.0f, color, whiteMaterial);
    }
}

void UI_FillRect(float x, float y, float width, float height, int horzAlign, int vertAlign, const vec_t *color)
{
    Material *whiteMaterial;

    whiteMaterial = sharedUiInfo.assets.whiteMaterial;

    if (whiteMaterial) {

        CL_DrawStretchPic(x, y, width, height, horzAlign, vertAlign, 0.0f, 0.0f, 0.0f, 0.0f, color, whiteMaterial);
    }
}

extern uiInfo_t *uiInfo;

qboolean UI_CursorInRect(int x, int y, int w, int h)
{
    if (uiInfo->uiDC.cursorx < x || uiInfo->uiDC.cursory < y
        || uiInfo->uiDC.cursorx > x + w || uiInfo->uiDC.cursory > y + h)
        return 0;
    return 1;
}
void Window_SetOffsetTime(Window *w, int offsetTime)
{
    w->offsetTime[0] = offsetTime;
}

void Window_SetRect(Window *w, const UiRectangle *rect)
{
    w->rect[0] = *rect;
}

