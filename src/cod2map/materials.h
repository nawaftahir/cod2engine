#pragma once
#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../common/radassert.h"
#include "../src/universal/com_files.h"
#include "../common/targetplatform.h"

typedef struct shaderInfo_s {
	char name[64];
	int surfaceFlags;
	int contentFlags;
	unsigned short toolFlagsWord;
	short _pad74;
	int unused76;
	int unused80;
	int texSortKey;
	float subdivisions;
	int reserved92;
	int globalTexture;
	int unused100;
	int noClip;
	int surfFlags_bit7;
	int autoTexScaleW;
	int autoTexScaleH;
	unsigned char *alphaMask;
} shaderInfo_t;

typedef struct MatFileHeader_s {
	int nameOfs;
	int refImageOfs;
	unsigned short hashIndex;
	unsigned short sortedIndex;
	unsigned char gameFlags;
	char pad0D[3];
	unsigned int maxDeformMove;
	char pad14[2];
	unsigned short toolFlags;
	unsigned int locale;
	unsigned short autoTexScaleW;
	unsigned short autoTexScaleH;
	float tessSize;
	int surfaceFlags;
	int contentFlags;
} MatFileHeader_t;

typedef struct MatExpandRegion_s {
	shaderInfo_t materialCache[4096];
	int materialCount;
	// original names unknown
	int UNNAMED_4;
	void *UNNAMED_8; // original name unknown
	int UNNAMED_10[9]; // original name unknown
	float defaultTessSize;
} MatExpandRegion_t;

#define CONTENTS_NONCOLLIDING 0x00000004
#define TOOL_TYPE_MASK 0x0070
#define TOOL_TYPE_NONCOLLIDE 0x0020

extern MatExpandRegion_t g_matExpandRegion;
