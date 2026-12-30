#include "qcommon.h"
#include <float.h>
#include "cmd.h"

// common.c -- misc functions used in client and server

#include "../script/script_public.h"
#include "../stringed/stringed_public.h"
#include "../universal/universal_public.h"
#include "../xanim/xanim_public.h"
#ifdef COD2SP
#include <windows.h>
#include "../client/client.h"
#endif

#ifdef DEDICATED
// original name unknown
char com_unreferenced0[0x16c];

int marker_common;
#else
const dvar_t *com_statmon;

#ifdef COD2SP
static errorParm_t errorcode;
static fileHandle_t logfile;
#else
// original name unknown
static char com_unreferenced0[0x16c];

static errorParm_t errorcode;
static int com_unreferenced1;
fileHandle_t logfile;
#endif
#endif

dvar_t *com_viewlog;
dvar_t *com_developer;
#ifdef DEDICATED
dvar_t *com_developer_script;
dvar_t *com_timescale;
float com_timescaleValue;
dvar_t *com_fixedtime;
dvar_t *com_maxfps;
#else
static dvar_t *com_developer_script;
static dvar_t *com_timescale;
float com_timescaleValue;
static dvar_t *com_fixedtime;
static dvar_t *com_maxfps;
#endif
dvar_t *com_sv_running;
dvar_t *com_logfile;
dvar_t *version;
dvar_t *shortversion;
dvar_t *com_introPlayed;
dvar_t *cl_paused;
dvar_t *nextmap;
dvar_t *com_expectedHunkUsage;
#ifndef COD2SP
dvar_t *sv_paused;
#endif
#ifdef DEDICATED
dvar_t *com_recommendedSet;
dvar_t *com_animCheck;

int com_frameTime;
int com_frameNumber;
qboolean com_errorEntered;
int com_fixedConsolePosition;

dvar_t *ui_errorMessage;
dvar_t *ui_errorTitle;
int com_unreferenced6;

#define MAX_CONSOLE_LINES   32
int com_numConsoleLines;
char *com_consoleLines[MAX_CONSOLE_LINES];
int com_unreferenced7;

errorParm_t errorcode;
fileHandle_t logfile;
int com_lastFrameTime;
float com_codeTimeScale;
qboolean com_fullyInitialized;
#else
#ifndef COD2SP
static int com_unreferenced2;
#endif
static dvar_t *com_animCheck;
dvar_t *com_recommendedSet;

int com_frameTime;
static int com_lastFrameTime;
static float com_codeTimeScale;
static int com_frameNumber;
qboolean com_errorEntered;
int com_fixedConsolePosition;
static qboolean com_fullyInitialized;
#endif

#ifdef COD2SP
static
#endif
ALIGNED(128) char com_errorMessage[MAXPRINTMSG];

#ifdef DEDICATED

#define MAX_PUSHED_EVENTS 256
int com_pushedEventsHead;
int com_pushedEventsTail;
ALIGNED(128) sysEvent_t com_pushedEvents[MAX_PUSHED_EVENTS];

char com_unreferenced3[0x488];

static qboolean com_safemode;
static int iWeaponInfoSource;
#else
static dvar_t *ui_errorMessage;
static dvar_t *ui_errorTitle;

#define MAX_PUSHED_EVENTS 256
#ifdef COD2SP
char com_filler13[0xcc];
#else
// original names unknown
int comFill_10;
char com_filler13[0xcc];
#endif
static int com_pushedEventsHead = 0;
static int com_pushedEventsTail = 0;
static ALIGNED(128) sysEvent_t com_pushedEvents[MAX_PUSHED_EVENTS];

#ifndef COD2SP
static char com_unreferenced3[0x3c0];
#endif

static qboolean com_safemode = 0;
#ifndef COD2SP
static int com_unreferenced4;
#endif
static int iWeaponInfoSource = 0;
#endif

#ifndef COD2SP
static char		*rd_buffer;
static size_t	rd_buffersize;
static void		(*rd_flush)( char *buffer );
#endif

/*
============================================================================

COMMAND LINE FUNCTIONS

+ characters seperate the commandLine string into multiple console
command lines.

All of these are valid:

quake3 +set test blah +map test
quake3 set test blah+map test
quake3 set test blah + map test

============================================================================
*/

#define MAX_CONSOLE_LINES   32

void SND_ShutdownChannels( void );

#ifdef DEDICATED
#include "build_date.h"
#else
#ifdef COD2SP
#define BUILD_DATE "Mar 30 2006"
#else
#define BUILD_DATE "May  1 2006"
#endif
#endif

#ifndef COD2SP
extern "C" const char *getBuildNumber( void );
void PbCaptureConsoleOutput( char *msg, int msglen );
#endif
void FxMem_Init( void );
inline void Com_SyncThreads( void )
{
}

void Com_StartHunkUsers( void );
#ifndef COD2SP
unsigned char CL_PacketEvent( netadr_t from, msg_t *msg, int time );
#endif
void CL_KeyEvent( int key, const qboolean down, const unsigned int time );
void CL_CharEvent( int key );
void CL_InitKeyCommands( void );
void CL_InitOnceForAllClients( void );
#ifdef COD2SP
void CL_Init( int localClientNum );
#else
void CL_Init( void );
#endif
void CL_InitRenderer( void );
void CL_StartHunkUsers( void );
void CL_ShutdownHunkUsers( void );
void CIN_CloseAllVideos( void );
void SND_Init( void );
#ifdef COD2SP
void UI_SetMap( const char *mapname );
#else
void UI_SetMap( const char *mapname, const char *gametype );
#endif
void Sys_HideSplashWindow( void );
void Sys_DestroySplashWindow( void );
void IN_Frame( void );
void Sys_LoadingKeepAlive( void );

void Com_Printf( const char *fmt, ... );
void Com_Quit_f();
static void Com_WriteConfig_f( void );
static void Com_WriteDefaults_f( void );
void Com_CloseLogfiles();
void Com_Close();
void Com_Restart();

#ifdef DEDICATED
void Field_CompleteCommand( field_t *field )
{
}
#else


#ifndef COD2SP
struct refexport_t
{
	void (*Shutdown)( int );
	void *unused0a[23];
	void (*smpSlot24)( void );	// original name unknown
	void *unused0b[38];
	void (*ResetImageAllocations)( void );
	void *unused1[39];
	void (*SyncRenderThread)( void );
	void (*AbortRenderCommands)( void );
};
struct clientStatic_t
{
	qboolean quit;
	qboolean hunkUsersStarted;
	char servername[256];
	qboolean rendererStarted;
	qboolean soundStarted;
	qboolean uiStarted;
	char unused0[3000032];
	int whiteMaterial;
	int consoleMaterial;
	int consoleFont;
};
struct clientConnection_t
{
	char unused0[262540];
	qboolean demorecording;
	qboolean demoplaying;
	int unused1[3];
	fileHandle_t demofile;
};
extern clientConnection_t clientConnections[1];
#define clc clientConnections[0]
#endif
extern refexport_t re;
extern clientStatic_t cls;
extern unsigned char updateScreenCalled;

#ifdef COD2SP
void CL_ShutdownAll( void );
void CL_ShutdownDemo( void );
void CL_CheckStartPlayingDemo( void );
void G_ClearPersistent( void );
void SaveMemory_CleanupSaveMemory( void );
void SaveMemory_ShutdownSaveSystem( void );
#else
void CL_ShutdownCGame( void );
qboolean CL_ShutdownUI( void );
#endif
void FS_FCloseFile( fileHandle_t f );


const char *SEH_LocalizeTextMessage( const char *pszInputBuffer, const char *pszMessageType, msgLocErrType_t errType );

#ifdef COD2SP
// original name unknown
int comUnref1, marker_common, comUnref28, comUnref426, comUnref4, comUnref3;
#else
static int com_unreferenced5;
int com_unreferenced24;
int marker_common;
int comUnref19; // original name unknown

#endif

qboolean UI_SetActiveMenu( int menu );
void SND_ErrorCleanup( void );
void CL_FlushDebugData( qboolean fromServer );
void CL_ConsoleFixPosition( void );
qboolean UI_AnyFullScreenMenuVisible( void );
void SEH_UpdateLanguageInfo( void );


static int com_numConsoleLines;
static char *com_consoleLines[MAX_CONSOLE_LINES];

#ifndef COD2SP
#define CDKEY_REGISTRY_PATH "SOFTWARE\\Activision\\Call of Duty 2"


qboolean CL_CDKeyValidate( const char *key, const char *checksum );


#endif

extern const dvar_t *com_statmon;



void Com_CheckSetRecommended( void );

extern void Key_WriteBindings( fileHandle_t f );


extern const dvar_t *com_playerProfile;

extern int com_fileAccessed;
extern void StatMon_Warning( int type, int duration, const char *materialName );



extern dvar_t *loc_language;

#ifdef COD2SP
#define CONFIGURE_FILE "configure.csv"
#else
#define CONFIGURE_FILE "configure_mp.csv"
#endif

struct SysInfo
{
	double cpuGHz;
	int sysMB;
	bool SSE;
	char gpuDescription[512];
};

extern void Sys_GetInfo( SysInfo *info );
extern bool Sys_HasConfigureChecksumChanged( int checksum );
extern bool Sys_HasInfoChanged( void );
extern void Sys_ArchiveInfo( int checksum );
extern dvar_t *Dvar_SetFromStringByNameFromSource( const char *dvarName, const char *string, DvarSetSource source );
extern bool Dvar_AnyLatchedValues( void );

#endif

