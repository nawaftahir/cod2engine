#pragma once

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
#include "universal/com_math.h"
#define COD2_SDK_TYPES
#endif

#define refimport_t refimport_mac_t
#include "common_types.h"
#undef refimport_t

#define GFX_OC_TYPES
#include "ri.h"

#include <stdlib.h>
#include <string.h>
#include <float.h>
#include "universal/com_math.h"

inline void R_QuantizeCachedColor(const float *color, byte *out)
{
    out[2] = (byte)I_max(0, I_min(255, I_fround(color[0] * 255.0f)));
    out[1] = (byte)I_max(0, I_min(255, I_fround(color[1] * 255.0f)));
    out[0] = (byte)I_max(0, I_min(255, I_fround(color[2] * 255.0f)));
    out[3] = (byte)I_max(0, I_min(255, I_fround(color[3] * 255.0f)));
}

typedef char rendererCodeMatrixSizeCheck[(sizeof(GfxCodeMatrix) == 0x110) ? 1 : -1];
typedef char rendererCodeMatricesSizeCheck[(sizeof(GfxCodeMatrices) == 0xcd0) ? 1 : -1];
typedef char rendererMatrixStackOffsetCheck[(offsetof(r_backEndGlobals_t, codeMatrixStack) == 0x4e0) ? 1 : -1];
typedef char rendererMatrixLevelOffsetCheck[(offsetof(r_backEndGlobals_t, codeMatrixStackLevel) == 0x2b50) ? 1 : -1];
typedef char rendererDebugFontOffsetCheck[(offsetof(r_backEndGlobals_t, debugFont) == 0x36b58) ? 1 : -1];
typedef char rendererBackendSizeCheck[(sizeof(r_backEndGlobals_t) == 0x36b60) ? 1 : -1];

void R_Error(errorParm_t code, const char *fmt, ...);
void Com_Printf(const char *fmt, ...);
void Com_Error(errorParm_t code, const char *fmt, ...);
char *va(const char *format, ...);
int Com_sprintf(char *dest, unsigned int size, const char *format, ...);

extern __declspec(align(128)) r_globals_t rg;
extern __declspec(align(128)) r_global_permanent_t rgp;
extern __declspec(align(128)) GfxScene scene;
extern GfxBackEndData *frontEndDataOut;

char *Com_Parse(const char **data_p);
void I_strncpyz(char *dest, const char *src, int destsize);
int I_stricmp(const char *s0, const char *s1);
int I_strnicmp(const char *s0, const char *s1, int n);
float Vec3ScaleToUnitMax(const vec3_t v, vec3_t out);

void AxisCopy(const float in[3][3], float out[3][3]);

extern const dvar_t *r_drawEntities;
extern const dvar_t *r_rendererInUse;
