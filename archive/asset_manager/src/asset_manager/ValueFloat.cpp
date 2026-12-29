#include <stdio.h>
#include <stdlib.h>

#include "ValueFloat.h"
#include "TypeFloat.h"
#include "Variable.h"
#include "q_import.h"


ValueFloat::ValueFloat( Variable *variable ) : Value( variable )
{
    m_value = variable->m_type->CastTypeFloat()->m_default;
}


ValueFloat::ValueFloat( double value, Variable *variable ) : Value( variable )
{
    m_value = value;
}


std::string ValueFloat::toScript( int indent )
{
    char text[128];

    if ( m_value < m_parent->m_type->CastTypeFloat()->GetMin() )
    {
        SetValue( m_parent->m_type->CastTypeFloat()->GetMin() );
    }
    else if ( m_value > m_parent->m_type->CastTypeFloat()->GetMax() )
    {
        SetValue( m_parent->m_type->CastTypeFloat()->GetMax() );
    }

    sprintf( text, "\"%g\"\n", m_value );

    return text;
}


void ValueFloat::fromString( std::string value )
{
    SetValue( atof( value.c_str() ) );
}


bool ValueFloat::fromScript( char **text )
{
    SetValue( atof( COM_Parse( text ) ) );

    return true;
}


std::string ValueFloat::CastString( void )
{
    char text[128];

    sprintf( text, "%g", m_value );

    return text;
}


void ValueFloat::SetValue( double value )
{
    m_value = value;

    Updated();
}
