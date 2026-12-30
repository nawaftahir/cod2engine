#include "r_local.h"
#include "universal/com_math.h"
#ifdef GFX_TOOLS
static __forceinline __int64 RB_Rdtsc() { __asm rdtsc } // original name unknown
#else
static __forceinline __int64 RB_Rdtsc();
#endif
#include "rb_backend.h"
#include "rb_tess.h"
#include <dxerr9.h>
#include "r_tess_dispatch.h"
#include "r_entity.h"
#include "r_sun_state.h"
#include "rb_commands.h"
#include "r_permanent.h"
#include "r_font.h"
#include "gfx_types.h"
#ifdef GFX_TOOLS
#define RB_LOCAL static
#else
#define RB_GPU_STATIC
#define RB_LOCAL
#endif

GfxTessSurfaceFunction const rb_tessTable[SF_NUM_SURFACE_TYPES] =
{
    RB_TessBad, RB_TessPoly, RB_TessBackEndEntity, RB_TessXModelSkinned, RB_TessXModelRigid,
#ifdef GFX_TOOLS
    0,
#else
    RB_TessStaticModelCached,
#endif
    RB_TessTriangles, 0
};
extern const float identityMatrix44[4][4];
void RB_EndSurface();
void RB_BeginSurface(const Material *material, int technique, int lightmap);
RB_LOCAL void RB_SetVertex2D(int index, float x, float y, float s, float t, unsigned int color);
void RB_ChangeIndices(IDirect3DIndexBuffer9 *ib);
GfxBackEndData *backEndData;
__declspec(align(128)) GfxTess tess;
__declspec(align(128)) r_backEndGlobals_t backEnd;
void RB_SetViewport(const GfxViewport *viewport);
void R_QuantizeCachedColor(const float *color, byte *out);
#pragma warning(disable: 4035)
RB_LOCAL void RB_FinishGpuFence();
RB_LOCAL void R_InsertGpuFence();
RB_LOCAL void RB_AbandonGpuFence();
RB_LOCAL void RB_AdaptiveGpuSyncFinal();
RB_LOCAL void RB_BeginBenchmarkGpu(LARGE_INTEGER *time);
RB_LOCAL void RB_EndBenchmarkGpu(LARGE_INTEGER *time);
RB_LOCAL void RB_BeginScene();
RB_LOCAL void RB_SetFrustumConstants();
int R_IsGpuFenceFinished();
void RB_GpuWaited(int ticks);
void RB_AdaptiveGpuSyncWait();
void RB_AdaptiveGpuSyncTarget();
extern const dvar_t *r_glow;
extern const dvar_t *r_fullbright;
extern const dvar_t *r_showFbColorDebug;
extern const dvar_t *r_blur;
void RB_InitSceneViewport();
void RB_InitBackendGlobalStructs();
static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color);
void RB_UpdateColor(const float *color_allies, const float *color_axis);
void RB_SetRenderTarget(GfxRenderTargetId target);
void RB_UpdateViewportConstants();
void RB_DrawStretchPic(const Material *material, float x, float y, float w, float h, float s0, float t0, float s1, float t1, unsigned int color
#ifdef GFX_TOOLS
    , GfxPrimStatsTarget statsTarget
#endif
    );
void RB_Set2D();
extern "C" void MatrixIdentity44(float matrix[4][4]);
void RB_ChangedWorldMatrix(float scale);
void RB_SetMatricesForView(const GfxViewParms *viewParms);
void RB_TouchAllImages();
RB_LOCAL void RB_SetVertex3D(int index, float x, float y, float z, float s, float t, const unsigned int *color);
RB_LOCAL void RB_SetVertex4D(int index, float x, float y, float z, float w, float s, float t, const unsigned int *color);
RB_LOCAL void RB_SetLitVertex4D(int index, float x, float y, float z, float w, float nx, float ny, float nz, float s, float t, const unsigned int *color);
RB_LOCAL double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end);
void RB_Set3D();
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows, const byte *data);
#include <math.h>
extern const dvar_t *sc_blur;
extern const dvar_t *r_distortion;
IDirect3DSurface9 *Image_GetSurface(GfxImage *image);
void RB_ProjectionMatrixChanged();
void RB_SetViewMatrix(const D3DMATRIX *matrix);
void R_FlushStaticModelCache();
extern const dvar_t *r_textureMode;
extern const dvar_t *r_anisotropy;
extern const dvar_t *r_cosinePowerMapShift;
extern const dvar_t *r_outdoorFeather;
extern const dvar_t *r_aaAlpha;
void RB_DecideDefaultSamplerState();
void RB_SetAnisotropy();
void RB_SetAlphaAntiAliasingState(int stateBits0);
#ifndef GFX_TOOLS
static
#endif
void RB_CopyBackBufferToSurface(GfxImage *image);
static void RB_BlurShadowPass(float minCoord, float maxCoord);
static void RB_DrawTriangles_Internal(const Material *material, int technique, short indexCount, const unsigned short *indices, short vertexCount, const float (*xyzw)[4], const float (*normals)[3], const unsigned int *colors, const float (*texCoords)[2]);
static void RB_DrawPoints2D(const GfxCmdDrawPoints *cmd);
static void RB_DrawPoints3D(const GfxCmdDrawPoints *cmd);
#ifdef GFX_TOOLS
void RB_DrawLines2D(int count, int width, const GfxPointVertex *verts);
#endif
void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest);
void RB_EndFrame();
RB_LOCAL void RB_UpdateBackEndDvarOptions();
#ifdef GFX_TOOLS
const Material *Material_FromHandle(struct Material *handle);
#endif
void RB_TessEntity(const GfxEntity *ent);
GfxFogOffset RB_FogOffset();
extern const dvar_t *r_depthPrepassModels, *r_drawDecals;
void RB_PushMatrixStack();
void RB_PopMatrixStack();
void RB_SetDepthRange(float nearValue, float farValue);
void RB_SetDepthHackNearClip(float nearClip);
void RB_UpdateViewport();
void MatrixSet44(float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale);
void RB_DrawSun(int viewIndex);
void RB_DrawSunPostEffects(int viewIndex);
extern const dvar_t *r_glowRadius[2], *r_glowSkyBleedIntensity[2], *r_glowBloomIntensity[2];
extern const dvar_t *r_glowBloomCutoff, *r_glowBloomDesaturation, *r_showFloatZDebug, *sc_showDebug;
void RB_GlowFilterImage(float radius[2]);
void RB_GaussianFilterImage(float radius, GfxRenderTargetId target);
typedef void (*GfxRenderCommandFunction)(GfxRenderCommandExecState *state);
extern GfxRenderCommandFunction const RB_RenderCommandTable[];
void RB_SetIndices(IDirect3DIndexBuffer9 *ib);
void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1, unsigned int color);
RB_LOCAL void RB_FullScreenColoredFilter(const Material *material, unsigned int color);
void RB_FullScreenFilter(const Material *material);
void RB_ClearScreen(byte whichToClear, const float *color, float depth, byte stencil);
void RB_FinishGpu();
RB_LOCAL void RB_SetLineMaterialDepthBits(Material *material, unsigned int bits);
RB_LOCAL void RB_UpdateOutdoorFeather();
void RB_LookupColor(byte c, byte *color);
RB_LOCAL void RB_DrawChar(const Material *material, float x, float y, float w, float h, const Glyph *glyph, unsigned int color);
static void RB_DrawCursor(const Material *material, char cursor, float x, float y, Font_s *font, float xScale, float yScale, unsigned int color);
static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, GfxColor color, int style, int cursorPos, char cursor);
static void RB_DrawCharInSpace(const Material *material, const float *org, const float *width, const float *height, const Glyph *glyph, unsigned int color);
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *org, const float *xPixelStep, const float *yPixelStep, unsigned int color);
static void RB_SetMaterialTime(float time);
void RB_SetShadowLookupMatrix(const D3DMATRIX *matrix);
void RB_SetProjectionMatrix(const D3DMATRIX *matrix);
void RB_SetWorldMatrixForEntity(const GfxEntity *re);
GfxCodeMatrix *RB_GetActiveWorldMatrix();
bool RB_GetViewport(GfxViewport *outViewport);
void RB_DrawEditorSurfs(int firstSurf, int surfCount);
void R_DecomposeSort(unsigned int sortValue, int *entIndex, const Material **material, int *lmapIndex);
#ifdef GFX_TOOLS
static bool RB_IsGpuFinished();
#else
RB_GPU_STATIC Bool RB_IsGpuFinished();
#endif
RB_LOCAL int RB_IsGpuFenceFinished();
static void RB_DrawEditorSurfsCmd(GfxRenderCommandExecState *execState);
static int RB_DrawSurfTechnique(int technique, int lightmap, int entityIndex);
static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int count, int technique, int order);
static void RB_DrawResolvedChannelDebug();
static void RB_ShowFbColorDebug_Screen();
static void RB_ShowShadowsDebug();
static void RB_ApplyGlowEffectPass(int index, GfxImage *image);
static void RB_ApplyGlowEffect();
static int RB_GetGlowRadii(float radius[2]);
static void RB_CalcGlowEffect();
static void RB_BlurScreen(float radius);
static void RB_ApplyLatePostEffects(float blurRadius);
static float RB_BenchmarkRepeatedCalls(const Material *material, float width, float height, int count);
RB_LOCAL float RB_TestFillPass2D(const Material *material);
static float RB_TestFillPass3D(const Material *material, int technique);
static void RB_TestFill();
RB_LOCAL float RB_TestTransformStatic();
float RB_TestTransformSkinned();
RB_LOCAL float RB_TestTransformDynamic(const Material *material);
static void RB_TestTransform();
void RB_ExecuteRenderCommands(const void *data);
void RB_RegisterBackendAssets();
void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w);
#ifndef GFX_TOOLS
unsigned char RB_NeedsSceneCopy(float blurRadius);
#endif
void RB_WritePointVertex(int vertIndex, const float *xyz, unsigned int color);
static void RB_GotoCmd(GfxRenderCommandExecState *state);
static void RB_CallCmd(GfxRenderCommandExecState *state);
static void RB_ReturnCmd(GfxRenderCommandExecState *state);
static void RB_SetMaterialColorCmd(GfxRenderCommandExecState *state);
static void RB_SetRenderTargetCmd(GfxRenderCommandExecState *state);
static void RB_SetViewportCmd(GfxRenderCommandExecState *state);
static void RB_StretchPicCmd(GfxRenderCommandExecState *state);
static void RB_DrawFullScreenColoredQuadCmd(GfxRenderCommandExecState *state);
static void RB_DrawQuadPicCmd(GfxRenderCommandExecState *state);
static void RB_StretchPicRotateCmd(GfxRenderCommandExecState *state);
static void RB_SetLightPropertiesCmd(GfxRenderCommandExecState *state);
static void RB_SetStencilRefValueCmd(GfxRenderCommandExecState *state);
static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *state);
static void RB_SetClipPlanesCmd(GfxRenderCommandExecState *state);
static void RB_BeginViewCmd(GfxRenderCommandExecState *state);
static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *state);
static void RB_StretchRawCmd(GfxRenderCommandExecState *state);
#ifndef GFX_TOOLS
extern const dvar_t *r_gamma;
extern const dvar_t *r_ignoreHwGamma;
#endif
void RB_UpdateLogging();
void R_SetColorMappings();
static void RB_ApplyEarlyPostEffectsCmd(GfxRenderCommandExecState *state);
static void RB_SaveScreenCmd(GfxRenderCommandExecState *state);
static void RB_BlurShadowCookieCmd(GfxRenderCommandExecState *state);
static void RB_BlendSavedScreenCmd(GfxRenderCommandExecState *state);
static void RB_StencilPlanesCmd(GfxRenderCommandExecState *state);
static void RB_DrawTrianglesCmd(GfxRenderCommandExecState *state);
static void RB_DrawPointsCmd(GfxRenderCommandExecState *state);
static void RB_DrawLinesCmd(GfxRenderCommandExecState *state);
RB_LOCAL void RB_ClearScreenCmd(GfxRenderCommandExecState *execState);
void RB_DrawSunQuerySprite(SunFlareDynamic *flare);
void RB_AddSunEffects(SunFlareDynamic *flare);
#ifndef GFX_TOOLS
extern const dvar_t *r_drawSun;
#endif
inline const GfxCmdHeader *RB_NextCmdHeader(const GfxCmdHeader *header);
inline void RB_AdvanceCmd(GfxRenderCommandExecState *state);
static void RB_DrawTextCmd(GfxRenderCommandExecState *execState);
static void RB_DrawTextInSpaceCmd(GfxRenderCommandExecState *execState);
static void RB_DrawSpriteCmd(GfxRenderCommandExecState *state);
static void RB_DrawSurfsCmd(GfxRenderCommandExecState *state);
static void RB_DrawSunCmd(GfxRenderCommandExecState *state);
static void RB_DrawSunPostEffectsCmd(GfxRenderCommandExecState *state);
#ifdef GFX_TOOLS
static bool RB_UsingBlur(float blurRadius);
#else
unsigned char RB_UsingBlur(float blurRadius);
#endif
unsigned char RB_NeedsGlow();
static void RB_ApplyLatePostEffectsCmd(GfxRenderCommandExecState *state);
GfxRenderCommandFunction const RB_RenderCommandTable[] =
{
    0,
    RB_GotoCmd,
    RB_CallCmd,
    RB_ReturnCmd,
    RB_SetMaterialColorCmd,
    RB_SetLightPropertiesCmd,
    RB_SetStencilRefValueCmd,
    RB_StencilPlanesCmd,
    RB_SetClipPlanesCmd,
    RB_SetShadowCookieCmd,
    RB_SaveScreenCmd,
    RB_ClearScreenCmd,
    RB_BeginViewCmd,
    RB_SetViewportCmd,
    RB_SetRenderTargetCmd,
    RB_StretchPicCmd,
    RB_StretchPicRotateCmd,
    RB_StretchRawCmd,
    RB_DrawQuadPicCmd,
    RB_DrawSpriteCmd,
    RB_DrawFullScreenColoredQuadCmd,
    RB_DrawTextCmd,
    RB_DrawTextInSpaceCmd,
    RB_DrawSurfsCmd,
    RB_DrawSunCmd,
    RB_ApplyEarlyPostEffectsCmd,
    RB_ApplyLatePostEffectsCmd,
    RB_DrawSunPostEffectsCmd,
    RB_BlurShadowCookieCmd,
    RB_BlendSavedScreenCmd,
    RB_DrawPointsCmd,
    RB_DrawLinesCmd,
    RB_DrawTrianglesCmd,
    RB_TouchAllImagesCmd,
#ifdef GFX_TOOLS
    RB_DrawEditorSurfsCmd,
#endif
};
extern const dvar_t *r_testFill, *r_testFillEnable, *r_testTransform;
Bool Material_IsDefault(const Material *material);
extern "C" void MatrixForViewer(float matrix[4][4], const vec3_t origin, const vec3_t axis[3]);
extern "C" void InfinitePerspectiveMatrix(float matrix[4][4], float fov_x, float fov_y, float nearClip);
extern int g_disableRendering;
extern const dvar_t *r_skipBackEnd, *developer;
Bool R_RecoverLostDevice();
void RB_DrawDebug(const GfxViewParms *view);
void RB_ClearAllStreamSources();
Font_s *R_RegisterFont(const char *name, int imageTrack);
void Image_RebuildCosinePowerMap(float shift);
RB_LOCAL float RB_GetBlurRadius(float blurRadius);
static void RB_DrawDebugPostEffects();
#ifndef GFX_TOOLS
void RB_TessOverflow();
inline void RB_EndTessSurface();
inline void RB_SetTessTechnique(const Material *material, int techType, int lmapIndex);
inline void RB_SetTessDeclType(int declType);
void RB_Vec2Scale(const float *v, float s, float *out);
void RB_SwapColorBytes(const unsigned char *in, unsigned char *out);
unsigned int RB_PackColorBytes(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void RB_SetCodeConstantVec4(int constant, const float *value);
float *RB_GetCodeConstant(int constant);
void RB_CheckOverflow(int vertexCount, int indexCount);
void RB_SetFeedbackImage(GfxImage *image);
void RB_SetGammaRamp(const GfxGammaRamp *gammaTable);
static void RB_ShowFloatZDebug();
inline int RB_ClampNonNegative(int value)
{
    return value & ~(value >> 31);
}

void RB_Vec2Scale(const float *v, float s, float *out) // original name unknown
{
    out[0] = s * v[0];
    out[1] = s * v[1];
}

void RB_SwapColorBytes(const unsigned char *in, unsigned char *out) // original name unknown
{
    unsigned char color[4];
    color[3] = in[3];
    color[0] = in[2];
    color[1] = in[1];
    color[2] = in[0];
    out[2] = color[2];
    out[1] = color[1];
    out[0] = color[0];
    out[3] = color[3];
}

unsigned int RB_PackColorBytes(unsigned char r, unsigned char g, unsigned char b, unsigned char a) // original name unknown
{
    unsigned char color[4];
    color[2] = r;
    color[1] = g;
    color[0] = b;
    color[3] = a;
    return *(unsigned int *)color;
}

static __forceinline __int64 RB_Rdtsc() { __asm rdtsc } // original name unknown

inline void RB_EndTessSurface()
{
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
}

void RB_SetCodeConstantVec4(int constant, const float *value) // original name unknown
{
    float *dst = backEnd.codeConsts[constant - 128];
    dst[0] = value[0];
    dst[1] = value[1];
    dst[2] = value[2];
    dst[3] = value[3];
}

float *RB_GetCodeConstant(int constant) // original name unknown
{
    return backEnd.codeConsts[constant - 128];
}

inline void RB_SetTessTechnique(const Material *material, int techType, int lmapIndex)
{
    if (tess.material != material || tess.techType != techType)
    {
        RB_EndTessSurface();
        RB_BeginSurface(material, techType, lmapIndex);
    }
}

inline void RB_SetTessDeclType(int declType) // original name unknown
{
    if (tess.declType != declType)
    {
        RB_EndTessSurface();
        tess.declType = declType;
    }
}

void RB_TessOverflow()
{
    int declaration = tess.declType;
    RB_EndSurface();
    RB_BeginSurface(tess.material, tess.techType, tess.lmapIndex);
    RB_SetTessDeclType(declaration);
}

void RB_CheckOverflow(int vertexCount, int indexCount)
{
    if (tess.vertexCount + vertexCount > 5450 || tess.indexCount + indexCount > 0x100000)
        RB_TessOverflow();
}

void RB_SetFeedbackImage(GfxImage *image) // original name unknown
{
    backEnd.currentFeedbackImage = image;
}
#endif
void RB_SetIndices(IDirect3DIndexBuffer9 *ib) // original name unknown
{
    if (dxState.indexBuffer != ib)
        RB_ChangeIndices(ib);
}

static const GfxCmdHeader *RB_NextCmdHeader(const GfxCmdHeader *header) // original name unknown
{
    return (const GfxCmdHeader *)((const byte *)header + header->byteCount);
}

static void RB_AdvanceCmd(GfxRenderCommandExecState *execState) // original name unknown
{
    execState->cmd = RB_NextCmdHeader((const GfxCmdHeader *)execState->cmd);
}

#ifdef GFX_TOOLS
void RB_Set2D()
{
    GfxViewport viewport;
    D3DMATRIX transform, identity;
#line 204
    assert( !backEnd.projection2D );
    RB_EndTessSurface();
    backEnd.projection2D = 1;
    if (!RB_GetViewport(&viewport))
        return;

#line 212
    assertInt( viewport.width > 0, viewport.width );
    assertInt( viewport.height > 0, viewport.height );
    float inverseWidth = 1.0f / (float)viewport.width;
    float inverseHeight = 1.0f / (float)viewport.height;
    memset(&transform, 0, sizeof(transform));
    transform._11 = inverseWidth + inverseWidth;
    transform._22 = inverseHeight * -2.0f;
    transform._41 = -1.0f - inverseWidth;
    transform._42 = inverseHeight + 1.0f;
    transform._44 = 1.0f;
    MatrixIdentity44(identity.m);
    GfxCodeMatrices *matrices = &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
    matrices->projection.matrix[0] = transform;
    matrices->projection.valid[0] = 1;
    for (int valid = 1; valid <= 3; ++valid)
        matrices->projection.valid[valid] = 0;
    for (int index = 0; index <= 3; ++index)
    {
        matrices->world.matrix[index] = identity;
        matrices->world.valid[index] = 1;
    }
    matrices->view = matrices->world;
    matrices->worldView = matrices->world;
    matrices->viewProjection = matrices->projection;
    matrices->worldViewProjection = matrices->projection;
    matrices->normalizedWorld = matrices->world;
    matrices->normalizedWorldView = matrices->world;
    matrices->normalizedWorldViewProjection = matrices->world;
    if (r_rendererInUse->current.integer == 2)
    {

#line 253
        R_DX_CALL(dx.device->SetTransform( (D3DTRANSFORMSTATETYPE)(0 + 256), &identity ));
        R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, &identity ));
        R_DX_CALL(dx.device->SetTransform( D3DTS_PROJECTION, &transform ));
    }
    RB_SetCodeConstantFromArgs(128 + 11, 0.0f, 0.0f, 1.0f, 1.0f);
    RB_SetCodeConstantFromArgs(128 + 12, 0.0f, 0.0f, 1.0f, 0.0f);
    RB_SetCodeConstantFromArgs(128 + 13, 1.0f, 0.0f, 0.0f, 0.0f);
    RB_SetCodeConstantFromArgs(128 + 14, 0.0f, 1.0f, 0.0f, 0.0f);
}
#else
void RB_Set2D()
{
    RB_EndTessSurface();
    backEnd.projection2D = 1;
    GfxViewport viewport;
    if (dxState.viewportBehavior == 1)
    {
        viewport.width = dxState.renderTargetWidth;
        viewport.height = dxState.renderTargetHeight;
    }
    else
    {
        viewport = backEnd.sceneViewport;
    }
    D3DMATRIX transform, identity;
    memset(&transform, 0, sizeof(transform));
    MatrixIdentity44(identity.m);
    float inverseWidth = 1.0f / (float)viewport.width;
    float inverseHeight = 1.0f / (float)viewport.height;
    transform._11 = inverseWidth + inverseWidth;
    transform._22 = inverseHeight * -2.0f;
    transform._41 = -1.0f - inverseWidth;
    transform._42 = inverseHeight + 1.0f;
    transform._44 = 1.0f;
    GfxCodeMatrices *matrices = &backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
    matrices->projection.valid[0] = 1;
    matrices->projection.matrix[0] = transform;
    for (int valid = 1; valid <= 3; ++valid)
        matrices->projection.valid[valid] = 0;
    for (int index = 0; index <= 3; ++index)
    {
        matrices->world.matrix[index] = identity;
        matrices->world.valid[index] = 1;
    }
    matrices->view = matrices->world;
    matrices->worldView = matrices->world;
    matrices->viewProjection = matrices->projection;
    matrices->worldViewProjection = matrices->projection;
    matrices->normalizedWorld = matrices->world;
    matrices->normalizedWorldView = matrices->world;
    matrices->normalizedWorldViewProjection = matrices->world;
    if (r_rendererInUse->current.integer == 2)
    {
#line 518
        R_DX_CALL(dx.device->SetTransform( (D3DTRANSFORMSTATETYPE)(0 + 256), &identity ));
        R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, &identity ));
        R_DX_CALL(dx.device->SetTransform( D3DTS_PROJECTION, &transform ));
    }
    backEnd.codeConsts[11][0] = 0.0f;
    backEnd.codeConsts[11][1] = 0.0f;
    backEnd.codeConsts[12][0] = 0.0f;
    backEnd.codeConsts[12][1] = 0.0f;
    backEnd.codeConsts[12][3] = 0.0f;
    backEnd.codeConsts[13][1] = 0.0f;
    backEnd.codeConsts[13][2] = 0.0f;
    backEnd.codeConsts[13][3] = 0.0f;
    backEnd.codeConsts[14][0] = 0.0f;
    backEnd.codeConsts[14][2] = 0.0f;
    backEnd.codeConsts[14][3] = 0.0f;
    backEnd.codeConsts[11][2] = 1.0f;
    backEnd.codeConsts[11][3] = 1.0f;
    backEnd.codeConsts[12][2] = 1.0f;
    backEnd.codeConsts[13][0] = 1.0f;
    backEnd.codeConsts[14][1] = 1.0f;
}
#endif
void RB_Set3D()
{
    RB_EndTessSurface();
    backEnd.projection2D = 0;
    MatrixIdentity44(RB_GetActiveWorldMatrix()->matrix[0].m);
    RB_ChangedWorldMatrix(1.0f);
    RB_SetMatricesForView(backEnd.viewParms);
    RB_SetCodeConstantFromArgs(128 + 11, backEnd.viewParms->origin[0], backEnd.viewParms->origin[1], backEnd.viewParms->origin[2], 1.0f);
    RB_SetCodeConstantFromArgs(128 + 12, backEnd.viewParms->axis[0][0], backEnd.viewParms->axis[0][1], backEnd.viewParms->axis[0][2], 0.0f);
    RB_SetCodeConstantFromArgs(128 + 13, backEnd.viewParms->axis[1][0], backEnd.viewParms->axis[1][1], backEnd.viewParms->axis[1][2], 0.0f);
    RB_SetCodeConstantFromArgs(128 + 14, backEnd.viewParms->axis[2][0], backEnd.viewParms->axis[2][1], backEnd.viewParms->axis[2][2], 0.0f);
}

