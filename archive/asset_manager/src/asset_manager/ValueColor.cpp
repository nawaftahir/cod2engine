/* Original: e:\trees\asset_manager\asset_manager\ValueColor.cpp */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"


/* 0x00427d00 */
ValueColor::ValueColor( Variable *variable ) : Value( variable )
{
    m_value[0] = variable->m_type->CastTypeColor()->m_default[0];
    m_value[1] = variable->m_type->CastTypeColor()->m_default[1];
    m_value[2] = variable->m_type->CastTypeColor()->m_default[2];
    m_value[3] = variable->m_type->CastTypeColor()->m_default[3];
}


/* 0x00427d90. Nothing calls it. */
ValueColor::ValueColor( float r, float g, float b, float a, Variable *variable ) : Value( variable )
{
    m_value[0] = r;
    m_value[1] = g;
    m_value[2] = b;
    m_value[3] = a;
}


/* 0x00427dd0 */
std::string ValueColor::toScript( int indent )
{
    char text[128];

    sprintf( text, "\"%f %f %f %f\"\n", m_value[0], m_value[1], m_value[2], m_value[3] );

    return text;
}


/* 0x00427e50, original name unknown */
std::string ValueColor::toString( void )
{
    char text[128];

    sprintf( text, "%f %f %f %f", m_value[0], m_value[1], m_value[2], m_value[3] );

    return text;
}


/* 0x00427fd0 */
void ValueColor::fromString( std::string value )
{
    SetColor( value );
}


/* 0x00428030 */
bool ValueColor::fromScript( char **text )
{
    SetColor( COM_Parse( text ) );

    return true;
}


/* 0x00427ed0, original name unknown */
void ValueColor::SetColor( std::string value )
{
    sscanf( value.c_str(), "%f %f %f %f", &m_value[0], &m_value[1], &m_value[2], &m_value[3] );

    SetModified();
}


/* 0x00427f50, original name unknown */
void ValueColor::SetColor( unsigned long color )
{
    m_value[0] = (unsigned char)( color ) * ( 1.0f / 255.0f );
    m_value[1] = (unsigned char)( (unsigned short)( color ) >> 8 ) * ( 1.0f / 255.0f );
    m_value[2] = (unsigned char)( color >> 16 ) * ( 1.0f / 255.0f );

    SetModified();
}
