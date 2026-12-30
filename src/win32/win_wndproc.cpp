#include "../qcommon/qcommon.h"
#ifdef COD2SP
#include "../client/client.h"
#endif
#include "win_local.h"

#define K_MWHEELDOWN 205
#define K_MWHEELUP 206

#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL 0x020A
#endif
#ifndef WM_XBUTTONDOWN
#define WM_XBUTTONDOWN 0x020B
#define WM_XBUTTONUP 0x020C
#define MK_XBUTTON1 0x0020
#define MK_XBUTTON2 0x0040
#endif

#ifdef COD2SP
extern clientConnection_t * const clc;
#define clc ( *clc )
#else
enum { CA_LOADING = 6 };
struct clientConnection_t
{
	int state;
};
struct clientStatic_t
{
	qboolean quit;
};
extern clientConnection_t clientConnections[1];
#define clc clientConnections[0]
#endif
extern clientStatic_t cls;

void Key_ClearStates( void );
extern "C" void Com_TouchMemory( void );
void SND_SetHWND( HWND hwnd );

static dvar_t *vid_xpos;
static dvar_t *vid_ypos;
dvar_t *r_fullscreen;
WinVars_t g_wv;
int winWndprocUnreferenced;
int wwP124;
static dvar_t *r_autopriority;

static UINT MSH_MOUSEWHEEL;

static byte virtualKeyConvert[0x92][2] =
{
	{ 0, 0 },
	{ 200, 200 },
	{ 201, 201 },
	{ 0, 0 },
	{ 202, 202 },
	{ 203, 203 },
	{ 204, 204 },
	{ 0, 0 },
	{ 127, 127 },
	{ 9, 9 },
	{ 0, 0 },
	{ 0, 0 },
	{ 186, 0 },
	{ 13, 191 },
	{ 0, 0 },
	{ 0, 0 },
	{ 160, 160 },
	{ 159, 159 },
	{ 158, 158 },
	{ 153, 153 },
	{ 151, 151 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 27, 27 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 32, 32 },
	{ 184, 164 },
	{ 190, 163 },
	{ 188, 166 },
	{ 182, 165 },
	{ 185, 156 },
	{ 183, 154 },
	{ 187, 157 },
	{ 189, 155 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 192, 161 },
	{ 193, 162 },
	{ 0, 0 },
	{ '0', '0' },
	{ '1', '1' },
	{ '2', '2' },
	{ '3', '3' },
	{ '4', '4' },
	{ '5', '5' },
	{ '6', '6' },
	{ '7', '7' },
	{ '8', '8' },
	{ '9', '9' },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 'a', 'A' },
	{ 'b', 'B' },
	{ 'c', 'C' },
	{ 'd', 'D' },
	{ 'e', 'E' },
	{ 'f', 'F' },
	{ 'g', 'G' },
	{ 'h', 'H' },
	{ 'i', 'I' },
	{ 'j', 'J' },
	{ 'k', 'K' },
	{ 'l', 'L' },
	{ 'm', 'M' },
	{ 'n', 'N' },
	{ 'o', 'O' },
	{ 'p', 'P' },
	{ 'q', 'Q' },
	{ 'r', 'R' },
	{ 's', 'S' },
	{ 't', 'T' },
	{ 'u', 'U' },
	{ 'v', 'V' },
	{ 'w', 'W' },
	{ 'x', 'X' },
	{ 'y', 'Y' },
	{ 'z', 'Z' },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 192, 192 },
	{ 188, 188 },
	{ 189, 189 },
	{ 190, 190 },
	{ 185, 185 },
	{ 186, 186 },
	{ 187, 187 },
	{ 182, 182 },
	{ 183, 183 },
	{ 184, 184 },
	{ 198, 198 },
	{ 196, 196 },
	{ 0, 0 },
	{ 195, 195 },
	{ 193, 193 },
	{ 194, 194 },
	{ 167, 167 },
	{ 168, 168 },
	{ 169, 169 },
	{ 170, 170 },
	{ 171, 171 },
	{ 172, 172 },
	{ 173, 173 },
	{ 174, 174 },
	{ 175, 175 },
	{ 176, 176 },
	{ 177, 177 },
	{ 178, 178 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 0, 0 },
	{ 197, 197 },
	{ 0, 0 },
};

