#pragma once
#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../cod2rad/radassert.h"
#include "../src/universal/com_files.h"
#include "../common/targetplatform.h"

typedef struct ShaderInfo_s {
	char name[64];
	int contentFlags;
	int surfaceFlags;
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
	unsigned char *mask;
} ShaderInfo_t;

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
	ShaderInfo_t materialCache[4096];
	int materialCount;
	// not referenced in retail, names unknown; the 64-bit exe has four bytes more, so one of them is a pointer
	int UNNAMED_4;
	void *UNNAMED_8;
	int UNNAMED_10[9];
	float defaultTessSize;
	char assertFlag_info;
	char assertFlag_matDir;
	char assertFlag_matDir0;
	char assertFlag_platform;
} MatExpandRegion_t;

#define CONTENTS_NONCOLLIDING 0x00000004
#define TOOL_TYPE_MASK 0x0070
#define TOOL_TYPE_NONCOLLIDE 0x0020

extern MatExpandRegion_t g_matExpandRegion;
