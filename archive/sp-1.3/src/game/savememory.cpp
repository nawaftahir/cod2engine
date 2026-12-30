#include "g_local.h"
#include "savememory.h"
#include "savedevice.h"
#include "../universal/memfile.h"

extern int Com_RealTime( qtime_t *qtime );
#include "../zlib/zlib.h"

// compress2 needs the source size plus 0.1% and 12 bytes
#define COMPRESS_BUFFER_SIZE( size ) ( ( size ) - (int)( ( size ) * -0.001f ) + 13 )

enum SaveBufferState
{
	MEMCLEAR,
	MEMALLOCATING,
	MEMALLOCATED,
	SAVING,
	AWAITING_COMMIT,
	COMMITTED,
	LOADING
};

struct SaveGame
{
	MemoryFile memFile;
	SaveBufferState saveState;
	byte *loadEnd;
	SaveHeader header;
	bool isUsingGlobalBuffer;
	bool isDirectWriteActive;
	bool isWrittenToDisk;
};

struct SaveMemoryGlob
{
	SaveGame *committedGameSave;
	SaveGame *currentGameSave;
	SaveGame game0;
	SaveGame game1;
	SaveGame demo;
	byte buffer0[MAX_SAVE_BUFFER_SIZE];
	byte buffer1[MAX_SAVE_BUFFER_SIZE];
	byte buffer2[MAX_SAVE_BUFFER_SIZE];
	byte compressBuffer[COMPRESS_BUFFER_SIZE( MAX_SAVE_BUFFER_SIZE )];
	int compressBufferSize;
	bool isRecentlyLoaded;
	bool isCommitForced;
};

static ALIGNED(128) SaveMemoryGlob saveMemoryGlob;
static int g_saveId;

MemoryFile *SaveMemory_GetMemoryFile( SaveGame *save )
{
	return &save->memFile;
}

SaveGame *SaveMemory_GetSaveHandle( SaveHandleType type )
{
	switch ( type )
	{
	case SAVE_GAME_HANDLE:
		return saveMemoryGlob.currentGameSave;

	case SAVE_DEMO_HANDLE:
	case SAVE_PERSISTENT_HANDLE:
		return &saveMemoryGlob.demo;

	case SAVE_LAST_COMMITTED:
		return saveMemoryGlob.committedGameSave;
	}

	return NULL;
}

static void SaveMemory_ClearSaveGame( SaveGame *saveGame, bool isUsingGlobalBuffer )
{
	memset( saveGame, 0, sizeof( *saveGame ) );
	saveGame->isUsingGlobalBuffer = isUsingGlobalBuffer;
}

static void SaveMemory_ResetGameBuffers()
{
	SaveMemory_ClearSaveGame( &saveMemoryGlob.game0, true );
	SaveMemory_ClearSaveGame( &saveMemoryGlob.game1, true );
	saveMemoryGlob.game0.memFile.buffer = saveMemoryGlob.buffer0;
	saveMemoryGlob.game1.memFile.buffer = saveMemoryGlob.buffer1;
	saveMemoryGlob.game0.memFile.bufferSize = MAX_SAVE_BUFFER_SIZE;
	saveMemoryGlob.game1.memFile.bufferSize = MAX_SAVE_BUFFER_SIZE;
	saveMemoryGlob.committedGameSave = &saveMemoryGlob.game0;
	saveMemoryGlob.currentGameSave = &saveMemoryGlob.game1;
}

void SaveMemory_InitializeSaveSystem()
{
	SaveMemory_ClearSaveGame( &saveMemoryGlob.demo, false );
	SaveMemory_ResetGameBuffers();
	saveMemoryGlob.isRecentlyLoaded = false;
}

void SaveMemory_ShutdownSaveSystem()
{
	saveMemoryGlob.committedGameSave = NULL;
	saveMemoryGlob.currentGameSave = NULL;
}

static void SaveMemory_AllocateTempMemory( SaveGame *save )
{
	save->saveState = SAVING;
	MemFile_InitForWriting( &save->memFile, MAX_SAVE_BUFFER_SIZE, saveMemoryGlob.buffer2, false );
}

static void SaveMemory_AllocateHeapMemory( SaveGame *save, unsigned int size )
{
	if ( size >= MAX_SAVE_BUFFER_SIZE )
	{
		Com_Error( ERR_DROP, "SaveMemory_AllocateHeapMemory: failed to alloc %d bytes", size );
	}

	MemFile_InitForReading( &save->memFile, size, saveMemoryGlob.buffer2 );
}

