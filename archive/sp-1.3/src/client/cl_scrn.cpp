#include "client.h"
#include <stdlib.h>
#include <string.h>
#include <strings.h>
byte updateScreenCalled = 0;
// Unused; original name unknown.
int marker_cl_scrn, scrUnref2, scrUnref7, scrUnref9;
extern const vec4_t colorBlack;
extern refexport_t re;
extern clientActive_t * const cl;
extern clientConnection_t * const clc;
extern clientStatic_t cls;
#define stricmp strcasecmp

qboolean scr_initialized;
extern int com_errorEntered;

extern void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern int Cmd_Argc(void);
extern const char *Cmd_Argv( int arg );
extern "C" char *va( const char *format, ... );
extern void CG_DrawActiveFrame(int serverTime, DemoType demoType, CubemapShot cubemapShot, int cubemapSize, int frametime);
extern bool CG_IsFullViewportRendering(void);
extern void CL_SetFullScreenViewport(void);
extern float UI_GetBlurRadius(void);
extern void UI_Refresh(void);
extern int UI_IsFullscreen(void);
extern void UI_UpdateTime(int time);
extern void CL_ClearScene(void);
extern void CL_ResetSkeletonCache(void);
extern void CL_DrawLogo(void);
extern void Con_DrawConsole(void);
extern void SCR_DrawCinematic(void);
extern int Sys_IsMainThread(void);
extern void Sys_LoadingKeepAlive(void);
extern void CalcScreenPlacement(float *x, float *y, float *w, float *h, int horzAlign, int vertAlign);

void SCR_DrawSmallStringExt(int x, int y, const char *string, const vec_t *setColor);
void SCR_DrawConsoleString(int x, int y, const short int *string, int maxChars, const vec_t *setColor);
void SCR_Init(void);
DemoType CL_GetDemoType(void);
float CL_GetMenuBlurRadius(void);
static void CL_CubemapShotUsage(void);
void CL_CubemapShot_f(void);
static void SCR_UpdateFrame(void);
void SCR_UpdateScreenInternal(void);
void SCR_UpdateScreen(void);

// unreferenced
void SCR_DrawPic(float x, float y, float width, float height, int horzAlign, int vertAlign, Material *material)
{
    CalcScreenPlacement(&x, &y, &width, &height, horzAlign, vertAlign);
    re.DrawStretchPic(x, y, width, height, 0.0f, 0.0f, 1.0f, 1.0f, NULL, material);
}

// unreferenced
void SCR_DrawSmallChar(int x, int y, int ch, const vec_t *setColor)
{
    char string[2];
    int fontHeight;
    float fy;

    string[0] = ch;
    string[1] = 0;
    fontHeight = re.TextHeight(cls.consoleFont);
    fy = (float)y + (float)fontHeight;
    re.DrawText(string, 1, cls.consoleFont, (float)x, fy, 1.0f, 1.0f, setColor, 0);
}

void SCR_DrawSmallStringExt(int x, int y, const char *string, const vec_t *setColor)
{
    int fontHeight;
    float fy;

    fontHeight = re.TextHeight(cls.consoleFont);
    fy = (float)y + (float)fontHeight;
    re.DrawText(string, 0x7fffffff, cls.consoleFont, (float)x, fy, 1.0f, 1.0f, setColor, 0);
}

void SCR_DrawConsoleString(int x, int y, const short int *string, int maxChars, const vec_t *setColor)
{
    int fontHeight;
    float fy;

    fontHeight = re.TextHeight(cls.consoleFont);
    fy = (float)y + (float)fontHeight;
    re.DrawConsoleText(string, maxChars, cls.consoleFont, (float)x, fy, 1.0f, 1.0f, setColor, 0);
}

void SCR_Init(void)
{
    scr_initialized = 1;
}

qboolean CL_IsCGameRendering(void)
{
    if (!cls.uiStarted)
        return 0;
    if (UI_IsFullscreen())
        return 0;
    return clc->state == CA_ACTIVE;
}

DemoType CL_GetDemoType(void)
{
    return (DemoType)(cls.demoplaying != 0);
}

void CL_CGameRendering(void)
{
    DemoType demoType;

    if (cls.demoplaying)
        demoType = (DemoType)1;
    else
        demoType = (DemoType)0;

    CG_DrawActiveFrame(cl->serverTime, demoType, CUBEMAPSHOT_NONE, 0, cls.animFrametime);
}

void CL_DrawScreen(void)
{
    if (!CG_IsFullViewportRendering())
        CL_SetFullScreenViewport();
    Con_DrawConsole();
}

void SCR_DrawScreenField(void)
{
    if (!cls.uiStarted) {
        re.ClearScreen(1, colorBlack, 0.0f, 0);
        return;
    }

    if (clc->state == CA_MAP_RESTART) {
        re.ClearScreen(1, colorBlack, 0.0f, 0);
        return;
    }

    if (clc->state != CA_ACTIVE && clc->state != CA_CINEMATIC)
        re.ClearScreen(1, colorBlack, 0.0f, 0);

    UI_UpdateTime(cls.realtime);

    if (!UI_IsFullscreen()) {
        switch (clc->state) {
        case CA_CINEMATIC:
            SCR_DrawCinematic();
            break;
        case CA_LOGO:
            CL_DrawLogo();
            if (clc->state != CA_LOGO)
                return;
            break;
        case CA_DISCONNECTED:
            return;
        case CA_LOADING:
            UI_Refresh();
            break;
        case CA_ACTIVE:
            CL_CGameRendering();
            break;
        default:
            Com_Error(ERR_FATAL, "\x15SCR_DrawScreenField: bad clc->state");
            break;
        }
    }

    if ((cl->keyCatchers & 8) && clc->state != CA_CINEMATIC)
        UI_Refresh();

    re.EndView(0);
}

