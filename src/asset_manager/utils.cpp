#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#include "utils.h"
#include "parser.h"
#ifdef CONVERTER
#include "converter.h"
#endif
#include "q_import.h"
#include "assertive.h"


int                                 g_platform;
std::map< std::string, DefFile * >  g_defByName;
std::map< std::string, DefFile * >  g_defByFile;
std::string                         g_srcCachePath;
std::string                         g_tgtCachePath;
std::string                         platformNames[CONVERTER_PLATFORM_COUNT] =
{
    "NOT SET",
    "pc",
    "xenon"
};


std::string MakeTabs( int indent )
{
    std::string str;

    while ( indent )
    {
        str += "\t";
        indent--;
    }

    return str;
}


std::string ConvertToFileFormat( std::string str )
{
    char *buf;
    char *out;
    int   len;
    int   i;

    len = str.length();
    buf = (char *)_alloca( len * 2 + 1 );
    out = buf;

    for ( i = 0; i < len; i++ )
    {
        switch ( str[i] )
        {
        case '\n':
            *out++ = '\\';
            *out++ = 'n';
            break;
        case '\\':
            *out++ = '\\';
            *out++ = '\\';
            break;
        case '\t':
            *out++ = '\\';
            *out++ = 't';
            break;
        case '\r':
            *out++ = '\\';
            *out++ = 'r';
            break;
        case '\"':
            *out++ = '\\';
            *out++ = '\"';
            break;
        default:
            *out++ = str[i];
            break;
        }
    }

    *out = 0;

    return buf;
}


static void ParseDefFiles( std::string fileName )
{
    std::string               token;
    std::string               path;
    std::string               name;
    std::string               platform;
    std::string               platformDll;
    std::string               dll;
    std::string               sourceDir;
    std::vector< TargetDir >  targetDirs;
    TargetDir                 targetDir;
    std::string               fileExt;
    std::string               dir;
    bool                      hasFileExt;
    int                       version;
    FILE                     *fp;
    int                       size;
    char                     *buf;
    char                     *data;
    DefFile                  *defFile;

    dir  = g_basedir + "deffiles" + "/";
    path = dir + fileName;

#ifdef CONVERTER
    printf( "Adding '%s'...\n", fileName.c_str() );

#endif
    fp = fopen( path.c_str(), "rb" );

    if ( !fp )
    {
        return;
    }

    fseek( fp, 0, SEEK_END );
    size = ftell( fp );

    if ( size <= 0 )
    {
        fclose( fp );
        return;
    }

    fseek( fp, 0, SEEK_SET );
    buf  = (char *)malloc( size + 1 );
    data = buf;

    if ( fread( buf, 1, size, fp ) != size )
    {
        printf( "ERROR: Short read in ParseDefFiles\n" );
        fclose( fp );
        return;
    }

    fclose( fp );
    buf[size] = 0;

    hasFileExt = false;
    version    = 0;

    for ( ;; )
    {
        token = COM_Parse( &data );

        if ( token == "#name" )
        {
            name = COM_Parse( &data );
            continue;
        }

        if ( token == "#dll" )
        {
            platform    = COM_Parse( &data );
            platformDll = COM_Parse( &data );

            if ( g_platform != CONVERTER_PLATFORM_NOT_SET && ( platform == platformNames[g_platform] || ( platform == "all" && dll == "" ) ) )
            {
                dll = platformDll;
            }
            continue;
        }

        if ( token == "#source_dir" )
        {
            sourceDir = COM_Parse( &data );
            continue;
        }

        if ( token == "#target_dir" )
        {
            targetDir.dir      = COM_Parse( &data );
            targetDir.assetDir = false;
            targetDirs.push_back( targetDir );
            continue;
        }

        if ( token == "#target_sub_asset_dir" )
        {
            targetDir.dir      = COM_Parse( &data );
            targetDir.assetDir = true;
            targetDirs.push_back( targetDir );
            continue;
        }

        if ( token == "#file_ext" )
        {
            fileExt    = COM_Parse( &data );
            hasFileExt = true;
            continue;
        }

        if ( token == "#version" )
        {
            version = atoi( COM_Parse( &data ) );
            continue;
        }

        break;
    }

    COM_RestoreParseSession( &data );
    free( buf );

    if ( name == "" || !targetDirs.size() )
    {
        return;
    }

    defFile = new DefFile;

    g_defByName[name]     = defFile;
    g_defByFile[fileName] = defFile;

    defFile->fileName   = fileName;
    defFile->name       = name;
    defFile->dll        = dll;
    defFile->sourceDir  = sourceDir;
    defFile->targetDirs = targetDirs;
    defFile->fileExt    = fileExt;
    defFile->hasFileExt = hasFileExt;
    defFile->version    = version;
}