#ifndef COD2SP
void Com_BeginRedirect( char *buffer, int buffersize, void (*flush)( char *) )
{
	if (!buffer || !buffersize || !flush)
		return;
	rd_buffer = buffer;
	rd_buffersize = buffersize;
	rd_flush = flush;

	*rd_buffer = 0;
}

void Com_EndRedirect( void )
{
	if ( rd_flush )
	{
		rd_flush(rd_buffer);
	}

	rd_buffer = NULL;
	rd_buffersize = 0;
#ifdef DEDICATED
	rd_flush = NULL;
}


void CL_SwitchToLocalClient( int localClientNum )
{
#else
	rd_flush = NULL;
#endif
}
#endif

void Com_PrintMessage( print_msg_type_t type, const char *msg )
{
	static qboolean opening_qconsole = qfalse;
#ifdef COD2SP
	static int unreferenced = 0; // original name unknown

	(void)unreferenced;
#endif

#ifdef COD2SP
	if ( type != PMSG_LOGFILE )
		CL_ConsolePrint(type, msg, 0, 0, 0);
#else
	PbCaptureConsoleOutput( (char *)msg, 4096 );

	if ( rd_buffer )
	{
		if (type == PMSG_LOGFILE)
		{
			return;
		}

		Sys_EnterCriticalSection( 5 );

		if ((strlen (msg) + strlen(rd_buffer)) > (rd_buffersize - 1))
		{
			rd_flush(rd_buffer);
			*rd_buffer = 0;
		}

		I_strncat(rd_buffer, rd_buffersize, msg);
		// TTimo nooo .. that would defeat the purpose
		//rd_flush(rd_buffer);
		//*rd_buffer = 0;
		Sys_LeaveCriticalSection( 5 );
		return;
	}

#ifndef DEDICATED
	// echo to console if we're not a dedicated server
	if ( type != PMSG_LOGFILE && com_dedicated && !com_dedicated->current.integer )
	{
		CL_ConsolePrint(type, msg, 0, 0);
	}
#endif
#endif

	if ( msg[0] == '^' && msg[1] )
		msg += 2;

	if ( type != PMSG_LOGFILE )
	{
		// echo to dedicated console and early console
		Sys_Print( msg );
	}

	// logfile
	if ( com_logfile && com_logfile->current.integer )
	{
		Sys_EnterCriticalSection( 0 );

		if ( FS_Initialized() )
		{
			// TTimo: only open the qconsole.log if the filesystem is in an initialized state
			//   also, avoid recursing in the qconsole.log opening (i.e. if fs_debug is on)
			if ( !logfile && !opening_qconsole)
			{
				struct tm *newtime;
				time_t aclock;

				opening_qconsole = qtrue;

				time( &aclock );
				newtime = localtime( &aclock );

#ifdef COD2SP
				logfile = FS_FOpenTextFileWrite( "console.log" );
#else
#ifdef DEDICATED
				logfile = FS_FOpenTextFileWrite( "console_mp_server.log" );
#else
				logfile = FS_FOpenTextFileWrite( "console_mp.log" );
#endif
#endif
				Com_Printf( "logfile opened on %s\n", asctime( newtime ) );

				opening_qconsole = qfalse;
			}

			if ( logfile )
			{
				FS_Write(msg, strlen(msg), logfile);

				if ( com_logfile->current.integer > 1 )
					FS_Flush(logfile);
			}
		}

		Sys_LeaveCriticalSection( 0 );
	}
}

/*
=============
Com_Printf

Both client and server can use this, and it will output
to the apropriate place.

A raw string should NEVER be passed as fmt, because of "%f" type crashers.
=============
*/
void Com_Printf( const char *fmt, ... )
{
	va_list		argptr;
	char		msg[MAXPRINTMSG];

	va_start (argptr,fmt);
	vsnprintf (msg, sizeof(msg), fmt, argptr);
	va_end (argptr);

	msg[MAXPRINTMSG - 1] = 0;
	Com_PrintMessage(PMSG_CONSOLE, msg);
}

/*
================
Com_DPrintf

A Com_Printf that only shows up if the "developer" cvar is set
================
*/
void Com_DPrintf( const char *fmt, ... )
{
	va_list		argptr;
	char		msg[MAXPRINTMSG];

	if ( !com_developer || !com_developer->current.integer )
	{
		return;			// don't confuse non-developers with techie stuff...
	}

	va_start( argptr, fmt );
	vsnprintf( msg, sizeof(msg), fmt, argptr );
	va_end( argptr );

	msg[MAXPRINTMSG - 1] = 0;

	Com_Printf( "%s", msg );
}

static void Com_ShutdownInternal( const char *finalmsg )
{
#ifdef COD2SP
	int localClientNum;

	for ( localClientNum = 0; localClientNum <= 0; ++localClientNum )
		CL_Disconnect();

	CL_ShutdownAll();
	CL_ShutdownDemo();
#else
#ifndef DEDICATED
	CL_Disconnect();
	if ( re.SyncRenderThread )
		re.SyncRenderThread();
	if ( cls.hunkUsersStarted )
	{
		CL_ShutdownCGame();
		CL_ShutdownUI();
		cls.whiteMaterial = 0;
		cls.consoleMaterial = 0;
		cls.consoleFont = 0;
		cls.hunkUsersStarted = 0;
	}
	if ( re.Shutdown )
		re.Shutdown( 0 );
	cls.rendererStarted = 0;
	if ( clc.demofile )
	{
		FS_FCloseFile( clc.demofile );
		clc.demofile = 0;
		clc.demoplaying = 0;
		clc.demorecording = 0;
	}
#endif
#endif
	SV_Shutdown(finalmsg);
	Com_Restart();
}

/*
=================
Com_Shutdown
=================
*/
void Com_Shutdown( const char *finalmsg )
{
	Com_ShutdownInternal(finalmsg);
#ifdef COD2SP
	UI_SetMap("");
	CL_StartHunkUsers();
#else
#ifndef DEDICATED
	UI_SetMap("", "");
	CL_StartHunkUsers();
#endif
#endif
}

void Com_ClearTempMemory()
{
	Hunk_ClearTempMemory();
	Hunk_ClearTempMemoryHigh();
}

void Com_SetTimeScale( float timescale )
{
	com_codeTimeScale = timescale;
}

#ifdef DEDICATED
static const char *noticeErrors[] =
#else
#ifdef COD2SP
static
#endif
const char *noticeErrors[] =
#endif
{
	"EXE_SERVER_DISCONNECTED",
	"EXE_DISCONNECTED",
	"EXE_SERVERISFULL",
	"XBOXLIVE_SIGNEDOUTOFLIVE",
	"XBOXLIVE_CANTJOINSESSION",
	"XBOXLIVE_MPNOTALLOWED",
	"XBOXLIVE_MUSTLOGIN",
	""
};

#ifdef DEDICATED
int Com_ErrorIsNotice( const char *msg )
#else
#ifndef COD2SP
char cl_cdkey[34] = "                                ";
char cl_cdkeychecksum[12] = "    ";
#endif

bool Com_ErrorIsNotice( const char *msg )
#endif
{
	int i;

	for ( i = 0; *noticeErrors[i]; i++ )
	{
		if ( !strcasecmp(noticeErrors[i], msg) )
			return true;
	}

	return false;
}

void Com_SetErrorMessage( const char *errorMessage )
#ifdef DEDICATED
{
	const char *title;
	const char *localized;

	ui_errorMessage = Dvar_RegisterString("com_errorMessage", "", DVAR_ROM | DVAR_SYS_EXE);
	ui_errorTitle = Dvar_RegisterString("com_errorTitle", "", DVAR_ROM | DVAR_SYS_EXE);

	Dvar_SetString(ui_errorMessage, errorMessage);
}

static int com_unreferenced5;
#else
{
	const char *title;
	const char *localized;

	ui_errorMessage = Dvar_RegisterString("com_errorMessage", "", DVAR_ROM | DVAR_SYS_EXE);
	ui_errorTitle = Dvar_RegisterString("com_errorTitle", "", DVAR_ROM | DVAR_SYS_EXE);

	if ( errorcode == ERR_SERVERDISCONNECT || Com_ErrorIsNotice(errorMessage) )
	{
		title = SEH_LocalizeTextMessage("MENU_NOTICE", "error message", LOCMSG_NOERR);
		if ( title )
			Dvar_SetString(ui_errorTitle, title);
		else
			Dvar_SetString(ui_errorTitle, "MENU_NOTICE");
	}
	else
	{
		title = SEH_LocalizeTextMessage("MENU_ERROR", "error message", LOCMSG_NOERR);
		if ( title )
			Dvar_SetString(ui_errorTitle, title);
		else
			Dvar_SetString(ui_errorTitle, "MENU_ERROR");
	}

	localized = SEH_LocalizeTextMessage(errorMessage, "error message", LOCMSG_NOERR);
	if ( localized )
	{
		Dvar_SetString(ui_errorMessage, localized);
		strncpy(com_errorMessage, localized, sizeof(com_errorMessage) - 1);
		com_errorMessage[sizeof(com_errorMessage) - 1] = 0;
	}
	else
	{
		Dvar_SetString(ui_errorMessage, errorMessage);
	}
}
#endif

