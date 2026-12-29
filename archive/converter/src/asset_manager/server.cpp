#include <windows.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <map>

#include "server.h"
#include "ConvertValue.h"
#include "md4.h"
#include "q_import.h"
#include "assertive.h"
#include "mysql.h"

#define OS_NT
#include "clientapi.h"


#define MAX_QUERY_LEN   0x10000
#define MAX_FETCHED     0x10000
#define MAX_REVISION    48
#define MAX_ID          32


std::string g_cacheSqlServer;
std::string g_cacheFilePath;

struct Checksum128
{
    unsigned int value[4];
};

struct ServerGlob
{
    MYSQL          mysql;
    ConvertValue  *import;
    char           name[256];
    Checksum128    crc;
    int            gdfVersion;
    bool           cachingAsset;
    char           baseDir[MAX_PATH];
    char           gameDir[MAX_PATH];
    char           assetId[MAX_ID];
    char           targetFileId[MAX_ID];
    char           sourceFileId[MAX_ID];
    unsigned int   fetchedTargetIdHash[MAX_FETCHED];
    std::string    sourceFileRefs;
    int            sourceFileRefCount;
    std::string    targetFileRefs;
    int            targetFileRefCount;
};

struct serverDepot_t
{
    const char *path;
    const char *suffix;
};


enum QueryType
{
    QUERY_ALL,
    QUERY_ANY
};

typedef std::pair< std::string, std::string >                              SourceFileKey;
typedef std::pair< std::string, std::pair< unsigned int, unsigned int > >  TargetFileKey;

static bool                                     serverInited = false;
static ServerGlob                               serverGlob;
static ClientApi                                client;
static std::map< std::string, std::string >     p4VersionCache;
static std::map< SourceFileKey, unsigned int >  sourceIdCache;
static std::map< TargetFileKey, unsigned int >  targetFileIdCache;

static const serverDepot_t serverDepots[] =
{
    { "//depot/cod2/", "" },
    { "//depot/cod2-stable/cod2/", "_stable" },
};


void Server_StrCpyFixSlashes( char *tgt, const char *src )
{
    unsigned char c;

#line 116
    assert( tgt );
    assert( src );

    do
    {
        c = *src;
        *tgt = ( c == '\\' ) ? '/' : c;
        tgt++;
        src++;
    }
    while ( c );
}


const char *Server_Checksum128ToString( const Checksum128 *crc )
{
    static char string[33];

    sprintf( string, "%08x%08x%08x%08x", crc->value[0], crc->value[1], crc->value[2], crc->value[3] );

    return string;
}


static bool Server_GetFileCrcAndLength( const char *path, unsigned int *outCrc32, Checksum128 *outCrc128, unsigned int *outLength )
{
    FILE         *fp;
    unsigned int  length;
    void         *buf;
    size_t        count;
    Checksum128   crc;

#line 147
    assert( path );

    fp = fopen( path, "rb" );
    if ( !fp )
    {
        return false;
    }

    fseek( fp, 0, SEEK_END );
    length = ftell( fp );
#line 155
    assert( static_cast< unsigned int >( ftell( fp ) ) == length );
    fseek( fp, 0, SEEK_SET );

    buf = malloc( length );
    if ( !buf )
    {
        fclose( fp );
        return false;
    }

    count = fread( buf, length, 1, fp );
    fclose( fp );

    if ( count != 1 )
    {
        free( buf );
        return false;
    }

    ProfBegin( PROF_SERVER_CHECKSUM );
    Com_BlockChecksum128( buf, length, crc.value );
    ProfEnd();

    if ( outLength )
    {
        *outLength = length;
    }

    if ( outCrc32 )
    {
        *outCrc32 = crc.value[0] ^ crc.value[1] ^ crc.value[2] ^ crc.value[3];
    }

    if ( outCrc128 )
    {
        *outCrc128 = crc;
    }

    free( buf );
    return true;
}


