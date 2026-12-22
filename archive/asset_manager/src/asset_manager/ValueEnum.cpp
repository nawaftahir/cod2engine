/* Original: e:\trees\asset_manager\asset_manager\ValueEnum.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x004292d0 */
ValueEnum::ValueEnum( Variable *variable ) : Value( variable )
{
    std::string *names;

    names = variable->m_type->CastTypeEnum()->m_values;

    SetEnum( names ? *names : "" );
}


/* 0x00429400 */
ValueEnum::ValueEnum( std::string value, Variable *variable ) : Value( variable )
{
    SetEnum( value );
}


/* 0x00429150, original name unknown */
void ValueEnum::SetEnum( std::string value )
{
    TypeEnum *type;
    int       i;

    type = m_parent->m_type->CastTypeEnum();

    for ( i = 0; i < type->m_count; i++ )
    {
        if ( type->m_values[i] == value )
        {
            m_value = value;
            return;
        }
    }
}


/* 0x004291f0 */
void ValueEnum::fromString( std::string value )
{
    SetEnum( value );
    SetModified();
}


/* 0x00429260 */
bool ValueEnum::fromScript( char **text )
{
    SetEnum( COM_Parse( text ) );
    SetModified();

    return true;
}


/* 0x004292a0, original name unknown */
std::string ValueEnum::toString( void )
{
    return m_value;
}


/* 0x00429490 */
std::string ValueEnum::toScript( int indent )
{
    return "\"" + EscapeString( m_value ) + "\"\n";
}
