/* Original: e:\trees\asset_manager\asset_manager\ScrollBox.cpp */

#include "ScrollBox.h"
#include "assertive.h"

ScrollBox *ScrollBox::list[MAX_SCROLLBOX];    /* 0x00462590 */


/* 0x00421110 */
LRESULT CScrollComboBox::WindowProc( UINT message, WPARAM wParam, LPARAM lParam )
{
    if ( message == WM_MOUSEWHEEL )
    {
        return GetParent()->SendMessage( message, wParam, lParam );
    }

    return CComboBox::WindowProc( message, wParam, lParam );
}


/* 0x00421150, original name unknown */
void ScrollBox::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x004217e0, original name unknown */
void ScrollBox::SelChanged( int i )
{
#line 39
    assert( i >= 0 && i < MAX_SCROLLBOX );
    assert( list[i] );

    list[i]->SelChanged();
}


/* 0x00421880 */
ScrollBox::ScrollBox()
{
    for ( m_iIndex = 0; m_iIndex < MAX_SCROLLBOX; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 61
    assert( m_iIndex != MAX_SCROLLBOX );

    m_pStatic   = new CStatic;
    m_pComboBox = new CScrollComboBox;
    m_sorted    = true;
    m_width     = 228;
    m_height    = 20;
}


/* 0x00421190 */
ScrollBox::~ScrollBox()
{
    delete m_pStatic;
    delete m_pComboBox;
    list[m_iIndex] = NULL;
}


/* 0x00421220, original name unknown */
CSize ScrollBox::GetExtents( void )
{
    return CSize( m_width + 12, m_height + 12 );
}


/* 0x00421240, original name unknown */
void ScrollBox::Update( void )
{
    if ( IsVisible() )
    {
        std::string selText;
        std::string name;
        CString     text;
        int         sel;
        int         i;

        CRect staticRect( m_pos.x + 6, m_pos.y + 6, m_pos.x + m_labelWidth, m_pos.y + m_height + 6 );
        CRect comboBoxRect( m_pos.x + m_labelWidth + 6, m_pos.y + 6, m_pos.x + m_width + 6, m_pos.y + 2054 );

#line 97
        assert( m_value );

        if ( !m_pStatic->m_hWnd )
        {
            m_pStatic->Create( GetLabel().c_str(), WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP | SS_NOPREFIX, staticRect, g_mainWnd, 0 );
        }
        else
        {
            m_pStatic->SetWindowPos( NULL, staticRect.left, staticRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        if ( !m_pComboBox->m_hWnd )
        {
            int style;

            style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | CBS_DROPDOWNLIST;

            if ( m_sorted )
            {
                style |= CBS_SORT;
            }

            m_pComboBox->Create( style, comboBoxRect, g_mainWnd, IDC_SCROLLBOX_START + m_iIndex );

            for ( i = 0; i < m_value->m_type->CastTypeEnum()->m_count; i++ )
            {
                m_pComboBox->AddString( m_value->m_type->CastTypeEnum()->m_values[i].c_str() );
            }

            OnChange( m_value );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pComboBox, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pComboBox->SetWindowPos( NULL, comboBoxRect.left, comboBoxRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

#line 128
        assert( m_value->m_type->CastTypeEnum() );

        name = ( (ValueEnum *)m_value->m_value )->GetText();
        sel  = m_pComboBox->GetCurSel();

        if ( sel != -1 )
        {
            m_pComboBox->GetLBText( sel, text );
            selText = text.GetBuffer( 0 );

            if ( selText == name )
            {
                return;
            }
        }

        if ( name.length() )
        {
            m_pComboBox->SelectString( -1, name.c_str() );
        }
        else
        {
            m_pComboBox->SetCurSel( 0 );
        }
    }
    else
    {
        if ( m_pStatic->m_hWnd )
        {
            m_pStatic->DestroyWindow();
        }

#line 151
        assert( !m_pStatic->m_hWnd );

        if ( m_pComboBox->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pComboBox );
        }

        if ( m_pComboBox->m_hWnd )
        {
            m_pComboBox->DestroyWindow();
        }

#line 159
        assert( !m_pComboBox->m_hWnd );
    }
}


/* 0x00421700, original name unknown */
void ScrollBox::SelChanged( void )
{
    CString text;
    int     sel;

    sel = m_pComboBox->GetCurSel();

    if ( sel != -1 )
    {
#line 171
        assert( m_value );

        m_pComboBox->GetLBText( sel, text );
        m_value->SetValue( text.GetBuffer( 0 ) );
        UpdateLayout();
    }
}


/* 0x00421a20, original name unknown */
void ScrollBox::HandleEvent( Command *command )
{
    if ( command->name == "unsorted" )
    {
#line 181
        assert( command->params.size() == 0 );

        m_sorted = false;
    }
    else
    {
        LabelComponent::HandleEvent( command );
    }
}
