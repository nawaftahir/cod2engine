#include <windows.h>
#include "../qcommon/qcommon.h"
#include "../script/script_public.h"
#include "server.h"
#include "../game/savememory.h"
#include "../universal/profile.h"

ALIGNED(128) serverStatic_t svs;            // persistant server info
ALIGNED(128) server_t sv;                   // local server

#define SMOOTH_FRAMES 10                    // entries in sv.previousTotalTimes and sv.previousErrorTimes

static PendingSaveList pendingSaveGlob;

dvar_t *sv_mapname;
// Unused; original name unknown.
int marker_sv_main, svUnref6, svUnref12;
dvar_t *sv_lastSaveGame;
dvar_t *sv_saveOnStartMap;
dvar_t *sv_cheats;
dvar_t *sv_gameskill;
dvar_t *sv_player_maxhealth;
dvar_t *player_healthEasy;
dvar_t *player_healthMedium;
dvar_t *player_healthHard;
dvar_t *player_healthFu;
dvar_t *sv_player_deathInvulnerableTime;
dvar_t *sv_framerate_smoothing;

dvar_t *runForTime;

int com_time;
qboolean com_inServerFrame;

// Returns the longest wait for the graphics card in cycles.
extern int CL_GpuSyncDelay( void );

/*
===============
SV_ExpandNewlines

Converts newlines to "\n" so a line prints nicer
===============
*/
char *SV_ExpandNewlines( char *in )
{
	static	char	string[1024];
	int		l;

	l = 0;
	while ( *in && l < sizeof(string) - 3 )
	{
		if ( *in == '\n' )
		{
			string[l++] = '\\';
			string[l++] = 'n';
		}
		else if ( *in == 0x14 || *in == 0x15 )
		{
			in++;
			continue;
		}
		else
		{
			string[l++] = *in;
		}

		in++;
	}
	string[l] = 0;

	return string;
}

/*
===============
SV_DumpServerCommands
===============
*/
void SV_DumpServerCommands( client_t *client )
{
	int i;

	Com_Printf( "===== pending server commands =====\n" );
	for ( i = client->reliableCommands.header.sent + 1; i <= client->reliableCommands.header.sequence; i++ )
		Com_Printf( "cmd %5d: %s\n", i, &client->reliableCommands.buf[client->reliableCommands.commands[i & ( MAX_RELIABLE_COMMANDS - 1 )]] );
}

/*
===============
AppendCommandsForInternalSave
===============
*/
static void AppendCommandsForInternalSave( const char *filename )
{
	if ( !strcmp( filename, "internal/vid_restart" ) )
	{
		Com_Printf( "Game saved for vid_restart\n" );
		Cbuf_ExecuteText( EXEC_APPEND, "disconnect;vid_restart;loadgame internal/vid_restart\n" );
	}
	else if ( !strcmp( filename, "internal/snd_restart" ) )
	{
		Com_Printf( "Game saved for snd_restart\n" );
		Cbuf_ExecuteText( EXEC_APPEND, "disconnect;snd_restart;loadgame internal/snd_restart\n" );
	}
}

/*
===============
SV_InitiatePendingSave
===============
*/
static void SV_InitiatePendingSave( const char *filename, const char *description, const char *screenshot, SaveType saveType, unsigned int commitLevel, PendingSave *pendingSave )
{
	I_strncpyz( pendingSave->filename, filename, sizeof( pendingSave->filename ) );
	I_strncpyz( pendingSave->description, description, sizeof( pendingSave->description ) );
	I_strncpyz( pendingSave->screenShotName, screenshot, sizeof( pendingSave->screenShotName ) );

	pendingSave->saveType = saveType;
	pendingSave->commitLevel = commitLevel;
	pendingSave->saveId = saveType == SAVE_TYPE_AUTOSAVE ? SaveMemory_GenerateSaveId() : 0;
}

