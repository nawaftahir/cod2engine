#pragma once
#include "cod2rad.h"

enum GfxLightType
{
	GFX_LIGHT_TYPE_SUN = 0,
	GFX_LIGHT_TYPE_SKY = 1,
	GFX_LIGHT_TYPE_POINT = 2,
	GFX_LIGHT_TYPE_COUNT = 3
};

void PointLight_AddOmni(float *origin, float radius, float *color, const char *defName);
void PointLight_AddSpot(float *origin, float radius, float *color, const char *defName, float *dir, float cosOuter, float cosInner, int exponent);
int PointLight_Count();
int PointLight_Sample(int thread, int lightIndex, const float *pos, const float *normal, float *outDir, float *outColor, float *outWeight);
