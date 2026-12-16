#define NO_HEADER_STATIC
#include "r_local.h"
#include "com_math.h"
static __forceinline __int64 RB_Rdtsc() { __asm rdtsc }
#include "rb_backend.h"
#include "rb_tess.h"
#include <dxerr9.h>
#include "r_tess_dispatch.h"
#include "r_entity.h"
#include "r_sun_state.h"
GfxTessSurfaceFunction const rb_tessTable[SF_NUM_SURFACE_TYPES] = { RB_TessBad, RB_TessPoly, RB_TessBackEndEntity, RB_TessXModelSkinned, RB_TessXModelRigid, 0, RB_TessTriangles, 0 };
extern const float identityMatrix44[4][4]; void RB_EndSurface(); void RB_BeginSurface(const Material *material, int technique, int lightmap);
static void RB_SetVertex2D(int index, float x, float y, float s, float t, unsigned int color);
void RB_ChangeIndices(IDirect3DIndexBuffer9 *ib);
struct GfxBackEndData; GfxBackEndData *backEndData; __declspec(align(128)) GfxTess tess; __declspec(align(128)) r_backEndGlobals_t backEnd;

#include "rb_commands.h"
void RB_SetViewport(const GfxViewport *viewport); void R_QuantizeCachedColor(const float *color, byte *out);
#pragma warning(disable: 4035)
static void RB_FinishGpuFence(); static void R_InsertGpuFence(); static void RB_AbandonGpuFence();
static void RB_AdaptiveGpuSyncFinal(); static void RB_BeginBenchmarkGpu(LARGE_INTEGER *time); static void RB_EndBenchmarkGpu(LARGE_INTEGER *time);
static void RB_BeginScene(); static void RB_SetFrustumConstants(); extern const dvar_t *r_glow; extern const dvar_t *r_fullbright; extern const dvar_t *r_showFbColorDebug;
extern const dvar_t *r_blur; void RB_InitSceneViewport(); void RB_InitBackendGlobalStructs();
static void RB_UpdateColorInternal(const float *floatColor, unsigned char *color); void RB_UpdateColor(const float *color_allies, const float *color_axis);
typedef unsigned int GfxColor;
struct GfxVertex { float xyzw[4]; float normal[3]; GfxColor color; float texCoord[2]; float binormal[3]; float tangent[3]; };
struct GfxVertexDx7 { float xyz[3]; float normal[3]; GfxColor color; float texCoord[2]; };
enum GfxPrimStatsTarget { GFX_PRIM_STATS_HUD = 8, GFX_PRIM_STATS_CODE = 10 }; // value names unknown
void RB_SetRenderTarget(GfxRenderTargetId target); void RB_UpdateViewportConstants();
void RB_DrawStretchPic(const Material *material, float x, float y, float w, float h, float s0, float t0, float s1, float t1, unsigned int color, GfxPrimStatsTarget statsTarget);
void RB_Set2D(); void MatrixIdentity44(float matrix[4][4]); void RB_ChangedWorldMatrix(float scale); void RB_SetMatricesForView(const GfxViewParms *viewParms);
void RB_TouchAllImages(); static void RB_SetVertex3D(int index, float x, float y, float z, float s, float t, const GfxColor *color);
static void RB_SetVertex4D(int index, float x, float y, float z, float w, float s, float t, const GfxColor *color);
static void RB_SetLitVertex4D(int index, float x, float y, float z, float w, float nx, float ny, float nz, float s, float t, const GfxColor *color);
static double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end); void RB_Set3D();
static void RB_StretchRaw(int x, int y, int w, int h, int cols, int rows, const byte *data);
#include "r_permanent.h"
#include <math.h>
extern const dvar_t *sc_blur; extern const dvar_t *r_distortion;
IDirect3DSurface9 *Image_GetSurface(GfxImage *image);
void RB_ProjectionMatrixChanged(); void RB_SetViewMatrix(const D3DMATRIX *matrix); struct GfxLineMaterialStateView { byte prefix[0x2c]; unsigned int stateBits[2]; };
void R_FlushStaticModelCache(); extern const dvar_t *r_textureMode; extern const dvar_t *r_anisotropy; extern const dvar_t *r_cosinePowerMapShift;
extern const dvar_t *r_outdoorFeather; extern const dvar_t *r_aaAlpha; void RB_DecideDefaultSamplerState(); void RB_SetAnisotropy();
void RB_SetAlphaAntiAliasingState(int stateBits0); void RB_CopyBackBufferToSurface(GfxImage *image); static void RB_BlurShadowPass(float minCoord, float maxCoord);
static void RB_DrawTriangles(const Material *material, int technique, short indexCount, const unsigned short *indices, short vertexCount, const float (*xyzw)[4], const float (*normals)[3], const GfxColor *colors, const float (*texCoords)[2]);
static void RB_DrawPoints2D(const GfxCmdDrawPoints *cmd); static void RB_DrawPoints3D(const GfxCmdDrawPoints *cmd);
void RB_DrawLines2D(int count, int width, const GfxPointVertex *verts); void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest);
void RB_EndFrame(); static void RB_UpdateBackEndDvarOptions();
#include "r_font.h"
const Material *Material_FromHandle(struct Material *handle);
union GfxColorArg { GfxColor packed; unsigned char array[4]; };
struct GfxCmdDrawText { GfxCmdHeader header; float x, y; Font_s *font; float xScale, yScale; GfxColorArg color; int style, cursorPos; char cursor; int maxChars; char text[3]; };
struct GfxCmdDrawTextInSpace { GfxCmdHeader header; float org[3]; Font_s *font; float xPixelStep[3], yPixelStep[3]; unsigned int color; char text[4]; };
void RB_TessEntity(const GfxEntity *ent); struct GfxDrawSurf { unsigned int sort; const surfaceType_t *surface; };
struct GfxDrawMaterialView { byte beforeState[0x2c]; unsigned int stateBits[2]; unsigned short textureCount, constantCount; struct TechniqueSet { const char *name; const void *techniques[34]; } *techniqueSet; };
enum GfxFogOffset { FOG_OFFSET_NONE, FOG_OFFSET_LINEAR, FOG_OFFSET_EXP, FOG_OFFSET_COUNT };
GfxFogOffset RB_FogOffset();
extern const dvar_t *r_depthPrepassModels, *r_drawDecals; void RB_PushMatrixStack(); void RB_PopMatrixStack(); void RB_SetDepthRange(float nearValue, float farValue);
void RB_SetDepthHackNearClip(float nearClip); void RB_UpdateViewport(); void MatrixSet44(float out[4][4], const vec3_t origin, const vec3_t axis[3], float scale);
struct GfxCmdSunView { GfxCmdHeader header; int viewIndex; };
void RB_DrawSun(int viewIndex); void RB_DrawSunPostEffects(int viewIndex); extern const dvar_t *r_glowRadius[2], *r_glowSkyBleedIntensity[2], *r_glowBloomIntensity[2];
extern const dvar_t *r_glowBloomCutoff, *r_glowBloomDesaturation, *r_showFloatZDebug, *sc_showDebug; void RB_GlowFilterImage(float radius[2]);
void RB_GaussianFilterImage(float radius, GfxRenderTargetId target); struct GfxPostWorldView { byte beforeSky[0x20]; GfxImage *skyImage; };
struct GfxCmdLatePost { GfxCmdHeader header; float blurRadius; };
typedef void (*GfxRenderCommandFunction)(GfxRenderCommandExecState *state);


