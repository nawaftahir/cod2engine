#include "r_local.h"
#include "gfx.h"
#include "rb_backend.h"
#include <math.h>

extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern DxGlobals dx;
extern vidConfig_t vidConfig;

TOOLS_STATIC void RB_VirtualToSceneRadius(float radius, float *radiusX, float *radiusY)
{
#line 51
    assert( radiusX );
    assert( radiusY );
    *radiusY = ((float)backEnd.viewParms->viewport.Height * radius) * 0.0020833334f;
    *radiusX = *radiusY * vidConfig.aspectRatioPixel;
}


TOOLS_STATIC int RB_PickSymmetricFilterMaterial(int halfTapCount, const Material **material)
{
#line 70
    assertInt( halfTapCount > 0 && halfTapCount <= 8, halfTapCount );
    *material = rgp.symmetricFilterMaterial[halfTapCount - 1];
    return halfTapCount;
}

static int RB_GaussianFilterPoints1D(float pixels, int srcRes, int dstRes, int tapLimit, float *tapOffsets, float *tapWeights)
{
    int resolutionRatio;
    int tapIndex;
    int tapCount;
    float srcResF;
    float offset;
    float gaussianExponent;
    float totalWeight;
    float normFactor;

#line 88
    assertFloat( pixels > 0, pixels );
    assertInt( dstRes > 0, dstRes );
    assertMsg( srcRes >= dstRes, va("%i %i", srcRes, dstRes) );
    srcResF = (float)srcRes;
    resolutionRatio = I_fround(srcResF / (float)dstRes);
    assertMsg( abs( srcRes - resolutionRatio * dstRes ) < resolutionRatio, va("%i %i", srcRes, dstRes) );
    offset = (resolutionRatio & 1) ? 0.0f : 0.5f;
    gaussianExponent = -0.5f / (pixels * pixels);
    totalWeight = 0.0f;
    for (tapIndex = 0; tapIndex < tapLimit; ++tapIndex)
    {
        float sample0 = (float)(tapIndex * 2) + offset;
        float sample1 = (float)(tapIndex * 2 + 1) + offset;
        float weight0 = (float)exp(sample0 * sample0 * gaussianExponent);
        float weight1 = (float)exp(sample1 * sample1 * gaussianExponent);
        if (tapIndex == 0 && offset == 0.0f)
            weight0 *= 0.5f;
        float combinedWeight = weight0 + weight1;
        tapWeights[tapIndex] = combinedWeight;
        if (combinedWeight == 0.0f)
        {
            float sampleAverage = (sample0 + sample1) * 0.5f;
            tapOffsets[tapIndex] = sampleAverage / srcResF;
        }
        else
            tapOffsets[tapIndex] = (sample0 * weight0 + sample1 * weight1) / (srcResF * combinedWeight);
        totalWeight += tapWeights[tapIndex];
    }
    if (totalWeight <= 0.001f)
    {
        tapWeights[0] = 0.5f;
        return 1;
    }

#line 125
    assertFloat( totalWeight > 0, totalWeight );
    normFactor = 0.5f / totalWeight;
    tapCount = tapLimit;
    for (tapIndex = tapLimit - 1; tapIndex >= 0; --tapIndex)
    {
        tapWeights[tapIndex] *= normFactor;
        if (tapWeights[tapIndex] < 0.01f)
            tapCount = tapIndex + 1;
    }
    return tapCount;
}

static void RB_GenerateGaussianFilter1D(float radius, int *res, int axis, GfxImageFilterPass *filterPass)
{
    float tapOffsets[8];
    float tapWeights[8];
    int tapHalfCount;
    int tapIndex;

    tapHalfCount = RB_GaussianFilterPoints1D(radius, res[axis], res[axis], 8, tapOffsets, tapWeights);
    filterPass->tapHalfCount = RB_PickSymmetricFilterMaterial(tapHalfCount, &filterPass->material);
    for (tapIndex = 0; tapIndex < 8; ++tapIndex)
    {
        filterPass->tapOffsetsAndWeights[tapIndex][axis] = tapOffsets[tapIndex];
        filterPass->tapOffsetsAndWeights[tapIndex][1 - axis] = 0.0f;
        filterPass->tapOffsetsAndWeights[tapIndex][2] = 0.0f;
        filterPass->tapOffsetsAndWeights[tapIndex][3] = tapWeights[tapIndex];
    }
    filterPass->srcWidth = 1.0f;
    filterPass->srcHeight = 1.0f;
    filterPass->dstWidth = res[0];
    filterPass->dstHeight = res[1];
}