/*
===============
SV_AddPendingSave

Returns the save id, or a negative number when the request is ignored
===============
*/
int SV_AddPendingSave( const char *filename, const char *description, const char *screenshot, SaveType saveType, unsigned int commitLevel )
{
	PendingSave *pendingSave;

	if ( Dvar_GetInt( "g_reloading" ) )
	{
		Com_Printf( "savegame request ignored\n" );
		return -1;
	}

	if ( saveType == SAVE_TYPE_AUTOSAVE )
	{
		if ( pendingSaveGlob.isAutoSaving )
		{
			Com_Printf( "^3Warning: Multiple Autosaves attempted in same frame. Save %s ignored\n", filename );
			return -2;
		}

		pendingSaveGlob.isAutoSaving = true;
	}

	if ( pendingSaveGlob.count >= MAX_PENDING_SAVES )
	{
		Com_Printf( "^3Warning: Pending Saves limit exceeded. Save %s ignored\n", filename );
		return -3;
	}

	pendingSave = &pendingSaveGlob.pendingSaves[pendingSaveGlob.count];
	pendingSaveGlob.count++;
	SV_InitiatePendingSave( filename, description, screenshot, saveType, commitLevel, pendingSave );

	return pendingSave->saveId;
}

/*
===============
SV_ProcessPendingSave
===============
*/
static int SV_ProcessPendingSave( PendingSave *pendingSave )
{
	int error;

	error = G_SaveGame( pendingSave, SV_GetCheckSum() );
	AppendCommandsForInternalSave( pendingSave->filename );

	return error;
}

/*
===============
SV_ProcessPendingSaves
===============
*/
int SV_ProcessPendingSaves( void )
{
	int pendingSaveIndex;
	int error;

	if ( !pendingSaveGlob.count )
		return 0;

	if ( Dvar_GetInt( "g_reloading" ) )
	{
		Com_Printf( "savegame request ignored\n" );
		return 0;
	}

	error = 0;
	for ( pendingSaveIndex = 0; pendingSaveIndex < pendingSaveGlob.count; pendingSaveIndex++ )
	{
		if ( SV_ProcessPendingSave( &pendingSaveGlob.pendingSaves[pendingSaveIndex] ) )
			error = 1;
	}

	pendingSaveGlob.count = 0;
	pendingSaveGlob.isAutoSaving = false;

	return error;
}

/*
===============
SV_ClearPendingSaves
===============
*/
void SV_ClearPendingSaves( void )
{
	pendingSaveGlob.count = 0;
	pendingSaveGlob.isAutoSaving = false;
}

/*
===============
SV_IsInternalSave

True when one directory in the path is named "internal"
===============
*/
static bool SV_IsInternalSave( const char *filename )
{
	bool isSlash;

	while ( I_strnicmp( filename, "internal", 8 ) || filename[8] != '/' )
	{
		do
		{
			if ( !*filename )
				return false;

			isSlash = *filename == '/' || *filename == '\\';
			filename++;
		}
		while ( !isSlash );
	}

	return true;
}

/*
===============
SV_SetLastSaveName
===============
*/
void SV_SetLastSaveName( const char *filename )
{
	if ( !SV_IsInternalSave( filename ) )
		Dvar_SetString( sv_lastSaveGame, filename );
}

/*
======================
SV_AddServerCommand

The given command will be transmitted to the client, and is guaranteed to
not have future snapshot_t executed before it is executed
======================
*/
static void SV_AddServerCommand( client_t *client, const char *cmd )
{
	if ( client->reliableCommands.header.sequence - client->reliableCommands.header.sent == MAX_RELIABLE_COMMANDS )
	{
		SV_DumpServerCommands( client );
		Com_Error( ERR_DROP, "Server command overflow" );
	}

	client->reliableCommands.header.sequence++;
	SV_AddReliableCommand( client, client->reliableCommands.header.sequence & ( MAX_RELIABLE_COMMANDS - 1 ), cmd );
}

/*
=================
SV_SendServerCommand

Sends a reliable command string to be interpreted by
the client game module: "cp", "print", "chat", etc
A NULL client will broadcast to all clients
=================
*/
void QDECL SV_SendServerCommand( client_t *cl, const char *fmt, ... )
{
	va_list		argptr;
	char		message[MAX_MSGLEN];
	client_t	*client;
	int			i;

	va_start( argptr, fmt );
	_vsnprintf( message, sizeof( message ), fmt, argptr );
	va_end( argptr );

	if ( cl )
	{
		SV_AddServerCommand( cl, message );
		return;
	}

	for ( i = 0, client = svs.clients; i < 1; i++, client++ )
	{
		if ( client->state == CS_CONNECTED )
			SV_AddServerCommand( client, message );
	}
}