static byte extendedVirtualKeyConvert[21][2] =
{
	{ 0xB5, 128 },
	{ 0xBF, 129 },
	{ 0xDF, 130 },
	{ 0xE0, 131 },
	{ 0xE1, 132 },
	{ 0xE4, 133 },
	{ 0xE5, 134 },
	{ 0xE6, 135 },
	{ 0xE7, 136 },
	{ 0xE8, 137 },
	{ 0xE9, 138 },
	{ 0xEC, 139 },
	{ 0xF1, 140 },
	{ 0xF2, 141 },
	{ 0xF3, 142 },
	{ 0xF6, 143 },
	{ 0xF8, 144 },
	{ 0xF9, 145 },
	{ 0xFA, 146 },
	{ 0xFC, 147 },
	{ 0, 0 },
};

static void VID_AppActivate( BOOL fActive, BOOL minimize );
static byte MapKey( int key, unsigned int wParam );
LONG WINAPI MainWndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam );

/*
==================
VID_AppActivate
==================
*/
static void VID_AppActivate( BOOL fActive, BOOL minimize )
{
	g_wv.isMinimized = minimize;

	Key_ClearStates();

	g_wv.activeApp = fActive && !g_wv.isMinimized;
	if ( g_wv.activeApp )
		Com_TouchMemory();

	IN_Activate( g_wv.activeApp );
}

static byte MapKey( int key, unsigned int wParam )
{
	unsigned int result;
	int i;

	if ( ( ( key >> 16 ) & 0xff ) == 0x29 )
		return '~';

	result = 0;
	if ( wParam > 0 && wParam <= 0x91 )
		result = virtualKeyConvert[wParam][( key >> 24 ) & 1];

	if ( !result )
	{
		result = MapVirtualKeyA( wParam, 2 ) & 0xff;
		if ( result > 0x7f )
		{
			for ( i = 0; extendedVirtualKeyConvert[i][0]; i++ )
			{
				if ( result == extendedVirtualKeyConvert[i][0] )
				{
					result = extendedVirtualKeyConvert[i][1];
					break;
				}
			}
		}
	}

	return result;
}

/*
====================
MainWndProc

main window procedure
====================
*/
LONG WINAPI MainWndProc( HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam )
{
	byte code;
	int buttons;
	RECT r;
	int style;
	HMONITOR monitor;
	MONITORINFO monitorInfo;

	SetThreadExecutionState( ES_DISPLAY_REQUIRED );

	if ( uMsg == MSH_MOUSEWHEEL )
	{
		if ( (int)wParam > 0 )
		{
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qtrue, 0, NULL );
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qfalse, 0, NULL );
		}
		else
		{
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qtrue, 0, NULL );
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qfalse, 0, NULL );
		}
		return DefWindowProcA( hWnd, uMsg, wParam, lParam );
	}

	switch ( uMsg )
	{
	case WM_MOUSEWHEEL:
		if ( (short)HIWORD( wParam ) > 0 )
		{
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qtrue, 0, NULL );
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELUP, qfalse, 0, NULL );
		}
		else
		{
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qtrue, 0, NULL );
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, K_MWHEELDOWN, qfalse, 0, NULL );
		}
		break;

	case WM_CREATE:
		g_wv.hWnd = hWnd;
		SND_SetHWND( hWnd );

		vid_xpos = Dvar_RegisterInt( "vid_xpos", 3, -4096, 4096, DVAR_ARCHIVE | DVAR_SYS_EXE );
		vid_ypos = Dvar_RegisterInt( "vid_ypos", 22, -4096, 4096, DVAR_ARCHIVE | DVAR_SYS_EXE );
		r_fullscreen = Dvar_RegisterBool( "r_fullscreen", true, DVAR_ARCHIVE | DVAR_LATCH | DVAR_SYS_EXE );
		r_autopriority = Dvar_RegisterBool( "r_autopriority", false, DVAR_ARCHIVE | DVAR_SYS_EXE );

		MSH_MOUSEWHEEL = RegisterWindowMessageA( "MSWHEEL_ROLLMSG" );
		break;

	case WM_POWERBROADCAST:
		if ( wParam == PBT_APMQUERYSUSPEND || wParam == PBT_APMQUERYSTANDBY )
			return BROADCAST_QUERY_DENY;
		break;

	case WM_MOUSEMOVE:
	case WM_LBUTTONDOWN:
	case WM_LBUTTONUP:
	case WM_RBUTTONDOWN:
	case WM_RBUTTONUP:
	case WM_MBUTTONDOWN:
	case WM_MBUTTONUP:
	case WM_XBUTTONDOWN:
	case WM_XBUTTONUP:
		buttons = 0;
		if ( wParam & MK_LBUTTON )
			buttons = 1;
		if ( wParam & MK_RBUTTON )
			buttons |= 2;
		if ( wParam & MK_MBUTTON )
			buttons |= 4;
		if ( wParam & MK_XBUTTON1 )
			buttons |= 8;
		if ( wParam & MK_XBUTTON2 )
			buttons |= 16;
		IN_MouseEvent( buttons );
		break;

	case WM_DESTROY:
		g_wv.hWnd = NULL;
		break;

	case WM_CLOSE:
		cls.quit = qtrue;
