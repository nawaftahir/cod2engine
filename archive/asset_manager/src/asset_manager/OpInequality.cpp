/* Original: e:\trees\asset_manager\asset_manager\OpInequality.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x004107c0 */
OpInequality::OpInequality( Variable *var1, Variable *var2 )
{
#line 8
    assert( var1 );
    assert( var2 );

    m_name = "(" + var1->m_name + " != " + var2->m_name + ")";

    m_var1 = var1;
    m_var2 = var2;

    m_type = new TypeInt( 0, 0, 1 );
    CreateDefaultValue();

    m_var1->AddListener( this );
    m_var2->AddListener( this );

    SetModified();
}


/* 0x00410600 */
OpInequality::~OpInequality()
{
    m_var1->RemoveListener( this );
    m_var2->RemoveListener( this );
}


/* 0x00410670, original name unknown */
void OpInequality::OnChange( Variable *value )
{
#line 32
    assert( value == m_var1 || value == m_var2 );

    SetModified();
}


/* 0x004106d0 */
void OpInequality::SetModified( void )
{
    ( (ValueInt *)m_value )->m_value = m_var1->m_value && m_var2->m_value
        ? m_var1->m_value->toScript( 0 ) != m_var2->m_value->toScript( 0 )
        : m_var1->m_value != m_var2->m_value;

    Variable::SetModified();
}