void RB_SetIndices(IDirect3DIndexBuffer9 *ib); void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1, unsigned int color);
static void RB_FullScreenColoredFilter(const Material *material, unsigned int color); void RB_FullScreenFilter(const Material *material);
void RB_ClearScreen(byte whichToClear, const float *color, float depth, byte stencil); void RB_FinishGpu();
static void RB_SetLineMaterialDepthBits(GfxLineMaterialStateView *material, unsigned int bits); static void RB_UpdateOutdoorFeather(); void RB_LookupColor(byte c, byte *color);
static void RB_DrawChar(const Material *material, float x, float y, float w, float h, const Glyph *glyph, unsigned int color);
static void RB_DrawCursor(const Material *material, char cursor, float x, float y, Font_s *font, float xScale, float yScale, GfxColor color);
static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, GfxColorArg color, int style, int cursorPos, char cursor);
static void RB_DrawCharInSpace(const Material *material, const float *org, const float *width, const float *height, const Glyph *glyph, GfxColor color);
void RB_DrawTextInSpace(const char *text, Font_s *font, const float *org, const float *xPixelStep, const float *yPixelStep, GfxColor color);

static void RB_SetMaterialTime(float time);
void RB_SetShadowLookupMatrix(const D3DMATRIX *matrix); void RB_SetProjectionMatrix(const D3DMATRIX *matrix); void RB_SetWorldMatrixForEntity(const GfxEntity *re); GfxCodeMatrix *RB_GetActiveWorldMatrix(); bool RB_GetViewport(GfxViewport *outViewport);
void RB_DrawEditorSurfs(int firstSurf, int surfCount); void R_DecomposeSort(unsigned int sortValue, int *entIndex, const Material **material, int *lmapIndex); static bool RB_IsGpuFinished(); static int RB_IsGpuFenceFinishedLocal(); static void RB_DrawEditorSurfsCmd(GfxRenderCommandExecState *execState);
static int RB_DrawSurfTechnique(int technique, int lightmap, int entityIndex);
static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int count, int technique, int order); static void RB_DrawResolvedChannelDebug();
static void RB_DrawFrameColorDebug(); static void RB_ShowShadowsDebug(); static void RB_ApplyGlowEffectPass(int index, GfxImage *image); static void RB_ApplyGlowEffect();
static int RB_GetGlowRadii(float radius[2]); static void RB_CalcGlowEffect(); static void RB_BlurScreen(float radius);
static void RB_ApplyLatePostEffects(float blurRadius); static float RB_BenchmarkRepeatedCalls(const Material *material, float width, float height, int count);
static float RB_TestFillPass2D(const Material *material); static float RB_TestFillPass3D(const Material *material, int technique); static void RB_TestFill();
static float RB_TestTransformStatic(); float RB_TestTransformSkinned(); static float RB_TestTransformDynamic(const Material *material); static void RB_TestTransform();
void RB_ExecuteRenderCommands(const void *data); void RB_RegisterBackendAssets(); void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w);
static void RB_GotoCmd(GfxRenderCommandExecState *state); static void RB_CallCmd(GfxRenderCommandExecState *state); static void RB_ReturnCmd(GfxRenderCommandExecState *state);
static void RB_SetMaterialColorCmd(GfxRenderCommandExecState *state); static void RB_SetRenderTargetCmd(GfxRenderCommandExecState *state); static void RB_SetViewportCmd(GfxRenderCommandExecState *state);
static void RB_StretchPicCmd(GfxRenderCommandExecState *state); static void RB_DrawFullScreenColoredQuadCmd(GfxRenderCommandExecState *state); static void RB_DrawQuadPicCmd(GfxRenderCommandExecState *state);
static void RB_StretchPicRotateCmd(GfxRenderCommandExecState *state); static void RB_SetLightPropertiesCmd(GfxRenderCommandExecState *state); static void RB_SetStencilRefValueCmd(GfxRenderCommandExecState *state);
static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *state); static void RB_SetClipPlanesCmd(GfxRenderCommandExecState *state); static void RB_BeginViewCmd(GfxRenderCommandExecState *state);
static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *state); static void RB_StretchRawCmd(GfxRenderCommandExecState *state); static void RB_ApplyEarlyPostEffectsCmd(GfxRenderCommandExecState *state);
static void RB_SaveScreenCmd(GfxRenderCommandExecState *state); static void RB_BlurShadowCookieCmd(GfxRenderCommandExecState *state); static void RB_BlendSavedScreenCmd(GfxRenderCommandExecState *state);
static void RB_StencilPlanesCmd(GfxRenderCommandExecState *state); static void RB_DrawTrianglesCmd(GfxRenderCommandExecState *state); static void RB_DrawPointsCmd(GfxRenderCommandExecState *state);
static void RB_DrawLinesCmd(GfxRenderCommandExecState *state); static void RB_ClearScreenCmd(GfxRenderCommandExecState *execState); static void RB_DrawTextCmd(GfxRenderCommandExecState *execState);
static void RB_DrawTextInSpaceCmd(GfxRenderCommandExecState *execState); static void RB_DrawSpriteCmd(GfxRenderCommandExecState *state); static void RB_DrawSurfsCmd(GfxRenderCommandExecState *state);
static void RB_DrawSunCmd(GfxRenderCommandExecState *state); static void RB_DrawSunPostEffectsCmd(GfxRenderCommandExecState *state); static void RB_ApplyLatePostEffectsCmd(GfxRenderCommandExecState *state);
GfxRenderCommandFunction const RB_RenderCommandTable[35] = { 0, RB_GotoCmd, RB_CallCmd, RB_ReturnCmd, RB_SetMaterialColorCmd, RB_SetLightPropertiesCmd, RB_SetStencilRefValueCmd, RB_StencilPlanesCmd, RB_SetClipPlanesCmd, RB_SetShadowCookieCmd, RB_SaveScreenCmd, RB_ClearScreenCmd, RB_BeginViewCmd, RB_SetViewportCmd, RB_SetRenderTargetCmd, RB_StretchPicCmd, RB_StretchPicRotateCmd, RB_StretchRawCmd, RB_DrawQuadPicCmd, RB_DrawSpriteCmd, RB_DrawFullScreenColoredQuadCmd, RB_DrawTextCmd, RB_DrawTextInSpaceCmd, RB_DrawSurfsCmd, RB_DrawSunCmd, RB_ApplyEarlyPostEffectsCmd, RB_ApplyLatePostEffectsCmd, RB_DrawSunPostEffectsCmd, RB_BlurShadowCookieCmd, RB_BlendSavedScreenCmd, RB_DrawPointsCmd, RB_DrawLinesCmd, RB_DrawTrianglesCmd, RB_TouchAllImagesCmd, RB_DrawEditorSurfsCmd };
extern const dvar_t *r_testFill, *r_testFillEnable, *r_testTransform; Bool Material_IsDefault(const Material *material);
void MatrixForViewer(float matrix[4][4], const vec3_t origin, const vec3_t axis[3]);
void InfinitePerspectiveMatrix(float matrix[4][4], float fovX, float fovY, float nearClip); extern int g_disableRendering; extern const dvar_t *r_skipBackEnd, *developer;
Bool R_RecoverLostDevice(); void RB_DrawDebug(const GfxViewParms *view); void RB_ChangeIndices(IDirect3DIndexBuffer9 *indices); void RB_ClearAllStreamSources();
Font_s *R_RegisterFont(const char *name, int imageTrack);
enum { TECHNIQUE_NONE = -1, TECHNIQUE_COUNT = 34 }; enum { GFX_DRAW_SURFS_ITER_FORWARD, GFX_DRAW_SURFS_ITER_BACKWARD };
void Image_RebuildCosinePowerMap(float shift); static float RB_GetBlurRadius(float blurRadius); static void RB_DrawDebugPostEffects();