static void SaveMemory_FreeMemory( SaveGame *save )
{
	if ( save->memFile.buffer )
	{
		MemFile_Shutdown( &save->memFile );
		save->saveState = MEMCLEAR;
	}
}

int SaveMemory_GenerateSaveId()
{
	return ++g_saveId;
}

void SaveMemory_InitializeGameSave( SaveGame *save )
{
	MemFile_InitForWriting( &save->memFile, MAX_SAVE_BUFFER_SIZE, save->memFile.buffer, false );
	save->saveState = SAVING;
	saveMemoryGlob.isRecentlyLoaded = false;
}

void SaveMemory_InitializeTempSave( SaveGame *save )
{
	SaveMemory_FreeMemory( save );
	SaveMemory_AllocateTempMemory( save );
}

void SaveMemory_FinalizeSave( SaveGame *save )
{
	save->saveState = AWAITING_COMMIT;
	if ( !save->isUsingGlobalBuffer )
	{
		SaveMemory_FreeMemory( save );
	}
}

void SaveMemory_FinalizeSaveToDisk( SaveGame *save )
{
	save->saveState = AWAITING_COMMIT;
	SaveMemory_WriteSaveToDisk( save );
	if ( !save->isUsingGlobalBuffer )
	{
		SaveMemory_FreeMemory( save );
	}
}

void SaveMemory_InitializeLoad( SaveGame *save )
{
	MemFile_InitForReading( &save->memFile, save->memFile.bufferSize, save->memFile.buffer );
	save->saveState = LOADING;
}

void SaveMemory_FinalizeLoad( SaveGame *save )
{
	if ( !save->isUsingGlobalBuffer )
	{
		SaveMemory_FreeMemory( save );
	}
	else
	{
		save->saveState = COMMITTED;
		saveMemoryGlob.isRecentlyLoaded = true;
	}
}

void SaveMemory_FinalizeSaveCommit( SaveGame *save )
{
	save->saveState = COMMITTED;
}

void SaveMemory_CleanupSaveMemory()
{
	if ( saveMemoryGlob.currentGameSave )
	{
		SaveMemory_RollbackSave( saveMemoryGlob.currentGameSave );
	}

	if ( saveMemoryGlob.demo.saveState != MEMCLEAR )
	{
		SaveMemory_FreeMemory( &saveMemoryGlob.demo );
	}
}

bool SaveMemory_IsSuccessful( SaveGame *save )
{
	return !save->memFile.memoryOverflow;
}

bool SaveMemory_IsSaving( SaveGame *save )
{
	return save->saveState == SAVING || save->saveState == AWAITING_COMMIT;
}

bool SaveMemory_IsLoading( SaveGame *save )
{
	return save->saveState == LOADING;
}

bool SaveMemory_IsWaitingForCommit( SaveGame *save )
{
	return save->saveState == AWAITING_COMMIT;
}

const byte *SaveMemory_GetBodyBuffer( SaveGame *save )
{
	return save->memFile.buffer;
}

int SaveMemory_GetBodyBufferSize( SaveGame *save )
{
	return save->memFile.bytesUsed;
}

int SaveMemory_CalculateChecksum( SaveGame *save )
{
	return Com_BlockChecksum( save->memFile.buffer, save->header.bodySize );
}

void SaveMemory_InitializeLoadFromBuffer( SaveGame *save, byte *buffer, int length )
{
	MemFile_InitForReading( &save->memFile, length, buffer );
	save->loadEnd = buffer + length;
	save->header.bodySize = length;
	save->header.saveCheckSum = SaveMemory_CalculateChecksum( save );
	save->saveState = LOADING;
}

void SaveMemory_SaveWrite( const void *data, int len, SaveGame *handle )
{
	MemFile_WriteData( &handle->memFile, len, data );
}

void SaveMemory_LoadRead( void *buffer, int len, SaveGame *handle )
{
	MemFile_ReadData( &handle->memFile, len, buffer );
}

void SaveMemory_SetLoadPosition( SaveGame *save, SaveMemoryAddress address )
{
	save->memFile.bytesUsed = address - save->memFile.buffer;
}

int SaveMemory_GetTotalLoadSize( SaveGame *save )
{
	return save->loadEnd - save->memFile.buffer;
}

int SaveMemory_GetRemainingLoadSize( SaveGame *save )
{
	return save->loadEnd - ( save->memFile.buffer + save->memFile.bytesUsed );
}

SaveMemoryAddress SaveMemory_GetCurrentAddress( SaveGame *save )
{
	return save->memFile.buffer + save->memFile.bytesUsed;
}

