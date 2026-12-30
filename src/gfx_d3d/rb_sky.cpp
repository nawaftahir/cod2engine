#include "r_local.h"
#include "gfx.h"

SunFlareDynamic sunFlareArray[GFX_MAX_CLIENT_VIEWS];

extern const float identityMatrix44[4][4];
extern const dvar_t *r_drawSun;
void RB_BeginSurface(const Material *material, int technique, int lightmap);
void RB_Set3D();
void RB_PushMatrixStack();
void RB_PopMatrixStack();
void RB_SetProjectionMatrix(const D3DMATRIX *matrix);
void RB_SetViewMatrix(const D3DMATRIX *matrix);
void RB_SetViewMatrixForWDx7(float w);
extern vidConfig_t vidConfig;

void RB_ClearScreen(byte which, const float *color, float depth, byte stencil);
void RB_EndSurface();
#ifdef GFX_TOOLS
void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, unsigned int color, GfxPrimStatsTarget statsTarget);
#else
void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, unsigned int color);
void RB_FullScreenColoredFilter(const Material *material, unsigned int color);
void RB_ProjectionMatrixChanged();
void RB_UpdateColor(const float *color_allies, const float *color_axis);
#endif
void RB_DrawFullScreenColoredQuad(const Material *material, float s0, float t0, float s1, float t1, unsigned int color);
void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);
extern "C" void MatrixIdentity44(float out[4][4]);

#ifdef GFX_TOOLS
static float R_UpdateOverTime(float current, float goal, int iFadeInTime, int iFadeOutTime, int frametime);
static GfxVertexDx7 *RB_SetTessQuadDx7(GfxColor color);
static GfxVertex *RB_SetTessQuad(GfxColor color);
static float RB_GetSunSampleRectRelativeArea(int width, int height);
#else
inline void RB_EndTessSurface()
{
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
}

inline void RB_SetTessTechnique(const Material *material, int techType, int lmapIndex)
{
    if (tess.material != material || tess.techType != techType)
    {
        RB_EndTessSurface();
        RB_BeginSurface(material, techType, lmapIndex);
    }
}

int RB_CalcSunSpriteSamples()
{
    IDirect3DQuery9 *occlusionQuery = sunFlareArray[0].sunQuery[0];
    if (!occlusionQuery)
        return 0;
#line 68
    R_DX_CALL(dx.device->BeginScene());
    RB_ClearScreen(2, colorWhite, 1.0f, 0);
    R_DX_CALL(occlusionQuery->Issue( (1 << 1) ));
    RB_DrawStretchPic(rgp.whiteMaterial,
        0.0f, 0.0f, 16.0f, 16.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0xffffffff);
    RB_EndSurface();
    R_DX_CALL(occlusionQuery->Issue( (1 << 0) ));
    R_DX_CALL(dx.device->EndScene());
    DWORD sampleCount;
    HRESULT result = occlusionQuery->GetData(&sampleCount, sizeof(sampleCount), 1);
    while (result == S_FALSE)
    {
        Sleep(0);
        result = occlusionQuery->GetData(&sampleCount, sizeof(sampleCount), 1);
    }
    if (result != S_OK)
        return 256;
    return sampleCount;
}
#endif


float R_UpdateOverTime(float current, float goal, int iFadeInTime, int iFadeOutTime, int frametime)
{
#line 100
    assertInt( frametime >= 0, frametime );
    assertInt( iFadeInTime >= 0, iFadeInTime );
    assertInt( iFadeOutTime >= 0, iFadeOutTime );
    if (current < goal)
    {
        if (iFadeInTime <= 0)
            return goal;
        current = (float)frametime / (float)iFadeInTime + current;
        if (current > goal)
            return goal;
    }
    else if (current > goal)
    {
        if (iFadeOutTime <= 0)
            return goal;
        current = current - (float)frametime / (float)iFadeOutTime;
        if (current < goal)
            return goal;
    }
    return current;
}