void RB_SetIndices(IDirect3DIndexBuffer9 *ib)
{
    if (dxState.indexBuffer != ib)
        RB_ChangeIndices(ib);
}
static const GfxCmdHeader *RB_NextCmdHeader(const GfxCmdHeader *header)
{
    return (const GfxCmdHeader *)((const byte *)header + header->byteCount);
}

static void RB_AdvanceCmd(GfxRenderCommandExecState *execState)
{
    execState->cmd = RB_NextCmdHeader((const GfxCmdHeader *)execState->cmd);
}













































































void RB_Set2D()
{
    GfxViewport viewport;
    D3DMATRIX transform, identity;
    assert( !backEnd.projection2D );
    RB_EndTessSurface();
    backEnd.projection2D = 1;
    if (!RB_GetViewport(&viewport))
        return;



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











        R_DX_CALL(dx.device->SetTransform( (D3DTRANSFORMSTATETYPE)(0 + 256), &identity ));
        R_DX_CALL(dx.device->SetTransform( D3DTS_VIEW, &identity ));
        R_DX_CALL(dx.device->SetTransform( D3DTS_PROJECTION, &transform ));
    }
    RB_SetCodeConstantFromArgs(128 + 11, 0.0f, 0.0f, 1.0f, 1.0f);
    RB_SetCodeConstantFromArgs(128 + 12, 0.0f, 0.0f, 1.0f, 0.0f);
    RB_SetCodeConstantFromArgs(128 + 13, 1.0f, 0.0f, 0.0f, 0.0f);
    RB_SetCodeConstantFromArgs(128 + 14, 0.0f, 1.0f, 0.0f, 0.0f);
}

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
static void RB_SetVertex2D(int index, float x, float y, float s, float t, GfxColor color)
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
static void RB_SetVertex3D(int index, float x, float y, float z,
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
static void RB_SetVertex4D(int index, float x, float y, float z, float w,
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
static void RB_SetLitVertex4D(int index, float x, float y, float z, float w,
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














































void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, unsigned int color, GfxPrimStatsTarget statsTarget)
{
    if (!backEnd.projection2D)
        RB_Set2D();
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

void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1, unsigned int color)
{
    RB_DrawStretchPic(material, 0.0f, 0.0f, (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight, s0, t0, s1, t1, color, GFX_PRIM_STATS_CODE);
}

static void RB_FullScreenColoredFilter(const Material *material, unsigned int color)
{
    RB_DrawFullScreenColoredQuad(material, 0.0f, 0.0f, 1.0f, 1.0f, color);
}

void RB_FullScreenFilter(const Material *material)
{
    RB_FullScreenColoredFilter(material, 0xffffffff);
}






































































void RB_CopyBackBufferToSurface(GfxImage *image)
{
    IDirect3DSurface9 *imageSurface;
    assert( image );
    imageSurface = Image_GetSurface(image);




    assert( imageSurface );

    R_DX_CALL(dx.device->StretchRect( dxState.renderTargetSurface, 0, imageSurface, 0, D3DTEXF_LINEAR ));

    R_DX_CALL(imageSurface->Release());
}









static void RB_GotoCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdJump *cmd = (const GfxCmdJump *)execState->cmd;
    assert( cmd->nextCmd != NULL );
    execState->cmd = cmd->nextCmd;
}



static void RB_CallCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdJump *cmd;
    assertInt( execState->stackPos >= 0 && execState->stackPos < ARRAY_COUNT( execState->retCmd ), execState->stackPos );
    cmd = (const GfxCmdJump *)execState->cmd;
    execState->retCmd[execState->stackPos] = RB_NextCmdHeader(&cmd->header);
    ++execState->stackPos;
    execState->cmd = cmd->nextCmd;
}



static void RB_ReturnCmd(GfxRenderCommandExecState *execState)
{
    assertInt( execState->stackPos > 0, execState->stackPos );
    --execState->stackPos;
    execState->cmd = execState->retCmd[execState->stackPos];
    assert( execState->cmd );
}

static void RB_StretchPicCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStretchPic *cmd = (const GfxCmdStretchPic *)execState->cmd;
    RB_DrawStretchPic(cmd->material, cmd->x, cmd->y, cmd->w, cmd->h, cmd->s0, cmd->t0, cmd->s1, cmd->t1, cmd->color, GFX_PRIM_STATS_HUD);
    RB_AdvanceCmd(execState);
}




















