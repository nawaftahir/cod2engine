/* Original: e:\trees\asset_manager\asset_manager\parser.cpp */

#include "ListBox.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#include <malloc.h>

#include <set>

#include "parser.h"
#include "resdef.h"
#include "q_import.h"
#include "assertive.h"

#define ARRAY_COUNT( array ) ( sizeof( array ) / sizeof( ( array )[0] ) )

#define MAX_GDT_FILES 4096

static const char *sourceDirs[] =               /* 0x0044510c */
{
    "aitype",
    "model_export",
    "source_data",
    "temp_assets",
    "texture_assets",
    "xanim_export",
    NULL
};

static const char *subAssetSourceDirs[] =       /* 0x0044f2a4 */
{
    NULL
};

/* Original names unknown from here to g_sourceDir. */
bool g_useKeyLists = false;                                                                 /* 0x0044f2a8 */

std::string g_sourceDir;                                                              /* 0x0044f2c4 */

std::string g_subDir;                                                          /* 0x0044f2f8 */

extern eventTable_t *g_eventTable;       /* resdef.cpp */


static Type *EmitType( parseVal_t val );
void GetKeyList( std::vector< std::string > *keys, std::string name );


/* 0x004110a0, original name unknown */
static void ParseCallback( const char *name, const char *text )
{
}


/* 0x004110b0 */
void Grammar_Error( int pos, const char *fmt, ... )
{
    char    buf[1024];
    va_list args;

    va_start( args, fmt );
    vsprintf( buf, fmt, args );
    va_end( args );

    MessageBox( NULL, buf, "error", MB_OK );

    ExitProcess( 0 );
}


/* 0x00411100 */
static char *GetName( parseVal_t val )
{
#line 122
    assert( val.node[0].type == ENUM_simple_variable );

    return val.node[1].string;
}


/* 0x00411150, original name unknown */
static Variable *EmitEquality( Variable *var1, Variable *var2 )
{
    return new OpEquality( var1, var2 );
}


/* 0x004111b0, original name unknown */
static Variable *EmitInequality( Variable *var1, Variable *var2 )
{
    return new OpInequality( var1, var2 );
}


/* 0x00411210, original name unknown */
static Variable *EmitStringValue( std::string value )
{
    return new VariableLiteral( value );
}


/* 0x00411290, original name unknown */
static Variable *EmitIntConstant( int value )
{
    char buf[128];

    sprintf( buf, "%d", value );

    return new VariableLiteral( std::string( buf ) );
}


/* 0x00411330, original name unknown */
static Variable *EmitNull( void )
{
    return new VariableNull;
}


/* 0x00411390, original name unknown */
static Variable *EmitConditional( Variable *var1, Variable *var2, Variable *var3 )
{
#line 157
    assert( var1->m_type->CastTypeInteger() );

    return new OpConditional( var1, var2, var3 );
}


/* 0x00411440, original name unknown */
static Variable *EmitLogicalAnd( Variable *var1, Variable *var2 )
{
    return new OpLogicalAnd( var1, var2 );
}


/* 0x004114a0, original name unknown */
static Variable *EmitLogicalOr( Variable *var1, Variable *var2 )
{
    return new OpLogicalOr( var1, var2 );
}


/* 0x00411500 */
Variable *GetVariable( parseVal_t val, VariableScope *scope )
{
    switch ( val.node[0].type )
    {
    case ENUM_simple_variable:
        return scope->GetVariable( val.node[1].string );

    case ENUM_equality:
        return EmitEquality( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );

    case ENUM_inequality:
        return EmitInequality( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );

    case ENUM_string_value:
        return EmitStringValue( val.node[1].string );

    case ENUM_int_constant:
        return EmitIntConstant( val.node[1].integer );

    case ENUM_null:
        return EmitNull();

    case ENUM_conditional:
        return EmitConditional( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ),
                                GetVariable( val.node[3], scope ) );

    case ENUM_logical_and:
        return EmitLogicalAnd( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );

    case ENUM_logical_or:
        return EmitLogicalOr( GetVariable( val.node[1], scope ), GetVariable( val.node[2], scope ) );
    }

#line 203
    assertmsg( 0, "unknown type in GetVariable" );

    return 0;
}


/* 0x00418bb0 */
void EmitParameterList( std::vector< Variable * > *variables, parseVal_t val, VariableScope *scope )
{
    parseListItem_t *item;

    for ( item = val.list->head->next; item; item = item->next )
    {
        Variable *variable = GetVariable( item->value, scope );

#line 215
        assert( variable );

        variables->push_back( variable );
    }
}


