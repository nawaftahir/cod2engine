#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <malloc.h>
#include <conio.h>
#include <map>

#include "parser.h"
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
#include "converter.h"
#include "q_import.h"
#include "assertive.h"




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

std::string g_basedir;
std::string g_gamedir;


static Type *EmitType( sval_u val );


static void ParseCallback( const char *name, const char *text )
{
}


void Error( int pos, const char *fmt, ... )
{
    char    buf[1024];
    va_list args;

    va_start( args, fmt );
    vsprintf( buf, fmt, args );
    va_end( args );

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


static Type *EmitTypeRef( sval_u val )
{
    return new TypeRef( EmitType( val ) );
}


static Type *EmitTypeData( void )
{
    return new TypeData;
}


static Type *EmitTypeDataname( void )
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
        return EmitTypeString();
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

    parseData = GetParseData( data->getFilename() );

    if ( !parseData )
    {
        return false;
    }

#line 596
    assert( parseData->node[0].type == ENUM_main );

    EmitVariables( parseData->node[1], data->m_list, &vars );

    data->m_list->InitValues( 0 );

    return true;
}


static void EmitObjectInfo( Object *object, sval_u val, VariableList *scope )
{
    switch ( val.node[0].type )
    {
    case ENUM_event:
        return;

    case ENUM_exec:
        {
            ObjectInfo info( object );

            EmitObjectInfoCommands( &info, val.node[1], scope );
            info.Process();
        }
        return;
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
#line 886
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