static void LoadDefFiles( void ) // original name unknown
{
    std::string  token;
    std::string  path;
    std::string  dir;
    char       **files;
    int          numFiles;
    int          i;

    g_defByName.clear();
    g_defByFile.clear();
#ifdef CONVERTER

    if ( g_singleAsset )
    {
        ParseDefFiles( g_singleType );
        return;
    }
#endif

    dir = g_basedir + "deffiles" + "/";

    files = Sys_ListFiles( dir.c_str(), "*.gdf", &numFiles );

    for ( i = 0; i < numFiles; i++ )
    {
        ParseDefFiles( files[i] );
    }

    Sys_FreeFileList( files );
}


void FindBasePath( const char *dir, int levelsUp )
{
    char *currDir;
    char *end;
    int   len;

    len     = strlen( dir ) + 1;
    currDir = (char *)_alloca( len );
    strcpy( currDir, dir );

#line 287
    assert( currDir );

    for ( ;; )
    {
        end = currDir + strlen( currDir ) - 1;

        while ( *end != '\\' && *end != '/' )
        {
            *end = 0;
            end--;
        }

        if ( !levelsUp )
        {
            break;
        }

        levelsUp--;
        *end = 0;
    }

    g_basedir = std::string( currDir );

    g_srcCachePath = std::string( currDir ) + "assetsrccache" + "/";
    g_tgtCachePath = std::string( currDir ) + "assettgtcache" + "/";

    LoadDefFiles();
}


std::string MakeRelativePath( std::string base, std::string full )
{
    int  base_len;
    int  full_len;
    int  base_pos;
    int  full_pos;
    char base_char;
    char full_char;

    base_len = base.length();
    full_len = full.length();
    base_pos = 0;
    full_pos = 0;

    while ( 1 )
    {
        base_char = base[base_pos];

        if ( base_char == '\\' || base_char == '/' )
        {
            do
            {
                base_pos++;
                if ( base_pos >= base_len )
                {
                    break;
                }
                base_char = base[base_pos];
            }
            while ( base_char == '\\' || base_char == '/' );

            if ( full_pos >= full_len )
            {
                return "";
            }

            full_char = full[full_pos];
            if ( full_char != '\\' && full_char != '/' )
            {
                return "";
            }

            do
            {
                full_pos++;
                if ( full_pos >= full_len )
                {
                    return "";
                }
                full_char = full[full_pos];
            }
            while ( full_char == '\\' || full_char == '/' );
        }

        if ( base_pos >= base_len )
        {
            break;
        }

#line 359
        assert( !(base_char == '\\' || base_char == '/') );

        if ( full_pos >= full_len )
        {
            return "";
        }

        if ( strnicmp( &base[base_pos], &full[full_pos], 1 ) )
        {
            return "";
        }

        base_pos++;
        full_pos++;
    }

#line 371
    assert( full_pos <= full_len );

    return &full[full_pos];
}


bool RunCommand( const char *command )
{
    char                 path[MAX_PATH];
    STARTUPINFO          startupInfo;
    PROCESS_INFORMATION  processInfo;
    int                  i;

    memset( &startupInfo, 0, sizeof( startupInfo ) );
    startupInfo.cb = sizeof( startupInfo );
    memset( &processInfo, 0, sizeof( processInfo ) );

    GetModuleFileName( NULL, path, sizeof( path ) );

    for ( i = strlen( path ); i >= 0; i-- )
    {
        if ( path[i] == '/' || path[i] == '\\' )
        {
            path[i] = 0;
            break;
        }

        path[i] = 0;
    }

    if ( !CreateProcess( NULL, (char *)command, NULL, NULL, FALSE, 0, NULL, path, &startupInfo, &processInfo ) )
    {
        return false;
    }

    CloseHandle( processInfo.hProcess );
    CloseHandle( processInfo.hThread );

    return true;
}


bool CanWriteFile( const std::string &fileName )
{
    std::string  path;
    FILE        *fp;

    path = g_basedir + fileName;

    fp = fopen( path.c_str(), "wb" );

    if ( !fp )
    {
        return false;
    }

    fclose( fp );

    return true;
}
