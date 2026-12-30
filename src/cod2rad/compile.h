#pragma once
#include "cod2rad.h"
#include "cmdline.h"
#include "lighting.h"

struct TransportChunk_t
{
	TransportBlock_t block[TRANSPORT_CHUNK_BLOCKS];
	TransportChunk_t *next;
};

struct RadiositySample_t
{
	float dir[3];
	float radius;
};

struct TransportHit_t
{
	LmapDef_t *sample;
	float weight;
};

void RunLightCompile(int threadCount);
int TraceTransport(int thread, const float *start, const float *dir, float dist, TransportHit_t *hit, float *normalOut);
void TraceSubSample(int thread, const float *pos, const float (*axis)[3], float areaFactor, float subAreaFactor, LmapSubSample_t *subSample);
