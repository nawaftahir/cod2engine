/* Original: e:\trees\asset_manager\asset_manager\ValueString.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x0042b440 */
ValueString::ValueString( Variable *variable ) : Value( variable )
{
#line 9
    assert( variable->m_type->CastTypeString() );

    m_value = variable->m_type->CastTypeString()->m_default;
}


/* 0x0042b4f0 */
bool ValueString::fromScript( char **text )
{
    m_value = COM_Parse( text );

    SetModified();

    return true;
}


/* 0x0042b520 */
void ValueString::fromString( std::string value )
{
    m_value = value;

    SetModified();
}


/* 0x0042b580, original name unknown */
std::string ValueString::toString( void )
{
    return m_value;
}


/* 0x0042b620 */
std::string ValueString::toScript( int indent )
{
    return "\"" + EscapeString( m_value ) + "\"\n";
}
