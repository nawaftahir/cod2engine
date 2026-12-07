// Backend frame driver: GPU fence sync and benchmarking.
#include "r_local.h"
#include "rb_backend.h"
#include "rb_tess.h"
#include <dxerr9.h>
#include "r_tess_dispatch.h"
#include "r_entity.h"
#include "r_sun_state.h"
#if GFX_VERSION >= 13
#define RB_GPU_STATIC
#else
#define RB_GPU_STATIC static
#endif

// Retail: seven surface implementations and the raw-geometry null entry.
GfxTessSurfaceFunction const rb_tessTable[SF_NUM_SURFACE_TYPES] =
{
    RB_TessBad, RB_TessPoly, RB_TessBackEndEntity, RB_TessXModelSkinned,
    RB_TessXModelRigid, RB_TessStaticModelCached, RB_TessTriangles, 0
};

// 2D state, stretch quads and tess overflow.
extern const float identityMatrix44[4][4];
void RB_EndSurface();
void RB_BeginSurface(const Material *material, int technique, int lightmap);
void RB_SetVertex2D(int index, float x, float y, float s, float t, unsigned int color);

/* Header-style inline helpers. Retail keeps their out-of-line copies at the head of this
   object (Retail 1002ddc0/10, 1002de70/26, 1002ded0/62, 1002df10/40); names unconfirmed. */
inline int RB_ClampNonNegative(int value)
{
    return value & ~(value >> 31);
}




/* Uncalled retail head copies, names unconfirmed: Retail 1002ddf0/19 vec2 scale,
   1002de10/35 RGBA->BGRA swap, 1002de40/25 byte pack, 1002de90/34 and 1002dec0/12 code const. */







/* Uncalled retail copies, names unconfirmed: Retail 1002dfd0/6 feedback image set,
   1002dfe0/18 index buffer change. */

void RB_ChangeIndices(IDirect3DIndexBuffer9 *ib);








// Retail 106d3194, distinct from frontEndDataOut at 101da9c8.
struct GfxBackEndData;
GfxBackEndData *backEndData;
#include "universal/com_math.h"

#include "rb_commands.h"

/* Header-style command walkers; retail keeps out-of-line copies at 1002e000/1002e010.
   Names unconfirmed. */



void RB_SetViewport(const GfxViewport *viewport);
void R_QuantizeCachedColor(const float *color, byte *out);



#pragma warning(disable: 4035)
static __forceinline __int64 RB_Rdtsc();
RB_GPU_STATIC Bool RB_IsGpuFinished();
int RB_IsGpuFenceFinished();
void RB_FinishGpuFence();
void R_InsertGpuFence();
void RB_GpuWaited(int ticks);
void RB_AdaptiveGpuSyncWait();
void RB_AdaptiveGpuSyncTarget();
void RB_AbandonGpuFence();
void RB_AdaptiveGpuSyncFinal();
void RB_BeginBenchmarkGpu(LARGE_INTEGER *time);
void RB_EndBenchmarkGpu(LARGE_INTEGER *time);
void RB_BeginScene();
void RB_SetFrustumConstants();

extern const dvar_t *r_glow;
extern const dvar_t *r_fullbright;
extern const dvar_t *r_showFbColorDebug;
extern const dvar_t *r_blur;

void RB_InitSceneViewport();
void RB_InitBackendGlobalStructs();
static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color);
void RB_UpdateColor(const float *color_allies, const float *color_axis);

typedef unsigned int GfxColor;

struct GfxVertex
{
	float xyzw[4];
	float normal[3];
	GfxColor color;
	float texCoord[2];
	float binormal[3];
	float tangent[3];
};

struct GfxVertexDx7
{
	float xyz[3];
	float normal[3];
	GfxColor color;
	float texCoord[2];
};

// Backend command handlers.
void RB_EndSurface();
void RB_SetRenderTarget(GfxRenderTargetId target);
void RB_UpdateViewportConstants();

// Backend 2D commands.
void RB_DrawStretchPic(const Material *material, float x, float y, float w, float h,
    float s0, float t0, float s1, float t1, unsigned int color);
void RB_Set2D();
void RB_BeginSurface(const Material *material, int technique, int lightmap);
void RB_TessOverflow();

// Backend view setup.
void MatrixIdentity44(float matrix[4][4]);
void RB_ChangedWorldMatrix(float scale);
void RB_SetMatricesForView(const GfxViewParms *viewParms);

// Backend image residency command.
void RB_TouchAllImages();

// Backend screen copy, shadow blur and saved-screen commands.
static __forceinline __int64 RB_Rdtsc();
void RB_SetFrustumConstants();
RB_GPU_STATIC Bool RB_IsGpuFinished();
void RB_FinishGpuFence();
void R_InsertGpuFence();
void RB_GpuWaited(int ticks);
void RB_AdaptiveGpuSyncWait();
void RB_AdaptiveGpuSyncTarget();
void RB_AbandonGpuFence();
void RB_AdaptiveGpuSyncFinal();
int RB_IsGpuFenceFinished();
void RB_BeginBenchmarkGpu(LARGE_INTEGER *time);
void RB_EndBenchmarkGpu(LARGE_INTEGER *time);
void RB_BeginScene();
unsigned char RB_NeedsSceneCopy(float blurRadius);
static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color);
void RB_UpdateColor(const float *color_allies, const float *color_axis);
void RB_InitBackendGlobalStructs();
void RB_SetVertex2D(int index, float x, float y, float s, float t, GfxColor color);
void RB_SetVertex3D(int index, float x, float y, float z,
    float s, float t, const GfxColor *color);
void RB_SetVertex4D(int index, float x, float y, float z, float w,
    float s, float t, const GfxColor *color);
void RB_SetLitVertex4D(int index, float x, float y, float z, float w,
    float nx, float ny, float nz, float s, float t, const GfxColor *color);
void RB_WritePointVertex(int vertIndex, const float *xyz, GfxColor color);
double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end);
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
void RB_Set3D();
static void RB_BeginViewCmd(GfxRenderCommandExecState *state);
static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *state);
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows,
    const byte *data);
static void RB_StretchRawCmd(GfxRenderCommandExecState *state);












































#include "r_permanent.h"
#include <math.h>
extern const dvar_t *sc_blur;
extern const dvar_t *r_distortion;
IDirect3DSurface9 *Image_GetSurface(GfxImage *image);

typedef char screenCopyStateLayoutCheck[(offsetof(r_global_permanent_t, savedScreenTime) == 0x10e0
    && offsetof(r_global_permanent_t, shadowCookieBlurMaterial) == 0x1054
    && offsetof(r_global_permanent_t, shellShockMaterial) == 0x10d0) ? 1 : -1];

// Backend point geometry.
void RB_ProjectionMatrixChanged();
void RB_SetViewMatrix(const D3DMATRIX *matrix);

// Backend line geometry.
struct GfxLineMaterialStateView
{
    byte prefix[0x2c];
    unsigned int stateBits[2];
};
typedef char lineMaterialStateLayoutCheck[(offsetof(GfxLineMaterialStateView, stateBits) + sizeof(unsigned int) == 0x30) ? 1 : -1];

// Backend presentation.
extern const dvar_t *r_gamma;
extern const dvar_t *r_ignoreHwGamma;
void R_FlushStaticModelCache();
void RB_UpdateLogging();
void R_SetColorMappings();

typedef char framePresentationLayoutCheck[(offsetof(r_backEndGlobals_t, projection2D) == 0x4bd
    && offsetof(DxGlobals, dynamicIndexBuffer) == (GFX_VERSION >= 13 ? 0x2d98 : 0x2d8c)
    && offsetof(vidConfig_t, deviceSupportsGamma) == 0x28) ? 1 : -1];

// Retail PC backend dvar updates, 10033c50/207.
extern const dvar_t *r_textureMode;
extern const dvar_t *r_anisotropy;
extern const dvar_t *r_cosinePowerMapShift;
extern const dvar_t *r_outdoorFeather;
extern const dvar_t *r_aaAlpha;
void RB_DecideDefaultSamplerState();
void RB_SetAnisotropy();
void RB_SetAlphaAntiAliasingState(int stateBits0);
void Image_RebuildCosinePowerMap(float shift);

typedef char backendDvarFieldsCheck[(offsetof(r_backEndGlobals_t, codeConsts) + 50 * 16 == 0x320
    && offsetof(DxGlobals, hasTransparencyMsaa) == (GFX_VERSION >= 13 ? 0x2d8a : 0x2d7e)
    && offsetof(DxState, activeStateBits) == 0x2008) ? 1 : -1];

// Retail PC text drawing, 10032370..10032c92.

static void RB_CopyBackBufferToSurface(GfxImage *image);
static void RB_ApplyEarlyPostEffectsCmd(GfxRenderCommandExecState *state);
static void RB_SaveScreenCmd(GfxRenderCommandExecState *state);
static void RB_BlurShadowPass(float minCoord, float maxCoord);
static void RB_BlurShadowCookieCmd(GfxRenderCommandExecState *state);
static void RB_BlendSavedScreenCmd(GfxRenderCommandExecState *state);
static void RB_StencilPlanesCmd(GfxRenderCommandExecState *state);
static void RB_DrawTriangles(const Material *material, int technique, short indexCount,
    const unsigned short *indices, short vertexCount, const float (*xyzw)[4],
    const float (*normals)[3], const GfxColor *colors, const float (*texCoords)[2]);
static void RB_DrawTrianglesCmd(GfxRenderCommandExecState *state);
static void RB_DrawPoints2D(const GfxCmdDrawPoints *cmd);
static void RB_DrawPoints3D(const GfxCmdDrawPoints *cmd);
static void RB_DrawPointsCmd(GfxRenderCommandExecState *state);
static void RB_DrawLines2D(int count, const GfxPointVertex *verts);
void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest);
static void RB_DrawLinesCmd(GfxRenderCommandExecState *state);
void RB_EndFrame();
void RB_UpdateBackEndDvarOptions();



















#include "r_font.h"
union GfxColorArg
{
    GfxColor packed;
    unsigned char array[4];
};
struct GfxCmdDrawText
{
    GfxCmdHeader header;
    float x, y;
    Font_s *font;
    float xScale, yScale;
    GfxColorArg color;
    int style, cursorPos;
    char cursor;
    int maxChars;
    char text[3];
};
struct GfxCmdDrawTextInSpace
{
    GfxCmdHeader header;
    float org[3];
    Font_s *font;
    float xPixelStep[3], yPixelStep[3];
    unsigned int color;
    char text[4];
};
typedef char commandTextLayoutCheck[(sizeof(Glyph) == 24 && sizeof(Font_s) == 20
    && offsetof(Glyph, s0) == 8 && offsetof(Font_s, material) == 12
    && offsetof(GfxCmdDrawText, color) == 24 && offsetof(GfxCmdDrawText, maxChars) == 40
    && offsetof(GfxCmdDrawText, text) == 44
    && offsetof(GfxCmdDrawTextInSpace, font) == 16
    && offsetof(GfxCmdDrawTextInSpace, color) == 44
    && offsetof(GfxCmdDrawTextInSpace, text) == 48) ? 1 : -1];









