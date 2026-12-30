// Shared PC sun-query storage; the common type view must keep the same layout.
#pragma once
#include <stddef.h>
#include "gfx_d3d/r_limits.h"

struct SunFlareDynamic
{
    float flareIntensity;
    float currentBlind;
    float currentGlare;
    int lastTime;
    Bool error;
    float cumulVisibility;
    float lastVisibility;
    float lastDot;
    int hitNum;
    IDirect3DQuery9 *sunQuery[2];
    Bool sunQueryIssued[2];
};

struct GfxSunParams
{
    Bool hasValidData;
    Material *spriteMaterial, *flareMaterial;
    float spriteSize, flareMinSize, flareMinDot, flareMaxSize, flareMaxDot, flareMaxAlpha;
    int flareFadeInTime, flareFadeOutTime;
    float blindMinDot, blindMaxDot, blindMaxDarken;
    int blindFadeInTime, blindFadeOutTime;
    float glareMinDot, glareMaxDot, glareMaxLighten;
    int glareFadeInTime, glareFadeOutTime;
    vec3_t sunFxPosition;
};
struct GfxSunWorldView { byte beforeSun[0x160]; GfxSunParams sun; };

#define RB_SKY_STATIC

extern SunFlareDynamic sunFlareArray[GFX_MAX_VIEWS];