static bool Server_Init( void )
{
    Error e;

    if ( serverInited )
    {
        return true;
    }

    memset( &serverGlob, 0, sizeof( serverGlob ) );

    printf( "Connecting to cache servers...\n" );

    ProfBegin( PROF_SERVER_SQL );
    if ( !mysql_init( &serverGlob.mysql ) )
    {
        return false;
    }

    if ( !mysql_real_connect( &serverGlob.mysql, g_cacheSqlServer.c_str(), "assetdb", NULL, "assetdb", 0, NULL, 0 ) )
    {
        return false;
    }

    ProfEnd();

    ProfBegin( PROF_SERVER_PERFORCE );
    client.Init( &e );
    ProfEnd();
    if ( e.Test() )
    {
        return false;
    }

    p4VersionCache.clear();
    sourceIdCache.clear();
    targetFileIdCache.clear();

    serverInited = true;
    return true;
}


void Server_Shutdown( void )
{
    Error e;

    if ( !serverInited )
    {
        return;
    }

    ProfBegin( PROF_SERVER_SQL );
    mysql_close( &serverGlob.mysql );
    ProfEnd();

    ProfBegin( PROF_SERVER_PERFORCE );
    client.Final( &e );
    ProfEnd();

    serverInited = false;
}


/* Checksum over the asset name and all its keys and values. */
static void Server_AssetChecksumGet( void )
{
    std::string string;
    const char *key;
    const char *value;
    const char *buf;
    int         length;

#line 254
    assert( serverGlob.import );

    string = serverGlob.import->GetName();
    string += "\x01";

    for ( key = serverGlob.import->GetNextKey( NULL ); key; key = serverGlob.import->GetNextKey( key ) )
    {
        value = serverGlob.import->GetValue( key )->GetString();
        string += key;
        string += "\x01";
        string += value;
        string += "\x01";
    }

    buf    = string.c_str();
    length = strlen( buf ) + 1;

    ProfBegin( PROF_SERVER_CHECKSUM );
    Com_BlockChecksum128( buf, length, serverGlob.crc.value );
    ProfEnd();
}


/* QUERY_ALL: true if func accepts every row. QUERY_ANY: true if it accepts one. */
static bool Server_Query( QueryType queryType, bool ( *func )( MYSQL_ROW row ), const char *format, ... )
{
    char        query[MAX_QUERY_LEN];
    va_list     args;
    MYSQL_RES  *res;
    MYSQL_ROW   row;
    bool        stop;

#line 290
    assert( func );
    assert( format );

    va_start( args, format );
    if ( _vsnprintf( query, sizeof( query ), format, args ) == -1 )
    {
        printf( "Maximum query size exceeded." );
        return false;
    }
    va_end( args );

    ProfBegin( PROF_SERVER_SQL );

    if ( mysql_query( &serverGlob.mysql, query ) )
    {
        printf( "mysql_query error: %s\n", mysql_error( &serverGlob.mysql ) );
        ProfEnd();
        return false;
    }

    res = mysql_store_result( &serverGlob.mysql );
    if ( !res )
    {
        printf( "mysql_store_result error: %s\n", mysql_error( &serverGlob.mysql ) );
        ProfEnd();
        return false;
    }

    stop = queryType == QUERY_ANY;

    while ( ( row = mysql_fetch_row( res ) ) != NULL )
    {
        if ( func( row ) == stop )
        {
            mysql_free_result( res );
            ProfEnd();
            return stop;
        }
    }

    mysql_free_result( res );
    ProfEnd();
    return !stop;
}


static int Server_QueryAffect( const char *format, ... )
{
    char     query[MAX_QUERY_LEN];
    va_list  args;
    int      count;

#line 351
    assert( format );

    va_start( args, format );
    if ( _vsnprintf( query, sizeof( query ), format, args ) == -1 )
    {
        printf( "Maximum query size exceeded." );
        return 0;
    }
    va_end( args );

    ProfBegin( PROF_SERVER_SQL );

    if ( mysql_query( &serverGlob.mysql, query ) )
    {
        printf( "mysql_query error: %s\n", mysql_error( &serverGlob.mysql ) );
        ProfEnd();
        return 0;
    }

    count = (int)mysql_affected_rows( &serverGlob.mysql );
    ProfEnd();
    return count;
}