// Backend sprite command.
void RB_TessEntity(const GfxEntity *ent);


// Backend draw-surface dispatch.
struct GfxDrawSurf
{
    unsigned int sort;
    const surfaceType_t *surface;
};
struct GfxDrawMaterialView
{
    byte beforeState[0x2c];
    unsigned int stateBits[2];
    unsigned short textureCount, constantCount;
    struct TechniqueSet { const char *name; const void *techniques[34]; } *techniqueSet;
};
typedef char drawMaterialLayoutCheck[(offsetof(GfxDrawMaterialView, techniqueSet) == 0x38
    && sizeof(GfxDrawSurf) == 8) ? 1 : -1];
enum GfxFogOffset { FOG_OFFSET_NONE, FOG_OFFSET_LINEAR, FOG_OFFSET_EXP, FOG_OFFSET_COUNT };
GfxFogOffset RB_FogOffset();
extern const dvar_t *r_depthPrepassModels, *r_drawDecals;
void RB_PushMatrixStack();
void RB_PopMatrixStack();
void RB_SetDepthRange(float nearValue, float farValue);
void RB_SetDepthHackNearClip(float nearClip);
void RB_ProjectionMatrixChanged();
void RB_UpdateViewport();
void MatrixSet44(float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale);





// Backend sun commands.
struct GfxCmdSunView { GfxCmdHeader header; int viewIndex; };
void RB_DrawSun(int viewIndex);
void RB_DrawSunQuerySprite(SunFlareDynamic *flare);
void RB_DrawSunSpriteForView(SunFlareDynamic *flare);
extern const dvar_t *r_drawSun;
void RB_DrawSunPostEffects(int viewIndex);



// Backend late-post effects.
extern const dvar_t *r_glowRadius[2], *r_glowSkyBleedIntensity[2], *r_glowBloomIntensity[2];
extern const dvar_t *r_glowBloomCutoff, *r_glowBloomDesaturation, *r_showFloatZDebug, *sc_showDebug;
void RB_GlowFilterImage(float radius[2]);
void RB_GaussianFilterImage(float radius, GfxRenderTargetId target);
struct GfxPostWorldView { byte beforeSky[0x20]; GfxImage *skyImage; };















struct GfxCmdLatePost { GfxCmdHeader header; float blurRadius; };


// Complete retail command dispatch.
typedef void (*GfxRenderCommandFunction)(GfxRenderCommandExecState *state);
extern GfxRenderCommandFunction const RB_RenderCommandTable[34];
inline void RB_EndTessSurface();
inline void RB_SetTessTechnique(const Material *material, int techType, int lmapIndex);
inline void RB_SetTessDeclType(int declType);
void RB_Vec2Scale(const float *v, float s, float *out);
void RB_SwapColorBytes(const unsigned char *in, unsigned char *out);
unsigned int RB_PackColorBytes(unsigned char r, unsigned char g, unsigned char b, unsigned char a);
void RB_SetCodeConstantVec4(int constant, const float *value);
float *RB_GetCodeConstant(int constant);
void RB_TessOverflow();
void RB_CheckOverflow(int vertexCount, int indexCount);
void RB_SetFeedbackImage(GfxImage *image);
void RB_SetIndices(IDirect3DIndexBuffer9 *ib);
void RB_Set2D();
void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height, float s0, float t0, float s1, float t1, unsigned int color);
void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1, unsigned int color);
void RB_FullScreenColoredFilter(const Material *material, unsigned int color);
void RB_FullScreenFilter(const Material *material);
void RB_SetGammaRamp(const GfxGammaRamp *gammaTable);
inline const GfxCmdHeader *RB_NextCmdHeader(const GfxCmdHeader *header);
inline void RB_AdvanceCmd(GfxRenderCommandExecState *state);
void RB_ClearScreen(byte whichToClear, const float *color, float depth, byte stencil);
void RB_ClearScreenCmd(GfxRenderCommandExecState *execState);
static __forceinline __int64 RB_Rdtsc();
void RB_SetVertex2D(int index, float x, float y, float s, float t, GfxColor color);
void RB_SetVertex3D(int index, float x, float y, float z, float s, float t, const GfxColor *color);
void RB_SetVertex4D(int index, float x, float y, float z, float w, float s, float t, const GfxColor *color);
void RB_SetLitVertex4D(int index, float x, float y, float z, float w, float nx, float ny, float nz, float s, float t, const GfxColor *color);
void RB_WritePointVertex(int vertIndex, const float *xyz, GfxColor color);
static void RB_GotoCmd(GfxRenderCommandExecState *state);
static void RB_CallCmd(GfxRenderCommandExecState *state);
static void RB_ReturnCmd(GfxRenderCommandExecState *state);
static void RB_StretchPicRotateCmd(GfxRenderCommandExecState *state);
static void RB_DrawQuadPicCmd(GfxRenderCommandExecState *state);
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows, const byte *data);
static void RB_StretchRawCmd(GfxRenderCommandExecState *state);
static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *state);
static void RB_SetClipPlanesCmd(GfxRenderCommandExecState *state);
void RB_Set3D();
unsigned char RB_NeedsSceneCopy(float blurRadius);
static void RB_SetMaterialColorCmd(GfxRenderCommandExecState *state);
static void RB_SetRenderTargetCmd(GfxRenderCommandExecState *state);
static void RB_SetViewportCmd(GfxRenderCommandExecState *state);
static void RB_StretchPicCmd(GfxRenderCommandExecState *state);
static void RB_DrawFullScreenColoredQuadCmd(GfxRenderCommandExecState *state);
static void RB_SetLightPropertiesCmd(GfxRenderCommandExecState *state);
static void RB_SetStencilRefValueCmd(GfxRenderCommandExecState *state);
void RB_SetFrustumConstants();
static void RB_BeginViewCmd(GfxRenderCommandExecState *state);
static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *state);
static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color);
void RB_UpdateColor(const float *color_allies, const float *color_axis);
RB_GPU_STATIC Bool RB_IsGpuFinished();
void RB_FinishGpuFence();
void R_InsertGpuFence();
void RB_GpuWaited(int ticks);
void RB_AdaptiveGpuSyncWait();
void RB_AdaptiveGpuSyncTarget();
void RB_AbandonGpuFence();
void RB_AdaptiveGpuSyncFinal();
int RB_IsGpuFenceFinished();
void RB_FinishGpu();
void RB_BeginBenchmarkGpu(LARGE_INTEGER *time);
void RB_EndBenchmarkGpu(LARGE_INTEGER *time);
double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end);
void RB_BeginScene();
static void RB_CopyBackBufferToSurface(GfxImage *image);
static void RB_ApplyEarlyPostEffectsCmd(GfxRenderCommandExecState *state);
static void RB_SaveScreenCmd(GfxRenderCommandExecState *state);
static void RB_BlurShadowPass(float minCoord, float maxCoord);
static void RB_BlurShadowCookieCmd(GfxRenderCommandExecState *state);
static void RB_StencilPlanesCmd(GfxRenderCommandExecState *state);
static void RB_DrawTriangles(const Material *material, int technique, short indexCount, const unsigned short *indices, short vertexCount, const float (*xyzw)[4], const float (*normals)[3], const GfxColor *colors, const float (*texCoords)[2]);
static void RB_BlendSavedScreenCmd(GfxRenderCommandExecState *state);
static void RB_DrawPoints2D(const GfxCmdDrawPoints *cmd);
static void RB_DrawPoints3D(const GfxCmdDrawPoints *cmd);
static void RB_DrawPointsCmd(GfxRenderCommandExecState *state);
static void RB_DrawLines2D(int count, const GfxPointVertex *verts);
void RB_SetLineMaterialDepthBits(GfxLineMaterialStateView *material, unsigned int bits);
void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest);
static void RB_DrawLinesCmd(GfxRenderCommandExecState *state);
static void RB_DrawTrianglesCmd(GfxRenderCommandExecState *state);
void RB_EndFrame();
void RB_UpdateOutdoorFeather();
void RB_UpdateBackEndDvarOptions();
void RB_LookupColor(byte c, byte *color);
void RB_DrawChar(const Material *material, float x, float y, float w, float h, const Glyph *glyph, unsigned int color);
static void RB_DrawCursor(const Material *material, char cursor, float x, float y, Font_s *font, float xScale, float yScale, GfxColor color);
static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, GfxColorArg color, int style, int cursorPos, char cursor);
static void RB_DrawTextCmd(GfxRenderCommandExecState *execState);
static void RB_DrawCharInSpace(const Material *material, const float *org, const float *width, const float *height, const Glyph *glyph, GfxColor color);
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *org, const float *xPixelStep, const float *yPixelStep, GfxColor color);
static void RB_DrawTextInSpaceCmd(GfxRenderCommandExecState *execState);
static void RB_DrawSpriteCmd(GfxRenderCommandExecState *state);
static void RB_SetMaterialTime(float time);
static int RB_DrawSurfTechnique(int technique, int lightmap, int entityIndex);
static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int count, int technique, int order);
static void RB_DrawSurfsCmd(GfxRenderCommandExecState *state);
static void RB_DrawSunCmd(GfxRenderCommandExecState *state);
static void RB_DrawSunPostEffectsCmd(GfxRenderCommandExecState *state);
static void RB_DrawResolvedChannelDebug();
static void RB_DrawFrameColorDebug();
static void RB_ShowFloatZDebug();
static void RB_ShowShadowsDebug();
static void RB_ApplyGlowEffectPass(int index, GfxImage *image);
static void RB_ApplyGlowEffect();
static int RB_GetGlowRadii(float radius[2]);
static void RB_CalcGlowEffect();
static void RB_BlurScreen(float radius);
#if GFX_VERSION >= 13
// 1.3 inlines this into RB_ApplyLatePostEffectsCmd and keeps a copy (Retail 10030d20, 1003102c)
__forceinline void RB_DrawDebugPostEffects();
#else
static void RB_DrawDebugPostEffects();
#endif
unsigned char RB_UsingBlur(float blurRadius);
unsigned char RB_NeedsGlow();
float RB_GetBlurRadius(float blurRadius);
static void RB_ApplyLatePostEffects(float blurRadius);
static void RB_ApplyLatePostEffectsCmd(GfxRenderCommandExecState *state);
static float RB_BenchmarkRepeatedCalls(const Material *material, float width, float height, int count);
float RB_TestFillPass2D(const Material *material);
static float RB_TestFillPass3D(const Material *material, int technique);
static void RB_TestFill();
float RB_TestTransformStatic();
float RB_TestTransformSkinned();
float RB_TestTransformDynamic(const Material *material);
static void RB_TestTransform();
void RB_ExecuteRenderCommands(const void *data);
void RB_InitBackendGlobalStructs();
void RB_RegisterBackendAssets();
void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w);

// Retail 10190518: command0 terminates; every other slot is a real handler.
GfxRenderCommandFunction const RB_RenderCommandTable[34] =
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
    RB_TouchAllImagesCmd
};

