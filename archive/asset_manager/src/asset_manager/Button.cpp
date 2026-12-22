/* Original: e:\trees\asset_manager\asset_manager\Button.cpp */

#include "Button.h"
#include "assertive.h"

Button *Button::list[MAX_BUTTON];           /* 0x00447040 */


void Button::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00404300, original name unknown */
void Button::Clicked( int i )
{
#line 26
    assert( i >= 0 && i < MAX_BUTTON );
    assert( list[i] );

    list[i]->Clicked();
}


/* 0x00403df0 */
Button::Button( std::string text, std::string event )
{
    for ( m_iIndex = 0; m_iIndex < MAX_BUTTON; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 46
    assert( m_iIndex != MAX_BUTTON );

    m_pButton = new CButton;
    m_text    = text;
    m_event   = event;
    m_width = 100;
    m_height = 20;
}


/* 0x00403fb0 */
Button::~Button()
{
    delete m_pButton;
    list[m_iIndex] = NULL;
}


/* 0x00404040, original name unknown */
CSize Button::GetExtents( void )
{
    return CSize( m_width, m_height );
}


/* 0x00404060, original name unknown */
bool Button::IsVisible( void )
{
    return Component::IsVisible();
}


/* 0x00404070, original name unknown */
void Button::Update( void )
{
    if ( IsVisible() )
    {
        const CRect rect( m_pos.x, m_pos.y, m_pos.x + m_width, m_pos.y + m_height );

        if ( !m_pButton->m_hWnd )
        {
            m_pButton->Create( m_text.c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP, *rect, g_mainWnd, IDC_BUTTON_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButton, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pButton->SetWindowPos( NULL, rect.left, rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }
    }
    else
    {
        if ( m_pButton->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pButton );
        }

        if ( m_pButton->m_hWnd )
        {
            m_pButton->DestroyWindow();
        }

#line 101
        assert( !m_pButton->m_hWnd );
    }
}


/* 0x004041b0, original name unknown */
void Button::Clicked( void )
{
    FireEvent( GetEventTable(), m_event );
    UpdateLayout();
}


/* 0x004043f0, original name unknown */
void Button::HandleEvent( Command *command )
{
    if ( command->name == "setname" )
    {
        std::string  unused;
        Variable    *variable;

#line 118
        assert( command->params.size() );

        variable = *command->params.begin();
        SetText( variable->m_value->toString() );
    }
    else
    {
        ValueComponent::HandleEvent( command );
    }
}


/* 0x00404210, original name unknown */
void Button::SetText( std::string text )
{
    m_text = text;

    if ( IsVisible() )
    {
#line 136
        assert( m_visible );

        m_visible = false;
        Update();
        m_visible = true;
    }
}
