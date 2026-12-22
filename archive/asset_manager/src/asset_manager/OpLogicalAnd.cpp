/* Original: e:\trees\asset_manager\asset_manager\OpLogicalAnd.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x00410b00 */
OpLogicalAnd::OpLogicalAnd( Variable *var1, Variable *var2 )
{
#line 8
    assert( var1 );
    assert( var2 );

    m_name = "(" + var1->m_name + " && " + var2->m_name + ")";

    m_var1 = var1;
    m_var2 = var2;

    m_type = new TypeInt( 0, 0, 1 );
    CreateDefaultValue();
    m_result = m_value;

    m_var1->AddListener( this );
    m_var2->AddListener( this );

    SetModified();
}


/* 0x004109d0 */
OpLogicalAnd::~OpLogicalAnd()
{
    m_var1->RemoveListener( this );
    m_var2->RemoveListener( this );
}


/* 0x00410a40, original name unknown */
void OpLogicalAnd::OnChange( Variable *value )
{
#line 34
    assert( value == m_var1 || value == m_var2 );

    SetModified();
}


/* 0x00410aa0 */
void OpLogicalAnd::SetModified( void )
{
    if ( m_var1->m_value && m_var2->m_value )
    {
        m_value = m_result;
        ( (ValueInt *)m_value )->m_value = ( (ValueInt *)m_var1->m_value )->GetInt() && ( (ValueInt *)m_var2->m_value )->GetInt();
    }
    else
    {
        m_value = 0;
    }

    Variable::SetModified();
}
