#include "../qcommon/qcommon.h"
#include "server.h"
#include "../game/savememory.h"
#include "../game/savedevice.h"

static char sv_save_filename[MAX_QPATH];
static qboolean sv_map_restart;
static qboolean sv_loadScripts;
// Unused; original name unknown.
int smUnref35;

/*
==================
SV_SetValuesFromSkill
==================
*/
void SV_SetValuesFromSkill( void )
{
	switch ( sv_gameskill->current.integer )
	{
	case 0:
		Dvar_SetInt( sv_player_maxhealth, player_healthEasy->current.integer );
		Dvar_SetInt( sv_player_deathInvulnerableTime, 4000 );
		break;

	case 1:
		Dvar_SetInt( sv_player_maxhealth, player_healthMedium->current.integer );
		Dvar_SetInt( sv_player_deathInvulnerableTime, 1000 );
		break;

	case 2:
		Dvar_SetInt( sv_player_maxhealth, player_healthHard->current.integer );
		Dvar_SetInt( sv_player_deathInvulnerableTime, 100 );
		break;

	default:
		Dvar_SetInt( sv_player_maxhealth, player_healthFu->current.integer );
		Dvar_SetInt( sv_player_deathInvulnerableTime, 100 );
		break;
	}
}

/*
==================
SV_DifficultyEasy
==================
*/
void SV_DifficultyEasy( void )
{
	Dvar_SetInt( sv_gameskill, 0 );
	SV_SetValuesFromSkill();
}

/*
==================
SV_DifficultyMedium
==================
*/
void SV_DifficultyMedium( void )
{
	Dvar_SetInt( sv_gameskill, 1 );
	SV_SetValuesFromSkill();
}

/*
==================
SV_DifficultyHard
==================
*/
void SV_DifficultyHard( void )
{
	Dvar_SetInt( sv_gameskill, 2 );
	SV_SetValuesFromSkill();
}

/*
==================
SV_DifficultyFu
==================
*/
void SV_DifficultyFu( void )
{
	Dvar_SetInt( sv_gameskill, 3 );
	SV_SetValuesFromSkill();
}

/*
==================
SV_CheckMapExists
==================
*/
static bool SV_CheckMapExists( const char *map )
{
	char expanded[MAX_QPATH];

	Com_sprintf( expanded, sizeof( expanded ), "maps/%s.%s", map, GetBspExtension() );
	if ( FS_ReadFile( expanded, NULL ) == -1 )
	{
		Com_Printf( "Can't find map %s\n", expanded );
		return false;
	}

	return true;
}

/*
==================
ReadSaveHeader
==================
*/
bool ReadSaveHeader( const char *filename, SaveHeader *header )
{
	fileHandle_t fileHandle;
	int size;
	int readBytes;

	if ( OpenDevice( filename, &fileHandle ) < 0 )
	{
		Com_Printf( "Can't find savegame %s\n", filename );
		return false;
	}

	size = sizeof( SaveHeader );
	readBytes = ReadFromDevice( header, size, fileHandle );
	CloseDevice( fileHandle );

	if ( readBytes != size )
	{
		Com_Printf( "Bad save read.\n" );
		return false;
	}

	if ( header->saveVersion != SAVE_VERSION )
	{
		Com_Printf( "Bad save version %d, expecting %d\n", header->saveVersion, SAVE_VERSION );
		return false;
	}

	return true;
}

/*
==================
ExtractMapStringFromSaveGame
==================
*/
static bool ExtractMapStringFromSaveGame( const char *filename, char *mapname )
{
	SaveHeader header;
	dvar_t *ui_campaign;

	if ( !ReadSaveHeader( filename, &header ) )
	{
		return false;
	}

	strcpy( mapname, header.mapName );
	ui_campaign = Dvar_RegisterString( "ui_campaign", "american", DVAR_CHANGEABLE_RESET | 0x400 );
	Dvar_SetString( ui_campaign, header.campaign );

	return true;
}

