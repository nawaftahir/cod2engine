#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <io.h>
#include <mmsystem.h>

#include "q_import.h"
#include "assertive.h"


static char  s_token[MAX_TOKEN_CHARS];
static int   com_lineNumber;
static int   com_savedLines;
static char *s_backupScript;
static int   g_prof_depth = 0;


/* 0x0041c870, original name unknown. Nothing calls it. */
void *AllocMemory( size_t size )
{
    return malloc( size );
}


/* COM_RestoreParseSession */
void COM_RestoreParseSession( char **data_p )
{
    com_lineNumber = com_savedLines;
    *data_p   = s_backupScript;
}


/* SkipWhitespace */
char *SkipWhitespace( char *data, qboolean *hasNewLines )
{
    int c;

    while ( ( c = *data ) <= ' ' )
    {
        if ( c == '\n' )
        {
            com_lineNumber++;
            *hasNewLines = qtrue;
        }
        else if ( !c )
        {
            return NULL;
        }

        data++;
    }

    return data;
}


/* COM_ParseExt */
char *COM_ParseExt( char **data_p, qboolean allowLineBreaks )
{
    int      c;
    int      len;
    qboolean hasNewLines = qfalse;
    char    *data;

    data         = *data_p;
    len          = 0;
    s_token[0] = 0;

    if ( !data )
    {
        *data_p = NULL;
        return s_token;
    }

    com_savedLines  = com_lineNumber;
    s_backupScript = *data_p;

    while ( 1 )
    {
        data = SkipWhitespace( data, &hasNewLines );

        if ( !data )
        {
            *data_p = NULL;
            return s_token;
        }

        if ( hasNewLines && !allowLineBreaks )
        {
            *data_p = data;
            return s_token;
        }

        c = *data;

        if ( c == '/' && data[1] == '/' )
        {
            data += 2;
            while ( *data && *data != '\n' )
            {
                data++;
            }
        }
        else if ( c == '/' && data[1] == '*' )
        {
            data += 2;
            while ( *data && ( *data != '*' || data[1] != '/' ) )
            {
                data++;
            }
            if ( *data )
            {
                data += 2;
            }
        }
        else
        {
            break;
        }
    }

    if ( c == '\"' )
    {
        data++;

        while ( 1 )
        {
            c = *data++;

            if ( c == '\"' || !c )
            {
                s_token[len] = 0;
                *data_p = data;
                return s_token;
            }

            if ( c == '\\' )
            {
                c = *data++;

                switch ( c )
                {
                case '\"':
                case '\\':
                    break;
                case 'n':
                    c = '\n';
                    break;
                case 't':
                    c = '\t';
                    break;
                case 'r':
                    c = '\r';
                    break;
                default:
                    s_token[0] = 0;
                    *data_p = NULL;
                    return s_token;
                }
            }

            if ( len < MAX_TOKEN_CHARS )
            {
                s_token[len] = (char)c;
                len++;
            }
        }
    }

    do
    {
        if ( len < MAX_TOKEN_CHARS )
        {
            s_token[len] = (char)c;
            len++;
        }

        data++;
        c = *data;

        if ( c == '\n' )
        {
            com_lineNumber++;
        }
    }
    while ( c > ' ' );

    if ( len == MAX_TOKEN_CHARS )
    {
        len = 0;
    }

    s_token[len] = 0;

    *data_p = data;
    return s_token;
}


/* COM_Parse */
char *COM_Parse( char **data_p )
{
    char *token;

    Prof_Begin( PROF_PARSE_GDT );
    token = COM_ParseExt( data_p, qtrue );
    Prof_End();

    return token;
}


/* Q_strncpyz */
void Q_strncpyz( char *dest, const char *src, int destsize )
{
#line 263
    assertmsg( src, "Q_strncpyz: NULL src" );
#line 267
    assertmsg( destsize >= 1, "Q_strncpyz: destsize < 1" );

    strncpy( dest, src, destsize - 1 );
    dest[destsize - 1] = 0;
}


/* Q_islower */
int Q_islower( int c )
{
    return c >= 'a' && c <= 'z';
}


/* Q_stricmpn */
int Q_stricmpn( const char *s1, const char *s2, int n )
{
    int c1;
    int c2;

    do
    {
        c1 = *s1++;
        c2 = *s2++;

        if ( !n-- )
        {
            return 0;
        }

        if ( c1 != c2 )
        {
            if ( Q_islower( c1 ) )
            {
                c1 -= 'a' - 'A';
            }
            if ( Q_islower( c2 ) )
            {
                c2 -= 'a' - 'A';
            }
            if ( c1 != c2 )
            {
                return c1 < c2 ? -1 : 1;
            }
        }
    }
    while ( c1 );

    return 0;
}