RB_LOCAL void RB_SetVertex2D(int index, float x, float y, float s, float t, unsigned int color) // original name unknown
{
    if (r_rendererInUse->current.integer == 2)
    {
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].xyz, x, y, 0.0f);
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.verts)[index].color.packed = color;
        Vector2Set(((GfxVertexDx7 *)tess.verts)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.verts)[index].xyzw, x, y, 0.0f, 1.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.verts)[index].color.packed = color;
        Vector2Set(((GfxVertex *)tess.verts)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.verts)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

RB_LOCAL void RB_SetVertex3D(int index, float x, float y, float z, // original name unknown
    float s, float t, const unsigned int *color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].xyz, x, y, z);
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.verts)[index].color.packed = *color;
        Vector2Set(((GfxVertexDx7 *)tess.verts)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.verts)[index].xyzw, x, y, z, 1.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.verts)[index].color.packed = *color;
        Vector2Set(((GfxVertex *)tess.verts)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.verts)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

RB_LOCAL void RB_SetVertex4D(int index, float x, float y, float z, float w, // original name unknown
    float s, float t, const unsigned int *color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        float invW = 1.0f / w;
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].xyz, x * invW, y * invW, invW * z);
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.verts)[index].color.packed = *color;
        Vector2Set(((GfxVertexDx7 *)tess.verts)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.verts)[index].xyzw, x, y, z, w);
        VectorSet(((GfxVertex *)tess.verts)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.verts)[index].color.packed = *color;
        Vector2Set(((GfxVertex *)tess.verts)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.verts)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

// original name unknown
RB_LOCAL void RB_SetLitVertex4D(int index, float x, float y, float z, float w,
    float nx, float ny, float nz, float s, float t, const unsigned int *color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        float invW = 1.0f / w;
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].xyz, x * invW, y * invW, invW * z);
        VectorSet(((GfxVertexDx7 *)tess.verts)[index].normal, nx, ny, nz);
        ((GfxVertexDx7 *)tess.verts)[index].color.packed = *color;
        Vector2Set(((GfxVertexDx7 *)tess.verts)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.verts)[index].xyzw, x, y, z, w);
        VectorSet(((GfxVertex *)tess.verts)[index].normal, nx, ny, nz);
        ((GfxVertex *)tess.verts)[index].color.packed = *color;
        Vector2Set(((GfxVertex *)tess.verts)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.verts)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.verts)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, unsigned int color
#ifdef GFX_TOOLS
    , GfxPrimStatsTarget statsTarget
#endif
    )
{
    if (!backEnd.projection2D)
        RB_Set2D();
#line 407
    sanity( backEnd.projection2D );
    RB_SetTessTechnique(material,  3, 31);
    RB_CheckOverflow(4, 6);
    int vertex = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)(vertex + 3);
    tess.indices[tess.indexCount + 1] = (unsigned short)vertex;
    tess.indices[tess.indexCount + 2] = (unsigned short)(vertex + 2);
    tess.indices[tess.indexCount + 3] = (unsigned short)(vertex + 2);
    tess.indices[tess.indexCount + 4] = (unsigned short)vertex;
    tess.indices[tess.indexCount + 5] = (unsigned short)(vertex + 1);
    RB_SetVertex2D(tess.vertexCount, x, y, s0, t0, color);
    RB_SetVertex2D(tess.vertexCount + 1, x + width, y, s1, t0, color);
    RB_SetVertex2D(tess.vertexCount + 2, x + width, y + height, s1, t1, color);
    RB_SetVertex2D(tess.vertexCount + 3, x, y + height, s0, t1, color);
    tess.vertexCount += 4;
    tess.indexCount += 6;
}
#ifndef GFX_TOOLS
#define RB_DrawStretchPic(material, x, y, w, h, s0, t0, s1, t1, color, statsTarget) \
    RB_DrawStretchPic(material, x, y, w, h, s0, t0, s1, t1, color)
#endif

void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1, unsigned int color)
{
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, s0, t0, s1, t1, color, GFX_PRIM_STATS_CODE);
}

RB_LOCAL void RB_FullScreenColoredFilter(const Material *material, unsigned int color)
{
    RB_DrawFullScreenColoredQuad(material, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void RB_FullScreenFilter(const Material *material)
{
    RB_FullScreenColoredFilter(material, 0xffffffff);
}


#ifndef GFX_TOOLS
static
#endif
void RB_CopyBackBufferToSurface(GfxImage *image) // original name unknown
{
    IDirect3DSurface9 *imageSurface;
#line 512
    assert( image );
    imageSurface = Image_GetSurface(image);

#line 518
    assert( imageSurface );

    R_DX_CALL(dx.device->StretchRect( dxState.renderTargetSurface, 0, imageSurface, 0, D3DTEXF_LINEAR ));

    R_DX_CALL(imageSurface->Release());
}

static void RB_GotoCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdJump *cmd = (const GfxCmdJump *)execState->cmd;
#line 536
    assert( cmd->nextCmd != NULL );
    execState->cmd = cmd->nextCmd;
}

static void RB_CallCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdJump *cmd;
#line 545
    assertInt( execState->stackPos >= 0 && execState->stackPos < ARRAY_COUNT( execState->retCmd ), execState->stackPos );
    cmd = (const GfxCmdJump *)execState->cmd;
    execState->retCmd[execState->stackPos] = RB_NextCmdHeader(&cmd->header);
    ++execState->stackPos;
    execState->cmd = cmd->nextCmd;
}

static void RB_ReturnCmd(GfxRenderCommandExecState *execState)
{
#line 556
    assertInt( execState->stackPos > 0, execState->stackPos );
    --execState->stackPos;
    execState->cmd = execState->retCmd[execState->stackPos];
    assert( execState->cmd );
}

static void RB_StretchPicCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStretchPic *cmd = (const GfxCmdStretchPic *)execState->cmd;
    RB_DrawStretchPic(cmd->material, cmd->x, cmd->y, cmd->w, cmd->h, cmd->s0, cmd->t0, cmd->s1, cmd->t1, cmd->color.packed, GFX_PRIM_STATS_HUD);
    RB_AdvanceCmd(execState);
}


static void RB_StretchPicRotateCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStretchPicRotate *cmd = (const GfxCmdStretchPicRotate *)execState->cmd;
    if (!backEnd.projection2D)
        RB_Set2D();
#line 593
    sanity( backEnd.projection2D );    const Material *material = cmd->material;
    RB_SetTessTechnique(material, 3, 31);
    RB_CheckOverflow(4, 6);
    int vertex = tess.vertexCount;
    int index = tess.indexCount;
    tess.vertexCount += 4;
    tess.indexCount += 6;
    tess.indices[index] = (unsigned short)(vertex + 3);
    tess.indices[index + 1] = (unsigned short)vertex;
    tess.indices[index + 2] = (unsigned short)(vertex + 2);
    tess.indices[index + 3] = (unsigned short)(vertex + 2);
    tess.indices[index + 4] = (unsigned short)vertex;
    tess.indices[index + 5] = (unsigned short)(vertex + 1);
    float halfWidth = cmd->w * 0.5f, halfHeight = cmd->h * 0.5f;
    float centerX = cmd->x + halfWidth, centerY = cmd->y + halfHeight;
    float cosine, sine;
    FastSinCos((cmd->rotation * 0.017453292f), &sine, &cosine);
    vertex = (unsigned short)vertex;
    float stepX[2] = { cosine * halfWidth, sine * halfWidth };
    float stepY[2] = { sine * -halfHeight, cosine * halfHeight };
    RB_SetVertex2D(vertex, (centerX - stepX[0]) - stepY[0], (centerY - stepX[1]) - stepY[1], cmd->s0, cmd->t0, cmd->color.packed);
    RB_SetVertex2D(vertex + 1, centerX + stepX[0] - stepY[0], centerY + stepX[1] - stepY[1], cmd->s1, cmd->t0, cmd->color.packed);
    RB_SetVertex2D(vertex + 2, centerX + stepX[0] + stepY[0], centerY + stepX[1] + stepY[1], cmd->s1, cmd->t1, cmd->color.packed);
    RB_SetVertex2D(vertex + 3, (centerX - stepX[0]) + stepY[0], (centerY - stepX[1]) + stepY[1], cmd->s0, cmd->t1, cmd->color.packed);
    RB_AdvanceCmd(execState);
}

static void RB_DrawQuadPicCmd(GfxRenderCommandExecState *execState)
{
    int index;
    unsigned short vertex;
    const GfxCmdDrawQuadPic *cmd;
    cmd = (const GfxCmdDrawQuadPic *)execState->cmd;
    if (!backEnd.projection2D)
        RB_Set2D();
#line 643
    sanity( backEnd.projection2D );    const Material *material = cmd->material;
    RB_SetTessTechnique(material, 3, 31);
    RB_CheckOverflow(4, 6);
    vertex = tess.vertexCount;
    index = tess.indexCount;
    tess.vertexCount += 4;
    tess.indexCount += 6;
    tess.indices[index] = vertex + 3;
    tess.indices[index + 1] = vertex;
    tess.indices[index + 2] = vertex + 2;
    tess.indices[index + 3] = vertex + 2;
    tess.indices[index + 4] = vertex;
    tess.indices[index + 5] = vertex + 1;
    RB_SetVertex2D(vertex, cmd->verts[0][0], cmd->verts[0][1], 0.0f, 0.0f, cmd->color.packed);
    RB_SetVertex2D(vertex + 1, cmd->verts[1][0], cmd->verts[1][1], 1.0f, 0.0f, cmd->color.packed);
    RB_SetVertex2D(vertex + 2, cmd->verts[2][0], cmd->verts[2][1], 1.0f, 1.0f, cmd->color.packed);
    RB_SetVertex2D(vertex + 3, cmd->verts[3][0], cmd->verts[3][1], 0.0f, 1.0f, cmd->color.packed);
    RB_AdvanceCmd(execState);
}

static void RB_DrawSpriteCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawSprite *cmd = (const GfxCmdDrawSprite *)execState->cmd;
    if (backEnd.projection2D)
        RB_Set3D();
    RB_SetTessTechnique(cmd->material, 3, 31);
    GfxEntity entity;
    memset(&entity, 0, sizeof(entity));
    VectorCopy(cmd->pos, entity.origin);
    entity.customMaterial = cmd->material;
    entity.reType = RT_SPRITE;
    entity.renderFxFlags = cmd->renderFxFlags;
    Vector2Set(entity.radius, cmd->radius, cmd->radius);

    entity.minScreenRadius = cmd->minScreenRadius;
    memcpy(entity.materialRGBA, &cmd->rgbaColor, sizeof(entity.materialRGBA));
    RB_TessEntity(&entity);
    RB_AdvanceCmd(execState);
}

static void RB_DrawFullScreenColoredQuadCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawFullScreenColoredQuad *cmd = (const GfxCmdDrawFullScreenColoredQuad *)execState->cmd;
    RB_DrawFullScreenColoredQuad(cmd->material, cmd->s0, cmd->t0, cmd->s1, cmd->t1, cmd->color.packed);
    RB_AdvanceCmd(execState);
}


#ifdef GFX_TOOLS
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows,
    const byte *data)
{
    IDirect3DSurface9 *rawSurf;
    HRESULT result = dx.device->CreateOffscreenPlainSurface(cols, rows,
        D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &rawSurf, 0);
    if (result < 0)
        return;
    D3DLOCKED_RECT lockedRect;
#line 732
    R_DX_CALL(rawSurf->LockRect( &lockedRect, 0, D3DLOCK_DISCARD ));
    byte *destination = (byte *)lockedRect.pBits;
    int rowSkip = lockedRect.Pitch - 4 * cols;
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            Byte4SwapRedBlue(data, destination);

            data += 4;
            destination += 4;
        }
        destination += rowSkip;
    }
    rawSurf->UnlockRect();
    RECT rect;
    rect.left = x;
    rect.top = y;
    rect.right = x + w;
    rect.bottom = y + h;
    dx.device->StretchRect(rawSurf, 0, dx.renderTargets[0].colorSurface, &rect,
        D3DTEXF_LINEAR);
    rawSurf->Release();
}
#else
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows,
    const byte *data)
{
    IDirect3DSurface9 *rawSurf;
    HRESULT result = dx.device->CreateOffscreenPlainSurface(cols, rows,
        D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &rawSurf, 0);
    if (result < 0)
        return;
    D3DLOCKED_RECT lockedRect;
#line 739
    R_DX_CALL(rawSurf->LockRect( &lockedRect, 0, D3DLOCK_DISCARD ));
    byte *destination = (byte *)lockedRect.pBits;
    int rowSkip = lockedRect.Pitch - 4 * cols;
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            byte alpha = data[3], blue = data[2], red = data[0];
            __declspec(align(4)) byte green = data[1];
            destination[2] = red;
            destination[1] = green;
            destination[0] = blue;
            destination[3] = alpha;
            data += 4;
            destination += 4;
        }
        destination += rowSkip;
    }
    rawSurf->UnlockRect();
    RECT rect;
    rect.left = x;
    rect.top = y;
    rect.right = x + w;
    rect.bottom = y + h;
    dx.device->StretchRect(rawSurf, 0, dx.renderTargets[0].colorSurface, &rect,
        D3DTEXF_LINEAR);
    rawSurf->Release();
}
#endif

