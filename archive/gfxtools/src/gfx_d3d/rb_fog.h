#pragma once

#include "r_names.h"
#include "rb_tess.h"

extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern __declspec(align(128)) DxState dxState;
extern DxGlobals dx;
extern GfxBackEndData *backEndData;
extern const dvar_t *r_fog;
extern const dvar_t *r_zfar;

// The fog settings sit behind the draw data of the frame.
struct RBFogFrontEndView
{
	byte beforeFog[0x16bfac];
	GfxFog fogSettings;
};
#define FOG_SETTINGS (((const RBFogFrontEndView *)backEndData)->fogSettings)

void Byte4UnpackBgra(const byte *from, float *to);
GfxFogOffset RB_FogOffset();
void RB_UpdateFogColor(FogColorSrcEnum fogColorSrc);
void RB_SetIteratorFog();
