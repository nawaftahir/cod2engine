#include "ConstString.h"
#include "TypeString.h"
#include "ValueString.h"


void ConstString::ValueUpdated( Variable *variable )
{
    Updated();
}


void ConstString::Updated( void )
{
    ( (ValueString *)m_value )->m_value = m_literal;

    Variable::Updated();
}


ConstString::ConstString( std::string value )
{
    m_name    = "\"" + value + "\"";
    m_literal = value;
    m_type    = new TypeString( m_literal );

    CreateDefaultValue();

    ( (ValueString *)m_value )->m_value = m_literal;

    Variable::Updated();
}