GfxVertexDx7 *RB_SetTessQuadDx7(GfxColor color)
{
    unsigned short vertCount;
    GfxVertexDx7 *v;

#line 133
    assert( tess.vertexCount == 0 );
    assert( tess.indexCount == 0 );
    vertCount = (unsigned short)tess.vertexCount;
    tess.indices[tess.indexCount] = vertCount + 3;
    tess.indices[tess.indexCount + 1] = vertCount;
    tess.indices[tess.indexCount + 2] = vertCount + 2;
    tess.indices[tess.indexCount + 3] = vertCount + 2;
    tess.indices[tess.indexCount + 4] = vertCount;
    tess.indices[tess.indexCount + 5] = vertCount + 1;
    v = (GfxVertexDx7 *)tess.verts + vertCount;
    v[0].normal[0] = 0.0f;
    v[0].normal[1] = 0.0f;
    v[0].normal[2] = 1.0f;
    v[0].texCoord[0] = 0.0f;
    v[0].texCoord[1] = 0.0f;
    v[0].color = color;
    v[1].normal[0] = 0.0f;
    v[1].normal[1] = 0.0f;
    v[1].normal[2] = 1.0f;
    v[1].texCoord[0] = 1.0f;
    v[1].texCoord[1] = 0.0f;
    v[1].color = color;
    v[2].normal[0] = 0.0f;
    v[2].normal[1] = 0.0f;
    v[2].normal[2] = 1.0f;
    v[2].texCoord[0] = 1.0f;
    v[2].texCoord[1] = 1.0f;
    v[2].color = color;
    v[3].normal[0] = 0.0f;
    v[3].normal[1] = 0.0f;
    v[3].normal[2] = 1.0f;
    v[3].texCoord[0] = 0.0f;
    v[3].texCoord[1] = 1.0f;
    v[3].color = color;
    tess.vertexCount += 4;
    tess.indexCount += 6;
    return v;
}

GfxVertex *RB_SetTessQuad(GfxColor color)
{
    unsigned short vertCount;
    GfxVertex *v;
    assert( tess.vertexCount == 0 );
    assert( tess.indexCount == 0 );
    vertCount = (unsigned short)tess.vertexCount;
    tess.indices[tess.indexCount] = vertCount + 3;
    tess.indices[tess.indexCount + 1] = vertCount;
    tess.indices[tess.indexCount + 2] = vertCount + 2;
    tess.indices[tess.indexCount + 3] = vertCount + 2;
    tess.indices[tess.indexCount + 4] = vertCount;
    tess.indices[tess.indexCount + 5] = vertCount + 1;
    v = (GfxVertex *)tess.verts + vertCount;
    v[0].normal[0] = 0.0f;
    v[0].normal[1] = 0.0f;
    v[0].normal[2] = 1.0f;
    Vector2Set(v[0].texCoord, 0.0f, 0.0f);
    v[0].color = color;
    VectorSet(v[0].tangent, 1.0f, 0.0f, 0.0f);
    VectorSet(v[0].binormal, 0.0f, 1.0f, 0.0f);
    v[1].normal[0] = 0.0f;
    v[1].normal[1] = 0.0f;
    v[1].normal[2] = 1.0f;
    Vector2Set(v[1].texCoord, 1.0f, 0.0f);
    v[1].color = color;
    VectorSet(v[1].tangent, 1.0f, 0.0f, 0.0f);
    VectorSet(v[1].binormal, 0.0f, 1.0f, 0.0f);
    v[2].normal[0] = 0.0f;
    v[2].normal[1] = 0.0f;
    v[2].normal[2] = 1.0f;
    Vector2Set(v[2].texCoord, 1.0f, 1.0f);
    v[2].color = color;
    VectorSet(v[2].tangent, 1.0f, 0.0f, 0.0f);
    VectorSet(v[2].binormal, 0.0f, 1.0f, 0.0f);
    v[3].normal[0] = 0.0f;
    v[3].normal[1] = 0.0f;
    v[3].normal[2] = 1.0f;
    Vector2Set(v[3].texCoord, 0.0f, 1.0f);
    v[3].color = color;
    VectorSet(v[3].tangent, 1.0f, 0.0f, 0.0f);
    VectorSet(v[3].binormal, 0.0f, 1.0f, 0.0f);
    tess.vertexCount += 4;
    tess.indexCount += 6;
    return v;
}

