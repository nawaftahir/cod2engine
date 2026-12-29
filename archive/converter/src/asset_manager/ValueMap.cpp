#include <stdio.h>

#include "ValueMap.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"


std::string ValueMap::toScript( int indent )
{
    std::string  script;
    Variable    *var;

    script += "\n" + MakeTabs( indent ) + "{\n";

    for ( var = m_list.m_head.m_next; var != &m_list.m_head; var = var->m_next )
    {
        script += var->toScript( indent + 1 );
    }

    script += MakeTabs( indent ) + "}\n";

    return script;
}


bool ValueMap::fromScript( char **text )
{
    std::string  token;
    Variable    *var;

    token = COM_Parse( text );

    if ( token != "{" )
    {
        return false;
    }

    while ( 1 )
    {
        token = COM_Parse( text );

        if ( !*text )
        {
            break;
        }

        if ( token == "}" )
        {
            COM_RestoreParseSession( text );
            break;
        }

        if ( m_list.GetVariable( token ) )
        {
            printf( "duplicate entry '%s'\n", token.c_str() );
            return false;
        }

        var = CreateEntry( token );

        if ( !var )
        {
            return false;
        }

        if ( !var->fromScript( text ) )
        {
            return false;
        }
    }

    token = COM_Parse( text );

    if ( token != "}" )
    {
        return false;
    }

    Updated();

    return true;
}


ValueMap::ValueMap( Variable *variable, Type *valueType ) : Value( variable )
{
    m_valueType    = valueType;
    m_list.m_owner = this;
}


void ValueMap::ProcessEvent( Command *command, Variable *variable )
{
    if ( command->name == "newentry" )
    {
        std::string key;

#line 159
        assert( command->params.size() == 1 );

        key = command->params[0]->m_value->CastString();

        if ( !m_list.GetVariable( key ) )
        {
            CreateEntry( key );
            Updated();
        }
        return;
    }

    Value::ProcessEvent( command, variable );
}


void ValueMap::fromString( std::string value )
{
#line 430
    assertmsg( false, "ValueMap::fromString called" );
}


void ValueMap::Clear( void )
{
    m_list.Clear();
}


void ValueMap::InitValues( Variable *variable )
{
    m_list.InitValues( variable );
}


Variable *ValueMap::CreateEntry( std::string name )
{
    return m_list.CreateVariable( name, m_valueType );
}


ValueMap::~ValueMap()
{
    Clear();
}
