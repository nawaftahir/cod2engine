#include <windows.h>
#include <stdio.h>

#include "ValueColor.h"
#include "TypeColor.h"
#include "Variable.h"
#include "q_import.h"


ValueColor::ValueColor( Variable *variable ) : Value( variable )
{
    m_value[0] = variable->m_type->CastTypeColor()->m_default[0];
    m_value[1] = variable->m_type->CastTypeColor()->m_default[1];
    m_value[2] = variable->m_type->CastTypeColor()->m_default[2];
    m_value[3] = variable->m_type->CastTypeColor()->m_default[3];
}


ValueColor::ValueColor( float r, float g, float b, float a, Variable *variable ) : Value( variable )
{
    m_value[0] = r;
    m_value[1] = g;
    m_value[2] = b;
    m_value[3] = a;
}


std::string ValueColor::toScript( int indent )
{
    char text[128];

    sprintf( text, "\"%f %f %f %f\"\n", m_value[0], m_value[1], m_value[2], m_value[3] );

    return text;
}


void ValueColor::fromString( std::string value )
{
    SetString( value );
}


bool ValueColor::fromScript( char **text )
{
    SetString( COM_Parse( text ) );

    return true;
}


std::string ValueColor::CastString( void )
{
    char text[128];

    sprintf( text, "%f %f %f %f", m_value[0], m_value[1], m_value[2], m_value[3] );

    return text;
}


void ValueColor::SetString( std::string value )
{
    sscanf( value.c_str(), "%f %f %f %f", &m_value[0], &m_value[1], &m_value[2], &m_value[3] );

    Updated();
}


void ValueColor::SetColor( unsigned long color )
{
    m_value[0] = GetRValue( color ) * ( 1.0f / 255.0f );
    m_value[1] = GetGValue( color ) * ( 1.0f / 255.0f );
    m_value[2] = GetBValue( color ) * ( 1.0f / 255.0f );

    Updated();
}