static void RB_TessSunBillboardDx7(float width, float height, GfxColor color) // original name unknown
{
    const D3DMATRIX *matrix = &backEnd.viewParms->viewProjectionMatrix;
#line 232
    assert( rgp.world );
    const float *sun = rgp.world->sun.sunFxPosition;
    float clip[4];
    clip[0] = matrix->m[2][0] * sun[2] + matrix->m[1][0] * sun[1] + matrix->m[0][0] * sun[0];
    clip[1] = matrix->m[2][1] * sun[2] + matrix->m[1][1] * sun[1] + matrix->m[0][1] * sun[0];
    clip[2] = matrix->m[2][2] * sun[2] + matrix->m[1][2] * sun[1] + matrix->m[0][2] * sun[0];
    clip[3] = matrix->m[2][3] * sun[2] + matrix->m[1][3] * sun[1] + matrix->m[0][3] * sun[0];
    float invW = 1.0f / clip[3];
    clip[0] = invW * clip[0];
    clip[1] = invW * clip[1];
    clip[2] = invW * clip[2];
    D3DMATRIX identity;
    MatrixIdentity44((float (*)[4])&identity);
    RB_SetProjectionMatrix(&identity);
    RB_SetViewMatrix(&identity);
    GfxVertexDx7 *vertices = RB_SetTessQuadDx7(color);
    VectorCopy(clip, vertices[0].xyz);
    VectorCopy(clip, vertices[1].xyz);
    VectorCopy(clip, vertices[2].xyz);
    VectorCopy(clip, vertices[3].xyz);
    vertices[0].xyz[0] += width; vertices[0].xyz[1] += height; vertices[0].xyz[2] -= 0.001f;
    vertices[1].xyz[0] += width; vertices[1].xyz[1] -= height; vertices[1].xyz[2] -= 0.001f;
    vertices[2].xyz[0] -= width; vertices[2].xyz[1] -= height; vertices[2].xyz[2] -= 0.001f;
    vertices[3].xyz[0] -= width; vertices[3].xyz[1] += height; vertices[3].xyz[2] -= 0.001f;
}

#ifdef GFX_TOOLS
static void RB_TessSunBillboard(float widthInClipSpace, float heightInClipSpace, GfxColor color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        RB_TessSunBillboardDx7(widthInClipSpace, heightInClipSpace, color);
        return;
    }
    const D3DMATRIX *matrix = &backEnd.viewProjectionMatrix;
