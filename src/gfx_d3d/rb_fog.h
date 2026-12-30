#pragma once

#include "r_names.h"
#include "rb_tess.h"

extern GfxBackEndData *backEndData;
extern const dvar_t *r_fog;
extern const dvar_t *r_zfar;

GfxFogOffset RB_FogOffset();
void RB_UpdateFogColor(FogColorSrcEnum fogColorSrc);
void RB_SetIteratorFog();