float CL_GetMenuBlurRadius(void)
{
    if ((cl->keyCatchers & 8) && cls.uiStarted && clc->state != CA_CINEMATIC)
        return UI_GetBlurRadius();

    return 0.0f;
}

// empty and unreferenced; name unknown
void SCR_Stub(void)
{
}

static void SCR_UpdateFrame(void)
{
    re.BeginFrame();
    CL_ClearScene();
    if (Sys_IsMainThread())
        CL_ResetSkeletonCache();
    SCR_DrawScreenField();
    re.DoneRenderingViews();
    CL_DrawScreen();
    re.EndFrame();
    Sys_IsMainThread();
}

void SCR_UpdateScreenInternal(void)
{
    if (updateScreenCalled)
        return;

    if (::clc->state == CA_LOADING)
        Sys_LoadingKeepAlive();

    if (scr_initialized && !com_errorEntered) {
        updateScreenCalled = 1;
        SCR_UpdateFrame();
        updateScreenCalled = 0;
    }
}

void SCR_UpdateScreen(void)
{
    SCR_UpdateScreenInternal();
}

static void CL_CubemapShotUsage(void)
{
    Com_Printf("Syntax: cubemapShot size basefilename [lighting r g b | fresnel n0 n1]\n");
    Com_Printf("* size must be a power of 2 that is at least 4 and not more than 1024.\n");
    Com_Printf("* screenshots will be written to 'env/basefilename_*.tga'\n");
    Com_Printf("* basefilename must not exceed %i chars\n", 40);
    Com_Printf("* If 'lighting' is specified, a diffuse environment-based lighting cubemap is generated.\n");
    Com_Printf("  This takes exponentially longer to make larger image sizes.\n");
    Com_Printf("  16 is a good iteration size.  32 is a good final image size.\n");
    Com_Printf("* If 'fresnel' is specified, the alpha channel of the cubemap contains the reflection factor.\n");
    Com_Printf("  n0 and n1 are the index of refraction of the 'air' and 'water' surfaces, respectively.\n");
    Com_Printf("  The index of refraction must always be 1 or greater.\n");
    Com_Printf("  This is always calculated, and defaults to air-water interface (n0 = 1, n1 = 1.333).\n");
}

void CL_CubemapShot_f(void)
{
    static const char *szShotName[] = { "_up", "_dn", "_lf", "_rt", "_ft", "_bk" };
    char szBaseName[64];
    float rgb[3];
    float n0, n1;
    int size;
    int side;
    int maxSize;
    byte isLightingShot;

    if (!cl->cgameInitialized) {
        Com_Printf("must be in a map to use this command\n");
        return;
    }
    if (Cmd_Argc() < 3 || strlen(Cmd_Argv(2)) > 40) {
        CL_CubemapShotUsage();
        return;
    }
    strcpy(szBaseName, Cmd_Argv(2));
    size = atoi(Cmd_Argv(1));
    if (size < 4 || size > 1024 || (size & (size - 1))) {
        CL_CubemapShotUsage();
        return;
    }

    isLightingShot = 0;
    VectorClear(rgb);
    n0 = 1.0f;
    n1 = 1.333f;
    if (Cmd_Argc() == 7) {
        if (stricmp(Cmd_Argv(3), "lighting")) {
            CL_CubemapShotUsage();
            return;
        }
        rgb[0] = (float)atof(Cmd_Argv(4));
        rgb[1] = (float)atof(Cmd_Argv(5));
        rgb[2] = (float)atof(Cmd_Argv(6));
        isLightingShot = 1;
    } else if (Cmd_Argc() == 6) {
        if (stricmp(Cmd_Argv(3), "fresnel")) {
            CL_CubemapShotUsage();
            return;
        }
        n0 = (float)atof(Cmd_Argv(4));
        n1 = (float)atof(Cmd_Argv(5));
        if (n0 < 1.0f || n1 < 1.0f) {
            CL_CubemapShotUsage();
            return;
        }
    } else if (Cmd_Argc() != 3) {
        CL_CubemapShotUsage();
        return;
    }

    maxSize = ((cls.vidConfig.width < cls.vidConfig.height) ? cls.vidConfig.width : cls.vidConfig.height) - 2;
    if (size > maxSize) {
        Com_Printf("The cubemapshot size may not exceed %i for ths resolution.  Try reducing the cubemapshot size or increasing your screen resolution.\n", maxSize);
        return;
    }

    CL_ResetSkeletonCache();
    for (side = 1; side < 7; side++) {
        re.BeginCubemapShot(size, 1);
        re.BeginFrame();
        CL_ClearScene();
        CG_DrawActiveFrame(cl->serverTime, CL_GetDemoType(), (CubemapShot)side, size, 0);
        re.EndFrame();
        re.EndCubemapShot((CubemapShot)side);
    }
    if (isLightingShot)
        re.LightingFromCubemapShots(rgb);
    for (side = 1; side < 7; side++)
        re.SaveCubemapShot(va("env/%s%s.tga", szBaseName, szShotName[side - 1]), (CubemapShot)side, n0, n1);
}