#line 291
    assert( rgp.world );
    const float *sun = rgp.world->sun.sunFxPosition;
    float clip[4];
    clip[0] = matrix->m[0][0] * sun[0] + matrix->m[1][0] * sun[1] + matrix->m[2][0] * sun[2];
    clip[1] = matrix->m[0][1] * sun[0] + matrix->m[1][1] * sun[1] + matrix->m[2][1] * sun[2];
    clip[2] = matrix->m[0][2] * sun[0] + matrix->m[1][2] * sun[1] + matrix->m[2][2] * sun[2];
    clip[3] = matrix->m[0][3] * sun[0] + matrix->m[1][3] * sun[1] + matrix->m[2][3] * sun[2];
    D3DMATRIX identity;
    MatrixIdentity44((float (*)[4])&identity);
    RB_SetProjectionMatrix(&identity);
    RB_SetViewMatrix(&identity);
    GfxVertex *vertices = RB_SetTessQuad(color);
    float offset[3];
    offset[0] = clip[3] * widthInClipSpace;
    offset[1] = clip[3] * heightInClipSpace;
    offset[2] = clip[3] * -0.001f;
    VectorCopy4(clip, vertices[0].xyzw);
    VectorCopy4(clip, vertices[1].xyzw);
    VectorCopy4(clip, vertices[2].xyzw);
    VectorCopy4(clip, vertices[3].xyzw);
    vertices[0].xyzw[0] += offset[0]; vertices[0].xyzw[1] += offset[1]; vertices[0].xyzw[2] += offset[2];
    vertices[1].xyzw[0] += offset[0]; vertices[1].xyzw[1] -= offset[1]; vertices[1].xyzw[2] += offset[2];
    vertices[2].xyzw[0] -= offset[0]; vertices[2].xyzw[1] -= offset[1]; vertices[2].xyzw[2] += offset[2];
    vertices[3].xyzw[0] -= offset[0]; vertices[3].xyzw[1] += offset[1]; vertices[3].xyzw[2] += offset[2];
}
#else
static void RB_TessSunBillboard(float widthInClipSpace, float heightInClipSpace, GfxColor color)
{
    if (r_rendererInUse->current.integer == 2)
    {
        RB_TessSunBillboardDx7(widthInClipSpace, heightInClipSpace, color);
        return;
    }
    float w = widthInClipSpace, h = heightInClipSpace;
    const D3DMATRIX *matrix = &backEnd.viewProjectionMatrix;
    float d0 = widthInClipSpace, d1 = widthInClipSpace, d2 = widthInClipSpace, d3 = widthInClipSpace, d4 = widthInClipSpace;
    const float *sun = rgp.world->sun.sunFxPosition;
    struct { float pad[2]; float v[4]; } clipS;
    clipS.v[0] = matrix->m[0][0] * sun[0] + matrix->m[2][0] * sun[2] + matrix->m[1][0] * sun[1];
    clipS.v[1] = matrix->m[0][1] * sun[0] + matrix->m[2][1] * sun[2] + matrix->m[1][1] * sun[1];
    clipS.v[2] = matrix->m[0][2] * sun[0] + matrix->m[2][2] * sun[2] + matrix->m[1][2] * sun[1];
    clipS.v[3] = matrix->m[2][3] * sun[2] + matrix->m[1][3] * sun[1] + matrix->m[0][3] * sun[0];
    D3DMATRIX identity;
    MatrixIdentity44((float (*)[4])&identity);
    backEnd.codeMatrixStack[backEnd.codeMatrixStackLevel].projection.matrix[0] = identity;
    RB_ProjectionMatrixChanged();
    RB_SetViewMatrix(&identity);
    GfxVertex *vertices = RB_SetTessQuad(color);
    float offset[3];
    offset[1] = clipS.v[3] * -0.001f;
    VectorCopy4(clipS.v, vertices[0].xyzw);
    offset[0] = h * clipS.v[3];
    VectorCopy4(clipS.v, vertices[1].xyzw);
    offset[2] = w * clipS.v[3];
    VectorCopy4(clipS.v, vertices[2].xyzw);
    VectorCopy4(clipS.v, vertices[3].xyzw);
    vertices[0].xyzw[0] += offset[2]; vertices[0].xyzw[1] += offset[0]; vertices[0].xyzw[2] += offset[1];
    vertices[1].xyzw[0] += offset[2]; vertices[1].xyzw[1] -= offset[0]; vertices[1].xyzw[2] += offset[1];
    vertices[2].xyzw[0] -= offset[2]; vertices[2].xyzw[1] -= offset[0]; vertices[2].xyzw[2] += offset[1];
    vertices[3].xyzw[0] -= offset[2]; vertices[3].xyzw[1] += offset[0]; vertices[3].xyzw[2] += offset[1];
}
#endif