// GPU fill and transform benchmarks.
extern const dvar_t *r_testFill, *r_testFillEnable, *r_testTransform;
Bool Material_IsDefault(const Material *material);
void MatrixForViewer(float matrix[4][4], const vec3_t origin, const vec3_t axis[3]);
void InfinitePerspectiveMatrix(float matrix[4][4], float fovX, float fovY, float nearClip);


/* Name unconfirmed. Retail 10033190 (64 B): uncalled copy of the 2D fill pass that
   RB_TestFill inlines. */

// Retail 100331d0: retail writes all four setup corners to vertex ZERO.



/* Names unconfirmed. Retail 10033970/10033980/10033990: uncalled copies of the vertex
   rate passes RB_TestTransform inlines. */




// Render-command execution.
// Role name from the reference; Retail standalone zero-initialized word101d0a8c.
extern int g_disableRendering;
extern const dvar_t *r_skipBackEnd, *developer;
Bool R_RecoverLostDevice();
void RB_DrawDebug(const GfxViewParms *view);
void RB_ChangeIndices(IDirect3DIndexBuffer9 *indices);
void RB_ClearAllStreamSources();



struct Font_s;
Font_s *R_RegisterFont(const char *name, int imageTrack);



void RB_Vec2Scale(const float *v, float s, float *out)
{
    out[0] = s * v[0];
    out[1] = s * v[1];
}

void RB_SwapColorBytes(const unsigned char *in, unsigned char *out)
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

unsigned int RB_PackColorBytes(unsigned char r, unsigned char g, unsigned char b, unsigned char a)
{
    unsigned char color[4];
    color[2] = r;
    color[1] = g;
    color[0] = b;
    color[3] = a;
    return *(unsigned int *)color;
}

// Mac rdtsc_lo; retail inlines a raw rdtsc and keeps edx:eax.
static __forceinline __int64 RB_Rdtsc()
{
	__asm rdtsc
}

inline void RB_EndTessSurface()
{
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
}

void RB_SetCodeConstantVec4(int constant, const float *value)
{
    float *dst = backEnd.codeConsts[constant - 128];
    dst[0] = value[0];
    dst[1] = value[1];
    dst[2] = value[2];
    dst[3] = value[3];
}

float *RB_GetCodeConstant(int constant)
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

inline void RB_SetTessDeclType(int declType)
{
    if (tess.declType != declType)
    {
        RB_EndTessSurface();
        tess.declType = declType;
    }
}

// Retail 1002df40: resume the current material while preserving declaration type.
void RB_TessOverflow()
{
    int declaration = tess.declType;
    RB_EndSurface();
    RB_BeginSurface(tess.material, tess.techType, tess.lmapIndex);
    RB_SetTessDeclType(declaration);
}

// Name Likely (Quake III / coduomp); Retail out-of-line copy 1002dfa0.
#pragma inline_depth(0)
void RB_CheckOverflow(int vertexCount, int indexCount)
{
    if (tess.vertexCount + vertexCount > 5450 || tess.indexCount + indexCount > 0x100000)
        RB_TessOverflow();
}
#pragma inline_depth()

void RB_SetFeedbackImage(GfxImage *image)
{
    backEnd.currentFeedbackImage = image;
}

void RB_SetIndices(IDirect3DIndexBuffer9 *ib)
{
    if (dxState.indexBuffer != ib)
        RB_ChangeIndices(ib);
}

inline const GfxCmdHeader *RB_NextCmdHeader(const GfxCmdHeader *header)
{
    return (const GfxCmdHeader *)((const byte *)header + header->byteCount);
}

inline void RB_AdvanceCmd(GfxRenderCommandExecState *state)
{
    state->cmd = (const byte *)RB_NextCmdHeader((const GfxCmdHeader *)state->cmd);
}

#pragma optimize("p", on)
// Retail 1002e020: preserve unused cache fields and use live state after flush.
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
    memcpy(&identity, identityMatrix44, sizeof(identity));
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
#pragma optimize("", on)

// Retail 1002e380: restore 3D matrices before publishing fresh view vectors.
void RB_Set3D()
{
    RB_EndTessSurface();
    backEnd.projection2D = 0;
    MatrixIdentity44(backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m);
    RB_ChangedWorldMatrix(1.0f);
    RB_SetMatricesForView(backEnd.viewParms);
    const GfxViewParms *viewParms = backEnd.viewParms;
    RB_SetCodeConstant(11, viewParms->origin[0], viewParms->origin[1], viewParms->origin[2], 1.0f);
    RB_SetCodeConstant(12, viewParms->axis[0][0], viewParms->axis[0][1], viewParms->axis[0][2], 0.0f);
    RB_SetCodeConstant(13, viewParms->axis[1][0], viewParms->axis[1][1], viewParms->axis[1][2], 0.0f);
    RB_SetCodeConstant(14, viewParms->axis[2][0], viewParms->axis[2][1], viewParms->axis[2][2], 0.0f);
}

// Retail 1002e470: packed color is passed by value on the 2D path.
void RB_SetVertex2D(int index, float x, float y, float s, float t, GfxColor color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].xyz, x, y, 0.0f);
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.vertexData)[index].color = color;
        Vector2Set(((GfxVertexDx7 *)tess.vertexData)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.vertexData)[index].xyzw, x, y, 0.0f, 1.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.vertexData)[index].color = color;
        Vector2Set(((GfxVertex *)tess.vertexData)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.vertexData)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

// Retail 1002e550: XYZ is unprojected and packed color is passed by pointer.
void RB_SetVertex3D(int index, float x, float y, float z,
    float s, float t, const GfxColor *color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].xyz, x, y, z);
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.vertexData)[index].color = *color;
        Vector2Set(((GfxVertexDx7 *)tess.vertexData)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.vertexData)[index].xyzw, x, y, z, 1.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.vertexData)[index].color = *color;
        Vector2Set(((GfxVertex *)tess.vertexData)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.vertexData)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

// Retail 1002e640: only DX7 divides homogeneous coordinates by W.
void RB_SetVertex4D(int index, float x, float y, float z, float w,
    float s, float t, const GfxColor *color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        float invW = 1.0f / w;
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].xyz, x * invW, y * invW, invW * z);
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertexDx7 *)tess.vertexData)[index].color = *color;
        Vector2Set(((GfxVertexDx7 *)tess.vertexData)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.vertexData)[index].xyzw, x, y, z, w);
        VectorSet(((GfxVertex *)tess.vertexData)[index].normal, 0.0f, 0.0f, 1.0f);
        ((GfxVertex *)tess.vertexData)[index].color = *color;
        Vector2Set(((GfxVertex *)tess.vertexData)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.vertexData)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}

// Retail 1002e740: explicit normal; no historical helper name is asserted.
void RB_SetLitVertex4D(int index, float x, float y, float z, float w,
    float nx, float ny, float nz, float s, float t, const GfxColor *color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        float invW = 1.0f / w;
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].xyz, x * invW, y * invW, invW * z);
        VectorSet(((GfxVertexDx7 *)tess.vertexData)[index].normal, nx, ny, nz);
        ((GfxVertexDx7 *)tess.vertexData)[index].color = *color;
        Vector2Set(((GfxVertexDx7 *)tess.vertexData)[index].texCoord, s, t);
    }
    else
    {
        Vector4Set(((GfxVertex *)tess.vertexData)[index].xyzw, x, y, z, w);
        VectorSet(((GfxVertex *)tess.vertexData)[index].normal, nx, ny, nz);
        ((GfxVertex *)tess.vertexData)[index].color = *color;
        Vector2Set(((GfxVertex *)tess.vertexData)[index].texCoord, s, t);
        VectorSet(((GfxVertex *)tess.vertexData)[index].tangent, 1.0f, 0.0f, 0.0f);
        VectorSet(((GfxVertex *)tess.vertexData)[index].binormal, 0.0f, 1.0f, 0.0f);
    }
}


// Retail 1002e850: PC has eight float arguments and a packed color, no stats arg.
void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, unsigned int color)
{
    if (!backEnd.projection2D)
        RB_Set2D();
    RB_SetTessTechnique(material, 3, 31);
    RB_CheckOverflow(4, 6);
    int vertex = tess.vertexCount;
    tess.indices[tess.indexCount] = (unsigned short)(vertex + 3);
    tess.indices[tess.indexCount + 1] = (unsigned short)vertex;
    tess.indices[tess.indexCount + 2] = (unsigned short)(vertex + 2);
    tess.indices[tess.indexCount + 3] = (unsigned short)(vertex + 2);
    tess.indices[tess.indexCount + 4] = (unsigned short)vertex;
    tess.indices[tess.indexCount + 5] = (unsigned short)(vertex + 1);
    RB_SetVertex2D(tess.vertexCount, x, y, s0, t0, color);
    float right = x + width;
    RB_SetVertex2D(tess.vertexCount + 1, right, y, s1, t0, color);
    float bottom = y + height;
    RB_SetVertex2D(tess.vertexCount + 2, right, bottom, s1, t1, color);
    RB_SetVertex2D(tess.vertexCount + 3, x, bottom, s0, t1, color);
    tess.vertexCount += 4;
    tess.indexCount += 6;
}

// Retail out-of-line copies 1002e9e0/1002ea20/1002ea60 (KisakCOD names): whole-target quads.
void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1,
    unsigned int color)
{
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth,
        (float)dxState.renderTargetHeight, s0, t0, s1, t1, color);
}

void RB_FullScreenColoredFilter(const Material *material, unsigned int color)
{
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth,
        (float)dxState.renderTargetHeight, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void RB_FullScreenFilter(const Material *material)
{
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth,
        (float)dxState.renderTargetHeight, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff);
}

// Retail 1002eaa0: both the copy and the release use the original retry path.
static void RB_CopyBackBufferToSurface(GfxImage *image)
{
    IDirect3DSurface9 *imageSurface = Image_GetSurface(image);
    R_DX_CALL(dx.device->StretchRect( dxState.renderTargetSurface, 0, imageSurface, 0, D3DTEXF_LINEAR ));
    R_DX_CALL(imageSurface->Release());
}

// Retail 1002eb60: jump without touching the return stack.
static void RB_GotoCmd(GfxRenderCommandExecState *state)
{
    state->cmd = ((const GfxCmdJump *)state->cmd)->next;
}

// Retail 1002eb70: save the variable-sized return address before jumping.
static void RB_CallCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdJump *cmd = (const GfxCmdJump *)state->cmd;
    state->retCmd[state->stackPos] = (const byte *)cmd + cmd->header.byteCount;
    ++state->stackPos;
    state->cmd = cmd->next;
}

// Retail 1002eb90: the command producer owns the two-level stack bounds.
static void RB_ReturnCmd(GfxRenderCommandExecState *state)
{
    --state->stackPos;
    state->cmd = state->retCmd[state->stackPos];
}

