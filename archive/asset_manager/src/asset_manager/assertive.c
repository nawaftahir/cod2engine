#include <windows.h>
#include <imagehlp.h>
#include <stdio.h>
#include <string.h>

#include "assertive.h"


typedef BOOL  ( WINAPI *SymGetModuleInfo_t )( HANDLE, DWORD, PIMAGEHLP_MODULE );
typedef BOOL  ( WINAPI *SymGetSymFromAddr_t )( HANDLE, DWORD, PDWORD, PIMAGEHLP_SYMBOL );
typedef BOOL  ( WINAPI *SymGetLineFromAddr_t )( HANDLE, DWORD, PDWORD, PIMAGEHLP_LINE );
typedef DWORD ( WINAPI *SymLoadModule_t )( HANDLE, HANDLE, PSTR, PSTR, DWORD, DWORD );
typedef DWORD ( WINAPI *SymGetOptions_t )( void );
typedef DWORD ( WINAPI *SymSetOptions_t )( DWORD );
typedef BOOL  ( WINAPI *SymInitialize_t )( HANDLE, PSTR, BOOL );
typedef PVOID ( WINAPI *SymFunctionTableAccess_t )( HANDLE, DWORD );
typedef BOOL  ( WINAPI *StackWalk_t )( DWORD, HANDLE, HANDLE, LPSTACKFRAME, PVOID, PREAD_PROCESS_MEMORY_ROUTINE,
                                       PFUNCTION_TABLE_ACCESS_ROUTINE, PGET_MODULE_BASE_ROUTINE,
                                       PTRANSLATE_ADDRESS_ROUTINE );

static SymGetModuleInfo_t        pSymGetModuleInfo = NULL;
static SymGetSymFromAddr_t       pSymGetSymFromAddr = NULL;
static SymGetLineFromAddr_t      pSymGetLineFromAddr = NULL;
static SymLoadModule_t           pSymLoadModule = NULL;
static SymGetOptions_t           pSymGetOptions = NULL;
static SymSetOptions_t           pSymSetOptions = NULL;
static SymInitialize_t           pSymInitialize = NULL;
static SymFunctionTableAccess_t  pSymFunctionTableAccess = NULL;

/* Nothing in this program uses it. */
unsigned char  assertive_fpustate[32];

StackWalk_t  pStackWalk;


static int InfoForPcAddress( HANDLE process, DWORD addr, char *out )
{
    IMAGEHLP_MODULE  moduleInfo;
    IMAGEHLP_LINE    line;
    DWORD            displacement;
    int              len;
    struct
    {
        IMAGEHLP_SYMBOL  info;
        char             name[280];
    } symbol;

    len = sprintf( out, "0x%08x:\t", addr );

    memset( &moduleInfo, 0, sizeof( moduleInfo ) );
    moduleInfo.SizeOfStruct = sizeof( moduleInfo );

    if ( !pSymGetModuleInfo( process, addr, &moduleInfo ) )
    {
        strcpy( out + len, "name unavailable - SymGetModuleInfo() failed\n" );
        return (int)strlen( out );
    }

    memset( &symbol, 0, sizeof( symbol ) );
    symbol.info.SizeOfStruct  = sizeof( symbol.info );
    symbol.info.MaxNameLength = MAX_PATH;

    if ( !pSymGetSymFromAddr( process, addr, &displacement, &symbol.info ) )
    {
        strcpy( out + len, "name unavailable - SymGetSymFromAddr() failed\n" );
        return (int)strlen( out );
    }

    memset( &line, 0, sizeof( line ) );
    line.SizeOfStruct = sizeof( line );

    if ( pSymGetLineFromAddr( process, addr, &displacement, &line ) )
    {
        len += sprintf( out + len, "%s\n\t\tin %s (%i)\n", symbol.info.Name, line.FileName, line.LineNumber );
    }
    else
    {
        len += sprintf( out + len, "%s\n", symbol.info.Name );
    }

    return len;
}


static DWORD WINAPI GetModuleBase( HANDLE process, DWORD addr )
{
    IMAGEHLP_MODULE           moduleInfo;
    MEMORY_BASIC_INFORMATION  memInfo;
    char                      moduleName[MAX_PATH];
    HANDLE                    file;

    if ( pSymGetModuleInfo( process, addr, &moduleInfo ) )
    {
        return moduleInfo.BaseOfImage;
    }

    if ( VirtualQueryEx( process, (LPCVOID)addr, &memInfo, sizeof( memInfo ) ) )
    {
        if ( GetModuleFileName( (HMODULE)memInfo.AllocationBase, moduleName, MAX_PATH ) )
        {
            file = CreateFile( moduleName, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL );
            return pSymLoadModule( process, file, moduleName, NULL, (DWORD)memInfo.AllocationBase, 0 );
        }
    }

    return 0;
}


