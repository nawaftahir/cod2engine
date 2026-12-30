#pragma once

#ifndef NDEBUG
#include "../universal/q_shared.h"
#endif

enum
{
	MEMORY_NODE_BITS = 0x10,
	MEMORY_NODE_COUNT = 0x10000,
	MT_SIZE = 0x80000,
	REFSTRING_STRING_OFFSET = 0x4,
};

enum
{
	MT_NODE_SIZE = 0x8
};

struct MemoryNode
{
	unsigned short prev;
	unsigned short next;
	unsigned int padding;	// original name unknown
};

struct scrMemTreePub_t
{
	char *mt_buffer;
};

extern scrMemTreePub_t scrMemTreePub;

typedef struct ALIGNED(128) scrMemTreeGlob_s
{
	MemoryNode nodes[MEMORY_NODE_COUNT];
	char leftBits[256];
	char numBits[256];
	unsigned char logBits[256];
	unsigned short head[MEMORY_NODE_BITS + 1];
	int totalAlloc;
	int totalAllocBuckets;
} scrMemTreeGlob_t;
#if defined(__i386__)
static_assert((sizeof(scrMemTreeGlob_t) == 0x80380), "ERROR: scrMemTreeGlob_t size is invalid!");
#endif

void MT_Init();
byte *MT_InitForceAlloc();
void MT_ForceAllocIndex(unsigned char *allocBits, unsigned int nodeNum, int numBytes);
void MT_FinishForceAlloc(unsigned char *allocBits);
unsigned short MT_AllocIndex(int numBytes, int type);
void MT_FreeIndex(unsigned int nodeNum, int numBytes);
void* MT_Alloc(int numBytes, int type);
void MT_Free(void* p, int numBytes);
int MT_Realloc(int oldNumBytes, int newNumbytes);
byte* MT_GetRefByIndex(int index);
int MT_GetIndexByRef(byte* p);
void MT_DumpTree();
#ifndef W32_CLIENT
int MT_GetSubTreeSize(int nodeNum);
void MT_InitBits();
void MT_SafeFreeIndex( unsigned int nodeNum );
#endif

#if defined(COD2RAD) || defined(W32_CLIENT)
#define RAD_EXTERN
#else
#define RAD_EXTERN static
#endif
