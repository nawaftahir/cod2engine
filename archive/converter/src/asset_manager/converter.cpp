#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <conio.h>
#include <direct.h>
#include <shellapi.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include <map>
#include <set>

#include "converter.h"
#include "ConvertValue.h"
#include "Type.h"
#include "TypeData.h"
#include "TypeMap.h"
#include "ValueData.h"
#include "ValueMap.h"
#include "ValueStruct.h"
#include "md4.h"
#include "parser.h"
#include "server.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"


#define BUFFER_LEN   2048
#define STAGE_COUNT  2

struct StringList
{
    int    num;
    int    len;
    char  *names[1];
};


/* What a file in the target cache says about the converted file. */
struct TargetFileInfo_t
{
    std::string   file;
    std::string   key;
    int           size;
    unsigned int  checksum;
    int           version;
};


class ConvertValueImpl;

static const char *g_stage0Gdfs[] =
{
    "input.gdf",
    "light.gdf",
    "locdmgtable.gdf",
    "material.gdf",
    "rumble.gdf",
    "sample.gdf",
    "xanim.gdf",
    "xmodel.gdf",
    "xmodelalias.gdf",
    "bulletweapon.gdf",
    "grenadeweapon.gdf",
    "projectileweapon.gdf",
    "turretweapon.gdf",
    "vehicle.gdf",
    "vehicleweapon.gdf",
    "character.gdf",
    "aitype.gdf",
    "mptype.gdf",
    NULL
};

static ConvertValueImpl  *g_valueHead = NULL;
bool                      g_bPause = false;

static const char *g_stage1Gdfs[] =
{
    NULL
};

static const char **g_stageGdfs[STAGE_COUNT] =
{
    g_stage0Gdfs,
    g_stage1Gdfs
};

static std::string  g_baseGameSrcCachePath;
static std::string  g_baseGameTgtCachePath;
static std::string  g_singleGdt;
static std::string  g_singleName;
std::string         g_singleType;
static std::string  g_sourceCacheName;
static std::string  g_targetCacheName;
static std::string  g_debugCacheName;

static int          g_bVerbose = 0;
static int          g_bClean = 0;
static bool         g_abort = false;
static bool         g_saveSourceFilesCache = false;
static bool         g_saveTargetFilesCache = false;
static bool         g_saveDebugFilesCache = false;
static bool         g_preprocess = false;
static bool         g_neverAbort = false;
static bool         g_singleFile = false;
static bool         g_single = false;
static bool         g_serverCacheUse = false;
static bool         g_serverCacheUpload = false;
bool                g_singleAsset = false;
static int          g_stage = 0;
static StringList  *g_newSourceFiles = NULL;
static bool         g_cacheEntry = false;
static int          g_errorCount = 0;

static std::map< std::string, VariableList * >           g_typeLists;
static std::map< std::string, VariableList * >           g_cacheTypeLists;
static std::map< std::string, std::set< std::string > >  g_referencedEntries;
static std::map< std::string, char >                     g_convertEntries;    /* 0: done, 1: to convert, 2: failed or conflict */
static std::map< std::string, int >                      g_timeEntries;
static std::map< std::string, StringList * >             g_sourceFilesCache;
static std::map< std::string, StringList * >             g_targetFilesCache;
static std::map< std::string, StringList * >             g_debugFilesCache;
static std::set< std::string >                           g_newTargetFiles;
static std::set< std::string >                           g_newDebugFiles;
static std::set< std::string >                           g_newGdts;


class ConvertInfo
{
public:
    void  UpdateRefToTargetFiles( void );
    void  RemoveRefToTargetFiles( std::string name, std::map< std::string, StringList * > *cache, bool *save );
    bool  UpToDate( void );
    bool  ConvertAsset( void );

    ConvertFunc                 Convert;
    std::string                 m_SourceDirectory;
    std::vector< std::string >  m_TargetDirectory;
    std::vector< std::string >  m_RelativeTargetDirectory;
    Variable                   *m_entry;
    bool                        m_versionChanged;
    VariableList               *m_cachedScope;
    std::string                 m_gdfName;
    int                         m_version;
    bool                        m_marked;
    VariableList               *m_scope;
    bool                        m_error;
};


class ConvertValueImpl : public ConvertValue
{
public:
    virtual const char    *GetName( void );
    virtual int            GetVerbose( void ) { return g_bVerbose; }
    virtual const char    *GetSourceDirectory( void );
    virtual const char    *GetTargetDirectory( unsigned int index );
    virtual const char    *GetRelativeTargetDirectory( unsigned int index );
    virtual const char    *GetSourceRootDirectory( void );
    virtual const char    *GetTargetRootDirectory( void );
    virtual const char    *GetNextKey( const char *name );
    virtual ConvertValue  *GetValue( const char *name );
    virtual bool           IsPrimType( void );
    virtual const char    *GetString( void );
    virtual int            GetInteger( void );
    virtual float          GetFloat( void );
    virtual void           AddTargetFile( const char *fileName );
    virtual void           AddSourceFile( const char *fileName );
    virtual int            GetPrimType( void );
    virtual const char    *GetTargetPlatformRootDirectory( void );
    virtual void           AddDebugFile( const char *fileName );
    virtual int            GetPlatform( void );

    void                   SetVariable( Variable *var );
    Variable              *GetVariable( const char *name );
    void                   Error( const char *message );
    void                   RecordTargetFile( std::string relFileName );
    void                   RecordTargetFiles( void );

    Variable          *m_var;
    VariableList      *m_scope;
    std::string        m_string;
    ConvertValueImpl  *m_next;
    ConvertInfo       *m_info;
};


static std::map< std::string, bool >  directories;


static void Finish( void );
static void DeleteTargetFileInfo( std::string reltrgfilename );


const char *ConvertValueImpl::GetName( void )
{
    const char *colon;

    colon = strchr( m_var->m_name.c_str(), ':' );

    if ( colon )
    {
        return colon + 1;
    }

    return m_var->m_name.c_str();
}


const char *ConvertValueImpl::GetSourceDirectory( void )
{
    return m_info->m_SourceDirectory.c_str();
}


const char *ConvertValueImpl::GetTargetDirectory( unsigned int index )
{
#line 238
    assert( index < m_info->m_TargetDirectory.size() );
    return m_info->m_TargetDirectory[index].c_str();
}


const char *ConvertValueImpl::GetRelativeTargetDirectory( unsigned int index )
{
    assert( index < m_info->m_RelativeTargetDirectory.size() );
    return m_info->m_RelativeTargetDirectory[index].c_str();
}


const char *ConvertValueImpl::GetSourceRootDirectory( void )
{
    return g_basedir.c_str();
}


const char *ConvertValueImpl::GetTargetRootDirectory( void )
{
    return g_gamedir.c_str();
}


const char *ConvertValueImpl::GetTargetPlatformRootDirectory( void )
{
    return g_gamedir.c_str();
}


void ConvertValueImpl::SetVariable( Variable *var )
{
    Type *type;

    m_var = var;
    type  = var->m_type;
#line 271
    assert( type );

    if ( type->CastTypeData() )
    {
        m_scope = ( (ValueData *)m_var->m_value )->m_list;
    }
    else if ( type->CastTypeStruct() )
    {
        m_scope = &( (ValueStruct *)m_var->m_value )->m_list;
    }
    else if ( type->CastTypeMap() )
    {
        m_scope = &( (ValueMap *)m_var->m_value )->m_list;
    }
    else
    {
        m_scope = NULL;
    }
}


Variable *ConvertValueImpl::GetVariable( const char *name )
{
    Type     *type;
    Variable *var;

    type = m_var->m_type;
#line 299
    assert( type );

    if ( !m_scope )
    {
        return NULL;
    }

    if ( !name )
    {
        var = &m_scope->m_head;
    }
    else
    {
        var = m_scope->GetVariable( name );
    }

    return var;
}


const char *ConvertValueImpl::GetNextKey( const char *name )
{
    Variable *var;

    var = GetVariable( name );
    if ( !var )
    {
        return NULL;
    }

    do
    {
        var = var->m_next;
        if ( var == &m_scope->m_head )
        {
            return NULL;
        }
    }
    while ( !var->HasValue() );

    return var->m_name.c_str();
}


ConvertValue *ConvertValueImpl::GetValue( const char *name )
{
    Variable         *var;
    ConvertValueImpl *data;

    var = GetVariable( name );
    if ( !var )
    {
        return NULL;
    }

    data = new ConvertValueImpl;
    data->m_next = g_valueHead;
    data->SetVariable( var );
    data->m_info = m_info;
    g_valueHead = data;

    return data;
}


bool ConvertValueImpl::IsPrimType( void )
{
    Type *type;

#line 346
    assert( m_var );

    type = m_var->m_type;
    assert( type );

    if ( type->CastTypeData() )
    {
        return false;
    }
    else if ( type->CastTypeStruct() )
    {
        return false;
    }
    else if ( type->CastTypeMap() )
    {
        return false;
    }

    return true;
}


int ConvertValueImpl::GetPrimType( void )
{
    Type *type;

#line 367
    assert( m_var );

    assert( IsPrimType() );

    type = m_var->m_type;
    assert( type );

    if ( type->CastTypeInteger() )
    {
        return 1;
    }
    if ( type->CastTypeFloat() )
    {
        return 2;
    }
    return 0;
}


int ConvertValueImpl::GetPlatform( void )
{
    return g_platform;
}


const char *ConvertValueImpl::GetString( void )
{
    if ( !m_var )
    {
        return NULL;
    }

#line 398
    assert( m_var->m_value );
    m_string = m_var->m_value->CastString();
    return m_string.c_str();
}


int ConvertValueImpl::GetInteger( void )
{
    std::string value;

    if ( !m_var )
    {
        return 0;
    }
#line 410
    assert( m_var->m_value );
    value = m_var->m_value->CastString();
    return atoi( value.c_str() );
}


