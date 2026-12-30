#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <io.h>
#include <mmsystem.h>

#include "q_import.h"
#include "assertive.h"


static char   com_token[MAX_TOKEN_CHARS];
static int    com_lines;
static int    backup_lines;
static char  *backup_text;
static int    g_prof_depth = 0;


void COM_RestoreParseSession( char **data_p )
{
    com_lines = backup_lines;
    *data_p   = backup_text;
}


char *SkipWhitespace( char *data, qboolean *hasNewLines )
{
    int c;

    while ( ( c = *data ) <= ' ' )
    {
        if ( c == '\n' )
        {
            com_lines++;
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


char *COM_ParseExt( char **data_p, qboolean allowLineBreaks )
{
    int       c;
    int       len;
    qboolean  hasNewLines = qfalse;
    char     *data;

    data         = *data_p;
    len          = 0;
    com_token[0] = 0;

    if ( !data )
    {
        *data_p = NULL;
        return com_token;
    }

    backup_lines = com_lines;
    backup_text  = *data_p;

    while ( 1 )
    {
        data = SkipWhitespace( data, &hasNewLines );

        if ( !data )
        {
            *data_p = NULL;
            return com_token;
        }

        if ( hasNewLines && !allowLineBreaks )
        {
            *data_p = data;
            return com_token;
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
                com_token[len] = 0;
                *data_p = data;
                return com_token;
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
                    com_token[0] = 0;
                    *data_p = NULL;
                    return com_token;
                }
            }

            if ( len < MAX_TOKEN_CHARS )
            {
                com_token[len] = (char)c;
                len++;
            }
        }
    }

    do
    {
        if ( len < MAX_TOKEN_CHARS )
        {
            com_token[len] = (char)c;
            len++;
        }

        data++;
        c = *data;

        if ( c == '\n' )
        {
            com_lines++;
        }
    }
    while ( c > ' ' );

    if ( len == MAX_TOKEN_CHARS )
    {
        len = 0;
    }

    com_token[len] = 0;

    *data_p = data;
    return com_token;
}


char *COM_Parse( char **data_p )
{
    char *token;

    ProfBegin( PROF_PARSE_GDT );
    token = COM_ParseExt( data_p, qtrue );
    ProfEnd();

    return token;
}


void Q_strncpyz( char *dest, const char *src, int destsize )
{
#line 263
    assertmsg( src, "Q_strncpyz: NULL src" );
#line 267
    assertmsg( destsize >= 1, "Q_strncpyz: destsize < 1" );

    strncpy( dest, src, destsize - 1 );
    dest[destsize - 1] = 0;
}


int Q_islower( int c )
{
    return c >= 'a' && c <= 'z';
}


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


int Q_stricmp( const char *s1, const char *s2 )
{
    return ( s1 && s2 ) ? Q_stricmpn( s1, s2, 99999 ) : -1;
}


#define MAX_VA_STRING   32000

char *va( const char *format, ... )
{
    va_list      argptr;
    static char  temp_buffer[MAX_VA_STRING];
    static char  string[MAX_VA_STRING];
    static int   index = 0;
    char        *buf;
    int          len;

    va_start( argptr, format );
    vsprintf( temp_buffer, format, argptr );
    va_end( argptr );

    len = (int)strlen( temp_buffer );

#line 337
    assertmsg( len < MAX_VA_STRING, "Attempted to overrun string in call to va()" );

    if ( len + index >= MAX_VA_STRING - 1 )
    {
        index = 0;
    }

    buf = &string[index];
    memcpy( buf, temp_buffer, len + 1 );
    index += len + 1;

    return buf;
}


void Com_sprintf( char *dest, int size, const char *fmt, ... )
{
    int      len;
    va_list  argptr;
    char     bigbuffer[32000];

    va_start( argptr, fmt );
    len = vsprintf( bigbuffer, fmt, argptr );
    va_end( argptr );

#line 364
    assertmsg( len < sizeof( bigbuffer ), "Com_sprintf: overflowed bigbuffer" );
#line 368
    assertmsg( len < size, va( "Com_sprintf: overflow of %i in %i\n", len, size ) );

    Q_strncpyz( dest, bigbuffer, size );
}


char *CopyString( const char *in )
{
    char *out;

    out = (char *)malloc( strlen( in ) + 1 );
    strcpy( out, in );

    return out;
}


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

    return *name == '\0';
}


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


void Sys_ListFilteredFiles( const char *basedir, const char *subdirs, const char *filter, char **list, int *numfiles, int maxfiles )
{
    char                search[MAX_OSPATH];
    char                filename[MAX_OSPATH];
    struct _finddata_t  findinfo;
    long                findhandle;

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

    ProfBegin( PROF_FILE_LIST );
    findhandle = _findfirst( search, &findinfo );
    ProfEnd();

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

        ProfBegin( PROF_FILE_LIST );
        if ( _findnext( findhandle, &findinfo ) == -1 )
        {
            ProfEnd();
            break;
        }
        ProfEnd();
    }

    ProfBegin( PROF_FILE_LIST );
    _findclose( findhandle );
    ProfEnd();
}