static void RB_GenerateGaussianFilter2D(float radius, int srcWidth, int srcHeight, int dstWidth, int dstHeight, GfxImageFilterPass *filterPass)
{
    float tapOffsetsX[2];
    float tapOffsetsY[2];
    float tapWeightsX[2];
    float tapWeightsY[2];
    int tapIndex;
    int ix;
    int iy;
    RB_GaussianFilterPoints1D(radius, srcWidth, dstWidth, 2, tapOffsetsX, tapWeightsX);
    RB_GaussianFilterPoints1D(radius, srcHeight, dstHeight, 2, tapOffsetsY, tapWeightsY);
    tapIndex = 0;
    for (iy = 0; iy < 2; ++iy)
    {
        for (ix = 0; ix < 2; ++ix)
        {
            filterPass->tapOffsetsAndWeights[2 * tapIndex][0] = -tapOffsetsX[ix];
            filterPass->tapOffsetsAndWeights[2 * tapIndex][1] = tapOffsetsY[iy];
            filterPass->tapOffsetsAndWeights[2 * tapIndex][2] = 0.0f;
            filterPass->tapOffsetsAndWeights[2 * tapIndex][3] = tapWeightsX[ix] * tapWeightsY[iy];
            filterPass->tapOffsetsAndWeights[2 * tapIndex + 1][0] = tapOffsetsX[ix];
            filterPass->tapOffsetsAndWeights[2 * tapIndex + 1][1] = tapOffsetsY[iy];
            filterPass->tapOffsetsAndWeights[2 * tapIndex + 1][2] = 0.0f;
            filterPass->tapOffsetsAndWeights[2 * tapIndex + 1][3] = tapWeightsX[ix] * tapWeightsY[iy];
            ++tapIndex;
        }
    }
#line 194
    sanityInt( tapIndex * 2 == 8, tapIndex );
    filterPass->tapHalfCount = RB_PickSymmetricFilterMaterial(tapIndex * 2, &filterPass->material);
    filterPass->srcWidth = 1.0f;
    filterPass->srcHeight = 1.0f;
    filterPass->dstWidth = dstWidth;
    filterPass->dstHeight = dstHeight;
}

TOOLS_STATIC int RB_GenerateGaussianFilterChain(float radiusX, float radiusY, int srcWidth,
    int srcHeight, int dstWidth, int dstHeight, GfxImageFilterPass *filterPass)
{
    int dstRes[2] = {dstWidth, dstHeight};
    int passCount = 0;
    float filterRadius;
    if (srcWidth != dstWidth || srcHeight != dstHeight)
    {
        filterRadius = I_fmin(radiusX, radiusY);
        if (filterRadius > 1.3895604610443115f)
            filterRadius = 1.3895604610443115f;
        float radiusSq = filterRadius * filterRadius;
        radiusX = sqrtf(radiusX * radiusX - radiusSq) * dstWidth / srcWidth;
        radiusY = sqrtf(radiusY * radiusY - radiusSq) * dstHeight / srcHeight;
        RB_GenerateGaussianFilter2D(filterRadius, srcWidth, srcHeight, dstWidth, dstHeight, filterPass);
        passCount = 1;
    }
    while (passCount < 16)
    {
        int passAxis;
        if (!(radiusX >= 0.3295051157474518f) && !(radiusY >= 0.3295051157474518f))
            break;
        if (I_fabs(radiusX - radiusY) < 0.3295051157474518f)
        {
            filterRadius = (radiusX + radiusY) * 0.5f;
            if (filterRadius <= 1.3895604610443115f)
            {
                RB_GenerateGaussianFilter2D(filterRadius, dstWidth, dstHeight,
                    dstWidth, dstHeight, &filterPass[passCount]);
                ++passCount;
                break;
            }
        }
        if (radiusX > radiusY)
        {
            if (radiusX < 6.497750282287598f)
            {
                filterRadius = radiusX;
                radiusX = 0.0f;
            }
            else
            {
                filterRadius = 6.497750282287598f;
                radiusX = sqrtf(radiusX * radiusX - 42.220760345458984f);
            }
            passAxis = 0;
        }
        else
        {
            if (radiusY <= 6.497750282287598f)
            {
                filterRadius = radiusY;
                radiusY = 0.0f;
            }
            else
            {
                filterRadius = 6.497750282287598f;
                radiusY = sqrtf(radiusY * radiusY - 42.220760345458984f);
            }
            passAxis = 1;
        }
        RB_GenerateGaussianFilter1D(filterRadius, dstRes, passAxis, &filterPass[passCount]);
        ++passCount;
    }
    return passCount;
}