// Retail 1002ebb0: arguments are captured before the drawing helper runs.
static void RB_StretchPicCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdStretchPic *cmd = (const GfxCmdStretchPic *)state->cmd;
    RB_DrawStretchPic(cmd->material, cmd->x, cmd->y, cmd->w, cmd->h,
        cmd->s0, cmd->t0, cmd->s1, cmd->t1, cmd->color);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002ec00: reuse the existing FSINCOS helper; no new authored assembly.
static void RB_StretchPicRotateCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdStretchPicRotate *cmd = (const GfxCmdStretchPicRotate *)state->cmd;
    if (!backEnd.projection2D)
        RB_Set2D();
    const Material *material = cmd->material;
    RB_SetTessTechnique(material, 3, 31);
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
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
    RB_SetVertex2D(vertex, (centerX - stepX[0]) - stepY[0], (centerY - stepX[1]) - stepY[1], cmd->s0, cmd->t0, cmd->color);
    RB_SetVertex2D(vertex + 1, centerX + stepX[0] - stepY[0], centerY + stepX[1] - stepY[1], cmd->s1, cmd->t0, cmd->color);
    RB_SetVertex2D(vertex + 2, centerX + stepX[0] + stepY[0], centerY + stepX[1] + stepY[1], cmd->s1, cmd->t1, cmd->color);
    RB_SetVertex2D(vertex + 3, (centerX - stepX[0]) + stepY[0], (centerY - stepX[1]) + stepY[1], cmd->s0, cmd->t1, cmd->color);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002ee80: publish counts before calling the vertex setters.
static void RB_DrawQuadPicCmd(GfxRenderCommandExecState *state)
{
    int index;
    unsigned short vertex;
    const GfxCmdDrawQuadPic *cmd;

    cmd = (const GfxCmdDrawQuadPic *)state->cmd;
    if (!backEnd.projection2D)
        RB_Set2D();
    const Material *material = cmd->material;
    RB_SetTessTechnique(material, 3, 31);
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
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
    RB_SetVertex2D(vertex, cmd->verts[0][0], cmd->verts[0][1], 0.0f, 0.0f, cmd->color);
    RB_SetVertex2D(vertex + 1, cmd->verts[1][0], cmd->verts[1][1], 1.0f, 0.0f, cmd->color);
    RB_SetVertex2D(vertex + 2, cmd->verts[2][0], cmd->verts[2][1], 1.0f, 1.0f, cmd->color);
    RB_SetVertex2D(vertex + 3, cmd->verts[3][0], cmd->verts[3][1], 0.0f, 1.0f, cmd->color);
    RB_AdvanceCmd(state);
}

// Retail 1002eff0: capture packet, read fields after callbacks, advance live cursor.
static void RB_DrawSpriteCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdDrawSprite *cmd = (const GfxCmdDrawSprite *)state->cmd;
    if (backEnd.projection2D)
        RB_Set3D();
    const Material *material = cmd->material;
    RB_SetTessTechnique(material, 3, 31);
    GfxEntity entity;
    memset(&entity, 0, sizeof(entity));
    entity.reType = RT_SPRITE;
    VectorCopy(cmd->pos, entity.origin);
    entity.customMaterial = cmd->material;
    entity.renderFxFlags = cmd->renderFxFlags;
    entity.radius[0] = cmd->radius;
    entity.radius[1] = cmd->radius;
    entity.minScreenRadius = cmd->minScreenRadius;
    memcpy(entity.materialRGBA, &cmd->rgbaColor, sizeof(entity.materialRGBA));
    RB_TessEntity(&entity);
    const byte *next = (const byte *)state->cmd;
    state->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}

// Retail 1002f0c0: use the current target extent, not the scene viewport.
static void RB_DrawFullScreenColoredQuadCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdDrawFullScreenColoredQuad *cmd = (const GfxCmdDrawFullScreenColoredQuad *)state->cmd;
    RB_DrawStretchPic(cmd->material, 0.0f, 0.0f,
        (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight,
        cmd->s0, cmd->t0, cmd->s1, cmd->t1, cmd->color);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Backend raw-frame command.
// Retail 1002f110: role name; PC creates a surface rather than a texture.
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows,
    const byte *data)
{
    IDirect3DSurface9 *rawSurf;
    HRESULT result = dx.device->CreateOffscreenPlainSurface(cols, rows,
        D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT, &rawSurf, 0);
    if (result < 0)
        return;
    D3DLOCKED_RECT lockedRect;
    R_DX_CALL(rawSurf->LockRect( &lockedRect, 0, D3DLOCK_DISCARD ));
    byte *destination = (byte *)lockedRect.pBits;
    int rowSkip = lockedRect.Pitch - 4 * cols;
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
        {
            byte alpha = data[3], blue = data[2], red = data[0];
            // stand-in: match retail 4-byte aligned spill slot [esp+0x10] for green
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

// Retail 1002f260: capture arguments before COM work; advance from live state.
static void RB_StretchRawCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdStretchRaw *cmd = (const GfxCmdStretchRaw *)state->cmd;
    RB_StretchRaw(cmd->x, cmd->y, cmd->w, cmd->h, cmd->cols, cmd->rows, cmd->data);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002f2a0: keep the fractional frame time for both render paths.
static void RB_SetMaterialTime(float time)
{
    float fraction = time - floorf(time);
    if (r_rendererInUse->current.integer == 2)
        backEnd.texScrollAmountDx7 = fraction;
    else
    {
        float sine, cosine;
        FastSinCos(fraction * 6.2831855f, &sine, &cosine);
        backEnd.codeConsts[2][0] = sine;
        backEnd.codeConsts[2][1] = cosine;
        backEnd.codeConsts[2][2] = fraction;
        backEnd.codeConsts[2][3] = time;
    }
}

// Retail 1002f330: choose the light source and filter model depth passes.
static int RB_DrawSurfTechnique(int technique, int lightmap, int entityIndex)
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

// Name unconfirmed; Retail 1002f3f0/32, out-of-line copy of the decal filter.
bool RB_IsDecalHidden(const GfxDrawMaterialView *view)
{
    if (!r_drawDecals->current.enabled && (view->stateBits[1] & 0x30))
        return true;
    return false;
}

// Name unconfirmed; Retail 1002f410/32, out-of-line copy of the technique check.
static bool RB_HasTechnique(const GfxDrawMaterialView *view, int technique)
{
    if (technique == -1)
        return false;
    if (view->techniqueSet->techniques[technique])
        return true;
    return false;
}

// Retail 1002f430: sorted runs share surfaces only across compatible entities.
static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int count, int technique, int order)
{
    // Retail 1019806c: entity types whose vertices already use world coordinates.
    static const Bool refEntIsInWorldSpace[10] = {0,0,0,0,1,1,0,1,1,1};
    const Material *previousMaterial = 0;
    int previousLightmap = 31;
    bool ignored = false, previousWorldSpace = true, worldSpace = true;
    int previousEntity = 2046;
    int depthRange = 0;
    unsigned int previousSort = 0xffffffff;
    // 1.3 retail 1002f896: kept across the loop, the final restore tests it
    int nextDepth = 0;
    float materialTime = 0.0f, previousTime = 3.402823466e+38F;
    int previousTechnique = technique;
    backEnd.currentEntity = (GfxEntity *)&backEnd.worldEntityReType;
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
        drawSurf = &drawSurfs[count - 1];
        step = -1;
    }
    for (int remaining = count; remaining > 0; --remaining, drawSurf += step)
    {
        unsigned int sort = drawSurf->sort;
        if (sort == previousSort)
        {
            if (!ignored)
                rb_tessTable[*drawSurf->surface](drawSurf->surface);
            continue;
        }
        {
            previousSort = sort;
            // 1.3 retail 1002f8f0: each field shifts in its own branch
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
            int lightmap = extended ? (sort >> 4) & 31 : (sort >> 16) & 31;
            int actualTechnique = RB_DrawSurfTechnique(technique, lightmap, entityIndex);
            const GfxDrawMaterialView *view = (const GfxDrawMaterialView *)material;
            ignored = RB_IsDecalHidden(view) || !RB_HasTechnique(view, actualTechnique);
            if (ignored)
                continue;
            bool mergeable;
            if (entityIndex == previousEntity)
            {
                mergeable = true;
            }
            else
            {
                worldSpace = entityIndex == 2046 || entityIndex == 2047
                    || refEntIsInWorldSpace[backEnd.sceneDef.entities[entityIndex].reType] != 0;
                mergeable = worldSpace && previousWorldSpace;
                materialTime = entityIndex == 2046 ? 0.0f
                    : backEnd.sceneDef.entities[entityIndex].materialTime;
            }
            if (material != previousMaterial || lightmap != previousLightmap
                || actualTechnique != previousTechnique || materialTime != previousTime || !mergeable)
            {
                RB_EndTessSurface();
                if (materialTime != previousTime)
                    RB_SetMaterialTime(backEnd.sceneDef.floatTime - materialTime);
                RB_BeginSurface(material, actualTechnique, lightmap);
                previousMaterial = material;
                previousLightmap = lightmap;
                previousTechnique = actualTechnique;
                previousTime = materialTime;
            }
            if (entityIndex != previousEntity)
            {
                if (entityIndex == 2046 || entityIndex == 2047)
                {
                    backEnd.currentEntity = (GfxEntity *)&backEnd.worldEntityReType;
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
                    if (!previousWorldSpace)
                        RB_PopMatrixStack();
                    if (depthRange)
                    {
                        RB_SetDepthRange(0.0f, 1.0f);
                        depthRange = 0;
                    }
                }
                else
                {
                    if (previousWorldSpace)
                    {
                        backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel + 1] =
                            backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel];
                        ++backEnd.codeMatrixStackLevel;
                    }
                    GfxEntity *entity = backEnd.currentEntity;
                    MatrixSet44(backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0].m,
                        entity->origin, entity->axis, entity->scale);
                    RB_ChangedWorldMatrix(entity->scale);
                    nextDepth = backEnd.currentEntity->renderFxFlags & 0x18;
                    if (depthRange != nextDepth)
                    {
                        if (tess.indexCount || tess.optimizedIndexCount)
                            RB_TessOverflow();
                        switch (nextDepth)
                        {
                        case 0: RB_SetDepthRange(0.0f, 1.0f); break;
                        case 8:
                            RB_SetDepthHackNearClip(backEnd.viewParms->depthHackNearClip);
                            RB_SetDepthRange(0.0f, 0.2f);
                            break;
                        case 16: case 24: RB_SetDepthRange(0.0f, 0.5f); break;
                        }
                        // 1.3 retail 1002fc16: the helper body inlined here (fchs twice)
                        if (depthRange == 8)
                        {
                            float nearClip = -backEnd.viewParms->projectionMatrix._43;
                            backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0]._43 = -nearClip;
                            RB_ProjectionMatrixChanged();
                        }
                        depthRange = nextDepth;
                    }
                }
                previousWorldSpace = worldSpace;
                previousEntity = entityIndex;
            }
        }
        rb_tessTable[*drawSurf->surface](drawSurf->surface);
    }
    RB_EndTessSurface();
    depthRange = nextDepth;
    if (depthRange)
    {
        RB_SetDepthRange(0.0f, 1.0f);
        // 1.3 retail 1002fc28: restore goes through the helper (fchs twice)
        if (depthRange == 8)
            RB_SetDepthHackNearClip(-backEnd.viewParms->projectionMatrix._43);
    }
    if (!previousWorldSpace)
        RB_PopMatrixStack();
    backEnd.currentEntity = 0;
    backEnd.currentEntityLighting = 0;
}

