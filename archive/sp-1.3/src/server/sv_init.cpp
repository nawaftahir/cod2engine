#include "../qcommon/qcommon.h"
#include "../universal/com_sndalias.h"
#include "server.h"
#include "../game/savememory.h"

// from uiMenuCommand_t
#define UIMENU_PREGAME 6

extern dvar_t *nextmap;
extern dvar_t *com_expectedHunkUsage;

/*
===============
SV_SetConfigstring
===============
*/
void SV_SetConfigstring( int index, const char *val )
{
	int len;
	client_t *client;

	if ( index < 0 || index >= MAX_CONFIGSTRINGS )
	{
		Com_Error( ERR_DROP, "\x15" "SV_SetConfigstring: bad index %i\n", index );
	}

	if ( !val )
	{
		val = "";
	}

	// don't bother broadcasting an update if no change
	if ( !strcmp( val, SL_ConvertToString( sv.configstrings[index] ) ) )
	{
		return;
	}

	// change the string in sv
	SL_RemoveRefToString( sv.configstrings[index] );
	sv.configstrings[index] = SL_GetString_( val, 0, 18 );

	// send it to the client if we aren't spawning a new server
	if ( sv.state == SS_GAME )
	{
		client = svs.clients;
		if ( client->state != CS_CONNECTED )
		{
			return;
		}

		len = strlen( val );
		if ( len >= 1000 )
		{
			int sent = 0;
			int remaining = len;
			const char *cmd;
			char buf[MAX_STRING_CHARS];

			while ( remaining > 0 )
			{
				if ( sent == 0 )
				{
					cmd = "bcs0";
				}
				else if ( remaining < 1000 )
				{
					cmd = "bcs2";
				}
				else
				{
					cmd = "bcs1";
				}

				I_strncpyz( buf, &val[sent], 1000 );
				SV_SendServerCommand( client, "%s %i %s", cmd, index, buf );
				sent += 999;
				remaining -= 999;
			}
		}
		else
		{
			// standard cs, just send it
			SV_SendServerCommand( client, "cs %i %s", index, val );
		}
	}
}

/*
===============
SV_GetConfigstring
===============
*/
void SV_GetConfigstring( int index, char *buffer, int bufferSize )
{
	if ( bufferSize < 1 )
	{
		Com_Error( ERR_DROP, "\x15" "SV_GetConfigstring: bufferSize == %i", bufferSize );
	}

	if ( index < 0 || index >= MAX_CONFIGSTRINGS )
	{
		Com_Error( ERR_DROP, "\x15" "SV_GetConfigstring: bad index %i\n", index );
	}

	I_strncpyz( buffer, SL_ConvertToString( sv.configstrings[index] ), bufferSize );
}

/*
===============
SV_GetConfigstringConst
===============
*/
const char *SV_GetConfigstringConst( int index )
{
	return SL_ConvertToString( sv.configstrings[index] );
}

/*
===============
SV_InitReliableCommandsForClient
===============
*/
void SV_InitReliableCommandsForClient( client_t *cl )
{
	Com_Memset( &cl->reliableCommands.header, 0, sizeof( cl->reliableCommands.header ) );
}

/*
===============
SV_FreeReliableCommandsForClient
===============
*/
void SV_FreeReliableCommandsForClient( client_t *cl )
{
	Com_Memset( &cl->reliableCommands.header, 0, sizeof( cl->reliableCommands.header ) );
}

/*
===============
SV_AddReliableCommand
===============
*/
void SV_AddReliableCommand( client_t *cl, int index, const char *cmd )
{
	int length, i;
	char *ch;

	length = strlen( cmd );
	if ( cl->reliableCommands.header.rover + length + 1 > sizeof( cl->reliableCommands.buf ) )
	{
		SV_DumpServerCommands( cl );
		Com_Error( ERR_DROP, "Reliable command buffer overflow" );
	}

	cl->reliableCommands.commands[index] = cl->reliableCommands.header.rover;

	ch = &cl->reliableCommands.buf[cl->reliableCommands.header.rover];
	for ( i = 0; i < length; i++, ch++ )
	{
		*ch = cmd[i];
		if ( *ch == '%' )
		{
			*ch = '.';
		}
	}
	*ch = 0;

	cl->reliableCommands.header.rover += length + 1;
}