/* Q_stricmp */
int Q_stricmp( const char *s1, const char *s2 )
{
    if ( !s1 || !s2 )
    {
        return -1;
    }

    return Q_stricmpn( s1, s2, 99999 );
}


static char com_vaBigBuffer[BIG_INFO_STRING];
static char com_vaBuffer[BIG_INFO_STRING];
static int  com_vaIndex = 0;


/* va */
char *va( const char *format, ... )
{
    va_list  argptr;
    char    *buf;
    int      len;

    va_start( argptr, format );
    vsprintf( com_vaBigBuffer, format, argptr );
    va_end( argptr );

    len = (int)strlen( com_vaBigBuffer );

#line 337
    assertmsg( len < BIG_INFO_STRING, "Attempted to overrun string in call to va()" );

    if ( com_vaIndex + len >= BIG_INFO_STRING - 1 )
    {
        com_vaIndex = 0;
    }

    buf = &com_vaBuffer[com_vaIndex];
    memcpy( buf, com_vaBigBuffer, len + 1 );
    com_vaIndex += len + 1;

    return buf;
}


/* Com_sprintf */
void Com_sprintf( char *dest, int size, const char *fmt, ... )
{
    int     len;
    va_list argptr;
    char    bigbuffer[BIG_INFO_STRING];

    va_start( argptr, fmt );
    len = vsprintf( bigbuffer, fmt, argptr );
    va_end( argptr );

#line 364
    assertmsg( (unsigned int)len < BIG_INFO_STRING, "Com_sprintf: overflowed bigbuffer" );
#line 368
    assertmsg( len < size, va( "Com_sprintf: overflow of %i in %i\n", len, size ) );

    Q_strncpyz( dest, bigbuffer, size );
}


/* CopyString */
char *CopyString( const char *in )
{
    char *out;

    out = (char *)malloc( strlen( in ) + 1 );
    strcpy( out, in );

    return out;
}


/* Com_StringContains */
const char *Com_StringContains( const char *str1, const char *str2, int casesensitive )
{
    int len;
    int i;
    int j;

    len = (int)strlen( str1 ) - (int)strlen( str2 );

    for ( i = 0; i <= len; i++, str1++ )
    {
        for ( j = 0; str2[j]; j++ )
        {
            if ( casesensitive )
            {
                if ( str1[j] != str2[j] )
                {
                    break;
                }
            }
            else
            {
                if ( toupper( str1[j] ) != toupper( str2[j] ) )
                {
                    break;
                }
            }
        }

        if ( !str2[j] )
        {
            return str1;
        }
    }

    return NULL;
}


/* Com_Filter */
qboolean Com_Filter( const char *filter, const char *name, int casesensitive )
{
    char        buf[MAX_TOKEN_CHARS];
    const char *ptr;
    int         i;
    int         found;

    while ( *filter )
    {
        if ( *filter == '*' )
        {
            filter++;

            if ( *filter )
            {
                for ( i = 0; *filter; i++ )
                {
                    if ( *filter == '*' || *filter == '?' )
                    {
                        break;
                    }
                    buf[i] = *filter;
                    filter++;
                }
                buf[i] = 0;

                if ( strlen( buf ) )
                {
                    ptr = Com_StringContains( name, buf, casesensitive );
                    if ( !ptr )
                    {
                        return qfalse;
                    }
                    name = ptr + strlen( buf );
                }
            }
            else
            {
                while ( *name )
                {
                    if ( *name == '.' )
                    {
                        break;
                    }
                    name++;
                }
            }
        }
        else if ( *filter == '?' )
        {
            filter++;
            name++;
        }
        else if ( *filter == '[' && *( filter + 1 ) == '[' )
        {
            filter++;
        }
        else if ( *filter == '[' )
        {
            filter++;
            found = qfalse;

            while ( *filter && !found )
            {
                if ( *filter == ']' && *( filter + 1 ) != ']' )
                {
                    break;
                }

                if ( *( filter + 1 ) == '-' && *( filter + 2 )
                     && ( *( filter + 2 ) != ']' || *( filter + 3 ) == ']' ) )
                {
                    if ( casesensitive )
                    {
                        if ( *name >= *filter && *name <= *( filter + 2 ) )
                        {
                            found = qtrue;
                        }
                    }
                    else
                    {
                        if ( toupper( *name ) >= toupper( *filter )
                             && toupper( *name ) <= toupper( *( filter + 2 ) ) )
                        {
                            found = qtrue;
                        }
                    }
                    filter += 3;
                }
                else
                {
                    if ( casesensitive )
                    {
                        if ( *filter == *name )
                        {
                            found = qtrue;
                        }
                    }
                    else
                    {
                        if ( toupper( *filter ) == toupper( *name ) )
                        {
                            found = qtrue;
                        }
                    }
                    filter++;
                }
            }

            if ( !found )
            {
                return qfalse;
            }

            while ( *filter )
            {
                if ( *filter == ']' && *( filter + 1 ) != ']' )
                {
                    break;
                }
                filter++;
            }

            filter++;
            name++;
        }
        else
        {
            if ( casesensitive )
            {
                if ( *filter != *name )
                {
                    return qfalse;
                }
            }
            else
            {
                if ( toupper( *filter ) != toupper( *name ) )
                {
                    return qfalse;
                }
            }

            filter++;
            name++;
        }
    }

    return *name == 0;
}