/*
===============
SV_SaveServerCommands
===============
*/
void SV_SaveServerCommands( SaveGame *save )
{
	int i;
	client_t *client;

	client = svs.clients;

	SaveMemory_SaveWrite( &client->reliableCommands.header, sizeof( client->reliableCommands.header ), save );

	for ( i = client->reliableCommands.header.sent + 1; i <= client->reliableCommands.header.sequence; i++ )
		SaveMemory_SaveWrite( &client->reliableCommands.commands[i & ( MAX_RELIABLE_COMMANDS - 1 )], sizeof( client->reliableCommands.commands[0] ), save );

	SaveMemory_SaveWrite( client->reliableCommands.buf, client->reliableCommands.header.rover, save );
}

/*
===============
SV_LoadServerCommands
===============
*/
void SV_LoadServerCommands( SaveGame *save )
{
	int i;
	client_t *client;

	client = svs.clients;

	SaveMemory_LoadRead( &client->reliableCommands.header, sizeof( client->reliableCommands.header ), save );

	for ( i = client->reliableCommands.header.sent + 1; i <= client->reliableCommands.header.sequence; i++ )
		SaveMemory_LoadRead( &client->reliableCommands.commands[i & ( MAX_RELIABLE_COMMANDS - 1 )], sizeof( client->reliableCommands.commands[0] ), save );

	SaveMemory_LoadRead( client->reliableCommands.buf, client->reliableCommands.header.rover, save );

	CG_SetServerCommandSequence( client->reliableCommands.header.sent );
}

/*
===============
SV_Vid_Restart
===============
*/
void SV_Vid_Restart( void )
{
	SV_AddPendingSave( "internal/vid_restart", "", "", SAVE_TYPE_INTERNAL, 4 );
}

/*
===============
SV_Snd_Restart
===============
*/
void SV_Snd_Restart( void )
{
	SV_AddPendingSave( "internal/snd_restart", "", "", SAVE_TYPE_INTERNAL, 4 );
}

/*
===============
SV_PreFrame
===============
*/
void SV_PreFrame( void )
{
	// update infostrings if anything has been changed
	if ( dvar_modifiedFlags & DVAR_SERVERINFO )
	{
		SV_SetConfigstring( CS_SERVERINFO, Dvar_InfoString( DVAR_SERVERINFO ) );
		dvar_modifiedFlags &= ~DVAR_SERVERINFO;
	}

	if ( dvar_modifiedFlags & DVAR_SYSTEMINFO )
	{
		SV_SetConfigstring( CS_SYSTEMINFO, Dvar_InfoString_Big( DVAR_SYSTEMINFO ) );
		dvar_modifiedFlags &= ~DVAR_SYSTEMINFO;
	}

	CL_RecordServerDebugData();
	G_RunPreFrame();
	SV_ResetSkeletonCache();
}

/*
===============
SV_RunFrame
===============
*/
ServerFrameSmoothStatus SV_RunFrame( ServerFrameExtent extent, int timeCap )
{
	ServerFrameSmoothStatus status;

	CL_FlushDebugData( qtrue );

	status = SV_FRAME_SMOOTH_DONE;
	if ( !CL_DemoPlaying() )
		status = G_RunFrame( extent, timeCap );

	return status;
}

/*
===============
SV_ProcessPostFrame
===============
*/
static void SV_ProcessPostFrame( void )
{
	SV_ProcessPendingSaves();
}

/*
===============
SV_ExitAfterTime
===============
*/
static void SV_ExitAfterTime( void )
{
	if ( !runForTime )
		runForTime = Dvar_RegisterInt( "RunForTime", 0, 0, INT_MAX, DVAR_CHANGEABLE_RESET );

	if ( runForTime->current.integer && runForTime->current.integer * 1000 < sv.levelTime )
	{
		Com_Printf( "ALLGOOD - quit after good run of %d time.\n", sv.levelTime );
		Com_Quit_f();
	}
}