static void RB_StretchPicRotateCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStretchPicRotate *cmd = (const GfxCmdStretchPicRotate *)execState->cmd;
    if (!backEnd.projection2D)
        RB_Set2D();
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
    RB_SetVertex2D(vertex, (centerX - stepX[0]) - stepY[0], (centerY - stepX[1]) - stepY[1], cmd->s0, cmd->t0, cmd->color);
    RB_SetVertex2D(vertex + 1, centerX + stepX[0] - stepY[0], centerY + stepX[1] - stepY[1], cmd->s1, cmd->t0, cmd->color);
    RB_SetVertex2D(vertex + 2, centerX + stepX[0] + stepY[0], centerY + stepX[1] + stepY[1], cmd->s1, cmd->t1, cmd->color);
    RB_SetVertex2D(vertex + 3, (centerX - stepX[0]) + stepY[0], (centerY - stepX[1]) + stepY[1], cmd->s0, cmd->t1, cmd->color);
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
    RB_SetVertex2D(vertex, cmd->verts[0][0], cmd->verts[0][1], 0.0f, 0.0f, cmd->color);
    RB_SetVertex2D(vertex + 1, cmd->verts[1][0], cmd->verts[1][1], 1.0f, 0.0f, cmd->color);
    RB_SetVertex2D(vertex + 2, cmd->verts[2][0], cmd->verts[2][1], 1.0f, 1.0f, cmd->color);
    RB_SetVertex2D(vertex + 3, cmd->verts[3][0], cmd->verts[3][1], 0.0f, 1.0f, cmd->color);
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
    RB_DrawFullScreenColoredQuad(cmd->material, cmd->s0, cmd->t0, cmd->s1, cmd->t1, cmd->color);
    RB_AdvanceCmd(execState);
}



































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

static void RB_StretchRawCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStretchRaw *cmd = (const GfxCmdStretchRaw *)execState->cmd;
    RB_StretchRaw(cmd->x, cmd->y, cmd->w, cmd->h, cmd->cols, cmd->rows, cmd->data);
    RB_AdvanceCmd(execState);
}

static void RB_SetMaterialTime(float time)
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

static bool RB_IsDecalHidden(const GfxDrawMaterialView *view)
{
    if (!r_drawDecals->current.enabled && (view->stateBits[1] & 0x30))
        return true;
    return false;
}

static bool RB_HasTechnique(const GfxDrawMaterialView *view, int technique)
{
    if (technique == -1)
        return false;
    if (view->techniqueSet->techniques[technique])
        return true;
    return false;
}
















































static void RB_RenderDrawSurfList(GfxDrawSurf *drawSurfs, int count, int techType, int order)
{
    // entity types whose vertices already use world coordinates
    static const Bool refEntIsInWorldSpace[10] = {0,0,0,0,1,1,0,1,1,1};
    const Material *material, *prevMaterial;
    int entityIndex, prevEntityIndex, lmapIndex, prevLmapIndex, actualTechType, prevTechType;
    bool ignored, worldSpace, prevWorldSpace, mergeable;
    unsigned int prevSort;
    int depthRange, newDepthRange, step, remaining;
    float materialTime, prevMaterialTime;
    GfxDrawSurf *drawSurf;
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













        sanityInt( order == GFX_DRAW_SURFS_ITER_BACKWARD, order );
        drawSurf = &drawSurfs[count - 1];
        step = -1;
    }
    for (remaining = count; remaining > 0; --remaining, drawSurf += step)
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






        assertInt( actualTechType >= TECHNIQUE_NONE && actualTechType < TECHNIQUE_COUNT, actualTechType );
        ignored = RB_IsDecalHidden((const GfxDrawMaterialView *)material) || !RB_HasTechnique((const GfxDrawMaterialView *)material, actualTechType);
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












            assert( backEnd.worldEntity.materialTime == 0 );
            assert( backEnd.worldEntity.renderFxFlags == 0 );
            if (entityIndex == 2046)
            {
                backEnd.currentEntity = &backEnd.worldEntity;
                backEnd.currentEntityLighting = 0;
            }
            else
            {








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






    sanity( backEnd.codeMatrixStackLevel == 0 );
    backEnd.currentEntity = 0;
    backEnd.currentEntityLighting = 0;
}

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