/* Com_FilterPath */
qboolean Com_FilterPath( const char *filter, const char *name, int casesensitive )
{
    int  i;
    char new_filter[MAX_QPATH];
    char new_name[MAX_QPATH];

    for ( i = 0; i < MAX_QPATH - 1 && filter[i]; i++ )
    {
        if ( filter[i] == '\\' || filter[i] == ':' )
        {
            new_filter[i] = '/';
        }
        else
        {
            new_filter[i] = filter[i];
        }
    }
    new_filter[i] = 0;

    for ( i = 0; i < MAX_QPATH - 1 && name[i]; i++ )
    {
        if ( name[i] == '\\' || name[i] == ':' )
        {
            new_name[i] = '/';
        }
        else
        {
            new_name[i] = name[i];
        }
    }
    new_name[i] = 0;

    return Com_Filter( new_filter, new_name, casesensitive );
}


/* Sys_ListFilteredFiles_r */
void Sys_ListFilteredFiles_r( const char *basedir, const char *subdirs, const char *filter,
                              char **list, int *numfiles, int maxfiles )
{
    char            search[MAX_OS_PATH];
    char            filename[MAX_OS_PATH];
    struct _finddata_t findinfo;
    long            findhandle;

    if ( *numfiles >= maxfiles )
    {
        return;
    }

    if ( strlen( subdirs ) )
    {
        Com_sprintf( search, sizeof( search ), "%s\\%s\\*", basedir, subdirs );
    }
    else
    {
        Com_sprintf( search, sizeof( search ), "%s\\*", basedir );
    }

    Prof_Begin( PROF_FILE_LIST );
    findhandle = _findfirst( search, &findinfo );
    Prof_End();

    if ( findhandle == -1 )
    {
        return;
    }

    while ( 1 )
    {
        if ( !( findinfo.attrib & _A_SUBDIR ) )
        {
            if ( *numfiles >= maxfiles )
            {
                break;
            }

            if ( *subdirs )
            {
                Com_sprintf( filename, sizeof( filename ), "%s\\%s", subdirs, findinfo.name );
            }
            else
            {
                strcpy( filename, findinfo.name );
            }

            if ( Com_FilterPath( filter, filename, qfalse ) )
            {
                list[*numfiles] = CopyString( filename );
                ( *numfiles )++;
            }
        }

        Prof_Begin( PROF_FILE_LIST );
        if ( _findnext( findhandle, &findinfo ) == -1 )
        {
            Prof_End();
            break;
        }
        Prof_End();
    }

    Prof_Begin( PROF_FILE_LIST );
    _findclose( findhandle );
    Prof_End();
}


/* Sys_FreeFileList */
void Sys_FreeFileList( char **list )
{
    int i;

    if ( list )
    {
        for ( i = 0; list[i]; i++ )
        {
            free( list[i] );
        }

        free( list );
    }
}


/* Sys_ListFilteredFiles */
char **Sys_ListFilteredFiles( const char *basedir, const char *filter, int *numfiles )
{
    int    nfiles;
    char  *list[MAX_FOUND_FILES];
    char   buf[MAX_FILTER_LEN];
    char  *pos;
    char  *end;
    char **files;
    int    i;

#line 647
    assert( filter );
#line 649
    assert( strlen(filter) < MAX_FILTER_LEN );

    strcpy( buf, filter );
    pos    = buf;
    nfiles = 0;

    while ( ( end = strstr( pos, ";" ) ) != NULL )
    {
        *end = 0;
        Sys_ListFilteredFiles_r( basedir, "", pos, list, &nfiles, MAX_FOUND_FILES );
        pos += strlen( pos ) + 1;
    }

    Sys_ListFilteredFiles_r( basedir, "", pos, list, &nfiles, MAX_FOUND_FILES );

    list[nfiles] = NULL;
    *numfiles    = nfiles;

    if ( !nfiles )
    {
        return NULL;
    }

    files = (char **)malloc( ( nfiles + 1 ) * sizeof( *files ) );

    for ( i = 0; i < nfiles; i++ )
    {
        files[i] = list[i];
    }
    files[i] = NULL;

    return files;
}


