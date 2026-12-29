#include <stdio.h>
#include <stdlib.h>

#include "ValueInteger.h"
#include "TypeInteger.h"
#include "Variable.h"
#include "q_import.h"


ValueInteger::ValueInteger( Variable *variable ) : Value( variable )
{
    m_value = variable->m_type->CastTypeInteger()->m_default;
}


ValueInteger::ValueInteger( int value, Variable *variable ) : Value( variable )
{
    m_value = value;
}


std::string ValueInteger::toScript( int indent )
{
    char text[128];

    if ( m_value < m_parent->m_type->CastTypeInteger()->GetMin() )
    {
        SetValue( m_parent->m_type->CastTypeInteger()->GetMin() );
    }
    else if ( m_value > m_parent->m_type->CastTypeInteger()->GetMax() )
    {
        SetValue( m_parent->m_type->CastTypeInteger()->GetMax() );
    }

    sprintf( text, "\"%d\"\n", m_value );

    return text;
}


void ValueInteger::fromString( std::string value )
{
    SetValue( atoi( value.c_str() ) );
}


bool ValueInteger::fromScript( char **text )
{
    SetValue( atoi( COM_Parse( text ) ) );

    return true;
}


std::string ValueInteger::CastString( void )
{
    char text[128];

    sprintf( text, "%d", m_value );

    return text;
}


void ValueInteger::SetValue( int value )
{
    m_value = value;

    Updated();
}
