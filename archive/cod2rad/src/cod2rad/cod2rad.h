#pragma once
// cod2rad shared header: what retail cod2rad.exe proves. Types and sizes come from the retail code.

#include "../src/universal/q_shared.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"
#include "../src/universal/dvar.h"
void Error(const char *fmt, ...);

#include "radassert.h"

// disk bsp surface (retail: 16 bytes)
struct BspTriSoup_t
{
	unsigned short materialIndex;
	unsigned short lightmapIndex;
	int firstVertex;
	unsigned short vertexCount;
	unsigned short indexCount;
	int firstIndex;
};

// material name table entry (retail: 72 bytes)
struct BspMaterial_t
{
	char name[64];
	int surfaceFlags;
	int contentFlags;
};

// masked material from FindMaskMaterial (retail reads +0x40 flags, +0x48 tool flags,
// +0x70 width, +0x74 height, +0x78 mask bits)
struct MskMaterial_t
{
	char pad00[0x40];
	int flags;
	char pad44[4];
	unsigned char toolFlags;
	char pad49[0x70 - 0x49];
	int width;
	int height;
	unsigned char *mask;
};

extern "C" int diskVertCount;
extern "C" BspMaterial_t dshaders[];
extern "C" unsigned short drawIndexes[];

// cod2map/materials.cpp; MskMaterial_t is the part of its ShaderInfo_t cod2rad reads
extern "C" MskMaterial_t *LoadMaterial(const char *name);
