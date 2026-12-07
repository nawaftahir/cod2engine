// Shared PC sun-query storage; the common type view must keep the same layout.
#pragma once
#include <stddef.h>

#ifndef GFX_OC_TYPES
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
#endif

#ifndef GFX_OC_TYPES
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
#endif

// 1.3 inlines RB_DrawSun into RB_DrawSunCmd, so its helpers leave rb_sky.
#if GFX_VERSION >= 13
#define RB_SKY_STATIC
#else
#define RB_SKY_STATIC static
#endif

extern SunFlareDynamic sunFlareState[4];
typedef char sunQueryLayoutCheck[(sizeof(SunFlareDynamic) == 48 &&
    offsetof(SunFlareDynamic, sunQuery) == 36 &&
    offsetof(SunFlareDynamic, sunQueryIssued) == 44) ? 1 : -1];