static void RB_StretchRawCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStretchRaw *cmd = (const GfxCmdStretchRaw *)execState->cmd;
    RB_StretchRaw(cmd->x, cmd->y, cmd->w, cmd->h, cmd->cols, cmd->rows, cmd->data);
    RB_AdvanceCmd(execState);
}

static void RB_SetMaterialTime(float time) // original name unknown
{
    float fraction = (float)(time - floorf(time));
    if (r_rendererInUse->current.integer == 2)
    {
        backEnd.texScrollAmountDx7 = fraction;
    }
    else
    {
        float sine, cosine;
        FastSinCos(fraction * 6.2831855f, &sine, &cosine);
        RB_SetCodeConstantFromArgs(128 + 2, sine, cosine, fraction, time);
    }
}

#ifdef GFX_TOOLS
static int RB_DrawSurfTechnique(int technique, int lightmap, int entityIndex) // original name unknown
{
    if (technique == 6 && lightmap == 31)
    {
        if (entityIndex == 2046)
            technique = 9;
        else if (entityIndex == 2047)
            technique = 15;
        else
            technique = backEnd.sceneDef.entities[entityIndex].reType == RT_STATICMODEL ? 12 : 9;
        technique += RB_FogOffset();
    }
    else
    {
        if (!r_depthPrepassModels->current.enabled && (technique == 0 || technique == 2))
        {
            if (entityIndex == 2047)
                return -1;
            if (entityIndex < 2046)
            {
                const GfxEntity *entity = &backEnd.sceneDef.entities[entityIndex];
                if (entity->reType <= RT_STATICMODEL && !(entity->renderFxFlags & 0x100))
                    return -1;
            }
        }
        if (technique >= 3 && technique <= 26)
            technique += RB_FogOffset();
    }
    return technique;
}
#else
static int RB_DrawSurfTechnique(int technique, int lightmap, int entityIndex) // original name unknown
{
    if (technique == 6 && lightmap == 31)
    {
        if (entityIndex == 2046)
            technique = 9;
        else if (entityIndex == 2047)
            technique = 15;
        else
            technique = backEnd.sceneDef.entities[entityIndex].reType == RT_STATICMODEL ? 12 : 9;
        goto addFog;
    }
    if (!r_depthPrepassModels->current.enabled && (technique == 0 || technique == 2))
    {
        if (entityIndex == 2047)
            return -1;
        if (entityIndex < 2046)
        {
            const GfxEntity *entity = &backEnd.sceneDef.entities[entityIndex];
            if (entity->reType <= RT_STATICMODEL && !(entity->renderFxFlags & 0x100))
                return -1;
        }
    }
    if (technique < 3 || technique > 26)
        return technique;
addFog:
    return technique + RB_FogOffset();
}
#endif

// original name unknown
RB_LOCAL bool RB_IsDecalHidden(const Material *material)
{
    if (!r_drawDecals->current.enabled && (material->stateBits[1] & 0x30))
        return true;
    return false;
}

// original name unknown
static bool RB_HasTechnique(const Material *material, int technique)
{
    if (technique == -1)
        return false;
    if (material->techniqueSet->techniques[technique])
        return true;
    return false;
}

#ifdef GFX_TOOLS
static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int drawSurfCount, int techType, int order)
{
    static const Bool refEntIsInWorldSpace[10] = {0,0,0,0,1,1,0,1,1,1};
    const Material *material, *prevMaterial;
    int entityIndex, prevEntityIndex, lmapIndex, prevLmapIndex, actualTechType, prevTechType;
    bool ignored, worldSpace, prevWorldSpace, mergeable;
    unsigned int prevSort;
    int depthRange, newDepthRange, step, remaining;
    float materialTime, prevMaterialTime;
    GfxDrawSurf *drawSurf;
#line 889
    sanity( backEnd.codeMatrixStackLevel == 0 );
    prevMaterial = 0;
    prevLmapIndex = 31;
    ignored = false;
    prevWorldSpace = true;
    worldSpace = true;
    prevEntityIndex = 2046;
    depthRange = 0;
    prevSort = 0xffffffff;
    newDepthRange = 0;
    materialTime = 0.0f;
    prevMaterialTime = 3.402823466e+38F;
    prevTechType = techType;
    backEnd.currentEntity = &backEnd.worldEntity;
    backEnd.currentEntityLighting = 0;
    if (order == GFX_DRAW_SURFS_ITER_FORWARD)
    {
        drawSurf = drawSurfs;
        step = 1;
    }
    else
    {

#line 924
        sanityInt( order == GFX_DRAW_SURFS_ITER_BACKWARD, order );
        drawSurf = &drawSurfs[drawSurfCount - 1];
        step = -1;
    }
    for (remaining = drawSurfCount; remaining > 0; --remaining, drawSurf += step)
    {
        if (drawSurf->sort == prevSort)
        {
            if (!ignored)
                rb_tessTable[*drawSurf->surface](drawSurf->surface);
            continue;
        }
        prevSort = drawSurf->sort;
        R_DecomposeSort(drawSurf->sort, &entityIndex, &material, &lmapIndex);
        actualTechType = RB_DrawSurfTechnique(techType, lmapIndex, entityIndex);

#line 945
        assertInt( actualTechType >= TECHNIQUE_NONE && actualTechType < TECHNIQUE_COUNT, actualTechType );
        ignored = RB_IsDecalHidden(material) || !RB_HasTechnique(material, actualTechType);
        if (ignored)
            continue;
        if (entityIndex == prevEntityIndex)
        {
            mergeable = true;
        }
        else
        {
            worldSpace = entityIndex == 2046 || refEntIsInWorldSpace[backEnd.sceneDef.entities[entityIndex].reType];
            mergeable = worldSpace && prevWorldSpace;
            materialTime = entityIndex == 2046 ? 0.0f : backEnd.sceneDef.entities[entityIndex].materialTime;
        }
        if (material != prevMaterial || lmapIndex != prevLmapIndex || actualTechType != prevTechType || materialTime != prevMaterialTime || !mergeable)
        {
            RB_EndTessSurface();
            if (materialTime != prevMaterialTime)
                RB_SetMaterialTime(backEnd.sceneDef.floatTime - materialTime);
            RB_BeginSurface(material, actualTechType, lmapIndex);
            prevMaterial = material;
            prevLmapIndex = lmapIndex;
            prevTechType = actualTechType;
            prevMaterialTime = materialTime;
        }
        if (entityIndex != prevEntityIndex)
        {

#line 984
            assert( backEnd.worldEntity.materialTime == 0 );
            assert( backEnd.worldEntity.renderFxFlags == 0 );
            if (entityIndex == 2046)
            {
                backEnd.currentEntity = &backEnd.worldEntity;
                backEnd.currentEntityLighting = 0;
            }
            else
            {

#line 1001
                assert( backEnd.sceneDef.entities );
                assertMsg( entityIndex >= 0 && entityIndex < backEnd.sceneDef.entityCount, va("%i %i", entityIndex, backEnd.sceneDef.entityCount) );
                backEnd.currentEntity = &backEnd.sceneDef.entities[entityIndex];
                if (backEnd.currentEntity->reType <= RT_XMODEL)
                    backEnd.currentEntityLighting = &backEnd.entityLighting[entityIndex];
                else
                    backEnd.currentEntityLighting = 0;
            }
            if (worldSpace)
            {
                if (!prevWorldSpace)
                    RB_PopMatrixStack();
                if (depthRange)
                {
                    RB_SetDepthRange(0.0f, 1.0f);
                    depthRange = 0;
                }
            }
            else
            {
                if (prevWorldSpace)
                    RB_PushMatrixStack();
                RB_SetWorldMatrixForEntity(backEnd.currentEntity);
                newDepthRange = backEnd.currentEntity->renderFxFlags & 0x18;
                if (depthRange != newDepthRange)
                {
                    if (tess.indexCount || tess.optimizedIndexCount)
                        RB_TessOverflow();
                    switch (newDepthRange)
                    {
                    case 0:
                        RB_SetDepthRange(0.0f, 1.0f);
                        break;
                    case 8:
                        RB_SetDepthHackNearClip(backEnd.viewParms->depthHackNearClip);
                        RB_SetDepthRange(0.0f, 0.2f);
                        break;
                    case 16:
                    case 24:
                        RB_SetDepthRange(0.0f, 0.5f);
                        break;
                    }
                    if (depthRange == 8)
                        RB_SetDepthHackNearClip(-backEnd.viewParms->projectionMatrix._43);
                    depthRange = newDepthRange;
                }
            }
            prevWorldSpace = worldSpace;
            prevEntityIndex = entityIndex;
        }

#line 1064
        assert( *drawSurf->surface < ARRAY_COUNT( rb_tessTable ) );
        rb_tessTable[*drawSurf->surface](drawSurf->surface);
    }
    RB_EndTessSurface();
    if (newDepthRange)
    {
        RB_SetDepthRange(0.0f, 1.0f);
        if (newDepthRange == 8)
            RB_SetDepthHackNearClip(-backEnd.viewParms->projectionMatrix._43);
    }
    if (!prevWorldSpace)
        RB_PopMatrixStack();

#line 1082
    sanity( backEnd.codeMatrixStackLevel == 0 );
    backEnd.currentEntity = 0;
    backEnd.currentEntityLighting = 0;
}
#else
static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int drawSurfCount, int techType, int order)
{
    static const Bool refEntIsInWorldSpace[10] = {0,0,0,0,1,1,0,1,1,1};
    const Material *prevMaterial = 0;
    int prevLmapIndex = 31;
    bool ignored = false, prevWorldSpace = true, worldSpace = true;
    int prevEntityIndex = 2046;
    int depthRange = 0;
    unsigned int prevSort = 0xffffffff;
    int newDepthRange = 0;
    float materialTime = 0.0f, prevMaterialTime = 3.402823466e+38F;
    int prevTechType = techType;
    backEnd.currentEntity = &backEnd.worldEntity;
    backEnd.currentEntityLighting = 0;
    GfxDrawSurf *drawSurf;
    int step;
    if (!order)
    {
        drawSurf = drawSurfs;
        step = 1;
    }
    else
    {
        drawSurf = &drawSurfs[drawSurfCount - 1];
        step = -1;
    }
    for (int remaining = drawSurfCount; remaining > 0; --remaining, drawSurf += step)
    {
        unsigned int sort = drawSurf->sort;
        if (sort == prevSort)
        {
            if (!ignored)
                rb_tessTable[*drawSurf->surface](drawSurf->surface);
            continue;
        }
        {
            prevSort = sort;
            unsigned int extended = sort & 0x80000000;
            int entityIndex;
            if (extended)
                entityIndex = sort >> 19;
            else
                entityIndex = sort >> 4;
            entityIndex &= 0xfff;
            if (entityIndex >= 2048)
                entityIndex = 2046;
            const Material *material = rgp.sortedMaterials[(extended ? sort >> 9 : sort >> 21) & 0x3ff];
            int lmapIndex = extended ? (sort >> 4) & 31 : (sort >> 16) & 31;
            int actualTechType = RB_DrawSurfTechnique(techType, lmapIndex, entityIndex);
            ignored = RB_IsDecalHidden(material) || !RB_HasTechnique(material, actualTechType);
            if (ignored)
                continue;
            bool mergeable;
            if (entityIndex == prevEntityIndex)
            {
                mergeable = true;
            }
            else
            {
                worldSpace = entityIndex == 2046 || entityIndex == 2047
                    || refEntIsInWorldSpace[backEnd.sceneDef.entities[entityIndex].reType] != 0;
                mergeable = worldSpace && prevWorldSpace;
                materialTime = entityIndex == 2046 ? 0.0f
                    : backEnd.sceneDef.entities[entityIndex].materialTime;
            }
            if (material != prevMaterial || lmapIndex != prevLmapIndex
                || actualTechType != prevTechType || materialTime != prevMaterialTime || !mergeable)
            {
                RB_EndTessSurface();
                if (materialTime != prevMaterialTime)
                    RB_SetMaterialTime(backEnd.sceneDef.floatTime - materialTime);
                RB_BeginSurface(material, actualTechType, lmapIndex);
                prevMaterial = material;
                prevLmapIndex = lmapIndex;
                prevTechType = actualTechType;
                prevMaterialTime = materialTime;
            }
            if (entityIndex != prevEntityIndex)
            {
                if (entityIndex == 2046 || entityIndex == 2047)
                {
                    backEnd.currentEntity = &backEnd.worldEntity;
                    backEnd.currentEntityLighting = 0;
                }
                else
                {
                    backEnd.currentEntity = &backEnd.sceneDef.entities[entityIndex];
                    backEnd.currentEntityLighting = backEnd.currentEntity->reType <= RT_XMODEL
                        ? &backEnd.entityLighting[entityIndex] : 0;
                }
                if (worldSpace)
                {
                    if (!prevWorldSpace)
                        RB_PopMatrixStack();
                    if (depthRange)
                    {
                        RB_SetDepthRange(0.0f, 1.0f);
                        depthRange = 0;
                    }
                }
                else
                {
                    if (prevWorldSpace)
                    {
                        backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel + 1] =
                            backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
                        ++backEnd.codeMatrixStackLevel;
                    }
                    GfxEntity *entity = backEnd.currentEntity;
                    MatrixSet44(backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m,
                        entity->origin, entity->axis, entity->scale);
                    RB_ChangedWorldMatrix(entity->scale);
                    newDepthRange = backEnd.currentEntity->renderFxFlags & 0x18;
                    if (depthRange != newDepthRange)
                    {
                        if (tess.indexCount || tess.optimizedIndexCount)
                            RB_TessOverflow();
                        switch (newDepthRange)
                        {
                        case 0: RB_SetDepthRange(0.0f, 1.0f); break;
                        case 8:
                            RB_SetDepthHackNearClip(backEnd.viewParms->depthHackNearClip);
                            RB_SetDepthRange(0.0f, 0.2f);
                            break;
                        case 16: case 24: RB_SetDepthRange(0.0f, 0.5f); break;
                        }
                        if (depthRange == 8)
                        {
                            float nearClip = -backEnd.viewParms->projectionMatrix._43;
                            backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0]._43 = -nearClip;
                            RB_ProjectionMatrixChanged();
                        }
                        depthRange = newDepthRange;
                    }
                }
                prevWorldSpace = worldSpace;
                prevEntityIndex = entityIndex;
            }
        }
        rb_tessTable[*drawSurf->surface](drawSurf->surface);
    }
    RB_EndTessSurface();
    depthRange = newDepthRange;
    if (depthRange)
    {
        RB_SetDepthRange(0.0f, 1.0f);
        if (depthRange == 8)
            RB_SetDepthHackNearClip(-backEnd.viewParms->projectionMatrix._43);
    }
    if (!prevWorldSpace)
        RB_PopMatrixStack();
    backEnd.currentEntity = 0;
    backEnd.currentEntityLighting = 0;
}
#endif

static void RB_DrawSurfsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawSurfs *cmd = (const GfxCmdDrawSurfs *)execState->cmd;
    execState->cmd = (const byte *)cmd + cmd->header.byteCount;
    RB_EndTessSurface();
    if (backEnd.projection2D)
        RB_Set3D();
    if (backEnd.viewportIsDirty)
        RB_UpdateViewport();
    if (!dxState.viewportIsNull)
        RB_RenderDrawSurfList(cmd->drawSurfs, cmd->drawSurfCount, cmd->techType, cmd->order);
}

#ifdef GFX_TOOLS
static void RB_DrawSunCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawSunPostEffects *cmd = (const GfxCmdDrawSunPostEffects *)execState->cmd;
    RB_DrawSun(cmd->viewIndex);
    RB_AdvanceCmd(execState);
}
#else
static void RB_DrawSunCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawSunPostEffects *cmd = (const GfxCmdDrawSunPostEffects *)execState->cmd;
    int viewIndex = cmd->viewIndex;
    if (r_drawSun->current.enabled && rgp.world->sun.hasValidData)
    {
        if (backEnd.projection2D)
            RB_Set3D();
        SunFlareDynamic *flare = &sunFlareArray[viewIndex];
        RB_DrawSunQuerySprite(flare);
        RB_AddSunEffects(flare);
    }
    const byte *next = (const byte *)execState->cmd;
    execState->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}
#endif

#ifdef GFX_TOOLS
static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetShadowCookie *cmd;
    float width, height;
    RB_EndTessSurface();
    cmd = (const GfxCmdSetShadowCookie *)execState->cmd;
    RB_SetShadowLookupMatrix(&cmd->lookupMatrix);
    width = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    height = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
#line 1186
    assertFloat( width > 0, width );
    assertFloat( height > 0, height );
    RB_SetCodeConstantFromArgs(128 + 44, width, height, 1.0f / width, 1.0f / height);
    RB_SetCodeConstantFromArgs(128 + 45, 0.0f, 0.0f, 0.0f, cmd->fade);
    RB_AdvanceCmd(execState);
}
#else
static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *execState)
{
    RB_EndTessSurface();
    const GfxCmdSetShadowCookie *cmd = (const GfxCmdSetShadowCookie *)execState->cmd;
    float size = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    memcpy(&backEnd.shadowLookupMatrix, &cmd->lookupMatrix, 64);
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[0] = 0;
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[1] = 0;
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[2] = 0;
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[3] = 0;
    float w = size;
    float h = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    RB_SetCodeConstantFromArgs(44 + 128, w, h, 1.0f / w, 1.0f / h);
    RB_SetCodeConstantFromArgs(45 + 128, 0.0f, 0.0f, 0.0f, cmd->fade);
    const GfxCmdHeader *header = (const GfxCmdHeader *)execState->cmd;
    execState->cmd = (const byte *)header + header->byteCount;
}
#endif

static void RB_SetStencilRefValueCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetStencilRefValue *cmd = (const GfxCmdSetStencilRefValue *)execState->cmd;
    RB_EndTessSurface();
    if (dxState.stencilRefValue != cmd->refValue)
    {
#line 1205
        R_DX_CALL(dx.device->SetRenderState( D3DRS_STENCILREF, cmd->refValue ));
        dxState.stencilRefValue = cmd->refValue;
    }
    RB_AdvanceCmd(execState);
}

static void RB_StencilPlanesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStencilPlanes *cmd = (const GfxCmdStencilPlanes *)execState->cmd;
#line 1223
    sanity( !backEnd.projection2D );
    RB_SetTessTechnique(rgp.stencilPlaneMaterial, 3, 31);
    const unsigned int white = 0xffffffff;
    for (int plane = 0; plane < cmd->planeCount; ++plane)
    {
        RB_CHECK_OVERFLOW(4, 6);
        float distance = cmd->planeDists[plane];
        float depth = cmd->planeDists[plane] - cmd->nearDist;
        RB_SetVertex4D(tess.vertexCount, -distance, -distance, depth, distance, 0.0f, 0.0f, &white);
        RB_SetVertex4D(tess.vertexCount + 1, -distance, distance, depth, distance, 0.0f, 0.0f, &white);
        RB_SetVertex4D(tess.vertexCount + 2, distance, distance, depth, distance, 0.0f, 0.0f, &white);
        RB_SetVertex4D(tess.vertexCount + 3, distance, -distance, depth, distance, 0.0f, 0.0f, &white);
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount + 1);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount + 3);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount);
        tess.vertexCount += 4;
        tess.indexCount += 6;
    }
    RB_EndSurface();
    RB_AdvanceCmd(execState);
}

