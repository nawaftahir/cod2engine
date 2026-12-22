/* Original: e:\trees\asset_manager\asset_manager\OpEquality.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x004103f0 */
OpEquality::OpEquality( Variable *var1, Variable *var2 )
{
#line 8
    assert( var1 );
    assert( var2 );

    m_name = "(" + var1->m_name + " == " + var2->m_name + ")";

    m_var1 = var1;
    m_var2 = var2;

    m_type = new TypeInt( 0, 0, 1 );
    CreateDefaultValue();

    m_var1->AddListener( this );
    m_var2->AddListener( this );

    SetModified();
}


/* 0x00410230 */
OpEquality::~OpEquality()
{
    m_var1->RemoveListener( this );
    m_var2->RemoveListener( this );
}


/* 0x004102a0, original name unknown */
void OpEquality::OnChange( Variable *value )
{
#line 32
    assert( value == m_var1 || value == m_var2 );

    SetModified();
}


/* 0x00410300 */
void OpEquality::SetModified( void )
{
    ( (ValueInt *)m_value )->m_value = m_var1->m_value && m_var2->m_value
        ? m_var1->m_value->toScript( 0 ) == m_var2->m_value->toScript( 0 )
        : m_var1->m_value == m_var2->m_value;

    Variable::SetModified();
}