/*
===============
SV_WakeServer
===============
*/
static void SV_WakeServer( void )
{
	if ( com_inServerFrame )
		return;

	com_inServerFrame = qtrue;

	if ( !sv.inFrame )
	{
		sv.inFrame = qtrue;
		SV_PreFrame();
	}
}

/*
===============
SV_WaitServer
===============
*/
void SV_WaitServer( void )
{
	if ( !com_inServerFrame )
		return;

	com_inServerFrame = qfalse;

	if ( !sv.clientMessageTimeout )
	{
		sv.clientMessageTimeout = qtrue;
		SV_RunFrame( SV_FRAME_DO_ALL, 0 );
	}
}

/*
===============
SV_InitSnapshot
===============
*/
void SV_InitSnapshot( void )
{
	sv.inFrame = qfalse;
	sv.clientMessageTimeout = qfalse;
	sv.pendingSnapshot = qfalse;

	SV_SendClientGameState( svs.clients );

	sv.state = SS_GAME;
	CL_FirstSnapshot();

	sv.levelTime = G_GetTime();
}

/*
===============
SV_WaitServerSnapshot
===============
*/
qboolean SV_WaitServerSnapshot( void )
{
	if ( !sv.pendingSnapshot )
		return qfalse;

	sv.pendingSnapshot = qfalse;

	SV_WaitServer();
	SV_ProcessPostFrame();

	SV_SendClientMessages();
	CL_CreateNextSnap();

	sv.inFrame = qfalse;
	sv.clientMessageTimeout = qfalse;

	if ( !cl_paused->current.integer )
		SV_WakeServer();

	return qtrue;
}

/*
===============
SV_ReachedServerCommandThreshold
===============
*/
static qboolean SV_ReachedServerCommandThreshold( void )
{
	client_t *client;

	client = svs.clients;

	return client->reliableCommands.header.sequence - client->reliableCommands.header.sent >= 32;
}

/*
===============
SV_FrameInternal
===============
*/
static void SV_FrameInternal( int msec )
{
	SV_WakeServer();

	if ( sv.pendingSnapshot )
	{
		CL_SetFrametime( msec, 0 );
		return;
	}

	sv.timeResidual += msec;

	// the server time must not wrap
	if ( sv.levelTime > 0x7F000000 )
	{
		Com_Shutdown( "EXE_SERVERRESTARTTIMEWRAP" );
		return;
	}

	// this can happen considerably earlier when lots of clients play and the map doesn't change
	if ( svs.nextSnapshotEntities >= 0x7F000000 )
	{
		Com_Shutdown( "EXE_SERVERRESTARTSNAPSHOTWRAP" );
		return;
	}

	if ( FRAME_MSEC - sv.timeResidual > 0 )
	{
		com_time = sv.levelTime + sv.timeResidual - FRAME_MSEC;
		CL_SetFrametime( msec, msec );
		return;
	}

	if ( !CL_DemoPlaying() )
		sv.pendingSnapshot = qtrue;

	sv.levelTime += FRAME_MSEC;
	sv.timeResidual -= FRAME_MSEC;

	while ( 1 )
	{
		if ( sv.clearTimeResidual || cl_paused->current.integer || SV_ReachedServerCommandThreshold() )
		{
			sv.clearTimeResidual = false;
			msec -= sv.timeResidual;
			sv.timeResidual = 0;
		}

		if ( sv.timeResidual < FRAME_MSEC )
			break;

		SV_WaitServer();
		SV_ProcessPostFrame();

		sv.inFrame = qfalse;
		sv.clientMessageTimeout = qfalse;
		SV_WakeServer();

		sv.levelTime += FRAME_MSEC;
		sv.timeResidual -= FRAME_MSEC;

		sv.partialFrametime += FRAME_MSEC;
	}

	com_time = sv.levelTime + sv.timeResidual - FRAME_MSEC;
	CL_SetFrametime( msec, sv.timeResidual );
	SV_ExitAfterTime();
}

/*
===============
SV_GetPartialFrametime
===============
*/
int SV_GetPartialFrametime( void )
{
	return sv.partialFrametime;
}

