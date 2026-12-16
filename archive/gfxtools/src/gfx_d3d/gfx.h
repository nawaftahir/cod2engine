// gfx_d3d_mp_x86_s.dll 1.0 shared declarations.
#pragma once
#ifndef NO_HEADER_STATIC
#include "universal/q_header_static.h"
#endif

/* After r_local.h (real d3d9.h): the PC headers own their types and the Mac
   copies are skipped (COD2_SDK_TYPES guards, tools/sdk_guard.py). */
#ifdef DIRECT3D_VERSION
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
#include "com_math.h"
#define COD2_SDK_TYPES
#endif

// Engine types (layouts from the Mac 1.3 build, confirmed for PC 1.0 per function).
#define refimport_t refimport_mac_t
#include "q_types.h"
#undef refimport_t

#define GFX_OC_TYPES
#include "ri.h"

#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "com_math.h"

/* Retail 1000f180/285: one shared copy (first user r_image_load_obj), also called by
   r_staticmodelcache and rb_backend; stores BGRA. Name unconfirmed. */
inline void R_QuantizeCachedColor(const float *color, byte *out)
{
    out[2] = (byte)I_max(0, I_min(255, I_fround(color[0] * 255.0f)));
    out[1] = (byte)I_max(0, I_min(255, I_fround(color[1] * 255.0f)));
    out[0] = (byte)I_max(0, I_min(255, I_fround(color[2] * 255.0f)));
    out[3] = (byte)I_max(0, I_min(255, I_fround(color[3] * 255.0f)));
}

/* Retail PC 1.0: three 0xcd0 matrix frames; debugFont is at 10764558. */


// common.cpp / client universal sources
void R_Error(errorParm_t code, const char *fmt, ...);
void Com_Printf(const char *fmt, ...);
void Com_Error(errorParm_t code, const char *fmt, ...);
char *va(const char *format, ...);
int Com_sprintf(char *dest, unsigned int size, const char *format, ...);

extern __declspec(align(128)) r_globals_t rg;
extern __declspec(align(128)) r_global_permanent_t rgp;
extern __declspec(align(128)) GfxScene scene;
extern GfxBackEndData *frontEndDataOut;

// client universal sources (universal/)
char *Com_Parse(const char **data_p);
void I_strncpyz(char *dest, const char *src, int destsize);
int I_stricmp(const char *s0, const char *s1);
int I_strnicmp(const char *s0, const char *s1, int n);
float Vec3ScaleToUnitMax(const vec3_t v, vec3_t out);

void AxisCopy(const float in[3][3], float out[3][3]);

extern const dvar_t *r_drawEntities;
extern const dvar_t *r_rendererInUse;