// Retail 1002f900: advance the packet before any render callbacks.
static void RB_DrawSurfsCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdDrawSurfs *cmd = (const GfxCmdDrawSurfs *)state->cmd;
    state->cmd = (const byte *)cmd + cmd->header.byteCount;
    RB_EndTessSurface();
    if (backEnd.projection2D)
        RB_Set3D();
    if (backEnd.viewportIsDirty)
        RB_UpdateViewport();
    if (!dxState.viewportIsNull)
        RB_RenderDrawSurfList(cmd->drawSurfs, cmd->drawSurfCount, cmd->techType, cmd->order);
}

// Retail 1002f970: draw directly, then advance the live packet.
static void RB_DrawSunCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSunView *cmd = (const GfxCmdSunView *)state->cmd;
#if GFX_VERSION >= 13
    // RB_DrawSun inlined (Retail 1002fda0)
    int viewIndex = cmd->viewIndex;
    if (r_drawSun->current.enabled && ((const GfxSunWorldView *)rgp.world)->sun.hasValidData)
    {
        if (backEnd.projection2D)
            RB_Set3D();
        SunFlareDynamic *flare = &sunFlareState[viewIndex];
        RB_DrawSunQuerySprite(flare);
        RB_DrawSunSpriteForView(flare);
    }
#else
    RB_DrawSun(cmd->viewIndex);
#endif
    const byte *next = (const byte *)state->cmd;
    state->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}

// Retail 1002f990: invalidate stack zero, regardless of the active stack level.
static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *state)
{
    RB_EndTessSurface();
    const GfxCmdSetShadowCookie *cmd = (const GfxCmdSetShadowCookie *)state->cmd;
    float size = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    memcpy(&backEnd.shadowLookupMatrix, cmd->shadowLookupMatrix, 64);
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[0] = 0;
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[1] = 0;
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[2] = 0;
    backEnd.codeMatrixStack[0].shadowLookupMatrix.valid[3] = 0;
    // two width reads keep retail's two size copies
    float w = size;
    float h = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    RB_SetCodeConstantFromArgs(44 + 128, w, h, 1.0f / w, 1.0f / h);
    RB_SetCodeConstantFromArgs(45 + 128, 0.0f, 0.0f, 0.0f, cmd->fade);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002fa50: cache publication follows the retried device call.
static void RB_SetStencilRefValueCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSetStencilRefValue *cmd = (const GfxCmdSetStencilRefValue *)state->cmd;
    RB_EndTessSurface();
    if (dxState.stencilRefValue != cmd->refValue)
    {
        R_DX_CALL(dx.device->SetRenderState( D3DRS_STENCILREF, cmd->refValue ));
        dxState.stencilRefValue = cmd->refValue;
    }
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Backend stencil-plane and triangle geometry.
// Retail 1002faf0: geometry follows overflow, counts follow all vertex/index writes.
static void RB_StencilPlanesCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdStencilPlanes *cmd = (const GfxCmdStencilPlanes *)state->cmd;
    RB_SetTessTechnique(rgp.stencilPlaneMaterial, 3, 31);
    const GfxColor white = 0xffffffff;
    for (int plane = 0; plane < cmd->planeCount; ++plane)
    {
        if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
            RB_TessOverflow();
        float distance = cmd->planeDists[plane];
        float depth = cmd->planeDists[plane] - cmd->nearDist;
        float negative = -distance;
        RB_SetVertex4D(tess.vertexCount, negative, negative, depth, distance, 0.0f, 0.0f, &white);
        RB_SetVertex4D(tess.vertexCount + 1, negative, distance, depth, distance, 0.0f, 0.0f, &white);
        RB_SetVertex4D(tess.vertexCount + 2, distance, distance, depth, distance, 0.0f, 0.0f, &white);
        RB_SetVertex4D(tess.vertexCount + 3, distance, negative, depth, distance, 0.0f, 0.0f, &white);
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
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002fd60: no surface flush; counts are reloaded after device callbacks.
static void RB_SetClipPlanesCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSetClipPlanes *cmd = (const GfxCmdSetClipPlanes *)state->cmd;
    if (cmd->clipPlaneCount != dxState.clipPlaneCount)
    {
        R_DX_CALL(dx.device->SetRenderState( D3DRS_CLIPPLANEENABLE, (1 << cmd->clipPlaneCount) - 1 ));
        dxState.clipPlaneCount = cmd->clipPlaneCount;
    }
    for (int planeIndex = 0; planeIndex < cmd->clipPlaneCount; ++planeIndex)
        R_DX_CALL(dx.device->SetClipPlane( planeIndex, cmd->clipPlanes[planeIndex] ));
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002fe70: full-target viewport and BGRA color conversion.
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
	union { DWORD packed; byte array[4]; } nativeColor;
	R_QuantizeCachedColor(color, nativeColor.array);
	R_DX_CALL(dx.device->Clear( 0, 0, clearFlags, nativeColor.packed, depth, stencil ));
}

// Retail 1002ff50: advance using the possibly updated execution-state pointer.
void RB_ClearScreenCmd(GfxRenderCommandExecState *execState)
{
	const GfxCmdClearScreen *cmd = (const GfxCmdClearScreen *)execState->cmd;
	RB_ClearScreen(cmd->whichToClear, cmd->color, cmd->depth, cmd->stencil);
	const GfxCmdHeader *header = (const GfxCmdHeader *)execState->cmd;
	execState->cmd = (const byte *)header + header->byteCount;
}

// Retail 1002ff80: preserve constant27 across four channel mixer draws.
static void RB_DrawResolvedChannelDebug()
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
    // retail writes the four draws out, one channel each
    backEnd.codeConsts[27][0] = 1.0f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, quarterHeight, quarterWidth, quarterHeight,
        0.25f, 0.25f, 0.5f, 0.5f, 0xffffffff);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = 0.0f;
    backEnd.codeConsts[27][1] = 1.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width, quarterHeight, quarterWidth, quarterHeight,
        0.5f, 0.25f, 0.75f, 0.5f, 0xffffffff);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = 0.0f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 1.0f;
    backEnd.codeConsts[27][3] = 0.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, quarterWidth, height, quarterWidth, quarterHeight,
        0.25f, 0.5f, 0.5f, 0.75f, 0xffffffff);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = 0.0f;
    backEnd.codeConsts[27][1] = 0.0f;
    backEnd.codeConsts[27][2] = 0.0f;
    backEnd.codeConsts[27][3] = 1.0f;
    RB_DrawStretchPic(rgp.colorChannelMixerMaterial, width, height, quarterWidth, quarterHeight,
        0.5f, 0.5f, 0.75f, 0.75f, 0xffffffff);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = saved[0];
    backEnd.codeConsts[27][1] = saved[1];
    backEnd.codeConsts[27][2] = saved[2];
    backEnd.codeConsts[27][3] = saved[3];
}

// Retail 10030190: three color quadrants and a separate alpha quadrant.
static void RB_DrawFrameColorDebug()
{
    float width = dxState.renderTargetWidth * 0.5f;
    float height = dxState.renderTargetHeight * 0.5f;
    float quarterWidth = width * 0.5f, quarterHeight = height * 0.5f;
    // Retail 10030190/286: retail builds each color byte by byte
    byte color[4];
    color[2] = 255; color[1] = 0; color[3] = 255; color[0] = 0;
    RB_DrawStretchPic(rgp.frameColorDebugMaterial, quarterWidth, quarterHeight, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color);
    color[2] = 0; color[0] = 0; color[1] = 255; color[3] = 255;
    RB_DrawStretchPic(rgp.frameColorDebugMaterial, width, quarterHeight, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color);
    color[2] = 0; color[1] = 0; color[0] = 255; color[3] = 255;
    RB_DrawStretchPic(rgp.frameColorDebugMaterial, quarterWidth, height, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color);
    RB_DrawStretchPic(rgp.frameAlphaDebugMaterial, width, height, quarterWidth,
        quarterHeight, 0.0f, 0.0f, 1.0f, 1.0f, *(unsigned int *)color | 0xffffffff);
    RB_EndSurface();
}

// Retail 100302b0: the existence check tests the float-Z SURFACE, not its image.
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

// Retail 100303c0: the dynamic-shadow RGB view uses the original luminance mix.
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
        width, height, 0.25f, 0.25f, 0.75f, 0.75f, 0xffffffff);
    RB_EndSurface();
    backEnd.codeConsts[27][0] = saved[0];
    backEnd.codeConsts[27][1] = saved[1];
    backEnd.codeConsts[27][2] = saved[2];
    backEnd.codeConsts[27][3] = saved[3];
}

// Retail 100304d0: intensity indexing follows the sorted glow radius index.
static void RB_ApplyGlowEffectPass(int index, GfxImage *image)
{
    float sky = ((const GfxPostWorldView *)rgp.world)->skyImage
        ? r_glowSkyBleedIntensity[index]->current.value : 0.0f;
    float bloom = r_glowBloomIntensity[index]->current.value;
    const Material *material = sky == 0.0f ? rgp.glowApplyBloomMaterial : rgp.glowApplySkyBleedMaterial;
    backEnd.codeConsts[33][0] = sky;
    backEnd.codeConsts[33][1] = 0.0f;
    backEnd.codeConsts[33][2] = 0.0f;
    backEnd.codeConsts[33][3] = bloom;
    backEnd.currentFeedbackImage = image;
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth,
        (float)dxState.renderTargetHeight, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff);
    RB_EndSurface();
}

// Retail 10030580: images stay in filter order; intensity index alternates.
static void RB_ApplyGlowEffect()
{
    int index = backEnd.glowIndexFirst;
    for (int pass = 0; pass < backEnd.glowCount; ++pass)
    {
        RB_ApplyGlowEffectPass(index, backEnd.glowImage[pass]);
        index = 1 - index;
    }
    backEnd.glowCount = 0;
}

