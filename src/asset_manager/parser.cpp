#ifndef CONVERTER
#include "ListBox.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#ifndef CONVERTER
#include <string.h>
#include <ctype.h>
#endif
#include <malloc.h>
#ifdef CONVERTER
#include <conio.h>
#endif
#include <map>
#ifndef CONVERTER
#include <set>
#endif

#include "parser.h"
#ifndef CONVERTER
#include "resdef.h"
#endif
#include "ConstNull.h"
#include "ConstString.h"
#include "OpConditional.h"
#include "OpEquality.h"
#include "OpInequality.h"
#include "OpLogicalAnd.h"
#include "OpLogicalOr.h"
#include "TypeColor.h"
#include "TypeData.h"
#include "TypeEnum.h"
#include "TypeFloat.h"
#include "TypeInteger.h"
#include "TypeMap.h"
#include "TypeRef.h"
#include "TypeString.h"
#include "TypeStruct.h"
#include "ValueData.h"
#ifndef CONVERTER
#include "ValueMap.h"
#else
#include "converter.h"
#endif
#include "q_import.h"
#include "assertive.h"


#ifdef CONVERTER


#endif
static const char *sourceDirs[] =
{
    "aitype",
    "model_export",
    "source_data",
    "temp_assets",
    "texture_assets",
    "xanim_export",
    NULL
};

static const char *subAssetSourceDirs[] =
{
    NULL
};

#ifndef CONVERTER
bool        g_useKeyLists = false;      // original name unknown
#endif
std::string g_basedir;
std::string g_gamedir;

#ifndef CONVERTER
extern eventTable_t *g_eventTable;

#endif

static Type *EmitType( sval_u val );
#ifndef CONVERTER
void         GetKeyList( std::vector< std::string > *keys, std::string name );
#endif


static void ParseCallback( const char *name, const char *text ) // original name unknown
{
}


void Error( int pos, const char *fmt, ... )
{
    char    buf[1024];
    va_list args;

    va_start( args, fmt );
    vsprintf( buf, fmt, args );
    va_end( args );

#ifndef CONVERTER
    MessageBox( NULL, buf, "error", MB_OK );
    ExitProcess( 0 );
#else
    printf( "ERROR: %s\n", buf );

    if ( g_bPause )
    {
        printf( "Conversion aborted.  Hit key to continue.\n" );
        fflush( stdout );
        _getch();
    }
    else
    {
        fflush( stdout );
    }

    exit( 0 );
#endif
}


static char *GetVariableName( sval_u val )
{
#line 122
    assert( val.node[0].type == ENUM_simple_variable );

    return val.node[1].stringValue;
}


static Variable *EmitOpEquality( Variable *var1, Variable *var2 )
{
    return new OpEquality( var1, var2 );
}


static Variable *EmitOpInequality( Variable *var1, Variable *var2 )
{
    return new OpInequality( var1, var2 );
}


static Variable *EmitConstString( std::string value )
{
    return new ConstString( value );
}


static Variable *EmitConstInt( int value )
{
    char buf[128];

    sprintf( buf, "%d", value );

    return new ConstString( buf );
}


static Variable *EmitConstNull( void )
{
    return new ConstNull;
}


static Variable *EmitOpConditional( Variable *var1, Variable *var2, Variable *var3 )
{
#line 157
    assert( var1->m_type->CastTypeInteger() );

    return new OpConditional( var1, var2, var3 );
}


static Variable *EmitOpLogicalAnd( Variable *var1, Variable *var2 )
{
    return new OpLogicalAnd( var1, var2 );
}


static Variable *EmitOpLogicalOr( Variable *var1, Variable *var2 )
{
    return new OpLogicalOr( var1, var2 );
}


Variable *GetVariable( sval_u val, VariableList *scope )
{
    switch ( val.node[0].type )
    {
    case ENUM_simple_variable:
        return scope->GetVariable( val.node[1].stringValue );

    case ENUM_equality:
        return EmitOpEquality( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );

    case ENUM_inequality:
        return EmitOpInequality( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );

    case ENUM_string_value:
        return EmitConstString( val.node[1].stringValue );

    case ENUM_int_constant:
        return EmitConstInt( val.node[1].intValue );

    case ENUM_null:
        return EmitConstNull();

    case ENUM_conditional:
        return EmitOpConditional( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ),
                                  GetVariable( val.node[3], scope ) );

    case ENUM_logical_and:
        return EmitOpLogicalAnd( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );

    case ENUM_logical_or:
        return EmitOpLogicalOr( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );
    }