float ConvertValueImpl::GetFloat( void )
{
    std::string value;

    if ( !m_var )
    {
        return 0.0f;
    }
#line 422
    assert( m_var->m_value );
    value = m_var->m_value->CastString();
    return (float)atof( value.c_str() );
}


static void CreatePath( std::string dir, std::string path )
{
    int  i;
    int  len;
    char c;

    ProfBegin( PROF_MKDIR );

    if ( directories.find( dir ) == directories.end() )
    {
        directories[dir] = true;
        _mkdir( dir.c_str() );
    }

    len = path.length();
    for ( i = 0; i < len; i++ )
    {
        c = path[i];

        if ( c == '\\' || c == '/' )
        {
            if ( directories.find( dir ) == directories.end() )
            {
                directories[dir] = true;
                _mkdir( dir.c_str() );
            }
            if ( i == len - 1 )
            {
                ProfEnd();
                return;
            }
        }
        else if ( c == '.' )
        {
            ProfEnd();
            return;
        }

        dir += c;
    }

    if ( directories.find( dir ) == directories.end() )
    {
        directories[dir] = true;
        _mkdir( dir.c_str() );
    }

    ProfEnd();
}


static void CreateCanonicalFilename( char *dest, const char *src, int count )
{
    char c;

#line 485
    assert( count );

    do
    {
        do
        {
            c = *src++;
        }
        while ( c == '\\' || c == '/' );

        while ( (unsigned char)c >= ' ' )
        {
            *dest++ = tolower( c );
            count--;
#line 500
            assert( count );

            if ( c == '/' )
            {
                break;
            }

            c = *src++;
            if ( c == '\\' )
            {
                c = '/';
            }
        }
    }
    while ( c );

    *dest = 0;
}


static void LogError( void )
{
    char c;

    g_errorCount++;

    if ( g_preprocess )
    {
        Finish();
        exit( 0 );
    }

    if ( g_neverAbort || g_abort )
    {
        return;
    }

    printf( "\nContinue? ( (y)es / (n)o / yes (a)ll )\n" );
    fflush( stdout );

    for ( ;; )
    {
        ProfPause();
        c = _getch();
        ProfResume();

        switch ( c )
        {
        case 'y':
        case 'Y':
            printf( "continuing...\n" );
            fflush( stdout );
            return;

        case 'n':
        case 'N':
            printf( "aborting...\n" );
            fflush( stdout );
            g_abort = true;
            return;

        case 'a':
        case 'A':
            printf( "continuing all...\n" );
            fflush( stdout );
            g_neverAbort = true;
            return;
        }
    }
}


static void Error( const char *message )
{
    if ( g_cacheEntry )
    {
        return;
    }

    printf( "\n************ ERROR ************\n" );
    printf( "%s", message );
    LogError();
}


void ConvertValueImpl::Error( const char *message )
{
    printf( "\n************ ERROR ************\n" );
    printf( "%s", message );
    m_info->m_error = true;
}


void AddCacheFile( StringList **list, const char *name, bool checkDuplicate )
{
    StringList *oldList;
    StringList *newList;
    int         size;
    int         headerSize;
    int         stringSize;
    int         delta;
    char       *strings;
    int         i;

    ProfBegin( PROF_CACHE_FILE );

    oldList = *list;
    if ( !oldList )
    {
        size = sizeof( StringList ) + strlen( name ) + 1;
        newList = (StringList *)malloc( size );
        newList->len = size;
        newList->num = 1;
        strings = (char *)&newList->names[1];
        strcpy( strings, name );
        newList->names[0] = strings;
    }
    else
    {
        if ( checkDuplicate )
        {
            for ( i = oldList->num - 1; i >= 0; i-- )
            {
                if ( !strcmp( oldList->names[i], name ) )
                {
                    ProfEnd();
                    return;
                }
            }
        }

        size = oldList->len + sizeof( char * ) + strlen( name ) + 1;
        newList = (StringList *)malloc( size );
        newList->num = oldList->num + 1;
        newList->len = size;

        headerSize = sizeof( StringList ) + ( oldList->num - 1 ) * sizeof( char * );
        stringSize = oldList->len - headerSize;
        memcpy( &newList->names[newList->num], &oldList->names[oldList->num], stringSize );
        strings = (char *)&newList->names[newList->num] + stringSize;
        delta = (char *)newList - (char *)oldList + sizeof( char * );

        for ( i = oldList->num - 1; i >= 0; i-- )
        {
            newList->names[i] = oldList->names[i] + delta;
        }

        strcpy( strings, name );
        newList->names[newList->num - 1] = strings;
        free( oldList );
    }

    *list = newList;
    ProfEnd();
}


static void ClearCacheFiles( std::map< std::string, StringList * > *cache )
{
    std::map< std::string, StringList * >::iterator it;

    for ( it = cache->begin(); it != cache->end(); it++ )
    {
        if ( it->second )
        {
            free( it->second );
        }
    }

    cache->clear();
}


static void RemoveSourceCacheFile( std::string name )
{
    std::map< std::string, StringList * >::iterator it;

    ProfBegin( PROF_STL_FIND );
    it = g_sourceFilesCache.find( name );
    if ( it == g_sourceFilesCache.end() )
    {
        ProfEnd();
        return;
    }
    ProfEnd();

    if ( it->second )
    {
        free( it->second );
    }

    g_saveSourceFilesCache = true;
    g_sourceFilesCache.erase( name );
}


static void LoadCacheFiles( std::map< std::string, StringList * > *cache, std::string fileName )
{
    std::string  name;
    std::string  relfilename;
    FILE        *f;
    int          fileLen;
    int          num;
    int          len;
    char        *buf;
    char        *text;
    const char  *token;
    char        *names;
    StringList  *list;
    int          i;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "rb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    ProfBegin( PROF_FILE_SEEK );
    fseek( f, 0, SEEK_END );
    fileLen = ftell( f );
    if ( fileLen <= 0 )
    {
        ProfEnd();
        ProfBegin( PROF_FILE_OPEN );
        fclose( f );
        ProfEnd();
        return;
    }
    fseek( f, 0, SEEK_SET );
    ProfEnd();

    buf  = (char *)malloc( fileLen + 1 );
    text = buf;

    ProfBegin( PROF_FILE_READ );
    if ( fread( buf, 1, fileLen, f ) != fileLen )
    {
        ProfEnd();
        free( buf );
        Error( va( "Short read in LoadCacheFiles\n" ) );
        ProfBegin( PROF_FILE_OPEN );
        fclose( f );
        ProfEnd();
        return;
    }
    ProfEnd();

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();

    buf[fileLen] = 0;

    for ( token = COM_Parse( &text ); text; token = COM_Parse( &text ) )
    {
        name = token;

        num = atoi( COM_Parse( &text ) );
        if ( !num )
        {
            ( *cache )[name] = NULL;
        }
        else
        {
            len = atoi( COM_Parse( &text ) );

            list = (StringList *)malloc( len );
            list->num = num;
            names = (char *)&list->names[num];

            for ( i = 0; i < num; i++ )
            {
                token = COM_Parse( &text );

                if ( token[0] && token[1] == ':' )
                {
                    relfilename = MakeRelativePath( g_basedir, token );
                    token = relfilename.c_str();
                    g_saveSourceFilesCache = true;
                    g_saveTargetFilesCache = true;
                }

                strcpy( names, token );
                list->names[i] = names;
                names += strlen( names ) + 1;
            }

            list->len = names - (char *)list;
#line 792
            assert( list->len <= len );

            ( *cache )[name] = list;
        }
    }

    free( buf );
}


static void SaveCacheFiles( std::map< std::string, StringList * > *cache, std::string fileName )
{
    std::string                                      escaped;
    FILE                                            *f;
    std::map< std::string, StringList * >::iterator  it;
    StringList                                      *list;
    int                                              i;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "wb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    for ( it = cache->begin(); it != cache->end(); it++ )
    {
        list = it->second;

        if ( !list )
        {
            ProfBegin( PROF_FILE_WRITE );
            fprintf( f, "\"%s\" 0\n", it->first.c_str() );
            ProfEnd();
        }
        else
        {
#line 825
            assert( list->num );

            escaped = ConvertToFileFormat( it->first );

            ProfBegin( PROF_FILE_WRITE );
            fprintf( f, "\"%s\" %d %d", escaped.c_str(), list->num, list->len );
            ProfEnd();

            for ( i = 0; i < list->num; i++ )
            {
                escaped = ConvertToFileFormat( list->names[i] );

                ProfBegin( PROF_FILE_WRITE );
                fprintf( f, " \"%s\"", escaped.c_str() );
                ProfEnd();
            }

            ProfBegin( PROF_FILE_WRITE );
            fprintf( f, "\n" );
            ProfEnd();
        }
    }

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();
}


static std::string GetFilePath( const char *fileName )
{
    char buf[BUFFER_LEN];
    int  len;

    len = strlen( fileName ) - 1;

    while ( len >= 0 && fileName[len] != '\\' && fileName[len] != '/' )
    {
        len--;
    }

    len++;
    memcpy( buf, fileName, len );
    buf[len] = 0;

    return std::string( buf );
}


static bool IsWildcardFile( const char *fileName )
{
    return fileName[strlen( fileName ) - 1] == '*';
}


