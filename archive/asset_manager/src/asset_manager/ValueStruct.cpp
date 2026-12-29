#include "ValueStruct.h"
#include "TypeStruct.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"


ValueStruct::ValueStruct( Variable *variable ) : Value( variable )
{
    std::map< std::string, Type * >::iterator fromVar;

    m_list.m_owner = this;

    for ( fromVar = variable->m_type->CastTypeStruct()->m_members.begin();
          fromVar != variable->m_type->CastTypeStruct()->m_members.end(); fromVar++ )
    {
#line 14
        assert( fromVar->first.length() );

        m_list.CreateVariable( fromVar->first, fromVar->second );
    }
}


std::string ValueStruct::toScript( int indent )
{
    return "\n" + MakeTabs( indent ) + "{\n"
        + m_list.toScript( indent + 1 )
        + MakeTabs( indent ) + "}\n";
}


bool ValueStruct::fromScript( char **text )
{
    std::string token;

    token = COM_Parse( text );

    if ( token != "{" )
    {
        return false;
    }

    if ( !m_list.fromScript( text ) )
    {
        return false;
    }

    token = COM_Parse( text );

    if ( token != "}" )
    {
        return false;
    }

    Updated();

    return true;
}


void ValueStruct::fromString( std::string value )
{
#line 48
    assertmsg( false, "ValueStruct::fromString called" );
}


void ValueStruct::CopyFrom( ValueStruct *value )
{
    m_list.CopyFrom( value ? &value->m_list : 0 );
}


void ValueStruct::InitValues( Variable *variable )
{
    m_list.InitValues( variable );
}


VariableListBase *ValueStruct::GetList( void )
{
    return &m_list;
}