static void RB_DrawSunCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSunView *cmd = (const GfxCmdSunView *)execState->cmd;
    RB_DrawSun(cmd->viewIndex);
    RB_AdvanceCmd(execState);
}







































































static void RB_SetShadowCookieCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetShadowCookie *cmd;
    float width, height;
    RB_EndTessSurface();
    cmd = (const GfxCmdSetShadowCookie *)execState->cmd;
    RB_SetShadowLookupMatrix((const D3DMATRIX *)cmd->shadowLookupMatrix);
    width = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    height = (float)dx.renderTargets[R_RENDERTARGET_SHADOWCOOKIE].width;
    assertFloat( width > 0, width );
    assertFloat( height > 0, height );
    RB_SetCodeConstantFromArgs(128 + 44, width, height, 1.0f / width, 1.0f / height);
    RB_SetCodeConstantFromArgs(128 + 45, 0.0f, 0.0f, 0.0f, cmd->fade);
    RB_AdvanceCmd(execState);
}







static void RB_SetStencilRefValueCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetStencilRefValue *cmd = (const GfxCmdSetStencilRefValue *)execState->cmd;
    RB_EndTessSurface();
    if (dxState.stencilRefValue != cmd->refValue)
    {
        R_DX_CALL(dx.device->SetRenderState( D3DRS_STENCILREF, cmd->refValue ));
        dxState.stencilRefValue = cmd->refValue;
    }
    RB_AdvanceCmd(execState);
}










static void RB_StencilPlanesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdStencilPlanes *cmd = (const GfxCmdStencilPlanes *)execState->cmd;
    sanity( !backEnd.projection2D );
    RB_SetTessTechnique(rgp.stencilPlaneMaterial, 3, 31);
    const GfxColor white = 0xffffffff;
    for (int plane = 0; plane < cmd->planeCount; ++plane)
    {
        RB_CheckOverflow(4, 6);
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
        R_DX_CALL(dx.device->SetRenderState( D3DRS_CLIPPLANEENABLE, (1 << cmd->clipPlaneCount) - 1 ));
        dxState.clipPlaneCount = cmd->clipPlaneCount;
    }

    for (int planeIndex = 0; planeIndex < cmd->clipPlaneCount; ++planeIndex)
        R_DX_CALL(dx.device->SetClipPlane( planeIndex, cmd->clipPlanes[planeIndex] ));
    RB_AdvanceCmd(execState);
}










void RB_ClearScreen(byte whichToClear, const float *color, float depth, byte stencil)
{
    GfxViewport viewport;
    DWORD clearFlags;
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
    GfxColorArg nativeColor;
    R_QuantizeCachedColor(color, (byte *)&nativeColor);






    R_DX_CALL(dx.device->Clear( 0, 0, clearFlags, nativeColor.packed, depth, stencil ));
    }
}

static void RB_ClearScreenCmd(GfxRenderCommandExecState *execState)
{
	const GfxCmdClearScreen *cmd = (const GfxCmdClearScreen *)execState->cmd;
	RB_ClearScreen(cmd->whichToClear, cmd->color, cmd->depth, cmd->stencil);
	const GfxCmdHeader *header = (const GfxCmdHeader *)execState->cmd;
	execState->cmd = (const byte *)header + header->byteCount;
}

static void RB_DrawResolvedChannelDebug()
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

static void RB_DrawFrameColorDebug()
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















































































































































