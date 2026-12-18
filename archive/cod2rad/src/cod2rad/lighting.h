#pragma once
#include "cod2rad.h"

#define LIGHTMAP_NONE 0x1f

// per-sample lighting state (retail: 0x5c bytes, array lightingGlob.sampleVars)
struct SampleVars_t
{
	float subValue[4];
	float subColor[4][3];
	float gathered[3];
	float color[3];
	void *blocks;
};

// lightmap sample (retail: 0x18 bytes); vars is NULL for unused samples
struct LmapDef_t
{
	SampleVars_t *vars;
	float areaX2;
	float subWeight[4];
};

struct LmapSubSample_t
{
	LmapDef_t *sample;
	int fracS;
	int fracT;
};

typedef void (*LmapSampleFunc_t)(LmapDef_t *def, int threadIndex);
typedef void (*LmapMapFunc_t)(LmapDef_t *lmap, int lmapIndex, int threadIndex);

// retail 0x566ea58..0x566ea77
struct LightingGlob_t
{
	LmapSampleFunc_t sampleFunc;
	LmapMapFunc_t mapFunc;
	int lightSlots;
	int lmapCount;
	LmapDef_t *lmapDefs;
	int totalSampleCount;
	int usefulSampleCount;
	SampleVars_t *sampleVars;
};

extern LightingGlob_t lightingGlob;

void Lighting_UseLightmap(int lmapIndex);
void Lighting_AllocLightmaps();
void Lighting_AllocSamples();
void Lighting_ForEachSample(LmapSampleFunc_t func, int threads);
void Lighting_ForEachMap(LmapMapFunc_t func, int threads);
void Lighting_SampleColor(LmapDef_t *sample, float *out);
void Lighting_WriteLightmaps();
void Lighting_FindBleeding(int threads);
bool Lighting_AverageSubValues(const LmapDef_t *def, float *out);
void Lighting_ApplyContrast(int sampleCount, int baseIndex, const float (*srcSamples)[3], float (*dstColors)[3]);
unsigned char Lighting_ColorToGammaByte(float color);
float Lighting_GammaToLinear(float color);
