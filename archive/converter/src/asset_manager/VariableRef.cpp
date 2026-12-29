#include "VariableRef.h"
#include "Type.h"
#include "ValueMap.h"
#include "ValueString.h"
#include "assertive.h"


VariableRef::VariableRef( Variable *mapVar, Variable *selVar )
{
#line 8
    assert( mapVar->m_type->CastTypeMap() );

    m_value  = 0;
    m_mapVar = mapVar;
    m_selVar = selVar;

    m_mapVar->AddListener( this );
    m_selVar->AddListener( this );

    Updated();
}


VariableRef::~VariableRef()
{
    if ( m_selVar )
    {
        m_selVar->RemoveListener( this );
    }

    if ( m_mapVar )
    {
        m_mapVar->RemoveListener( this );
    }
}


void VariableRef::ValueUpdated( Variable *value )
{
#line 32
    assert( value == m_mapVar || value == m_selVar );

    Updated();
}


void VariableRef::ValueDestroyed( Variable *value )
{
#line 39
    assert( value == m_mapVar || value == m_selVar );

    m_value = 0;

    m_selVar->RemoveListener( this );
    m_mapVar->RemoveListener( this );

    m_selVar = 0;
    m_mapVar = 0;
}


void VariableRef::Updated( void )
{
    Variable *variable;

    variable = 0;

    if ( m_mapVar->m_value && m_selVar->m_value )
    {
        variable = ( (ValueMap *)m_mapVar->m_value )->m_list.GetVariable( ( (ValueString *)m_selVar->m_value )->GetValue() );
    }

    m_value = variable ? variable->m_value : 0;

    Variable::Updated();
}