/*
==================
SV_Frame

Player movement occurs as a result of packet events, which
happen before SV_Frame is called
==================
*/
void SV_Frame( int msec )
{
	if ( !com_sv_running->current.boolean )
	{
		CL_SetFrametime( msec, 0 );
		return;
	}

	if ( !CL_IsCGameRendering() )
	{
		SV_WaitServer();
		Com_CheckError();
		SV_ProcessPostFrame();

		if ( !cl_paused->current.integer )
			Dvar_SetInt( cl_paused, 1 );

		CL_SetFrametime( msec, 0 );
		return;
	}

	if ( !CL_DemoPlaying() && SV_CheckLoadGame() )
	{
		CL_SetFrametime( 0, 0 );
		return;
	}

	if ( cl_paused->current.integer )
	{
		SV_WaitServer();
		SV_ProcessPostFrame();
		CL_SetFrametime( msec, 0 );
		return;
	}

	sv.partialFrametime = FRAME_MSEC - sv.timeResidual;
	SV_FrameInternal( msec );
}

// Original name unknown.
static bool SV_CanSmoothFrame( void )
{
	if ( !sv_framerate_smoothing->current.boolean )
		return false;

	if ( !com_sv_running->current.boolean )
		return false;

	if ( CL_DemoPlaying() )
		return false;

	if ( CL_DebugDataExists() )
		return false;

	if ( cl_paused->current.integer )
		return false;

	return true;
}

/*
==================
SV_SmoothFrame

Uses the time the renderer waits for the graphics card to run part of the next
server frame, so that all frames take about the same time
==================
*/
void SV_SmoothFrame( void )
{
	int startTime;
	int endTime;
	int frameTime;
	int averageTotal;
	int averageError;
	int gpuStart;
	int gpuTimeCap;
	int waited;
	int i;
	ServerFrameSmoothStatus status;

	if ( !SV_CanSmoothFrame() )
	{
		CL_SyncGpu();
		return;
	}

	SV_WakeServer();

	gpuStart = (int)Sys_Rdtsc();
	gpuTimeCap = CL_GpuSyncDelay();
	status = SV_FRAME_SMOOTH_MORE;

	while ( !CL_IsGpuFenceFinished() )
	{
		startTime = (int)Sys_Rdtsc();

		waited = startTime - gpuStart;
		if ( waited < 0 || waited >= gpuTimeCap )
			break;

		if ( status )
			Sleep( 1 );
		else if ( SV_RunFrame( SV_FRAME_DO_SMOOTHING, startTime + 1000000 ) == SV_FRAME_SMOOTH_DONE )
			status = SV_FRAME_SMOOTH_DONE;
	}

	startTime = (int)Sys_Rdtsc();

	averageError = 0;
	for ( i = 0; i < SMOOTH_FRAMES; i++ )
		averageError += sv.previousErrorTimes[i];

	averageTotal = 0;
	for ( i = 0; i < SMOOTH_FRAMES; i++ )
		averageTotal += sv.previousTotalTimes[i];

	if ( averageError < 0 )
		averageError = 0;

	frameTime = averageTotal - ( startTime - sv.previousTime ) - averageError;
	if ( frameTime > 0 )
		SV_RunFrame( SV_FRAME_DO_SMOOTHING, startTime + frameTime );

	CL_FlushDebugData( qtrue );

	endTime = (int)Sys_Rdtsc();

	if ( frameTime > 0 )
		sv.previousErrorTimes[sv.previousTimeIndex % SMOOTH_FRAMES] = abs( frameTime - ( endTime - startTime ) ) / SMOOTH_FRAMES;
	else if ( averageError + frameTime < 0 )
		sv.previousErrorTimes[sv.previousTimeIndex % SMOOTH_FRAMES] = ( averageError + frameTime ) / SMOOTH_FRAMES;
	else
		sv.previousErrorTimes[sv.previousTimeIndex % SMOOTH_FRAMES] = 0;

	sv.previousTotalTimes[sv.previousTimeIndex % SMOOTH_FRAMES] = ( endTime - sv.previousTime ) / SMOOTH_FRAMES;
	sv.previousTimeIndex++;
	sv.previousTime = endTime;
}