/*
==================
SV_Map_f

Load a map or a savegame
==================
*/
void SV_Map_f( void )
{
	char *map;
	char mapname[MAX_OSPATH];
	bool useCheats;
	qboolean savegame;
	dvar_t *cow;
	const char *cmd;

	map = (char *)SV_Cmd_Argv( 1 );
	if ( !map )
	{
		return;
	}

	if ( !Com_HasPlayerProfile() )
	{
		Com_Printf( "Can't load a map without a player profile selected.\n" );
		return;
	}

	I_strlwr( map );
	savegame = strstr( map, ".svg" ) != NULL;

	if ( savegame )
	{
		if ( !ExtractMapStringFromSaveGame( map, mapname ) )
		{
			G_SaveError( ERR_DROP, "\x15" "Unable to extract map string name from save game.\n" );
		}

		map = mapname;
	}

	if ( !SV_CheckMapExists( map ) )
	{
		return;
	}

	Dvar_RegisterInt( "g_gameskill", 1, 0, 3, DVAR_CHANGEABLE_RESET | 0x64 );

	cmd = SV_Cmd_Argv( 0 );
	if ( !I_strnicmp( cmd, "sp", 2 ) )
	{
		cmd += 2;
	}

	useCheats = !I_stricmp( cmd, "devmap" );
	if ( com_developer->current.integer == 2 )
	{
		useCheats = true;
	}

	cow = Dvar_FindVar( "thereisacow" );
	if ( !cow || atoi( cow->current.string ) != 1337 )
	{
		useCheats = false;
	}

	Dvar_SetBool( sv_cheats, useCheats );

	I_strncpyz( mapname, map, sizeof( mapname ) );
	CL_ShutdownDemo();
	FS_ConvertPath( mapname );
	SV_SpawnServer( mapname, savegame );
}

/*
==================
SV_ClearLoadGame
==================
*/
void SV_ClearLoadGame( void )
{
	sv_save_filename[0] = 0;
	sv_map_restart = qfalse;
	sv_loadScripts = qfalse;
}

/*
==================
SV_MapRestart
==================
*/
static void SV_MapRestart( qboolean savegame, qboolean loadScripts )
{
	int oldPaused;
	SaveGame *save;

	oldPaused = cl_paused->current.integer;
	SV_ClearLoadGame();

	// make sure server is running
	if ( !com_sv_running->current.boolean )
	{
		Com_Printf( "Game is not running.\n" );
		return;
	}

	if ( loadScripts )
	{
		Con_Close();
	}

	SV_RestartGameProgs( Com_Milliseconds(), savegame, &save, loadScripts );
	CL_Restart();
	SV_CheckLoadLevel( save );
	Dvar_SetInt( cl_paused, oldPaused );
	Com_EventLoop();
	SV_InitSnapshot();
	CL_SetActive();
	Com_ResetFrametime();
}

/*
==================
CheckForSaveGame
==================
*/
static bool CheckForSaveGame( char *mapname, char *filename )
{
	SaveHeader header;

	strcpy( filename, sv_save_filename );
	sv_save_filename[0] = 0;

	if ( SaveMemory_IsCommittedSaveAvailable( filename, sv.checksum ) )
	{
		strcpy( mapname, SaveMemory_GetHeader( SaveMemory_GetSaveHandle( SAVE_LAST_COMMITTED ) )->mapName );
	}
	else
	{
		if ( !ReadSaveHeader( filename, &header ) )
		{
			return false;
		}

		strcpy( mapname, header.mapName );
	}

	G_SetPendingLoadName( filename );
	return true;
}

/*
==================
SV_CheckLoadGame
==================
*/
qboolean SV_CheckLoadGame( void )
{
	char filename[MAX_QPATH];
	char mapname[MAX_OSPATH];

	if ( sv_map_restart )
	{
		SV_MapRestart( qfalse, sv_loadScripts );
		return qtrue;
	}

	if ( !sv_save_filename[0] )
	{
		return qfalse;
	}
	if ( !CheckForSaveGame( mapname, filename ) )
	{
		return qfalse;
	}

	SND_StopSounds( SND_STOP_ALL );

	if ( com_sv_running->current.boolean && !I_stricmp( mapname, sv_mapname->current.string ) )
	{
		SV_MapRestart( qtrue, qfalse );
		return qtrue;
	}

	if ( sv_cheats->current.boolean )
	{
		Cbuf_ExecuteText( EXEC_APPEND, va( "devmap %s\n", filename ) );
	}
	else
	{
		Cbuf_ExecuteText( EXEC_APPEND, va( "map %s\n", filename ) );
	}

	return qtrue;
}