int SaveMemory_GetBufferSize( SaveMemoryAddress begin, SaveMemoryAddress end, SaveGame *save )
{
	return end - begin;
}

void SaveMemory_WriteIntToAddress( const int data, SaveMemoryAddress address, SaveGame *save )
{
	*(int *)address = data;
}

void *SaveMemory_ReserveForDirectWrite( int maxsize, SaveGame *save )
{
	if ( save->memFile.bytesUsed + maxsize > save->memFile.bufferSize )
	{
		Com_Error( ERR_DROP, "\x15Not enough memory in save buffer for direct write. \n" );
	}

	save->isDirectWriteActive = true;
	return save->memFile.buffer + save->memFile.bytesUsed;
}

void SaveMemory_ReleaseFromDirectWrite( int actualsize, SaveGame *save )
{
	if ( save->memFile.bytesUsed + actualsize > save->memFile.bufferSize )
	{
		Com_Error( ERR_DROP, "\x15Not enough memory in save buffer for direct write. \n" );
	}

	save->memFile.bytesUsed += actualsize;
	save->isDirectWriteActive = false;
}

const void *SaveMemory_ReserveForDirectRead( int size, SaveGame *save )
{
	byte *buffer;

	buffer = save->memFile.buffer + save->memFile.bytesUsed;
	MemFile_SkipData( &save->memFile, size );
	return buffer;
}