float RB_GetSunSampleRectRelativeArea(int width, int height)
{
    const D3DMATRIX *mtx;
    const float *sunPos;
    float clip[4];
    float invW;
    int screenW;
    int screenH;
    int rect[4];

    mtx = &backEnd.viewParms->viewProjectionMatrix;
#line 340
    assert( rgp.world );
    sunPos = rgp.world->sun.sunFxPosition;
    clip[3] = mtx->_34 * sunPos[2] + mtx->_24 * sunPos[1] + mtx->_14 * sunPos[0];
    if (clip[3] <= 0.0f)
        return 0.0f;
    {
        clip[0] = mtx->_31 * sunPos[2] + mtx->_21 * sunPos[1] + sunPos[0] * mtx->_11;
        clip[1] = mtx->_32 * sunPos[2] + mtx->_22 * sunPos[1] + mtx->_12 * sunPos[0];
        screenW = vidConfig.width;
        screenH = vidConfig.height;
        invW = 1.0f / clip[3];
        rect[0] = I_fround(((invW * clip[0] + 1.0f) * screenW - width) * 0.5f);
        rect[1] = I_fround(((invW * clip[1] + 1.0f) * screenH - height) * 0.5f);
        rect[2] = rect[0] + width;
        rect[3] = rect[1] + height;
        if (rect[0] < 0)
            rect[0] = 0;
        if (rect[2] > screenW)
            rect[2] = screenW;
        if (rect[1] < 0)
            rect[1] = 0;
        if (rect[3] > screenH)
            rect[3] = screenH;
        if (rect[2] <= rect[0] || rect[3] <= rect[1])
            return 0.0f;
        return (float)((rect[3] - rect[1]) * (rect[2] - rect[0])) / (float)(width * height);
    }
}

static void RB_UpdateSunVisibilityWithoutQuery(SunFlareDynamic *sunFlare)
{
#line 376
    assert( sunFlare );
    sunFlare->lastVisibility = RB_GetSunSampleRectRelativeArea(16, 16);
    if (sunFlare->lastVisibility != 0.0f)
    {
        vec3_t end;
        const float *sun = rgp.world->sun.sunFxPosition;
        const GfxViewParms *view = backEnd.viewParms;
        for (int axis = 0; axis < 3; ++axis)
            end[axis] = sun[axis] * 262144.0f + view->origin[axis];
        sunFlare->hitNum = ri.CM_BoxSightTrace(sunFlare->hitNum, view->origin, end,
            vec3_origin, vec3_origin, 0, 0x2003);
        if (sunFlare->hitNum)
            sunFlare->lastVisibility = 0.0f;
    }
}

#ifdef GFX_TOOLS
RB_SKY_STATIC void RB_DrawSunQuerySprite(SunFlareDynamic *sunFlare)
{
#line 400
    assert( sunFlare );
    assert( !backEnd.projection2D );
    int queryIndex = backEnd.tileIndex * 2 + backEnd.frameCount % 2;

#line 405
    assertInt( queryIndex >= 0 && queryIndex < ARRAY_COUNT( sunFlare->sunQuery ), queryIndex );
    if (!sunFlare->sunQuery[queryIndex])
        RB_UpdateSunVisibilityWithoutQuery(sunFlare);
}
#else
RB_SKY_STATIC void RB_DrawSunQuerySprite(SunFlareDynamic *flare)
{
    int queryIndex = backEnd.tileIndex * 2 + backEnd.frameCount % 2;
    if (!flare->sunQuery[queryIndex])
    {
        RB_UpdateSunVisibilityWithoutQuery(flare);
        return;
    }
    if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
    const Material *material = rgp.additiveMaterial;
    if (tess.material != rgp.additiveMaterial || tess.techType != 3)
    {
        if (tess.indexCount || tess.optimizedIndexCount)
            RB_EndSurface();
        RB_BeginSurface(material, 3, 31);
    }
    RB_PushMatrixStack();
    GfxColor color;
    color.array[2] = 0; color.array[1] = 0; color.array[0] = 0; color.array[3] = 0xff;
    RB_TessSunBillboard(16.0f / backEnd.width, 16.0f / backEnd.height, color);
    float visibility;
    DWORD samples;
    if (flare->sunQueryIssued[queryIndex])
    {
        samples = 0;
        HRESULT result = flare->sunQuery[queryIndex]->GetData(&samples, sizeof(samples), 1);
        while (result == S_FALSE)
        {
            Sleep(0);
            result = flare->sunQuery[queryIndex]->GetData(&samples, sizeof(samples), 1);
        }
        if (result != S_OK)
            flare->error = 1;
        int spriteSamples = dx.sunSpriteSamples;
        if (samples > (unsigned int)spriteSamples)
            flare->error = 1;
        visibility = (float)samples / (float)spriteSamples;
    }
    else
        visibility = 0.0f;
    if (!backEnd.tileIndex)
        flare->cumulVisibility = 0.0f;
    flare->cumulVisibility += visibility;
    if (backEnd.tileIndex == backEnd.tileCount - 1)
    {
        if (flare->cumulVisibility > 1.0f)
            flare->cumulVisibility = 1.0f;
        if (!flare->error)
            flare->lastVisibility = flare->cumulVisibility;
        flare->error = 0;
    }
    flare->sunQuery[queryIndex]->Issue(2);
    RB_EndSurface();
    flare->sunQuery[queryIndex]->Issue(1);
    flare->sunQueryIssued[queryIndex] = 1;
    RB_PopMatrixStack();
}
#endif