/*
==================
SV_RequestMapRestart
==================
*/
static void SV_RequestMapRestart( qboolean loadScripts )
{
	CL_FlushDebugData( 1 );
	CL_ShutdownDebugData();
	sv_map_restart = qtrue;
	sv_loadScripts = loadScripts;

	if ( !com_sv_running->current.boolean )
	{
		SV_CheckLoadGame();
	}
}

/*
==================
SV_FastRestart_f
==================
*/
void SV_FastRestart_f( void )
{
	SV_RequestMapRestart( qfalse );
}

/*
==================
SV_MapRestart_f
==================
*/
void SV_MapRestart_f( void )
{
	SV_RequestMapRestart( qtrue );
}

/*
==================
SV_NextLevel_f
==================
*/
void SV_NextLevel_f( void )
{
	G_LoadNextMap();
}

/*
==================
SV_LoadGame_f
==================
*/
void SV_LoadGame_f( void )
{
	char *slash;
	const char *arg;
	char filename[MAX_QPATH];
	int length;

	arg = SV_Cmd_Argv( 1 );
	if ( !arg[0] )
	{
		Com_Printf( "You must specify a savegame to load\n" );
		return;
	}

	if ( !Com_HasPlayerProfile() )
	{
		Com_Printf( "Can't load a savegame without a player profile selected.\n" );
		return;
	}

	if ( !I_strncmp( arg, "save", 4 ) && ( arg[4] == '/' || arg[4] == '\\' ) )
	{
		I_strncpyz( filename, arg, sizeof( filename ) );
		length = strlen( filename );
	}
	else
	{
		length = Com_sprintf( filename, sizeof( filename ), "save/%s", arg );
		if ( length < 0 || length >= sizeof( filename ) )
		{
			Com_Printf( "filename 'save/%s' is too long", arg );
			return;
		}
	}

	if ( length < 4 || I_stricmp( &filename[length - 4], ".svg" ) )
	{
		I_strncat( filename, sizeof( filename ), ".svg" );
	}

	for ( slash = strchr( filename, '\\' ); slash; slash = strchr( slash, '\\' ) )
	{
		*slash = '/';
	}

	if ( Com_BuildPlayerProfilePath( sv_save_filename, sizeof( sv_save_filename ), filename ) < 0 )
	{
		Com_Printf( "filename '%s' is too long", filename );
		sv_save_filename[0] = 0;
	}

	if ( !com_sv_running->current.boolean )
	{
		SV_CheckLoadGame();
	}
}

/*
==================
CheckSaveExists
==================
*/
static void CheckSaveExists( const char *filename )
{
	if ( !SaveMemory_IsCommittedSaveAvailable( filename, sv.checksum ) && !SaveExists( filename ) )
	{
		SV_ClearLoadGame();
		G_SaveError( ERR_DROP, "\x15" "Unable to find save." );
	}
}

/*
==================
SV_LoadGameContinue_f
==================
*/
void SV_LoadGameContinue_f( void )
{
	I_strncpyz( sv_save_filename, sv_lastSaveGame->current.string, sizeof( sv_save_filename ) );
	CheckSaveExists( sv_save_filename );

	if ( !com_sv_running->current.boolean && !SV_CheckLoadGame() )
	{
		G_SaveError( ERR_DROP, "\x15" "Unable to find save." );
	}
}

/*
==================
SV_ScriptUsage_f
==================
*/
void SV_ScriptUsage_f( void )
{
	Scr_DumpScriptThreads();
}