#ifdef DEDICATED
int Com_ErrorCleanupStub( void );
#endif
void Com_ErrorCleanup( void )
{
	static int	lastErrorTime;
	static int	errorCount;
	int			currentTime;
	const char	*localized;
	char msgBuf[MAXPRINTMSG];

	LargeLocalReset();
#ifdef DEDICATED
	Dvar_SetInAutoExec(0);
	Com_ClearTempMemory();
	Com_ErrorCleanupStub();
	Dvar_SetIntByName("cl_paused", 0);
	FS_PureServerSetLoadedIwds("", "");
#else

	if ( re.AbortRenderCommands )
		re.AbortRenderCommands();

	Dvar_SetInAutoExec(0);
	Com_ClearTempMemory();
	Dvar_SetIntByName("cl_paused", 0);
#ifndef COD2SP
	FS_PureServerSetLoadedIwds("", "");
#endif
	SEH_UpdateLanguageInfo();
#endif

	strcpy(msgBuf, com_errorMessage);

#ifdef DEDICATED
	if ( errorcode != ERR_DISCONNECT )
		Com_SetErrorMessage(com_errorMessage);

	if ( errorcode != ERR_DISCONNECT )
		Scr_Abort();

#else
	if ( errorcode != ERR_DISCONNECT )
	{
		if ( cls.uiStarted )
			UI_SetActiveMenu(0);

		Com_SetErrorMessage(com_errorMessage);
	}
	else if ( com_errorMessage[0] )
	{
		localized = SEH_LocalizeTextMessage(com_errorMessage, "error message", LOCMSG_NOERR);
		if ( localized )
			I_strncpyz(com_errorMessage, localized, sizeof(com_errorMessage));
	}

	if ( errorcode != ERR_DISCONNECT )
		Scr_Abort();

	SND_ErrorCleanup();
#endif
	Com_CleanupBsp();
	CM_Cleanup();
	Com_ResetParseSessions();
#ifdef DEDICATED
	FS_ResetFiles();

	if ( errorcode == ERR_DROP )
#else
	CL_FlushDebugData(qtrue);

	if ( re.ResetImageAllocations )
		re.ResetImageAllocations();

	FS_ResetFiles();

	if ( errorcode == ERR_DROP )
#endif
		Cbuf_Init();

	// if we are getting a solid stream of ERR_DROP, do an ERR_FATAL
	currentTime = Sys_MilliSeconds();
	if ( currentTime - lastErrorTime < 100 )
	{
		if ( ++errorCount > 3 )
		{
			errorcode = ERR_FATAL;
		}
	}
	else
	{
		errorCount = 0;
	}
	lastErrorTime = currentTime;

#ifdef DEDICATED
	if ( errorcode != ERR_SERVERDISCONNECT && errorcode != ERR_DROP && errorcode != ERR_DISCONNECT )
		Sys_Error("%s", com_errorMessage);

	if ( errorcode == ERR_SERVERDISCONNECT )
#else
	if ( errorcode != ERR_SERVERDISCONNECT && errorcode != ERR_DROP && errorcode != ERR_DISCONNECT )
		Sys_Error("%s", com_errorMessage);

	updateScreenCalled = 0;

	if ( errorcode == ERR_SERVERDISCONNECT )
#endif
	{
		Com_ShutdownInternal("EXE_DISCONNECTEDFROMOWNLISTENSERVER");
	}
	else
	{
		Com_Printf("********************\nERROR: %s\n********************\n", com_errorMessage);
#ifdef DEDICATED
		Com_ShutdownInternal(msgBuf);

		if ( errorcode == ERR_DROP )
#else

		if ( errorcode == ERR_DROP && cls.uiStarted && !com_fixedConsolePosition )
			CL_ConsoleFixPosition();

		Com_ShutdownInternal(msgBuf);

		if ( errorcode == ERR_DROP )
#endif
		{
			if ( QuitOnError() )
				Com_Quit_f();
		}
	}

#ifdef COD2SP
	SaveMemory_CleanupSaveMemory();
	SaveMemory_ShutdownSaveSystem();
#endif
	com_fixedConsolePosition = 0;
	com_errorEntered = 0;
}

/*
=============
Com_Error

Both client and server can use this, and it will
do the apropriate things.
=============
*/
void Com_Error( errorParm_t code, const char *fmt, ... )
{
	va_list		argptr;

	Sys_EnterCriticalSection( 2 );

	if ( com_errorEntered )
		Sys_Error("recursive error after: %s", com_errorMessage);

	com_errorEntered = 1;

	va_start(argptr, fmt);
	vsnprintf(com_errorMessage, sizeof(com_errorMessage), fmt, argptr);
	va_end (argptr);
	com_errorMessage[sizeof(com_errorMessage) - 1] = 0;

	if ( code == ERR_DROP )
	{
	}
	else if ( code == ERR_SCRIPT || code == ERR_LOCALIZATION )
	{
#ifndef DEDICATED
		if ( !com_fixedConsolePosition )
		{
			com_fixedConsolePosition = 1;
			CL_ConsoleFixPosition();
		}

		if ( cls.uiStarted )
		{
			if ( !UI_AnyFullScreenMenuVisible() )
			{
				Com_SetErrorMessage(com_errorMessage);
				UI_SetActiveMenu(1);
			}

			if ( cls.uiStarted )
			{
				com_errorEntered = 0;
				Sys_LeaveCriticalSection( 2 );
				return;
			}
		}

#endif
		code = ERR_DROP;
	}
	else if ( code == ERR_SCRIPT_DROP )
	{
#ifndef DEDICATED
		com_fixedConsolePosition = 1;
		CL_ConsoleFixPosition();
#endif
		code = ERR_DROP;
	}
	else
	{
		com_fixedConsolePosition = 0;
	}

	errorcode = code;
	Sys_LeaveCriticalSection( 2 );
	longjmp(*(jmp_buf *)Sys_GetValue(THREAD_VALUE_COM_ERROR), -1);
}

#ifdef COD2SP
void Com_CheckError( void )
#else
void Com_ErrorAbort( void )
#endif
{
	int errorEntered;

	Sys_EnterCriticalSection( 2 );
	errorEntered = com_errorEntered;
	Sys_LeaveCriticalSection( 2 );

#ifdef COD2SP
	if ( errorEntered )
	{
		jmp_buf *jb = (jmp_buf *)Sys_GetValue(THREAD_VALUE_COM_ERROR);
		longjmp(*jb, -1);
	}
#else
	if ( errorEntered )
		longjmp(*(jmp_buf *)Sys_GetValue(THREAD_VALUE_COM_ERROR), -1);
#endif
}

/*
=============
Com_Quit_f

Both client and server can use this, and it will
do the apropriate things.
=============
*/
void Com_Quit_f()
{
	Com_Printf("quitting...\n");
	Sys_EnterCriticalSection( 2 );

	// don't try to shutdown if we are in a recursive error
	if ( !com_errorEntered )
	{
		Com_ClearTempMemory();
#ifndef DEDICATED
		Sys_DestroySplashWindow();
		CL_Shutdown();
#endif
		SV_Shutdown("EXE_SERVERQUIT");
#ifdef COD2SP
		G_ClearPersistent();
#endif
		Com_Close();
		Com_CloseLogfiles();
		FS_Shutdown( 1 );
#ifndef COD2SP
		FS_ShutdownServerIwdNames();
		FS_ShutdownServerReferencedIwds();
#endif
	}

	Sys_Quit();
}

/*
==================
Com_ParseCommandLine

Break it up into multiple console lines
==================
*/
void Com_ParseCommandLine( char *commandLine )
{
	com_consoleLines[0] = commandLine;
	com_numConsoleLines = 1;

	while ( *commandLine )
	{
		// look for a + seperating character
		// if commandLine came from a file, we might have real line seperators
		if ( *commandLine == '+' || *commandLine == '\n' )
		{
			if ( com_numConsoleLines == MAX_CONSOLE_LINES )
			{
				return;
			}
			com_consoleLines[com_numConsoleLines] = commandLine + 1;
			com_numConsoleLines++;
			*commandLine = 0;
		}
		commandLine++;
	}
}

/*
===================
Com_SafeMode

Check for "safe" on the command line, which will
skip loading of wolfconfig.cfg
===================
*/
qboolean Com_SafeMode( void )
{
	int i;

	for ( i = 0 ; i < com_numConsoleLines ; i++ )
	{
		Cmd_TokenizeString( com_consoleLines[i] );
		if ( !I_stricmp( Cmd_Argv( 0 ), "safe" ) || !I_stricmp( Cmd_Argv( 0 ), "dvar_restart" ) )
		{
			com_consoleLines[i][0] = 0;
			return qtrue;
		}
	}
	return com_safemode;
}

void Com_ForceSafeMode()
{
	com_safemode = qtrue;
}

/*
===============
Com_StartupVariable

Searches for command line parameters that are set commands.
If match is not NULL, only that cvar will be looked for.
That is necessary because cddir and basedir need to be set
before the filesystem is started, but all other sets shouls
be after execing the config and default.
===============
*/
void Com_StartupVariable( const char *match )
{
	int		i;
	for (i=0 ; i < com_numConsoleLines ; i++)
	{
		Cmd_TokenizeString( com_consoleLines[i] );

		if ( match && strcmp( Cmd_Argv(1), match ) )
		{
			continue;
		}

		if ( !strcasecmp( Cmd_Argv(0), "set" ) )
		{
			Dvar_Set_f();
			continue;
		}

		if ( !strcasecmp( Cmd_Argv(0), "seta" ) )
		{
			Dvar_SetA_f();
		}
	}
}

/*
=================
Com_AddStartupCommands

Adds command line parameters as script statements
Commands are seperated by + signs

Returns qtrue if any late commands were added, which
will keep the demoloop from immediately starting
=================
*/
qboolean Com_AddStartupCommands( void )
{
	int i;
	qboolean added;

	added = qfalse;
	// quote every token, so args with semicolons can work
	for ( i = 0 ; i < com_numConsoleLines ; i++ )
	{
		if ( !com_consoleLines[i] || !com_consoleLines[i][0] )
		{
			continue;
		}

		// set commands won't override menu startup
		if ( I_strnicmp( com_consoleLines[i], "set", 3 ) )
		{
			added = qtrue;
		}
		Cbuf_AddText( com_consoleLines[i] );
		Cbuf_AddText( "\n" );
	}

	return added;
}

