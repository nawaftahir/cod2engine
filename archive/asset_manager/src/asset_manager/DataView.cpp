/* Original: e:\trees\asset_manager\asset_manager\DataView.cpp */

#include "DataView.h"
#include "resdef.h"
#include "assertive.h"


/* 0x00406630 */
DataView::DataView()
{
    m_component = NULL;
    m_data      = NULL;
}


/* 0x004066a0 */
DataView::~DataView()
{
    delete m_component;
}


/* 0x00406710, original name unknown */
CSize DataView::GetExtents( void )
{
#line 25
    assert( m_component );

    m_component->SetPos( m_pos );

    return m_component->m_extents;
}


/* 0x00406780, original name unknown */
bool DataView::IsVisible( void )
{
    return ValueComponent::IsVisible() && m_component;
}


/* 0x004067a0, original name unknown */
void DataView::Update( void )
{
    if ( m_component )
    {
        m_component->Update();
    }
}


/* 0x004067b0 */
void DataView::ChildRemoved( Component *child )
{
    m_component = NULL;
    m_data      = NULL;
}


/* 0x004067c0, original name unknown */
void DataView::OnChange( Variable *source )
{
    std::string  fileName;
    ValueData   *value;

#line 57
    assert( source == m_value );

    value    = (ValueData *)m_value->m_value;
    fileName = value ? value->GetFileName() : "";

    if ( m_fileName != fileName )
    {
        m_fileName = fileName;
        delete m_component;

#line 69
        assert( !m_component );

        m_data = NULL;
    }

    if ( value && m_fileName.length() )
    {
#line 77
        assert( value->m_parent->m_type->CastTypeData() );

        if ( !m_component )
        {
            m_component = CreateDataComponent( value );

            if ( !m_component )
            {
                return;
            }

            m_component->SetParent( this );
        }

        if ( m_data != value )
        {
            m_data = value;
            SetDataComponent( m_component, value );
        }
    }
}


/* 0x004069d0, original name unknown */
eventTable_t *DataView::GetEventTable( void )
{
#line 96
    assert( m_value );

    return ( (ValueData *)m_value->m_value )->m_eventTable;
}