static bool Server_GetLastInsertId( char *resultId )
{
    MYSQL_RES *res;
    MYSQL_ROW  row;

#line 386
    assert( resultId );

    ProfBegin( PROF_SERVER_SQL );

    if ( mysql_query( &serverGlob.mysql, "SELECT LAST_INSERT_ID();" ) )
    {
        printf( "mysql_query error: %s\n", mysql_error( &serverGlob.mysql ) );
        ProfEnd();
        return false;
    }

    res = mysql_store_result( &serverGlob.mysql );
    if ( !res )
    {
        printf( "mysql_store_result error: %s\n", mysql_error( &serverGlob.mysql ) );
        ProfEnd();
        return false;
    }

    row = mysql_fetch_row( res );
    if ( !row )
    {
        mysql_free_result( res );
        ProfEnd();
        return false;
    }

    strcpy( resultId, row[0] );
    mysql_free_result( res );
    ProfEnd();
    return true;
}


static bool Server_AddSourceFile( MYSQL_ROW row )
{
    char path[MAX_PATH];

#line 429
    assert( row );

    sprintf( path, "%s%s", serverGlob.baseDir, row[0] );
    serverGlob.import->AddSourceFile( path );
    return true;
}


static bool Server_AddCachedAssetSourceFilesToImport( const char *version )
{
#line 439
    assert( version );

    return Server_Query( QUERY_ALL, Server_AddSourceFile, "SELECT sourceFiles.name FROM sourceFiles, sourceFileRefs WHERE sourceFileRefs.assetId='%s' AND sourceFileRefs.sourceFileId=sourceFiles.id;", version );
}


static void Server_BuildServerPathFromTargetFileId( char *outPath, const char *inId )
{
#line 447
    assert( outPath );
    assert( inId );

    sprintf( outPath, "%s%s", g_cacheFilePath.c_str(), inId );
}


static bool Server_FindPosInFetchedTargetIdHash( unsigned int id, unsigned int *outPosition )
{
    unsigned int position;

    for ( position = id & ( MAX_FETCHED - 1 ); serverGlob.fetchedTargetIdHash[position]; position = ( position + 0x101 ) & ( MAX_FETCHED - 1 ) )
    {
        if ( id + 1 == serverGlob.fetchedTargetIdHash[position] )
        {
            *outPosition = position;
            return true;
        }
    }

    *outPosition = position;
    return false;
}


static void Server_AddToFetchedTargetIdHash( unsigned int position, unsigned int id )
{
#line 484
    assert( serverGlob.fetchedTargetIdHash[position] == 0 );
    serverGlob.fetchedTargetIdHash[position] = id + 1;
}


