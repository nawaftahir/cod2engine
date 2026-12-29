#include "OpInequality.h"
#include "TypeInteger.h"
#include "ValueInteger.h"
#include "assertive.h"


OpInequality::OpInequality( Variable *var1, Variable *var2 )
{
#line 8
    assert( var1 );
    assert( var2 );

    m_name = "(" + var1->m_name + " != " + var2->m_name + ")";

    m_var1 = var1;
    m_var2 = var2;

    m_type = new TypeInteger( 0, 0, 1 );
    CreateDefaultValue();

    m_var1->AddListener( this );
    m_var2->AddListener( this );

    Updated();
}


OpInequality::~OpInequality()
{
    m_var1->RemoveListener( this );
    m_var2->RemoveListener( this );
}


void OpInequality::ValueUpdated( Variable *value )
{
#line 32
    assert( value == m_var1 || value == m_var2 );

    Updated();
}


void OpInequality::Updated( void )
{
    ( (ValueInteger *)m_value )->m_value = m_var1->m_value && m_var2->m_value
        ? m_var1->m_value->toScript( 0 ) != m_var2->m_value->toScript( 0 )
        : m_var1->m_value != m_var2->m_value;

    Variable::Updated();
}
