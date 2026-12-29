#include "ValueEnum.h"
#include "TypeEnum.h"
#include "Variable.h"
#include "utils.h"
#include "q_import.h"


ValueEnum::ValueEnum( Variable *variable ) : Value( variable )
{
    std::string *names;

    names = variable->m_type->CastTypeEnum()->m_values;

    SetValue( names ? *names : "" );
}


ValueEnum::ValueEnum( std::string value, Variable *variable ) : Value( variable )
{
    SetValue( value );
}


void ValueEnum::SetValue( std::string value )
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


std::string ValueEnum::toScript( int indent )
{
    return "\"" + ConvertToFileFormat( m_value ) + "\"\n";
}


void ValueEnum::fromString( std::string value )
{
    SetValue( value );
    Updated();
}


bool ValueEnum::fromScript( char **text )
{
    SetValue( COM_Parse( text ) );
    Updated();

    return true;
}


std::string ValueEnum::CastString( void )
{
    return m_value;
}