#line 203
    assertmsg( 0, "unknown type in GetVariable" );

    return 0;
}


void EmitParameterList( std::vector< Variable * > *variables, sval_u val, VariableList *scope )
{
    sval_u *node;

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        Variable *variable = GetVariable( node[0], scope );

#line 215
        assert( variable );

        variables->push_back( variable );
    }
}


static Command *EmitCommand( sval_u val, VariableList *scope )
{
    Command *command;

    if ( val.node[0].type != ENUM_command )
    {
        return 0;
    }

    command = new Command;

    command->name = val.node[1].stringValue;

    EmitParameterList( &command->params, val.node[2], scope );

    return command;
}


static void EmitObjectInfoCommands( ObjectInfo *info, sval_u val, VariableList *scope )
{
    sval_u *node;

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        info->m_commands.push_back( EmitCommand( node[0], scope ) );
    }
}


static Type *EmitTypeEnum( sval_u val )
{
    sval_u      *node;
    const char **names;
    int          count;
    int          i;

    count = 0;

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        count++;
    }

    names = count ? (const char **)_alloca( count * sizeof( *names ) ) : 0;

    for ( node = val.node[0].node[1].node, i = 0; node; node = node[1].node, i++ )
    {
        names[i] = node[0].node[1].stringValue;
    }

    return new TypeEnum( names, count );
}


#ifndef CONVERTER
// original name unknown
static Type *EmitKeyEnum( sval_u val, sval_u pos )
{
    sval_u                            *node;
    std::vector< std::string >         keys;
    std::set< std::string >            names;
    std::set< std::string >::iterator  it;
    const char                        *key;
    const char                       **list;
    int                                count;
    unsigned int                       i;

    if ( !g_useKeyLists )
    {
        return new TypeEnum( 0, 0 );
    }

    keys.push_back( "" );

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        if ( node[0].node[0].type != ENUM_string_value )
        {
            Error( pos.intValue, "keyenum type with bad parameter list" );
        }

        GetKeyList( &keys, node[0].node[1].stringValue );
    }

    for ( i = 0; i < keys.size(); i++ )
    {
        key = strchr( keys[i].c_str(), ':' );

        if ( key )
        {
            names.insert( key + 1 );
        }
        else
        {
            names.insert( keys[i] );
        }
    }

    list = (const char **)_alloca( names.size() * sizeof( *list ) );

    for ( it = names.begin(), count = 0; it != names.end(); it++, count++ )
    {
        list[count] = it->c_str();
    }

    return new TypeEnum( list, count );
}


#endif
static Type *EmitTypeInteger( int defaultValue, int minValue, int maxValue )
{
    return new TypeInteger( defaultValue, minValue, maxValue );
}


static Type *EmitTypeFloat( float defaultValue, float minValue, float maxValue )
{
    return new TypeFloat( defaultValue, minValue, maxValue );
}


static Type *EmitTypeColor( float red, float green, float blue, float alpha )
{
    return new TypeColor( red, green, blue, alpha );
}


void EmitTypeStructFields( TypeStruct *type, sval_u val )
{
    sval_u      *node;
    std::string  name;

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        sval_u member = node[0];

        name = GetVariableName( member.node[2] );

        type->m_members[name] = EmitType( member.node[1] );
    }
}


static Type *EmitTypeStruct( sval_u val )
{
    TypeStruct *type;

    type = new TypeStruct;

    EmitTypeStructFields( type, val );

    return type;
}


static Type *EmitTypeMap( sval_u val )
{
    return new TypeMap( EmitType( val ) );
}


static Type *EmitTypeString( void )
{
    return new TypeString( "" );
}


Type *EmitTypeStringDefault( const char *value )
{
    return new TypeString( value );
}


static Type *EmitTypeRef( sval_u val ) // original name unknown
{
    return new TypeRef( EmitType( val ) );
}


static Type *EmitTypeData( void )
{
    return new TypeData;
}


static Type *EmitTypeDataname( void ) // original name unknown
{
    return new TypeDataname;
}


