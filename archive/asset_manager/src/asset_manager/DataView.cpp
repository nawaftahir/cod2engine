#include "DataView.h"
#include "Type.h"
#include "ValueData.h"
#include "resdef.h"
#include "assertive.h"


DataView::DataView()
{
    m_component = NULL;
    m_data      = NULL;
}


DataView::~DataView()
{
    delete m_component;
}


/* original name unknown */
CSize DataView::GetExtents( void )
{
#line 25
    assert( m_component );

    m_component->SetPos( m_pos );

    return m_component->m_extents;
}


/* original name unknown */
bool DataView::IsVisible( void )
{
    return ValueComponent::IsVisible() && m_component;
}


/* original name unknown */
void DataView::Update( void )
{
    if ( m_component )
    {
        m_component->Update();
    }
}


void DataView::ChildRemoved( Component *child )
{
    m_component = NULL;
    m_data      = NULL;
}


void DataView::ValueUpdated( Variable *source )
{
    std::string  fileName;
    ValueData   *value;

#line 57
    assert( source == m_value );

    value    = (ValueData *)m_value->m_value;
    fileName = value ? value->getFilename() : "";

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


/* original name unknown */
eventTable_t *DataView::GetEventTable( void )
{
#line 96
    assert( m_value );

    return ( (ValueData *)m_value->m_value )->m_eventTable;
}
