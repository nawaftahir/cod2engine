#pragma once
#include "cod2rad.h"
#include "cmdline.h"

// threads: Lock/Unlock are keyed by address
void Lock(const void *key);
void Unlock(const void *key);

struct LmapDef_t;

// one light source seen by a sample: destination sample, jitter index and summed weight
struct TransportEntry_t
{
	LmapDef_t *sample;
	int traceIndex;
	float weight;
};

// 13 entries, then the link; chunks of 51 blocks come from malloc
struct TransportBlock_t
{
	TransportEntry_t entry[13];
	TransportBlock_t *next;
};

struct SampleVars_t
{
	float subValue[4];
	float incident[4][3];
	float gathered[3];
	float unscattered[3];
	TransportBlock_t *blocks;
};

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

struct TransportChunk_t
{
	TransportBlock_t block[51];
	TransportChunk_t *next;
};

// jitter sample of the radiosity trace: unit-disc direction and its radius
struct RadiositySample_t
{
	float dir[3];
	float radius;
};

// one ray hit: the lightmap sample and how much of the ray it takes
struct TransportHit_t
{
	LmapDef_t *sample;
	float weight;
};

void RunLightCompile(int threadCount);
