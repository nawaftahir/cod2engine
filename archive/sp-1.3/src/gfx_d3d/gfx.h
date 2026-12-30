#pragma once
#include "r_local.h"

#include <d3dx9shader.h>
#include "r_window.h"
#include "r_permanent.h"
#include "r_sun_state.h"
#include "rb_backend.h"
#include "rb_tess.h"
#include "rb_commands.h"
#include "rb_drawargs.h"
#include "r_light.h"
#include "r_image_registry.h"
#include "r_material_shader.h"
#include "r_image_wavelet_types.h"
#include "universal/com_math.h"
#include "r_font.h"
#include "r_tess_dispatch.h"

#include "gfx_types.h"

#include "ri.h"

#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "universal/com_math.h"

// Original name unknown.
inline void R_QuantizeCachedColor(const float *color, byte *out)
{
    out[2] = (byte)I_max(0, I_min(255, I_fround(color[0] * 255.0f)));
    out[1] = (byte)I_max(0, I_min(255, I_fround(color[1] * 255.0f)));
    out[0] = (byte)I_max(0, I_min(255, I_fround(color[2] * 255.0f)));
    out[3] = (byte)I_max(0, I_min(255, I_fround(color[3] * 255.0f)));
}

// common.cpp / client universal sources
void R_Error(errorParm_t code, const char *fmt, ...);
void Com_Printf(const char *fmt, ...);
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern "C" char *va(const char *format, ...);
extern "C" int Com_sprintf(char *dest, unsigned int size, const char *format, ...);

extern __declspec(align(128)) r_globals_t rg;
extern __declspec(align(128)) r_global_permanent_t rgp;
extern __declspec(align(128)) GfxScene scene;
extern GfxBackEndData *frontEndDataOut;

// client universal sources (universal/)
extern "C" char *Com_Parse(const char **data_p);
extern "C" void I_strncpyz(char *dest, const char *src, int destsize);
extern "C" int I_stricmp(const char *s0, const char *s1);
extern "C" int I_strnicmp(const char *s0, const char *s1, int n);
float Vec3ScaleToUnitMax(const vec3_t v, vec3_t out);

extern "C" void AxisCopy(const float in[3][3], float out[3][3]);

extern const dvar_t *r_drawEntities;
extern const dvar_t *r_rendererInUse;