static void RB_SetClipPlanesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetClipPlanes *cmd = (const GfxCmdSetClipPlanes *)execState->cmd;
    if (cmd->clipPlaneCount != dxState.clipPlaneCount)
    {
#line 1270
        R_DX_CALL(dx.device->SetRenderState( D3DRS_CLIPPLANEENABLE, (1 << cmd->clipPlaneCount) - 1 ));
        dxState.clipPlaneCount = cmd->clipPlaneCount;
    }

    for (int planeIndex = 0; planeIndex < cmd->clipPlaneCount; ++planeIndex)
        R_DX_CALL(dx.device->SetClipPlane( planeIndex, cmd->clipPlanes[planeIndex] ));
    RB_AdvanceCmd(execState);
}

#ifdef GFX_TOOLS
void RB_ClearScreen(byte whichToClear, const float *color, float depth, byte stencil)
{
    GfxViewport viewport;
    DWORD clearFlags;
#line 1292
    assert( whichToClear );
    assert( color );
    assertFloat( depth >= 0.0f && depth <= 1.0f, depth );
    clearFlags = 0;
    if (whichToClear & 2)
        clearFlags |= D3DCLEAR_ZBUFFER;
    if (whichToClear & 4)
        clearFlags |= D3DCLEAR_STENCIL;
    if (whichToClear & 1)
        clearFlags |= D3DCLEAR_TARGET;

    sanityInt( clearFlags, whichToClear );
    viewport.x = 0;
    viewport.y = 0;
    viewport.width = dxState.renderTargetWidth;
    viewport.height = dxState.renderTargetHeight;
    RB_SetViewport(&viewport);
    backEnd.viewportIsDirty = 1;
    {
    GfxColor nativeColor;
    R_QuantizeCachedColor(color, (byte *)&nativeColor);

#line 1319
    R_DX_CALL(dx.device->Clear( 0, 0, clearFlags, nativeColor.packed, depth, stencil ));
    }
}
#else
void RB_ClearScreen(byte whichToClear, const float *color, float depth, byte stencil)
{
	DWORD clearFlags = 0;
	if (whichToClear & 2)
		clearFlags |= D3DCLEAR_ZBUFFER;
	if (whichToClear & 4)
		clearFlags |= D3DCLEAR_STENCIL;
	if (whichToClear & 1)
		clearFlags |= D3DCLEAR_TARGET;
	GfxViewport viewport;
	viewport.x = 0;
	viewport.y = 0;
	viewport.width = dxState.renderTargetWidth;
	viewport.height = dxState.renderTargetHeight;
	RB_SetViewport(&viewport);
	backEnd.viewportIsDirty = 1;
	GfxColor nativeColor;
	R_QuantizeCachedColor(color, nativeColor.array);

	R_DX_CALL(dx.device->Clear( 0, 0, clearFlags, nativeColor.packed, depth, stencil ));
}
#endif

RB_LOCAL void RB_ClearScreenCmd(GfxRenderCommandExecState *execState)
{
	const GfxCmdClearScreen *cmd = (const GfxCmdClearScreen *)execState->cmd;
	RB_ClearScreen(cmd->whichToClear, cmd->color, cmd->depth, cmd->stencil);
	const GfxCmdHeader *header = (const GfxCmdHeader *)execState->cmd;
	execState->cmd = (const byte *)header + header->byteCount;
}

#ifdef GFX_TOOLS
static void RB_DrawResolvedChannelDebug() // original name unknown
{
    float width, height, quarterWidth, quarterHeight;
    float saved[4];
    VectorCopy4(RB_GetCodeConstant(128 + 27), saved);
    width = dxState.renderTargetWidth * 0.5f;
    height = dxState.renderTargetHeight * 0.5f;
    quarterWidth = width * 0.5f;
    quarterHeight = height * 0.5f;
    RB_SetFeedbackImage(dx.renderTargets[R_RENDERTARGET_DYNAMICSHADOWS].image);
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    RB_SetCodeConstantFromArgs(128 + 27, 1.0f, 0.0f, 0.0f, 0.0f);
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, quarterHeight, quarterWidth, quarterHeight, 0.25f, 0.25f, 0.5f, 0.5f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    RB_SetCodeConstantFromArgs(128 + 27, 0.0f, 1.0f, 0.0f, 0.0f);
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width, quarterHeight, quarterWidth, quarterHeight, 0.5f, 0.25f, 0.75f, 0.5f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    RB_SetCodeConstantFromArgs(128 + 27, 0.0f, 0.0f, 1.0f, 0.0f);
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, height, quarterWidth, quarterHeight, 0.25f, 0.5f, 0.5f, 0.75f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    RB_SetCodeConstantFromArgs(128 + 27, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width, height, quarterWidth, quarterHeight, 0.5f, 0.5f, 0.75f, 0.75f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    RB_SetCodeConstantVec4(128 + 27, saved);
}
#else
static void RB_DrawResolvedChannelDebug() // original name unknown
{
    float width = dxState.renderTargetWidth * 0.5f;
    float height = dxState.renderTargetHeight * 0.5f;
    float saved[4];
    saved[0] = backEnd.codeConsts[27][0];
    saved[1] = backEnd.codeConsts[27][1];
    saved[2] = backEnd.codeConsts[27][2];
    saved[3] = backEnd.codeConsts[27][3];
    backEnd.currentFeedbackImage = dx.renderTargets[R_RENDERTARGET_DYNAMICSHADOWS].image;
    float quarterWidth = width * 0.5f, quarterHeight = height * 0.5f;
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    backEnd.codeConsts[27][0] = 1.0f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, quarterHeight, quarterWidth, quarterHeight,
        0.25f, 0.25f, 0.5f, 0.5f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = 0.0f;
    backEnd.codeConsts[27][1] = 1.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width, quarterHeight, quarterWidth, quarterHeight,
        0.5f, 0.25f, 0.75f, 0.5f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = 0.0f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 1.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, height, quarterWidth, quarterHeight,
        0.25f, 0.5f, 0.5f, 0.75f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = 0.0f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 1.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width, height, quarterWidth, quarterHeight,
        0.5f, 0.5f, 0.75f, 0.75f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = saved[0];
    backEnd.codeConsts[27][1] = saved[1];
    backEnd.codeConsts[27][2] = saved[2];
    backEnd.codeConsts[27][3] = saved[3];
}
#endif

#ifdef GFX_TOOLS
static void RB_ShowFbColorDebug_Screen()
{
    float width = dxState.renderTargetWidth * 0.5f;
    float height = dxState.renderTargetHeight * 0.5f;
    float quarterWidth = width * 0.5f, quarterHeight = height * 0.5f;

    RB_DrawStretchPic(rgp.frameColorDebugMaterial, quarterWidth, quarterHeight, quarterWidth, quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, Byte4PackBgra(255, 0, 0, 255), GFX_PRIM_STATS_CODE);

    RB_DrawStretchPic(rgp.frameColorDebugMaterial, width, quarterHeight, quarterWidth, quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, Byte4PackBgra(0, 255, 0, 255), GFX_PRIM_STATS_CODE);

    RB_DrawStretchPic(rgp.frameColorDebugMaterial, quarterWidth, height, quarterWidth, quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, Byte4PackBgra(0, 0, 255, 255), GFX_PRIM_STATS_CODE);
    RB_DrawStretchPic(rgp.frameAlphaDebugMaterial, width, height, quarterWidth, quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
}
#else
static void RB_ShowFbColorDebug_Screen()
{
    float width = dxState.renderTargetWidth * 0.5f;
    float height = dxState.renderTargetHeight * 0.5f;
    float quarterWidth = width * 0.5f, quarterHeight = height * 0.5f;
    byte color[4];
    color[2] = 255; color[1] = 0; color[3] = 255; color[0] = 0;
    RB_DrawStretchPic(rgp.frameColorDebugMaterial, quarterWidth, quarterHeight, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color, GFX_PRIM_STATS_CODE);
    color[2] = 0; color[0] = 0; color[1] = 255; color[3] = 255;
    RB_DrawStretchPic(rgp.frameColorDebugMaterial, width, quarterHeight, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color, GFX_PRIM_STATS_CODE);
    color[2] = 0; color[1] = 0; color[0] = 255; color[3] = 255;
    RB_DrawStretchPic(rgp.frameColorDebugMaterial, quarterWidth, height, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color, GFX_PRIM_STATS_CODE);
    RB_DrawStretchPic(rgp.frameAlphaDebugMaterial, width, height, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color | 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
}
#endif
#ifndef GFX_TOOLS
static void RB_ShowFloatZDebug()
{
    if (!dx.renderTargets[R_RENDERTARGET_FLOAT_Z].colorSurface)
        return;
    float width = dxState.renderTargetWidth * 0.5f;
    float height = dxState.renderTargetHeight * 0.5f;
    float saved[4];
    saved[0] = backEnd.codeConsts[27][0];
    saved[1] = backEnd.codeConsts[27][1];
    saved[2] = backEnd.codeConsts[27][2];
    saved[3] = backEnd.codeConsts[27][3];
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    backEnd.currentFeedbackImage = dx.renderTargets[R_RENDERTARGET_FLOAT_Z].image;
    backEnd.codeConsts[27][0] = 0.001f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width * 0.5f, height * 0.5f,
        width, height, 0.25f, 0.25f, 0.75f, 0.75f, 0xffffffff);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = saved[0];
    backEnd.codeConsts[27][1] = saved[1];
    backEnd.codeConsts[27][2] = saved[2];
    backEnd.codeConsts[27][3] = saved[3];
}
#endif


#ifdef GFX_TOOLS
static void RB_ShowShadowsDebug()
{
    float width, height, quarterWidth, quarterHeight;
    float saved[4];
    VectorCopy4(RB_GetCodeConstant(128 + 27), saved);
    width = dxState.renderTargetWidth * 0.5f;
    height = dxState.renderTargetHeight * 0.5f;
    quarterWidth = width * 0.5f;
    quarterHeight = height * 0.5f;
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    RB_SetFeedbackImage(dx.renderTargets[R_RENDERTARGET_DYNAMICSHADOWS].image);
    RB_SetCodeConstantFromArgs(128 + 27, 0.333f, 0.334f, 0.333f, 0.0f);
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, quarterHeight, width, height, 0.25f, 0.25f, 0.75f, 0.75f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    RB_SetCodeConstantVec4(128 + 27, saved);
}
#else
static void RB_ShowShadowsDebug()
{
    float width = dxState.renderTargetWidth * 0.5f;
    float height = dxState.renderTargetHeight * 0.5f;
    float saved[4];
    saved[0] = backEnd.codeConsts[27][0];
    saved[1] = backEnd.codeConsts[27][1];
    saved[2] = backEnd.codeConsts[27][2];
    saved[3] = backEnd.codeConsts[27][3];
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    backEnd.currentFeedbackImage = dx.renderTargets[R_RENDERTARGET_DYNAMICSHADOWS].image;
    backEnd.codeConsts[27][0] = 0.333f;
    backEnd.codeConsts[27][1] = 0.334f;
    backEnd.codeConsts[27][2] = 0.333f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width * 0.5f, height * 0.5f,
        width, height, 0.25f, 0.25f, 0.75f, 0.75f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = saved[0];
    backEnd.codeConsts[27][1] = saved[1];
    backEnd.codeConsts[27][2] = saved[2];
    backEnd.codeConsts[27][3] = saved[3];
}
#endif

#ifdef GFX_TOOLS
static void RB_ApplyGlowEffectPass(int glowParmsIndex, GfxImage *image)
{
    float sky, bloom;
    const Material *material;
#line 1536
    assertInt( glowParmsIndex >= 0 && glowParmsIndex < 2, glowParmsIndex );
    assert( rgp.world );
    if (rgp.world->skyImage)
        sky = r_glowSkyBleedIntensity[glowParmsIndex]->current.value;
    else
        sky = 0.0f;
    bloom = r_glowBloomIntensity[glowParmsIndex]->current.value;
    material = sky == 0.0f ? rgp.glowApplyBloomMaterial : rgp.glowApplySkyBleedMaterial;
    RB_SetCodeConstantFromArgs(128 + 33, sky, 0.0f, 0.0f, bloom);
    RB_SetFeedbackImage(image);
    RB_FullScreenFilter(material);
    RB_EndSurface();
}
#else
static void RB_ApplyGlowEffectPass(int glowParmsIndex, GfxImage *image)
{
    float sky = rgp.world->skyImage
        ? r_glowSkyBleedIntensity[glowParmsIndex]->current.value : 0.0f;
    float bloom = r_glowBloomIntensity[glowParmsIndex]->current.value;
    const Material *material = sky == 0.0f ? rgp.glowApplyBloomMaterial : rgp.glowApplySkyBleedMaterial;
    backEnd.codeConsts[33][0] = sky;
    backEnd.codeConsts[33][1] = 0.0f;
    backEnd.codeConsts[33][2] = 0.0f;
    backEnd.codeConsts[33][3] = bloom;
    backEnd.currentFeedbackImage = image;
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth,
        (float)dxState.renderTargetHeight, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
}
#endif

static void RB_ApplyGlowEffect()
{
    int index, pass;
#line 1559
    assert( r_rendererInUse->current.integer == GFX_RENDERER_DX9 );

    assert( dxState.renderTargetSurface == dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].colorSurface );
    index = backEnd.glowIndexFirst;
    for (pass = 0; pass < backEnd.glowCount; ++pass)
    {
        RB_ApplyGlowEffectPass(index, backEnd.glowImage[pass]);

#line 1569
        assertInt( backEnd.glowCount <= 2, backEnd.glowCount );
        index = 1 - index;
    }
    backEnd.glowCount = 0;
}

#ifdef GFX_TOOLS
static int RB_GetGlowRadii(float radius[2]) // original name unknown
{
#line 1581
    assert( rgp.world );
    radius[0] = 0.0f;
    if (r_glowBloomIntensity[0]->current.value > 0.0f || (rgp.world->skyImage && r_glowSkyBleedIntensity[0]->current.value > 0.0f))
        radius[0] = r_glowRadius[0]->current.value;
    radius[1] = 0.0f;
    if (r_glowBloomIntensity[1]->current.value > 0.0f || (rgp.world->skyImage && r_glowSkyBleedIntensity[1]->current.value > 0.0f))
        radius[1] = r_glowRadius[1]->current.value;
    if (radius[1] == 0.0f)
        return 0;
    if (radius[0] != 0.0f && !(radius[0] > radius[1]))
        return 0;
    float swap = radius[0];
    radius[0] = radius[1];
    radius[1] = swap;
    return 1;
}
#else
static int RB_GetGlowRadii(float radius[2]) // original name unknown
{
    radius[0] = 0.0f;
    if (r_glowBloomIntensity[0]->current.value > 0.0f
        || (rgp.world->skyImage && r_glowSkyBleedIntensity[0]->current.value > 0.0f))
        radius[0] = r_glowRadius[0]->current.value;
    radius[1] = 0.0f;
    if (r_glowBloomIntensity[1]->current.value > 0.0f
        || (rgp.world->skyImage && r_glowSkyBleedIntensity[1]->current.value > 0.0f))
        radius[1] = r_glowRadius[1]->current.value;
    if (radius[1] == 0.0f)
        return 0;
    if (radius[0] == 0.0f || radius[0] > radius[1])
    {
        float swap = radius[0]; radius[0] = radius[1]; radius[1] = swap;
        return 1;
    }
    return 0;
}
#endif

#ifdef GFX_TOOLS
static void RB_CalcGlowEffect()
{
    float radius[2];
    float cutoff = r_glowBloomCutoff->current.value;
    float scale = 1.0f / (1.0f - cutoff);
    float desaturation = r_glowBloomDesaturation->current.value;
    RB_SetCodeConstantFromArgs(128 + 32, cutoff, scale, 0.0f, desaturation);
    backEnd.glowIndexFirst = RB_GetGlowRadii(radius);
    RB_GlowFilterImage(radius);
}
#else
static void RB_CalcGlowEffect()
{
    float cutoff = r_glowBloomCutoff->current.value;
    float desaturation = r_glowBloomDesaturation->current.value;
    backEnd.codeConsts[32][0] = cutoff;
    backEnd.codeConsts[32][1] = 1.0f / (1.0f - cutoff);
    backEnd.codeConsts[32][2] = 0.0f;
    backEnd.codeConsts[32][3] = desaturation;
    float radius[2];
    backEnd.glowIndexFirst = RB_GetGlowRadii(radius);
    RB_GlowFilterImage(radius);
}
#endif

#ifdef GFX_TOOLS
static void RB_BlurScreen(float radius)
{
    float minimum = GetVirtualWidthFromRealWidth(3.0f);
    GfxColor color;
    color.packed = 0xffffffff;
    if (radius < minimum)
    {
        color.array[3] = (byte)I_fround(radius / minimum * 255.0f);
        radius = minimum;
    }
    RB_GaussianFilterImage(radius, R_RENDERTARGET_BLURRED_SCREEN);
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    RB_SetFeedbackImage(dx.renderTargets[R_RENDERTARGET_BLURRED_SCREEN].image);
    RB_FullScreenColoredFilter(rgp.feedbackBlendMaterial, color.packed);
    RB_EndSurface();
}
#else
static void RB_BlurScreen(float radius)
{
    float minimum = ri.GetVirtualWidthFromRealWidth(3.0f);
    unsigned int color = 0xffffffff;
    if (radius < minimum)
    {
        ((byte *)&color)[3] = (byte)I_fround(radius / minimum * 255.0f);
        radius = minimum;
    }
    RB_GaussianFilterImage(radius, R_RENDERTARGET_BLURRED_SCREEN);
    RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
    backEnd.currentFeedbackImage = dx.renderTargets[R_RENDERTARGET_BLURRED_SCREEN].image;
    RB_FullScreenColoredFilter(rgp.feedbackBlendMaterial, color);
    RB_EndSurface();
}
#endif
#ifndef GFX_TOOLS
void RB_SetGammaRamp(const GfxGammaRamp *gammaTable)
{
	D3DGAMMARAMP ramp;
	for (int index = 0; index < 256; ++index)
	{
		ramp.red[index] = gammaTable->entries[index];
		ramp.green[index] = gammaTable->entries[index];
		ramp.blue[index] = gammaTable->entries[index];
	}
	dx.device->SetGammaRamp(dx.targetWindowIndex, 0, &ramp);
}
#endif

#ifdef GFX_TOOLS
static bool RB_UsingBlur(float blurRadius)
{
    if (r_rendererInUse->current.integer != 2 && (r_blur->current.value > 0.0f || blurRadius > 0.0f))
        return true;
    return false;
}
#else
unsigned char RB_UsingBlur(float blurRadius)
{
    return r_rendererInUse->current.integer != 2
        && (r_blur->current.value > 0.0f || blurRadius > 0.0f);
}
#endif

// original name unknown
RB_LOCAL Bool RB_NeedsGlow()
{
    if (r_rendererInUse->current.integer == 2)
        return 0;
    if (!dx.hasSeparateAlphaBlend)
        return 0;
    return r_glow->current.enabled && !r_fullbright->current.enabled ? 1 : 0;
}

#ifdef GFX_TOOLS
static
#else
__forceinline
#endif
void RB_DrawDebugPostEffects()
{
#line 1702
    assert( r_showFbColorDebug );
    assert( r_showFloatZDebug );
    assert( sc_showDebug );
    if (r_showFbColorDebug->current.integer == 1)
        RB_ShowFbColorDebug_Screen();
    else if (r_rendererInUse->current.integer != 2)
    {
        if (r_showFbColorDebug->current.integer == 2)
            RB_DrawResolvedChannelDebug();
#ifndef GFX_TOOLS
        else if (r_showFloatZDebug->current.enabled)
            RB_ShowFloatZDebug();
#endif
        else if (sc_showDebug->current.enabled)
            RB_ShowShadowsDebug();
    }
}


static void RB_BlurShadowPass(float minCoord, float maxCoord)
{
    float width = (float)dxState.renderTargetWidth;
    float height = (float)dxState.renderTargetHeight;
    GfxImage *image = dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE_BLUR].image;
    RB_CopyBackBufferToSurface(image);
    RB_SetFeedbackImage(image);
    RB_DrawStretchPic(rgp.shadowCookieBlurMaterial, 1.0f, 1.0f, width - 2.0f, height - 2.0f, minCoord, minCoord, maxCoord, maxCoord, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
}

static void RB_BlurShadowCookieCmd(GfxRenderCommandExecState *execState)
{
    RB_EndTessSurface();
    for (int iteration = 0; iteration < sc_blur->current.integer; ++iteration)
    {
        RB_BlurShadowPass(0.01171875f, 0.99609375f);
        RB_BlurShadowPass(0.00390625f, 0.98828125f);
    }
    RB_AdvanceCmd(execState);
}

#ifdef GFX_TOOLS
static float RB_GetBlurRadius(float blurRadius)
{
    float blurRadiusFinal = sqrtf(r_blur->current.value * r_blur->current.value + blurRadius * blurRadius);
#line 1795
    sanityFloat( blurRadiusFinal >= 0.0f, blurRadiusFinal );
    return blurRadiusFinal;
}
#else
float RB_GetBlurRadius(float blurRadius)
{
    float blur = r_blur->current.value;
    return sqrtf(blur * blur + blurRadius * blurRadius);
}
#endif

// original name unknown
#ifdef GFX_TOOLS
static bool RB_NeedsSceneCopy()
{
    if (RB_NeedsGlow())
        return true;
    return false;
}
#else
unsigned char RB_NeedsSceneCopy(float blurRadius) // original name unknown
{
	int renderer;

	renderer = r_rendererInUse->current.integer;
	if (renderer != 2 && dx.hasSeparateAlphaBlend && r_glow->current.enabled && !r_fullbright->current.enabled)
		return 1;
	if (r_showFbColorDebug->current.integer == 2)
		return 1;
	if (renderer == 2)
		return 0;
	if (r_blur->current.value > 0.0f)
		return 1;
	if (blurRadius > 0.0f)
		return 1;
	return 0;
}
#endif

#ifdef GFX_TOOLS
static void RB_ApplyLatePostEffects(float viewBlurRadius)
{
#line 1827
    assert( r_glow );
    assert( dx.device );
    if (backEnd.resolvedSceneTarget == R_RENDERTARGET_NONE)
    {
        RB_CopyBackBufferToSurface(dx.renderTargets[R_RENDERTARGET_RESOLVED_SCENE].image);
        backEnd.resolvedSceneTarget = R_RENDERTARGET_RESOLVED_SCENE;
    }
    if (RB_NeedsGlow())
    {
        RB_CalcGlowEffect();
        RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
        RB_ApplyGlowEffect();
    }
    if (RB_UsingBlur(viewBlurRadius))
    {
        float blurRadius = RB_GetBlurRadius(viewBlurRadius);

#line 1852
        sanityFloat( blurRadius > 0.0f, blurRadius );
        RB_BlurScreen(blurRadius);
    }
}
#else
static void RB_ApplyLatePostEffects(float blurRadius)
{
    if (backEnd.resolvedSceneTarget == R_RENDERTARGET_NONE)
    {
        RB_CopyBackBufferToSurface(dx.renderTargets[R_RENDERTARGET_RESOLVED_SCENE].image);
        backEnd.resolvedSceneTarget = R_RENDERTARGET_RESOLVED_SCENE;
    }
    if (r_rendererInUse->current.integer != 2 && dx.hasSeparateAlphaBlend
        && r_glow->current.enabled && !r_fullbright->current.enabled)
    {
        RB_CalcGlowEffect();
        RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
        RB_ApplyGlowEffect();
    }
    if (r_rendererInUse->current.integer != 2
        && (r_blur->current.value > 0.0f || blurRadius > 0.0f))
    {
        float blur = r_blur->current.value;
        RB_BlurScreen(sqrtf(blur * blur + blurRadius * blurRadius));
    }
}
#endif

static void RB_DrawSunPostEffectsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawSunPostEffects *cmd = (const GfxCmdDrawSunPostEffects *)execState->cmd;
    RB_EndTessSurface();
    RB_DrawSunPostEffects(cmd->viewIndex);
    RB_AdvanceCmd(execState);
}

