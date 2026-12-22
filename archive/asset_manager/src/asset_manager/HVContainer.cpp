/* Original: e:\trees\asset_manager\asset_manager\HVContainer.cpp */

#include "HVContainer.h"
#include "assertive.h"


/* 0x00409260 */
HVContainer::HVContainer( Component **children, bool horizontal )
{
    m_horizontal  = horizontal;
    m_numChildren = 0;
    AddChildren( children );
    m_pGroupBox   = new CButton;
    m_title       = "";
    m_hasGroupBox = false;
}


/* 0x00408de0 */
HVContainer::~HVContainer()
{
    int i;

    delete m_pGroupBox;
    m_pGroupBox = NULL;

    i             = m_numChildren - 1;
    m_numChildren = 0;

    for ( ; i >= 0; i-- )
    {
        delete m_children[i];
    }
}


/* 0x00408ea0, original name unknown */
CSize HVContainer::GetExtents( void )
{
    int border;
    int x;
    int y;
    int maxSize;
    int i;

    border  = m_hasGroupBox ? 20 : 0;
    x       = 0;
    y       = border;
    maxSize = 0;

    for ( i = 0; i < m_numChildren; i++ )
    {
        Component *child;

        child = m_children[i];
        child->SetPos( m_pos + CPoint( x, y ) );

        if ( m_horizontal )
        {
            x += child->m_extents.cx;

            if ( child->m_extents.cy > maxSize )
            {
                maxSize = child->m_extents.cy;
            }
        }
        else
        {
            y += child->m_extents.cy;

            if ( child->m_extents.cx > maxSize )
            {
                maxSize = child->m_extents.cx;
            }
        }
    }

    if ( m_horizontal )
    {
        y = maxSize + border;
    }
    else
    {
        x = maxSize;
    }

    if ( m_hasGroupBox )
    {
        y += 10;
    }

    return CSize( x, y );
}


/* 0x00408f70, original name unknown */
void HVContainer::Update( void )
{
    int i;

    for ( i = 0; i < m_numChildren; i++ )
    {
        m_children[i]->Update();
    }

    if ( IsVisible() && m_hasGroupBox )
    {
        CSize extents = GetExtents();
        CRect rect( m_pos.x, m_pos.y + 5, m_pos.x + extents.cx, m_pos.y + extents.cy - 5 );

        CRect client;

        if ( m_pGroupBox->m_hWnd )
        {
            m_pGroupBox->GetClientRect( &client );

            if ( client.bottom != rect.bottom - rect.top || client.right != rect.right - rect.left )
            {
                m_pGroupBox->DestroyWindow();

#line 103
                assert( !m_pGroupBox->m_hWnd );
            }
        }

        if ( !m_pGroupBox->m_hWnd )
        {
            m_pGroupBox->Create( m_title.c_str(), WS_CHILD | WS_VISIBLE | BS_GROUPBOX, rect, g_mainWnd, 0 );
        }
        else
        {
            m_pGroupBox->SetWindowPos( NULL, rect.left, rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }
    }
    else
    {
        if ( m_pGroupBox->m_hWnd )
        {
            m_pGroupBox->DestroyWindow();
        }

#line 120
        assert( !m_pGroupBox->m_hWnd );
    }
}


/* 0x00409120 */
void HVContainer::ChildRemoved( Component *child )
{
    int i;

    for ( i = 0; i < m_numChildren; i++ )
    {
        if ( m_children[i] == child )
        {
            for ( ; i < m_numChildren; i++ )
            {
                m_children[i] = m_children[i + 1];
            }

            return;
        }
    }
}


/* 0x00409170, original name unknown */
void HVContainer::AddChild( Component *c )
{
#line 140
    assert( c );

    c->SetParent( this );
    m_children[m_numChildren] = c;
    m_numChildren++;
}


/* 0x004091e0, original name unknown */
void HVContainer::AddChildren( Component **children )
{
    while ( *children )
    {
        AddChild( *children );
        children++;
    }
}


/* 0x00409340, original name unknown */
void HVContainer::HandleEvent( Command *command )
{
    Variable *variable;

    if ( command->name == "groupBox" )
    {
#line 163
        assert( command->params.size() );

        variable      = command->params[0];
        m_title       = variable->m_value->toString();
        m_hasGroupBox = true;
    }
    else
    {
        Component::HandleEvent( command );
    }
}