void RB_SetRenderTarget(GfxRenderTargetId target);
void RB_DrawStretchPic(const Material *material, float x, float y, float width, float height,
    float s0, float t0, float s1, float t1, unsigned int color
#ifdef GFX_TOOLS
    , GfxPrimStatsTarget statsTarget
#endif
    );
void RB_EndSurface();
#ifndef GFX_TOOLS
#define RB_SetFeedbackImage(feedback) (backEnd.currentFeedbackImage = (feedback))
#endif

static void RB_SetupFilterPass(const GfxImageFilterPass *filterPass)
{
    int tapIndex;

    assertInt( filterPass->tapHalfCount >= 0 && filterPass->tapHalfCount <= ARRAY_COUNT(filterPass->tapOffsetsAndWeights), filterPass->tapHalfCount );
    for (tapIndex = 0; tapIndex < filterPass->tapHalfCount; ++tapIndex)
    {
#ifdef GFX_TOOLS
        RB_SetCodeConstantVec4(163 + tapIndex, filterPass->tapOffsetsAndWeights[tapIndex]);
#else
        const float *src = filterPass->tapOffsetsAndWeights[tapIndex];
        float *dst = backEnd.codeConsts[35 + tapIndex];
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
#endif
    }
}

TOOLS_STATIC void RB_FilterPingPong(const GfxImageFilter *filter, int passIndex)
{
    int pingPong;

    pingPong = passIndex & 1;
    if (!passIndex)
        RB_SetFeedbackImage(filter->sourceImage);
    else
        RB_SetFeedbackImage(dx.renderTargets[filter->pingPongTargets[1 - pingPong]].image);
    RB_SetRenderTarget(passIndex == filter->passCount - 1 ? filter->finalTarget : filter->pingPongTargets[pingPong]);
}

// original name unknown
void RB_ImageFilterStub()
{
}

static void RB_FilterImage(const GfxImageFilter *filter)
{
    const GfxImageFilterPass *filterPass;
    int passIndex;
#line 342
    assert( filter );
    assertInt( filter->passCount > 0, filter->passCount );
    assert( filter->sourceImage );
    for (passIndex = 0; passIndex < filter->passCount; ++passIndex)
    {
        filterPass = &filter->passes[passIndex];
        RB_FilterPingPong(filter, passIndex);
        RB_SetupFilterPass(filterPass);
        RB_DrawStretchPic(filterPass->material, 0.0f, 0.0f, (float)filterPass->dstWidth, (float)filterPass->dstHeight,
            0.0f, 0.0f, filterPass->srcWidth, filterPass->srcHeight, 0xffffffff
#ifdef GFX_TOOLS
            , (GfxPrimStatsTarget)10
#endif
            );
        RB_EndSurface();
    }
}

