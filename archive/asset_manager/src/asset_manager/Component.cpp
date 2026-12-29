#include <stdlib.h>

#include "Component.h"
#include "Type.h"
#include "ValueInteger.h"
#include "assertive.h"

Component *Component::m_Head;


Component::Component()
{
    m_Parent             = NULL;
    m_pos                = CPoint( 0, 0 );
    m_extents            = CSize( 0, 0 );
    m_VisibilityVariable = NULL;
    m_visible            = true;
}


Component::~Component()
{
    if ( m_VisibilityVariable )
    {
        m_VisibilityVariable->RemoveListener( this );
        m_VisibilityVariable = NULL;
    }

    if ( m_Parent )
    {
        m_Parent->ChildRemoved( this );
    }
}


/* original name unknown */
void Component::SetParent( Component *parent )
{
#line 34
    assert( (!m_Parent && parent) || (m_Parent && !parent) );

    m_Parent = parent;
}


void Component::ProcessEvent( Command *command )
{
    std::string  value;
    Variable    *variable;

    if ( command->name == "width" )
    {
#line 51
        assert( command->params.size() );

        variable = *command->params.begin();
        value    = variable->m_value->CastString();
        m_width  = atoi( value.c_str() );
    }
    else if ( command->name == "height" )
    {
#line 62
        assert( command->params.size() );

        variable = *command->params.begin();
        value    = variable->m_value->CastString();
        m_height = atoi( value.c_str() );
    }
    else if ( command->name == "tooltip" )
    {
#line 72
        assert( command->params.size() );

        variable  = *command->params.begin();
        m_tooltip = variable->m_value->CastString();
    }
    else if ( command->name == "visible" )
    {
#line 81
        assert( command->params.size() );

        if ( m_VisibilityVariable )
        {
            m_VisibilityVariable->RemoveListener( this );
            m_VisibilityVariable = NULL;
        }

        variable = *command->params.begin();

        if ( variable->m_type->CastTypeInteger() )
        {
            m_VisibilityVariable = variable;
            variable->AddListener( this );
        }

        ValueUpdated( m_VisibilityVariable );
    }
}


/* original name unknown */
bool Component::IsVisible( void )
{
    return m_visible && ( !m_Parent || m_Parent->IsVisible() );
}


/* original name unknown */
void Component::SetPos( CPoint pos )
{
    CRect rect( m_pos.x, m_pos.y, m_pos.x + m_extents.cx, m_pos.y + m_extents.cy );
    CSize extents;
    bool  moved;

    moved = false;

    if ( m_pos != pos )
    {
        m_pos = pos;
        moved = true;
    }

    extents = IsVisible() ? GetExtents() : CSize( 0, 0 );

    if ( m_extents != extents )
    {
        m_extents = extents;
    }
    else if ( !moved )
    {
        return;
    }

    if ( NeedsRedraw() )
    {
        g_mainWnd->InvalidateRect( rect );
        rect.left   = m_pos.x;
        rect.top    = m_pos.y;
        rect.right  = m_pos.x + m_extents.cx;
        rect.bottom = m_pos.y + m_extents.cy;
        g_mainWnd->InvalidateRect( rect );
    }
}


/* original name unknown */
void Component::SetHead( void )
{
#line 144
    assert( !m_Parent );
    assert( !m_Head );

    m_Head    = this;
    m_visible = true;

    g_mainWnd->ScrollToPosition( CPoint( 0, 0 ) );
    UpdateLayout();
}


/* original name unknown */
void Component::UpdateLayout( void )
{
    CSize extents;

#line 158
    assert( m_Head );

    if ( !g_mainWnd )
    {
        return;
    }

    extents = m_Head->m_extents;
    m_Head->SetPos( -g_mainWnd->GetScrollPosition() );

    if ( extents != m_Head->m_extents )
    {
        g_mainWnd->SetScrollSizes( MM_TEXT, m_Head->m_extents );
    }

    m_Head->Update();
}


/* original name unknown */
void Component::ClearHead( void )
{
#line 172
    assert( !m_Parent );
    assert( m_Head == this );

    m_Head    = NULL;
    m_visible = false;
    Update();
}


void Component::ValueUpdated( Variable *variable )
{
    bool visible;

    if ( m_VisibilityVariable && variable == m_VisibilityVariable )
    {
        visible = ( (ValueInteger *)m_VisibilityVariable->m_value )->GetValue() != 0;

        if ( m_visible != visible )
        {
            m_visible = visible;
            Update();
        }
    }
}


void Component::ValueDestroyed( Variable *variable )
{
    if ( m_VisibilityVariable && variable == m_VisibilityVariable )
    {
        m_VisibilityVariable->RemoveListener( this );
        m_VisibilityVariable = NULL;
    }
}


/* original name unknown */
eventTable_t *Component::GetEventTable( void )
{
#line 202
    assert( m_Parent );

    return m_Parent->GetEventTable();
}


ValueComponent::ValueComponent()
{
    m_value = NULL;
}


ValueComponent::~ValueComponent()
{
    SetValue( NULL );
}


/* original name unknown */
void ValueComponent::SetValue( Variable *variable )
{
    if ( m_value )
    {
        m_value->RemoveListener( this );
    }

    m_value = variable;

    if ( variable )
    {
        variable->AddListener( this );
    }

    ValueUpdated( m_value );
}


void ValueComponent::ValueDestroyed( Variable *value )
{
#line 229
    assert( value == m_value || value == m_VisibilityVariable );

    if ( value == m_VisibilityVariable )
    {
        m_VisibilityVariable->RemoveListener( this );
        m_VisibilityVariable = NULL;
    }
    else
    {
        SetValue( NULL );
    }
}


/* original name unknown */
bool ValueComponent::IsVisible( void )
{
    return Component::IsVisible() && m_value && m_value->m_value;
}


LabelComponent::LabelComponent()
{
    m_name       = "";
    m_label      = "";
    m_hasLabel   = false;
    m_labelWidth = 128;
}


/* original name unknown */
void LabelComponent::SetValue( Variable *variable )
{
    ValueComponent::SetValue( variable );

    if ( !m_value )
    {
        m_name = "";
        return;
    }

    if ( m_name != m_value->m_name )
    {
        m_name = m_value->m_name;

        if ( IsVisible() )
        {
#line 266
            assert( m_visible );

            m_visible = false;
            Update();
            m_visible = true;
        }
    }
}


void LabelComponent::ProcessEvent( Command *command )
{
    Variable *variable;

    if ( command->name == "labelwidth" )
    {
        std::string unused;
        std::string value;

#line 284
        assert( command->params.size() );

        variable     = *command->params.begin();
        value        = variable->m_value->CastString();
        m_labelWidth = atoi( value.c_str() );
    }
    else if ( command->name == "label" )
    {
        variable   = *command->params.begin();
        m_label    = variable->m_value->CastString();
        m_hasLabel = true;
    }
    else
    {
        ValueComponent::ProcessEvent( command );
    }
}


/* original name unknown */
std::string LabelComponent::GetLabel( void )
{
    if ( m_hasLabel )
    {
        return m_label;
    }

    return m_name;
}
