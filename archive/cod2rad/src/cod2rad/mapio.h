#pragma once
#include "cod2rad.h"

// map entity (retail: 0x24 bytes, key/value list at +0x20), table entities
struct MapEpair_t
{
	MapEpair_t *next;
	const char *key;
	const char *value;
};

struct MapEntity_t
{
	float origin[3];
	void *pad0c[2];
	int pad14[3];
	MapEpair_t *epairs;
};

// bsp model (retail: 0x30 bytes)
struct MapBspModel_t
{
	char pad00[0x18];
	int firstTriSoup;
	int numTriSoups;
	char pad20[0x10];
};

extern "C" MapEntity_t entities[];
extern "C" int num_entities;
extern "C" MapBspModel_t dmodels[];
extern "C" int nummodels;
extern "C" BspTriSoup_t diskTriangleSoups[];