void RB_GaussianFilterImage(float radius, GfxRenderTargetId renderTargetId)
{
    GfxImageFilter filter;
    float radiusX;
    float radiusY;
    int width;
    int height;

    RB_VirtualToSceneRadius(radius, &radiusX, &radiusY);
    width = dx.renderTargets[renderTargetId].width;
    height = dx.renderTargets[renderTargetId].height;
    filter.pingPongTargets[0] = R_RENDERTARGET_PINGPONG_0;
    filter.pingPongTargets[1] = R_RENDERTARGET_PINGPONG_1;
    filter.sourceImage = dx.renderTargets[R_RENDERTARGET_RESOLVED_SCENE].image;
    filter.finalTarget = renderTargetId;
    filter.passCount = RB_GenerateGaussianFilterChain(radiusX, radiusY, vidConfig.width, vidConfig.height, width, height, filter.passes);
    RB_FilterImage(&filter);
}

static GfxRenderTargetId RB_ApplyGlowFilter(float radius, GfxRenderTargetId srcRenderTargetId, GfxRenderTargetId dstRenderTargetId)
{
    GfxImageFilter filter;
    float radiusX;
    float radiusY;
    int width;
    int height;
#line 399
    assertFloat( radius >= 0, radius );
    if (radius == 0.0f)
        return srcRenderTargetId;
    RB_VirtualToSceneRadius(radius, &radiusX, &radiusY);
    width = dx.renderTargets[dstRenderTargetId].width;
    height = dx.renderTargets[dstRenderTargetId].height;
    filter.sourceImage = dx.renderTargets[srcRenderTargetId].image;
    filter.pingPongTargets[0] = R_RENDERTARGET_PINGPONG_0;
    filter.pingPongTargets[1] = R_RENDERTARGET_PINGPONG_1;
    filter.finalTarget = dstRenderTargetId;
    filter.passCount = 0;
    if (srcRenderTargetId == R_RENDERTARGET_RESOLVED_SCENE)
    {
        filter.passes[0].tapHalfCount = 0;
        filter.passes[0].material = rgp.glowSetupMaterial;
        filter.passes[0].srcWidth = 1.0f;
        filter.passes[0].srcHeight = 1.0f;
        filter.passes[0].dstWidth = width;
        filter.passes[0].dstHeight = height;
        filter.passCount = 1;
    }
    filter.passCount += RB_GenerateGaussianFilterChain(radiusX, radiusY, width, height, width, height, &filter.passes[filter.passCount]);
    if (!filter.passCount)
        return srcRenderTargetId;
    RB_FilterImage(&filter);
    return dstRenderTargetId;
}

void RB_GlowFilterImage(float radius[2])
{
    GfxRenderTargetId renderTargetId;
    float ratio;

#line 446
    assertInt( backEnd.glowCount == 0, backEnd.glowCount );
    assertMsg( (radius[0] != 0.0f && radius[0] <= radius[1]) || radius[1] == 0.0f, va("%g %g", radius[0], radius[1]) );
    if (radius[0] == 0.0f)
    {
#line 451
        sanityFloat( radius[1] == 0.0f, radius[1] );
        return;
    }
    ratio = (float)dx.renderTargets[R_RENDERTARGET_GLOW_0].width / (float)dx.renderTargets[R_RENDERTARGET_RESOLVED_SCENE].width;
    radius[0] *= ratio;
    radius[1] *= ratio;
    renderTargetId = RB_ApplyGlowFilter(radius[0], (GfxRenderTargetId)backEnd.resolvedSceneTarget, R_RENDERTARGET_GLOW_0);
    backEnd.glowImage[0] = dx.renderTargets[renderTargetId].image;
    if (radius[1] == 0.0f)
    {
        backEnd.glowCount = 1;
        return;
    }

#line 467
    sanityMsg( radius[1] >= radius[0], va("%g %g", radius[1], radius[0]) );
    radius[1] = (float)sqrt(radius[1] * radius[1] - radius[0] * radius[0]);
    renderTargetId = RB_ApplyGlowFilter(radius[1], renderTargetId, R_RENDERTARGET_GLOW_0);
    backEnd.glowImage[1] = dx.renderTargets[renderTargetId].image;
    backEnd.glowCount = 2;
}

int marker_rb_imagefilter;