static void DeleteFileTargetFile( std::string relFileName )
{
    std::string  fullName;
    char         buf[1024];
    char        *out;
    const char  *in;
    char         c;

    fullName = g_basedir + relFileName;
    DeleteFile( fullName.c_str() );

#line 886
    assert( g_platform != CONVERTER_PLATFORM_NOT_SET );

    if ( g_platform == CONVERTER_PLATFORM_XENON )
    {
        in = relFileName.c_str();

        for ( ;; )
        {
            if ( !*in )
            {
                return;
            }
            c = *in++;
            if ( c == '\\' || c == '/' )
            {
                break;
            }
        }

        for ( out = buf; ; in++, out++ )
        {
            c = *in;
            if ( c == '/' )
            {
                c = '\\';
            }
            *out = c;
            if ( !c )
            {
                break;
            }
        }

        ShellExecute( NULL, "open", "xenon_deletefile.bat", buf, NULL, SW_HIDE );
    }
}


static void DeleteFileWildcard( const char *relfilename )
{
    std::string                                                 reltrgfilename;
    std::string                                                 dir;
    std::string                                                 name;
    std::string                                                 fullName;
    WIN32_FIND_DATA                                             findData;
    HANDLE                                                      find;
    std::map< std::string, std::set< std::string > >::iterator  iter;

    fullName = g_basedir + relfilename;

    if ( IsWildcardFile( relfilename ) )
    {
        ProfBegin( PROF_FILE_WILDCARD );
        find = FindFirstFile( fullName.c_str(), &findData );
        ProfEnd();

        if ( find != INVALID_HANDLE_VALUE )
        {
            dir = GetFilePath( relfilename );

            for ( ;; )
            {
                name = dir + findData.cFileName;

                ProfBegin( PROF_STL_FIND );
                iter = g_referencedEntries.find( name );
                if ( iter != g_referencedEntries.end() )
                {
#line 947
                    assert( iter->second.size() );
                }
                else
                {
                    ProfEnd();
                    ProfBegin( PROF_FILE_DELETE );
                    DeleteFileTargetFile( name );
                }
                ProfEnd();

                ProfBegin( PROF_FILE_WILDCARD );
                if ( !FindNextFile( find, &findData ) )
                {
                    FindClose( find );
                    ProfEnd();
                    break;
                }
                ProfEnd();
            }
        }
    }
    else
    {
        ProfBegin( PROF_STL_FIND );
#line 972
        assert( g_referencedEntries.find(relfilename) == g_referencedEntries.end() );
        ProfEnd();

        ProfBegin( PROF_FILE_DELETE );
        DeleteFileTargetFile( relfilename );
        ProfEnd();
    }
}


static void AddCacheFileToLists( const char *fileName, std::set< std::string > *files, bool isTarget )
{
    std::string relfilename;
    char        buf[BUFFER_LEN];

    ProfBegin( PROF_REL_FILENAME );
    relfilename = MakeRelativePath( g_basedir, fileName );
    ProfEnd();

    if ( relfilename.empty() )
    {
        Error( va( "file '%s' is not under '%s'\n", fileName, g_basedir.c_str() ) );
        return;
    }

    if ( isTarget )
    {
        CreatePath( g_baseGameTgtCachePath, relfilename + "." );
    }

    CreatePath( g_basedir, relfilename + "." );

    CreateCanonicalFilename( buf, relfilename.c_str(), sizeof( buf ) );
    files->insert( buf );
}


void ConvertValueImpl::AddTargetFile( const char *fileName )
{
    AddCacheFileToLists( fileName, &g_newTargetFiles, true );
}


void ConvertValueImpl::AddDebugFile( const char *fileName )
{
    AddCacheFileToLists( fileName, &g_newDebugFiles, false );
}


static int GetFileTime( std::string fileName )
{
    std::map< std::string, int >::iterator  it;
    struct _stat                            st;
    int                                     time;

    ProfBegin( PROF_STL_FIND );
    it = g_timeEntries.find( fileName.c_str() );
    if ( it != g_timeEntries.end() )
    {
        ProfEnd();
        return it->second;
    }
    ProfEnd();

    ProfBegin( PROF_FILE_TIME );
    time = _stat( fileName.c_str(), &st ) ? 0 : st.st_mtime;
    ProfEnd();

    g_timeEntries[fileName] = time;

    return time;
}


void ConvertValueImpl::AddSourceFile( const char *fileName )
{
    std::string      dir;
    std::string      name;
    std::string      relfilename;
    char             buf[BUFFER_LEN];
    WIN32_FIND_DATA  findData;
    HANDLE           find;
    struct _stat     st;

    ProfBegin( PROF_REL_FILENAME );
    relfilename = MakeRelativePath( g_basedir, fileName );
    ProfEnd();

    if ( relfilename.empty() )
    {
        Error( va( "file '%s' is not under '%s'\n", fileName, g_basedir.c_str() ) );
        return;
    }

    CreateCanonicalFilename( buf, relfilename.c_str(), sizeof( buf ) );
    AddCacheFile( &g_newSourceFiles, buf, true );

    if ( IsWildcardFile( relfilename.c_str() ) )
    {
        ProfBegin( PROF_FILE_WILDCARD );
        find = FindFirstFile( fileName, &findData );
        ProfEnd();

        if ( find != INVALID_HANDLE_VALUE )
        {
            dir = GetFilePath( relfilename.c_str() );

            for ( ;; )
            {
                name = dir + findData.cFileName;
                CreateCanonicalFilename( buf, name.c_str(), sizeof( buf ) );
                AddCacheFile( &g_newSourceFiles, buf, true );

                ProfBegin( PROF_FILE_WILDCARD );
                if ( !FindNextFile( find, &findData ) )
                {
                    FindClose( find );
                    ProfEnd();
                    break;
                }
                ProfEnd();
            }

            return;
        }
    }
    else if ( !_stat( fileName, &st ) )
    {
        return;
    }

    Error( va( "Could not find source file '%s'\n", fileName ) );
}


static void AddRefToTargetFilesInternal( StringList *list, std::string name )
{
    std::string  reltrgfilename;
    std::string  cachefilename;
    int          i;

    if ( !list )
    {
        return;
    }

#line 1102
    assert( list->num );

    for ( i = list->num - 1; i >= 0; i-- )
    {
        if ( list->names[i][0] )
        {
            g_referencedEntries[ list->names[i] ].insert( name );
        }
    }
}


static void FilterTargetFiles( std::string name, std::map< std::string, StringList * > *cache, std::set< std::string > *files, bool *save )
{
    std::string                                      reltrgfilename;
    std::map< std::string, StringList * >::iterator  it;
    StringList                                      *list;
    const char                                      *filename;
    bool                                             notFound;
    int                                              i;

    ProfBegin( PROF_STL_FIND );
    it = cache->find( name );
    if ( it == cache->end() )
    {
        ProfEnd();
        return;
    }
    ProfEnd();

    list = it->second;
    if ( !list )
    {
        return;
    }

#line 1137
    assert( list->num );

    for ( i = 0; i < list->num; i++ )
    {
        filename = list->names[i];
        if ( filename[0] )
        {
            ProfBegin( PROF_STL_FIND );
            notFound = files->find( filename ) == files->end();
            ProfEnd();

            if ( !notFound )
            {
                *save = true;
                list->names[i] = "";
            }
        }
    }
}


void ConvertInfo::RemoveRefToTargetFiles( std::string name, std::map< std::string, StringList * > *cache, bool *save )
{
    std::string                                                 reltrgfilename;
    std::map< std::string, StringList * >::iterator             it;
    StringList                                                 *list;
    const char                                                 *filename;
    int                                                         i;
    std::map< std::string, std::set< std::string > >::iterator  ref;

    ProfBegin( PROF_STL_FIND );
    it = cache->find( name );
    if ( it == cache->end() )
    {
        ProfEnd();
        return;
    }
    ProfEnd();

    list = it->second;
    *save = true;
    cache->erase( name );

    if ( !list )
    {
        return;
    }

#line 1184
    assert( list->num );

    for ( i = 0; i < list->num; i++ )
    {
        filename = list->names[i];
        if ( !filename[0] )
        {
            continue;
        }

        UpdateRefToTargetFiles();

        ProfBegin( PROF_STL_FIND );
        ref = g_referencedEntries.find( filename );
        if ( ref != g_referencedEntries.end() )
        {
            ProfEnd();

            ref->second.erase( name );
            if ( ref->second.size() )
            {
                continue;
            }

            g_referencedEntries.erase( filename );
        }
        else
        {
            ProfEnd();
        }

        DeleteFileWildcard( filename );
        DeleteTargetFileInfo( filename );
    }

    free( list );
}


static void SetTargetFiles( std::string name, std::set< std::string > *files, bool *save, std::map< std::string, StringList * > *cache, bool keepEmpty )
{
    std::set< std::string >::iterator  it;
    StringList                       **list;

    *save = true;
    ( *cache )[name] = NULL;

    ProfBegin( PROF_STL_FIND );
    list = &cache->find( name )->second;
    ProfEnd();

    ProfBegin( PROF_REF_COUNT );
    for ( it = files->begin(); it != files->end(); it++ )
    {
        AddCacheFile( list, it->c_str(), false );
        AddRefToTargetFilesInternal( *list, name );
    }
    ProfEnd();

    if ( !keepEmpty && !*list )
    {
        cache->erase( name );
    }
}


void ConvertInfo::UpdateRefToTargetFiles( void )
{
    std::map< std::string, StringList * >::iterator it;

    if ( m_marked )
    {
        return;
    }

    m_marked = true;

    ProfBegin( PROF_REF_COUNT );

    for ( it = g_targetFilesCache.begin(); it != g_targetFilesCache.end(); it++ )
    {
        AddRefToTargetFilesInternal( it->second, it->first );
    }

    for ( it = g_debugFilesCache.begin(); it != g_debugFilesCache.end(); it++ )
    {
        AddRefToTargetFilesInternal( it->second, it->first );
    }

    ProfEnd();
}


