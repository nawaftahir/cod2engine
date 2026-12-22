/* Original file name unknown, it sorts between Component.cpp and DataView.cpp. A string literal of a resdef expression. */

#include "parser.h"


/* 0x00406450, original name unknown */
void VariableLiteral::OnChange( Variable *variable )
{
    SetModified();
}


/* 0x00406460 */
void VariableLiteral::SetModified( void )
{
    ( (ValueString *)m_value )->m_value = m_literal;

    Variable::SetModified();
}


/* 0x00406480 */
VariableLiteral::VariableLiteral( std::string value )
{
    m_name    = "\"" + value + "\"";
    m_literal = value;
    m_type    = new TypeString( m_literal );

    CreateDefaultValue();

    ( (ValueString *)m_value )->m_value = m_literal;

    Variable::SetModified();
}