static void RB_ApplyGlowEffectPass(int glowParmsIndex, GfxImage *image)
{
    float sky, bloom;
    const Material *material;
    assertInt( glowParmsIndex >= 0 && glowParmsIndex < 2, glowParmsIndex );
    assert( rgp.world );
    if (((const GfxPostWorldView *)rgp.world)->skyImage)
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







static void RB_ApplyGlowEffect()
{
    int index, pass;
    assert( r_rendererInUse->current.integer == GFX_RENDERER_DX9 );

    assert( dxState.renderTargetSurface == dx.renderTargets[R_RENDERTARGET_FRAME_BUFFER].colorSurface );
    index = backEnd.glowIndexFirst;
    for (pass = 0; pass < backEnd.glowCount; ++pass)
    {
        RB_ApplyGlowEffectPass(index, backEnd.glowImage[pass]);



        assertInt( backEnd.glowCount <= 2, backEnd.glowCount );
        index = 1 - index;
    }
    backEnd.glowCount = 0;
}





static int RB_GetGlowRadii(float radius[2])
{
    assert( rgp.world );
    radius[0] = 0.0f;
    if (r_glowBloomIntensity[0]->current.value > 0.0f || (((const GfxPostWorldView *)rgp.world)->skyImage && r_glowSkyBleedIntensity[0]->current.value > 0.0f))
        radius[0] = r_glowRadius[0]->current.value;
    radius[1] = 0.0f;
    if (r_glowBloomIntensity[1]->current.value > 0.0f || (((const GfxPostWorldView *)rgp.world)->skyImage && r_glowSkyBleedIntensity[1]->current.value > 0.0f))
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

static void RB_BlurScreen(float radius)
{
    float minimum = GetVirtualWidthFromRealWidth(3.0f);
    GfxColorArg color;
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


static bool RB_UsingBlur(float blurRadius)
{
    if (r_rendererInUse->current.integer != 2 && (r_blur->current.value > 0.0f || blurRadius > 0.0f))
        return true;
    return false;
}

static Bool RB_NeedsGlow()
{
    if (r_rendererInUse->current.integer == 2)
        return 0;
    if (!dx.hasSeparateAlphaBlend)
        return 0;
    return r_glow->current.enabled && !r_fullbright->current.enabled ? 1 : 0;
}


























































static void RB_DrawDebugPostEffects()
{
    assert( r_showFbColorDebug );
    assert( r_showFloatZDebug );
    assert( sc_showDebug );
    if (r_showFbColorDebug->current.integer == 1)
        RB_DrawFrameColorDebug();
    else if (r_rendererInUse->current.integer != 2)
    {
        if (r_showFbColorDebug->current.integer == 2)
            RB_DrawResolvedChannelDebug();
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























































static float RB_GetBlurRadius(float blurRadius)
{
    float blurRadiusFinal = sqrtf(r_blur->current.value * r_blur->current.value + blurRadius * blurRadius);
    sanityFloat( blurRadiusFinal >= 0.0f, blurRadiusFinal );
    return blurRadiusFinal;
}





















static bool RB_NeedsSceneCopy()
{
    if (RB_NeedsGlow())
        return true;
    return false;
}
static void RB_ApplyLatePostEffects(float viewBlurRadius)
{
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









        sanityFloat( blurRadius > 0.0f, blurRadius );
        RB_BlurScreen(blurRadius);
    }
}

static void RB_DrawSunPostEffectsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSunView *cmd = (const GfxCmdSunView *)execState->cmd;
    RB_EndTessSurface();
    RB_DrawSunPostEffects(cmd->viewIndex);
    RB_AdvanceCmd(execState);
}

static void RB_ApplyLatePostEffectsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdLatePost *cmd = (const GfxCmdLatePost *)execState->cmd;
    RB_EndTessSurface();
    GfxRenderTargetId target = dxState.renderTargetId;
    backEnd.resolvedSceneTarget = R_RENDERTARGET_NONE;
    if (RB_NeedsSceneCopy())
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
    assert( cmd->fadeMsec > 0 );
    RB_EndTessSurface();
    if (!backEnd.projection2D)
        RB_Set2D();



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
        RB_CheckOverflow(4, 6);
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
        RB_SetVertex4D(tess.vertexCount, xyz[0] - offset[0], xyz[1] - offset[1], xyz[2], xyz[3], 0.0f, 0.0f, (const GfxColor *)v->color);
        RB_SetVertex4D(tess.vertexCount + 1, xyz[0] - offset[0], xyz[1] + offset[1], xyz[2], xyz[3], 0.0f, 1.0f, (const GfxColor *)v->color);
        RB_SetVertex4D(tess.vertexCount + 2, xyz[0] + offset[0], xyz[1] + offset[1], xyz[2], xyz[3], 1.0f, 1.0f, (const GfxColor *)v->color);
        RB_SetVertex4D(tess.vertexCount + 3, xyz[0] + offset[0], xyz[1] - offset[1], xyz[2], xyz[3], 1.0f, 0.0f, (const GfxColor *)v->color);
        tess.vertexCount += 4;









    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
}

static void RB_DrawPointsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawPoints *cmd = (const GfxCmdDrawPoints *)execState->cmd;
    if (backEnd.projection2D)
        RB_DrawPoints2D(cmd);
    else
        RB_DrawPoints3D(cmd);
    RB_AdvanceCmd(execState);
}

void RB_DrawLines2D(int count, int width, const GfxPointVertex *verts)
{
    RB_SetTessTechnique(rgp.whiteMaterial, 3, 31);
    for (int lineIndex = 0; lineIndex < count; ++lineIndex)
    {
        const GfxColor *color1 = (const GfxColor *)verts[2 * lineIndex + 1].color;
        const GfxColor *color0 = (const GfxColor *)verts[2 * lineIndex].color;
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

























static void RB_SetLineMaterialDepthBits(GfxLineMaterialStateView *mtl, unsigned int bits)
{
    assert( mtl );
    mtl->stateBits[1] = (mtl->stateBits[1] & ~0xeu) | bits;
}

void RB_DrawLines3D(int count, int width, const GfxPointVertex *verts, bool depthTest)
{
    D3DMATRIX identity;
    const float *transform; const GfxPointVertex *v[2];
    float invWidth, invHeight, xyz[2][4], delta[2], offset[2][2];
    int lineIndex;
    RB_SetTessTechnique(rgp.lineMaterial, 3, 31);
    if (!depthTest)
        RB_SetLineMaterialDepthBits((GfxLineMaterialStateView *)rgp.lineMaterial, 2);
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
        RB_SetVertex4D(tess.vertexCount, xyz[0][0] - offset[0][0], xyz[0][1] - offset[0][1], xyz[0][2], xyz[0][3], 0.0f, 0.0f, (const GfxColor *)v[0]->color);
        RB_SetVertex4D(tess.vertexCount + 1, xyz[1][0] - offset[1][0], xyz[1][1] - offset[1][1], xyz[1][2], xyz[1][3], 0.0f, 1.0f, (const GfxColor *)v[1]->color);
        RB_SetVertex4D(tess.vertexCount + 2, xyz[1][0] + offset[1][0], xyz[1][1] + offset[1][1], xyz[1][2], xyz[1][3], 1.0f, 1.0f, (const GfxColor *)v[1]->color);
        RB_SetVertex4D(tess.vertexCount + 3, xyz[0][0] + offset[0][0], xyz[0][1] + offset[0][1], xyz[0][2], xyz[0][3], 1.0f, 0.0f, (const GfxColor *)v[0]->color);
        tess.vertexCount += 4;
    }
    RB_EndSurface();
    RB_SetMatricesForView(backEnd.viewParms);
    if (!depthTest)
        RB_SetLineMaterialDepthBits((GfxLineMaterialStateView *)rgp.lineMaterial, 4);



}

static void RB_DrawLinesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawLines *cmd = (const GfxCmdDrawLines *)execState->cmd;
    if (backEnd.projection2D)
        RB_DrawLines2D(cmd->lineCount, cmd->width, cmd->verts);
    else
        RB_DrawLines3D(cmd->lineCount, cmd->width, cmd->verts, true);
    RB_AdvanceCmd(execState);




}

static void RB_DrawTriangles(const Material *material, int techType, short indexCount,
    const unsigned short *indices, short vertexCount, const float (*xyzw)[4],
    const float (*normals)[3], const GfxColor *colors, const float (*texCoords)[2])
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
    RB_DrawTriangles(cmd->material, cmd->techType, cmd->indexCount, indices, cmd->vertexCount,
        (const float (*)[4])positions, (const float (*)[3])normals,
        (const GfxColor *)colors, (const float (*)[2])texCoords);
    RB_AdvanceCmd(execState);
}