void Info_Print( const char *s )
{
	char key[512];
	char value[512];
	char    *o;
	int l;

	if ( *s == '\\' )
	{
		s++;
	}
	while ( *s )
	{
		o = key;
		while ( *s && *s != '\\' )
			*o++ = *s++;

		l = o - key;
		if ( l < 20 )
		{
			memset( o, ' ', 20 - l );
			key[20] = 0;
		}
		else
		{
			*o = 0;
		}
		Com_Printf( "%s", key );

		if ( !*s )
		{
			Com_Printf( "MISSING VALUE\n" );
			return;
		}

		o = value;
		s++;
		while ( *s && *s != '\\' )
			*o++ = *s++;
		*o = 0;

		if ( *s )
		{
			s++;
		}
		Com_Printf( "%s\n", value );
	}
}

/*
=================
Com_InitPushEvent
=================
*/
// bk001129 - added
void Com_InitPushEvent( void )
{
	// clear the static buffer array
	// this requires SE_NONE to be accepted as a valid but NOP event
	memset( com_pushedEvents, 0, sizeof( com_pushedEvents ) );
	// reset counters while we are at it
	// beware: GetEvent might still return an SE_NONE from the buffer
	com_pushedEventsHead = 0;
	com_pushedEventsTail = 0;
}

/*
==============
Com_PushEvent
==============
*/
void Com_PushEvent( sysEvent_t *event )
{
	sysEvent_t      *ev;
	static int printedWarning = 0; // bk001129 - init, bk001204 - explicit int

	ev = &com_pushedEvents[ com_pushedEventsHead & ( MAX_PUSHED_EVENTS - 1 ) ];

	if ( com_pushedEventsHead - com_pushedEventsTail >= MAX_PUSHED_EVENTS )
	{

		// don't print the warning constantly, or it can give time for more...
		if ( !printedWarning )
		{
			printedWarning = qtrue;
			Com_Printf( "WARNING: Com_PushEvent overflow\n" );
		}

		if ( ev->evPtr )
		{
			Z_Free( ev->evPtr );
		}
		com_pushedEventsTail++;
	}
	else
	{
		printedWarning = qfalse;
	}

	*ev = *event;
	com_pushedEventsHead++;
}

void Com_ShutdownEvents( void )
{
	sysEvent_t ev;

	while ( com_pushedEventsHead > com_pushedEventsTail )
	{
		ev = com_pushedEvents[com_pushedEventsTail & ( MAX_PUSHED_EVENTS - 1 )];
		com_pushedEventsTail++;

		if ( ev.evPtr )
			Z_Free(ev.evPtr);
	}
}

/*
================
Com_GetEvent
================
*/
sysEvent_t Com_GetEvent( void )
{
	if ( com_pushedEventsHead > com_pushedEventsTail )
	{
		com_pushedEventsTail++;
		return com_pushedEvents[ ( com_pushedEventsTail - 1 ) & ( MAX_PUSHED_EVENTS - 1 ) ];
	}
	return Sys_GetEvent();
}

int Com_EventLoop( void )
{
	sysEvent_t	ev;
	msg_t		buf;
#ifndef COD2SP
	netadr_t	evFrom;
#endif
	LargeLocal	bufLarge( MAX_MSGLEN );
	byte		*bufData = (byte *)bufLarge.GetBuf();

#ifdef DEDICATED
	MSG_Init( &buf, bufData, MAX_MSGLEN );

	while ( 1 )
	{
		ev = Com_GetEvent();

		switch ( ev.evType )
		{
		default:
			Com_Error( ERR_FATAL, "\x15" "Com_EventLoop: bad event type %i", ev.evType );
			break;

		case SE_NONE:
		fetch:
			if ( !NET_GetLoopPacket( NS_SERVER, &evFrom, &buf ) )
				goto done;

			CL_SwitchToLocalClient( 0 );

			if ( com_sv_running->current.enabled )
			{
				SV_PacketEvent( evFrom, &buf );
			}

			goto fetch;
		done:
			return ev.evTime;

		case SE_CONSOLE:
			CL_SwitchToLocalClient( 0 );
			Cbuf_AddText( (char *)ev.evPtr );
			Z_Free( ev.evPtr );
			Cbuf_AddText( "\n" );
			break;

		case SE_PACKET:
			evFrom = *(netadr_t *)ev.evPtr;
			buf.cursize = ev.evPtrLength - sizeof( evFrom );

			if ( (unsigned int)buf.cursize > (unsigned int)buf.maxsize )
			{
				Z_Free( ev.evPtr );
				Com_Printf( "Com_EventLoop: oversize packet\n" );
				break;
			}

			memcpy( buf.data, (byte *)((netadr_t *)ev.evPtr + 1), buf.cursize );
			Z_Free( ev.evPtr );

			if ( com_sv_running->current.enabled )
			{
				CL_SwitchToLocalClient( 0 );
				SV_PacketEvent( evFrom, &buf );
			}
			break;
		}
	}
#else

#ifndef COD2SP
	const char *evBad = "" "Com_EventLoop: bad event type %i";
	(void)evBad;
#endif
	MSG_Init( &buf, bufData, MAX_MSGLEN );

	while ( 1 )
	{
		ev = Com_GetEvent();

		switch ( ev.evType )
		{
		case SE_NONE:
#ifndef COD2SP
			while ( NET_GetLoopPacket( NS_CLIENT1, &evFrom, &buf ) )
			{
				CL_PacketEvent( evFrom, &buf, ev.evTime );
			}

			while ( NET_GetLoopPacket( NS_SERVER, &evFrom, &buf ) )
			{
				if ( com_sv_running->current.enabled )
				{
					SV_PacketEvent( evFrom, &buf );
				}
			}
#endif
			return ev.evTime;

		case SE_KEY:
			CL_KeyEvent( ev.evValue, ev.evValue2, ev.evTime );
			break;

		case SE_CHAR:
			CL_CharEvent( ev.evValue );
			break;

		case SE_MOUSE:
			break;

		case SE_CONSOLE:
			Cbuf_AddText( (char *)ev.evPtr );
			Z_Free( ev.evPtr );
			Cbuf_AddText( "\n" );
			break;

#ifndef COD2SP
		case SE_PACKET:
			evFrom = *(netadr_t *)ev.evPtr;
			buf.cursize = ev.evPtrLength - sizeof( evFrom );

			if ( (unsigned int)buf.cursize > (unsigned int)buf.maxsize )
			{
				Z_Free( ev.evPtr );
				Com_Printf( "Com_EventLoop: oversize packet\n" );
				break;
			}

			memcpy( buf.data, (byte *)((netadr_t *)ev.evPtr + 1), buf.cursize );
			Z_Free( ev.evPtr );

			if ( com_sv_running->current.enabled )
			{
				SV_PacketEvent( evFrom, &buf );
			}
			else
			{
				CL_PacketEvent( evFrom, &buf, ev.evTime );
			}
			break;
#endif

		default:
			Com_Error( ERR_FATAL, "\x15" "Com_EventLoop: bad event type %i", ev.evType );
			break;
		}
	}
#endif
}

int Debug_EventLoop( void )
{
	sysEvent_t	ev;
	int			processed;

	processed = 0;

	while ( 1 )
	{
		ev = Com_GetEvent();

		switch ( ev.evType )
		{
#ifdef DEDICATED
		default:
			Com_Error( ERR_FATAL, "\x15" "Com_EventLoop: bad event type %i", ev.evType );
			break;

#endif
		case SE_NONE:
			return processed;

#ifdef DEDICATED
		case SE_CONSOLE:
			Cbuf_AddText( (char *)ev.evPtr );
			Z_Free( ev.evPtr );
#else
		case SE_KEY:
			CL_KeyEvent( ev.evValue, ev.evValue2, ev.evTime );
			break;

		case SE_CHAR:
			CL_CharEvent( ev.evValue );
			break;

		case SE_MOUSE:
			break;

		case SE_CONSOLE:
			Cbuf_AddText( (char *)ev.evPtr );
			free( ev.evPtr );
#endif
			Cbuf_AddText( "\n" );
			break;

#ifndef COD2SP
		case SE_PACKET:
#endif
#ifdef DEDICATED
			Z_Free( ev.evPtr );
#else
#ifndef COD2SP
			free( ev.evPtr );
			break;

#endif
		default:
			Com_Error( ERR_FATAL, "\x15" "Com_EventLoop: bad event type %i", ev.evType );
#endif
			break;
		}

		processed = 1;
	}
}

int Com_Milliseconds( void )
{
	sysEvent_t	ev;

	// get events and push them until we get a null event with the current time
	do
	{
		ev = Sys_GetEvent();
		if ( ev.evType != SE_NONE )
		{
			Com_PushEvent( &ev );
		}
	}
	while ( ev.evType != SE_NONE );

	return ev.evTime;
}

void Com_PumpMessageLoop()
{
	sysEvent_t ev;

	while ( 1 )
	{
		ev = Sys_GetEvent();
		if ( ev.evType == SE_NONE )
		{
			break;
		}
		Com_PushEvent(&ev);
	}
}

/*
=============
Com_Error_f

Just throw a fatal error to
test error shutdown procedures
=============
*/
static void Com_Error_f( void )
{
	if ( Cmd_Argc() > 1 )
	{
		Com_Error( ERR_DROP, "\x15" "Testing drop error" );
	}
	else
	{
		Com_Error( ERR_FATAL, "\x15" "Testing fatal error" );
	}
}