static void RB_ApplyLatePostEffectsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdApplyLatePostEffects *cmd = (const GfxCmdApplyLatePostEffects *)execState->cmd;
    RB_EndTessSurface();
    GfxRenderTargetId target = dxState.renderTargetId;
    backEnd.resolvedSceneTarget = R_RENDERTARGET_NONE;
#ifdef GFX_TOOLS
    if (RB_NeedsSceneCopy())
#else
    if (RB_NeedsSceneCopy(cmd->blurRadius))
#endif
        RB_ApplyLatePostEffects(cmd->blurRadius);
    RB_SetRenderTarget(target);
    RB_DrawDebugPostEffects();
    RB_AdvanceCmd(execState);
}

static void RB_ApplyEarlyPostEffectsCmd(GfxRenderCommandExecState *execState)
{
    RB_EndTessSurface();
    backEnd.resolvedPostSunTarget = R_RENDERTARGET_NONE;
    if (r_distortion->current.enabled || RB_NeedsGlow())
    {
        RB_CopyBackBufferToSurface(dx.renderTargets[R_RENDERTARGET_RESOLVED_POST_SUN].image);
        backEnd.resolvedPostSunTarget = R_RENDERTARGET_RESOLVED_POST_SUN;
    }
    RB_AdvanceCmd(execState);
}

static void RB_SaveScreenCmd(GfxRenderCommandExecState *execState)
{
    RB_EndTessSurface();
    RB_CopyBackBufferToSurface(dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN].image);
    rgp.savedScreenTime = backEnd.sceneDef.time;
    RB_AdvanceCmd(execState);
}

static void RB_BlendSavedScreenCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdBlendSavedScreen *cmd = (const GfxCmdBlendSavedScreen *)execState->cmd;
#line 1951
    assert( cmd->fadeMsec > 0 );
    RB_EndTessSurface();
    if (!backEnd.projection2D)
        RB_Set2D();

#line 1958
    sanity( backEnd.projection2D );
    int elapsed = backEnd.sceneDef.time - rgp.savedScreenTime;
    if (elapsed >= 0 && elapsed < cmd->fadeMsec)
    {
        float alpha = (float)pow((double)0.01f, (double)elapsed / cmd->fadeMsec);
        if (alpha > 0.99f)
            alpha = 0.99f;
        unsigned int color = ((unsigned int)(byte)I_fround(alpha * 255.0f) << 24) | 0x00ffffff;
        RB_SetFeedbackImage(dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN].image);
        RB_FullScreenColoredFilter(rgp.shellShockMaterial, color);
    }
    RB_AdvanceCmd(execState);
}

static void RB_DrawPoints2D(const GfxCmdDrawPoints *cmd)
{
    RB_SetTessTechnique(rgp.whiteMaterial, 3, 31);
    float halfSize = cmd->size * 0.5f;
    const GfxPointVertex *point = cmd->verts;
    for (int index = 0; index < cmd->pointCount; ++index, ++point)
    {
        RB_CHECK_OVERFLOW(4, 6);
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 1);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 3);
        tess.indexCount += 6;
        const unsigned int *color = (const unsigned int *)point->color;
        RB_SetVertex4D(tess.vertexCount, point->xyz[0] - halfSize,
            point->xyz[1] - halfSize, point->xyz[2], 1.0f, 0.0f, 0.0f, color);
        RB_SetVertex4D(tess.vertexCount + 1, point->xyz[0] - halfSize,
            point->xyz[1] + halfSize, point->xyz[2], 1.0f, 0.0f, 1.0f, color);
        RB_SetVertex4D(tess.vertexCount + 2, point->xyz[0] + halfSize,
            point->xyz[1] + halfSize, point->xyz[2], 1.0f, 1.0f, 1.0f, color);
        RB_SetVertex4D(tess.vertexCount + 3, point->xyz[0] + halfSize,
            point->xyz[1] - halfSize, point->xyz[2], 1.0f, 1.0f, 0.0f, color);
        tess.vertexCount += 4;
    }
}

#ifdef GFX_TOOLS
static void RB_DrawPoints3D(const GfxCmdDrawPoints *cmd)
{
    D3DMATRIX identity;
    const float *transform;
    float invWidth, invHeight, xyz[4], offset[2];
    int pointIndex;
    const GfxPointVertex *v;
    RB_SetTessTechnique(rgp.pointMaterial, 3, 31);
    MatrixIdentity44(identity.m);
    RB_SetProjectionMatrix(&identity);
    RB_SetViewMatrix(&identity);
    transform = (const float *)&backEnd.viewParms->viewProjectionMatrix;
    invWidth = (float)cmd->size / (float)dxState.renderTargetWidth;
    invHeight = (float)cmd->size / (float)dxState.renderTargetHeight;
    for (pointIndex = 0, v = cmd->verts; pointIndex < cmd->pointCount; ++pointIndex, ++v)
    {
        xyz[0] = v->xyz[0] * transform[0] + v->xyz[1] * transform[4] + v->xyz[2] * transform[8] + transform[12];
        xyz[1] = v->xyz[0] * transform[1] + v->xyz[1] * transform[5] + v->xyz[2] * transform[9] + transform[13];
        xyz[2] = v->xyz[0] * transform[2] + v->xyz[1] * transform[6] + v->xyz[2] * transform[10] + transform[14];
        xyz[3] = v->xyz[0] * transform[3] + v->xyz[1] * transform[7] + v->xyz[2] * transform[11] + transform[15];
        offset[0] = invWidth * xyz[3];
        offset[1] = invHeight * xyz[3];
        xyz[2] = xyz[2] - xyz[3] * 0.001f;
        RB_CheckOverflow(4, 6);
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 3);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 1);
        tess.indexCount += 6;
        RB_SetVertex4D(tess.vertexCount, xyz[0] - offset[0], xyz[1] - offset[1], xyz[2], xyz[3], 0.0f, 0.0f, (const unsigned int *)v->color);
        RB_SetVertex4D(tess.vertexCount + 1, xyz[0] - offset[0], xyz[1] + offset[1], xyz[2], xyz[3], 0.0f, 1.0f, (const unsigned int *)v->color);
        RB_SetVertex4D(tess.vertexCount + 2, xyz[0] + offset[0], xyz[1] + offset[1], xyz[2], xyz[3], 1.0f, 1.0f, (const unsigned int *)v->color);
        RB_SetVertex4D(tess.vertexCount + 3, xyz[0] + offset[0], xyz[1] - offset[1], xyz[2], xyz[3], 1.0f, 0.0f, (const unsigned int *)v->color);
        tess.vertexCount += 4;

    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
}
#else
static void RB_DrawPoints3D(const GfxCmdDrawPoints *cmd)
{
    RB_SetTessTechnique(rgp.pointMaterial, 3, 31);
    D3DMATRIX identity;
    MatrixIdentity44(identity.m);
    backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0] = identity;
    RB_ProjectionMatrixChanged();
    RB_SetViewMatrix(&identity);
    const D3DMATRIX *matrix = &backEnd.viewParms->viewProjectionMatrix;
    float size = (float)cmd->size;
    float scaleX = size / (float)dxState.renderTargetWidth;
    float scaleY = size / (float)dxState.renderTargetHeight;
    const GfxPointVertex *point = cmd->verts;
    for (int index = 0; index < cmd->pointCount; ++index, ++point)
    {
        float clip[4];
        clip[0] = point->xyz[2] * matrix->m[2][0] + point->xyz[1] * matrix->m[1][0]
            + point->xyz[0] * matrix->m[0][0] + matrix->m[3][0];
        clip[1] = point->xyz[2] * matrix->m[2][1] + point->xyz[1] * matrix->m[1][1]
            + point->xyz[0] * matrix->m[0][1] + matrix->m[3][1];
        clip[2] = point->xyz[2] * matrix->m[2][2] + point->xyz[1] * matrix->m[1][2]
            + point->xyz[0] * matrix->m[0][2] + matrix->m[3][2];
        clip[3] = point->xyz[2] * matrix->m[2][3] + point->xyz[1] * matrix->m[1][3]
            + point->xyz[0] * matrix->m[0][3] + matrix->m[3][3];
        float offset[2];
        offset[0] = clip[3] * scaleX;
        offset[1] = clip[3] * scaleY;
        clip[2] -= clip[3] * 0.001f;
        if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
            RB_TessOverflow();
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 3);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 1);
        tess.indexCount += 6;
        const unsigned int *color = (const unsigned int *)point->color;
        RB_SetVertex4D(tess.vertexCount, clip[0] - offset[0], clip[1] - offset[1],
            clip[2], clip[3], 0.0f, 0.0f, color);
        RB_SetVertex4D(tess.vertexCount + 1, clip[0] - offset[0], clip[1] + offset[1],
            clip[2], clip[3], 0.0f, 1.0f, color);
        RB_SetVertex4D(tess.vertexCount + 2, clip[0] + offset[0], clip[1] + offset[1],
            clip[2], clip[3], 1.0f, 1.0f, color);
        RB_SetVertex4D(tess.vertexCount + 3, clip[0] + offset[0], clip[1] - offset[1],
            clip[2], clip[3], 1.0f, 0.0f, color);
        tess.vertexCount += 4;
    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
}
#endif

static void RB_DrawPointsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawPoints *cmd = (const GfxCmdDrawPoints *)execState->cmd;
    if (backEnd.projection2D)
        RB_DrawPoints2D(cmd);
    else
        RB_DrawPoints3D(cmd);
    RB_AdvanceCmd(execState);
}

#ifdef GFX_TOOLS
void RB_DrawLines2D(int count, int width, const GfxPointVertex *verts)
{
    RB_SetTessTechnique(rgp.whiteMaterial, 3, 31);
    for (int lineIndex = 0; lineIndex < count; ++lineIndex)
    {
        const unsigned int *color1 = (const unsigned int *)verts[2 * lineIndex + 1].color;
        const unsigned int *color0 = (const unsigned int *)verts[2 * lineIndex].color;
        float delta[2];
        delta[0] = verts[2 * lineIndex + 1].xyz[1] - verts[2 * lineIndex].xyz[1];
        delta[1] = (verts[2 * lineIndex].xyz[0] - verts[2 * lineIndex + 1].xyz[0]);
        Vec2Normalize(delta);
        Vec2Scale(delta, 0.5f, delta);

        RB_CheckOverflow(4, 6);
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 1);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 3);
        tess.indexCount += 6;
        RB_SetVertex3D(tess.vertexCount, verts[2 * lineIndex].xyz[0] - delta[0],
            verts[2 * lineIndex].xyz[1] - delta[1], verts[2 * lineIndex].xyz[2], 0.0f, 0.0f, color0);
        RB_SetVertex3D(tess.vertexCount + 1, verts[2 * lineIndex + 1].xyz[0] - delta[0],
            verts[2 * lineIndex + 1].xyz[1] - delta[1], verts[2 * lineIndex + 1].xyz[2], 0.0f, 1.0f, color1);
        RB_SetVertex3D(tess.vertexCount + 2, verts[2 * lineIndex + 1].xyz[0] + delta[0],
            verts[2 * lineIndex + 1].xyz[1] + delta[1], verts[2 * lineIndex + 1].xyz[2], 1.0f, 1.0f, color1);
        RB_SetVertex3D(tess.vertexCount + 3, verts[2 * lineIndex].xyz[0] + delta[0],
            verts[2 * lineIndex].xyz[1] + delta[1], verts[2 * lineIndex].xyz[2], 1.0f, 0.0f, color0);
        tess.vertexCount += 4;
    }
}
#else
static void RB_DrawLines2D(int count, const GfxPointVertex *verts)
{
    RB_SetTessTechnique(rgp.whiteMaterial, 3, 31);
    for (int lineIndex = 0; lineIndex < count; ++lineIndex)
    {
        const unsigned int *color1 = (const unsigned int *)verts[2 * lineIndex + 1].color;
        const unsigned int *color0 = (const unsigned int *)verts[2 * lineIndex].color;
        float delta[2];
        delta[0] = verts[2 * lineIndex + 1].xyz[1] - verts[2 * lineIndex].xyz[1];
        delta[1] = verts[2 * lineIndex].xyz[0] - verts[2 * lineIndex + 1].xyz[0];
        Vec2Normalize(delta);
        delta[0] *= 0.5f;
        delta[1] *= 0.5f;
        if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
            RB_TessOverflow();
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 1);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 3);
        tess.indexCount += 6;
        RB_SetVertex3D(tess.vertexCount, verts[2 * lineIndex].xyz[0] - delta[0],
            verts[2 * lineIndex].xyz[1] - delta[1], verts[2 * lineIndex].xyz[2], 0.0f, 0.0f, color0);
        RB_SetVertex3D(tess.vertexCount + 1, verts[2 * lineIndex + 1].xyz[0] - delta[0],
            verts[2 * lineIndex + 1].xyz[1] - delta[1], verts[2 * lineIndex + 1].xyz[2], 0.0f, 1.0f, color1);
        RB_SetVertex3D(tess.vertexCount + 2, verts[2 * lineIndex + 1].xyz[0] + delta[0],
            verts[2 * lineIndex + 1].xyz[1] + delta[1], verts[2 * lineIndex + 1].xyz[2], 1.0f, 1.0f, color1);
        RB_SetVertex3D(tess.vertexCount + 3, verts[2 * lineIndex].xyz[0] + delta[0],
            verts[2 * lineIndex].xyz[1] + delta[1], verts[2 * lineIndex].xyz[2], 1.0f, 0.0f, color0);
        tess.vertexCount += 4;
    }
}
#endif

// original name unknown
RB_LOCAL void RB_SetLineMaterialDepthBits(Material *mtl, unsigned int bits)
{
#line 2119
    assert( mtl );
    mtl->stateBits[1] = (mtl->stateBits[1] & ~0xeu) | bits;
}