// Retail 100305d0: ascending active radii and their original intensity ordering.
static int RB_GetGlowRadii(float radius[2])
{
    radius[0] = 0.0f;
    if (r_glowBloomIntensity[0]->current.value > 0.0f
        || (((const GfxPostWorldView *)rgp.world)->skyImage && r_glowSkyBleedIntensity[0]->current.value > 0.0f))
        radius[0] = r_glowRadius[0]->current.value;
    radius[1] = 0.0f;
    if (r_glowBloomIntensity[1]->current.value > 0.0f
        || (((const GfxPostWorldView *)rgp.world)->skyImage && r_glowSkyBleedIntensity[1]->current.value > 0.0f))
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

// Retail 100306b0: float desaturation, no invented pass counters.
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

// Retail 10030710: small radii use a fixed filter with reduced HIGH alpha.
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

// Retail 100307e0: replicate the one-channel table for the target swap chain.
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

// CoD4 name; Retail out-of-line copy 10030840.
unsigned char RB_UsingBlur(float blurRadius)
{
    return r_rendererInUse->current.integer != 2
        && (r_blur->current.value > 0.0f || blurRadius > 0.0f);
}

// Name unconfirmed; Retail out-of-line copy 10030880.
unsigned char RB_NeedsGlow()
{
    if (r_rendererInUse->current.integer == 2)
        return 0;
    if (!dx.hasSeparateAlphaBlend)
        return 0;
    return r_glow->current.enabled && !r_fullbright->current.enabled ? 1 : 0;
}

// Retail 100308c0: debug paths are mutually exclusive and ordered.
#if GFX_VERSION >= 13
__forceinline void RB_DrawDebugPostEffects()
#else
static void RB_DrawDebugPostEffects()
#endif
{
    int debug = r_showFbColorDebug->current.integer;
    if (debug == 1)
        RB_DrawFrameColorDebug();
    else if (r_rendererInUse->current.integer != 2)
    {
        if (debug == 2)
            RB_DrawResolvedChannelDebug();
        else if (r_showFloatZDebug->current.enabled)
            RB_ShowFloatZDebug();
        else if (sc_showDebug->current.enabled)
            RB_ShowShadowsDebug();
    }
}

// Retail 10030920: role name; dimensions/image precede copy, material follows it.
static void RB_BlurShadowPass(float minCoord, float maxCoord)
{
    float width = (float)dxState.renderTargetWidth;
    float height = (float)dxState.renderTargetHeight;
    GfxImage *image = dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE_BLUR].image;
    RB_CopyBackBufferToSurface(image);
    backEnd.currentFeedbackImage = image;
    RB_DrawStretchPic(rgp.shadowCookieBlurMaterial, 1.0f, 1.0f, width - 2.0f, height - 2.0f,
        minCoord, minCoord, maxCoord, maxCoord, 0xffffffff);
    RB_EndSurface();
}

// Retail 100309a0, command28: complete both passes before reloading sc_blur.
static void RB_BlurShadowCookieCmd(GfxRenderCommandExecState *state)
{
    RB_EndTessSurface();
    for (int iteration = 0; iteration < sc_blur->current.integer; ++iteration)
    {
        RB_BlurShadowPass(0.01171875f, 0.99609375f);
        RB_BlurShadowPass(0.00390625f, 0.98828125f);
    }
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// CoD4 name; Retail out-of-line copy 10030a20.
float RB_GetBlurRadius(float blurRadius)
{
    float blur = r_blur->current.value;
    return sqrtf(blur * blur + blurRadius * blurRadius);
}

// name unconfirmed: needCopy test from the late post-effects command
unsigned char RB_NeedsSceneCopy(float blurRadius)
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

// Retail 10030ab0: resolve once, glow first, blur second.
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

// Retail 10030b60: capture packet before the flush; advance live state after effects.
static void RB_DrawSunPostEffectsCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSunView *cmd = (const GfxCmdSunView *)state->cmd;
    RB_EndTessSurface();
    RB_DrawSunPostEffects(cmd->viewIndex);
    const byte *next = (const byte *)state->cmd;
    state->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}

// Retail 10030ba0: capture packet before flush, target after it; advance live cursor.
static void RB_ApplyLatePostEffectsCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdLatePost *cmd = (const GfxCmdLatePost *)state->cmd;
    RB_EndTessSurface();
    GfxRenderTargetId target = dxState.renderTargetId;
    backEnd.resolvedSceneTarget = R_RENDERTARGET_NONE;
    if (RB_NeedsSceneCopy(cmd->blurRadius))
        RB_ApplyLatePostEffects(cmd->blurRadius);
    RB_SetRenderTarget(target);
    RB_DrawDebugPostEffects();
    const byte *next = (const byte *)state->cmd;
    state->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}

// Retail 10030c10, command25: publish the resolved target only after copying.
static void RB_ApplyEarlyPostEffectsCmd(GfxRenderCommandExecState *state)
{
    RB_EndTessSurface();
    backEnd.resolvedPostSunTarget = R_RENDERTARGET_NONE;
    if (r_distortion->current.enabled || (r_rendererInUse->current.integer != 2
        && dx.hasSeparateAlphaBlend && r_glow->current.enabled && !r_fullbright->current.enabled))
    {
        RB_CopyBackBufferToSurface(dx.renderTargets[R_RENDERTARGET_RESOLVED_POST_SUN].image);
        backEnd.resolvedPostSunTarget = R_RENDERTARGET_RESOLVED_POST_SUN;
    }
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10030c90: publish current scene time after the surface callbacks.
static void RB_SaveScreenCmd(GfxRenderCommandExecState *state)
{
    RB_EndTessSurface();
    RB_CopyBackBufferToSurface(dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN].image);
    rgp.savedScreenTime = backEnd.sceneDef.time;
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10030cd0: alpha is the high byte; existing I_fround stays uncredited.
static void RB_BlendSavedScreenCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdBlendSavedScreen *cmd = (const GfxCmdBlendSavedScreen *)state->cmd;
    // stand-in: dead call only sets where this function falls in the compile order.
    if (0) RB_TestFill();
    RB_EndTessSurface();
    if (!backEnd.projection2D)
        RB_Set2D();
    int elapsed = (int)((unsigned int)backEnd.sceneDef.time - (unsigned int)rgp.savedScreenTime);
    if (elapsed >= 0 && elapsed < cmd->fadeMsec)
    {
        float alpha = (float)pow((double)0.01f, (double)elapsed / cmd->fadeMsec);
        if (alpha > 0.99f)
            alpha = 0.99f;
        float scaled = (float)(alpha * 255.0f);
        unsigned int color = ((unsigned int)(byte)I_fround(scaled) << 24) | 0x00ffffff;
        backEnd.currentFeedbackImage = dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN].image;
        RB_FullScreenColoredFilter(rgp.shellShockMaterial, color);
    }
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10030de0: size stays captured; geometry follows any overflow callback.
static void RB_DrawPoints2D(const GfxCmdDrawPoints *cmd)
{
    RB_SetTessTechnique(rgp.whiteMaterial, 3, 31);
    float halfSize = cmd->size * 0.5f;
    const GfxPointVertex *point = cmd->verts;
    for (int index = 0; index < cmd->pointCount; ++index, ++point)
    {
        if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
            RB_TessOverflow();
        tess.indices[tess.indexCount] = (unsigned short)(tess.vertexCount + 1);
        tess.indices[tess.indexCount + 1] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 2] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 3] = (unsigned short)(tess.vertexCount + 2);
        tess.indices[tess.indexCount + 4] = (unsigned short)(tess.vertexCount);
        tess.indices[tess.indexCount + 5] = (unsigned short)(tess.vertexCount + 3);
        tess.indexCount += 6;
        const GfxColor *color = (const GfxColor *)point->color;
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

// Retail 10031070: retain clip coordinates across overflow, restore the live view.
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
        const GfxColor *color = (const GfxColor *)point->color;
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

// Retail 10031420, command30: the cursor is reloaded after drawing.
static void RB_DrawPointsCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdDrawPoints *cmd = (const GfxCmdDrawPoints *)state->cmd;
    if (backEnd.projection2D)
        RB_DrawPoints2D(cmd);
    else
        RB_DrawPoints3D(cmd);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10031470: PC takes no width; perpendicular offsets precede overflow.
