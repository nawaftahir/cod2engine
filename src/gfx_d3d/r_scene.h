#pragma once
#include "r_local.h"
#include "gfx.h"
#include <stddef.h>
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
extern const dvar_t *r_lockPvs;
extern const dvar_t *r_lodScale;
extern const dvar_t *r_lodBias;
extern const dvar_t *r_znear;
extern const dvar_t *r_znear_depthhack;
extern "C" void MatrixForViewer(float mtx[4][4], const vec3_t origin, const vec3_t axis[3]);
extern "C" void InfinitePerspectiveMatrix(float mtx[4][4], float fov_x, float fov_y, float zNear);
extern "C" void MatrixMultiply44(const float first[4][4], const float second[4][4], float out[4][4]);
extern "C" void MatrixInverse44(const float *matrix, float *out);
extern const dvar_t *fx_sort;
extern const dvar_t *r_drawBModels;
void R_ClearDpvsScene();
static byte LerpByte(byte from, byte to, float frac);
extern const dvar_t *r_dlightLimit;
void R_SkinXModel(GfxSceneEntity *sceneEnt, GfxEntity *ent, int smodelIndex);
void R_SkinSceneDObj(GfxSceneEntity *sceneEnt, GfxEntity *ent);
extern const dvar_t *r_showTriCounts;
extern const dvar_t *r_showVertCounts;
extern const dvar_t *r_showSurfCounts;
void R_AddScaledDebugString(DebugGlobals *debug, const GfxViewParms *viewParms,
    const float *origin, const float *color, const char *text);
extern const dvar_t *com_statmon;
void R_DrawModel(int entIndex);
extern DxGlobals dx;
extern vidConfig_t vidConfig;
extern const dvar_t *r_clearColor;
extern const dvar_t *r_clearColor2;
#include "r_names.h"
#include "r_host.h"
#include "r_material.h"
GfxViewParms *R_AllocViewParms();
int XSurfaceGetNumTris(const XSurface *surface);
int XSurfaceGetNumVerts(const XSurface *surface);
extern "C" void OrthographicMatrix(float mtx[4][4], float width, float height, float depth);
void R_AddCmdDrawSurfsOrder0(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType techType);
#ifdef GFX_TOOLS
void R_GenerateShadowCookies(const GfxViewParms *viewParmsDpvs, const GfxViewParms *viewParmsDraw, ShadowCookieList *shadows);
#else
void R_AddCmdDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType techType, GfxDrawSurfOrder order);
void R_GenerateShadowCookies(const GfxViewParms *viewParms, ShadowCookieList *shadows);
struct GfxRenderTarget;
void R_InitFrameBuffer(GfxRenderTarget *renderTarget);
#endif
void R_AddDrawSurf(const surfaceType_t *surface, int entIndex, const Material *material, int lmapIndex);
extern const dvar_t *r_zFeather;
void R_AddCmdBeginView(int viewCount, const GfxSceneDef *sceneDef,
    const GfxViewParms *viewParms, const GfxLodParms *lodParms);
void R_AddCmdSetRenderTarget(GfxRenderTargetId renderTargetId);
void R_AddCmdSetViewport(int x, int y, int width, int height);
void R_AddCmdClearScreen(int whichToClear, const float *color, float depth, int stencil);
void R_AddCmdLightProperties(int lightIndex, const GfxLight *light);
void R_AddCmdDrawSun(int viewIndex);
struct GfxDrawGroupCommands
{
    bool isIssuingGlue;
    int begin;
    int perView[GFX_MAX_CLIENT_VIEWS];
    int end;
};
extern GfxDrawGroupCommands delayedGroup[R_DRAWGROUP_COUNT];
int R_BeginDrawGroupSection(int group);
void R_BeginDrawGroupLoop(int group, int view);
int R_EndDrawGroupLoop(int group, int view);
void R_EndDrawGroupSection(int group);
void R_AddCmdDrawFullScreenColoredQuad(float s0, float t0, float s1, float t1,
    const vec_t *color, MaterialHandle material);
void R_AddCmdApplyEarlyPostEffects();
void R_AddCmdApplyLatePostEffects(float blurRadius);
void R_AddCmdDrawSunPostEffects(int viewIndex);
void R_DrawShadowCookies(int viewIndex, const GfxViewParms *viewParms, const ShadowCookieList *shadows);
struct GfxSceneRenderOptions
{
    float blurRadius;
    Bool fullScreen;
};
extern const dvar_t *r_fullbright;
extern const dvar_t *r_debugShader;
extern const dvar_t *sc_enable;
extern const dvar_t *sc_showOverlay;
extern const dvar_t *r_dlightLimit;
extern const dvar_t *r_showTris;
extern const dvar_t *r_norefresh;
extern const dvar_t *r_debugEntCounts;
int R_CellForPoint(const vec_t *origin);
void R_AddWorldSurfacesDpvs(const GfxViewParms *viewParms, int cameraCell);
void R_PopulateCandidates(const float *viewOrigin, ShadowCandidate *candidates);
void R_AddCasters(const GfxViewParms *viewParms, const ShadowCandidate *candidates,
    ShadowCookieList *shadows);
int R_GetPointLightPartitions(const GfxDrawSurf *drawSurfs, int drawSurfCount,
    PointLightPartition *partitions, int maxPartitions);
void R_UnlockSkinnedCache();
void R_DrawShadowCookieOverlay();
void RB_LogPrint(const char *text);
void FX_UpdateAndDraw();
void CG_AddMarks();
static byte LerpByte(byte from, byte to, float frac);