#ifdef GFX_TOOLS
void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest)
{
    D3DMATRIX identity;
    const float *transform; const GfxPointVertex *v[2];
    float invWidth, invHeight, xyz[2][4], delta[2], offset[2][2];
    int lineIndex;
    RB_SetTessTechnique(rgp.lineMaterial, 3, 31);
    if (!depthTest)
        RB_SetLineMaterialDepthBits(rgp.lineMaterial, 2);
    MatrixIdentity44(identity.m);
    RB_SetProjectionMatrix(&identity);
    RB_SetViewMatrix(&identity);
    transform = (const float *)&backEnd.viewParms->viewProjectionMatrix;
    invWidth = (float)width / (float)dxState.renderTargetWidth;
    invHeight = (float)width / (float)dxState.renderTargetHeight;
    for (lineIndex = 0; lineIndex < count; ++lineIndex)
    {
        v[0] = &verts[2 * lineIndex]; xyz[0][0] = v[0]->xyz[0] * transform[0] + v[0]->xyz[1] * transform[4] + v[0]->xyz[2] * transform[8] + transform[12];
        xyz[0][1] = v[0]->xyz[0] * transform[1] + v[0]->xyz[1] * transform[5] + v[0]->xyz[2] * transform[9] + transform[13];
        xyz[0][2] = v[0]->xyz[0] * transform[2] + v[0]->xyz[1] * transform[6] + v[0]->xyz[2] * transform[10] + transform[14];
        xyz[0][3] = v[0]->xyz[0] * transform[3] + v[0]->xyz[1] * transform[7] + v[0]->xyz[2] * transform[11] + transform[15];
        v[1] = &verts[2 * lineIndex + 1]; xyz[1][0] = v[1]->xyz[0] * transform[0] + v[1]->xyz[1] * transform[4] + v[1]->xyz[2] * transform[8] + transform[12];
        xyz[1][1] = v[1]->xyz[0] * transform[1] + v[1]->xyz[1] * transform[5] + v[1]->xyz[2] * transform[9] + transform[13];
        xyz[1][2] = v[1]->xyz[0] * transform[2] + v[1]->xyz[1] * transform[6] + v[1]->xyz[2] * transform[10] + transform[14];
        xyz[1][3] = v[1]->xyz[0] * transform[3] + v[1]->xyz[1] * transform[7] + v[1]->xyz[2] * transform[11] + transform[15];
        delta[0] = xyz[1][1] * xyz[0][3] - xyz[0][1] * xyz[1][3];
        delta[1] = (xyz[0][0] * xyz[1][3] - xyz[1][0] * xyz[0][3]);
        Vec2Normalize(delta);
        delta[0] *= invWidth;
        delta[1] *= invHeight;
        offset[0][0] = xyz[0][3] * delta[0];
        offset[0][1] = xyz[0][3] * delta[1];
        offset[1][0] = xyz[1][3] * delta[0];
        offset[1][1] = xyz[1][3] * delta[1];
        RB_CheckOverflow(4, 6);
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 3);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 1);
        tess.indexCount += 6;
        RB_SetVertex4D(tess.vertexCount, xyz[0][0] - offset[0][0], xyz[0][1] - offset[0][1], xyz[0][2], xyz[0][3], 0.0f, 0.0f, (const unsigned int *)v[0]->color);
        RB_SetVertex4D(tess.vertexCount + 1, xyz[1][0] - offset[1][0], xyz[1][1] - offset[1][1], xyz[1][2], xyz[1][3], 0.0f, 1.0f, (const unsigned int *)v[1]->color);
        RB_SetVertex4D(tess.vertexCount + 2, xyz[1][0] + offset[1][0], xyz[1][1] + offset[1][1], xyz[1][2], xyz[1][3], 1.0f, 1.0f, (const unsigned int *)v[1]->color);
        RB_SetVertex4D(tess.vertexCount + 3, xyz[0][0] + offset[0][0], xyz[0][1] + offset[0][1], xyz[0][2], xyz[0][3], 1.0f, 0.0f, (const unsigned int *)v[0]->color);
        tess.vertexCount += 4;
    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
    if (!depthTest)
        RB_SetLineMaterialDepthBits(rgp.lineMaterial, 4);

}
#else
void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest)
{
    RB_SetTessTechnique(rgp.lineMaterial, 3, 31);
    if (!depthTest)
    {
        Material *material = rgp.lineMaterial;
        int *bits = &material->stateBits[1];
        rgp.lineMaterial->stateBits[1] &= ~0xe;
        *bits |= 2;
    }
    const float *transform = 0;
    D3DMATRIX identity;
    MatrixIdentity44(identity.m);
    backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0] = identity;
    RB_ProjectionMatrixChanged();
    RB_SetViewMatrix(&identity);
    transform = &backEnd.viewParms->viewProjectionMatrix.m[0][0];
    float invWidth = (float)width / (float)dxState.renderTargetWidth;
    float invHeight = (float)width / (float)dxState.renderTargetHeight;
    for (int lineIndex = 0; lineIndex < count; ++lineIndex)
    {
        const GfxPointVertex *v[2];
        float xyz[2][4];
        float delta[2];
        float offset[2][2];
        v[0] = &verts[2 * lineIndex];
        const float *m = transform;
        xyz[0][0] = ((transform[0] * v[0]->xyz[0] + v[0]->xyz[1] * transform[4]) + transform[8] * v[0]->xyz[2]) + transform[12];
        xyz[0][1] = ((((((m[5] * v[0]->xyz[1])))) + m[9] * v[0]->xyz[2]) + m[1] * v[0]->xyz[0]) + m[13];
        xyz[0][2] = ((((verts[2 * lineIndex].xyz[2] * m[10])) + (m[2] * verts[2 * lineIndex].xyz[0])) + verts[2 * lineIndex].xyz[1] * m[6]) + m[14];
        xyz[0][3] = (((((m[7] * v[0]->xyz[1] + m[11] * v[0]->xyz[2]) + (((m[3] * v[0]->xyz[0]))))))) + m[15];
        v[1] = &verts[2 * lineIndex + 1];
        xyz[1][0] = (((m[8] * v[1]->xyz[2]) + v[1]->xyz[1] * m[4]) + m[0] * v[1]->xyz[0]) + m[12];
        xyz[1][1] = ((((m[9] * v[1]->xyz[2])) + m[5] * v[1]->xyz[1]) + v[1]->xyz[0] * m[1]) + m[13];
        xyz[1][2] = ((m[2] * v[1]->xyz[0] + v[1]->xyz[2] * m[10]) + v[1]->xyz[1] * m[6]) + m[14];
        xyz[1][3] = ((transform[11] * v[1]->xyz[2] + transform[7] * v[1]->xyz[1]) + v[1]->xyz[0] * transform[3]) + transform[15];
        delta[0] = xyz[1][1] * xyz[0][3] - xyz[0][1] * xyz[1][3];
        delta[1] = xyz[0][0] * xyz[1][3] - xyz[1][0] * xyz[0][3];
        Vec2Normalize(delta);
        delta[0] = delta[0] * invWidth;
        delta[1] = delta[1] * invHeight;
        offset[0][0] = xyz[0][3] * delta[0];
        offset[0][1] = xyz[0][3] * delta[1];
        offset[1][0] = xyz[1][3] * delta[0];
        offset[1][1] = xyz[1][3] * delta[1];
        if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
            RB_TessOverflow();
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 3);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 1);
        tess.indexCount += 6;
        RB_SetVertex4D(tess.vertexCount, xyz[0][0] - offset[0][0], xyz[0][1] - offset[0][1],
            xyz[0][2], xyz[0][3], 0.0f, 0.0f, (const unsigned int *)verts[2 * lineIndex].color);
        RB_SetVertex4D(tess.vertexCount + 1, xyz[1][0] - offset[1][0], xyz[1][1] - offset[1][1],
            xyz[1][2], xyz[1][3], 0.0f, 1.0f, (const unsigned int *)verts[2 * lineIndex + 1].color);
        RB_SetVertex4D(tess.vertexCount + 2, xyz[1][0] + offset[1][0], xyz[1][1] + offset[1][1],
            xyz[1][2], xyz[1][3], 1.0f, 1.0f, (const unsigned int *)verts[2 * lineIndex + 1].color);
        RB_SetVertex4D(tess.vertexCount + 3, xyz[0][0] + offset[0][0], xyz[0][1] + offset[0][1],
            xyz[0][2], xyz[0][3], 1.0f, 0.0f, (const unsigned int *)verts[2 * lineIndex].color);
        tess.vertexCount += 4;
    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
    if (!depthTest)
    {
        Material *material = rgp.lineMaterial;
        int *bits = &material->stateBits[1];
        rgp.lineMaterial->stateBits[1] &= ~0xe;
        *bits |= 4;
    }
}
#endif

static void RB_DrawLinesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawLines *cmd = (const GfxCmdDrawLines *)execState->cmd;
    if (backEnd.projection2D)
    #ifdef GFX_TOOLS
    RB_DrawLines2D(cmd->lineCount, cmd->width, cmd->verts);
#else
    RB_DrawLines2D(cmd->lineCount, cmd->verts);
#endif
    else
        RB_DrawLines3D(cmd->lineCount, cmd->width, cmd->verts, true);
    RB_AdvanceCmd(execState);

}


static void RB_DrawTriangles_Internal(const Material *material, int techType, short indexCount,
    const unsigned short *indices, short vertexCount, const float (*xyzw)[4],
    const float (*normals)[3], const unsigned int *colors, const float (*texCoords)[2])
{
    RB_EndTessSurface();
    if (backEnd.projection2D)
        RB_Set3D();
    RB_SetTessTechnique(material, techType, 31);
    RB_CheckOverflow(vertexCount, indexCount);
    for (int index = 0; index < indexCount; ++index)
        tess.indices[tess.indexCount + index] = (unsigned short)(tess.vertexCount + indices[index]);
    for (int vertex = 0; vertex < vertexCount; ++vertex)
        RB_SetLitVertex4D(tess.vertexCount + vertex, xyzw[vertex][0], xyzw[vertex][1], xyzw[vertex][2], xyzw[vertex][3], normals[vertex][0], normals[vertex][1], normals[vertex][2], texCoords[vertex][0], texCoords[vertex][1], &colors[vertex]);
    tess.indexCount += indexCount;
    tess.vertexCount += vertexCount;
    RB_EndSurface();
}

static void RB_DrawTrianglesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawTriangles *cmd = (const GfxCmdDrawTriangles *)execState->cmd;
    int count = cmd->vertexCount;
    const byte *base = (const byte *)cmd;
    int normalsOffset = sizeof(*cmd) + count * 16;
    int colorsOffset = normalsOffset + count * 12;
    int texCoordsOffset = colorsOffset + count * 4;
    const byte *positions = base + sizeof(*cmd);
    const byte *normals = base + normalsOffset;
    const byte *colors = base + colorsOffset;
    const byte *texCoords = base + texCoordsOffset;
    const unsigned short *indices = (const unsigned short *)(base + texCoordsOffset + count * 8);
    RB_DrawTriangles_Internal(cmd->material, cmd->techType, cmd->indexCount, indices, cmd->vertexCount,
        (const float (*)[4])positions, (const float (*)[3])normals,
        (const unsigned int *)colors, (const float (*)[2])texCoords);
    RB_AdvanceCmd(execState);
}

static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *execState)
{
    RB_TouchAllImages();
    RB_AdvanceCmd(execState);
}
#ifdef GFX_TOOLS
struct GfxCmdDrawEditorSurfs { GfxCmdHeader header; int firstSurf, surfCount; };
#endif
// original name unknown
#ifdef GFX_TOOLS
static void RB_DrawEditorSurfsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawEditorSurfs *cmd = (const GfxCmdDrawEditorSurfs *)execState->cmd;
    RB_DrawEditorSurfs(cmd->firstSurf, cmd->surfCount);
    RB_AdvanceCmd(execState);
}
#endif

static void RB_SetMaterialColorCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetMaterialColor *cmd = (const GfxCmdSetMaterialColor *)execState->cmd;
    RB_EndTessSurface();
    RB_SetCodeConstantVec4(128 + 27, cmd->color);
    RB_AdvanceCmd(execState);
}

#ifdef GFX_TOOLS
static void RB_SetLightPropertiesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetLightProperties *cmd = (const GfxCmdSetLightProperties *)execState->cmd;
    RB_EndTessSurface();
#line 2336
    assertInt( cmd->lightIndex >= 0 && cmd->lightIndex <= 2, cmd->lightIndex );
    assertFloat( cmd->color[3] == 1.0f, cmd->color[3] );
    VectorCopy4(cmd->ambient, backEnd.light[cmd->lightIndex].ambient);
    VectorCopy4(cmd->color, backEnd.light[cmd->lightIndex].color);
    VectorCopy4(cmd->specular, backEnd.light[cmd->lightIndex].specular);
    backEnd.light[cmd->lightIndex].def = cmd->lightDef;
    VectorCopy4(cmd->position, backEnd.light[cmd->lightIndex].position);
    RB_SetCodeConstantVec4(128 + 3 + cmd->lightIndex, backEnd.light[cmd->lightIndex].position);
    RB_SetCodeConstantVec4(128 + 7 + cmd->lightIndex, backEnd.light[cmd->lightIndex].ambient);
    RB_SetCodeConstantVec4(128 + 5 + cmd->lightIndex, backEnd.light[cmd->lightIndex].color);
    RB_SetCodeConstantVec4(128 + 9 + cmd->lightIndex, backEnd.light[cmd->lightIndex].specular);
    RB_AdvanceCmd(execState);
}
#else
static void RB_SetLightPropertiesCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSetLightProperties *cmd = (const GfxCmdSetLightProperties *)state->cmd;
    RB_EndTessSurface();
    {
        float *out = backEnd.light[cmd->lightIndex].ambient;
        out[0] = cmd->ambient[0];
        out[1] = cmd->ambient[1];
        out[2] = cmd->ambient[2];
        out[3] = cmd->ambient[3];
    }
    {
        float *out = backEnd.light[cmd->lightIndex].color;
        out[0] = cmd->color[0];
        out[1] = cmd->color[1];
        out[2] = cmd->color[2];
        out[3] = cmd->color[3];
    }
    {
        float *out = backEnd.light[cmd->lightIndex].specular;
        out[0] = cmd->specular[0];
        out[1] = cmd->specular[1];
        out[2] = cmd->specular[2];
        out[3] = cmd->specular[3];
    }
    backEnd.light[cmd->lightIndex].def = cmd->lightDef;
    {
        float *out = backEnd.light[cmd->lightIndex].position;
        out[0] = cmd->position[0];
        out[1] = cmd->position[1];
        out[2] = cmd->position[2];
        out[3] = cmd->position[3];
    }
    {
        const float *in = backEnd.light[cmd->lightIndex].position;
        float *out = backEnd.codeConsts[3 + cmd->lightIndex];
        out[0] = in[0];
        out[1] = in[1];
        out[2] = in[2];
        out[3] = in[3];
    }
    {
        const float *in = backEnd.light[cmd->lightIndex].ambient;
        float *out = backEnd.codeConsts[7 + cmd->lightIndex];
        out[0] = in[0];
        out[1] = in[1];
        out[2] = in[2];
        out[3] = in[3];
    }
    {
        const float *in = backEnd.light[cmd->lightIndex].color;
        float *out = backEnd.codeConsts[5 + cmd->lightIndex];
        out[0] = in[0];
        out[1] = in[1];
        out[2] = in[2];
        out[3] = in[3];
    }
    {
        const float *in = backEnd.light[cmd->lightIndex].specular;
        float *out = backEnd.codeConsts[9 + cmd->lightIndex];
        out[0] = in[0];
        out[1] = in[1];
        out[2] = in[2];
        out[3] = in[3];
    }
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}
#endif

static void RB_SetRenderTargetCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetRenderTarget *cmd = (const GfxCmdSetRenderTarget *)execState->cmd;
    RB_EndTessSurface();
    RB_SetRenderTarget(cmd->renderTargetId);
    RB_AdvanceCmd(execState);
}

// original name unknown
#ifdef GFX_TOOLS
static void RB_SetFrustumConstants()
{
    const D3DMATRIX *mtx = &backEnd.viewParms->inverseViewProjectionMatrix;
    float scale;
#line 2586
    assertFloat( I_fabs( mtx->_14 ) < 1.0e-5f * mtx->_44, mtx->_14 );
    assertFloat( I_fabs( mtx->_24 ) < 1.0e-5f * mtx->_44, mtx->_24 );
    assert( mtx->_44 != 0 );
    scale = 1.0f / mtx->_44;
    RB_SetCodeConstantFromArgs(128 + 15, scale * mtx->_41 - backEnd.viewParms->origin[0], scale * mtx->_42 - backEnd.viewParms->origin[1], scale * mtx->_43 - backEnd.viewParms->origin[2], 0.0f);
    scale = scale + scale;
    RB_SetCodeConstantFromArgs(128 + 16, scale * mtx->_11, scale * mtx->_12, scale * mtx->_13, 0.0f);
    RB_SetCodeConstantFromArgs(128 + 17, -(scale * mtx->_21), -(scale * mtx->_22), -(scale * mtx->_23), 0.0f);
}
#else
void RB_SetFrustumConstants() // original name unknown
{
	const GfxViewParms *viewParms;
	float invProjDist;
	float twoInvProjDist;

	viewParms = backEnd.viewParms;
	invProjDist = 1.0f / viewParms->inverseViewProjectionMatrix._44;
	RB_SetCodeConstant(15, invProjDist * viewParms->inverseViewProjectionMatrix._41 - viewParms->origin[0], invProjDist * viewParms->inverseViewProjectionMatrix._42 - viewParms->origin[1], invProjDist * viewParms->inverseViewProjectionMatrix._43 - viewParms->origin[2], 0.0f);
	twoInvProjDist = invProjDist * 2.0f;
	RB_SetCodeConstant(16, twoInvProjDist * viewParms->inverseViewProjectionMatrix._11, twoInvProjDist * viewParms->inverseViewProjectionMatrix._12, twoInvProjDist * viewParms->inverseViewProjectionMatrix._13, 0.0f);
	RB_SetCodeConstant(17, -(twoInvProjDist * viewParms->inverseViewProjectionMatrix._21), -(twoInvProjDist * viewParms->inverseViewProjectionMatrix._22), -(twoInvProjDist * viewParms->inverseViewProjectionMatrix._23), 0.0f);
}
#endif


static void RB_BeginViewCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdBeginView *cmd = (const GfxCmdBeginView *)execState->cmd;
    RB_EndTessSurface();
    backEnd.viewCount = cmd->viewCount;
    backEnd.sceneDef = cmd->sceneDef;
    backEnd.viewParms = cmd->viewParms;
    backEnd.lodParms = cmd->lodParms;
    backEnd.sceneViewport.x = backEnd.viewParms->viewport.X;
    backEnd.sceneViewport.y = backEnd.viewParms->viewport.Y;
    backEnd.sceneViewport.width = backEnd.viewParms->viewport.Width;
    backEnd.sceneViewport.height = backEnd.viewParms->viewport.Height;
    backEnd.viewProjectionMatrix = backEnd.viewParms->viewProjectionMatrix;
    backEnd.tileIndex = 0;
    backEnd.tileCount = 1;
    backEnd.width = vidConfig.width;
    backEnd.height = vidConfig.height;
    if (!dxState.viewportBehavior)
        RB_UpdateViewportConstants();
    RB_SetFrustumConstants();
    RB_Set3D();
    RB_AdvanceCmd(execState);
}

static void RB_SetViewportCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetViewport *cmd = (const GfxCmdSetViewport *)execState->cmd;
#line 2656
    assertInt( cmd->viewport.width > 0, cmd->viewport.width );
    assertInt( cmd->viewport.height > 0, cmd->viewport.height );
    RB_EndTessSurface();
    backEnd.sceneViewport = cmd->viewport;
    backEnd.viewportIsDirty = 1;
    RB_UpdateViewportConstants();
    RB_AdvanceCmd(execState);
}
#ifndef GFX_TOOLS
#define ColorIndex(c) ((unsigned char)((unsigned char)((c) - '0') < 10 ? (unsigned char)((c) - '0') : 7))
#endif
#ifdef GFX_TOOLS
void RB_LookupColor(byte c, byte *color)
{
    static const byte color_table[8][4] = {{0, 0, 0, 255}, {255, 0, 0, 255}, {0, 255, 0, 255}, {255, 255, 0, 255}, {0, 0, 255, 255}, {0, 255, 255, 255}, {255, 0, 255, 255}, {255, 255, 255, 255}};
    unsigned int index = ColorIndex(c);
    if (index < 8)
    {
        memcpy(color, color_table[index], 4);
        return;
    }
    switch (c)
    {
    case '8':
        memcpy(color, &backEnd.color_allies, 4);
        break;
    case '9':
        memcpy(color, &backEnd.color_axis, 4);
        break;
    default:
        color[2] = 255;
        color[1] = 255;
        color[0] = 255;
        color[3] = 255;
        break;
    }
}
#else
void RB_LookupColor(byte c, byte *color)
{
    static const byte color_table[8][4] = {
        {0, 0, 0, 255}, {255, 0, 0, 255}, {0, 255, 0, 255}, {255, 255, 0, 255},
        {0, 0, 255, 255}, {0, 255, 255, 255}, {255, 0, 255, 255}, {255, 255, 255, 255}
    };
    byte digit = c - '0';
    unsigned int index = (byte)(digit < 10 ? digit : 7);
    if (index < 8)
    {
        memcpy(color, color_table[index], 4);
        return;
    }
    switch (c)
    {
    case '8':
        memcpy(color, &backEnd.color_allies, 4);
        break;
    case '9':
        memcpy(color, &backEnd.color_axis, 4);
        break;
    default:
        color[3] = color[0] = color[1] = color[2] = 255;
        break;
    }
}
#endif