static bool ReadTargetFileInfo( std::string reltrgfilename, TargetFileInfo_t *info )
{
    std::string  fileName;
    FILE        *f;
    int          count;
    char         fileBuf[BUFFER_LEN];
    char         keyBuf[BUFFER_LEN];

    if ( IsWildcardFile( reltrgfilename.c_str() ) )
    {
        reltrgfilename = reltrgfilename.substr( 0, reltrgfilename.length() - 1 );
#line 1269
        assert( !IsWildcardFile( reltrgfilename.c_str() ) );
    }

    fileName = g_baseGameTgtCachePath + reltrgfilename;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "rb" );
    ProfEnd();

    if ( !f )
    {
        return false;
    }

    info->size     = 0;
    info->checksum = 0;
    info->version  = 0;

    fileBuf[0] = 0;
    keyBuf[0]  = 0;

    ProfBegin( PROF_FILE_READ );
    count = fscanf( f, "%s%s%d%u%d", fileBuf, keyBuf, &info->size, &info->checksum, &info->version );
    ProfEnd();

    if ( count != 5 )
    {
        return false;
    }

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();

#line 1297
    assert( strlen(fileBuf) < BUFFER_LEN );
    assert( strlen(keyBuf) < BUFFER_LEN );

    info->file = fileBuf;
    info->key  = keyBuf;

    return true;
}


static void WriteTargetFileInfo( std::string reltrgfilename, TargetFileInfo_t *info )
{
    std::string  fileName;
    FILE        *f;

    if ( IsWildcardFile( reltrgfilename.c_str() ) )
    {
        reltrgfilename = reltrgfilename.substr( 0, reltrgfilename.length() - 1 );
#line 1313
        assert( !IsWildcardFile( reltrgfilename.c_str() ) );
    }

    fileName = g_baseGameTgtCachePath + reltrgfilename;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "wb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    ProfBegin( PROF_FILE_WRITE );
    fprintf( f, "%s\n%s\n%d\n%u\n%d\n", info->file.c_str(), info->key.c_str(), info->size, info->checksum, info->version );
    ProfEnd();

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();
}


static void DeleteTargetFileInfo( std::string reltrgfilename )
{
    std::string fileName;

    if ( IsWildcardFile( reltrgfilename.c_str() ) )
    {
        reltrgfilename = reltrgfilename.substr( 0, reltrgfilename.length() - 1 );
#line 1340
        assert( !IsWildcardFile( reltrgfilename.c_str() ) );
    }

    fileName = g_baseGameTgtCachePath + reltrgfilename;

    ProfBegin( PROF_FILE_DELETE );
    DeleteFile( fileName.c_str() );
    ProfEnd();
}


static int ReadDeffileVersion( std::string fileName )
{
    FILE *f;
    int   version;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "rb" );
    ProfEnd();

    if ( !f )
    {
        return 0;
    }

    version = 0;

    ProfBegin( PROF_FILE_READ );
    fscanf( f, "%d", &version );
    ProfEnd();

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();

    return version;
}


static void WriteDeffileVersion( std::string fileName, int version )
{
    FILE *f;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "wb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    ProfBegin( PROF_FILE_WRITE );
    fprintf( f, "%d", version );
    ProfEnd();

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();
}


static void PreConvert( void )
{
    g_valueHead = NULL;
}


static void PostConvert( void )
{
    ConvertValueImpl *next;

    while ( g_valueHead )
    {
        next = g_valueHead->m_next;
        delete g_valueHead;
        g_valueHead = next;
    }
}


void ConvertValueImpl::RecordTargetFile( std::string relFileName )
{
    std::string                                                 fullName;
    std::string                                                 dir;
    std::string                                                 name;
    TargetFileInfo_t                                            info;
    std::set< std::string >                                     entries;
    std::string                                                 entryName;
    WIN32_FIND_DATA                                             findData;
    HANDLE                                                      find;
    FILE                                                       *f;
    void                                                       *buf;
    int                                                         len;
    int                                                         size;
    unsigned int                                                checksum;
    bool                                                        error;
    bool                                                        missing;
    bool                                                        more;
    bool                                                        conflict;
    std::map< std::string, std::set< std::string > >::iterator  ref;
    std::map< std::string, char >::iterator                     entry;
    std::set< std::string >::iterator                           it;

    missing  = false;
    error    = m_info->m_error;
    fullName = g_basedir + relFileName;

    if ( IsWildcardFile( relFileName.c_str() ) )
    {
        ProfBegin( PROF_FILE_WILDCARD );
        find = FindFirstFile( fullName.c_str(), &findData );
        ProfEnd();

        if ( find == INVALID_HANDLE_VALUE )
        {
            if ( !m_info->m_error )
            {
                Error( va( "file '%s' was not generated\n", fullName.c_str() ) );
            }
            return;
        }

        dir = GetFilePath( fullName.c_str() );

        checksum = 0;
        size     = 0;

        do
        {
            name = dir + findData.cFileName;

            ProfBegin( PROF_FILE_OPEN );
            f = fopen( name.c_str(), "rb" );
            ProfEnd();

            if ( !f )
            {
                if ( !error )
                {
                    Error( va( "file '%s' was not generated\n", name.c_str() ) );
                }
                missing = true;
                break;
            }

            ProfBegin( PROF_FILE_SEEK );
            fseek( f, 0, SEEK_END );
            len = ftell( f );
            fseek( f, 0, SEEK_SET );
            ProfEnd();

            if ( !len )
            {
                ProfBegin( PROF_FILE_OPEN );
                fclose( f );
                ProfEnd();

                if ( !error )
                {
                    Error( va( "file '%s' was generated, but is 0 size (deleting).\n", name.c_str() ) );
                }

                DeleteFile( name.c_str() );
                missing = true;
                break;
            }

            buf = malloc( len );

            ProfBegin( PROF_FILE_READ );
            fread( buf, 1, len, f );
            ProfEnd();

            ProfBegin( PROF_FILE_OPEN );
            fclose( f );
            ProfEnd();

            checksum += Com_BlockChecksum( buf, len );
            free( buf );
            size += len;

            ProfBegin( PROF_FILE_WILDCARD );
            more = FindNextFile( find, &findData ) == TRUE;
            ProfEnd();
        }
        while ( more );

        ProfBegin( PROF_FILE_WILDCARD );
        FindClose( find );
        ProfEnd();
    }
    else
    {
        ProfBegin( PROF_FILE_OPEN );
        f = fopen( fullName.c_str(), "rb" );
        ProfEnd();

        if ( !f )
        {
            if ( !error )
            {
                Error( va( "file '%s' was not generated\n", fullName.c_str() ) );
            }
            missing = true;
        }
        else
        {
            ProfBegin( PROF_FILE_SEEK );
            fseek( f, 0, SEEK_END );
            size = ftell( f );
            fseek( f, 0, SEEK_SET );
            ProfEnd();

            if ( !size )
            {
                ProfBegin( PROF_FILE_OPEN );
                fclose( f );
                ProfEnd();

                if ( !error )
                {
                    Error( va( "file '%s' was generated, but is 0 size (deleting).\n", fullName.c_str() ) );
                }

                DeleteFile( fullName.c_str() );
                missing = true;
            }
            else
            {
                buf = malloc( size );

                ProfBegin( PROF_FILE_READ );
                fread( buf, 1, size, f );
                ProfEnd();

                ProfBegin( PROF_FILE_OPEN );
                fclose( f );
                ProfEnd();

                checksum = Com_BlockChecksum( buf, size );
                free( buf );
            }
        }
    }

    if ( !missing )
    {
        if ( relFileName.find( ".gdt" ) != std::string::npos )
        {
            g_newGdts.insert( relFileName );
        }

        if ( ReadTargetFileInfo( relFileName, &info )
            && info.size == size
            && info.checksum == checksum
            && info.version == m_info->m_version )
        {
            return;
        }

        info.file     = m_info->m_gdfName;
        info.key      = GetName();
        info.size     = size;
        info.checksum = checksum;
        info.version  = m_info->m_version;
        WriteTargetFileInfo( relFileName, &info );
    }
    else
    {
        DeleteTargetFileInfo( relFileName );
    }

    m_info->UpdateRefToTargetFiles();

    ProfBegin( PROF_STL_FIND );
    ref = g_referencedEntries.find( relFileName );
    if ( ref == g_referencedEntries.end() )
    {
        ProfEnd();
        return;
    }
    ProfEnd();

    entries  = ref->second;
    conflict = false;

    for ( it = entries.begin(); it != entries.end(); it++ )
    {
        entryName = *it;

        ProfBegin( PROF_STL_FIND );
        entry = g_convertEntries.find( entryName );
        if ( entry == g_convertEntries.end() )
        {
            ProfEnd();
        }
        else
        {
            ProfEnd();
            if ( entry->second )
            {
                continue;
            }
            entry->second = 2;
        }

        conflict = true;
        m_info->RemoveRefToTargetFiles( entryName, &g_targetFilesCache, &g_saveTargetFilesCache );
        RemoveSourceCacheFile( entryName );
        Error( va( "file '%s' has a conflict between entry '%s' and '%s' of '%s'\n",
                   fullName.c_str(), GetName(), entryName.c_str(), m_info->m_gdfName.c_str() ) );
    }

    if ( !conflict )
    {
        return;
    }

    for ( it = entries.begin(); it != entries.end(); it++ )
    {
        entryName = *it;

        ProfBegin( PROF_STL_FIND );
        entry = g_convertEntries.find( entryName );
        if ( entry == g_convertEntries.end() )
        {
            ProfEnd();
            continue;
        }
        ProfEnd();

        if ( entry->second == 1 )
        {
            entry->second = 2;
            m_info->RemoveRefToTargetFiles( entryName, &g_targetFilesCache, &g_saveTargetFilesCache );
            RemoveSourceCacheFile( entryName );
        }
    }
}


void ConvertValueImpl::RecordTargetFiles( void )
{
    std::set< std::string >::iterator it;

    for ( it = g_newTargetFiles.begin(); it != g_newTargetFiles.end(); it++ )
    {
        RecordTargetFile( *it );
    }
}


