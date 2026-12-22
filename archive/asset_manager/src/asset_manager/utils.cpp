/* Original: e:\trees\asset_manager\asset_manager\utils.cpp (name from .\utils.cpp) */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"
#include "utils.h"

/* Original names unknown. */
int          g_platform;

defFileMap_t g_dataFiles;
defFileMap_t g_defFiles;

std::string  g_sourceBaseDir;
std::string  g_tgtBaseDir;

std::string  g_platformDirs[3] =
{
    "NOT SET",
    "pc",
    "xenon"
};


/* 0x00424ce0, original name unknown */
std::string Indent( int indent )
{
    std::string str;

    while ( indent )
    {
        str += "\t";
        indent--;
    }

    return str;
}


/* 0x00424d90 */
std::string EscapeString( std::string str )
{
    char *buf;
    char *out;
    int   len;
    int   i;

    len = (int)str.size();
    buf = (char *)_alloca( len * 2 + 1 );
    out = buf;

    for ( i = 0; i < len; i++ )
    {
        switch ( str.c_str()[i] )
        {
        case '\n':
            *out++ = '\\';
            *out = 'n';
            break;
        case '\\':
            *out++ = '\\';
            *out = '\\';
            break;
        case '\t':
            *out++ = '\\';
            *out = 't';
            break;
        case '\r':
            *out++ = '\\';
            *out = 'r';
            break;
        case '\"':
            *out++ = '\\';
            *out = '\"';
            break;
        default:
            *out = str.c_str()[i];
            break;
        }

        out++;
    }

    *out = 0;

    return std::string( buf );
}


/* 0x00424f00 */
targetDir_t::targetDir_t()
{
}


/* 0x00424f10 */
targetDir_t::~targetDir_t()
{
}


/* 0x00424f20 */
std::string MakeRelativePath( std::string base, std::string full )
{
    int  base_len;
    int  full_len;
    int  base_pos;
    int  full_pos;
    char base_char;
    char full_char;

    base_len = (int)base.size();
    full_len = (int)full.size();
    base_pos = 0;
    full_pos = 0;

    for ( ;; )
    {
        base_char = base.c_str()[base_pos];

        if ( base_char == '\\' || base_char == '/' )
        {
            do
            {
                base_pos++;
                if ( base_pos >= base_len )
                {
                    break;
                }
                base_char = base.c_str()[base_pos];
            }
            while ( base_char == '\\' || base_char == '/' );

            if ( full_pos >= full_len )
            {
                return std::string( "" );
            }

            full_char = full.c_str()[full_pos];
            if ( full_char != '\\' && full_char != '/' )
            {
                return std::string( "" );
            }

            do
            {
                full_pos++;
                if ( full_pos >= full_len )
                {
                    return std::string( "" );
                }
                full_char = full.c_str()[full_pos];
            }
            while ( full_char == '\\' || full_char == '/' );
        }

        if ( base_pos >= base_len )
        {
#line 371
            assert( full_pos <= full_len );
            return std::string( full.c_str() + full_pos );
        }

#line 359
        assert( !(base_char == '\\' || base_char == '/') );

        if ( full_pos >= full_len )
        {
            return std::string( "" );
        }

        if ( strnicmp( base.c_str() + base_pos, full.c_str() + full_pos, 1 ) )
        {
            return std::string( "" );
        }

        base_pos++;
        full_pos++;
    }
}


/* 0x00425120, original name unknown */
bool RunCommand( const char *command )
{
    char                path[260];
    STARTUPINFO         startupInfo;
    PROCESS_INFORMATION processInfo;
    int                 i;

    memset( &startupInfo, 0, sizeof( startupInfo ) );
    startupInfo.cb = sizeof( startupInfo );
    memset( &processInfo, 0, sizeof( processInfo ) );

    GetModuleFileName( NULL, path, sizeof( path ) );

    for ( i = (int)strlen( path ); i >= 0; i-- )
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


/* 0x00425690, original name unknown */
bool CanWriteFile( const std::string &fileName )
{
    std::string path;
    FILE       *fp;

    path = g_sourceDir + fileName;

    fp = fopen( path.c_str(), "wb" );

    if ( !fp )
    {
        return false;
    }

    fclose( fp );

    return true;
}


/* 0x00426bc0 */
defFile_t::defFile_t()
{
}


/* 0x00426e80 */
static void ParseDefFiles( std::string fileName )
{
    std::string                token;
    std::string                path;
    std::string                name;
    std::string                platform;
    std::string                platformDll;
    std::string                dll;
    std::string                sourceDir;
    std::vector< targetDir_t > targetDirs;
    targetDir_t                targetDir;
    std::string                fileExt;
    std::string                dir;
    bool                       hasFileExt;
    int                        version;
    FILE                      *fp;
    int                        size;
    char                      *buf;
    char                      *data;
    defFile_t                 *defFile;

    dir  = g_sourceDir + "deffiles" + "/";
    path = dir + fileName;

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

            if ( g_platform && ( platform == g_platformDirs[g_platform] || ( platform == "all" && dll == "" ) ) )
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

    defFile = new defFile_t;

    g_dataFiles[name]     = defFile;
    g_defFiles[fileName] = defFile;

    defFile->fileName   = fileName;
    defFile->name       = name;
    defFile->dll        = dll;
    defFile->sourceDir  = sourceDir;
    defFile->targetDirs = targetDirs;
    defFile->fileExt    = fileExt;
    defFile->hasFileExt = hasFileExt;
    defFile->version    = version;
}


/* 0x00427730, original name unknown */
static void LoadDefFiles( void )
{
    std::string unused1;
    std::string unused2;
    std::string dir;
    char      **files;
    int         numFiles;
    int         i;

    g_dataFiles.clear();
    g_defFiles.clear();

    dir = g_sourceDir + "deffiles" + "/";

    files = Sys_ListFilteredFiles( dir.c_str(), "*.gdf", &numFiles );

    for ( i = 0; i < numFiles; i++ )
    {
        ParseDefFiles( files[i] );
    }

    Sys_FreeFileList( files );
}


/* 0x00427920 */
void SetBaseDir( const char *dir, int levelsUp )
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

    g_sourceDir = std::string( currDir );

    g_sourceBaseDir = std::string( currDir ) + "assetsrccache" + "/";
    g_tgtBaseDir = std::string( currDir ) + "assettgtcache" + "/";

    LoadDefFiles();
}