float GetFloat( sval_u val )
{
    switch ( val.node[0].type )
    {
    case ENUM_float_value:
        return val.node[1].floatValue;

    case ENUM_int_value:
        return (float)val.node[1].intValue;
    }

#line 379
    assertmsg( 0, "unknown type in GetFloat" );

    return 0.0f;
}


static Type *EmitType( sval_u val )
{
    switch ( val.node[0].type )
    {
    case ENUM_enum:
        return EmitTypeEnum( val.node[1] );

    case ENUM_int:
        return EmitTypeInteger( val.node[1].intValue, val.node[2].intValue, val.node[3].intValue );

    case ENUM_float:
        return EmitTypeFloat( GetFloat( val.node[1] ), GetFloat( val.node[2] ), GetFloat( val.node[3] ) );

    case ENUM_color:
        return EmitTypeColor( GetFloat( val.node[1] ), GetFloat( val.node[2] ), GetFloat( val.node[3] ),
                              GetFloat( val.node[4] ) );

    case ENUM_struct:
        return EmitTypeStruct( val.node[1] );

    case ENUM_map:
        return EmitTypeMap( val.node[1] );

    case ENUM_string:
        return EmitTypeString();

    case ENUM_string_default:
        return EmitTypeStringDefault( val.node[1].stringValue );

    case ENUM_ref:
        return EmitTypeRef( val.node[1] );

    case ENUM_data:
        return EmitTypeData();

    case ENUM_dataname:
        return EmitTypeDataname();

    case ENUM_keyenum:
#ifndef CONVERTER
        return EmitKeyEnum( val.node[1], val.node[2] );
#else
        return EmitTypeString();
#endif
    }

#line 428
    assertmsg( 0, "unknown type in EmitType" );

    return 0;
}


static Variable *CreateVariable( sval_u nameVal, const char *name, Type *type, VariableList *scope )
{
    try
    {
        return scope->CreateVariable( name, type );
    }
    catch ( const char *error )
    {
        Error( 0, "%s\nwhile processing '%s'\n", error, name );
    }

    return 0;
}


static Variable *EmitVariable( sval_u val, VariableList *scope )
{
    Variable *variable;
    Type     *type;

#line 452
    assert( scope );

    switch ( val.node[0].type )
    {
    case ENUM_events:
        variable = EmitVariable( val.node[1], scope );

        variable->m_initExpr          = new InitExpr();
        variable->m_initExpr->m_val   = val.node[2];
        variable->m_initExpr->m_scope = scope;

        return variable;

    case ENUM_variable:
#ifndef CONVERTER
        if ( g_useKeyLists && val.node[5].typeDef )
        {
            TypeEnum *typeEnum = val.node[5].typeDef->CastTypeEnum();

            if ( typeEnum && !typeEnum->m_values )
            {
                delete typeEnum;
                val.node[5].typeDef = 0;
            }
        }

#endif
        if ( !val.node[5].typeDef )
        {
            val.node[4].stringValue = GetVariableName( val.node[2] );
            val.node[5].typeDef     = EmitType( val.node[1] );
        }

        return CreateVariable( val.node[2], val.node[4].stringValue, val.node[5].typeDef, scope );

    case ENUM_variable_param:
        type = val.node[6].typeDef;

        if ( !type )
        {
            val.node[5].stringValue = GetVariableName( val.node[2] );
            type                    = EmitType( val.node[1] );
            val.node[6].typeDef     = type;
            type->m_param           = new InitExpr();
            type->m_param->m_val    = val.node[3];
        }

        type->m_param->m_scope = scope;

        return CreateVariable( val.node[2], val.node[5].stringValue, val.node[6].typeDef, scope );
    }

    return 0;
}


void EmitVariables( sval_u val, VariableList *scope, std::vector< Variable * > *vars )
{
    sval_u *node;

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        Variable *variable = EmitVariable( node[0], scope );

        if ( vars )
        {
            vars->push_back( variable );
        }
    }
}


static std::map< std::string, sval_u > g_parsedDefData;
static std::map< std::string, bool >   g_parsedDefValid;


