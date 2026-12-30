#include "g_local.h"
#include "savememory.h"
#include "savedevice.h"

const char *TEMP_SAVE_FILENAME = "save\\temp.svg";
static bool s_isDiskFull = false;

void WriteSaveToDeviceCleanup()
{
}

// Original name unknown.
static void SaveDevice_DiskFull()
{
	s_isDiskFull = true;
	SV_GameSendServerCommand( -1, "gamesavefailed" );
	Com_Error( ERR_DROP, "GAME_SAVE_INSUFFICIENT_FREE_DISK" );
}

bool SaveDevice_IsDiskFull()
{
	return s_isDiskFull;
}

// Original name unknown.
static int TempSaveGame( byte *data, int bufLength, const SaveHeader *saveHeader )
{
	SaveImmediate save;
	SaveHeader writeHeader;

	if ( FS_FOpenFileByMode( TEMP_SAVE_FILENAME, &save.f, FS_WRITE ) < 0 )
	{
		Com_Error( ERR_DROP, "\x15SaveDevice_PC - TempSaveGame: cannot open file for saving" );
	}

	writeHeader = *saveHeader;
	writeHeader.bufLength = bufLength;

	FS_Write( &writeHeader, sizeof( writeHeader ), save.f );
	FS_Write( data, bufLength, save.f );
	save.saveByteCount = bufLength + sizeof( writeHeader );
	Scr_SaveSourceImmediate( &save );
	FS_FCloseFile( save.f );

	return save.saveByteCount;
}

/*
==================
BuildCleanSavePath
==================
*/
bool BuildCleanSavePath( char *cleanSavePath, int cleanSavePathSize, const char *filename, SaveType saveType )
{
	int length;
	int cursor;
	char cleanFilename[64];

	length = strlen( filename );
	if ( length >= cleanSavePathSize || length >= sizeof( cleanFilename ) )
	{
		Com_Printf( "filename '%s' is too long.\n", filename );
		return false;
	}

	for ( cursor = 0; cursor < length; cursor++ )
	{
		if ( filename[cursor] == '/' || filename[cursor] == '\\' )
		{
			// only a folder of the game keeps its slash
			if ( saveType != SAVE_TYPE_INTERNAL && ( cursor != 8 || strnicmp( filename, "autosave", cursor ) ) )
				cleanFilename[cursor] = '-';
			else
				cleanFilename[cursor] = '/';
		}
		else if ( I_isforfilename( filename[cursor] ) )
		{
			cleanFilename[cursor] = filename[cursor];
		}
		else
		{
			Com_Printf( "filename '%s' has invalid character (%c) in filename.  Must use alphanumeric characters only.\n", filename, filename[cursor] );
			return false;
		}
	}
	cleanFilename[cursor] = 0;

	if ( Com_BuildPlayerProfilePath( cleanSavePath, cleanSavePathSize, "save\\%s.svg", cleanFilename ) < 0 )
	{
		return false;
	}

	return true;
}

/*
==================
WriteSaveToDevice
==================
*/
qboolean WriteSaveToDevice( byte *data, int bufLength, const SaveHeader *saveHeader )
{
	int saveByteCount;
	fileHandle_t f;
	int length;

	s_isDiskFull = false;
	saveByteCount = TempSaveGame( data, bufLength, saveHeader );
	SV_GameSendServerCommand( -1, "gamesavestart" );

	length = FS_FOpenFileByMode( TEMP_SAVE_FILENAME, &f, FS_READ );
	FS_FCloseFile( f );
	if ( length != saveByteCount )
	{
		FS_Delete( TEMP_SAVE_FILENAME );
		SaveDevice_DiskFull();
	}

	FS_Rename( "save\\temp.svg", saveHeader->filename );
	length = FS_FOpenFileByMode( saveHeader->filename, &f, FS_READ );
	FS_FCloseFile( f );
	if ( length != saveByteCount )
	{
		FS_Delete( saveHeader->filename );
		SaveDevice_DiskFull();
	}

	// screenShotName is an array, so this never runs
	if ( !saveHeader->internalSave && !saveHeader->screenShotName )
	{
		Cbuf_ExecuteText( EXEC_NOW, va( "screenshotJPEG savegame save/%s", saveHeader->filename ) );
	}

	if ( !saveHeader->demoPlayback )
	{
		SV_SetLastSaveName( saveHeader->filename );
	}

	SV_GameSendServerCommand( -1, "gamesaved" );

	return qfalse;
}

int ReadFromDevice( void *buffer, int bufLength, fileHandle_t fileHandle )
{
	if ( buffer )
		return FS_Read( buffer, bufLength, fileHandle );
	else
		return FS_Seek( fileHandle, bufLength, FS_SEEK_CUR );
}

int OpenDevice( const char *name, fileHandle_t *fileHandle )
{
	return FS_FOpenFileByMode( name, fileHandle, FS_READ );
}

void CloseDevice( fileHandle_t fileHandle )
{
	FS_FCloseFile( fileHandle );
}

bool SaveExists( const char *savename )
{
	int readlength;
	fileHandle_t f;
	SaveHeader header;

	FS_FOpenFileByMode( savename, &f, FS_READ );
	if ( !f )
	{
		return false;
	}

	readlength = FS_Read( &header, sizeof( header ), f );
	FS_FCloseFile( f );
	if ( readlength != sizeof( header ) )
	{
		return false;
	}

	if ( header.saveVersion != SAVE_VERSION )
	{
		return false;
	}

	return true;
}
