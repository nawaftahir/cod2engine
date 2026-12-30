#pragma once
#include "../common/threads.h"

// Retail radiosity options, 0x4627e8..0x4629c0 (unnamed fields are set but not read in this file).
struct RadOptions_t
{
	int threadCount;
	char modelShadow;
	char flag05;
	char flag06;
	char flag07;
	char flag08;
	int supersampleCount;
	float jitter;
	int traceCount;
	int skyTraceCount;
	int val1c;
	int val20;
	int val24;
	int val28;
	float sunDir[3];
	float sunColor[3];
	float sunDiffuse[3];
	float pad4c[3];
	float bounceFraction;
	float gamma;
	float contrastGain;
	char bounceFractionSet;
	char contrastGainSet;
	char verbose;
	char quiet;
	int warningLevel;
	char mapName[256];
	char baseGame[64];
};

extern RadOptions_t options;

void Print(const char *fmt, ...);
void Warning(int level, const char *fmt, ...);
bool ParseCommandLine(int argc, const char **argv);