/*
===============
SV_Startup

Called when a host starts a map when it wasn't running
one before.  Successive map or map_restart commands will
NOT cause this to be called, unless the game is exited to
the menu system first.
===============
*/
void SV_Startup( void )
{
	if ( svs.initialized )
	{
		Com_Error( ERR_FATAL, "\x15" "SV_Startup: svs.initialized" );
	}

	svs.clients = (client_t *)Z_Malloc( sizeof( client_t ) );
	if ( !svs.clients )
	{
		Com_Error( ERR_FATAL, "\x15" "SV_Startup: unable to allocate svs.clients" );
	}

	svs.numSnapshotEntities = MAX_GENTITIES;
	svs.initialized = qtrue;

	Dvar_SetBool( com_sv_running, true );
}

/*
====================
SV_SetExpectedHunkUsage
  Sets com_expectedhunkusage, so the client knows how to draw the percentage bar
====================
*/
void SV_SetExpectedHunkUsage( char *mapname )
{
	int handle;
	const char *memlistfile = "hunkusage.dat";
	char *buf;
	const char *buftrav;
	char *token;
	int len;

	len = FS_FOpenFileByMode( memlistfile, &handle, FS_READ );
	if ( len >= 0 )   // the file exists, so read it in, strip out the current entry for this map, and save it out, so we can append the new value
	{
		buf = (char *)Z_Malloc( len + 1 );
		memset( buf, 0, len + 1 );

		FS_Read( (void *)buf, len, handle );
		FS_FCloseFile( handle );

		// now parse the file, filtering out the current map
		buftrav = buf;
		while ( ( token = Com_Parse( &buftrav ) ) != NULL && token[0] )
		{
			if ( !Q_stricmp( token, mapname ) )
			{
				// found a match
				token = Com_Parse( &buftrav );  // read the size
				if ( token && token[0] )
				{
					// this is the usage
					Dvar_SetInt( com_expectedHunkUsage, atoi( token ) );
					Z_Free( buf );
					return;
				}
			}
		}

		Z_Free( buf );
	}
}

/*
================
SV_ClearServer
================
*/
void SV_ClearServer( void )
{
	int i;

	if ( svs.clients )
	{
		for ( i = 0; i < 1; i++ )
		{
			Com_Memset( &svs.clients[i].reliableCommands.header, 0, sizeof( svs.clients[i].reliableCommands.header ) );
		}
	}

	for ( i = 0 ; i < MAX_CONFIGSTRINGS ; i++ )
	{
		if ( sv.configstrings[i] )
		{
			SL_RemoveRefToString( sv.configstrings[i] );
		}
	}

	Com_Memset( &sv, 0, sizeof( sv ) );
	SV_ClearPendingSaves();
	com_inServerFrame = qfalse;
}

/*
================
SV_SaveSystemInfo
================
*/
static void SV_SaveSystemInfo( void )
{
	char info[BIG_INFO_STRING];

	I_strncpyz( info, Dvar_InfoString_Big( DVAR_SYSTEMINFO ), sizeof( info ) );
	dvar_modifiedFlags &= ~DVAR_SYSTEMINFO;
	SV_SetConfigstring( CS_SYSTEMINFO, info );

	SV_SetConfigstring( CS_SERVERINFO, Dvar_InfoString( DVAR_SERVERINFO ) );
	dvar_modifiedFlags &= ~DVAR_SERVERINFO;
}

/*
================
SV_StartMap
================
*/
void SV_StartMap( int randomSeed )
{
	com_inServerFrame = qfalse;
	sv.state = SS_LOADING;
	com_time = 0;
	sv.skelTimeStamp = 0;

	Dvar_SetInt( cl_paused, 1 );
}