static void RB_DrawSunSpriteDx7() // original name unknown
{
#line 506
    assert( !backEnd.projection2D );

    assert( rgp.world );
    const sunflare_t *sun = &rgp.world->sun;
    const Material *material = sun->spriteMaterial;
    const float *direction = sun->sunFxPosition;
    RB_SetTessTechnique(material, 1, 31);
    GfxColor color; color.packed = 0xffffffff;
    GfxVertexDx7 *vertices = RB_SetTessQuadDx7(color);
    float scale = rgp.world->sun.spriteSize * 0.001311093f;
    vec3_t seed, right, up, sum, difference;
    if (direction[2] * direction[2] > 0.99f)
        VectorSet(seed, 1.0f, 0.0f, 0.0f);
    else
        VectorSet(seed, direction[1], -direction[0], 0.0f);
    Vec3Cross(direction, seed, right);
    Vec3Normalize(right);
    for (int axis = 0; axis < 3; ++axis)
        right[axis] *= scale;
    Vec3Cross(right, direction, up);
#ifdef GFX_TOOLS
    VectorAdd(right, up, sum);
#else
    VectorAdd(up, right, sum);
#endif
    VectorSubtract(right, up, difference);
    VectorAdd(sum, direction, vertices[0].xyz);
    VectorAdd(difference, direction, vertices[1].xyz);
    VectorSubtract(direction, sum, vertices[2].xyz);
    VectorSubtract(direction, difference, vertices[3].xyz);
    RB_SetViewMatrixForWDx7(0.0f);
    RB_EndSurface();
    RB_SetViewMatrixForWDx7(1.0f);
}

static void RB_DrawSunSprite()
{
#line 555
    assert( !backEnd.projection2D );

    assert( rgp.world );
    const sunflare_t *sun = &rgp.world->sun;
    const Material *material = sun->spriteMaterial;
    const float *direction = sun->sunFxPosition;
    RB_SetTessTechnique(material, 1, 31);
    GfxColor color; color.packed = 0xffffffff;
    GfxVertex *vertices = RB_SetTessQuad(color);
    float scale = rgp.world->sun.spriteSize * 0.001311093f;
    vec3_t seed, right, up, sum, difference;
    if (direction[2] * direction[2] > 0.99f)
        VectorSet(seed, 1.0f, 0.0f, 0.0f);
    else
        VectorSet(seed, direction[1], -direction[0], 0.0f);
    Vec3Cross(direction, seed, right);
    Vec3Normalize(right);
    for (int axis = 0; axis < 3; ++axis)
        right[axis] *= scale;
    Vec3Cross(right, direction, up);
#ifdef GFX_TOOLS
    VectorAdd(right, up, sum);
#else
    VectorAdd(up, right, sum);
#endif
    VectorSubtract(right, up, difference);
    VectorAdd(sum, direction, vertices[0].xyzw);
    VectorAdd(difference, direction, vertices[1].xyzw);
    VectorSubtract(direction, sum, vertices[2].xyzw);
    VectorSubtract(direction, difference, vertices[3].xyzw);
    for (int index = 0; index < 4; ++index)
        vertices[index].xyzw[3] = 0.0f;
    RB_EndSurface();
}

