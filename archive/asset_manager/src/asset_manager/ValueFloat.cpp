/* Original: e:\trees\asset_manager\asset_manager\ValueFloat.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x00429540 */
ValueFloat::ValueFloat( Variable *variable ) : Value( variable )
{
    m_value = variable->m_type->CastTypeFloat()->m_default;
}


/* 0x004295a0 */
ValueFloat::ValueFloat( double value, Variable *variable ) : Value( variable )
{
    m_value = value;
}


/* 0x004295c0, original name unknown */
std::string ValueFloat::toString( void )
{
    char text[128];

    sprintf( text, "%g", m_value );

    return text;
}


/* 0x00429670 */
std::string ValueFloat::toScript( int indent )
{
    char text[128];

    if ( m_parent->m_type->CastTypeFloat()->m_min > m_value )
    {
        SetFloat( m_parent->m_type->CastTypeFloat()->m_min );
    }
    else if ( m_parent->m_type->CastTypeFloat()->m_max < m_value )
    {
        SetFloat( m_parent->m_type->CastTypeFloat()->m_max );
    }

    sprintf( text, "\"%g\"\n", m_value );

    return text;
}


/* 0x00429730 */
void ValueFloat::fromString( std::string value )
{
    SetFloat( atof( value.c_str() ) );
}


/* 0x004297a0 */
bool ValueFloat::fromScript( char **text )
{
    SetFloat( atof( COM_Parse( text ) ) );

    return true;
}


/* 0x00429630, original name unknown */
void ValueFloat::SetFloat( double value )
{
    m_value = value;

    SetModified();
}
