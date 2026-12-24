#pragma once

typedef struct PlatformEntry_s {
	int platformId;
	const char *name;
	int bigEndian;
	const char *basePath;
	const char *materialDirectory;
} PlatformEntry_t;

#define PLATFORM_COUNT 2

extern const PlatformEntry_t platformTable[PLATFORM_COUNT];
extern "C" const PlatformEntry_t *targetPlatform;