void Sys_FreeFileList( char **list )
{
    int i;

    if ( !list )
    {
        return;
    }

    for ( i = 0; list[i]; i++ )
    {
        free( list[i] );
    }

    free( list );
}


char **Sys_ListFiles( const char *basedir, const char *filter, int *numfiles )
{
    int    nfiles;
    char  *list[MAX_FOUND_FILES];
    char   buf[MAX_FILTER_LEN];
    char  *pos;
    char  *end;
    char **listCopy;
    int    i;

#line 647
    assert( filter );

    assert( strlen(filter) < MAX_FILTER_LEN );

    strcpy( buf, filter );
    pos    = buf;
    nfiles = 0;

    while ( ( end = strstr( pos, ";" ) ) != NULL )
    {
        *end = 0;
        Sys_ListFilteredFiles( basedir, "", pos, list, &nfiles, MAX_FOUND_FILES );
        pos += strlen( pos ) + 1;
    }

    Sys_ListFilteredFiles( basedir, "", pos, list, &nfiles, MAX_FOUND_FILES );

    list[nfiles] = NULL;
    *numfiles    = nfiles;

    if ( !nfiles )
    {
        return NULL;
    }

    listCopy = (char **)malloc( ( nfiles + 1 ) * sizeof( *listCopy ) );

    for ( i = 0; i < nfiles; i++ )
    {
        listCopy[i] = list[i];
    }
    listCopy[i] = NULL;

    return listCopy;
}


typedef struct
{
    __int64  start;
    __int64  total;
    __int64  self;
    int      type;
} ProfEntry;

static const char *g_prof_names[PROF_COUNT] =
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

static ProfEntry  g_prof[PROF_COUNT];
static int        g_prof_type[PROF_DEPTH];
static int        g_prof_start;
static int        g_prof_total_time;


void ProfInit( void )
{
    int i;

    memset( g_prof, 0, sizeof( g_prof ) );
    g_prof_depth = 0;

    for ( i = 0; i < PROF_COUNT; i++ )
    {
        g_prof[i].type = i;
    }

    g_prof_total_time = 0;
    g_prof_start      = timeGetTime();

    ProfBegin( PROF_TOTAL );
}


void ProfShutdown( void )
{
    ProfEnd();

#line 724
    assert( !g_prof_depth );

    g_prof_total_time += timeGetTime() - g_prof_start;
}


int __cdecl ProfCompare( const void *pa, const void *pb ) // original name unknown
{
    const ProfEntry *a = (const ProfEntry *)pa;
    const ProfEntry *b = (const ProfEntry *)pb;

    if ( a->self >= b->self )
    {
        return 1;
    }

    return -1;
}


void ProfPrint( void )
{
    __int64  total;
    float    secs;
    int      i;

    printf( "profile:\n\n" );

    total = g_prof[PROF_TOTAL].total;

    qsort( g_prof, PROF_COUNT, sizeof( g_prof[0] ), ProfCompare );

    for ( i = 0; i < PROF_COUNT; i++ )
    {
        secs = (float)g_prof[i].self * g_prof_total_time * 0.001f / (float)total;

        if ( secs < 1.0f )
        {
            continue;
        }

        printf( "%s: %6.1f\n", g_prof_names[g_prof[i].type], secs );
    }

    printf( "total            : %6.1f\n", g_prof_total_time * 0.001f );
}


__int64 RDTSC64( void )
{
    unsigned int  hi;
    unsigned int  lo;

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


void ProfBegin( profType_t type )
{
#line 786
    assert( g_prof_depth < PROF_DEPTH );

    g_prof_type[g_prof_depth] = type;
    g_prof_depth++;

    g_prof[type].start = RDTSC64();
}


void ProfEnd( void )
{
    __int64  now;
    __int64  delta;
    int      type;

    now = RDTSC64();

#line 800
    assert( g_prof_depth > 0 );

    g_prof_depth--;
    type  = g_prof_type[g_prof_depth];
    delta = now - g_prof[type].start;

    g_prof[type].total += delta;
    g_prof[type].self  += delta;

    if ( g_prof_depth )
    {
        g_prof[g_prof_type[g_prof_depth - 1]].self -= delta;
    }
}


void ProfPause( void )
{
    __int64  now;
    __int64  delta;
    int      i;

    now = RDTSC64();

    g_prof_total_time += timeGetTime() - g_prof_start;

    for ( i = 0; i < g_prof_depth; i++ )
    {
        delta = now - g_prof[g_prof_type[i]].start;

        g_prof[g_prof_type[i]].total += delta;
        g_prof[g_prof_type[i]].self  += delta;

        if ( i )
        {
            g_prof[g_prof_type[i - 1]].self -= delta;
        }
    }
}


void ProfResume( void )
{
    __int64  now;
    int      i;

    g_prof_start = timeGetTime();

    now = RDTSC64();

    for ( i = 0; i < g_prof_depth; i++ )
    {
        g_prof[g_prof_type[i]].start = now;
    }
}
