#pragma once

// savememory.h: buffers of the savegame system.

#include "g_save.h"

struct MemoryFile;
struct SaveGame;

typedef const byte *SaveMemoryAddress;

enum SaveHandleType
{
	SAVE_GAME_HANDLE,
	SAVE_DEMO_HANDLE,
	SAVE_PERSISTENT_HANDLE,
	SAVE_LAST_COMMITTED
};

#define MAX_SAVE_BUFFER_SIZE 0x280000

MemoryFile *SaveMemory_GetMemoryFile( SaveGame *save );
SaveGame *SaveMemory_GetSaveHandle( SaveHandleType type );
void SaveMemory_InitializeSaveSystem();
void SaveMemory_ShutdownSaveSystem();
int SaveMemory_GenerateSaveId();
void SaveMemory_InitializeGameSave( SaveGame *save );
void SaveMemory_InitializeTempSave( SaveGame *save );
void SaveMemory_FinalizeSave( SaveGame *save );
void SaveMemory_FinalizeSaveToDisk( SaveGame *save );
void SaveMemory_InitializeLoad( SaveGame *save );
void SaveMemory_FinalizeLoad( SaveGame *save );
void SaveMemory_FinalizeSaveCommit( SaveGame *save );
void SaveMemory_CleanupSaveMemory();
bool SaveMemory_IsSuccessful( SaveGame *save );
bool SaveMemory_IsSaving( SaveGame *save );
bool SaveMemory_IsLoading( SaveGame *save );
bool SaveMemory_IsWaitingForCommit( SaveGame *save );
const byte *SaveMemory_GetBodyBuffer( SaveGame *save );
int SaveMemory_GetBodyBufferSize( SaveGame *save );
int SaveMemory_CalculateChecksum( SaveGame *save );
void SaveMemory_InitializeLoadFromBuffer( SaveGame *save, byte *buffer, int length );
void SaveMemory_SaveWrite( const void *data, int len, SaveGame *handle );
void SaveMemory_LoadRead( void *buffer, int len, SaveGame *handle );
void SaveMemory_SetLoadPosition( SaveGame *save, SaveMemoryAddress address );
int SaveMemory_GetTotalLoadSize( SaveGame *save );
int SaveMemory_GetRemainingLoadSize( SaveGame *save );
SaveMemoryAddress SaveMemory_GetCurrentAddress( SaveGame *save );
int SaveMemory_GetBufferSize( SaveMemoryAddress begin, SaveMemoryAddress end, SaveGame *save );
void SaveMemory_WriteIntToAddress( const int data, SaveMemoryAddress address, SaveGame *save );
void *SaveMemory_ReserveForDirectWrite( int maxsize, SaveGame *save );
void SaveMemory_ReleaseFromDirectWrite( int actualsize, SaveGame *save );
const void *SaveMemory_ReserveForDirectRead( int size, SaveGame *save );
void SaveMemory_CreateHeader( const char *cleanUserName, const char *description, const char *screenshot, int checksum, bool demoPlayback, SaveType saveType, int saveId, SaveGame *save );
const SaveHeader *SaveMemory_GetHeader( SaveGame *save );
fileHandle_t SaveMemory_ReadLoadFromDevice( const char *filename, int checksum, qboolean useLoadedSourceFiles, SaveGame **save );
bool SaveMemory_IsRecentlyLoaded();
bool SaveMemory_IsCommittedSaveAvailable( const char *filename, int checksum );
bool SaveMemory_IsCurrentCommittedSaveValid();
bool SaveMemory_CommitSave( SaveGame *save, int saveId );
void SaveMemory_RollbackSave( SaveGame *save );
SaveGame *SaveMemory_GetLastCommittedSave();
qboolean SaveMemory_WriteSaveToDisk( SaveGame *save );
bool SaveMemory_IsWrittenToDisk( SaveGame *save );
bool SaveMemory_ForceCommitSave( SaveGame *save );
bool SaveMemory_IsCommitForced();
void SaveMemory_ClearForcedCommitFlag();