bool ConvertInfo::UpToDate( void )
{
    std::string                                      relfilename;
    std::string                                      fullname;
    std::string                                      dir;
    TargetFileInfo_t                                 info;
    std::string                                      name;
    std::string                                      foundname;
    std::string                                      sourceName;
    std::string                                      targetName;
    std::map< std::string, StringList * >::iterator  source;
    std::map< std::string, StringList * >::iterator  target;
    Variable                                        *var;
    char                                           **sourceFiles;
    char                                           **targetFiles;
    int                                              numSourceFiles;
    int                                              numTargetFiles;
    int                                              sourceTime;
    int                                              targetTime;
    int                                              time;
    int                                              i;
    int                                              j;
    WIN32_FIND_DATA                                  findData;
    HANDLE                                           find;

    name = m_entry->m_name;

    if ( !g_stage && g_single )
    {
        return g_singleName != name;
    }

    if ( g_bClean )
    {
        printf( "\nwill convert '%s':\nclean convert\n", name.c_str() );
        return false;
    }

    ProfBegin( PROF_STL_FIND );
    source = g_sourceFilesCache.find( name.c_str() );
    if ( source == g_sourceFilesCache.end() )
    {
        ProfEnd();
        printf( "\nwill convert '%s':\nno source cache entry\n", name.c_str() );
        return false;
    }

    ProfEnd();

    ProfBegin( PROF_STL_FIND );
    target = g_targetFilesCache.find( name.c_str() );
    if ( target == g_targetFilesCache.end() )
    {
        ProfEnd();
        printf( "\nwill convert '%s':\nno target cache entry\n", name.c_str() );
        return false;
    }
    ProfEnd();

    if ( !m_cachedScope )
    {
        printf( "\nwill convert '%s':\nno gdt cache file\n", name.c_str() );
        return false;
    }

    var = m_cachedScope->GetVariable( name );
    if ( !var )
    {
        printf( "\nwill convert '%s':\nno gdt cache entry\n", name.c_str() );
        return false;
    }

    ProfBegin( PROF_ENTRY_COMPARE );
    if ( m_entry->toScript( 0 ) != var->toScript( 0 ) )
    {
        ProfEnd();
        printf( "\nwill convert '%s':\nentry changed\n", name.c_str() );
        return false;
    }
    ProfEnd();

    sourceTime = 0;

    if ( source->second )
    {
        sourceFiles = source->second->names;
#line 1752
        assert( sourceFiles );

        numSourceFiles = source->second->num;
#line 1756
        assert( numSourceFiles );

        for ( i = 0; i < numSourceFiles; i++ )
        {
            relfilename = sourceFiles[i];
            if ( relfilename.empty() )
            {
                printf( "\nwill convert '%s':\nsource cache marked dirty\n", name.c_str() );
                return false;
            }

            fullname = g_basedir + relfilename;

            if ( IsWildcardFile( relfilename.c_str() ) )
            {
                ProfBegin( PROF_FILE_WILDCARD );
                find = FindFirstFile( fullname.c_str(), &findData );
                ProfEnd();

                if ( find == INVALID_HANDLE_VALUE )
                {
                    printf( "\nwill convert '%s':\ncannot find '%s'\n", name.c_str(), fullname.c_str() );
                    return false;
                }

                dir = GetFilePath( relfilename.c_str() );

                for ( ;; )
                {
                    foundname = dir + findData.cFileName;

                    for ( j = numSourceFiles - 1; j >= 0; j-- )
                    {
                        if ( !stricmp( sourceFiles[j], foundname.c_str() ) )
                        {
                            break;
                        }
                    }

                    fullname = g_basedir + foundname;

                    if ( j < 0 )
                    {
                        printf( "\nwill convert '%s':\n'%s' is new\n", name.c_str(), fullname.c_str() );
                        return false;
                    }

                    time = GetFileTime( fullname );
                    if ( !time )
                    {
                        printf( "\nwill convert '%s':\ncannot find '%s'\n", name.c_str(), fullname.c_str() );
                        return false;
                    }

                    if ( !sourceTime || time > sourceTime )
                    {
                        sourceTime = time;
                        sourceName = fullname;
                    }

                    ProfBegin( PROF_FILE_WILDCARD );
                    if ( !FindNextFile( find, &findData ) )
                    {
                        FindClose( find );
                        ProfEnd();
                        break;
                    }
                    ProfEnd();
                }
            }
            else
            {
                time = GetFileTime( fullname );
                if ( !time )
                {
                    printf( "\nwill convert '%s':\ncannot find '%s'\n", name.c_str(), fullname.c_str() );
                    return false;
                }

                if ( !sourceTime || time > sourceTime )
                {
                    sourceTime = time;
                    sourceName = fullname;
                }
            }
        }

#line 1839
        assert( sourceTime );
    }

    if ( target->second )
    {
        targetFiles = target->second->names;
#line 1846
        assert( targetFiles );

        numTargetFiles = target->second->num;
#line 1850
        assert( numTargetFiles );

        targetTime = 0;

        for ( i = 0; i < numTargetFiles; i++ )
        {
            relfilename = targetFiles[i];
            fullname = g_basedir + relfilename;

            if ( relfilename.empty() )
            {
                printf( "\nwill convert '%s':\ntarget cache marked dirty\n", name.c_str() );
                return false;
            }

            if ( IsWildcardFile( relfilename.c_str() ) )
            {
                ProfBegin( PROF_FILE_WILDCARD );
                find = FindFirstFile( fullname.c_str(), &findData );
                ProfEnd();

                if ( find == INVALID_HANDLE_VALUE )
                {
                    printf( "\nwill convert '%s':\ncannot find '%s'\n", name.c_str(), fullname.c_str() );
                    return false;
                }

                dir = GetFilePath( fullname.c_str() );

                for ( ;; )
                {
                    fullname = dir + findData.cFileName;

                    time = GetFileTime( fullname );
                    if ( !time )
                    {
                        printf( "\nwill convert '%s':\ncannot find '%s'\n", name.c_str(), fullname.c_str() );
                        return false;
                    }

                    if ( !targetTime || time < targetTime )
                    {
                        targetTime = time;
                        targetName = fullname;
                    }

                    ProfBegin( PROF_FILE_WILDCARD );
                    if ( !FindNextFile( find, &findData ) )
                    {
                        FindClose( find );
                        ProfEnd();
                        break;
                    }
                    ProfEnd();
                }
            }
            else
            {
                time = GetFileTime( fullname );
                if ( !time )
                {
                    printf( "\nwill convert '%s':\ncannot find '%s'\n", name.c_str(), fullname.c_str() );
                    return false;
                }

                if ( !targetTime || time < targetTime )
                {
                    targetTime = time;
                    targetName = fullname;
                }
            }
        }

#line 1920
        assert( targetTime );

        if ( sourceTime && sourceTime > targetTime )
        {
            printf( "\nwill convert '%s':\n'%s' > '%s'\n", name.c_str(), sourceName.c_str(), targetName.c_str() );
            return false;
        }

        if ( m_versionChanged )
        {
            for ( i = 0; i < numTargetFiles; i++ )
            {
                relfilename = targetFiles[i];
#line 1934
                assert( !relfilename.empty() );

                if ( !ReadTargetFileInfo( relfilename, &info ) )
                {
                    printf( "\nwill convert '%s':\ncannot find cache file for '%s'\n", name.c_str(), relfilename.c_str() );
                    return false;
                }

                if ( info.version != m_version )
                {
                    printf( "\nwill convert '%s':\nversion changed (%d -> %d)\n", name.c_str(), info.version, m_version );
                    return false;
                }
            }
        }
    }

    return true;
}


static void ServerCacheConvertedFile( void )
{
    std::set< std::string >::iterator  it;
    std::set< std::string >::iterator  end;
    int                                i;
    int                                num;

    if ( !Server_StartCachingAsset() )
    {
        return;
    }

    if ( g_newSourceFiles )
    {
        num = g_newSourceFiles->num;
        for ( i = 0; i != num; i++ )
        {
            if ( !IsWildcardFile( g_newSourceFiles->names[i] ) )
            {
                if ( !Server_AddSourceToAsset( g_newSourceFiles->names[i] ) )
                {
                    return;
                }
            }
        }
    }

    for ( it = g_newTargetFiles.begin(), end = g_newTargetFiles.end(); it != end; it++ )
    {
        if ( !Server_AddTargetToAsset( it->c_str() ) )
        {
            return;
        }
    }

    if ( !Server_FinishCachingAsset() )
    {
        return;
    }

    printf( "Uploaded to cache.\n" );
}


