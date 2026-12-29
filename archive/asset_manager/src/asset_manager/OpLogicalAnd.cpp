#include "OpLogicalAnd.h"
#include "TypeInteger.h"
#include "ValueInteger.h"
#include "assertive.h"


OpLogicalAnd::OpLogicalAnd( Variable *var1, Variable *var2 )
{
#line 8
    assert( var1 );
    assert( var2 );

    m_name = "(" + var1->m_name + " && " + var2->m_name + ")";

    m_var1 = var1;
    m_var2 = var2;

    m_type = new TypeInteger( 0, 0, 1 );
    CreateDefaultValue();
    m_result = m_value;

    m_var1->AddListener( this );
    m_var2->AddListener( this );

    Updated();
}


OpLogicalAnd::~OpLogicalAnd()
{
    m_var1->RemoveListener( this );
    m_var2->RemoveListener( this );
}


void OpLogicalAnd::ValueUpdated( Variable *value )
{
#line 34
    assert( value == m_var1 || value == m_var2 );

    Updated();
}


void OpLogicalAnd::Updated( void )
{
    if ( m_var1->m_value && m_var2->m_value )
    {
        m_value = m_result;
        ( (ValueInteger *)m_value )->m_value = ( (ValueInteger *)m_var1->m_value )->m_value && ( (ValueInteger *)m_var2->m_value )->m_value;
    }
    else
    {
        m_value = 0;
    }

    Variable::Updated();
}