static void RB_DrawSunFlare(float alpha, float size)
{
    RB_EndTessSurface();
    const Material *material = rgp.world->sun.flareMaterial;
    RB_SetTessTechnique(material, 3, 31);
    RB_PushMatrixStack();
#line 605
    assertFloat( alpha >= 0 && alpha <= 1, alpha );
    alpha *= 255.0f;
    byte channel = (byte)I_fround(alpha);
    GfxColor color;
    color.array[2] = channel;
    color.array[1] = channel;
    color.array[0] = channel;
    color.array[3] = 0xff;
    RB_TessSunBillboard(size * 0.0015625f, size * 0.0020833334f, color);
    RB_EndSurface();
    RB_PopMatrixStack();
}

static void RB_UpdateSunFlare(SunFlareDynamic *sunFlare, int frameTime) // original name unknown
{
#line 621
    assert( sunFlare );
    if (!rgp.world->sun.flareMaterial)
        return;
    if (sunFlare->lastDot <= rgp.world->sun.flareMinDot)
        return;
    float lerp;
    if (sunFlare->lastDot >= rgp.world->sun.flareMaxDot)
        lerp = 1.0f;
    else
        lerp = (sunFlare->lastDot - rgp.world->sun.flareMinDot) / (rgp.world->sun.flareMaxDot - rgp.world->sun.flareMinDot);

#line 634
    sanityFloat( lerp >= 0.0f && lerp <= 1.0f, lerp );
    sanityFloat( rgp.world->sun.flareMaxAlpha >= 0.0f, rgp.world->sun.flareMaxAlpha );
    float alpha = lerp * rgp.world->sun.flareMaxAlpha;
    float size = lerp * rgp.world->sun.flareMaxSize + rgp.world->sun.flareMinSize;

#line 640
    assertFloat( sunFlare->flareIntensity >= 0.0f, sunFlare->flareIntensity );
    assertFloat( sunFlare->lastVisibility >= 0.0f, sunFlare->lastVisibility );
    sunFlare->flareIntensity = R_UpdateOverTime(sunFlare->flareIntensity, sunFlare->lastVisibility,
        rgp.world->sun.flareFadeInTime, rgp.world->sun.flareFadeOutTime, frameTime);

    assertFloat( sunFlare->flareIntensity >= 0.0f, sunFlare->flareIntensity );
    assertFloat( alpha >= 0.0f, alpha );
    RB_DrawSunFlare(sunFlare->flareIntensity * alpha, size);
}

static void RB_CalcSunBlind(SunFlareDynamic *sunFlare, int frameTime, float *blind, float *glare)
{
#line 658
    assert( sunFlare );
    assert( rgp.world );
    float dot = DotProduct(rgp.world->sun.sunFxPosition, backEnd.viewParms->axis[0]);
    if (rgp.world->sun.blindMaxDarken <= 0.0f)
        *blind = 0.0f;
    else
    {
        float blindLerp;
        if (dot <= rgp.world->sun.blindMinDot)
            blindLerp = 0.0f;
        else if (dot >= rgp.world->sun.blindMaxDot)
            blindLerp = 1.0f;
        else
        {
            blindLerp = (dot - rgp.world->sun.blindMinDot) / (rgp.world->sun.blindMaxDot - rgp.world->sun.blindMinDot);

#line 675
            assertFloat( blindLerp >= 0, blindLerp );
            assertFloat( blindLerp <= 1, blindLerp );
        }
        blindLerp *= sunFlare->lastVisibility;
#line 678
        assertFloat( blindLerp >= 0, blindLerp );
        assertFloat( blindLerp <= 1, blindLerp );
        sunFlare->currentBlind = R_UpdateOverTime(sunFlare->currentBlind, blindLerp, rgp.world->sun.blindFadeInTime, rgp.world->sun.blindFadeOutTime, frameTime);
        assertFloat( sunFlare->currentBlind >= 0, sunFlare->currentBlind );
        assertFloat( sunFlare->currentBlind <= 1, sunFlare->currentBlind );
        *blind = sunFlare->currentBlind * rgp.world->sun.blindMaxDarken;
    }
    if (rgp.world->sun.glareMaxLighten <= 0.0f)
        *glare = 0.0f;
    else
    {
        float glareLerp;
        if (dot <= rgp.world->sun.glareMinDot)
            glareLerp = 0.0f;
        else if (dot >= rgp.world->sun.glareMaxDot)
            glareLerp = 1.0f;
        else
            glareLerp = (dot - rgp.world->sun.glareMinDot) / (rgp.world->sun.glareMaxDot - rgp.world->sun.glareMinDot);
        glareLerp *= sunFlare->lastVisibility;
        sunFlare->currentGlare = R_UpdateOverTime(sunFlare->currentGlare, glareLerp,
            rgp.world->sun.glareFadeInTime, rgp.world->sun.glareFadeOutTime, frameTime);
        *glare = sunFlare->currentGlare * rgp.world->sun.glareMaxLighten;
    }
}