static int StackTrace( char *out, int frameCount, int skipCount )
{
    static int  bSymInit = 0;
    HANDLE      process;
    HANDLE      thread;
    HMODULE     imagehlp;
    CONTEXT     context;
    STACKFRAME  frame;
    int         len;
    int         i;
    int         total;

    process = GetCurrentProcess();
    thread  = GetCurrentThread();

    if ( !bSymInit )
    {
        imagehlp = LoadLibrary( "IMAGEHLP.DLL" );

        if ( !imagehlp )
        {
            bSymInit = -1;
            return 0;
        }

        pSymGetModuleInfo       = (SymGetModuleInfo_t)GetProcAddress( imagehlp, "SymGetModuleInfo" );
        pSymGetSymFromAddr      = (SymGetSymFromAddr_t)GetProcAddress( imagehlp, "SymGetSymFromAddr" );
        pSymGetLineFromAddr     = (SymGetLineFromAddr_t)GetProcAddress( imagehlp, "SymGetLineFromAddr" );
        pSymLoadModule          = (SymLoadModule_t)GetProcAddress( imagehlp, "SymLoadModule" );
        pSymGetOptions          = (SymGetOptions_t)GetProcAddress( imagehlp, "SymGetOptions" );
        pSymSetOptions          = (SymSetOptions_t)GetProcAddress( imagehlp, "SymSetOptions" );
        pSymInitialize          = (SymInitialize_t)GetProcAddress( imagehlp, "SymInitialize" );
        pSymFunctionTableAccess = (SymFunctionTableAccess_t)GetProcAddress( imagehlp, "SymFunctionTableAccess" );
        pStackWalk              = (StackWalk_t)GetProcAddress( imagehlp, "StackWalk" );

        if ( !pSymGetModuleInfo || !pSymGetSymFromAddr || !pSymGetLineFromAddr || !pSymLoadModule || !pSymGetOptions
             || !pSymSetOptions || !pSymInitialize || !pSymFunctionTableAccess || !pStackWalk )
        {
            bSymInit = -1;
            return 0;
        }

        pSymSetOptions( pSymGetOptions() | SYMOPT_UNDNAME | SYMOPT_LOAD_LINES );

        if ( !pSymInitialize( process, NULL, FALSE ) )
        {
            bSymInit = -1;
            strcpy( out, "failed, SymInitialize() == 0\n" );
            return (int)strlen( out );
        }

        bSymInit = 1;
    }
    else if ( bSymInit < 0 )
    {
        return 0;
    }

    len = 0;
    context.ContextFlags = CONTEXT_FULL;

    if ( GetThreadContext( thread, &context ) )
    {
        memset( &frame, 0, sizeof( frame ) );

        frame.AddrPC.Offset    = context.Eip;
        frame.AddrPC.Mode      = AddrModeFlat;
        frame.AddrStack.Mode   = AddrModeFlat;
        frame.AddrStack.Offset = context.Esp;
        frame.AddrFrame.Mode   = AddrModeFlat;
        frame.AddrFrame.Offset = context.Ebp;

        total = frameCount + skipCount;

        for ( i = 0; i < total; i++ )
        {
            if ( !pStackWalk( IMAGE_FILE_MACHINE_I386, process, thread, &frame, &context, NULL, pSymFunctionTableAccess, GetModuleBase, NULL ) )
            {
                break;
            }

            if ( frame.AddrPC.Offset && i >= skipCount )
            {
                len += InfoForPcAddress( process, frame.AddrPC.Offset, out + len );
            }
        }
    }

    return len;
}


void Reminder( const char *message )
{
    ChangeDisplaySettings( NULL, 0 );
    MessageBox( NULL, message, "*** IMPORTANT REMINDER ***", MB_ICONINFORMATION | MB_TASKMODAL | MB_SETFOREGROUND );
}


int MyAssertHandler( const char *expression, const char *file, int line, int notification )
{
    char   moduleFileName[MAX_PATH];
    char   errorMessage[256];
    char   text[32768];
    DWORD  lastError;
    int    len;

    lastError = GetLastError();

    FormatMessage( FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, NULL, lastError, 0, errorMessage, sizeof( errorMessage ), NULL );

    if ( !GetModuleFileName( NULL, moduleFileName, sizeof( moduleFileName ) ) )
    {
        strcpy( moduleFileName, "<unknown>" );
    }

    len = sprintf( text,
                   "Expression:\n\t%s\n\nModule:\t%s\nFile:\t%s\nLine:\t%d\n"
                   "GetLastError(0x%08x): %s\nPartial stack trace:\n",
                   expression, moduleFileName, file, line, lastError, errorMessage );

    len += StackTrace( text + len, 10, 2 );

    strcpy( text + len, "\nPress RETRY to debug\n" );

    switch ( MessageBox( NULL, text, notification ? "Debug Notification" : "Debug Assertion Failed!",
                         MB_ABORTRETRYIGNORE | MB_ICONHAND | MB_DEFBUTTON2 | MB_TASKMODAL | MB_SETFOREGROUND ) )
    {
    case IDABORT:
        ChangeDisplaySettings( NULL, 0 );
        ExitProcess( -1 );

    case IDIGNORE:
        return GetKeyState( VK_SHIFT ) ? -1 : 0;

    default:
        return 1;
    }
}
