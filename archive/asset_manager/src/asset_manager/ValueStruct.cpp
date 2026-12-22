/* Original: e:\trees\asset_manager\asset_manager\ValueStruct.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x0042b6d0 */
bool ValueStruct::fromScript( char **text )
{
    std::string token;

    token = COM_Parse( text );

    if ( token != "{" )
    {
        return false;
    }

    if ( !m_scope.fromScript( text ) )
    {
        return false;
    }

    token = COM_Parse( text );

    if ( token != "}" )
    {
        return false;
    }

    SetModified();

    return true;
}


/* 0x0042b7c0 */
void ValueStruct::fromString( std::string value )
{
#line 48
    assertmsg( false, "ValueStruct::fromString called" );
}


/* 0x0042b810, original name unknown. Nothing calls it. */
void ValueStruct::CopyDeclarations( ValueStruct *value )
{
    m_scope.CopyDeclarations( value ? &value->m_scope : NULL );
}


/* 0x0042b840 */
void ValueStruct::Finalize( Variable *variable )
{
    m_scope.Finalize( variable );
}


/* 0x0042b850, original name unknown */
VariableSpace *ValueStruct::GetSpace( void )
{
    return &m_scope;
}


/* 0x0042b860 */
std::string ValueStruct::toScript( int indent )
{
    return "\n" + Indent( indent ) + "{\n"
        + m_scope.toScript( indent + 1 )
        + Indent( indent ) + "}\n";
}


/* 0x0042ba10 */
ValueStruct::ValueStruct( Variable *variable ) : Value( variable )
{
    std::map< std::string, Type * >::iterator fromVar;

    m_scope.m_owner = this;

    for ( fromVar = variable->m_type->CastTypeStruct()->m_members.begin();
          fromVar != variable->m_type->CastTypeStruct()->m_members.end(); fromVar++ )
    {
#line 14
        assert( fromVar->first.length() );

        m_scope.CreateVariable( fromVar->first, fromVar->second );
    }
}
