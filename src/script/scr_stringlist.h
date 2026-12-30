#pragma once

#include "scr_memorytree.h"

struct ALIGNED(4) RefString
{
	union
	{
		struct
		{
			unsigned int byteLen : 8;
			unsigned int user : 8;
			unsigned int refCount : 16;
		};
#ifdef NDEBUG
		volatile int data;
#else
		int data;
#endif
	};
	char str[1];
};

#define HASH_TABLE_SIZE 16384

enum hash_stat_t
{
	HASH_STAT_FREE = 0x0,
	HASH_STAT_MOVABLE = 0x4000,
	HASH_STAT_HEAD = 0x8000,
	HASH_STAT_MASK = 0xC000,
};

#define HASH_NEXT_MASK 0x3FFF

struct HashEntry
{
	unsigned short status_next;
	union
	{
		unsigned short prev;
		unsigned short str;
	};
};

typedef struct ALIGNED(128) scrStringGlob_s
{
	HashEntry hashTable[HASH_TABLE_SIZE];
	bool inited;
	HashEntry *nextFreeEntry;
} scrStringGlob_t;
#if defined(__i386__)
static_assert((sizeof(scrStringGlob_t) == 0x10080), "ERROR: scrStringGlob_t size is invalid!");
#endif

const char* SL_ConvertToString(unsigned int index);
extern "C" unsigned int SL_ConvertToLowercase(unsigned int stringValue, unsigned int user, int type);
unsigned int SL_ConvertFromString(const char *str);
#ifdef W32_CLIENT
unsigned int SL_GetLowercaseStringOfLen(const char *upperstring, unsigned int user, unsigned int len, int type);
#endif
unsigned int SL_GetLowercaseString_(const char *str, unsigned int user, int type);
#ifdef W32_CLIENT
unsigned int GetHashCode(const char *str, unsigned int len);
void SL_FreeString(unsigned int stringValue, RefString *refStr, unsigned int len);
void SL_AddUserInternal(RefString *refStr, unsigned int user);
#endif
extern "C" unsigned int SL_GetStringOfLen(const char *str, unsigned int user, unsigned int len, int type);
unsigned int SL_FindStringOfLen(const char *str, unsigned int len);
unsigned int SL_FindLowercaseString(const char *upperstring);
unsigned int SL_FindString(const char *string);
extern "C" unsigned int SL_GetString_(const char *str, unsigned int user, int type);
unsigned int SL_GetString(const char *str, unsigned int user);
unsigned int SL_GetLowercaseString(const char *str, unsigned int user);
unsigned int SL_GetStringForInt(int i);
unsigned int SL_GetStringForFloat(float f);
unsigned int SL_GetStringForVector(const float *v);
int SL_GetStringLen(unsigned int stringValue);
void SL_RemoveRefToStringOfLen(unsigned int stringValue, unsigned int len);
void SL_RemoveRefToString(unsigned int stringValue);
extern "C" void SL_TransferRefToUser(unsigned int stringIndex, unsigned int user);
void SL_AddRefToString(unsigned int stringValue);
void SL_ShutdownSystem(unsigned int user);
void SL_Shutdown();
void SL_Clear();
void SL_Init();
void SL_Restart();
#ifndef W32_CLIENT
RefString *GetRefString(unsigned int stringValue);
RefString *GetRefString(const char* string);
#endif

enum
{
	SCR_SYS_GAME = 1
};

#ifndef NDEBUG
void Scr_TerminalError(const char *error);
int SL_IsLowercaseString(unsigned int stringValue);
const char *SL_DebugConvertToString(unsigned int stringValue);
#endif