static void RB_TouchAllImagesCmd(GfxRenderCommandExecState *execState)
{
    RB_TouchAllImages();
    RB_AdvanceCmd(execState);
}
struct GfxCmdDrawEditorSurfs { GfxCmdHeader header; int firstSurf, surfCount; };
// Original name unknown
static void RB_DrawEditorSurfsCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdDrawEditorSurfs *cmd = (const GfxCmdDrawEditorSurfs *)execState->cmd;
    RB_DrawEditorSurfs(cmd->firstSurf, cmd->surfCount);
    RB_AdvanceCmd(execState);
}

static void RB_SetMaterialColorCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetMaterialColor *cmd = (const GfxCmdSetMaterialColor *)execState->cmd;
    RB_EndTessSurface();
    RB_SetCodeConstantVec4(128 + 27, cmd->color);
    RB_AdvanceCmd(execState);
}
















































































static void RB_SetLightPropertiesCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetLightProperties *cmd = (const GfxCmdSetLightProperties *)execState->cmd;
    RB_EndTessSurface();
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

static void RB_SetRenderTargetCmd(GfxRenderCommandExecState *execState)
{
    const GfxCmdSetRenderTarget *cmd = (const GfxCmdSetRenderTarget *)execState->cmd;
    RB_EndTessSurface();
    RB_SetRenderTarget(cmd->renderTargetId);
    RB_AdvanceCmd(execState);
}

































































































































































































































static void RB_SetFrustumConstants()
{
    const D3DMATRIX *mtx = &backEnd.viewParms->inverseViewProjectionMatrix;
    float scale;
    assertFloat( I_fabs( mtx->_14 ) < 1.0e-5f * mtx->_44, mtx->_14 );
    assertFloat( I_fabs( mtx->_24 ) < 1.0e-5f * mtx->_44, mtx->_24 );
    assert( mtx->_44 != 0 );
    scale = 1.0f / mtx->_44;
    RB_SetCodeConstantFromArgs(128 + 15, scale * mtx->_41 - backEnd.viewParms->origin[0], scale * mtx->_42 - backEnd.viewParms->origin[1], scale * mtx->_43 - backEnd.viewParms->origin[2], 0.0f);
    scale = scale + scale;
    RB_SetCodeConstantFromArgs(128 + 16, scale * mtx->_11, scale * mtx->_12, scale * mtx->_13, 0.0f);
    RB_SetCodeConstantFromArgs(128 + 17, -(scale * mtx->_21), -(scale * mtx->_22), -(scale * mtx->_23), 0.0f);
}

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
    assertInt( cmd->viewport.width > 0, cmd->viewport.width );
    assertInt( cmd->viewport.height > 0, cmd->viewport.height );
    RB_EndTessSurface();
    backEnd.sceneViewport = cmd->viewport;
    backEnd.viewportIsDirty = 1;
    RB_UpdateViewportConstants();
    RB_AdvanceCmd(execState);
}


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

static void RB_DrawChar(const Material *material, float x, float y, float w, float h, const Glyph *glyph, unsigned int color)
{
    RB_DrawStretchPic(material, x, y, w, h, glyph->s0, glyph->t0, glyph->s1, glyph->t1, color, GFX_PRIM_STATS_HUD);
}





















