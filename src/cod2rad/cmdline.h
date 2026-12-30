#pragma once
#include "../common/threads.h"

// original names unknown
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
void PrintDuration(int milliseconds);
void StartProgress(const char *name);
void SetProgress(int completed, int total);
void AddProgress(int count);
void EndProgress();
bool ParseCommandLine(int argc, const char **argv);