/*
==================
SV_StringUsage_f
==================
*/
void SV_StringUsage_f( void )
{
	MT_DumpTree();
}

/*
==================
SV_SaveGame_f
==================
*/
void SV_SaveGame_f( void )
{
	if ( !com_sv_running->current.boolean || sv.state != SS_GAME )
	{
		Com_Printf( "Game is not running.\n" );
		return;
	}

	if ( !sv_cheats->current.boolean )
	{
		Com_Printf( "Saving games from the console is cheat protected.\n" );
		return;
	}

	if ( Dvar_GetInt( "g_reloading" ) )
	{
		Com_Printf( "savegame request ignored\n" );
		return;
	}

	SV_Cmd_ArgvBuffer( 1, sv.cmd, sizeof( sv.cmd ) );
	if ( !strlen( sv.cmd ) )
	{
		Com_Printf( "syntax: devsave <name>\n" );
		return;
	}

	if ( strrchr( sv.cmd, '.' ) )
	{
		*strrchr( sv.cmd, '.' ) = 0;
	}

	SV_Cmd_ArgvBuffer( 2, sv.cmd2, sizeof( sv.cmd2 ) );
	SV_Cmd_ArgvBuffer( 3, sv.cmd3, sizeof( sv.cmd3 ) );
	SV_Cmd_ArgvBuffer( 4, sv.cmd4, sizeof( sv.cmd4 ) );
	SV_AddPendingSave( sv.cmd, sv.cmd2, sv.cmd3, SAVE_TYPE_CONSOLE, 6 );
}

/*
==================
SV_SaveGameLastCommit_f
==================
*/
void SV_SaveGameLastCommit_f( void )
{
	SaveGame *save;
	const SaveHeader *header;

	save = SaveMemory_GetLastCommittedSave();
	header = SaveMemory_GetHeader( save );
	SaveMemory_WriteSaveToDisk( save );
}

/*
==================
SV_AddOperatorCommands
==================
*/
void SV_AddOperatorCommands( void )
{
	static qboolean initialized;

	if ( initialized )
	{
		return;
	}

	initialized = qtrue;

	Cmd_AddServerCommand( "fast_restart", SV_FastRestart_f );
	Cmd_AddServerCommand( "map_restart", SV_MapRestart_f );
	Cmd_AddServerCommand( "spmap", SV_Map_f );
	Cmd_AddServerCommand( "map", SV_Map_f );
	Cmd_AddServerCommand( "devmap", SV_Map_f );
	Cmd_AddServerCommand( "spdevmap", SV_Map_f );
	Cmd_SetAutoComplete( "map", "maps", "d3dbsp" );
	Cmd_SetAutoComplete( "spmap", "maps", "d3dbsp" );
	Cmd_SetAutoComplete( "devmap", "maps", "d3dbsp" );
	Cmd_SetAutoComplete( "spdevmap", "maps", "d3dbsp" );
	Cmd_AddServerCommand( "loadgame", SV_LoadGame_f );
	Cmd_SetAutoComplete( "loadgame", "save", "svg" );
	Cmd_AddServerCommand( "nextlevel", SV_NextLevel_f );
	Cmd_AddServerCommand( "loadgame_continue", SV_LoadGameContinue_f );
	Cmd_AddServerCommand( "scriptUsage", SV_ScriptUsage_f );
	Cmd_AddServerCommand( "difficultyEasy", SV_DifficultyEasy );
	Cmd_AddServerCommand( "difficultyMedium", SV_DifficultyMedium );
	Cmd_AddServerCommand( "difficultyHard", SV_DifficultyHard );
	Cmd_AddServerCommand( "difficultyFu", SV_DifficultyFu );
	Cmd_AddServerCommand( "stringUsage", SV_StringUsage_f );
	Cmd_AddServerCommand( "devsave", SV_SaveGame_f );
	Cmd_AddServerCommand( "savegame_lastcommit", SV_SaveGameLastCommit_f );
}

/*
==================
SV_RemoveOperatorCommands
==================
*/
void SV_RemoveOperatorCommands( void )
{
	// removing these won't let the server start again
}