/*
================
SV_Settle

Run a few frames to allow everything to settle
================
*/
void SV_Settle( void )
{
	int i;

	for ( i = 0; i < 5; i++ )
	{
		SV_PreFrame();
		SV_RunFrame( SV_FRAME_DO_ALL, 0 );
	}
}

/*
================
SV_SaveImmediately
================
*/
static int SV_SaveImmediately( const char *levelName )
{
	if ( !sv_saveOnStartMap->current.boolean )
	{
		return 0;
	}

	SV_ClearPendingSaves();
	SV_AddPendingSave( levelName, "Start Level Save", "", SAVE_TYPE_AUTOSAVE, 6 );
	return SV_ProcessPendingSaves();
}

/*
================
SV_SpawnServer

Change the server to a new map.
This is NOT called for map_restart
================
*/
void SV_SpawnServer( const char *server, qboolean savegame )
{
	int i;
	int randomSeed;
	SaveGame *loadGame;
	int start;
	char filename[MAX_QPATH];

	start = Sys_MilliSeconds();

	CL_InitLoad( server );
	SV_ClearLoadGame();
	CL_MapLoading( server );
	CL_ShutdownAll();

	// shut down the existing game if it is running
	SV_ShutdownGameProgs();

	SaveMemory_CleanupSaveMemory();
	SaveMemory_ShutdownSaveSystem();

	Com_Printf( "------ Server Initialization ------\n" );
	Com_Printf( "Server: %s\n", server );

	// wipe the entire per-level structure
	SV_ClearServer();

	FS_Shutdown( qtrue );
	FS_ClearIwdReferences();

	randomSeed = Sys_MillisecondsRaw();
	Com_Restart();

	// init client structures and svs.numSnapshotEntities
	if ( !com_sv_running->current.boolean )
	{
		SV_Startup();
	}

	FS_Restart( 0 );

	SV_SetExpectedHunkUsage( va( "maps/%s.%s", server, GetBspExtension() ) );

	CL_StartLoading( server );
	UI_LoadIngameMenus();

	svs.nextSnapshotEntities = 0;

	// set nextmap to the same map, but it may be overriden
	// by the game startup or another console command
	Dvar_SetString( nextmap, "map_restart" );
	Dvar_SetString( sv_mapname, server );

	// allocate empty config strings
	for ( i = 0 ; i < MAX_CONFIGSTRINGS ; i++ )
	{
		sv.configstrings[i] = SL_GetString_( "", 0, 18 );
	}

	SCR_UpdateScreen();

	Com_sprintf( filename, sizeof( filename ), "maps/%s.%s", server, GetBspExtension() );
	Com_LoadBsp( filename );
	CM_LoadMap( filename, &sv.checksum );
	SCR_UpdateScreen();

	Com_LoadSoundAliases( filename, "all_sp", SASYS_GAME );
	SCR_UpdateScreen();

	SaveMemory_InitializeSaveSystem();

	// load and spawn all other entities
	SV_InitGameProgs( randomSeed, savegame, &loadGame );

	legacyHacks->cg_norender = qtrue;

	if ( CL_DemoPlaying() )
	{
		CL_FinishLoadingDemo();
	}
	SCR_UpdateScreen();

	// save systeminfo and serverinfo strings
	SV_SaveSystemInfo();

	Com_Printf( "-----------------------------------\n" );
	SCR_UpdateScreen();

	SV_SendClientGameState( svs.clients );
	SCR_UpdateScreen();

	CL_InitCGame();
	Com_UnloadBsp();
	SCR_UpdateScreen();

	SV_CheckLoadLevel( loadGame );
	SCR_UpdateScreen();

	Com_EventLoop();
	SCR_UpdateScreen();

	Dvar_SetInt( cl_paused, 1 );
	SV_InitSnapshot();

	if ( !SaveMemory_IsRecentlyLoaded() )
	{
		SV_SaveImmediately( server );
	}

	UI_SetActiveMenu( UIMENU_PREGAME );
	CL_SetActive();

	Com_Printf( "Load time: %d msec\n", Sys_MilliSeconds() - start );
	Com_ResetFrametime();
}