#ifdef COD2SP
		Cbuf_ExecuteText( EXEC_APPEND, "quit\n" );
#else
		Cbuf_AddText( "quit\n" );
#endif
		break;

	case WM_ACTIVATE:
		VID_AppActivate( LOWORD( wParam ) != WA_INACTIVE, HIWORD( wParam ) );
		if ( r_fullscreen->current.enabled )
			IN_ActivateMouse( qtrue );
		break;

	case WM_MOVE:
		if ( !r_fullscreen->current.enabled )
		{
			r.left = 0;
			r.top = 0;
			r.right = 1;
			r.bottom = 1;

			style = GetWindowLongA( hWnd, GWL_STYLE );
			AdjustWindowRect( &r, style, FALSE );

			Dvar_SetInt( vid_xpos, (short)LOWORD( lParam ) + r.left );
			Dvar_SetInt( vid_ypos, (short)HIWORD( lParam ) + r.top );
			vid_xpos->modified = false;
			vid_ypos->modified = false;

			if ( g_wv.activeApp )
				IN_Activate( qtrue );
		}
		IN_ActivateMouse( qfalse );
		break;

	case WM_DISPLAYCHANGE:
		monitor = MonitorFromWindow( hWnd, MONITOR_DEFAULTTONEAREST );
		monitorInfo.cbSize = sizeof( monitorInfo );
		GetMonitorInfoA( monitor, &monitorInfo );
		GetWindowRect( hWnd, &r );

		if ( r.right - r.left == monitorInfo.rcMonitor.right - monitorInfo.rcMonitor.left
			&& r.bottom - r.top == monitorInfo.rcMonitor.bottom - monitorInfo.rcMonitor.top )
		{
			MoveWindow( hWnd, monitorInfo.rcMonitor.left, monitorInfo.rcMonitor.top, r.right - r.left, r.bottom - r.top, TRUE );
		}
		break;

	case WM_SYSCOMMAND:
		if ( wParam == SC_SCREENSAVE )
			return 0;
		break;

	case WM_SYSKEYDOWN:
		if ( wParam == VK_RETURN )
		{
			if ( clc.state == CA_LOADING )
				return 0;

			if ( r_fullscreen && Dvar_GetInt( "developer" ) )
			{
				Dvar_SetBool( r_fullscreen, !r_fullscreen->current.enabled );
#ifdef COD2SP
				Cbuf_ExecuteText( EXEC_APPEND, "vid_restart\n" );
#else
				Cbuf_AddText( "vid_restart\n" );
#endif
			}
			return 0;
		}
		// fall through
	case WM_KEYDOWN:
		code = MapKey( lParam, wParam );
		if ( code )
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, code, qtrue, 0, NULL );
		break;

	case WM_SYSKEYUP:
	case WM_KEYUP:
		code = MapKey( lParam, wParam );
		if ( code )
			Sys_QueEvent( g_wv.sysMsgTime, SE_KEY, code, qfalse, 0, NULL );
		break;

	case WM_CHAR:
		Sys_QueEvent( g_wv.sysMsgTime, SE_CHAR, wParam, 0, 0, NULL );
		break;

	case WM_KILLFOCUS:
		if ( r_autopriority->current.enabled )
		{
			SetPriorityClass( GetCurrentProcess(), IDLE_PRIORITY_CLASS );
			return 0;
		}
		break;

	case WM_SETFOCUS:
		if ( r_autopriority->current.enabled )
		{
			SetPriorityClass( GetCurrentProcess(), NORMAL_PRIORITY_CLASS );
			return 0;
		}
		break;
	}

	return DefWindowProcA( hWnd, uMsg, wParam, lParam );
}
