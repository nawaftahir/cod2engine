#pragma once

#include "../qcommon/qcommon.h"
#include "../renderer/tr_public.h"

typedef struct centity_s centity_t;

enum CubemapShot
{
	CUBEMAPSHOT_NONE = 0,
	CUBEMAPSHOT_UP = 1,
	CUBEMAPSHOT_DOWN = 2,
	CUBEMAPSHOT_LEFT = 3,
	CUBEMAPSHOT_RIGHT = 4,
	CUBEMAPSHOT_FRONT = 5,
	CUBEMAPSHOT_BACK = 6,
	CUBEMAPSHOT_COUNT = 7
};

enum DemoType
{
	DEMO_TYPE_NONE = 0,
	DEMO_TYPE_CLIENT = 1,
	DEMO_TYPE_SERVER = 2
};

#define MAX_GAMESTATE_CHARS 0x20000

struct gameState_t
{
	int stringOffsets[2048];
	char stringData[MAX_GAMESTATE_CHARS];
	int dataCount;
};

struct snapshot_t
{
	int snapFlags;
	int ping;
	int serverTime;
	playerState_t ps;
	int numEntities;
	int numClients;
	entityState_t entities[256];
	clientState_t clients[64];
	int serverCommandSequence;
};