/* 0x004116e0 */
static Type *EmitEnum( parseVal_t val )
{
    parseListItem_t  *item;
    const char      **names;
    int               count;
    int               i;

    count = 0;

    for ( item = val.list->head->next; item; item = item->next )
    {
        count++;
    }

    names = count ? (const char **)_alloca( count * sizeof( *names ) ) : 0;

    for ( item = val.list->head->next, i = 0; item; item = item->next, i++ )
    {
        names[i] = item->value.node[1].string;
    }

    return new TypeEnum( names, count );
}


/* 0x0041b650, original name unknown */
static Type *EmitKeyEnum( parseVal_t val, parseVal_t pos )
{
    parseListItem_t                  *item;
    std::vector< std::string >        keys;
    std::set< std::string >           names;
    std::set< std::string >::iterator it;
    const char                       *key;
    const char                      **list;
    int                               count;
    unsigned int                      i;

    if ( !g_useKeyLists )
    {
        return new TypeEnum( 0, 0 );
    }

    keys.push_back( "" );

    for ( item = val.list->head->next; item; item = item->next )
    {
        if ( item->value.node[0].type != ENUM_string_value )
        {
            Grammar_Error( pos.integer, "keyenum type with bad parameter list" );
        }

        GetKeyList( &keys, item->value.node[1].string );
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


/* 0x004117a0, original name unknown */
static Type *EmitInt( int defaultValue, int minValue, int maxValue )
{
    return new TypeInt( defaultValue, minValue, maxValue );
}


/* 0x00411810, original name unknown */
static Type *EmitFloat( float defaultValue, float minValue, float maxValue )
{
    return new TypeFloat( defaultValue, minValue, maxValue );
}


/* 0x00411880, original name unknown */
static Type *EmitColor( float red, float green, float blue, float alpha )
{
    return new TypeColor( red, green, blue, alpha );
}


/* 0x004196b0 */
static void EmitStructMembers( TypeStruct *type, parseVal_t val )
{
    parseListItem_t *item;
    std::string      name;

    for ( item = val.list->head->next; item; item = item->next )
    {
        parseVal_t member = item->value;

        name = GetName( member.node[2] );

        type->m_members[name] = EmitType( member.node[1] );
    }
}


/* 0x004197a0 */
static Type *EmitStruct( parseVal_t val )
{
    TypeStruct *type;

    type = new TypeStruct;

    EmitStructMembers( type, val );

    return type;
}


/* 0x004118f0, original name unknown */
static Type *EmitMap( parseVal_t val )
{
    return new TypeMap( EmitType( val ) );
}


/* 0x00411950, original name unknown */
static Type *EmitString( void )
{
    return new TypeString( "" );
}


/* 0x004119b0, original name unknown */
static Type *EmitStringDefault( const char *value )
{
    return new TypeString( value );
}


/* 0x00411a10, original name unknown */
static Type *EmitRef( parseVal_t val )
{
    return new TypeRef( EmitType( val ) );
}


/* 0x00411a70, original name unknown */
static Type *EmitData( void )
{
    return new TypeData;
}


/* 0x00411ad0, original name unknown */
static Type *EmitDataname( void )
{
    return new TypeDataname;
}


/* 0x00411b30 */
float GetFloat( parseVal_t val )
{
    switch ( val.node[0].type )
    {
    case ENUM_float_value:
        return val.node[1].number;

    case ENUM_int_value:
        return (float)val.node[1].integer;
    }

#line 379
    assertmsg( 0, "unknown type in GetFloat" );

    return 0.0f;
}


/* 0x0041b950 */
static Type *EmitType( parseVal_t val )
{
    switch ( val.node[0].type )
    {
    case ENUM_enum:
        return EmitEnum( val.node[1] );

    case ENUM_int:
        return EmitInt( val.node[1].integer, val.node[2].integer, val.node[3].integer );

    case ENUM_float:
        return EmitFloat( GetFloat( val.node[1] ), GetFloat( val.node[2] ), GetFloat( val.node[3] ) );

    case ENUM_color:
        return EmitColor( GetFloat( val.node[1] ), GetFloat( val.node[2] ), GetFloat( val.node[3] ),
                          GetFloat( val.node[4] ) );

    case ENUM_struct:
        return EmitStruct( val.node[1] );

    case ENUM_map:
        return EmitMap( val.node[1] );

    case ENUM_string:
        return EmitString();

    case ENUM_string_default:
        return EmitStringDefault( val.node[1].string );

    case ENUM_ref:
        return EmitRef( val.node[1] );

    case ENUM_data:
        return EmitData();

    case ENUM_dataname:
        return EmitDataname();

    case ENUM_keyenum:
        return EmitKeyEnum( val.node[1], val.node[2] );
    }

#line 428
    assertmsg( 0, "unknown type in EmitType" );

    return 0;
}


/* 0x00411b90, original name unknown */
static Variable *AddVariable( parseVal_t nameVal, const char *name, Type *type, VariableScope *scope )
{
    try
    {
        return scope->CreateVariable( name, type );
    }
    catch ( const char *error )
    {
        Grammar_Error( 0, "%s\nwhile processing '%s'\n", error, name );
    }

    return 0;
}


/* 0x0041baf0 */
static Variable *EmitVariable( parseVal_t val, VariableScope *scope )
{
    Variable *variable;
    Type     *type;

#line 452
    assert( scope );

    switch ( val.node[0].type )
    {
    case ENUM_variable_exec:
        variable = EmitVariable( val.node[1], scope );

        variable->m_events          = new parseInfo_t();
        variable->m_events->m_val   = val.node[2];
        variable->m_events->m_scope = scope;

        return variable;

    case ENUM_variable:
        if ( g_useKeyLists && val.node[5].typeDef )
        {
            TypeEnum *typeEnum = val.node[5].typeDef->CastTypeEnum();

            if ( typeEnum && !typeEnum->m_values )
            {
                delete typeEnum;
                val.node[5].typeDef = 0;
            }
        }

        if ( !val.node[5].typeDef )
        {
            val.node[4].string  = GetName( val.node[2] );
            val.node[5].typeDef = EmitType( val.node[1] );
        }

        return AddVariable( val.node[2], val.node[4].string, val.node[5].typeDef, scope );

    case ENUM_variable_param:
        type = val.node[6].typeDef;

        if ( !type )
        {
            val.node[5].string  = GetName( val.node[2] );
            type                = EmitType( val.node[1] );
            val.node[6].typeDef = type;
            type->m_param       = new parseInfo_t();
            type->m_param->m_val = val.node[3];
        }

        type->m_param->m_scope = scope;

        return AddVariable( val.node[2], val.node[5].string, val.node[6].typeDef, scope );
    }

    return 0;
}


/* 0x0041bc70 */
void EmitVariables( parseVal_t val, VariableScope *scope, std::vector< Variable * > *vars )
{
    parseListItem_t *item;

    for ( item = val.list->head->next; item; item = item->next )
    {
        Variable *variable = EmitVariable( item->value, scope );

        if ( vars )
        {
            vars->push_back( variable );
        }
    }
}


static std::map< std::string, parseVal_t > g_parseData;                             /* 0x0044f2e0 */

static std::map< std::string, bool > g_processed;                                      /* 0x0044f2b8 */


/* 0x00419800 */
parseVal_t *GetParseData( std::string fileName )
{
    std::map< std::string, bool >::iterator  it;
    std::string                              path;
    FILE                                    *f;
    int                                      len;
    char                                    *buf;
    parseVal_t                               root;

    it = g_processed.find( fileName );

    if ( it != g_processed.end() )
    {
        if ( !it->second )
        {
            return 0;
        }

        return &g_parseData[fileName];
    }

    path = g_sourceDir + "deffiles" + "/" + fileName;

    f = fopen( path.c_str(), "rb" );

    if ( !f )
    {
        g_processed[fileName] = false;
        return 0;
    }

    fseek( f, 0, SEEK_END );
    len = ftell( f );

    if ( len <= 0 )
    {
        g_processed[fileName] = false;
        return 0;
    }

    fseek( f, 0, SEEK_SET );

    buf = (char *)malloc( len + 2 );

    buf[len]     = '\n';
    buf[len + 1] = 0;

    fread( buf, 1, len, f );
    fclose( f );

    if ( !Grammar_ParseText( buf, ParseCallback, &root ) )
    {
        g_processed[fileName] = false;
        return 0;
    }

    g_processed[fileName]    = true;
    g_parseData[fileName] = root;

    return &g_parseData[fileName];
}


/* 0x0041bd00 */
bool EmitDef( ValueData *data )
{
    parseVal_t                *parseData;
    std::vector< Variable * >  vars;
    std::vector< Variable * >::iterator it;
    eventTable_t              *old;

    old          = g_eventTable;
    g_eventTable = data->m_eventTable;

    parseData = GetParseData( data->GetFileName() );

    if ( !parseData )
    {
        g_eventTable = old;
        return false;
    }

#line 596
    assert( parseData->node[0].type == ENUM_main );

    EmitVariables( parseData->node[1], data->m_list, &vars );

    data->m_list->Finalize( 0 );

    g_eventTable = old;

    return true;
}


/* 0x00418c70, original name unknown */
static Command *EmitCommand( parseVal_t val, VariableScope *scope )
{
    Command *command;

    if ( val.node[0].type != ENUM_command )
    {
        return 0;
    }

    command = new Command;

    command->name = val.node[1].string;

    EmitParameterList( &command->params, val.node[2], scope );

    return command;
}


/* 0x00418d00, original name unknown */
static void EmitCommands( Event *event, parseVal_t val, VariableScope *scope )
{
    parseListItem_t *item;

    for ( item = val.list->head->next; item; item = item->next )
    {
        event->m_commands.push_back( EmitCommand( item->value, scope ) );
    }
}


/* 0x00418d80 */
static void EmitObjectInfo( Object *object, parseVal_t val, VariableScope *scope )
{
    switch ( val.node[0].type )
    {
    case ENUM_event:
        {
            Event *event = object->AddEvent( g_eventTable, val.node[1].string );

            EmitCommands( event, val.node[2], scope );
        }
        return;

    case ENUM_exec:
        {
            Event event( object );

            EmitCommands( &event, val.node[1], scope );
            event.Fire();
        }
        return;

    case ENUM_data_view:
        SetDataVariables( static_cast< ListBox * >( object ), val.node[1], val.node[2], scope );
        return;
    }

#line 676
    assertmsg( 0, "unknown command in EmitObjectInfo" );
}


/* 0x00418ed0 */
void EmitInfoList( Object *object, parseVal_t val, VariableScope *scope )
{
    parseListItem_t *item;

    for ( item = val.list->head->next; item; item = item->next )
    {
        EmitObjectInfo( object, item->value, scope );
    }
}


/* 0x00411c20 */
void GetParseErrorLine( const char *text, const char *pos, int *line, std::string *lineText, std::string *marker )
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

    len = (int)( end - lineStart );
    buf = (char *)_alloca( len + 2 );

    memcpy( buf, lineStart, len );
    buf[len] = 0;

    *lineText = buf;

#line 725
    assert( column <= len );

    buf[column]     = '^';
    buf[column + 1] = 0;

    *marker = buf;
}


static std::map< std::string, std::vector< std::string > > g_keyLists;              /* 0x0044f2ec */

std::map< std::string, std::map< std::string, std::string > > g_gdfs;         /* 0x0044f2ac */


/* 0x0041c010, original name unknown */
void AddGdfEntries( std::string fileName, VariableScope *scope )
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


/* 0x0041b3b0, original name unknown */
void GetKeyList( std::vector< std::string > *keys, std::string name )
{
    std::vector< std::string >           &list = g_keyLists[name];
    std::vector< std::string >::iterator  it;

    for ( it = list.begin(); it != list.end(); it++ )
    {
        keys->push_back( *it );
    }
}


/* 0x0041c120, original name unknown */
static void AddKeys( std::string fileName, VariableScope *scope )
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


/* 0x0041c280 */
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

    path = g_sourceDir + fileName;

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

    variable = mapType.CreateVariable();

    if ( !variable->fromScript( &text ) )
    {
        free( buf );
        delete variable;
        printf( "\n************ ERROR ************\n" );
        printf( "Could not parse '%s'\n", path.c_str() );
        return;
    }

    free( buf );

    AddKeys( path, &( (ValueMap *)variable->m_value )->m_scope );

    delete variable;
}