static void RB_DrawLines2D(int count, const GfxPointVertex *verts)
{
    RB_SetTessTechnique(rgp.whiteMaterial, 3, 31);
    for (int lineIndex = 0; lineIndex < count; ++lineIndex)
    {
        const GfxColor *color1 = (const GfxColor *)verts[2 * lineIndex + 1].color;
        const GfxColor *color0 = (const GfxColor *)verts[2 * lineIndex].color;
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

// Name unconfirmed; Retail 10031770/12: uncalled line material depth-test bits setter.
void RB_SetLineMaterialDepthBits(GfxLineMaterialStateView *material, unsigned int bits)
{
    material->stateBits[1] = (material->stateBits[1] & ~0xeu) | bits;
}

// Retail 10031780: debug callers also pass depthTest0; command31 passes1.
void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest)
{
    RB_SetTessTechnique(rgp.lineMaterial, 3, 31);
    if (!depthTest)
    {
        GfxLineMaterialStateView *material = (GfxLineMaterialStateView *)rgp.lineMaterial;
        unsigned int *bits = &material->stateBits[1];
        ((GfxLineMaterialStateView *)rgp.lineMaterial)->stateBits[1] &= ~0xeu;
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
        // four paren layers: retail schedule
        xyz[0][1] = ((((((m[5] * v[0]->xyz[1])))) + m[9] * v[0]->xyz[2]) + m[1] * v[0]->xyz[0]) + m[13];
        xyz[0][2] = ((((verts[2 * lineIndex].xyz[2] * m[10])) + (m[2] * verts[2 * lineIndex].xyz[0])) + verts[2 * lineIndex].xyz[1] * m[6]) + m[14];
        xyz[0][3] = (((((m[7] * v[0]->xyz[1] + m[11] * v[0]->xyz[2]) + (((m[3] * v[0]->xyz[0]))))))) + m[15];
        v[1] = &verts[2 * lineIndex + 1];
        xyz[1][0] = (((m[8] * v[1]->xyz[2]) + v[1]->xyz[1] * m[4]) + m[0] * v[1]->xyz[0]) + m[12];
        // four paren layers: retail schedule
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
            xyz[0][2], xyz[0][3], 0.0f, 0.0f, (const GfxColor *)verts[2 * lineIndex].color);
        RB_SetVertex4D(tess.vertexCount + 1, xyz[1][0] - offset[1][0], xyz[1][1] - offset[1][1],
            xyz[1][2], xyz[1][3], 0.0f, 1.0f, (const GfxColor *)verts[2 * lineIndex + 1].color);
        RB_SetVertex4D(tess.vertexCount + 2, xyz[1][0] + offset[1][0], xyz[1][1] + offset[1][1],
            xyz[1][2], xyz[1][3], 1.0f, 1.0f, (const GfxColor *)verts[2 * lineIndex + 1].color);
        RB_SetVertex4D(tess.vertexCount + 3, xyz[0][0] + offset[0][0], xyz[0][1] + offset[0][1],
            xyz[0][2], xyz[0][3], 1.0f, 0.0f, (const GfxColor *)verts[2 * lineIndex].color);
        tess.vertexCount += 4;
    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
    if (!depthTest)
    {
        GfxLineMaterialStateView *material = (GfxLineMaterialStateView *)rgp.lineMaterial;
        unsigned int *bits = &material->stateBits[1];
        ((GfxLineMaterialStateView *)rgp.lineMaterial)->stateBits[1] &= ~0xeu;
        *bits |= 4;
    }
}

// Retail 10031cc0: capture signed scalar arguments, advance the live cursor.
static void RB_DrawLinesCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdDrawLines *cmd = (const GfxCmdDrawLines *)state->cmd;
    if (backEnd.projection2D)
        RB_DrawLines2D(cmd->lineCount, cmd->verts);
    else
        RB_DrawLines3D(cmd->lineCount, cmd->width, cmd->verts, true);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10031d20: role name; retain packet arrays/counts across surface callbacks.
static void RB_DrawTriangles(const Material *material, int technique, short indexCount,
    const unsigned short *indices, short vertexCount, const float (*xyzw)[4],
    const float (*normals)[3], const GfxColor *colors, const float (*texCoords)[2])
{
    RB_EndTessSurface();
    if (backEnd.projection2D)
        RB_Set3D();
    RB_SetTessTechnique(material, technique, 31);
    if (tess.vertexCount + vertexCount > 5450 || tess.indexCount + indexCount > 0x100000)
        RB_TessOverflow();
    for (int index = 0; index < indexCount; ++index)
        tess.indices[tess.indexCount + index] = (unsigned short)(tess.vertexCount + indices[index]);
    for (int vertex = 0; vertex < vertexCount; ++vertex)
        RB_SetLitVertex4D(tess.vertexCount + vertex, xyzw[vertex][0], xyzw[vertex][1],
            xyzw[vertex][2], xyzw[vertex][3], normals[vertex][0], normals[vertex][1],
            normals[vertex][2], texCoords[vertex][0], texCoords[vertex][1], colors + vertex);
    tess.indexCount += indexCount;
    tess.vertexCount += vertexCount;
    RB_EndSurface();
}

// Retail 10031e90, command32: signed short counts determine the five packed arrays.
static void RB_DrawTrianglesCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdDrawTriangles *cmd = (const GfxCmdDrawTriangles *)state->cmd;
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
    RB_DrawTriangles(cmd->material, cmd->techType, cmd->indexCount, indices, cmd->vertexCount,
        (const float (*)[4])positions, (const float (*)[3])normals,
        (const GfxColor *)colors, (const float (*)[2])texCoords);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10031ef0: image traversal may replace the live command cursor.
static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *state)
{
    RB_TouchAllImages();
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10031f10: capture the payload before flushing; advance from live state.
static void RB_SetMaterialColorCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSetMaterialColor *cmd = (const GfxCmdSetMaterialColor *)state->cmd;
    RB_EndTessSurface();
    backEnd.codeConsts[27][0] = cmd->color[0];
    backEnd.codeConsts[27][1] = cmd->color[1];
    backEnd.codeConsts[27][2] = cmd->color[2];
    backEnd.codeConsts[27][3] = cmd->color[3];
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Backend light, stencil, shadow and clip commands.
// Retail 10031f60: keep the original payload across the surface flush.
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

// Retail 100320e0: target selection can change the live command pointer.
static void RB_SetRenderTargetCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSetRenderTarget *cmd = (const GfxCmdSetRenderTarget *)state->cmd;
    RB_EndTessSurface();
    RB_SetRenderTarget(cmd->renderTargetId);
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// name unconfirmed: frustum vectors from RB_BeginViewCmd
void RB_SetFrustumConstants()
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

// Retail 100321f0: retain packet across flush, then use shared viewport/matrix code.
static void RB_BeginViewCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdBeginView *cmd = (const GfxCmdBeginView *)state->cmd;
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
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Retail 10032310: copy the captured rectangle, then update constants.
static void RB_SetViewportCmd(GfxRenderCommandExecState *state)
{
    const GfxCmdSetViewport *cmd = (const GfxCmdSetViewport *)state->cmd;
    RB_EndTessSurface();
    backEnd.sceneViewport = cmd->viewport;
    backEnd.viewportIsDirty = 1;
    RB_UpdateViewportConstants();
    const GfxCmdHeader *header = (const GfxCmdHeader *)state->cmd;
    state->cmd = (const byte *)header + header->byteCount;
}

// Q3 ColorIndex with the PC out-of-range fallback to white.
#define ColorIndex(c) ((unsigned char)((unsigned char)((c) - '0') < 10 ? (unsigned char)((c) - '0') : 7))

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

// Name unconfirmed; Retail 100323c0/49: uncalled glyph quad draw through RB_DrawStretchPic.
void RB_DrawChar(const Material *material, float x, float y, float w, float h,
    const Glyph *glyph, unsigned int color)
{
    RB_DrawStretchPic(material, x, y, w, h, glyph->s0, glyph->t0, glyph->s1, glyph->t1, color);
}

// CoD4 name; the PC cursor has one pass and signed time division.
static void RB_DrawCursor(const Material *material, char cursor, float x, float y,
    Font_s *font, float xScale, float yScale, GfxColor color)
{
    if ((ri.Milliseconds() / 256) & 1)
        return;
    Glyph *glyph = R_GetCharacterGlyph(font, (byte)cursor);
    RB_DrawStretchPic(material, x, glyph->y0 * yScale + y,
        glyph->pixelWidth * xScale, glyph->pixelHeight * yScale,
        glyph->s0, glyph->t0, glyph->s1, glyph->t1, color);
}

// Mac name RB_UpdateColorInternal.
static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color)
{
	color[0] = (unsigned char)I_fround(floatColor[0] * 255.0f);
	color[1] = (unsigned char)I_fround(floatColor[1] * 255.0f);
	color[2] = (unsigned char)I_fround(floatColor[2] * 255.0f);
	color[3] = (unsigned char)I_fround(floatColor[3] * 255.0f);
}

// Retail symbol R_ShutdownDebug is a Ghidra mislabel; Mac name RB_UpdateColor.
void RB_UpdateColor(const float *color_allies, const float *color_axis)
{
	RB_UpdateColorInternal(color_allies, (unsigned char *)&backEnd.color_allies);
	RB_UpdateColorInternal(color_axis, (unsigned char *)&backEnd.color_axis);
}

static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font,
    float x, float y, float xScale, float yScale, GfxColorArg color,
    int style, int cursorPos, char cursor)
{
    GfxColorArg newColor = color;
    GfxColor black = color.array[3] << 24;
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
                glyph->s0, glyph->t0, glyph->s1, glyph->t1, black);
        }
        float glyphX = xOffset + x;
        RB_DrawStretchPic(material, glyphX, yOffset + y,
            glyph->pixelWidth * xScale, glyph->pixelHeight * yScale,
            glyph->s0, glyph->t0, glyph->s1, glyph->t1, newColor.packed);
        if (count == cursorPos)
            RB_DrawCursor(material, cursor, glyphX, y, font, xScale, yScale, newColor.packed);
        x += glyph->dx * xScale;
        ++count;
        --maxChars;
    }
    if (count == cursorPos)
        RB_DrawCursor(material, cursor, xOffset + x, y, font, xScale, yScale, newColor.packed);
}

// KisakCOD name; Retail 10032850/64: uncalled wrapper.

void RB_DrawText(const char *text, Font_s *font, float x, float y, GfxColorArg color)
{
    RB_DrawTextWithCursor(text, 0x7fffffff, font, x, y, 1.0f, 1.0f, color, 0, -1, 0);
}

// CoD4 name; PC 10032890 uses a 16-bit index write cursor.
static void RB_DrawCharInSpace(const Material *material, const float *org,
    const float *width, const float *height, const Glyph *glyph, GfxColor color)
{
    RB_SetTessTechnique(material, 3, 31);
    if (tess.vertexCount + 4 > 5450 || tess.indexCount + 6 > 0x100000)
        RB_TessOverflow();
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
    GfxColor vertColor = color;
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

void RB_DrawTextInSpace(const char *text, Font_s *font, const float *org,
    const float *xPixelStep, const float *yPixelStep, GfxColor color)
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

static void RB_DrawTextCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawText *cmd = (const GfxCmdDrawText *)execState->cmd;
    RB_DrawTextWithCursor(cmd->text, cmd->maxChars, cmd->font, cmd->x, cmd->y,
        cmd->xScale, cmd->yScale, cmd->color, cmd->style, cmd->cursorPos, cmd->cursor);
    const byte *next = (const byte *)execState->cmd;
    execState->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}

static void RB_DrawTextInSpaceCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawTextInSpace *cmd = (const GfxCmdDrawTextInSpace *)execState->cmd;
    RB_DrawTextInSpace(cmd->text, cmd->font, cmd->org, cmd->xPixelStep, cmd->yPixelStep, cmd->color);
    const byte *next = (const byte *)execState->cmd;
    execState->cmd = next + ((const GfxCmdHeader *)next)->byteCount;
}

// Kisak name (r_setstate_d3d.cpp); always inlined in retail. 1.3 keeps a copy (Retail 10033140).
RB_GPU_STATIC Bool RB_IsGpuFinished()
{
	HRESULT hr;

	hr = dx.flushGpuQuery->GetData( 0, 0, D3DGETDATA_FLUSH );
	if (hr == D3DERR_DEVICELOST)
		return true;
	return hr != S_FALSE;
}

// Kisak name.
#if GFX_VERSION >= 13
int RB_IsGpuFenceFinishedLocal();
#define RB_FENCE_DONE RB_IsGpuFenceFinishedLocal
#else
#define RB_FENCE_DONE RB_IsGpuFenceFinished
#endif

void RB_FinishGpuFence()
{
	while (!RB_FENCE_DONE())
		;
}

// Kisak name.
void R_InsertGpuFence()
{
	R_DX_CALL(dx.flushGpuQuery->Issue( D3DISSUE_END ));
	dx.flushGpuQueryIssued = 1;
}

#if GFX_VERSION >= 13
// 1.3 refexport slot 106, Retail 10033210; the 1.3 client uses it as the CL_SyncGpu wait limit. Mac name.
int RB_GpuSyncDelay()
{
	return dx.gpuSyncDelay;
}
#else
// refexport slot 106.
void RB_GpuWaited(int ticks)
{
	dx.gpuSyncAlreadyWaited = ticks;
}


// refexport slot 105.
void RB_AdaptiveGpuSyncWait()
{
	__int64 startTime;
	__int64 waitedTime;

	if (dx.gpuSync != 3)
	{
		RB_FinishGpuFence();
		return;
	}
	waitedTime = 0;
	startTime = RB_Rdtsc() - dx.gpuSyncAlreadyWaited;
	dx.gpuSyncAlreadyWaited = 0;
	while (!RB_IsGpuFenceFinished())
	{
		waitedTime = RB_Rdtsc() - startTime;
		if (waitedTime > 0x7fffffff)
			return;
	}
	dx.gpuSyncDelay -= (dx.gpuSyncDelay - (int)waitedTime) / 2;
}
#endif

#if GFX_VERSION < 13
void RB_AdaptiveGpuSyncTarget()
{
	int delay;

	if (!RB_IsGpuFenceFinished())
		return;
	delay = dx.gpuSyncDelay - 20000;
	dx.gpuSyncDelay = RB_ClampNonNegative(delay);
}
#endif

// Kisak name.
void RB_AbandonGpuFence()
{
	dx.flushGpuQueryIssued = 0;
}