RB_SKY_STATIC void RB_AddSunEffects(SunFlareDynamic *sunFlare)
{
#line 707
    assert( rgp.world );
    assert( sunFlare );
    sunFlare->lastDot = DotProduct(rgp.world->sun.sunFxPosition, backEnd.viewParms->axis[0]);
    if (sunFlare->lastDot <= 0.0f)
        return;
    if (r_rendererInUse->current.integer == 2)
        RB_DrawSunSpriteDx7();
    else
        RB_DrawSunSprite();
}

static void RB_DrawBlindAndGlare(SunFlareDynamic *sunFlare, int frameTime)
{
    float blind, glare;
    float colorFloat[4];
    GfxColor color;
#line 731
    assert( sunFlare );
    RB_CalcSunBlind(sunFlare, frameTime, &blind, &glare);
#ifdef GFX_TOOLS
    colorFloat[0] = glare;
    colorFloat[1] = glare;
    colorFloat[2] = glare;
    colorFloat[3] = blind;
    R_ConvertColorToBytes(colorFloat, color.array);
    RB_DrawFullScreenColoredQuad(rgp.glareBlindMaterial, 0.0f, 0.0f, 1.0f, 1.0f, color.packed);
#else
    byte light = (byte)(int)(glare * 255.0f);
    byte dark = (byte)(int)(blind * 255.0f);
    color.array[0] = light;
    color.array[1] = light;
    color.array[2] = light;
    color.array[3] = dark;
    RB_FullScreenColoredFilter(rgp.glareBlindMaterial, color.packed);
#endif
    RB_EndSurface();
}

void RB_DrawSun(int viewIndex)
{
#line 749
    assert( rgp.world );
    assertInt( viewIndex >= 0 && viewIndex < 1, viewIndex );
    if (!r_drawSun->current.enabled || !rgp.world->sun.hasValidData)
        return;
    if (backEnd.projection2D)
        RB_Set3D();
    SunFlareDynamic *sunFlare = &sunFlareArray[viewIndex];
    RB_DrawSunQuerySprite(sunFlare);
    RB_AddSunEffects(sunFlare);
}

void RB_DrawSunPostEffects(int viewIndex)
{
#line 771
    assertInt( viewIndex >= 0 && viewIndex < ARRAY_COUNT( sunFlareArray ), viewIndex );
    SunFlareDynamic *sunFlare = &sunFlareArray[viewIndex];
    int frameTime;
    if (sunFlare->lastTime && sunFlare->lastTime <= backEnd.sceneDef.time)
        frameTime = backEnd.sceneDef.time - sunFlare->lastTime;
    else
        frameTime = 10;
    sunFlare->lastTime = backEnd.sceneDef.time;

#line 782
    assert( rgp.world );
    if (!r_drawSun->current.enabled || !rgp.world->sun.hasValidData)
        return;
    RB_UpdateSunFlare(sunFlare, frameTime);
    RB_DrawBlindAndGlare(sunFlare, frameTime);
}

int marker_rb_sky;