/* MainFrm.cpp */
void OpenCommandLineFile( void );       /* 0x0040a2e0, original name unknown */


/* 0x0041c4d0, original name unknown */
void LoadGdtFiles( void )
{
    if ( !g_useKeyLists )
    {
        g_keyLists.clear();
        GetGdtFiles( AddKeyList, 0 );
        g_useKeyLists = true;
        OpenCommandLineFile();
    }
}


/* 0x00413a50, original name unknown */
static void ListGdtFiles( gdtCallback_t callback, std::string dir )
{
    char *list[MAX_GDT_FILES];
    int   count;
    int   i;

    count = 0;

    Sys_ListFilteredFiles_r( ( g_sourceDir + dir ).c_str(), "", "*.gdt", list, &count, MAX_GDT_FILES );

    for ( i = 0; i < count; i++ )
    {
        callback( dir + "\\" + list[i] );
        free( list[i] );
    }
}


/* 0x00413b90, original name unknown */
void GetGdtFiles( gdtCallback_t callback, int stageId )
{
    std::string dir;
    int         i;

#line 882
    assert( stageId == 0 || stageId == 1 );

    if ( stageId == 0 )
    {
#line 886
        assert( sourceDirs[ ARRAY_COUNT( sourceDirs ) - 1 ] == NULL );

        for ( i = 0; sourceDirs[i]; i++ )
        {
            dir = sourceDirs[i];
            ListGdtFiles( callback, dir );
        }
    }
    else if ( g_subDir.size() )
    {
#line 899
        assert( subAssetSourceDirs[ ARRAY_COUNT( subAssetSourceDirs ) - 1 ] == NULL );

        for ( i = 0; subAssetSourceDirs[i]; i++ )
        {
            dir = "sub_assets\\" + g_subDir + subAssetSourceDirs[i];
            ListGdtFiles( callback, dir );
        }
    }
}