typedef struct
{
    __int64 start;      /* +0x00 */
    __int64 total;      /* +0x08 */
    __int64 self;       /* +0x10 */
    int     type;       /* +0x18 */
} profEntry_t;

static const char *g_profNames[PROF_COUNT] =
{
    "unknown          ",
    "convert misc     ",
    "up to date misc  ",
    "mark files misc  ",
    "mkdir            ",
    "errors misc      ",
    "add key list misc",
    "add list misc    ",
    "file open        ",
    "file seek        ",
    "file read        ",
    "file write       ",
    "file time check  ",
    "wildcard asset   ",
    "file list        ",
    "file delete      ",
    "dll convert      ",
    "dll load         ",
    "stl find         ",
    "parse gdt        ",
    "compare gdt entry",
    "rel filename     ",
    "ref count        ",
    "cache file       ",
    "server perforce  ",
    "server sql       ",
    "server file copy ",
    "server checksum  "
};

static profEntry_t g_prof_entries[PROF_COUNT];
static int         g_prof_active[PROF_DEPTH];
static int         g_prof_startTime;
static int         g_prof_total;


/* Prof_Init */
void Prof_Init( void )
{
    int i;

    memset( g_prof_entries, 0, sizeof( g_prof_entries ) );
    g_prof_depth = 0;

    for ( i = 0; i < PROF_COUNT; i++ )
    {
        g_prof_entries[i].type = i;
    }

    g_prof_total = 0;
    g_prof_startTime = timeGetTime();

    Prof_Begin( PROF_UNKNOWN );
}


/* Prof_Finish */
void Prof_Finish( void )
{
    Prof_End();

#line 724
    assert( !g_prof_depth );

    g_prof_total += timeGetTime() - g_prof_startTime;
}


/* Prof_Compare */
int __cdecl Prof_Compare( const void *pa, const void *pb )
{
    const profEntry_t *a = (const profEntry_t *)pa;
    const profEntry_t *b = (const profEntry_t *)pb;

    if ( a->self >= b->self )
    {
        return 1;
    }

    return -1;
}


/* Prof_Print */
void Prof_Print( void )
{
    __int64 total;
    float   msec;
    int     i;

    printf( "profile:\n\n" );

    total = g_prof_entries[0].total;

    qsort( g_prof_entries, PROF_COUNT, sizeof( g_prof_entries[0] ), Prof_Compare );

    for ( i = 0; i < PROF_COUNT; i++ )
    {
        msec = (float)g_prof_entries[i].self * g_prof_total * 0.001f / (float)total;

        if ( msec < 1.0f )
        {
            continue;
        }

        printf( "%s: %6.1f\n", g_profNames[g_prof_entries[i].type], msec );
    }

    printf( "total            : %6.1f\n", g_prof_total * 0.001f );
}


/* Prof_Ticks */
__int64 Prof_Ticks( void )
{
    unsigned int hi, lo;

    __asm
    {
        push eax
        push edx
        rdtsc
        mov lo, eax
        mov hi, edx
        pop edx
        pop eax
    }

    return (__int64)hi * 0x100000000i64 + lo;
}


/* Prof_Begin */
void Prof_Begin( profType_t type )
{
#line 786
    assert( g_prof_depth < PROF_DEPTH );

    g_prof_active[g_prof_depth] = type;
    g_prof_depth++;

    g_prof_entries[type].start = Prof_Ticks();
}


/* Prof_End */
void Prof_End( void )
{
    __int64      now;
    __int64      delta;
    int          type;

    now = Prof_Ticks();

#line 800
    assert( g_prof_depth > 0 );

    g_prof_depth--;
    type = g_prof_active[g_prof_depth];
    delta = now - g_prof_entries[type].start;

    g_prof_entries[type].total += delta;
    g_prof_entries[type].self  += delta;

    if ( g_prof_depth )
    {
        g_prof_entries[g_prof_active[g_prof_depth - 1]].self -= delta;
    }
}


/* Prof_Pause */
void Prof_Pause( void )
{
    __int64      now;
    __int64      delta;
    int          i;

    now = Prof_Ticks();

    g_prof_total += timeGetTime() - g_prof_startTime;

    for ( i = 0; i < g_prof_depth; i++ )
    {
        delta = now - g_prof_entries[g_prof_active[i]].start;

        g_prof_entries[g_prof_active[i]].total += delta;
        g_prof_entries[g_prof_active[i]].self  += delta;

        if ( i )
        {
            g_prof_entries[g_prof_active[i - 1]].self -= delta;
        }
    }
}


/* Prof_Resume */
void Prof_Resume( void )
{
    __int64 now;
    int     i;

    g_prof_startTime = timeGetTime();

    now = Prof_Ticks();

    for ( i = 0; i < g_prof_depth; i++ )
    {
        g_prof_entries[g_prof_active[i]].start = now;
    }
}
