/* Original: e:\trees\asset_manager\asset_manager\ValueInt.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x004297d0 */
ValueInt::ValueInt( Variable *variable ) : Value( variable )
{
    m_value = variable->m_type->CastTypeInteger()->m_default;
}


/* 0x00429830 */
ValueInt::ValueInt( int value, Variable *variable ) : Value( variable )
{
    m_value = value;
}


/* 0x00429850, original name unknown */
std::string ValueInt::toString( void )
{
    char text[128];

    sprintf( text, "%d", m_value );

    return text;
}


/* 0x004298f0 */
std::string ValueInt::toScript( int indent )
{
    char text[128];

    if ( m_value < m_parent->m_type->CastTypeInteger()->m_min )
    {
        SetInt( m_parent->m_type->CastTypeInteger()->m_min );
    }
    else if ( m_value > m_parent->m_type->CastTypeInteger()->m_max )
    {
        SetInt( m_parent->m_type->CastTypeInteger()->m_max );
    }

    sprintf( text, "\"%d\"\n", m_value );

    return text;
}


/* 0x004299a0 */
void ValueInt::fromString( std::string value )
{
    SetInt( atoi( value.c_str() ) );
}


/* 0x00429a10 */
bool ValueInt::fromScript( char **text )
{
    SetInt( atoi( COM_Parse( text ) ) );

    return true;
}


/* 0x004298b0, original name unknown */
void ValueInt::SetInt( int value )
{
    m_value = value;

    SetModified();
}
