#pragma once
#include "cod2rad.h"

#define LIGHTMAP_NONE 0x1f

struct LmapDef_t;

// one light source seen by a sample: destination sample, jitter index and summed weight
struct TransportEntry_t
{
	LmapDef_t *sample;
	int traceIndex;
	float weight;
};

// block: entries, then the link; chunks of blocks come from malloc
#ifdef _WIN64
#define TRANSPORT_BLOCK_ENTRIES 15
#define TRANSPORT_CHUNK_BLOCKS 43
#else
#define TRANSPORT_BLOCK_ENTRIES 13
#define TRANSPORT_CHUNK_BLOCKS 51
#endif
struct TransportBlock_t
{
	TransportEntry_t entry[TRANSPORT_BLOCK_ENTRIES];
	TransportBlock_t *next;
};

// per-sample lighting state (retail: 0x5c bytes, array lightingGlob.sampleVars)
struct SampleVars_t
{
	float subValue[4];
	float incident[4][3];
	float gathered[3];
	float unscattered[3];
	TransportBlock_t *blocks;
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

struct LmapPage_t
{
	LmapDef_t defs[512][512];
};

// retail 0x566ea58..0x566ea77
struct LightingGlob_t
{
	LmapSampleFunc_t sampleFunc;
	LmapMapFunc_t mapFunc;
	int lightSlots;
	int lmapCount;
	struct LmapPage_t *lmapDefs;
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
void Lighting_Sample(int lmapIndex, float sScaledByMin, float tScaledByMin, LmapDef_t **sample);
void Lighting_SubSample(int lmapIndex, float sScaledByMax, float tScaledByMax, LmapSubSample_t *subSample);
void Lighting_SampleColor(LmapDef_t *sample, float *out);
void Lighting_WriteLightmaps();
void Lighting_FindBleeding(int threads);
float Lighting_LinearToGamma(float color);
void Lighting_ApplyContrast(int sampleCount, int baseIndex, const float (*srcSamples)[3], float (*dstColors)[3]);
unsigned char Lighting_ColorToGammaByte(float color);
float Lighting_GammaToLinear(float color);
void Lighting_Vec3GammaToLinear(float *color);