/*
=============
Com_Freeze_f

Just freeze in place for a given number of seconds to test
error recovery
=============
*/
static void Com_Freeze_f( void )
{
	float	s;
	int		start, now;

	if ( Cmd_Argc() != 2 )
	{
		Com_Printf( "freeze <seconds>\n" );
		return;
	}

	s = atof( Cmd_Argv(1) );

	start = Com_Milliseconds();

	while ( 1 )
	{
		now = Com_Milliseconds();
		if ( ( now - start ) * 0.001 > s )
		{
			break;
		}
	}
}

/*
=================
Com_Crash_f

A way to force a bus error for development reasons
=================
*/
static void Com_Crash_f( void )
{
	* ( int * ) 0 = 0x12345678;
}

#ifndef DEDICATED
#ifndef COD2SP
// original name unknown
static void Com_ClearCDKey( void )
{
	strcpy( cl_cdkey, "                " );
}

/*
=================
Com_ReadCDKey
=================
*/
void Com_ReadCDKey( void )
{
	HKEY hKey;
	DWORD size;
	DWORD type;
	char buffer[21];

	if ( RegOpenKeyA( HKEY_LOCAL_MACHINE, CDKEY_REGISTRY_PATH, &hKey ) != ERROR_SUCCESS )
	{
		strcpy( cl_cdkey, "                " );
		return;
	}

	type = REG_SZ;
	size = sizeof( buffer );
	if ( RegQueryValueExA( hKey, "codkey", NULL, &type, (LPBYTE)buffer, &size ) != ERROR_SUCCESS )
	{
		RegCloseKey( hKey );
		strcpy( cl_cdkey, "                " );
		return;
	}

	RegCloseKey( hKey );
	if ( size == sizeof( buffer ) )
	{
		memcpy( cl_cdkey, buffer, 16 );
		cl_cdkey[16] = 0;
		memcpy( cl_cdkeychecksum, buffer + 16, 4 );
		cl_cdkeychecksum[4] = 0;
		if ( CL_CDKeyValidate( cl_cdkey, cl_cdkeychecksum ) )
			return;
	}
	Com_ClearCDKey();
}

void Com_WriteCDKey( void )
{
	HKEY hKey;
	char buffer[21];

	if ( !CL_CDKeyValidate( cl_cdkey, cl_cdkeychecksum ) )
	{
		strcpy( cl_cdkey, "                " );
		return;
	}

	if ( RegCreateKeyA( HKEY_LOCAL_MACHINE, CDKEY_REGISTRY_PATH, &hKey ) != ERROR_SUCCESS )
		return;

	memcpy( buffer, cl_cdkey, 16 );
	memcpy( buffer + 16, cl_cdkeychecksum, 4 );
	buffer[20] = 0;

	RegSetValueExA( hKey, "codkey", 0, REG_SZ, (const BYTE *)buffer, sizeof( buffer ) );
	RegCloseKey( hKey );
}
#endif

int Com_ConfigureChecksum( const char *buffer, int size )
{
	int checksum;
	int i;

	checksum = 0;
	for ( i = 0; i < size; i++ )
		checksum = checksum * 0x7a69 + buffer[i];

	return ( checksum & 0xfffffff ) + 1;
}

static bool Com_HasConfigureFileChanged( void )
{
	void *csv;
	int filesize;
	int checksum;

	filesize = FS_ReadFile( CONFIGURE_FILE, &csv );
	if ( filesize < 0 )
		Com_Error( ERR_FATAL, "EXE_ERR_NOT_FOUND" "\x15" CONFIGURE_FILE );

	checksum = Com_ConfigureChecksum( (const char *)csv, filesize );
	FS_FreeFile( csv );

	return Sys_HasConfigureChecksumChanged( checksum );
}

static int Com_GpuStringCompare( const char *wild, const char *s )
{
	char charWild;
	char charRef;
	int delta;

	do
	{
		charWild = *wild++;
		if ( charWild == '*' )
		{
			if ( !*wild )
				return 0;
			if ( *s && !Com_GpuStringCompare( wild - 1, s + 1 ) )
				return 0;
		}
		else if ( charWild == ' ' )
		{
			if ( *s && !isdigit( *s ) && !Com_GpuStringCompare( wild - 1, s + 1 ) )
				return 0;
		}
		else
		{
			charRef = *s++;
			if ( charWild != charRef && charWild != '?' )
			{
				delta = tolower( charWild ) - tolower( charRef );
				if ( delta )
					return delta >= 0 ? 1 : -1;
			}
		}
	} while ( charWild );
	return 0;
}

static bool Com_DoesGpuStringMatch( const char *find, const char *gpuDescription )
{
	char wildcard[0x400];
	int len;
	const char *p;

	wildcard[0] = '*';
	len = 1;

	if ( *find )
	{
		for ( p = find; *p; p++ )
		{
			if ( isspace(*p) )
			{
				if ( wildcard[len - 1] == ' ' )
					continue;

				wildcard[len] = ' ';
			}
			else
			{
				wildcard[len] = *p;
			}

			len++;

			if ( len == 0x3ff )
				Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": \"find\" string is too long\n" );
		}
	}

	if ( wildcard[len - 1] != '*' )
		wildcard[len++] = '*';

	wildcard[len] = 0;

	return Com_GpuStringCompare( wildcard, gpuDescription ) == 0;
}

static int Com_GetConfigureDvarNames( const char **text, char *dvarNames )
{
	int dvarCount = 0;

	for ( ;; )
	{
		const char *token = Com_ParseOnLine( text );

		if ( !*text )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": unexpected end-of-file" );
		if ( !*token )
			return dvarCount;

		if ( strlen( token ) > 0x1f )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": dvar name \"%s\" longer than %i\n", token, 0x1f );
		if ( dvarCount >= 0x40 )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": more than %i dvars\n", 0x40 );

		I_strncpyz( dvarNames + dvarCount * 0x20, token, 0x20 );
		dvarCount++;
	}
}

static void Com_GetConfigureDvarValues( int dvarCount, const char **text, char *dvarValues )
{
	int dvarIndex;

	for ( dvarIndex = 0; dvarIndex < dvarCount; dvarIndex++ )
	{
		const char *token = Com_ParseOnLine( text );

		if ( !*text )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": unexpected end-of-file" );
		if ( !*token )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": missing entry in dvar value column %i\n", dvarIndex );
		if ( strlen( token ) > 0x1f )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": entry '%s' in dvar value column %i is longer than %i\n", token, dvarIndex, 0x1f );

		if ( dvarValues )
			I_strncpyz( &dvarValues[0x20 * dvarIndex], token, 0x20 );
	}

	{
		const char *token = Com_ParseOnLine( text );
		if ( *token )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": extra dvar value column(s): value = %s\n", token );
	}
}

static void Com_SetConfigureDvars( int dvarCount, const char *dvarNames, const char *dvarValues )
{
	int dvarIndex;

	for ( dvarIndex = 0; dvarIndex < dvarCount; dvarIndex++ )
	{
		const char *name = dvarNames + dvarIndex * 0x20;
		const char *value = dvarValues + dvarIndex * 0x20;

		Dvar_SetFromStringByNameFromSource( name, value, DVAR_SOURCE_EXTERNAL );

		Dvar_AddFlags( Dvar_FindVar( name ), DVAR_ARCHIVE );
	}
}

static bool Com_SetRecommendedCpu( const SysInfo *info, const char **text )
{
	char dvarNames[0x40 * 0x20];
	char dvarValues[0x40 * 0x20];
	SysInfo row;
	SysInfo best;
	int dvarCount;
	bool foundCpuMatch;
	bool isBest;
	const char *token;

	best.cpuGHz = -1.0;
	dvarCount = 0;
	best.sysMB = 0;
	foundCpuMatch = false;

	for ( ;; )
	{
		token = Com_Parse( text );
		if ( !text )
			break;

		if ( !*token || *token == '#' )
		{
			Com_SkipRestOfLine( text );
			continue;
		}

		if ( !stricmp( token, "gpu" ) )
		{
			Com_UngetToken();
			break;
		}

		if ( !dvarCount )
		{
			if ( stricmp( token, "cpu ghz" ) )
				Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": \"cpu ghz\" should be the first column\n" );
			token = Com_ParseOnLine( text );
			if ( stricmp( token, "sys mb" ) )
				Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": \"sys mb\" should be the second column\n" );
			dvarCount = Com_GetConfigureDvarNames( text, dvarNames );
			continue;
		}

		row.cpuGHz = atof( token );
		if ( row.cpuGHz < 0.0 )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": cpu ghz %g not allowed to be less than 0\n", row.cpuGHz );

		row.sysMB = atoi( Com_ParseOnLine( text ) );
		if ( row.sysMB < 0x80 )
			Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": sys mb %i not allowed to be less than 128\n", row.sysMB );

		isBest = false;
		if ( info->cpuGHz >= row.cpuGHz && info->sysMB >= row.sysMB )
		{
			if ( best.cpuGHz < row.cpuGHz || ( best.cpuGHz == row.cpuGHz && best.sysMB < row.sysMB ) )
			{
				isBest = true;
				best = row;
				foundCpuMatch = true;
			}
		}
		Com_GetConfigureDvarValues( dvarCount, text, isBest ? dvarValues : NULL );
	}

	if ( !foundCpuMatch )
		return false;

	Com_Printf( CONFIGURE_FILE ": using CPU configuration %.0f GHz %i MB\n", best.cpuGHz, best.sysMB );

#ifdef COD2SP
	Cbuf_AddText( "exec configure.cfg" );
#else
	Cbuf_AddText( "exec configure_mp.cfg" );