bool ConvertInfo::ConvertAsset( void )
{
    std::string       name;
    ConvertValueImpl  data;
    bool              error;
    unsigned int      i;

    name = m_entry->m_name;

#line 2007
    assert( !g_newTargetFiles.size() );
    assert( !g_newDebugFiles.size() );
    assert( !g_newSourceFiles );

    printf( "\nConverting '%s'...\n", name.c_str() );

    for ( i = 0; i < m_RelativeTargetDirectory.size(); i++ )
    {
        CreatePath( g_baseGameSrcCachePath, g_gamedir + m_RelativeTargetDirectory[i] );
        CreatePath( g_baseGameTgtCachePath, g_gamedir + m_RelativeTargetDirectory[i] );
        CreatePath( g_basedir, g_gamedir + m_RelativeTargetDirectory[i] );
    }

    data.m_next = NULL;
    data.SetVariable( m_entry );
    data.m_info = this;
    m_error = false;

    fflush( stdout );
    PreConvert();

    if ( g_serverCacheUse && Server_SelectAsset( &data, m_version ) )
    {
        if ( !Server_FetchCachedAsset() )
        {
            ProfBegin( PROF_DLL_CONVERT );
            error = Convert( &data ) != 0;
            ProfEnd();

            if ( error )
            {
                m_error = true;
            }
            else if ( g_serverCacheUpload )
            {
                ServerCacheConvertedFile();
            }
        }
        else
        {
            printf( "Retrieved from cache.\n" );
        }
    }
    else
    {
        ProfBegin( PROF_DLL_CONVERT );
        error = Convert( &data ) != 0;
        ProfEnd();

        if ( error )
        {
            m_error = true;
        }
    }

    PostConvert();

    FilterTargetFiles( name, &g_targetFilesCache, &g_newTargetFiles, &g_saveTargetFilesCache );
    FilterTargetFiles( name, &g_debugFilesCache, &g_newDebugFiles, &g_saveDebugFilesCache );
    RemoveRefToTargetFiles( name, &g_targetFilesCache, &g_saveTargetFilesCache );
    RemoveRefToTargetFiles( name, &g_debugFilesCache, &g_saveDebugFilesCache );
    SetTargetFiles( name, &g_newTargetFiles, &g_saveTargetFilesCache, &g_targetFilesCache, true );
    SetTargetFiles( name, &g_newDebugFiles, &g_saveDebugFilesCache, &g_debugFilesCache, false );

    ProfBegin( PROF_MARKFILES );
    data.RecordTargetFiles();
    ProfEnd();

    g_newTargetFiles.clear();
    g_newDebugFiles.clear();

    if ( m_error )
    {
        RemoveRefToTargetFiles( name, &g_targetFilesCache, &g_saveTargetFilesCache );
        if ( g_newSourceFiles )
        {
            free( g_newSourceFiles );
        }
        LogError();
    }
    else if ( g_single )
    {
        if ( g_newSourceFiles )
        {
            free( g_newSourceFiles );
        }
    }
    else
    {
        g_saveSourceFilesCache = true;
        g_sourceFilesCache[name] = g_newSourceFiles;
    }

    g_newSourceFiles = NULL;

    return !m_error;
}


void CleanGdf( DefFile *def )
{
    std::string   cachefile;
    std::string   relfile;
    std::string   rel;
    std::string   full;
    std::string   cache;
    char        **files;
    int           num;
    unsigned int  i;
    int           j;
    int           count;
    FILE         *f;
    char          buf[BUFFER_LEN];

    if ( !def->hasFileExt )
    {
        return;
    }

    printf( "Cleaning '%s'...\n", def->fileName.c_str() );

    for ( i = 0; i < def->targetDirs.size(); i++ )
    {
        if ( def->targetDirs[i].assetDir )
        {
            rel = "sub_assets/" + g_gamedir + def->targetDirs[i].dir;
        }
        else
        {
            rel = g_gamedir + def->targetDirs[i].dir;
        }

        full  = g_basedir + rel;
        cache = g_baseGameTgtCachePath + rel;

        files = Sys_ListFiles( full.c_str(), def->fileExt.c_str(), &num );

        for ( j = 0; j < num; j++ )
        {
            cachefile = cache + files[j];

            ProfBegin( PROF_FILE_OPEN );
            f = fopen( cachefile.c_str(), "rb" );
            ProfEnd();

            if ( f )
            {
                ProfBegin( PROF_FILE_READ );
                count = fscanf( f, "%s", buf );
                ProfEnd();

                ProfBegin( PROF_FILE_OPEN );
                fclose( f );
                ProfEnd();

                if ( count < 1 )
                {
                    continue;
                }
#line 2148
                assert( strlen(buf) < BUFFER_LEN );

                if ( stricmp( buf, def->fileName.c_str() ) )
                {
                    continue;
                }
            }

            relfile = rel + files[j];

            ProfBegin( PROF_FILE_DELETE );
            DeleteFileTargetFile( relfile );
            ProfEnd();
        }

        Sys_FreeFileList( files );

        files = Sys_ListFiles( cache.c_str(), def->fileExt.c_str(), &num );

        for ( j = 0; j < num; j++ )
        {
            cachefile = cache + files[j];

            ProfBegin( PROF_FILE_OPEN );
            f = fopen( cachefile.c_str(), "rb" );
            ProfEnd();

            if ( f )
            {
                ProfBegin( PROF_FILE_READ );
                count = fscanf( f, "%s", buf );
                ProfEnd();

                ProfBegin( PROF_FILE_OPEN );
                fclose( f );
                ProfEnd();

                if ( count < 1 )
                {
                    continue;
                }
#line 2180
                assert( strlen(buf) < BUFFER_LEN );

                if ( stricmp( buf, def->fileName.c_str() ) )
                {
                    continue;
                }
            }

            ProfBegin( PROF_FILE_DELETE );
            DeleteFile( cachefile.c_str() );
            ProfEnd();
        }

        Sys_FreeFileList( files );
    }
}


static void SaveAllCacheFiles( void )
{
    if ( g_saveSourceFilesCache )
    {
        SaveCacheFiles( &g_sourceFilesCache, g_sourceCacheName );
        g_saveSourceFilesCache = false;
    }

    if ( g_saveTargetFilesCache )
    {
        SaveCacheFiles( &g_targetFilesCache, g_targetCacheName );
        g_saveTargetFilesCache = false;
    }

    if ( g_saveDebugFilesCache )
    {
        SaveCacheFiles( &g_debugFilesCache, g_debugCacheName );
        g_saveDebugFilesCache = false;
    }
}


static void GetUnreferencedFilesCache( std::map< std::string, StringList * > *cache, std::map< std::string, Variable * > *entries,
                                       std::set< std::string > *missing )
{
    std::map< std::string, StringList * >::iterator        it;
    std::map< std::string, StringList * >::const_iterator  end;
    std::map< std::string, Variable * >::iterator          entriesEnd;

    end        = cache->end();
    entriesEnd = entries->end();

    for ( it = cache->begin(); it != end; it++ )
    {
        ProfBegin( PROF_STL_FIND );
        if ( entries->find( it->first ) != entriesEnd )
        {
            ProfEnd();
        }
        else
        {
            ProfEnd();
            missing->insert( it->first );
        }
    }
}


static void ErrorDllLoad( int result, std::string name )
{
    switch ( result )
    {
    case -1:
        Error( va( "Could not find '%s'\n", name.c_str() ) );
        break;

    case -2:
        Error( va( "Failed to load '%s'\n", name.c_str() ) );
        break;

    case -3:
        Error( va( "ERROR: Could not find 'Convert' in '%s'\n", name.c_str() ) );
        break;

    case 0:
        break;

    default:
        Error( va( "Failed to load '%s'\n", name.c_str() ) );
        break;
    }
}


static int LoadDll( std::string name, HMODULE *library )
{
    struct _stat st;

#line 2264
    assert( library );

    if ( _stat( name.c_str(), &st ) )
    {
        return -1;
    }

    *library = LoadLibrary( name.c_str() );
    if ( !*library )
    {
        return -2;
    }

    if ( !GetProcAddress( *library, "Convert" ) )
    {
        return -3;
    }

    return 0;
}


static HMODULE FindLoadDll( std::string name )
{
    std::string fileName;
    HMODULE     library;
    int         result;

    fileName = g_basedir + "deffiles" + "/" + name + ".dll";

    result = LoadDll( fileName, &library );
    if ( result )
    {
        ErrorDllLoad( result, fileName );
        return NULL;
    }

    return library;
}


static bool IsValidPlatform( std::string name )
{
    std::string prefix;
    int         i;

#line 2305
    assert( g_platform != CONVERTER_PLATFORM_NOT_SET );

    if ( name.find( ':' ) == std::string::npos )
    {
        return true;
    }

    for ( i = 0; i < CONVERTER_PLATFORM_COUNT; i++ )
    {
        prefix = platformNames[i] + ':';

        if ( !strnicmp( name.c_str(), prefix.c_str(), prefix.length() ) )
        {
            return g_platform == i;
        }
    }

    Error( va( "Unknown platform [%s]\n", name.c_str() ) );
    return false;
}


