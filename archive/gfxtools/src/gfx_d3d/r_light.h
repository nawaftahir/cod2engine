// Shared light definition view; offsets are pinned on the PC loader and shader use.
#pragma once
#include <stddef.h>

#ifndef GFX_OC_TYPES
struct GfxLightImage
{
    GfxImage *image;
    byte samplerState;
};
struct GfxLightDef
{
    int type;
    GfxLightImage cookie;
    GfxLightImage attenuation;
    const char *name;
};
#endif

GfxLightDef *R_RegisterLightDef(const char *name);