#if GFX_VERSION >= 13
// 1.3 form, Retail 10033230 (Kisak shape): decay on an early fence, else sleep-wait and grow by 1/32.
void RB_AdaptiveGpuSyncFinal()
{
	__int64 startTime;
	int waitedTime;

	if (RB_FENCE_DONE())
	{
		dx.gpuSyncDelay = RB_ClampNonNegative(dx.gpuSyncDelay - 20000) / 128 * 127;
		return;
	}
	startTime = RB_Rdtsc();
	while (!RB_FENCE_DONE())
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
#else
// Kisak name; CoD2 abandons the fence once the wait exceeds gpuSyncDelay.
void RB_AdaptiveGpuSyncFinal()
{
	__int64 startTime;

	if (RB_IsGpuFenceFinished())
		return;
	startTime = RB_Rdtsc();
	while (!RB_IsGpuFenceFinished())
	{
		if ((int)(RB_Rdtsc() - startTime) > dx.gpuSyncDelay)
		{
			RB_AbandonGpuFence();
			break;
		}
	}
	dx.gpuSyncDelay += (int)(RB_Rdtsc() - startTime) * 3 / 4;
}
#endif

#if GFX_VERSION >= 13
/* 1.3 keeps the 1.0 fence test here (uncalled copy Retail 10033310); r_init's
   RB_IsGpuFenceFinished adds the frame check. Name unconfirmed. */
int RB_IsGpuFenceFinishedLocal()
{
	if (!dx.flushGpuQueryIssued)
		return true;
	if (!RB_IsGpuFinished())
		return false;
	dx.flushGpuQueryIssued = 0;
	return true;
}
#endif

// refexport slot 104 (Mac RB_IsGpuFenceFinished follows AbortRenderCommands).
// 1.3 defines it in r_init.cpp
#if GFX_VERSION < 13
int RB_IsGpuFenceFinished()
{
	if (!dx.flushGpuQueryIssued)
		return true;
	if (!RB_IsGpuFinished())
		return false;
	dx.flushGpuQueryIssued = 0;
	return true;
}
#endif

// Retail 10032f80/15, uncalled copy; name from KisakCOD rb_pixelcost.cpp.
void RB_FinishGpu()
{
	RB_FinishGpuFence();
	R_InsertGpuFence();
	RB_FinishGpuFence();
}

void RB_BeginBenchmarkGpu(LARGE_INTEGER *time)
{
	RB_FinishGpuFence();
	R_InsertGpuFence();
	RB_FinishGpuFence();
	QueryPerformanceCounter(time);
	dx.inScene = 1;
	R_DX_CALL(dx.device->BeginScene());
}

void RB_EndBenchmarkGpu(LARGE_INTEGER *time)
{
	R_DX_CALL(dx.device->EndScene());
	dx.inScene = 0;
	RB_FinishGpuFence();
	R_InsertGpuFence();
	RB_FinishGpuFence();
	QueryPerformanceCounter(time);
}

// name unconfirmed: seconds between two QueryPerformanceCounter samples.
double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end)
{
	LARGE_INTEGER frequency;

	QueryPerformanceFrequency(&frequency);
	__int64 startTicks = start->QuadPart;
	__int64 endTicks = end->QuadPart;

	return (double)(endTicks - startTicks) / (double)frequency.QuadPart;
}

// Retail 100330c0: count is captured before timing; default aliases return zero.
static float RB_BenchmarkRepeatedCalls(const Material *material, float width, float height, int count)
{
    if (Material_IsDefault(material))
        return 0.0f;
    LARGE_INTEGER start, end;
    RB_BeginBenchmarkGpu(&start);
    for (int index = 0; index < count; ++index)
        RB_DrawStretchPic(material, 0.0f, 0.0f, width, height, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff);
    RB_EndSurface();
    RB_EndBenchmarkGpu(&end);
    return count / RB_BenchmarkSeconds(&start, &end);
}

float RB_TestFillPass2D(const Material *material)
{
    return RB_BenchmarkRepeatedCalls(material, (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight,
        r_testFill->current.integer) * 0.016666668f;
}

#pragma optimize("p", on)
static float RB_TestFillPass3D(const Material *material, int technique)
{
    vec3_t origin = {0.0f, 0.0f, 0.0f};
    vec3_t axis[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    D3DMATRIX view, projection;
    MatrixForViewer(view.m, origin, axis);
    InfinitePerspectiveMatrix(projection.m, 90.0f, 90.0f, 0.9f);
    RB_Set3D();
    RB_PushMatrixStack();
    memcpy(&backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].world.matrix[0], identityMatrix44, 64);
    RB_ChangedWorldMatrix(1.0f);
    RB_SetViewMatrix(&view);
    backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0] = projection;
    RB_ProjectionMatrixChanged();
    backEnd.currentEntity = (GfxEntity *)&backEnd.worldEntityReType;
    backEnd.currentEntityLighting = 0;
    RB_SetCodeConstant(5, 1.0f, 1.0f, 1.0f, 1.0f);
    RB_SetCodeConstant(3, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_SetCodeConstant(11, 0.0f, 0.0f, 0.0f, 1.0f);
    RB_BeginSurface(material, technique, 0);
    vec3_t center;
    for (int component = 0; component < 3; ++component)
        center[component] = origin[component] + axis[0][component];
    GfxColor color = 0xffffffff;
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
#pragma optimize("", on)

// Retail 100335d0: preserve the live iteration count and original report order.
static void RB_TestFill()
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

float RB_TestTransformStatic()
{
    return 0.0f;
}

float RB_TestTransformSkinned()
{
    return 0.0f;
}

float RB_TestTransformDynamic(const Material *material)
{
    float rate = RB_BenchmarkRepeatedCalls(material, 0.0f, 0.0f, 1362);
    return rate / 60.0f;
}

// Retail 100339b0: four static/skinned report values are genuinely zero.
static void RB_TestTransform()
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

// name unconfirmed: BeginScene tail of RB_ExecuteRenderCommands
void RB_BeginScene()
{
#if GFX_VERSION >= 13
	if (dx.gpuSync == 1)
#else
	if (dx.gpuSync == 3)
		RB_AdaptiveGpuSyncFinal();
	else if (dx.gpuSync == 1)
#endif
	{
		RB_FinishGpuFence();
		R_InsertGpuFence();
	}
	dx.inScene = 1;
	R_DX_CALL(dx.device->BeginScene());
	backEnd.frameCount++;
}

// Retail 10033b20: present once; a returning fatal error still takes the lost path.
void RB_EndFrame()
{
    RB_LogPrint("***************** RB_SwapBuffers *****************\n\n\n");
#if GFX_VERSION >= 13
    InterlockedExchange(&dx.frameData, (LONG)backEndData);
#endif
    HRESULT result = dx.windows[dx.targetWindowIndex].swapChain->Present(0, 0, 0, 0, 0);
    if (result < 0)
    {
        if (result != D3DERR_DEVICELOST)
            R_Error(ERR_FATAL, "Direct3DDevice9::Present failed: %s\n", DXGetErrorDescription9(result));
        dx.deviceLost = 1;
        R_FlushStaticModelCache();
    }
    dx.dynamicIndexBuffer->used = 0;
    backEnd.projection2D = 0;
    RB_UpdateLogging();
    if (r_gamma->modified || r_ignoreHwGamma->modified)
    {
        ri.Dvar_ClearModified(r_gamma);
        ri.Dvar_ClearModified(r_ignoreHwGamma);
        if (!r_ignoreHwGamma->current.enabled && vidConfig.deviceSupportsGamma)
            R_SetColorMappings();
    }
}

// Name unconfirmed. Retail 10033c20: uncalled copy of the r_outdoorFeather constant update.
void RB_UpdateOutdoorFeather()
{
    float value = r_outdoorFeather->current.value;
    backEnd.codeConsts[50][0] = value;
    backEnd.codeConsts[50][1] = value;
    backEnd.codeConsts[50][2] = value;
    backEnd.codeConsts[50][3] = value;
}

// The private PC helper name is unconfirmed.
void RB_UpdateBackEndDvarOptions()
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
        float value = r_outdoorFeather->current.value;
        backEnd.codeConsts[50][0] = value;
        backEnd.codeConsts[50][1] = value;
        backEnd.codeConsts[50][2] = value;
        backEnd.codeConsts[50][3] = value;
    }
    if (r_aaAlpha->modified)
    {
        ri.Dvar_ClearModified(r_aaAlpha);
        if (dx.hasTransparencyMsaa)
            RB_SetAlphaAntiAliasingState(dxState.activeStateBits[0]);
    }
}

// Retail 10033d20: recover, begin, dispatch, clean up, benchmark, then fence.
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
    Bool touchImages = dx.deviceLost;  // reuses the loaded byte (1.3 10034139)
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
        // Retail frame command array begins at219d0c; see r_rendercmds layout check.
        state.cmd = (const byte *)backEndData + (GFX_VERSION >= 13 ? 0x219d14 : 0x219d0c);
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
#if GFX_VERSION >= 13
    // Retail 1.3 1003431e: the adaptive sync moved here from RB_BeginScene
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
#else
    if (dx.gpuSync == 3)
        R_InsertGpuFence();
    else if (dx.gpuSync == 2)
    {
        RB_FinishGpuFence();
        R_InsertGpuFence();
    }
#endif
}

#if GFX_VERSION >= 13
#include <setjmp.h>

// 1.3 only. Names unconfirmed; Retail 10034350 and 10034370.

void RB_RenderCommandFrame(const void *data)
{
    RB_ExecuteRenderCommands(data);
    ri.Sys_SetEventD();
    RB_EndFrame();
}

void RB_RenderThread()
{
    // retail keeps this as a function-local static (109be67c)
    static const void *s_renderThreadData;
    while (setjmp(*(jmp_buf *)ri.Sys_GetValue(2)))
    {
        if (s_renderThreadData)
            ri.Error(ERR_FATAL, "Error in renderer");
    }
    for (;;)
    {
        ri.Sys_WaitEventB();
        if (ri.Sys_EventAPending())
        {
            s_renderThreadData = (const void *)ri.Sys_ClearFlag();
            if (s_renderThreadData)
                RB_RenderCommandFrame(s_renderThreadData);
            ri.Sys_SignalCWaitA();
        }
        if (!s_renderThreadData)
        {
            s_renderThreadData = (const void *)ri.Sys_ClearFlag();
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
	backEnd.worldEntityReType = 3;	// RT_MODEL
	backEnd.resolvedPostSunTarget = 0xe;
	backEnd.resolvedSceneTarget = 0xe;
	RB_InitSceneViewport();
}

// Name Likely (KisakBlack); Retail 10033fc0/21, uncalled (R_Init inlines it).
void RB_RegisterBackendAssets()
{
	backEnd.debugFont = R_RegisterFont("fonts/smalldevfont", 1);
}

// Name unconfirmed; Retail 10033fe0/39: uncalled codeConsts[c-128] setter.
void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w)
{
	float *dst = backEnd.codeConsts[constant - 128];
	dst[0] = x;
	dst[1] = y;
	dst[2] = z;
	dst[3] = w;
}