#endif
	Cbuf_Execute();
	Com_SetConfigureDvars( dvarCount, dvarNames, dvarValues );

	return true;
}

static bool Com_SetRecommendedGpu( const char **text, const SysInfo *info )
{
	char dvarNames[0x40 * 0x20];
	char dvarValues[0x40 * 0x20];
	int dvarCount;
	bool foundGpuMatch;
	const char *token;

	token = Com_Parse( text );
	if ( stricmp( token, "gpu" ) )
	{
		Com_UngetToken();
		return false;
	}

	dvarCount = Com_GetConfigureDvarNames( text, dvarNames );
	foundGpuMatch = false;

	for ( ;; )
	{
		token = Com_Parse( text );
		if ( !*text )
			break;

		if ( !*token || *token == '#' )
		{
			Com_SkipRestOfLine( text );
			continue;
		}

		if ( !foundGpuMatch && Com_DoesGpuStringMatch( token, info->gpuDescription ) )
		{
			Com_Printf( CONFIGURE_FILE ": using GPU configuration \"%s\"\n", token );
			Com_GetConfigureDvarValues( dvarCount, text, dvarValues );
			Com_SetConfigureDvars( dvarCount, dvarNames, dvarValues );
			foundGpuMatch = true;
		}
		else
		{
			Com_GetConfigureDvarValues( dvarCount, text, NULL );
		}
	}

	return foundGpuMatch;
}

void Com_SetRecommended( qboolean restart )
{
	SysInfo info;
	void *csv;
	int filesize;
	const char *text;
	int checksum;

	Com_Printf( "========= autoconfigure\n" );

	Sys_GetInfo( &info );
	info.cpuGHz *= 1.02;
	if ( info.sysMB >= 0x80 )
		info.sysMB += 8;
	else
		info.sysMB = 0x80;

	filesize = FS_ReadFile( CONFIGURE_FILE, &csv );
	if ( filesize < 0 )
		Com_Error( ERR_FATAL, "EXE_ERR_NOT_FOUND" "\x15" CONFIGURE_FILE );

	text = (const char *)csv;
	Com_BeginParseSession( CONFIGURE_FILE );
	Com_SetCSV( qtrue );

	if ( !Com_SetRecommendedCpu( &info, &text ) )
	{
		Sys_GetInfo( &info );
		Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": " "\x14" "EXE_ERR_COULDNT_CONFIGURE" "\x15" " %.0f GHz %i MB\n", info.cpuGHz, info.sysMB );
	}

	if ( !Com_SetRecommendedGpu( &text, &info ) )
		Com_Error( ERR_FATAL, "\x15" CONFIGURE_FILE ": " "\x14" "EXE_ERR_COULDNT_CONFIGURE" "\x15" " \"%s\"\n", info.gpuDescription );

	Com_EndParseSession();

	checksum = Com_ConfigureChecksum( (const char *)csv, filesize );
	FS_FreeFile( csv );
	Sys_ArchiveInfo( checksum );

	if ( restart && Dvar_AnyLatchedValues() )
		Cbuf_AddText( "snd_restart\n" );
}

void Com_CheckSetRecommended( void )
{
	if ( !com_recommendedSet->current.enabled || Com_HasConfigureFileChanged() )
	{
		Com_SetRecommended( qfalse );
		Dvar_SetBool( com_recommendedSet, qtrue );
	}

	if ( Sys_HasInfoChanged() )
		Com_SetRecommended( qfalse );
}
#endif

void Com_SetScriptSettings( void )
{
	int developer;
	int developerLevel;

	developer = com_developer->current.integer || com_logfile->current.integer;
	developerLevel = com_developer->current.integer;
	Scr_Settings(developer, com_developer_script->current.enabled, developerLevel);
}

void COM_PlayIntroMovies()
{
#ifndef COD2SP
	if ( com_dedicated->current.integer )
		return;
#endif

	Cbuf_AddText("unskippablecinematic legal\n");

	if ( !com_introPlayed->current.enabled )
		Dvar_SetString(nextmap, "cinematic atvi; set nextmap \"cinematic IW_logo; set nextmap cinematic cod_intro\"");

#ifndef COD2SP
	Dvar_SetBool(com_introPlayed, true);
#endif
}

void Com_InitDvars()
{
#ifdef DEDICATED
	com_dedicated = Dvar_RegisterInt("dedicated", 2, 0, 2, DVAR_ROM | DVAR_SYS_EXE);
#else
#ifndef COD2SP
	com_dedicated = Dvar_RegisterInt("dedicated", 0, 0, 2, DVAR_LATCH | DVAR_SYS_EXE);

	if ( com_dedicated->current.integer )
	{
		Dvar_RegisterInt("dedicated", 0, 0, 2, DVAR_ROM | DVAR_SYS_EXE);
	}
#endif

#endif
#ifdef COD2SP
	com_maxfps = Dvar_RegisterInt("com_maxfps", 0, 0, 1000, DVAR_ARCHIVE | DVAR_SYS_EXE);
#else
	com_maxfps = Dvar_RegisterInt("com_maxfps", 85, 0, 1000, DVAR_ARCHIVE | DVAR_SYS_EXE);
#endif
	com_developer = Dvar_RegisterInt("developer", 0, 0, 2, DVAR_SYS_EXE);
	com_developer_script = Dvar_RegisterBool("developer_script", false, DVAR_SYS_EXE);
	com_logfile = Dvar_RegisterInt("logfile", 0, 0, 2, DVAR_SYS_EXE);
#ifndef DEDICATED
	com_statmon = Dvar_RegisterBool("com_statmon", false, DVAR_SYS_EXE);
#endif
	com_timescale = Dvar_RegisterFloat("timescale", 1.0, 0.001, 1000.0, DVAR_SYSTEMINFO | DVAR_CHEAT | DVAR_SYS_EXE);
	com_fixedtime = Dvar_RegisterInt("fixedtime", 0, 0, 1000, DVAR_CHEAT | DVAR_SYS_EXE);
	com_viewlog = Dvar_RegisterInt("viewlog", 0, 0, 2, DVAR_CHEAT | DVAR_SYS_EXE);
#ifdef COD2SP
	cl_paused = Dvar_RegisterInt("cl_paused", 0, 0, 2, DVAR_SYS_EXE);
#else
	sv_paused = Dvar_RegisterInt("sv_paused", 0, 0, 2, DVAR_ROM | DVAR_SYS_EXE);
	cl_paused = Dvar_RegisterInt("cl_paused", 0, 0, 2, DVAR_ROM | DVAR_SYS_EXE);
#endif
	com_sv_running = Dvar_RegisterBool("sv_running", false, DVAR_ROM | DVAR_SYS_EXE);

	legacyHacks->cl_running = 0;

	com_introPlayed = Dvar_RegisterBool("com_introPlayed", false, DVAR_ARCHIVE | DVAR_SYS_EXE);
	com_animCheck = Dvar_RegisterBool("com_animCheck", false, DVAR_SYS_EXE);

#ifndef COD2SP
	if ( com_dedicated->current.integer )
	{
		if ( !com_viewlog->current.integer )
			Dvar_SetInt(com_viewlog, 1);
	}
#endif
}

void Com_RunAutoExec()
{
	Dvar_SetInAutoExec(qtrue);
	Cbuf_Execute();
	Dvar_SetInAutoExec(qfalse);
}

extern const char *default_config;
void Com_ExecStartupConfigs( const char *configFile )
{
	Cbuf_AddText(va("exec %s\n", default_config));
	Cbuf_AddText("exec language.cfg\n");

	if ( configFile )
	{
		Cbuf_AddText(va("exec %s\n", configFile));
	}

	Cbuf_Execute();

	Com_RunAutoExec();

	if ( Com_SafeMode() )
	{
#ifdef COD2SP
		Cbuf_AddText("exec safemode.cfg\n");
#else
#ifdef DEDICATED
		Cbuf_AddText("exec safemode_mp_server.cfg\n");
#else
		Cbuf_AddText("exec safemode_mp.cfg\n");
#endif
#endif
	}

	Cbuf_Execute();
}

void Com_StartupConfigs( void )
#ifdef DEDICATED
{
	Com_ExecStartupConfigs(CONFIG_NAME);
}
#else
{
	Com_InitPlayerProfiles();
}

extern "C" {
__declspec(dllimport) void *__stdcall GetCurrentProcess( void );
__declspec(dllimport) int __stdcall GetProcessAffinityMask( void *, unsigned long *, unsigned long * );
}

static bool Com_HasMultipleCores( void )
{
	unsigned long procMask, sysMask;

	if ( !GetProcessAffinityMask( GetCurrentProcess(), &procMask, &sysMask ) )
		return false;
	return ( procMask & ( procMask - 1 ) ) != 0;
}
#endif

