#pragma once

// Memory buffer and field table types

#include "saveheader.h"
#include "../universal/memfile.h"

enum saveFieldtype_t
{
	SF_NONE = 0,
	SF_STRING = 1,
	SF_ENTITY = 2,
	SF_CLIENT = 3,
	SF_ACTOR = 4,
	SF_SENTIENT = 5,
	SF_VEHICLE = 6,
	SF_TURRETINFO = 7,
	SF_THREAD = 8,
	SF_ANIMSCRIPT = 9,
	SF_PATHNODE = 10,
	SF_ANIMTREE = 11,
	SF_TYPE_TAG_INFO = 12,
	SF_TYPE_SCRIPTED = 13,
	SF_MODELBYTE = 14,
	SF_MODELINT = 15
};

struct PendingSave
{
	char filename[64];
	char description[256];
	char screenShotName[64];
	int saveId;
	SaveType saveType;
	unsigned int commitLevel;
};

struct SaveImmediate
{
	fileHandle_t f;
	int saveByteCount;
};

void G_Save_Decode(byte *in, int insize, byte *out, int outsize);
bool G_CommitSavedGame(int saveId);
void G_PreLoadGame(int checksum, qboolean *useLoadedSourceFiles, SaveGame **save);
qboolean G_LoadErrorCleanup();
void ReadField(const saveField_t *field, byte *base, byte *original, SaveGame *save);
void ReadPathNodes(SaveGame *save);
void WriteField1(const saveField_t *field, const byte *base, byte *original);
void Scr_FreeEntityFields(gentity_t *ent);
void Scr_FreeActorFields(actor_t *pActor);
void Scr_FreeSentientFields(sentient_t *sentient);
void G_ClearAllConfigstrings();
void WritePathNodes(SaveGame *save);
void WriteField2(const saveField_t *field, byte *base, SaveGame *save);
void ReadClient(gclient_t *client, int size, SaveGame *save);
qboolean G_LoadWeapons(SaveGame *save);
void G_InitLoadGame(SaveGame *save);
void G_LoadGame(int checksum, SaveGame *save);
void G_LoadPersistent();
void WriteClient(gclient_t *cl, SaveGame *save);
void PersWriteClient(gclient_t *cl, SaveGame *save);
void G_SavePersistent(const char *nextmap);
