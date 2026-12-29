#include "ValueString.h"
#include "TypeString.h"
#include "Variable.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"


ValueString::ValueString( Variable *variable ) : Value( variable )
{
#line 9
    assert( variable->m_type->CastTypeString() );

    m_value = variable->m_type->CastTypeString()->m_default;
}


std::string ValueString::toScript( int indent )
{
    return "\"" + ConvertToFileFormat( m_value ) + "\"\n";
}


bool ValueString::fromScript( char **text )
{
    m_value = COM_Parse( text );

    Updated();

    return true;
}


void ValueString::fromString( std::string value )
{
    m_value = value;

    Updated();
}


std::string ValueString::CastString( void )
{
    return m_value;
}
