/* Original: e:\trees\asset_manager\asset_manager\VariableRef.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x0042f770 */
VariableRef::VariableRef( Variable *mapVar, Variable *selVar )
{
#line 8
    assert( mapVar->m_type->CastTypeMap() );

    m_value  = 0;
    m_mapVar = mapVar;
    m_selVar = selVar;

    m_mapVar->AddListener( this );
    m_selVar->AddListener( this );

    SetModified();
}


/* 0x0042f5b0 */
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


/* 0x0042f620, original name unknown */
void VariableRef::OnChange( Variable *value )
{
#line 32
    assert( value == m_mapVar || value == m_selVar );

    SetModified();
}


/* 0x0042f680, original name unknown */
void VariableRef::OnDestroy( Variable *value )
{
#line 39
    assert( value == m_mapVar || value == m_selVar );

    m_value = 0;

    m_selVar->RemoveListener( this );
    m_mapVar->RemoveListener( this );

    m_selVar = 0;
    m_mapVar = 0;
}


/* 0x0042f710 */
void VariableRef::SetModified( void )
{
    Variable *variable;

    variable = 0;

    if ( m_mapVar->m_value && m_selVar->m_value )
    {
        variable = ( (ValueMap *)m_mapVar->m_value )->m_scope.GetVariable( ( (ValueString *)m_selVar->m_value )->GetText() );
    }

    m_value = variable ? variable->m_value : 0;

    Variable::SetModified();
}