void DoConvertPass( std::string gdfName, VariableList *scope, VariableList *cachedScope )
{
    ConvertInfo                                   convertInfo;
    std::string                                   fullname;
    std::string                                   cacheFilename;
    std::set< std::string >                       missing;
    std::string                                   versionFile;
    struct _stat                                  st;
    std::map< std::string, DefFile * >::iterator  def;
    DefFile                                      *deffile;
    int                                           version;
    bool                                          needConvert;
    bool                                          converted;
    char                                          state;
    HMODULE                                       library;
    unsigned int                                  i;
    std::set< std::string >::iterator             it;
    std::map< std::string, char >::iterator       convertEntry;

    ProfBegin( PROF_STL_FIND );
    def = g_defByFile.find( gdfName );
    if ( def == g_defByFile.end() )
    {
        ProfEnd();
        return;
    }
    ProfEnd();

    deffile = def->second;
#line 2356
    assert( deffile );

    g_sourceCacheName = g_baseGameSrcCachePath + gdfName + ".src";
    g_targetCacheName = g_baseGameTgtCachePath + gdfName + ".trg";
    g_debugCacheName  = g_baseGameTgtCachePath + gdfName + ".dbg";

    if ( !scope || g_bClean )
    {
        CleanGdf( deffile );

        ProfBegin( PROF_FILE_DELETE );
        DeleteFile( g_sourceCacheName.c_str() );
        ProfEnd();
    }

    if ( !scope )
    {
        return;
    }

    fullname = g_basedir + "deffiles" + "/" + gdfName;

    if ( _stat( fullname.c_str(), &st ) )
    {
        Error( va( "Could not find '%s'\n", fullname.c_str() ) );
        return;
    }

#line 2381
    assert( g_convertEntries.empty() );
    assert( g_timeEntries.empty() );
    assert( g_referencedEntries.empty() );
    assert( g_sourceFilesCache.empty() );
    assert( g_targetFilesCache.empty() );
    assert( g_debugFilesCache.empty() );

    versionFile = g_baseGameSrcCachePath + gdfName;
    version = ReadDeffileVersion( versionFile );

    convertInfo.m_versionChanged = deffile->version != version;
    if ( convertInfo.m_versionChanged )
    {
        printf( "\n'%s' version change (%d -> %d)\n", gdfName.c_str(), version, deffile->version );
    }

    convertInfo.m_gdfName     = gdfName;
    convertInfo.m_cachedScope = cachedScope;
    convertInfo.m_version     = deffile->version;
    convertInfo.m_marked      = false;
    convertInfo.m_scope       = scope;
    convertInfo.m_error       = false;

#line 2402
    assert( !g_saveSourceFilesCache );
    assert( !g_saveTargetFilesCache );
    assert( !g_saveDebugFilesCache );

    LoadCacheFiles( &g_sourceFilesCache, g_sourceCacheName );
    LoadCacheFiles( &g_targetFilesCache, g_targetCacheName );
    LoadCacheFiles( &g_debugFilesCache, g_debugCacheName );

    if ( !g_singleFile )
    {
        GetUnreferencedFilesCache( &g_targetFilesCache, &scope->set, &missing );
        for ( it = missing.begin(); it != missing.end(); it++ )
        {
            convertInfo.RemoveRefToTargetFiles( *it, &g_targetFilesCache, &g_saveTargetFilesCache );
        }
        missing.clear();

        GetUnreferencedFilesCache( &g_debugFilesCache, &scope->set, &missing );
        for ( it = missing.begin(); it != missing.end(); it++ )
        {
            convertInfo.RemoveRefToTargetFiles( *it, &g_debugFilesCache, &g_saveDebugFilesCache );
        }
        missing.clear();

        GetUnreferencedFilesCache( &g_sourceFilesCache, &scope->set, &missing );
        for ( it = missing.begin(); it != missing.end(); it++ )
        {
            RemoveSourceCacheFile( *it );
        }
        missing.clear();
    }

    needConvert = false;

    for ( convertInfo.m_entry = scope->m_head.m_next; convertInfo.m_entry != &scope->m_head; convertInfo.m_entry = convertInfo.m_entry->m_next )
    {
        if ( IsValidPlatform( convertInfo.m_entry->m_name ) && convertInfo.m_entry->HasValue() )
        {
            state = !convertInfo.UpToDate();
            g_convertEntries[convertInfo.m_entry->m_name] = state;
            if ( state == 1 )
            {
                needConvert = true;
                RemoveSourceCacheFile( convertInfo.m_entry->m_name );
            }
        }
    }

    if ( convertInfo.m_versionChanged && !g_singleFile )
    {
        SaveAllCacheFiles();
        WriteDeffileVersion( versionFile, deffile->version );
    }

    if ( needConvert )
    {
        if ( deffile->dll == "" )
        {
            printf( "No convert DLL Specified.\n" );
        }
        else
        {
            ProfBegin( PROF_DLL_LOAD );
            library = FindLoadDll( deffile->dll );
            ProfEnd();

            if ( !library )
            {
                printf( "Convert DLL \"%s\" could not be loaded.\n", deffile->dll.c_str() );
            }
            else
            {
                ProfBegin( PROF_DLL_LOAD );
                convertInfo.Convert = (ConvertFunc)GetProcAddress( library, "Convert" );
                ProfEnd();
#line 2474
                assert( convertInfo.Convert );

                convertInfo.m_SourceDirectory = g_basedir + deffile->sourceDir;
                convertInfo.m_TargetDirectory.clear();
                convertInfo.m_RelativeTargetDirectory.clear();

                for ( i = 0; i < deffile->targetDirs.size(); i++ )
                {
                    if ( deffile->targetDirs[i].assetDir )
                    {
                        convertInfo.m_TargetDirectory.push_back( g_basedir + "sub_assets/" + g_gamedir + deffile->targetDirs[i].dir );
                    }
                    else
                    {
                        convertInfo.m_TargetDirectory.push_back( g_basedir + g_gamedir + deffile->targetDirs[i].dir );
                    }
                    convertInfo.m_RelativeTargetDirectory.push_back( deffile->targetDirs[i].dir );
                }

                g_abort = false;

                do
                {
                    converted = false;

                    for ( convertInfo.m_entry = scope->m_head.m_next; convertInfo.m_entry != &scope->m_head; convertInfo.m_entry = convertInfo.m_entry->m_next )
                    {
                        if ( g_abort )
                        {
                            goto done;
                        }

                        if ( IsValidPlatform( convertInfo.m_entry->m_name ) && convertInfo.m_entry->HasValue() )
                        {
                            ProfBegin( PROF_STL_FIND );
                            convertEntry = g_convertEntries.find( convertInfo.m_entry->m_name );
#line 2508
                            assert( convertEntry != g_convertEntries.end() );
                            ProfEnd();

                            if ( convertEntry->second == 1 )
                            {
                                converted = true;
                                convertEntry->second = convertInfo.ConvertAsset() ? 0 : 2;
                            }
                        }
                    }
                }
                while ( converted );

done:
                ProfBegin( PROF_DLL_LOAD );
                FreeLibrary( library );
                ProfEnd();
            }
        }
    }

    SaveAllCacheFiles();

    g_timeEntries.clear();
    g_convertEntries.clear();
    g_referencedEntries.clear();
    ClearCacheFiles( &g_targetFilesCache );
    ClearCacheFiles( &g_debugFilesCache );
    ClearCacheFiles( &g_sourceFilesCache );
}


static void ConvertGdf( std::string gdfName )
{
    std::map< std::string, VariableList * >::iterator  it;
    VariableList                                      *scope;
    VariableList                                      *cachedScope;

    printf( "Converting '%s'...\n", gdfName.c_str() );

    ProfBegin( PROF_STL_FIND );

    it = g_typeLists.find( gdfName );
    scope = it != g_typeLists.end() ? it->second : NULL;

    it = g_cacheTypeLists.find( gdfName );
    cachedScope = it != g_cacheTypeLists.end() ? it->second : NULL;

    ProfEnd();

    DoConvertPass( gdfName, scope, cachedScope );
}


static void DoConvert( void )
{
    const char **gdf;

    if ( g_singleAsset && !g_stage )
    {
        ConvertGdf( g_singleType );
        return;
    }

#line 2568
    assert( g_stage >= 0 && g_stage < STAGE_COUNT );

    for ( gdf = g_stageGdfs[g_stage]; *gdf; gdf++ )
    {
        ConvertGdf( *gdf );
    }
}


void AddIndividualAssetToConvertList( std::string gdtName, std::map< std::string, VariableList * > *entries, Variable *variable )
{
    std::string                                        typeName;
    std::map< std::string, VariableList * >::iterator  it;
    VariableList                                      *scope;
    Variable                                          *newVar;

#line 2582
    assert( variable->m_type->CastTypeData() );

    typeName = ( (ValueData *)variable->m_value )->m_fileName;

    it = entries->find( typeName );
    if ( it == entries->end() )
    {
        scope = new VariableList;
        ( *entries )[typeName] = scope;
    }
    else
    {
        scope = it->second;
    }

    if ( scope->GetVariable( variable->m_name ) )
    {
        Error( va( "'%s' in '%s' is a duplicate\n", variable->m_name.c_str(), gdtName.c_str() ) );
        return;
    }

    newVar = scope->CreateVariable( variable->m_name, variable->m_type );
    variable->m_value->m_parent = newVar;
    newVar->m_value = variable->m_value;
    variable->m_value = NULL;

    if ( g_single && !g_cacheEntry && g_singleName == variable->m_name )
    {
        g_singleType  = typeName;
        g_singleAsset = true;
    }
}


void MoveAssetListToConvertList( std::string gdtName, std::map< std::string, VariableList * > *entries, VariableList *scope )
{
    Variable *variable;

    for ( variable = scope->m_head.m_next; variable != &scope->m_head; variable = variable->m_next )
    {
        AddIndividualAssetToConvertList( gdtName, entries, variable );
    }
}