/*
===============
SV_Loaded
===============
*/
bool SV_Loaded()
{
	return sv.state == SS_GAME;
}

/*
===============
SV_Init
===============
*/
void SV_Init( void )
{
	SV_AddOperatorCommands();

	sv_gameskill = Dvar_RegisterInt( "g_gameskill", 1, 0, 3, DVAR_SERVERINFO | DVAR_LATCH | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	sv_player_maxhealth = Dvar_RegisterInt( "g_player_maxhealth", 500, 10, 2000, DVAR_USERINFO | DVAR_LATCH | DVAR_ROM | DVAR_CHANGEABLE_RESET );

	player_healthEasy = Dvar_RegisterInt( "player_healthEasy", 500, 10, 2000, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	player_healthMedium = Dvar_RegisterInt( "player_healthMedium", 275, 10, 2000, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	player_healthHard = Dvar_RegisterInt( "player_healthHard", 165, 10, 2000, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );
	player_healthFu = Dvar_RegisterInt( "player_healthFu", 115, 10, 2000, DVAR_USERINFO | DVAR_CHANGEABLE_RESET );

	sv_player_deathInvulnerableTime = Dvar_RegisterInt( "player_deathInvulnerableTime", 1000, 0, INT_MAX, DVAR_USERINFO | DVAR_CHEAT | DVAR_CHANGEABLE_RESET );

	sv_mapname = Dvar_RegisterString( "mapname", "", DVAR_SERVERINFO | DVAR_ROM | DVAR_CHANGEABLE_RESET );
	sv_lastSaveGame = Dvar_RegisterString( "sv_lastSaveGame", "", DVAR_ARCHIVE | DVAR_CHANGEABLE_RESET );
	sv_saveOnStartMap = Dvar_RegisterBool( "sv_saveOnStartMap", false, DVAR_SERVERINFO_NOUPDATE | DVAR_SERVERINFO | DVAR_CHANGEABLE_RESET );
	sv_cheats = Dvar_RegisterBool( "sv_cheats", false, DVAR_SYSTEMINFO | DVAR_ROM | DVAR_CHANGEABLE_RESET );

	nextmap = Dvar_RegisterString( "nextmap", "", DVAR_CHANGEABLE_RESET );
	com_expectedHunkUsage = Dvar_RegisterInt( "com_expectedHunkUsage", 0, 0, INT_MAX, DVAR_ROM | DVAR_CHANGEABLE_RESET );

	Dvar_SetIntByName( "g_reloading", 0 );

	sv_framerate_smoothing = Dvar_RegisterBool( "sv_framerate_smoothing", true, DVAR_CHANGEABLE_RESET );
}

/*
================
SV_Shutdown

Called when each game quits,
before Sys_Quit or Sys_Error
================
*/
void SV_Shutdown( const char *finalmsg )
{
	bool bLoading;

	if ( !com_sv_running || !com_sv_running->current.boolean )
	{
		return;
	}

	Com_Printf( "----- Server Shutdown -----\n" );

	bLoading = sv.state == SS_LOADING;

	SV_RemoveOperatorCommands();
	SV_ShutdownGameProgs();

	SaveMemory_CleanupSaveMemory();
	SaveMemory_ShutdownSaveSystem();

	// free current level
	SV_ClearServer();

	// free server static data
	if ( svs.clients )
	{
		Z_Free( svs.clients );
	}

	memset( &svs, 0, sizeof( svs ) );

	Dvar_SetBool( com_sv_running, false );

	Com_Printf( "---------------------------\n" );

	// disconnect any local clients
	CL_Disconnect();

	if ( !bLoading )
	{
		return;
	}

	Com_AbortDObj();
	DObjAbort();
	XAnimAbort();
	Scr_Abort();
}