static bool Server_TouchFile( const char *path )
{
    HANDLE    file;
    FILETIME  time;

    file = CreateFile( path, GENERIC_ALL, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
    if ( file == INVALID_HANDLE_VALUE )
    {
        return false;
    }

    GetSystemTimeAsFileTime( &time );
    if ( !SetFileTime( file, &time, &time, &time ) )
    {
        return false;
    }

    if ( !CloseHandle( file ) )
    {
        return false;
    }

    return true;
}


static bool Server_FetchTargetFile( MYSQL_ROW row )
{
    char          path[MAX_PATH];
    char          cachePath[MAX_PATH];
    unsigned int  id;
    unsigned int  position;
    bool          copied;

#line 526
    assert( row );
    assert( row[0] );
    assert( row[1] );

    sprintf( path, "%s%s", serverGlob.baseDir, row[0] );

    id = atoi( row[1] );
    if ( Server_FindPosInFetchedTargetIdHash( id, &position ) )
    {
        if ( !Server_TouchFile( path ) )
        {
            return false;
        }
    }
    else
    {
        Server_BuildServerPathFromTargetFileId( cachePath, row[1] );

        ProfBegin( PROF_SERVER_FILE_COPY );
        copied = CopyFile( cachePath, path, FALSE ) != 0;
        ProfEnd();

        if ( !copied )
        {
            printf( "Couldn't copy \"%s\" from server.\n", cachePath );
            return false;
        }
        if ( !Server_TouchFile( path ) )
        {
            return false;
        }

        Server_AddToFetchedTargetIdHash( position, id );
    }

    serverGlob.import->AddTargetFile( path );
    return true;
}


static bool Server_FetchCachedAssetId( const char *version )
{
#line 595
    assert( version );

    if ( !Server_Query( QUERY_ALL, Server_FetchTargetFile, "SELECT targetFiles.name, targetFiles.id, targetFiles.crc, targetFiles.length FROM targetFileRefs, targetFiles WHERE targetFileRefs.assetId='%s' AND targetFileRefs.targetFileId=targetFiles.id;", version ) )
    {
        printf( "Warning! Couldn't download cached asset (id='%s')!\n", version );
        return false;
    }

    return Server_AddCachedAssetSourceFilesToImport( version );
}


/* Keeps the result of one "p4 fstat". */
class FstatClientUser : public ClientUser
{
public:
    FstatClientUser() : m_haveRev( false ), m_change( false ) {}

    virtual void OutputStat( StrDict *varList );
    virtual void OutputError( const_char *errBuf );

    bool m_haveRev;
    bool m_change;
    char m_rev[MAX_REVISION];
    char m_depotFile[1024];
};


void FstatClientUser::OutputStat( StrDict *varList )
{
    StrPtr *haveRev;
    StrPtr *depotFile;

#line 632
    assert( varList );

    m_change = varList->GetVar( "change" ) != NULL;

    haveRev = varList->GetVar( "haveRev" );
    if ( haveRev )
    {
        m_haveRev = true;
        strcpy( m_rev, haveRev->Text() );
    }
    else
    {
        m_haveRev = false;
    }

    depotFile = varList->GetVar( "depotFile" );
#line 651
    assert( depotFile );
    strcpy( m_depotFile, depotFile->Text() );
}


void FstatClientUser::OutputError( const_char *errBuf )
{
    if ( !strstr( errBuf, "- no such file(s)." ) )
    {
        fprintf( stderr, "P4 error: %s\n", errBuf );
    }
}


/* Perforce wants its special characters as %xx. */
static void Server_EscapePerforceFilepath( const char *in, char *out )
{
    char c;

    do
    {
        c = *in;
        if ( c == '@' || c == '#' || c == '%' )
        {
            sprintf( out, "%%%02x", c );
            out += 3;
        }
        else
        {
            *out++ = c;
        }
        in++;
    }
    while ( c );
}


static bool GetLocalFileVersion( const char *path, char *replyString )
{
    unsigned int  length;
    Checksum128   crc;

    if ( !Server_GetFileCrcAndLength( path, NULL, &crc, &length ) )
    {
        return false;
    }

    sprintf( replyString, ":%s:%08x", Server_Checksum128ToString( &crc ), length );
    return true;
}


static bool Server_GetFileWriteable( const char *filename, bool *outIsWriteable )
{
    DWORD attributes;

#line 709
    assert( filename );
    assert( outIsWriteable );

    attributes = GetFileAttributes( filename );
    if ( attributes == INVALID_FILE_ATTRIBUTES )
    {
        return false;
    }

    *outIsWriteable = !( attributes & FILE_ATTRIBUTE_READONLY );
    return true;
}


static const char *Server_DepotSuffix( const char *depotFile )
{
    int i;

    for ( i = 0; i != ARRAY_COUNT( serverDepots ); i++ )
    {
        if ( !memcmp( depotFile, serverDepots[i].path, strlen( serverDepots[i].path ) ) )
        {
            return serverDepots[i].suffix;
        }
    }

    return NULL;
}


static bool Server_GetSourceFileVersion_Core( const char *filename, char *replyString )
{
    char            *argv[1];
    char             path[MAX_PATH];
    char             escaped[MAX_PATH * 3];
    FstatClientUser  ui;
    const char      *suffix;
    bool             writeable;

#line 748
    assert( filename );
    assert( replyString );

    sprintf( path, "%s%s", serverGlob.baseDir, filename );
    Server_EscapePerforceFilepath( path, escaped );
    argv[0] = escaped;

    ProfBegin( PROF_SERVER_PERFORCE );
    client.SetArgv( 1, argv );
    ui.m_haveRev = false;
    ui.m_change = false;
    client.Run( "fstat", &ui );
    ProfEnd();

    if ( !ui.m_haveRev )
    {
        return GetLocalFileVersion( path, replyString );
    }

    suffix = Server_DepotSuffix( ui.m_depotFile );
    if ( !suffix )
    {
        printf( "WARNING: Perforce file \"%s\" has depot name \"%s\" with unknown prefix.\nNew depot may need to be added to 'serverDepots' list in server.cpp\n", path, ui.m_depotFile );
        return false;
    }

    if ( ui.m_change )
    {
        return false;
    }

    if ( !Server_GetFileWriteable( path, &writeable ) )
    {
        printf( "WARNING: Perforce file \"%s\" could not be checked for attributes.\n", path );
        return false;
    }

    if ( writeable )
    {
        printf( "WARNING: Perforce file \"%s\" is locally writeable, yet not in a changelist.\nIf you make the file non-writeable again without properly reverting,\nit may cause erroneous behavior.\n", path );
        return false;
    }

    sprintf( replyString, "%s%s", ui.m_rev, suffix );
    return true;
}


static bool Server_GetSourceFileVersion( const char *filename, char *replyString )
{
    std::map< std::string, std::string >::iterator  it;

    it = p4VersionCache.find( filename );
    if ( it != p4VersionCache.end() )
    {
        strcpy( replyString, it->second.c_str() );
        return true;
    }

    if ( !Server_GetSourceFileVersion_Core( filename, replyString ) )
    {
        return false;
    }

    p4VersionCache[std::string( filename )] = std::string( replyString );
    return true;
}


static bool Server_CheckSourceFileVersion( MYSQL_ROW row )
{
    char version[MAX_REVISION];

#line 822
    assert( row );

    if ( !Server_GetSourceFileVersion( row[0], version ) )
    {
        return false;
    }

    return strcmp( version, row[1] ) ? false : true;
}


static bool Server_CheckCachedAssetId( const char *version )
{
#line 836
    assert( version );

    return Server_Query( QUERY_ALL, Server_CheckSourceFileVersion, "SELECT sourceFiles.name, sourceFiles.version FROM sourceFiles, sourceFileRefs WHERE sourceFileRefs.assetId='%s' AND sourceFileRefs.sourceFileId=sourceFiles.id;", version );
}


static bool Server_TryCachedAssetId( MYSQL_ROW row )
{
#line 843
    assert( row );

    return Server_CheckCachedAssetId( row[0] ) && Server_FetchCachedAssetId( row[0] );
}


static bool Server_GetSourceFileId( MYSQL_ROW row )
{
#line 850
    assert( row );

    strcpy( serverGlob.sourceFileId, row[0] );
    return true;
}


static bool Server_GetTargetFileId( MYSQL_ROW row )
{
#line 858
    assert( row );

    strcpy( serverGlob.targetFileId, row[0] );
    return true;
}


bool Server_SelectAsset( ConvertValue *import, int gdfVersion )
{
#line 866
    assert( import );

    if ( !Server_Init() )
    {
        printf( "Server Init Failed.\n" );
        return false;
    }

#line 874
    assert( !serverGlob.cachingAsset );

    serverGlob.import = import;
    serverGlob.gdfVersion = gdfVersion;
    Server_AssetChecksumGet();
    strcpy( serverGlob.name, import->GetName() );
    Server_StrCpyFixSlashes( serverGlob.baseDir, import->GetSourceRootDirectory() );
    Server_StrCpyFixSlashes( serverGlob.gameDir, import->GetTargetRootDirectory() );
    return true;
}


bool Server_FetchCachedAsset( void )
{
#line 892
    assert( serverInited );
    assert( !serverGlob.cachingAsset );

    return Server_Query( QUERY_ANY, Server_TryCachedAssetId, "SELECT id FROM assets WHERE name='%s' AND crc='%s' AND gameDir='%s' AND gdfVersion='%i' AND complete='1' ORDER BY id DESC;",
                         serverGlob.name, Server_Checksum128ToString( &serverGlob.crc ), serverGlob.gameDir, serverGlob.gdfVersion );
}


static void Server_AbortCachingAsset( void )
{
#line 906
    assert( serverGlob.cachingAsset );

    serverGlob.cachingAsset = false;
    printf( "WARNING! Caching aborted for this asset.\n" );

    mysql_query( &serverGlob.mysql, va( "DELETE FROM assets WHERE id='%s';", serverGlob.assetId ) );
    mysql_query( &serverGlob.mysql, va( "DELETE FROM sourceFiles WHERE assetId='%s';", serverGlob.assetId ) );
    mysql_query( &serverGlob.mysql, va( "DELETE FROM targetFileRefs WHERE assetId='%s'", serverGlob.assetId ) );

    Server_QueryAffect( "UNLOCK TABLES;" );
}


bool Server_StartCachingAsset( void )
{
    const char *checksum;
    int         count;

#line 932
    assert( serverInited );
    assert( !serverGlob.cachingAsset );

    serverGlob.cachingAsset = true;
    checksum = Server_Checksum128ToString( &serverGlob.crc );

    Server_QueryAffect( "LOCK TABLES assets WRITE, sourceFiles WRITE, sourceFileRefs WRITE, targetFiles WRITE, targetFileRefs WRITE;" );

    count = Server_QueryAffect( "INSERT INTO assets (id, name, crc, gameDir, addedWhen, gdfVersion, complete) VALUES (DEFAULT, '%s', '%s', '%s', NOW(), '%i', '0');",
                                serverGlob.name, checksum, serverGlob.gameDir, serverGlob.gdfVersion );

    serverGlob.sourceFileRefs = "INSERT INTO sourceFileRefs ( assetId, sourceFileId ) VALUES ";
    serverGlob.sourceFileRefCount = 0;
    serverGlob.targetFileRefs = "INSERT INTO targetFileRefs ( assetId, targetFileId ) VALUES ";
    serverGlob.targetFileRefCount = 0;

    if ( count == 1 && Server_GetLastInsertId( serverGlob.assetId ) )
    {
        return true;
    }

    serverGlob.cachingAsset = false;
    Server_QueryAffect( "UNLOCK TABLES;" );
    return false;
}


bool Server_AddSourceToAsset( const char *filename )
{
    char                                               name[MAX_PATH];
    char                                               version[MAX_REVISION];
    SourceFileKey                                      key;
    std::map< SourceFileKey, unsigned int >::iterator  it;

#line 967
    assert( serverGlob.cachingAsset );
    assert( filename );

    Server_StrCpyFixSlashes( name, filename );

    if ( !Server_GetSourceFileVersion( name, version ) )
    {
        goto abort;
    }

    key = SourceFileKey( name, version );
    it = sourceIdCache.find( key );
    if ( it != sourceIdCache.end() )
    {
        sprintf( serverGlob.sourceFileId, "%u", it->second );
    }
    else
    {
        if ( !Server_Query( QUERY_ANY, Server_GetSourceFileId, "SELECT id FROM sourceFiles WHERE name='%s' AND version='%s'", name, version ) )
        {
            if ( Server_QueryAffect( "INSERT INTO sourceFiles ( id, name, version ) VALUES ( DEFAULT, '%s', '%s' );", name, version ) != 1
                 || !Server_GetLastInsertId( serverGlob.sourceFileId ) )
            {
                goto abort;
            }
        }

        sourceIdCache[key] = atoi( serverGlob.sourceFileId );
    }

    if ( serverGlob.sourceFileRefCount )
    {
        serverGlob.sourceFileRefs += ",";
    }

    serverGlob.sourceFileRefs += va( "('%s','%s')", serverGlob.assetId, serverGlob.sourceFileId );
    serverGlob.sourceFileRefCount++;
    return true;

abort:
    Server_AbortCachingAsset();
    return false;
}


bool Server_AddTargetToAsset( const char *filename )
{
    char                                               name[MAX_PATH];
    char                                               path[MAX_PATH];
    char                                               cachePath[MAX_PATH];
    unsigned int                                       crc;
    unsigned int                                       length;
    bool                                               copied;
    TargetFileKey                                      key;
    std::map< TargetFileKey, unsigned int >::iterator  it;

#line 1026
    assert( serverInited );
    assert( serverGlob.cachingAsset );
    assert( filename );

    Server_StrCpyFixSlashes( name, filename );
    sprintf( path, "%s%s", serverGlob.baseDir, name );

    if ( !Server_GetFileCrcAndLength( path, &crc, NULL, &length ) )
    {
        goto abort;
    }

    key = TargetFileKey( name, std::pair< unsigned int, unsigned int >( crc, length ) );
    it = targetFileIdCache.find( key );
    if ( it != targetFileIdCache.end() )
    {
        sprintf( serverGlob.targetFileId, "%u", it->second );
    }
    else
    {
        if ( !Server_Query( QUERY_ANY, Server_GetTargetFileId, "SELECT id FROM targetFiles WHERE name='%s' AND gameDir='%s' AND crc='%08x' AND length='%i'", name, serverGlob.gameDir, crc, length ) )
        {
            if ( Server_QueryAffect( "INSERT INTO targetFiles (id, name, gameDir, crc, length ) VALUES (DEFAULT, '%s', '%s', '%08x', '%i' );", name, serverGlob.gameDir, crc, length ) != 1
                 || !Server_GetLastInsertId( serverGlob.targetFileId ) )
            {
                goto abort;
            }

            Server_BuildServerPathFromTargetFileId( cachePath, serverGlob.targetFileId );

            ProfBegin( PROF_SERVER_FILE_COPY );
            copied = CopyFile( path, cachePath, FALSE ) != 0;
            ProfEnd();

            if ( !copied )
            {
                goto abort;
            }
        }

        targetFileIdCache[key] = atoi( serverGlob.targetFileId );
    }

    if ( serverGlob.targetFileRefCount )
    {
        serverGlob.targetFileRefs += ",";
    }

    serverGlob.targetFileRefs += va( "('%s','%s')", serverGlob.assetId, serverGlob.targetFileId );
    serverGlob.targetFileRefCount++;
    return true;

abort:
    Server_AbortCachingAsset();
    return false;
}


bool Server_FinishCachingAsset( void )
{
#line 1088
    assert( serverInited );
    assert( serverGlob.cachingAsset );

    if ( serverGlob.sourceFileRefCount )
    {
        serverGlob.sourceFileRefs += ";";
        if ( Server_QueryAffect( "%s", serverGlob.sourceFileRefs.c_str() ) != serverGlob.sourceFileRefCount )
        {
            Server_AbortCachingAsset();
            return false;
        }
    }

    if ( serverGlob.targetFileRefCount )
    {
        serverGlob.targetFileRefs += ";";
        if ( Server_QueryAffect( "%s", serverGlob.targetFileRefs.c_str() ) != serverGlob.targetFileRefCount )
        {
            Server_AbortCachingAsset();
            return false;
        }
    }

    if ( Server_QueryAffect( "UPDATE assets SET complete='1' WHERE id='%s';", serverGlob.assetId ) != 1 )
    {
        Server_AbortCachingAsset();
        return false;
    }

    Server_QueryAffect( "UNLOCK TABLES;" );
    serverGlob.cachingAsset = false;
    return true;
}