static void AddConvertList( std::map< std::string, VariableList * > *entries, std::string fileName )
{
    FILE     *f;
    int       len;
    char     *buf;
    char     *text;
    TypeData *type;
    TypeMap  *typeMap;
    Variable *variable;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( fileName.c_str(), "rb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    ProfBegin( PROF_FILE_SEEK );
    fseek( f, 0, SEEK_END );
    len = ftell( f );
    if ( len <= 0 )
    {
        ProfEnd();
        ProfBegin( PROF_FILE_OPEN );
        fclose( f );
        ProfEnd();
        return;
    }
    fseek( f, 0, SEEK_SET );
    ProfEnd();

    buf  = (char *)malloc( len + 1 );
    text = buf;

    ProfBegin( PROF_FILE_READ );
    if ( fread( text, 1, len, f ) != len )
    {
        ProfEnd();
        free( buf );
        Error( va( "Short read in AddConvertList of '%s'\n", fileName.c_str() ) );
        ProfBegin( PROF_FILE_OPEN );
        fclose( f );
        ProfEnd();
        return;
    }
    ProfEnd();

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();

    buf[len] = 0;

    type    = new TypeData;
    typeMap = new TypeMap;
    typeMap->m_type = type;
    variable = typeMap->CreateVariable();

    if ( !variable->fromScript( &text ) )
    {
        std::string lineText;
        std::string marker;
        int         line;

        COM_RestoreParseSession( &text );
        GetErrorLineInfo( buf, text, &line, &lineText, &marker );
        Error( va( "Error in parsing '%s' on line %d:\n%s\n%s\n\n", fileName.c_str(), line, lineText.c_str(), marker.c_str() ) );
        free( buf );
        delete variable;
        return;
    }

    free( buf );
    MoveAssetListToConvertList( fileName, entries, &( (ValueMap *)variable->m_value )->m_list );
    delete variable;
}


static void AddConvertFile( std::string relFileName )
{
    if ( !g_stage || g_singleFile )
    {
        printf( "Adding '%s'...\n", relFileName.c_str() );
    }

    AddConvertList( &g_typeLists, g_basedir + relFileName );

#line 2712
    assert( !g_cacheEntry );
    g_cacheEntry = true;
    AddConvertList( &g_cacheTypeLists, g_baseGameSrcCachePath + relFileName );
    assert( g_cacheEntry );
    g_cacheEntry = false;
}


static void AddNewGdtFiles( void )
{
    std::set< std::string >::iterator it;

    for ( it = g_newGdts.begin(); it != g_newGdts.end(); it++ )
    {
        AddConvertFile( *it );
    }
}


static void AddGdtFiles( void )
{
    if ( g_singleFile )
    {
        if ( !g_stage )
        {
            AddConvertFile( g_singleGdt );
        }
        else
        {
            AddNewGdtFiles();
        }
    }
    else
    {
        if ( g_stage )
        {
            printf( "Adding subasset gdts...\n" );
        }
        ProcessAllGdtDirs( AddConvertFile, g_stage );
    }
}


static void CacheConvertList( std::string relFileName )
{
    std::string  cachefilename;
    std::string  filename;
    FILE        *f;
    int          len;
    void        *buf;

    filename = g_basedir + relFileName;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( filename.c_str(), "rb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    ProfBegin( PROF_FILE_SEEK );
    fseek( f, 0, SEEK_END );
    len = ftell( f );
    if ( len <= 0 )
    {
        ProfEnd();
        ProfBegin( PROF_FILE_OPEN );
        fclose( f );
        ProfEnd();
        return;
    }
    fseek( f, 0, SEEK_SET );
    ProfEnd();

    buf = malloc( len );

    ProfBegin( PROF_FILE_READ );
    if ( fread( buf, 1, len, f ) != len )
    {
        ProfEnd();
        free( buf );
        Error( va( "Short read in CacheConvertList of '%s'\n", relFileName.c_str() ) );
        ProfBegin( PROF_FILE_OPEN );
        fclose( f );
        ProfEnd();
        return;
    }
    ProfEnd();

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();

    CreatePath( g_baseGameSrcCachePath, relFileName );
    cachefilename = g_baseGameSrcCachePath + relFileName;

    ProfBegin( PROF_FILE_OPEN );
    f = fopen( cachefilename.c_str(), "wb" );
    ProfEnd();

    if ( !f )
    {
        return;
    }

    ProfBegin( PROF_FILE_WRITE );
    if ( fwrite( buf, 1, len, f ) != len )
    {
        ProfEnd();
        Error( va( "Short write in CacheConvertList of '%s'\n", relFileName.c_str() ) );
    }
    else
    {
        ProfEnd();
    }

    ProfBegin( PROF_FILE_OPEN );
    fclose( f );
    ProfEnd();
    free( buf );
}


static void CacheConvert( void )
{
    if ( g_single )
    {
        return;
    }

    printf( "Caching converted files...\n" );

    if ( g_singleFile )
    {
        CacheConvertList( g_singleGdt );
    }
    else
    {
        ProcessAllGdtDirs( CacheConvertList, 0 );
    }

    ProcessAllGdtDirs( CacheConvertList, 1 );
}


static std::string GetCleanGameDir( const char *dir )
{
    char  buf[BUFFER_LEN];
    char *p;

    CreateCanonicalFilename( buf, dir, sizeof( buf ) );

    for ( p = buf + strlen( buf ) - 1; p >= buf && *p == '/'; p-- )
    {
        *p = 0;
    }

    return std::string( buf ) + "/";
}


static void OnExit( void )
{
    SaveAllCacheFiles();
}


static void Finish( void )
{
    if ( g_bPause )
    {
        if ( g_errorCount )
        {
            printf( "\nConversion failed with %d errors.", g_errorCount );
        }
        else
        {
            printf( "\nConversion done." );
        }

        printf( " Hit key to continue.\n" );
        fflush( stdout );

        ProfPause();
        _getch();
        ProfResume();

        g_bPause = false;
        return;
    }

    fflush( stdout );
}


static void SetPlatform( void )
{
    char buf[1024];
    int  i;

    strcpy( buf, g_gamedir.c_str() );
    strlwr( buf );

#line 2905
    assert( g_platform == CONVERTER_PLATFORM_NOT_SET );
    g_platform = CONVERTER_PLATFORM_PC;

    for ( i = 0; i < CONVERTER_PLATFORM_COUNT; i++ )
    {
        if ( strstr( buf, platformNames[i].c_str() ) )
        {
            g_platform = i;
        }
    }

#line 2915
    assert( g_platform != CONVERTER_PLATFORM_NOT_SET );
}


void CommandLineHelp( void )
{
    fprintf( stderr,
        "Invalid parameters!\n"
        "\n"
        "Valid parameters are:\n"
        "  build (all | <gdfname>)\n"
        "  clean (all | <gdfname>)\n"
        "  -gamedir <gamedirpath>\n"
        "  -nocachedownload\n"
        "  -cacheupload <password>\n"
        "  -cachesqlserver <servername>\n"
        "  -cachefilepath <filepath>\n"
        "  -single <filename> <assetname>\n"
        "  -verbose\n"
        "  -y\n" );
    fflush( stderr );
    printf( "Conversion failed due to invalid parameter(s).\n Hit key to continue.\n" );
    fflush( stdout );

    ProfPause();
    _getch();
    ProfResume();
}


static void SetDefaultParms( void )
{
    g_gamedir = "pc/main/";
    g_gamedir = "main/";
    g_bPause = true;
    g_serverCacheUse = true;
    g_serverCacheUpload = false;
    g_cacheSqlServer = "joust";
    g_cacheFilePath = "\\\\qix\\assetcache\\";
}


static bool ParseParms( int argc, char **argv )
{
    int i;

    for ( i = 1; i < argc; i++ )
    {
        if ( !stricmp( argv[i], "-gamedir" ) )
        {
            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_gamedir = GetCleanGameDir( argv[i] );
        }
        else if ( !stricmp( argv[i], "-verbose" ) )
        {
            g_bVerbose = 1;
        }
        else if ( !stricmp( argv[i], "build" ) )
        {
            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_bClean = 0;
            if ( stricmp( argv[i], "all" ) )
            {
                g_singleType  = argv[i];
                g_singleAsset = true;
            }
        }
        else if ( !stricmp( argv[i], "clean" ) )
        {
            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_bClean = 1;
            if ( stricmp( argv[i], "all" ) )
            {
                g_singleType  = argv[i];
                g_singleAsset = true;
            }
        }
        else if ( !stricmp( argv[i], "-cachefilepath" ) )
        {
            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_cacheFilePath = argv[i];
        }
        else if ( !stricmp( argv[i], "-cachesqlserver" ) )
        {
            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_cacheSqlServer = argv[i];
        }
        else if ( !stricmp( argv[i], "-nocachedownload" ) )
        {
            g_serverCacheUse = false;
        }
        else if ( !stricmp( argv[i], "-cachedownload" ) )
        {
            fprintf( stderr, "\n*** WARNING! -cachedownload parameter is deprecated\n"
                             "*** (cache is on by default.)\n"
                             "*** Please fix your shortcut/batchfile/cmd/whatever.\n\n" );
        }
        else if ( !stricmp( argv[i], "-cacheupload" ) )
        {
            i++;
            if ( i >= argc || strcmp( argv[i], "dontdothis" ) )
            {
                fprintf( stderr, "Bad or no -cacheupload password!\n\n" );
                return false;
            }
            g_serverCacheUse = true;
            g_serverCacheUpload = true;
        }
        else if ( !stricmp( argv[i], "-nopause" ) )
        {
            g_bPause = false;
        }
        else if ( !stricmp( argv[i], "-y" ) )
        {
            g_neverAbort = true;
        }
        else if ( !stricmp( argv[i], "-single" ) )
        {
            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_singleGdt = argv[i];

            i++;
            if ( i >= argc )
            {
                return false;
            }
            g_singleName     = argv[i];
            g_single         = true;
            g_singleFile     = true;
            g_serverCacheUse = false;
        }
        else
        {
            return false;
        }
    }

    return true;
}


int main( int argc, char **argv )
{
    char *path;

    SetDefaultParms();

    if ( !ParseParms( argc, argv ) )
    {
        CommandLineHelp();
        return 1;
    }

    ProfInit();
    atexit( OnExit );
    SetPlatform();

    path = _getcwd( NULL, 0 );
    FindBasePath( path, 0 );
    free( path );

    g_baseGameSrcCachePath = g_srcCachePath + g_gamedir;
    g_baseGameTgtCachePath = g_tgtCachePath + g_gamedir;
    CreatePath( g_srcCachePath, g_gamedir );
    CreatePath( g_tgtCachePath, g_gamedir );

    for ( g_stage = 0; g_stage != STAGE_COUNT; g_stage++ )
    {
        g_preprocess = true;
        ProfBegin( PROF_ADD_CONVERT_LIST );
        AddGdtFiles();
        ProfEnd();

        if ( g_single && !g_singleAsset )
        {
            Error( va( "Bad parameter: -single \"%s\" \"%s\"\nCould not determine gdf file.\n", g_singleGdt.c_str(), g_singleName.c_str() ) );
        }

        g_preprocess = false;
        ProfBegin( PROF_CONVERT );
        DoConvert();
        ProfEnd();
    }

    CacheConvert();

    ProfShutdown();
    printf( "\n" );
    ProfPrint();
    Server_Shutdown();
    Finish();
    return 0;
}