static void RB_DrawCursor(const Material *material, char cursor, float x, float y,
    Font_s *font, float xScale, float yScale, GfxColor color)
{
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







static void RB_DrawTextWithCursor(const char *text, int maxChars, Font_s *font,
    float x, float y, float xScale, float yScale, GfxColorArg color,
    int style, int cursorPos, char cursor)
{
    const Material *material;
    GfxColorArg newColor;
    GfxColor black;
    Glyph *glyph;
    float startX, xOffset, yOffset, offset;
    int count;
    unsigned int letter;
    byte rgba[4];
    assert( text );
    assert( font );
    newColor = color;
    black = color.array[3] << 24;
    material = Material_FromHandle(font->material);









    assert( material );
    x -= xScale * 0.5f;
    y -= yScale * 0.5f;
    startX = x;
    xOffset = 0.0f;
    count = 0;
    while (*text && maxChars)
    {
        letter = ri.SEH_ReadCharFromString(&text, 0);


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

void RB_DrawText(const char *text, Font_s *font, float x, float y, GfxColorArg color)
{
    RB_DrawTextWithCursor(text, 0x7fffffff, font, x, y, 1.0f, 1.0f, color, 0, -1, 0);
}

static void RB_DrawCharInSpace(const Material *material, const float *org,
    const float *width, const float *height, const Glyph *glyph, GfxColor color)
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
    const Material *material;
    unsigned int letter;
    Glyph *glyph;
    float start[3], pos[3], width[3], height[3];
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
    RB_DrawTextInSpace(cmd->text, cmd->font, cmd->org, cmd->xPixelStep, cmd->yPixelStep, cmd->color);
    RB_AdvanceCmd(execState);
}

















static bool RB_IsGpuFinished()
{
    HRESULT hr;
    bool finished;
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

static int RB_IsGpuFenceFinishedLocal();

static void RB_FinishGpuFence()
{
    while (!RB_IsGpuFenceFinishedLocal())
        ;
}









static void R_InsertGpuFence()
{
    assert( !dx.flushGpuQueryCount );

    assert( dx.flushGpuQuery );
    R_DX_CALL(dx.flushGpuQuery->Issue( (1 << 0) ));
    dx.flushGpuQueryIssued = 1;
    ++dx.flushGpuQueryCount;
}

int RB_GpuSyncDelay()
{
	return dx.gpuSyncDelay;
}





static void RB_AbandonGpuFence()
{
    assert( dx.flushGpuQuery );
    assert( dx.flushGpuQueryIssued );
    assert( dx.flushGpuQueryCount == 1 );
    dx.flushGpuQueryIssued = 0;
    --dx.flushGpuQueryCount;
}

static void RB_AdaptiveGpuSyncFinal()
{
    __int64 startTime;
    int waitedTime;
    if (RB_IsGpuFenceFinishedLocal())
    {
        dx.gpuSyncDelay = I_ClampNonNegative(dx.gpuSyncDelay - 20000) / 128 * 127;
        return;
    }
    startTime = RB_Rdtsc();
    while (!RB_IsGpuFenceFinishedLocal())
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








static int RB_IsGpuFenceFinishedLocal()
{
    if (!dx.flushGpuQueryIssued)
    {
        assert( !dx.flushGpuQueryCount );
        return true;
    }

    assert( dx.flushGpuQueryCount == 1 );
    if (!RB_IsGpuFinished())
        return false;
    dx.flushGpuQueryIssued = 0;


    assert( !dx.flushGpuQueryCount );
    return true;
}

void RB_FinishGpu()
{
	RB_FinishGpuFence();
	R_InsertGpuFence();
	RB_FinishGpuFence();
}



















static void RB_BeginBenchmarkGpu(LARGE_INTEGER *time)
{
    RB_FinishGpuFence();
    R_InsertGpuFence();
    RB_FinishGpuFence();
    QueryPerformanceCounter(time);
    assert( !dx.inScene );
    dx.inScene = 1;
    R_DX_CALL(dx.device->BeginScene());
}


static void RB_EndBenchmarkGpu(LARGE_INTEGER *time)
{
    assert( dx.inScene );
    R_DX_CALL(dx.device->EndScene());
    dx.inScene = 0;
    RB_FinishGpuFence();
    R_InsertGpuFence();
    RB_FinishGpuFence();
    QueryPerformanceCounter(time);
}

static double RB_BenchmarkSeconds(const LARGE_INTEGER *start, const LARGE_INTEGER *end)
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

static float RB_TestFillPass2D(const Material *material)
{
    return RB_BenchmarkRepeatedCalls(material, (float)dxState.renderTargetWidth, (float)dxState.renderTargetHeight,
        r_testFill->current.integer) * 0.016666668f;
}

static float RB_TestFillPass3D(const Material *material, int technique)
{
    vec3_t origin = {0.0f, 0.0f, 0.0f};
    vec3_t axis[3] = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}};
    D3DMATRIX view, projection;
    LARGE_INTEGER start, end;
    int count, index;
    GfxColor color;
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


static void RB_TestFill()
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

static float RB_TestTransformStatic()
{
    return 0.0f;
}

float RB_TestTransformSkinned()
{
    return 0.0f;
}

static float RB_TestTransformDynamic(const Material *material)
{
    float rate = RB_BenchmarkRepeatedCalls(material, 0.0f, 0.0f, 1362);
    return rate / 60.0f;
}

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











































































































































































static void RB_BeginScene()
{
    if (dx.gpuSync == 1)
    {
        RB_FinishGpuFence();
        R_InsertGpuFence();
    }
    assert( dx.device );
    assert( !dx.inScene );
    dx.inScene = 1;
    R_DX_CALL(dx.device->BeginScene());
    backEnd.frameCount++;
}






























void RB_EndFrame()
{
    HRESULT result;
    assertInt( dx.targetWindowIndex >= 0 && dx.targetWindowIndex < dx.windowCount, dx.targetWindowIndex );
    result = dx.windows[dx.targetWindowIndex].swapChain->Present(0, 0, 0, 0, 0);
    if (result < 0)
    {
        if (result != D3DERR_DEVICELOST)
            R_Error(ERR_FATAL, "Direct3DDevice9::Present failed: %s\n", R_ErrorDescription(result));
        dx.deviceLost = 1;
    }
    dx.dynamicIndexBuffer->used = 0;
    backEnd.projection2D = 0;
}

static void RB_UpdateOutdoorFeather()
{
    float feather = r_outdoorFeather->current.value;
    RB_SetCodeConstantFromArgs(128 + 50, feather, feather, feather, feather);
}

static void RB_UpdateBackEndDvarOptions()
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
        sanity( !dx.deviceLost );
    }
    backEndData = (GfxBackEndData *)data;
    RB_UpdateBackEndDvarOptions();
    RB_BeginScene();
    if (touchImages)
        RB_TouchAllImages();
    if (!r_skipBackEnd->current.enabled)
    {












        assert( !tess.indexCount );
        assert( !tess.optimizedIndexCount );
        execState.cmd = (const byte *)backEndData + 0x16bfcc;
        execState.stackPos = 0;
        for (;;)
        {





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




        R_DX_CALL(dx.device->Clear( 0, 0, 0x00000001l, 0, 0, 0 ));
    }
    RB_EndTessSurface();
    if (backEnd.viewParms && developer->current.integer)
        RB_DrawDebug(backEnd.viewParms);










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

void RB_InitBackendGlobalStructs()
{
    memset(&backEnd, 0, sizeof(backEnd));
    backEnd.worldEntity.reType = (refEntityType_t)3;
    backEnd.resolvedPostSunTarget = R_RENDERTARGET_NONE;
    backEnd.resolvedSceneTarget = R_RENDERTARGET_NONE;
    RB_InitSceneViewport();
}

void RB_RegisterBackendAssets()
{
	backEnd.debugFont = R_RegisterFont("fonts/smalldevfont", 1);
}





































































































































































































void RB_SetCodeConstantFromArgs(int constant, float x, float y, float z, float w)
{
    assert( RB_IsStateChangeSafe() );
    assertInt( constant > CONST_SRC_FIRST_FROM_CODE && constant < CONST_SRC_FIRST_MATRIX, constant );
    float *dest = backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE];
    dest[0] = x;
    dest[1] = y;
    dest[2] = z;
    dest[3] = w;
}