sval_u *GetParseData( std::string fileName )
{
    std::map< std::string, bool >::iterator  it;
    std::string                              path;
    FILE                                    *f;
    int                                      len;
    char                                    *buf;
    sval_u                                   root;

    it = g_parsedDefValid.find( fileName );

    if ( it != g_parsedDefValid.end() )
    {
        if ( !it->second )
        {
            return 0;
        }

        return &g_parsedDefData[fileName];
    }

    path = g_basedir + "deffiles" + "/" + fileName;

    f = fopen( path.c_str(), "rb" );

    if ( !f )
    {
        g_parsedDefValid[fileName] = false;
        return 0;
    }

    fseek( f, 0, SEEK_END );
    len = ftell( f );

    if ( len <= 0 )
    {
        g_parsedDefValid[fileName] = false;
        return 0;
    }

    fseek( f, 0, SEEK_SET );

    buf = (char *)malloc( len + 2 );

    buf[len]     = '\n';
    buf[len + 1] = 0;

    fread( buf, 1, len, f );
    fclose( f );

    if ( !Parse( buf, ParseCallback, &root ) )
    {
        g_parsedDefValid[fileName] = false;
        return 0;
    }

    g_parsedDefValid[fileName] = true;
    g_parsedDefData[fileName]  = root;

    return &g_parsedDefData[fileName];
}


bool EmitDef( ValueData *data )
{
    sval_u                              *parseData;
    std::vector< Variable * >            vars;
    std::vector< Variable * >::iterator  it;
#ifndef CONVERTER
    eventTable_t                        *old;

    old          = g_eventTable;
    g_eventTable = data->m_eventTable;
#endif

    parseData = GetParseData( data->getFilename() );

    if ( !parseData )
    {
#ifndef CONVERTER
        g_eventTable = old;
#endif
        return false;
    }

#line 596
    assert( parseData->node[0].type == ENUM_main );

    EmitVariables( parseData->node[1], data->m_list, &vars );

    data->m_list->InitValues( 0 );

#ifndef CONVERTER
    g_eventTable = old;

#endif
    return true;
}


static void EmitObjectInfo( Object *object, sval_u val, VariableList *scope )
{
    switch ( val.node[0].type )
    {
    case ENUM_event:
#ifndef CONVERTER
        {
            ObjectInfo *info = object->AddEvent( g_eventTable, val.node[1].stringValue );

            EmitObjectInfoCommands( info, val.node[2], scope );
        }
#endif
        return;

    case ENUM_exec:
        {
            ObjectInfo info( object );

            EmitObjectInfoCommands( &info, val.node[1], scope );
            info.Process();
        }
        return;
#ifndef CONVERTER

    case ENUM_filter:
        SetDataVariables( static_cast< ListBox * >( object ), val.node[1], val.node[2], scope );
        return;
#endif
    }

#line 676
    assertmsg( 0, "unknown command in EmitObjectInfo" );
}


void EmitObjectInfoList( Object *object, sval_u val, VariableList *scope )
{
    sval_u *node;

    for ( node = val.node[0].node[1].node; node; node = node[1].node )
    {
        EmitObjectInfo( object, node[0], scope );
    }
}


void GetErrorLineInfo( const char *text, const char *pos, int *line, std::string *lineText, std::string *marker )
{
    const char *p;
    const char *lineStart;
    const char *end;
    char       *buf;
    int         column;
    int         len;

    *line     = 1;
    column    = 0;
    lineStart = text;

    for ( p = text; ( p < pos || ( *p && *p <= ' ' ) ) && *p; p++ )
    {
        if ( *p == '\n' )
        {
            lineStart = p + 1;
            ( *line )++;
            column = 0;
        }
        else
        {
            column++;
        }
    }

    for ( end = lineStart; *end && *end != '\n'; end++ )
    {
    }

    len = end - lineStart;
    buf = (char *)_alloca( len + 2 );

    memcpy( buf, lineStart, len );
    buf[len] = 0;

    *lineText = buf;

#line 725
    assert( column <= len );

    buf[column]     = '^';
    buf[column + 1] = 0;

    *marker = buf;
#ifndef CONVERTER
}


static std::map< std::string, std::vector< std::string > >       g_keyLists;     // original name unknown
std::map< std::string, std::map< std::string, std::string > >    g_gdfs;         // original name unknown