static void Com_Init_Try_Block_Function( char *commandLine )
{
	char *src;
	int i;

	Com_Printf("%s %s build %s %s\n", GAME_STRING,PRODUCT_VERSION,CPUSTRING, BUILD_DATE);
	Com_InitPushEvent();
	Com_ParseCommandLine(commandLine);
	Swap_Init();
	Cbuf_Init();
	Cmd_Init();
	Com_StartupVariable(0);
	Com_StartupVariable("developer");
#ifndef DEDICATED
	CL_InitKeyCommands();
#endif
	FS_InitFilesystem();
	Com_InitDvars();

	for ( i = 0; i <= 0; ++i )
	{
		CL_SwitchToLocalClient( i );
		Com_StartupConfigs();
	}

	CL_SwitchToLocalClient( 0 );
	Cbuf_Execute();
#ifdef DEDICATED
	Com_SyncThreads();
	Com_StartupVariable(0);
#else
	com_recommendedSet = Dvar_RegisterBool("com_recommendedSet", false, DVAR_ARCHIVE | DVAR_SYS_EXE);
	Com_CheckSetRecommended();
	_controlfp( _PC_24, _MCW_PC );
	_controlfp( _MCW_EM, _MCW_EM );
	Com_StartupVariable(0);
	SEH_UpdateLanguageInfo();

#ifndef COD2SP
	if ( com_dedicated->current.integer )
	{
		Sys_HideSplashWindow();
		Sys_ShowConsole( 1, qtrue );
		Sys_NormalExit();
	}
#endif

#endif
	Com_InitHunkMemory();
	dvar_modifiedFlags &= ~DVAR_ARCHIVE;
	com_codeTimeScale = 1.0;
	if ( com_developer->current.integer )
	{
		Cmd_AddCommand("error", Com_Error_f);
		Cmd_AddCommand("crash", Com_Crash_f);
		Cmd_AddCommand("freeze", Com_Freeze_f);
	}
	Cmd_AddCommand("quit", Com_Quit_f);
	Cmd_AddCommand("writeconfig", Com_WriteConfig_f);
	Cmd_AddCommand("writedefaults", Com_WriteDefaults_f);
	src = va("%s %s build %s %s", GAME_STRING,PRODUCT_VERSION,getBuildNumber(),CPUSTRING);
	version = Dvar_RegisterString("version", "", DVAR_ROM | DVAR_SYS_EXE);
	Dvar_SetString(version, src);
	shortversion = Dvar_RegisterString("shortversion", PRODUCT_VERSION, DVAR_SERVERINFO | DVAR_ROM | DVAR_SYS_EXE);
	FxMem_Init();
	Sys_Init();
#ifndef COD2SP
	Netchan_Init(Com_Milliseconds() & 0xffff);
#endif
	Scr_Init();
	Com_SetScriptSettings();
	XAnimInit();
	DObjInit();
	SV_Init();
	NET_Init();
#ifdef DEDICATED
	com_frameTime  = Com_Milliseconds();
	Com_AddStartupCommands();
#else
#ifndef COD2SP
	Dvar_ClearModified( com_dedicated );
#endif

#ifdef COD2SP
	CL_InitOnceForAllClients();

	for ( i = 0; i <= 0; ++i )
		CL_Init( i );

	Sys_ShowConsole( com_viewlog->current.integer, qfalse );
#else
	if ( !com_dedicated->current.integer )
	{
		CL_InitOnceForAllClients();
		CL_Init();
		Sys_ShowConsole( com_viewlog->current.integer, qfalse );
	}
#endif

	com_frameTime = Com_Milliseconds();
	Com_AddStartupCommands();

#ifdef COD2SP
	const dvar_t *smpAllowed = Dvar_RegisterBool( "r_smp_backend_allowed", Com_HasMultipleCores(), DVAR_INIT | DVAR_SYS_EXE );
	if ( smpAllowed->current.enabled )
		re.InitThreads();
	cls.rendererStarted = qtrue;
	CL_InitRenderer();
	cls.soundStarted = qtrue;
	SND_Init();
#else
	if ( !com_dedicated->current.integer )
	{
		const dvar_t *smpAllowed = Dvar_RegisterBool( "r_smp_backend_allowed", Com_HasMultipleCores(), DVAR_INIT | DVAR_SYS_EXE );
		if ( smpAllowed->current.enabled )
			re.smpSlot24();
		cls.rendererStarted = qtrue;
		CL_InitRenderer();
		cls.soundStarted = qtrue;
		SND_Init();
	}

#endif
	Sys_LoadingKeepAlive();
#ifdef COD2SP
	Sys_ShowConsole( com_viewlog->current.integer, qfalse );
#else

	if ( !com_dedicated->current.integer )
		Sys_ShowConsole( com_viewlog->current.integer, qfalse );
#endif

#endif
	COM_PlayIntroMovies();
	com_fullyInitialized = 1;
	Com_Printf("--- Common Initialization Complete ---\n");
	Cbuf_Execute();

	if ( !com_sv_running->current.enabled )
	{
#ifdef DEDICATED
		Com_StartHunkUsers();
#else
#ifdef COD2SP
		UI_SetMap("");
#else
		UI_SetMap("", "");
#endif
		CL_StartHunkUsers();
#endif
	}
}

/*
=================
Com_Init
=================
*/
void Com_Init( char* commandLine )
{
	if ( !setjmp(*(jmp_buf*)Sys_GetValue(THREAD_VALUE_COM_ERROR)) )
	{
		Com_Init_Try_Block_Function(commandLine);
	}
	else
	{
		Sys_Error(va("Error during initialization:\n%s\n", com_errorMessage));
	}
}

void Com_WriteConfigToFile( const char *filename )
{
	fileHandle_t f = FS_FOpenFileWrite(filename);

	if ( !f )
	{
		Com_Printf("Couldn't write %s.\n", filename);
		return;
	}

	FS_Printf(f, "// generated by Call of Duty, do not modify\n");
#ifndef DEDICATED
	FS_Printf(f, "unbindall\n");
	Key_WriteBindings(f);
#endif
	Dvar_WriteVariables(f);
	FS_FCloseFile(f);
}

void Com_WriteDefaultsToFile( const char *filename )
{
	fileHandle_t f;

	f = FS_FOpenFileWrite(filename);

	if ( !f )
	{
		Com_Printf("Couldn't write %s.\n", filename);
		return;
	}

	FS_Printf(f, "// generated by Call of Duty, do not modify\n");
	Dvar_WriteDefaults(f);
	FS_FCloseFile(f);
}

/*
===============
Com_WriteConfiguration

Writes key bindings and archived cvars to config file if modified
===============
*/
void Com_WriteConfiguration( void )
{
	char filename[MAX_QPATH];

	// if we are quiting without fully initializing, make sure
	// we don't write out anything
	if ( !com_fullyInitialized )
		return;

	if ( !(dvar_modifiedFlags & DVAR_ARCHIVE ) )
		return;

	dvar_modifiedFlags &= ~DVAR_ARCHIVE;
#ifdef DEDICATED
	I_strncpyz(filename, CONFIG_NAME, sizeof(filename));
#else

	if ( !com_playerProfile->current.string[0] )
		return;

#ifdef COD2SP
	Com_BuildPlayerProfilePath(filename, sizeof(filename), "config.cfg");
#else
	Com_BuildPlayerProfilePath(filename, sizeof(filename), "config_mp.cfg");
#endif
#endif
	Com_WriteConfigToFile( filename );
}

static void Com_WriteConfig_f( void )
{
	char filename[MAX_QPATH];

	if ( Cmd_Argc() != 2 )
	{
		Com_Printf("Usage: writeconfig <filename>\n");
		return;
	}

	I_strncpyz(filename, Cmd_Argv(1), sizeof(filename));

	Com_DefaultExtension(filename, sizeof(filename), ".cfg");
	Com_Printf("Writing %s.\n", filename);
	Com_WriteConfigToFile(filename);
}

static void Com_WriteDefaults_f( void )
{
	char filename[MAX_QPATH];

	if ( Cmd_Argc() != 2 )
	{
		Com_Printf("Usage: writedefaults <filename>\n");
		return;
	}

	I_strncpyz(filename, Cmd_Argv(1), sizeof(filename));

	Com_DefaultExtension(filename, sizeof(filename), ".cfg");
	Com_Printf("Writing %s.\n", filename);
	Com_WriteDefaultsToFile(filename);
}

float Com_GetTimescaleForSnd()
{
	if ( com_fixedtime->current.integer )
		return (float)com_fixedtime->current.integer;

	return com_timescale->current.value;
}

/*
================
Com_ModifyMsec
================
*/
int Com_ModifyMsec( int msec )
{
	int clampTime;
	bool useTimescale;
	int originalMsec;

	originalMsec = msec;

	//
	// modify time for debugging values
	//
	if ( com_fixedtime->current.integer )
	{
		msec = com_fixedtime->current.integer;
		useTimescale = true;
	}
	else if ( com_timescale->current.value != 1.0f || com_codeTimeScale != 1.0f )
	{
		msec = I_fround( msec * com_timescale->current.value * com_codeTimeScale );
		useTimescale = true;
	}
	else
	{
		useTimescale = false;
	}

	// don't let it scale below 1 msec
	if ( msec < 1 )
		msec = 1;

#ifdef COD2SP
	if ( !com_sv_running->current.enabled )
#else
	if ( com_dedicated->current.integer )
	{
		// dedicated servers don't want to clamp for a much longer
		// period, because it would mess up all the client's views
		// of time.
		if ( msec > 500 && msec < 500000 )
		{
			Com_Printf("Hitch warning: %i msec frame time\n", msec);
		}
		clampTime = 5000;
	}
	else if ( !com_sv_running->current.enabled )
#endif
	{
		// for local single player gaming
		// we may want to clamp the time to prevent players from
		// flying off edges when something hitches.
		clampTime = 5000;
	}
	else
	{
		// clients of remote servers do not want to clamp time, because
		// it would skew their view of the server's time temporarily
		clampTime = 200;
	}

	if ( msec > clampTime )
		msec = clampTime;

	com_timescaleValue = useTimescale && originalMsec ? (float)msec / (float)originalMsec : 1.0f;

	return msec;
}

