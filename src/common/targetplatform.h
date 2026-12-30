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
#ifdef COD2MAP
extern "C" {
#endif
extern const PlatformEntry_t *targetPlatform;
const PlatformEntry_t *GetPlatformById(int platformId);
int SetTargetPlatformByName(char *cmdlineSwitch);
int ValidatePlatformSet(void);
#ifdef COD2MAP
}
#endif