/*
==================
SaveMemory_CreateHeader
==================
*/
void SaveMemory_CreateHeader( const char *cleanUserName, const char *description, const char *screenshot, int checksum, bool demoPlayback, SaveType saveType, int saveId, SaveGame *save )
{
	dvar_t *mapname;
	dvar_t *campaign;
	int health;

	memset( &save->header, 0, sizeof( save->header ) );
	save->header.internalSave = saveType == SAVE_TYPE_INTERNAL;
	save->header.demoPlayback = demoPlayback;
	save->header.saveVersion = SAVE_VERSION;

	mapname = Dvar_RegisterString( "mapname", "", DVAR_SERVERINFO | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	save->header.saveId = saveId;
	strncpy( save->header.mapName, mapname->current.string, sizeof( save->header.mapName ) );
	strncpy( save->header.buildNumber, getBuildNumber(), sizeof( save->header.buildNumber ) );
	strncpy( save->header.changeList, "", sizeof( save->header.changeList ) );
	save->header.gameCheckSum = checksum;
	save->header.saveCheckSum = Com_BlockChecksum( save->memFile.buffer, save->memFile.bytesUsed );
	Scr_GetChecksum( save->header.scrCheckSum );

	campaign = Dvar_RegisterString( "ui_campaign", "american", 0x400 | DVAR_CHANGEABLE_RESET );
	strncpy( save->header.campaign, campaign->current.string, sizeof( save->header.campaign ) );

	if ( screenshot )
		strncpy( save->header.screenShotName, screenshot, sizeof( save->header.screenShotName ) );
	else
		save->header.screenShotName[0] = 0;

	strncpy( save->header.filename, cleanUserName, sizeof( save->header.filename ) );

	if ( description )
		strncpy( save->header.description, description, sizeof( save->header.description ) );
	else
		save->header.description[0] = 0;

	if ( g_entities[0].health && g_entities[0].client->pers.maxHealth )
	{
		health = (float)( g_entities[0].health * 100 ) / g_entities[0].client->pers.maxHealth;
		if ( health < 1 )
			health = 1;
		else if ( health > 100 )
			health = 100;
	}
	else
	{
		health = 1;
	}
	save->header.health = health;
	save->header.skill = g_gameskill->current.integer;

	Com_RealTime( &save->header.time );
	save->header.bodySize = save->memFile.bytesUsed;
	save->isWrittenToDisk = false;
}

const SaveHeader *SaveMemory_GetHeader( SaveGame *save )
{
	return &save->header;
}

static void SaveMemory_CreateCompressedSaveGame( SaveGame *save )
{
	int bodySize;
	int compressBufferSize;

	bodySize = save->memFile.bytesUsed;
	compressBufferSize = COMPRESS_BUFFER_SIZE( bodySize );
	compress2( saveMemoryGlob.compressBuffer, (uLongf *)&compressBufferSize, save->memFile.buffer, bodySize, Z_BEST_SPEED );
	saveMemoryGlob.compressBufferSize = compressBufferSize;
	Com_Printf( "SaveMemory_CreateCompressedSaveGame: Compressed %d bytes (of %d bytes) into %d bytes\n", bodySize, save->memFile.bufferSize, compressBufferSize );
}

static void SaveMemory_DecompressLoad( byte *compressedBuffer, byte *compressedBufferEnd, byte *expansionBuffer, int expectedSize )
{
	int compressedSize;
	int expandedSize;
	int result;

	compressedSize = compressedBufferEnd - compressedBuffer;
	expandedSize = expectedSize;
	result = uncompress( expansionBuffer, (uLongf *)&expandedSize, compressedBuffer, compressedSize );
	if ( result != Z_OK || expandedSize != expectedSize )
	{
		G_SaveError( ERR_DROP, "\x15SaveMemory_DecompressLoad: decompress failed.\n" );
	}

	Com_Printf( "G_loadGame: Uncompressed %lu bytes into %lu bytes\n", compressedSize, expandedSize );
}

/*
==================
SaveMemory_ReadLoadFromDevice

Reads and checks a savegame file. The file stays open for the script source behind the body.
==================
*/
fileHandle_t SaveMemory_ReadLoadFromDevice( const char *filename, int checksum, qboolean useLoadedSourceFiles, SaveGame **save )
{
	int scr_checksum[3];
	int byteCount;
	fileHandle_t fileHandle;
	SaveHeader header;
	byte *compressedBuffer;
	byte *compressedBufferEnd;
	dvar_t *campaign;

	SaveMemory_ResetGameBuffers();

	header.isUsingScriptChecksum = true;
	if ( OpenDevice( filename, &fileHandle ) < 0 )
	{
		CloseDevice( fileHandle );
		G_SaveError( ERR_DROP, "\x15G_LoadGame: savegame '%s' not found", filename );
	}

	if ( ReadFromDevice( &header, sizeof( header ), fileHandle ) != sizeof( header ) )
	{
		CloseDevice( fileHandle );
		G_SaveError( ERR_DROP, "\x15G_LoadGame: bad read\n" );
	}

	if ( header.saveVersion != SAVE_VERSION )
	{
		CloseDevice( fileHandle );
		G_SaveError( ERR_DROP, "\x15G_LoadGame: savegame '%s' is wrong version (%i, should be %i)\n%s", header.filename, header.saveVersion, SAVE_VERSION, header.buildNumber );
	}

	if ( header.bufLength > MAX_SAVE_BUFFER_SIZE )
	{
		CloseDevice( fileHandle );
		G_SaveError( ERR_DROP, "\x15G_LoadGame: savegame '%s' is larger (%d bytes) than the maximum allowed loadable save file ( %d bytes)", filename, header.bufLength, MAX_SAVE_BUFFER_SIZE );
	}

	byteCount = ReadFromDevice( saveMemoryGlob.game1.memFile.buffer, header.bufLength, fileHandle );
	if ( byteCount != header.bufLength )
	{
		CloseDevice( fileHandle );
		G_SaveError( ERR_DROP, "\x15G_LoadGame: bad read\n" );
	}

	campaign = Dvar_RegisterString( "ui_campaign", "american", 0x400 | DVAR_CHANGEABLE_RESET );
	Dvar_SetString( campaign, header.campaign );
	compressedBuffer = saveMemoryGlob.game1.memFile.buffer;
	compressedBufferEnd = saveMemoryGlob.game1.memFile.buffer + byteCount;

	Com_Printf( "Save game build number: %s\n", header.buildNumber );
	Com_Printf( "Save game changelist: %s\n", header.changeList );

	if ( header.gameCheckSum != checksum )
	{
		CloseDevice( fileHandle );
		G_SaveError( ERR_DROP, "\x15G_LoadGame: the bsp file has changed since the game was saved\n%s", header.buildNumber );
	}

	if ( !useLoadedSourceFiles )
	{
		header.isBadChecksum = false;
	}
	else
	{
		Scr_GetChecksum( scr_checksum );

		if ( scr_checksum[0] == header.scrCheckSum[0] && scr_checksum[1] == header.scrCheckSum[1] && scr_checksum[2] == header.scrCheckSum[2] )
		{
			header.isBadChecksum = false;
		}
		else
		{
			header.isBadChecksum = true;
		}
	}

	if ( header.demoPlayback )
	{
		*save = &saveMemoryGlob.demo;
		SaveMemory_FreeMemory( &saveMemoryGlob.demo );
		SaveMemory_AllocateHeapMemory( *save, header.bodySize );
	}
	else
	{
		if ( header.bodySize > MAX_SAVE_BUFFER_SIZE )
		{
			CloseDevice( fileHandle );
			G_SaveError( ERR_DROP, "\x15G_LoadGame: savegame '%s' is larger (%d bytes) than the maximum allowed loadable uncompressed save file ( %d bytes)", filename, header.bodySize, MAX_SAVE_BUFFER_SIZE );
		}

		*save = saveMemoryGlob.committedGameSave;
	}

	( *save )->isWrittenToDisk = false;
	( *save )->header = header;
	SaveMemory_DecompressLoad( compressedBuffer, compressedBufferEnd, ( *save )->memFile.buffer, header.bodySize );
	( *save )->loadEnd = ( *save )->memFile.buffer + header.bodySize;

	return fileHandle;
}

bool SaveMemory_IsRecentlyLoaded()
{
	return saveMemoryGlob.isRecentlyLoaded;
}

bool SaveMemory_IsCommittedSaveAvailable( const char *filename, int checksum )
{
	const SaveHeader *header;

	if ( saveMemoryGlob.committedGameSave )
	{
		header = SaveMemory_GetHeader( saveMemoryGlob.committedGameSave );
		if ( header->filename[0] && !strncmp( filename, header->filename, strlen( header->filename ) ) && checksum == header->gameCheckSum )
		{
			return true;
		}
	}

	return false;
}

bool SaveMemory_IsCurrentCommittedSaveValid()
{
	if ( !saveMemoryGlob.committedGameSave )
		return false;
	return saveMemoryGlob.committedGameSave->saveState == COMMITTED;
}

bool SaveMemory_CommitSave( SaveGame *save, int saveId )
{
	SaveGame *newcurrentBuffer;

	if ( !SaveMemory_IsWaitingForCommit( save ) )
	{
		Com_Printf( "Attempting to commit an invalid save buffer\n" );
		return false;
	}

	newcurrentBuffer = saveMemoryGlob.committedGameSave;
	saveMemoryGlob.committedGameSave = saveMemoryGlob.currentGameSave;
	saveMemoryGlob.currentGameSave = newcurrentBuffer;
	saveMemoryGlob.committedGameSave->saveState = COMMITTED;
	saveMemoryGlob.committedGameSave->loadEnd = saveMemoryGlob.committedGameSave->memFile.buffer + saveMemoryGlob.committedGameSave->memFile.bytesUsed;
	SV_SetLastSaveName( save->header.filename );

	return true;
}

void SaveMemory_RollbackSave( SaveGame *save )
{
	if ( SaveMemory_IsWaitingForCommit( save ) )
	{
		save->saveState = MEMCLEAR;
	}
}

SaveGame *SaveMemory_GetLastCommittedSave()
{
	return saveMemoryGlob.committedGameSave;
}

/*
==================
SaveMemory_WriteSaveToDisk
==================
*/
qboolean SaveMemory_WriteSaveToDisk( SaveGame *save )
{
	int timeCompressStart;
	int timeCompressComplete;
	int timeWriteComplete;
	qboolean error;
	const SaveHeader *saveHeader = &save->header;

	if ( save->saveState != AWAITING_COMMIT && save->saveState != COMMITTED )
	{
		Com_Printf( "Attempting to write an invalid save buffer" );
		return qfalse;
	}

	timeCompressStart = Sys_Milliseconds();
	SaveMemory_CreateCompressedSaveGame( save );
	timeCompressComplete = Sys_Milliseconds();
	error = WriteSaveToDevice( saveMemoryGlob.compressBuffer, saveMemoryGlob.compressBufferSize, saveHeader );
	timeWriteComplete = Sys_Milliseconds();

	Com_Printf( "Time compress start: %i ms\n", timeCompressStart );
	Com_Printf( "Time compress end/write start: %i ms\n", timeCompressComplete );
	Com_Printf( "write end: %i ms\n", timeWriteComplete );
	Com_Printf( "time to compress: %i ms\n", timeCompressComplete - timeCompressStart );
	Com_Printf( "time to write: %i  ms\n", timeWriteComplete - timeCompressComplete );

	save->isWrittenToDisk = true;
	save->saveState = COMMITTED;

	return error;
}

// Original name unknown.
void SaveMemory_SetWrittenToDisk( SaveGame *save )
{
	save->isWrittenToDisk = true;
	save->saveState = COMMITTED;
}

bool SaveMemory_IsWrittenToDisk( SaveGame *save )
{
	return save->isWrittenToDisk;
}

bool SaveMemory_ForceCommitSave( SaveGame *save )
{
	saveMemoryGlob.isCommitForced = true;
	return SaveMemory_CommitSave( save, save->header.saveId );
}

bool SaveMemory_IsCommitForced()
{
	return saveMemoryGlob.isCommitForced;
}

void SaveMemory_ClearForcedCommitFlag()
{
	saveMemoryGlob.isCommitForced = false;
}