RB_LOCAL void RB_DrawChar(const Material *material, float x, float y, float w, float h, const Glyph *glyph, unsigned int color)
{
    RB_DrawStretchPic(material, x, y, w, h, glyph->s0, glyph->t0, glyph->s1, glyph->t1, color, GFX_PRIM_STATS_HUD);
}


static void RB_DrawCursor(const Material *material, char cursor, float x, float y,
    Font_s *font, float xScale, float yScale, unsigned int color)
{
#line 2720
    assert( font );
    if ((ri.Milliseconds() / 256) & 1)
        return;
    Glyph *glyph = R_GetCharacterGlyph(font, (byte)cursor);
    RB_DrawChar(material, x, glyph->y0 * yScale + y, glyph->pixelWidth * xScale, glyph->pixelHeight * yScale, glyph, color);
}

static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color)
{
	color[0] = (unsigned char)I_fround(floatColor[0] * 255.0f);
	color[1] = (unsigned char)I_fround(floatColor[1] * 255.0f);
	color[2] = (unsigned char)I_fround(floatColor[2] * 255.0f);
	color[3] = (unsigned char)I_fround(floatColor[3] * 255.0f);
}

void RB_UpdateColor(const float *color_allies, const float *color_axis)
{
	RB_UpdateColorInternal(color_allies, (unsigned char *)&backEnd.color_allies);
	RB_UpdateColorInternal(color_axis, (unsigned char *)&backEnd.color_axis);
}

#ifdef GFX_TOOLS
static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font,
    float x, float y, float xScale, float yScale, GfxColor color,
    int style, int cursorPos, char cursor)
{
    const Material *material;
    GfxColor newColor;
    unsigned int black;
    Glyph *glyph;
    float startX, xOffset, yOffset, offset;
    int count;
    unsigned int letter;
    byte rgba[4];
#line 2759
    assert( text );
    assert( font );
    newColor = color;
    black = color.array[3] << 24;
    material = Material_FromHandle(font->material);

#line 2773
    assert( material );
    x -= xScale * 0.5f;
    y -= yScale * 0.5f;
    startX = x;
    xOffset = 0.0f;
    count = 0;
    while (*text && maxChars)
    {
        letter = ri.SEH_ReadCharFromString(&text, 0);

#line 2784
        assert( text );
        if (letter == '^' && text && *text != '^' && *text >= '0' && *text <= '9')
        {
            if (ColorIndex(*text) == ColorIndex('7'))
                newColor = color;
            else
            {
                RB_LookupColor((byte)*text, rgba);
                newColor.array[2] = rgba[0];
                newColor.array[1] = rgba[1];
                newColor.array[0] = rgba[2];
                newColor.array[3] = color.array[3];
            }
            ++text;
            count += 2;
            continue;
        }
        if (letter == '\n')
        {
            x = startX;
            y += font->pixelHeight * yScale;
            continue;
        }
        if (letter == '\r')
        {
            x = startX;
            continue;
        }
        glyph = R_GetCharacterGlyph(font, letter);
        xOffset = glyph->x0 * xScale;
        yOffset = glyph->y0 * yScale;
        if (style == 3 || style == 6)
        {
            offset = (float)(style == 3 ? 1 : 2);
            RB_DrawChar(material, offset + xOffset + x, yOffset + offset + y, glyph->pixelWidth * xScale, glyph->pixelHeight * yScale, glyph, black);
        }
        RB_DrawChar(material, xOffset + x, yOffset + y, glyph->pixelWidth * xScale, glyph->pixelHeight * yScale, glyph, newColor.packed);
        if (count == cursorPos)
            RB_DrawCursor(material, cursor, xOffset + x, y, font, xScale, yScale, newColor.packed);
        x += glyph->dx * xScale;
        ++count;
        --maxChars;
    }
    if (count == cursorPos)
        RB_DrawCursor(material, cursor, xOffset + x, y, font, xScale, yScale, newColor.packed);
}
#else
static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font,
    float x, float y, float xScale, float yScale, GfxColor color,
    int style, int cursorPos, char cursor)
{
    GfxColor newColor = color;
    unsigned int black = color.array[3] << 24;
    x -= xScale * 0.5f;
    y -= yScale * 0.5f;
    const Material *material = font->material;
    float startX = x;
    float xOffset = 0.0f;
    int count = 0;
    while (*text && maxChars)
    {
        unsigned int letter = ri.SEH_ReadCharFromString(&text, 0);
        if (letter == '^' && text && *text != '^' && *text >= '0' && *text <= '9')
        {
            if (ColorIndex(*text) == ColorIndex('7'))
                newColor = color;
            else
            {
                byte rgba[4];
                RB_LookupColor((byte)*text, rgba);
                newColor.array[2] = rgba[0];
                newColor.array[1] = rgba[1];
                newColor.array[0] = rgba[2];
                newColor.array[3] = color.array[3];
            }
            ++text;
            count += 2;
            continue;
        }
        if (letter == '\n')
        {
            y += font->pixelHeight * yScale;
            x = startX;
            continue;
        }
        if (letter == '\r')
        {
            x = startX;
            continue;
        }
        Glyph *glyph = R_GetCharacterGlyph(font, letter);
        xOffset = glyph->x0 * xScale;
        float yOffset = glyph->y0 * yScale;
        if (style == 3 || style == 6)
        {
            float offset = (float)((style != 3) + 1);
            RB_DrawStretchPic(material, offset + xOffset + x, yOffset + offset + y,
                glyph->pixelWidth * xScale, glyph->pixelHeight * yScale,
                glyph->s0, glyph->t0, glyph->s1, glyph->t1, black, GFX_PRIM_STATS_CODE);
        }
        float glyphX = xOffset + x;
        RB_DrawStretchPic(material, glyphX, yOffset + y,
            glyph->pixelWidth * xScale, glyph->pixelHeight * yScale,
            glyph->s0, glyph->t0, glyph->s1, glyph->t1, newColor.packed, GFX_PRIM_STATS_CODE);
        if (count == cursorPos)
            RB_DrawCursor(material, cursor, glyphX, y, font, xScale, yScale, newColor.packed);
        x += glyph->dx * xScale;
        ++count;
        --maxChars;
    }
    if (count == cursorPos)
        RB_DrawCursor(material, cursor, xOffset + x, y, font, xScale, yScale, newColor.packed);
}
#endif

void RB_DrawText(const char *text, Font_s *font, float x, float y, GfxColor color)
{
    RB_DrawTextWithCursor(text, 0x7fffffff, font, x, y, 1.0f, 1.0f, color, 0, -1, 0);
}

static void RB_DrawCharInSpace(const Material *material, const float *org,
    const float *width, const float *height, const Glyph *glyph, unsigned int color)
{
    RB_SetTessTechnique(material, 3, 31);
    RB_CheckOverflow(4, 6);
    unsigned short vertex = tess.vertexCount;
    int index = (unsigned short)tess.indexCount;
    tess.vertexCount += 4;
    tess.indexCount += 6;
    tess.indices[index] = (unsigned short)(vertex + 3);
    tess.indices[index + 1] = (unsigned short)vertex;
    tess.indices[index + 2] = (unsigned short)(vertex + 2);
    tess.indices[index + 3] = (unsigned short)(vertex + 2);
    tess.indices[index + 4] = (unsigned short)vertex;
    tess.indices[index + 5] = (unsigned short)(vertex + 1);
    unsigned int vertColor = color;
    RB_SetVertex3D(vertex, org[0], org[1], org[2], glyph->s0, glyph->t0, &vertColor);
    float z1 = org[2] + width[2];
    float y1 = width[1] + org[1];
    RB_SetVertex3D(vertex + 1, org[0] + width[0], y1, z1,
        glyph->s1, glyph->t0, &vertColor);
    float z2 = org[2] + width[2] + height[2];
    float y2 = org[1] + width[1] + height[1];
    RB_SetVertex3D(vertex + 2, org[0] + width[0] + height[0], y2, z2,
        glyph->s1, glyph->t1, &vertColor);
    float z3 = org[2] + height[2];
    RB_SetVertex3D(vertex + 3, org[0] + height[0], org[1] + height[1], z3,
        glyph->s0, glyph->t1, &vertColor);
}

#ifdef GFX_TOOLS
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *org,
    const float *xPixelStep, const float *yPixelStep, unsigned int color)
{
    const Material *material;
    unsigned int letter;
    Glyph *glyph;
    float start[3], pos[3], width[3], height[3];
#line 2884
    assert( text );
    assert( font );
    material = Material_FromHandle(font->material);

    assert( material );
    RB_SetMatricesForView(backEnd.viewParms);
    start[0] = org[0] - xPixelStep[0] * 0.5f; start[1] = org[1] - xPixelStep[1] * 0.5f; start[2] = org[2] - xPixelStep[2] * 0.5f;
    start[0] -= yPixelStep[0] * 0.5f; start[1] -= yPixelStep[1] * 0.5f; start[2] -= yPixelStep[2] * 0.5f;

    while (*text)
    {
        letter = ri.SEH_ReadCharFromString(&text, 0);

        assert( text );
        glyph = R_GetCharacterGlyph(font, letter);
        VectorMA(start, glyph->x0, xPixelStep, pos);
        VectorMA(pos, glyph->y0, yPixelStep, pos);
        VectorScale(xPixelStep, glyph->pixelWidth, width);
        VectorScale(yPixelStep, glyph->pixelHeight, height);
        RB_DrawCharInSpace(material, pos, width, height, glyph, color);
        VectorMA(start, glyph->dx, xPixelStep, start);
    }
}
#else
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *org,
    const float *xPixelStep, const float *yPixelStep, unsigned int color)
{
    const float *yStep = yPixelStep;
    const Material *material = font->material;
    RB_SetMatricesForView(backEnd.viewParms);
    float start[3];
    for (int axis = 0; axis < 3; ++axis)
        start[axis] = org[axis] - xPixelStep[axis] * 0.5f;
    for (int axis = 0; axis < 3; ++axis)
        start[axis] -= yStep[axis] * 0.5f;
    while (*text)
    {
        unsigned int letter = ri.SEH_ReadCharFromString(&text, 0);
        Glyph *glyph = R_GetCharacterGlyph(font, letter);
        float pos[3], width[3], height[3];
        VectorMA(start, glyph->x0, xPixelStep, pos);
        VectorMA(pos, glyph->y0, yStep, pos);
        VectorScale(xPixelStep, glyph->pixelWidth, width);
        VectorScale(yStep, glyph->pixelHeight, height);
        RB_DrawCharInSpace(material, pos, width, height, glyph, color);
        VectorMA(start, glyph->dx, xPixelStep, start);
    }
}
#endif

static void RB_DrawTextCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawText *cmd = (const GfxCmdDrawText *)execState->cmd;
    RB_DrawTextWithCursor(cmd->text, cmd->maxChars, cmd->font, cmd->x, cmd->y,
        cmd->xScale, cmd->yScale, cmd->color, cmd->style, cmd->cursorPos, cmd->cursor);
    RB_AdvanceCmd(execState);
}

static void RB_DrawTextInSpaceCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawTextInSpace *cmd = (const GfxCmdDrawTextInSpace *)execState->cmd;
    RB_DrawTextInSpace(cmd->text, cmd->font, cmd->org, cmd->xPixelStep, cmd->yPixelStep, cmd->color.packed);
    RB_AdvanceCmd(execState);
}

#ifdef GFX_TOOLS
static bool RB_IsGpuFinished()
{
    HRESULT hr;
    bool finished;
#line 2943
    assert( dx.flushGpuQuery );
    assert( dx.flushGpuQueryCount == 1 );
    hr = dx.flushGpuQuery->GetData(0, 0, D3DGETDATA_FLUSH);
    if (hr == D3DERR_DEVICELOST)
    {
        --dx.flushGpuQueryCount;
        return true;
    }
    if (hr < 0)
        do
        {
            g_disableRendering = 1;
            R_Error(ERR_FATAL, __FILE__ " (%i) " R_DX_STRING(dx.flushGpuQuery->GetData( 0, 0, (1 << 0) )) " failed: %s\n", __LINE__, R_ErrorDescription(hr));
        } while (alwaysfails);
    assertMsg( hr == S_OK || hr == S_FALSE, va("%$x", hr) );
    finished = hr != S_FALSE;
    if (finished)
        --dx.flushGpuQueryCount;
    return finished;
}
#else
RB_GPU_STATIC Bool RB_IsGpuFinished()
{
	HRESULT hr;

	hr = dx.flushGpuQuery->GetData( 0, 0, D3DGETDATA_FLUSH );
	if (hr == D3DERR_DEVICELOST)
		return true;
	return hr != S_FALSE;
}
#endif
RB_LOCAL void RB_FinishGpuFence()
{
    while (!RB_IsGpuFenceFinished())
        ;
}

RB_LOCAL void R_InsertGpuFence()
{
#line 2982
    assert( !dx.flushGpuQueryCount );

    assert( dx.flushGpuQuery );
    R_DX_CALL(dx.flushGpuQuery->Issue( D3DISSUE_END ));
    dx.flushGpuQueryIssued = 1;
#ifdef GFX_TOOLS
    ++dx.flushGpuQueryCount;
#endif
}

int RB_GpuSyncDelay()
{
	return dx.gpuSyncDelay;
}

RB_LOCAL void RB_AbandonGpuFence()
{
#line 3001
    assert( dx.flushGpuQuery );
    assert( dx.flushGpuQueryIssued );
    assert( dx.flushGpuQueryCount == 1 );
    dx.flushGpuQueryIssued = 0;
#ifdef GFX_TOOLS
    --dx.flushGpuQueryCount;
#endif
}

RB_LOCAL void RB_AdaptiveGpuSyncFinal()
{
    __int64 startTime;
    int waitedTime;
    if (RB_IsGpuFenceFinished())
    {
        dx.gpuSyncDelay = I_ClampNonNegative(dx.gpuSyncDelay - 20000) / 128 * 127;
        return;
    }
    startTime = RB_Rdtsc();
    while (!RB_IsGpuFenceFinished())
    {
        waitedTime = (int)(RB_Rdtsc() - startTime);
        if (waitedTime < 0)
        {
            RB_AbandonGpuFence();
            break;
        }
        Sleep(1);
    }
    waitedTime = (int)(RB_Rdtsc() - startTime);
    if (waitedTime >= 0)
        dx.gpuSyncDelay += waitedTime / 32;
}

RB_LOCAL int RB_IsGpuFenceFinished()
{
    if (!dx.flushGpuQueryIssued)
    {
#line 3044
        assert( !dx.flushGpuQueryCount );
        return true;
    }

    assert( dx.flushGpuQueryCount == 1 );
    if (!RB_IsGpuFinished())
        return false;
    dx.flushGpuQueryIssued = 0;

#line 3054
    assert( !dx.flushGpuQueryCount );
    return true;
}



// never called
void RB_FinishGpu()
{
	RB_FinishGpuFence();
	R_InsertGpuFence();
	RB_FinishGpuFence();
}

RB_LOCAL void RB_BeginBenchmarkGpu(LARGE_INTEGER *time)
{
    RB_FinishGpuFence();
    R_InsertGpuFence();
    RB_FinishGpuFence();
    QueryPerformanceCounter(time);
#line 3089
    assert( !dx.inScene );
    dx.inScene = 1;
    R_DX_CALL(dx.device->BeginScene());
}

RB_LOCAL void RB_EndBenchmarkGpu(LARGE_INTEGER *time)
{
#line 3097
    assert( dx.inScene );
    R_DX_CALL(dx.device->EndScene());
    dx.inScene = 0;
    RB_FinishGpuFence();
    R_InsertGpuFence();
    RB_FinishGpuFence();
    QueryPerformanceCounter(time);
}

// original name unknown
RB_LOCAL double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end)
{
	LARGE_INTEGER frequency;

	QueryPerformanceFrequency(&frequency);
	__int64 startTicks = start->QuadPart;
	__int64 endTicks = end->QuadPart;

	return (double)(endTicks - startTicks) / (double)frequency.QuadPart;
}

static float RB_BenchmarkRepeatedCalls(const Material *material, float width, float height, int iterationCount)
{
    LARGE_INTEGER start, end;
    int index;
#line 3121
    assert( material );
    assert( iterationCount > 0 );
    if (Material_IsDefault(material))
        return 0.0f;
    RB_BeginBenchmarkGpu(&start);
    for (index = 0; index < iterationCount; ++index)
        RB_DrawStretchPic(material, 0.0f, 0.0f, width, height, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff, GFX_PRIM_STATS_CODE);
    RB_EndSurface();
    RB_EndBenchmarkGpu(&end);
    return iterationCount / RB_BenchmarkSeconds(&start, &end);
}

