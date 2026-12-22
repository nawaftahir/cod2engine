/* Original: e:\trees\asset_manager\asset_manager\OpConditional.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x004100c0 */
OpConditional::OpConditional( Variable *var1, Variable *var2, Variable *var3 )
{
#line 8
    assert( var1 );
    assert( var2 );
    assert( var3 );

    m_name = "";

    m_var1 = var1;
    m_var2 = var2;
    m_var3 = var3;

    m_type = var3->m_type;

    m_var1->AddListener( this );
    m_var2->AddListener( this );
    m_var3->AddListener( this );

    SetModified();
}


/* 0x0040ffa0 */
OpConditional::~OpConditional()
{
    m_var3->RemoveListener( this );
    m_var2->RemoveListener( this );
    m_var1->RemoveListener( this );
}


/* 0x00410010, original name unknown */
void OpConditional::OnChange( Variable *value )
{
#line 34
    assert( value == m_var1 || value == m_var2 || value == m_var3 );

    SetModified();
}


/* 0x00410070 */
void OpConditional::SetModified( void )
{
    if ( ( (ValueInt *)m_var1->m_value )->GetInt() )
    {
        m_name  = m_var2->m_name;
        m_value = m_var2->m_value;
    }
    else
    {
        m_name  = m_var3->m_name;
        m_value = m_var3->m_value;
    }

    Variable::SetModified();
}