// original name unknown
void AddGdfEntries( std::string fileName, VariableList *scope )
{
    std::string  path;
    Variable    *variable;

    for ( variable = scope->m_head.m_next; variable != &scope->m_head; variable = variable->m_next )
    {
#line 744
        assert( variable->m_type->CastTypeData() );

        path = ( (ValueData *)variable->m_value )->m_fileName;

        g_gdfs[path][variable->m_name] = fileName;
    }
}


// original name unknown
void GetKeyList( std::vector< std::string > *keys, std::string name )
{
    std::vector< std::string >           &list = g_keyLists[name];
    std::vector< std::string >::iterator  it;

    for ( it = list.begin(); it != list.end(); it++ )
    {
        keys->push_back( *it );
    }
}


// original name unknown
static void AddKeys( std::string fileName, VariableList *scope )
{
    std::string  path;
    Variable    *variable;
    int          i;

    for ( variable = scope->m_head.m_next; variable != &scope->m_head; variable = variable->m_next )
    {
#line 760
        assert( variable->m_type->CastTypeData() );

        path = ( (ValueData *)variable->m_value )->m_fileName;

        for ( i = path.size() - 1; i >= 0; i-- )
        {
            path[i] = tolower( path[i] );
        }

        g_keyLists[path].push_back( variable->m_name );
    }

    AddGdfEntries( fileName, scope );
}


void AddKeyList( std::string fileName )
{
    TypeMap      mapType;
    TypeData     dataType;
    std::string  path;
    FILE        *f;
    int          len;
    char        *buf;
    char        *text;
    Variable    *variable;

    path = g_basedir + fileName;

    f = fopen( path.c_str(), "rb" );

    if ( !f )
    {
        return;
    }

    fseek( f, 0, SEEK_END );
    len = ftell( f );

    if ( len <= 0 )
    {
        fclose( f );
        return;
    }

    fseek( f, 0, SEEK_SET );

    buf  = (char *)malloc( len + 1 );
    text = buf;

    if ( (int)fread( buf, 1, len, f ) != len )
    {
        free( buf );
        printf( "ERROR: Short read in AddKeyList of '%s'\n", path.c_str() );
        fclose( f );
        return;
    }

    fclose( f );
    buf[len] = 0;

    mapType.m_type = &dataType;
    variable       = mapType.CreateVariable();

    if ( !variable->fromScript( &text ) )
    {
        free( buf );
        delete variable;
        printf( "\n************ ERROR ************\n" );
        printf( "Could not parse '%s'\n", path.c_str() );
        return;
    }

    free( buf );

    AddKeys( path, &( (ValueMap *)variable->m_value )->m_list );

    delete variable;
}


void OpenCommandLineFile( void );


// original name unknown
void LoadGdtFiles( void )
{
    if ( !g_useKeyLists )
    {
        g_keyLists.clear();
        ProcessAllGdtDirs( AddKeyList, 0 );
        g_useKeyLists = true;
        OpenCommandLineFile();
    }
#endif
}


static void ProcessGdtDir( void ( *callback )( std::string ), std::string dir )
{
    char *list[MAX_FOUND_FILES];
    int   count;
    int   i;

    count = 0;

    Sys_ListFilteredFiles( ( g_basedir + dir ).c_str(), "", "*.gdt", list, &count, MAX_FOUND_FILES );

    for ( i = 0; i < count; i++ )
    {
        callback( dir + "\\" + list[i] );
        free( list[i] );
    }
}


void ProcessAllGdtDirs( void ( *callback )( std::string ), int stageId )
{
    std::string dir;
    int         i;

#line 882
    assert( stageId == 0 || stageId == 1 );

    if ( stageId == 0 )
    {
        assert( sourceDirs[ ARRAY_COUNT( sourceDirs ) - 1 ] == NULL );

        for ( i = 0; sourceDirs[i]; i++ )
        {
            dir = sourceDirs[i];
            ProcessGdtDir( callback, dir );
        }
    }
    else
    {
        if ( !g_gamedir.length() )
        {
            return;
        }

#line 899
        assert( subAssetSourceDirs[ ARRAY_COUNT( subAssetSourceDirs ) - 1 ] == NULL );

        for ( i = 0; subAssetSourceDirs[i]; i++ )
        {
            dir = "sub_assets\\" + g_gamedir + subAssetSourceDirs[i];
            ProcessGdtDir( callback, dir );
        }
    }
}