RB_LOCAL float RB_TestFillPass2D(const Material *material) // original name unknown
{
    return RB_BenchmarkRepeatedCalls(material, (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight,
        r_testFill->current.integer) * 0.016666668f;
}
#ifdef GFX_TOOLS
static float RB_TestFillPass3D(const Material *material, int technique)
{
    vec3_t origin = {0.0f, 0.0f, 0.0f};
    vec3_t axis[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    D3DMATRIX view, projection;
    LARGE_INTEGER start, end;
    int count, index;
    unsigned int color;
    MatrixForViewer(view.m, origin, axis);
    InfinitePerspectiveMatrix(projection.m, 90.0f, 90.0f, 0.9f);
    RB_Set3D();
    RB_PushMatrixStack();
    MatrixIdentity44(RB_GetActiveWorldMatrix()->matrix[0].m);
    RB_ChangedWorldMatrix(1.0f);
    RB_SetViewMatrix(&view);
    RB_SetProjectionMatrix(&projection);
    backEnd.currentEntity = &backEnd.worldEntity;
    backEnd.currentEntityLighting = 0;
    RB_SetCodeConstantFromArgs(128 + 5, 1.0f, 1.0f, 1.0f, 1.0f);
    RB_SetCodeConstantFromArgs(128 + 3, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_SetCodeConstantFromArgs(128 + 11, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_BeginSurface(material, technique, 0);
    VectorAdd(origin, axis[0], origin);
    color = 0xffffffff;
    RB_SetVertex3D(0, origin[0] + axis[1][0] + axis[2][0], origin[1] + axis[1][1] + axis[2][1], origin[2] + axis[1][2] + axis[2][2], 0.0f, 0.0f, &color);
    RB_SetVertex3D(0, origin[0] - axis[1][0] + axis[2][0], origin[1] - axis[1][1] + axis[2][1], origin[2] - axis[1][2] + axis[2][2], 1.0f, 0.0f, &color);
    RB_SetVertex3D(0, origin[0] - axis[1][0] - axis[2][0], origin[1] - axis[1][1] - axis[2][1], origin[2] - axis[1][2] - axis[2][2], 1.0f, 1.0f, &color);
    RB_SetVertex3D(0, origin[0] + axis[1][0] - axis[2][0], origin[1] + axis[1][1] - axis[2][1], origin[2] + axis[1][2] - axis[2][2], 0.0f, 1.0f, &color);
    tess.vertexCount = 4;
    count = r_testFill->current.integer;
    for (index = 0; index < count; ++index)
    {
        tess.indices[tess.indexCount] = 3;
        tess.indices[tess.indexCount + 1] = 0;
        tess.indices[tess.indexCount + 2] = 2;
        tess.indices[tess.indexCount + 3] = 2;
        tess.indices[tess.indexCount + 4] = 0;
        tess.indices[tess.indexCount + 5] = 1;
        tess.indexCount += 6;
    }
    RB_BeginBenchmarkGpu(&start);
    RB_EndSurface();
    RB_EndBenchmarkGpu(&end);
    RB_PopMatrixStack();
    return (float)(count / RB_BenchmarkSeconds(&start, &end) / 60.0);
}
#else
static float RB_TestFillPass3D(const Material *material, int technique)
{
    vec3_t origin = {0.0f, 0.0f, 0.0f};
    vec3_t axis[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    D3DMATRIX view, projection;
    MatrixForViewer(view.m, origin, axis);
    InfinitePerspectiveMatrix(projection.m, 90.0f, 90.0f, 0.9f);
    RB_Set3D();
    RB_PushMatrixStack();
    MatrixIdentity44(backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m);
    RB_ChangedWorldMatrix(1.0f);
    RB_SetViewMatrix(&view);
    backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0] = projection;
    RB_ProjectionMatrixChanged();
    backEnd.currentEntity = &backEnd.worldEntity;
    backEnd.currentEntityLighting = 0;
    RB_SetCodeConstant(5, 1.0f, 1.0f, 1.0f, 1.0f);
    RB_SetCodeConstant(3, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_SetCodeConstant(11, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_BeginSurface(material, technique, 0);
    vec3_t center;
    for (int component = 0; component < 3; ++component)
        center[component] = origin[component] + axis[0][component];
    unsigned int color = 0xffffffff;
    RB_SetVertex3D(0, center[0] + (axis[1][0] + axis[2][0]),
        center[1] + (axis[1][1] + axis[2][1]), center[2] + (axis[1][2] + axis[2][2]), 0.0f, 0.0f, &color);
    RB_SetVertex3D(0, center[0] - axis[1][0] + axis[2][0],
        center[1] - axis[1][1] + axis[2][1], center[2] - axis[1][2] + axis[2][2], 1.0f, 0.0f, &color);
    RB_SetVertex3D(0, center[0] - axis[1][0] - axis[2][0],
        center[1] - axis[1][1] - axis[2][1], center[2] - axis[1][2] - axis[2][2], 1.0f, 1.0f, &color);
    RB_SetVertex3D(0, center[0] + axis[1][0] - axis[2][0],
        center[1] + axis[1][1] - axis[2][1], center[2] + axis[1][2] - axis[2][2], 0.0f, 1.0f, &color);
    tess.vertexCount = 4;
    int count = r_testFill->current.integer;
    for (int index = 0; index < count; ++index)
    {
        tess.indices[tess.indexCount] = 3;
        tess.indices[tess.indexCount + 1] = 0;
        tess.indices[tess.indexCount + 2] = 2;
        tess.indices[tess.indexCount + 3] = 2;
        tess.indices[tess.indexCount + 4] = 0;
        tess.indices[tess.indexCount + 5] = 1;
        tess.indexCount += 6;
    }
    LARGE_INTEGER start, end;
    RB_BeginBenchmarkGpu(&start);
    RB_EndSurface();
    RB_EndBenchmarkGpu(&end);
    RB_PopMatrixStack();
    return (float)(count / RB_BenchmarkSeconds(&start, &end) / 60.0);
}
#endif

#ifdef GFX_TOOLS
static void RB_TestFill() // original name unknown
{
    if (!r_testFillEnable->current.enabled)
    {
        ri.Printf(0, "Fill testing uses extra textures and materials, so it is usually unavailable.\n");
        ri.Printf(0, "You must set 'r_testFillEnable' to 1 and vid_restart to test fill rates.\n");
        return;
    }
    ri.Printf(0, "-----------------------------------------------\n");
    ri.Printf(0, "normal fill                 %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.normalFillMaterial));
    ri.Printf(0, "alpha blend fill            %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.alphaBlendFillMaterial));
    ri.Printf(0, "alpha test pass fill        %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.alphaTestPassFillMaterial));
    ri.Printf(0, "alpha test fail fill        %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.alphaTestFailFillMaterial));
    ri.Printf(0, "additive fill               %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.additiveFillMaterial));
    ri.Printf(0, "depth only fill             %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.depthOnlyFillMaterial));
    ri.Printf(0, "1-sided stencil keep fill   %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.stencilOneSideKeepFillMaterial));
    ri.Printf(0, "1-sided stencil reject fill %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.stencilOneSideRejectFillMaterial));
    if (dx.stencilTwoSided)
    {
        ri.Printf(0, "2-sided stencil keep fill   %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.stencilTwoSideKeepFillMaterial));
        ri.Printf(0, "2-sided stencil reject fill %4.1f overdraw @ 60Hz\n", RB_TestFillPass2D(rgp.stencilTwoSideRejectFillMaterial));
    }
    ri.Printf(0, "phong point bump fill       %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpFillMaterial, 18));
    ri.Printf(0, "phong point bump+spec fill  %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpSpecFillMaterial, 18));
    ri.Printf(0, "phong dir bump fill         %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpFillMaterial, 9));
    ri.Printf(0, "phong dir bump+spec fill    %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpSpecFillMaterial, 9));
    ri.Printf(0, "-----------------------------------------------\n");
}
#else
static void RB_TestFill() // original name unknown
{
    if (!r_testFillEnable->current.enabled)
    {
        ri.Printf(0, "Fill testing uses extra textures and materials, so it is usually unavailable.\n");
        ri.Printf(0, "You must set 'r_testFillEnable' to 1 and vid_restart to test fill rates.\n");
        return;
    }
    ri.Printf(0, "-----------------------------------------------\n");
    ri.Printf(0, "normal fill                 %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.normalFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "alpha blend fill            %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.alphaBlendFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "alpha test pass fill        %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.alphaTestPassFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "alpha test fail fill        %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.alphaTestFailFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "additive fill               %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.additiveFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "depth only fill             %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.depthOnlyFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "1-sided stencil keep fill   %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.stencilOneSideKeepFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    ri.Printf(0, "1-sided stencil reject fill %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.stencilOneSideRejectFillMaterial,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    if (dx.stencilTwoSided)
    {
        ri.Printf(0, "2-sided stencil keep fill   %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.stencilTwoSideKeepFillMaterial,
            (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
        ri.Printf(0, "2-sided stencil reject fill %4.1f overdraw @ 60Hz\n", RB_BenchmarkRepeatedCalls(rgp.stencilTwoSideRejectFillMaterial,
            (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, r_testFill->current.integer) * 0.016666668f);
    }
    ri.Printf(0, "phong point bump fill       %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpFillMaterial, 18));
    ri.Printf(0, "phong point bump+spec fill  %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpSpecFillMaterial, 18));
    ri.Printf(0, "phong dir bump fill         %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpFillMaterial, 9));
    ri.Printf(0, "phong dir bump+spec fill    %4.1f overdraw @ 60Hz\n", (double)RB_TestFillPass3D(rgp.phongBumpSpecFillMaterial, 9));
    ri.Printf(0, "-----------------------------------------------\n");
}
#endif

RB_LOCAL float RB_TestTransformStatic() // original name unknown
{
    return 0.0f;
}

float RB_TestTransformSkinned() // original name unknown
{
    return 0.0f;
}

RB_LOCAL float RB_TestTransformDynamic(const Material *material) // original name unknown
{
    float rate = RB_BenchmarkRepeatedCalls(material, 0.0f, 0.0f, 1362);
    return rate / 60.0f;
}

static void RB_TestTransform() // original name unknown
{
    float staticRate = RB_TestTransformStatic();
    float skinnedRate = RB_TestTransformSkinned();
    float dynamicRate = RB_TestTransformDynamic(rgp.whiteMaterial);
    ri.Printf(0, "-----------------------------------------------\n");
    ri.Printf(0, "static vertex data    %8.0f verts/sec @ 60Hz\n", staticRate * 4.0f);
    ri.Printf(0, "static vertex data    %8.0f tris/sec @ 60Hz\n", staticRate * 2.0f);
    ri.Printf(0, "skinned vertex data   %8.0f verts/sec @ 60Hz\n", skinnedRate * 4.0f);
    ri.Printf(0, "skinned vertex data   %8.0f tris/sec @ 60Hz\n", skinnedRate * 2.0f);
    ri.Printf(0, "dynamic vertex data   %8.0f verts/sec @ 60Hz\n", dynamicRate * 4.0f);
    ri.Printf(0, "dynamic vertex data   %8.0f tris/sec @ 60Hz\n", dynamicRate * 2.0f);
    ri.Printf(0, "-----------------------------------------------\n");
}

// original name unknown
RB_LOCAL void RB_BeginScene()
{
    if (dx.gpuSync == 1)
    {
        RB_FinishGpuFence();
        R_InsertGpuFence();
    }
#line 3424
    assert( dx.device );
    assert( !dx.inScene );
    dx.inScene = 1;
    R_DX_CALL(dx.device->BeginScene());
    backEnd.frameCount++;
}

void RB_EndFrame()
{
#ifndef GFX_TOOLS
    RB_LogPrint("***************** RB_SwapBuffers *****************\n\n\n");
    InterlockedExchange(&dx.frameData, (LONG)backEndData);
#endif
    HRESULT result;
#line 3463
    assertInt( dx.targetWindowIndex >= 0 && dx.targetWindowIndex < dx.windowCount, dx.targetWindowIndex );
    result = dx.windows[dx.targetWindowIndex].swapChain->Present(0, 0, 0, 0, 0);
    if (result < 0)
    {
        if (result != D3DERR_DEVICELOST)
            R_Error(ERR_FATAL, "Direct3DDevice9::Present failed: %s\n", R_ErrorDescription(result));
        dx.deviceLost = 1;
#ifndef GFX_TOOLS
        R_FlushStaticModelCache();
#endif
    }
    dx.dynamicIndexBuffer->used = 0;
    backEnd.projection2D = 0;
#ifndef GFX_TOOLS
    RB_UpdateLogging();
    if (r_gamma->modified || r_ignoreHwGamma->modified)
    {
        ri.Dvar_ClearModified(r_gamma);
        ri.Dvar_ClearModified(r_ignoreHwGamma);
        if (!r_ignoreHwGamma->current.enabled && vidConfig.deviceSupportsGamma)
            R_SetColorMappings();
    }
#endif
}

// original name unknown
RB_LOCAL void RB_UpdateOutdoorFeather()
{
    float feather = r_outdoorFeather->current.value;
    RB_SetCodeConstantFromArgs(128 + 50, feather, feather, feather, feather);
}


RB_LOCAL void RB_UpdateBackEndDvarOptions()
{
    if (r_textureMode->modified)
    {
        ri.Dvar_ClearModified(r_textureMode);
        RB_DecideDefaultSamplerState();
    }
    if (r_anisotropy->modified)
    {
        ri.Dvar_ClearModified(r_anisotropy);
        RB_SetAnisotropy();
    }
    if (r_cosinePowerMapShift->modified)
    {
        ri.Dvar_ClearModified(r_cosinePowerMapShift);
        Image_RebuildCosinePowerMap(r_cosinePowerMapShift->current.value);
    }
    if (r_outdoorFeather->modified)
    {
        ri.Dvar_ClearModified(r_outdoorFeather);
        RB_UpdateOutdoorFeather();
    }
    if (r_aaAlpha->modified)
    {
        ri.Dvar_ClearModified(r_aaAlpha);
        if (dx.hasTransparencyMsaa)
            RB_SetAlphaAntiAliasingState(dxState.activeStateBits[0]);
    }
}

#ifdef GFX_TOOLS
void RB_ExecuteRenderCommands(const void *data)
{
    GfxRenderCommandExecState execState;
    const GfxCmdHeader *header;
    HRESULT hr;
    Bool touchImages;
    backEndData = 0;
    if (g_disableRendering)
        return;
    if (!dx.deviceLost)
    {
        hr = dx.device->TestCooperativeLevel();
        if (hr == D3DERR_DEVICELOST || hr == D3DERR_DEVICENOTRESET)
            dx.deviceLost = 1;
    }
    touchImages = dx.deviceLost;
    if (dx.deviceLost)
    {
        if (!R_RecoverLostDevice())
            return;
#line 3673
        sanity( !dx.deviceLost );
    }
    backEndData = (GfxBackEndData *)data;
    RB_UpdateBackEndDvarOptions();
    RB_BeginScene();
    if (touchImages)
        RB_TouchAllImages();
    if (!r_skipBackEnd->current.enabled)
    {

#line 3694
        assert( !tess.indexCount );
        assert( !tess.optimizedIndexCount );
        execState.cmd = backEndData->commands.cmds;
        execState.stackPos = 0;
        for (;;)
        {

#line 3705
            assert( (reinterpret_cast< int >( execState.cmd ) & 3) == 0 );
            header = (const GfxCmdHeader *)execState.cmd;
            if (!header->id)
                break;

            assertInt( header->id >= 0 && header->id < ARRAY_COUNT( RB_RenderCommandTable ), header->id );
            assertInt( RB_RenderCommandTable[header->id], header->id );
            RB_RenderCommandTable[header->id](&execState);
        }
    }
    else
    {
        if (backEnd.viewportIsDirty)
            RB_UpdateViewport();

#line 3723
        R_DX_CALL(dx.device->Clear( 0, 0, 0x00000001l, 0, 0, 0 ));
    }
    RB_EndTessSurface();
    if (backEnd.viewParms && developer->current.integer)
        RB_DrawDebug(backEnd.viewParms);

#line 3738
    assert( dx.device );
    assert( dx.inScene );
    RB_SetIndices(0);
    RB_ClearAllStreamSources();
    R_DX_CALL(dx.device->EndScene());
    dx.inScene = 0;
    if (r_testFill->current.integer > 0)
    {
        RB_TestFill();
        ri.Dvar_SetInt(r_testFill, 0);
    }
    if (r_testTransform->current.integer > 0)
    {
        RB_TestTransform();
        ri.Dvar_SetInt(r_testTransform, 0);
    }
    if (dx.gpuSync == 3)
    {
        RB_AdaptiveGpuSyncFinal();
        R_InsertGpuFence();
        return;
    }
    dx.gpuSyncDelay = 0;
    if (dx.gpuSync == 2)
    {
        RB_FinishGpuFence();
        R_InsertGpuFence();
    }
}
#else
void RB_ExecuteRenderCommands(const void *data)
{
    int disabled = g_disableRendering;
    backEndData = 0;
    if (disabled)
        return;
    if (!dx.deviceLost)
    {
        HRESULT result = dx.device->TestCooperativeLevel();
        if (result == D3DERR_DEVICELOST || result == D3DERR_DEVICENOTRESET)
            dx.deviceLost = 1;
    }
    Bool touchImages = dx.deviceLost;
    if (dx.deviceLost && !R_RecoverLostDevice())
        return;
    backEndData = (GfxBackEndData *)data;
    RB_UpdateBackEndDvarOptions();
    RB_BeginScene();
    if (touchImages)
        RB_TouchAllImages();
    if (!r_skipBackEnd->current.enabled)
    {
        GfxRenderCommandExecState state;
        state.cmd = backEndData->commands.cmds;
        state.stackPos = 0;
        while (((const GfxCmdHeader *)state.cmd)->id)
            RB_RenderCommandTable[((const GfxCmdHeader *)state.cmd)->id](&state);
    }
    else
    {
        if (backEnd.viewportIsDirty)
            RB_UpdateViewport();

        R_DX_CALL(dx.device->Clear( 0, 0, D3DCLEAR_TARGET, 0, 0, 0 ));
    }
    RB_EndTessSurface();
    if (backEnd.viewParms && developer->current.integer)
        RB_DrawDebug(backEnd.viewParms);
    if (dxState.indexBuffer)
        RB_ChangeIndices(0);
    RB_ClearAllStreamSources();
    R_DX_CALL(dx.device->EndScene());
    dx.inScene = 0;
    if (r_testFill->current.integer > 0)
    {
        RB_TestFill();
        ri.Dvar_SetInt(r_testFill, 0);
    }
    if (r_testTransform->current.integer > 0)
    {
        RB_TestTransform();
        ri.Dvar_SetInt(r_testTransform, 0);
    }
    if (dx.gpuSync == 3)
    {
        RB_AdaptiveGpuSyncFinal();
        R_InsertGpuFence();
        return;
    }
    dx.gpuSyncDelay = 0;
    if (dx.gpuSync == 2)
    {
        RB_FinishGpuFence();
        R_InsertGpuFence();
    }
}
#endif
#include <setjmp.h>

#ifndef GFX_TOOLS
void RB_RenderCommandFrame(const void *data)
{
    RB_ExecuteRenderCommands(data);
    ri.Sys_RenderCompleted();
    RB_EndFrame();
}
void RB_RenderThread()
{
    static const void *s_renderThreadData;
    while (setjmp(*(jmp_buf *)ri.Sys_GetValue(2)))
    {
        if (s_renderThreadData)
            ri.Error(ERR_FATAL, "Error in renderer");
    }
    for (;;)
    {
        ri.Sys_WaitBackendEvent();
        if (ri.Sys_FinishRenderer())
        {
            s_renderThreadData = (const void *)ri.Sys_RendererSleep();
            if (s_renderThreadData)
                RB_RenderCommandFrame(s_renderThreadData);
            ri.Sys_StopRenderer();
        }
        if (!s_renderThreadData)
        {
            s_renderThreadData = (const void *)ri.Sys_RendererSleep();
            if (!s_renderThreadData)
                continue;
            RB_RenderCommandFrame(s_renderThreadData);
        }
        s_renderThreadData = 0;
    }
}
#endif

void RB_InitBackendGlobalStructs()
{
    memset(&backEnd, 0, sizeof(backEnd));
    backEnd.worldEntity.reType = RT_BRUSHMODEL;
    backEnd.resolvedPostSunTarget = R_RENDERTARGET_NONE;
    backEnd.resolvedSceneTarget = R_RENDERTARGET_NONE;
    RB_InitSceneViewport();
}

void RB_RegisterBackendAssets()
{
	backEnd.debugFont = R_RegisterFont("fonts/smalldevfont", 1);
}

// original name unknown
void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w)
{
#line 3980
    assert( RB_IsStateChangeSafe() );
    assertInt( constant > CONST_SRC_FIRST_FROM_CODE && constant < CONST_SRC_FIRST_MATRIX, constant );
    float *dest = backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE];
    dest[0] = x;
    dest[1] = y;
    dest[2] = z;
    dest[3] = w;
}
#ifndef GFX_TOOLS
int marker_rb_backend;
#endif