#ifndef COD2SP
void Com_DedicatedModified()
#endif
#ifdef DEDICATED
{
	if ( !com_viewlog->modified )
		return;

	if ( !com_dedicated->current.integer )
		Sys_ShowConsole( com_viewlog->current.integer, qfalse );

	Dvar_ClearModified( com_viewlog );
}
#else
#ifndef COD2SP
{
	if ( com_dedicated->flags & DVAR_ROM )
		return;

	if ( com_dedicated->latched.integer == com_dedicated->current.integer )
		return;

	com_dedicated = Dvar_RegisterInt("dedicated", 0, 0, 2, DVAR_LATCH | DVAR_SYS_EXE);

	if ( com_dedicated->current.integer )
		Dvar_RegisterInt("dedicated", 0, 0, 2, DVAR_ROM | DVAR_SYS_EXE);

	Dvar_ClearModified( com_dedicated );
	CL_Shutdown();
	Sys_ShowConsole( 1, qtrue );
	Sys_NormalExit();
	SV_AddDedicatedCommands();
}
#endif

static void Com_Statmon()
{
	static int timeClientFrame;
	int prevTime;
	int frameTime;

	if ( !com_statmon->current.enabled )
		return;

	if ( com_fileAccessed )
	{
		StatMon_Warning(1, 3000, "gfx/2d/warning@file.jpg");
		com_fileAccessed = 0;
	}

	prevTime = timeClientFrame;
	frameTime = Sys_Milliseconds();
	timeClientFrame = frameTime;

	if ( com_statmon->current.enabled && frameTime - prevTime > 33 && prevTime )
		StatMon_Warning(0, 3000, "gfx/2d/warning@fps.jpg");
}

static void Com_ViewLogModified()
{
	if ( !com_viewlog->modified )
		return;

#ifdef COD2SP
	Sys_ShowConsole( com_viewlog->current.integer, qfalse );
#else
	if ( !com_dedicated->current.integer )
		Sys_ShowConsole( com_viewlog->current.integer, qfalse );

#endif
	Dvar_ClearModified( com_viewlog );
}
#endif

static void Com_Frame_Try_Block_Function()
{
#ifdef COD2SP
	int msec, minMsec;
#else

	int msec, minMsec, unusedMsec;
#endif

	Com_WriteConfiguration();
#ifdef DEDICATED
	Com_DedicatedModified();
#else
	Com_ViewLogModified();
#endif
#ifdef COD2SP
	CL_CheckStartPlayingDemo();
#endif
	SetAnimCheck(com_animCheck->current.enabled);

	// we may want to spin here if things are going too fast
	minMsec = 1;
#ifdef COD2SP
	if ( com_maxfps->current.integer > 0 )
#else
	if ( com_maxfps->current.integer > 0 && !com_dedicated->current.integer )
#endif
	{
		minMsec = 1000 / com_maxfps->current.integer;
		if ( !minMsec )
			minMsec = 1;
	}

retry:
	com_frameTime = Com_EventLoop();

	if ( com_lastFrameTime > com_frameTime )
		com_lastFrameTime = com_frameTime;

	msec = com_frameTime - com_lastFrameTime;

	if ( msec >= minMsec )
		goto done;

	NET_Sleep(0);
	goto retry;

done:
	Cbuf_Execute();
	com_lastFrameTime = com_frameTime;
	msec = Com_ModifyMsec( msec );
	CL_SwitchToLocalClient( 0 );
	SV_Frame( msec );
#ifdef DEDICATED
}

#else
#ifndef COD2SP
	Com_DedicatedModified();

	if ( com_dedicated->current.integer )
		return;
#endif

	CL_RunOncePerClientFrame( msec );
	Com_EventLoop();
	Cbuf_Execute();
	SND_UpdateLoopingSounds();
	SND_Update();
#ifdef COD2SP
	CL_Frame( msec );
#else
	CL_Frame();
#endif
	SCR_UpdateScreen();
	SCR_RunCinematic();
	Com_Statmon();
}

// original name unknown


void Com_StartHunkUsersNoMap( void )
{
#ifdef COD2SP
	UI_SetMap("");
#else
	UI_SetMap("", "");
#endif
	CL_StartHunkUsers();
}
#endif

void Com_StartHunkUsers( void )
{
#ifndef DEDICATED
	if ( !__sigsetjmp(*(jmp_buf*)Sys_GetValue(THREAD_VALUE_COM_ERROR), 0) )
	{
#ifdef COD2SP
		Com_StartHunkUsersNoMap();
#else
		UI_SetMap("", "");
		CL_StartHunkUsers();
#endif
		IN_Frame();
		Com_EventLoop();

#ifdef COD2SP
		UI_SetActiveMenu(1);
#else
		if ( com_dedicated && !com_dedicated->current.integer )
			UI_SetActiveMenu(1);
#endif
	}
	else
	{
		Sys_Error( "Error during initialization" );
	}
#endif
}

void Com_ResetFrametime()
{
	com_lastFrameTime = Sys_MilliSeconds();
}

void Com_CheckSyncFrame( void )
{
}

void Com_Frame( void )
{
#ifdef DEDICATED
	Com_SyncThreads();

	if ( !setjmp(*(jmp_buf*)Sys_GetValue(THREAD_VALUE_COM_ERROR)) )
#else
	_controlfp( _PC_24, _MCW_PC );
	_controlfp( _MCW_EM, _MCW_EM );

	if ( !__sigsetjmp(*(jmp_buf*)Sys_GetValue(THREAD_VALUE_COM_ERROR), 0) )
#endif
	{
		Com_Frame_Try_Block_Function();
		com_frameNumber++;
	}

	Sys_EnterCriticalSection( 2 );

	if ( !com_errorEntered )
#ifdef DEDICATED
	{
		Sys_LeaveCriticalSection( 2 );
		return;
	}

	Com_ErrorCleanup();
	Sys_LeaveCriticalSection( 2 );
#else
	{
		Sys_LeaveCriticalSection( 2 );
	}
	else
	{
		Com_ErrorCleanup();
		Sys_LeaveCriticalSection( 2 );
		Com_StartHunkUsers();
	}
#endif
}

void Com_CloseLogfiles()
{
	if ( logfile )
	{
		FS_FCloseFile(logfile);
		logfile = 0;
	}
}

void Com_Close()
{
	Com_ShutdownDObj();
	DObjShutdown();
	XAnimShutdown();
	CM_Shutdown();
	SND_ShutdownChannels();
	Hunk_Clear();
	Scr_Shutdown();
}

void Field_Clear( field_t *edit )
{
	memset(edit->buffer, 0, sizeof(edit->buffer));
	edit->cursor = 0;
	edit->scroll = 0;
	edit->drawWidth = 256;
}

void Com_Restart()
{
#ifdef DEDICATED
	SV_ShutdownGameProgs();
#else
	CL_ShutdownHunkUsers();
	SV_ShutdownGameProgs();
	CIN_CloseAllVideos();
#endif
	Com_ShutdownDObj();
	DObjShutdown();
	XAnimShutdown();
	CM_Shutdown();
	SND_ShutdownChannels();
	Hunk_Clear();
	Scr_Init();
	Com_SetScriptSettings();
	com_fixedConsolePosition = 0;
	XAnimInit();
	DObjInit();
	Com_InitDObj();
}

void *MT_AllocAnimTree( int size )
{
	return MT_Alloc(size, 5);
}

XAnimTree_s *Com_XAnimCreateSmallTree( XAnim_s *anims )
{
	return XAnimCreateTree(anims, MT_AllocAnimTree);
}

void Com_XAnimFreeSmallTree( XAnimTree_s *animtree )
{
	XAnimFreeTree(animtree, MT_Free);
}

void Com_SetWeaponInfoMemory( int iSource )
{
	iWeaponInfoSource = iSource;
}

void Com_FreeWeaponInfoMemory( int iSource )
{
	if ( iSource != iWeaponInfoSource )
		return;

	iWeaponInfoSource = 0;
	BG_ShutdownWeaponDefFiles();
}

int Com_AddToString( const char *add, char *msg, int len, int maxlen, int mayAddQuotes )
{
	int addQuotes;
	int i;

	addQuotes = 0;

	if ( mayAddQuotes )
	{
		if ( !*add )
		{
			addQuotes = 1;
		}
		else
		{
			for ( i = 0; i < maxlen - len && add[i]; ++i )
			{
				if ( add[i] <= ' ' )
				{
					addQuotes = 1;
					break;
				}
			}
		}
	}

	if ( addQuotes && len < maxlen )
		msg[len++] = '"';

	for ( i = 0; len < maxlen && add[i]; ++i )
		msg[len++] = add[i];

	if ( addQuotes && len < maxlen )
		msg[len++] = '"';

	return len;
}

char Com_GetDecimalDelimiter( void )
{
#ifndef DEDICATED
	int lang;

	lang = loc_language->current.integer;
	if ( lang == 1 || lang == 2 || lang == 3 || lang == 4 || lang == 6 || lang == 7 || lang == 14 )
		return ',';
	else
#endif
		return '.';
}

void Com_LocalizedFloatToString( float f, char *buffer, unsigned int maxlen, unsigned int numDecimalPlaces )
{
	unsigned int charPos;
	char delimiter;

	snprintf(buffer, maxlen - 1, "%.*f", numDecimalPlaces, f);
	buffer[maxlen - 1] = 0;

	delimiter = Com_GetDecimalDelimiter();

	if ( delimiter != '.' )
	{
		for ( charPos = 0; charPos < maxlen; charPos++ )
		{
			if ( buffer[charPos] == '.' )
			{
				buffer[charPos] = delimiter;
				break;
			}
		}
	}
}

#ifndef DEDICATED
static void Com_SkipConfigureBlankLines( const char **text )
{
	while ( *text && **text && ( **text == '\r' || **text == '\n' ) )
		Com_SkipRestOfLine( text );
}
#ifndef COD2SP
// original names unknown
int comFill_50;
int com_unused36;
#endif
#endif
