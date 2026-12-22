/* Original: e:\trees\asset_manager\asset_manager\VariableDataname.cpp */

#include "parser.h"
#include "assertive.h"


/* 0x0042f4e0 */
VariableDataname::VariableDataname( Variable *dataVar )
{
#line 8
    assert( dataVar->m_type->CastTypeData() );

    m_value   = 0;
    m_dataVar = dataVar;

    dataVar->AddListener( this );

    SetModified();
}


/* 0x0042f280 */
VariableDataname::~VariableDataname()
{
    if ( m_dataVar )
    {
        m_dataVar->RemoveListener( this );
    }
}


/* 0x0042f2e0, original name unknown */
void VariableDataname::OnChange( Variable *value )
{
#line 26
    assert( value == m_dataVar );

    SetModified();
}


/* 0x0042f340, original name unknown */
void VariableDataname::OnDestroy( Variable *value )
{
#line 33
    assert( value == m_dataVar );

    m_value = 0;

    m_dataVar->RemoveListener( this );
    m_dataVar = 0;
}


/* 0x0042f3b0 */
void VariableDataname::SetModified( void )
{
    std::string name;

    if ( m_dataVar->m_value )
    {
        name = ( (ValueData *)m_dataVar->m_value )->m_typeName;

        if ( m_value )
        {
            if ( m_value->toString() == name )
            {
                return;
            }

            delete m_value;
        }

        m_value = new ValueString( this );
        m_value->fromString( name );
    }
    else
    {
        if ( !m_value )
        {
            return;
        }

        delete m_value;
        m_value = 0;
    }

    Variable::SetModified();
}
