/* Original: e:\trees\asset_manager\asset_manager\SimpleListBox.cpp */

#include "SimpleListBox.h"
#include "assertive.h"

SimpleListBox *SimpleListBox::list[MAX_SIMPLELISTBOX];    /* 0x00463558 */

bool SimpleListBox::updating;                /* 0x004644f8 */


/* 0x00421ab0, original name unknown */
void SimpleListBox::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00422620, original name unknown */
void SimpleListBox::SelChanged( int i )
{
#line 28
    assert( i >= 0 && i < MAX_SIMPLELISTBOX );
    assert( list[i] );

    list[i]->SelChanged();
}


/* 0x004226c0, original name unknown */
void SimpleListBox::Clicked( int i )
{
#line 36
    assert( i >= 0 && i < MAX_SIMPLELISTBOX );
    assert( list[i] );

    list[i]->Clicked();
}


/* 0x00422760, original name unknown */
void SimpleListBox::Changed( int i )
{
#line 44
    assert( i >= 0 && i < MAX_SIMPLELISTBOX );
    assert( list[i] );

    list[i]->Changed();
}


/* 0x00422800 */
SimpleListBox::SimpleListBox()
{
    for ( m_iIndex = 0; m_iIndex < MAX_SIMPLELISTBOX; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 67
    assert( m_iIndex != MAX_SIMPLELISTBOX );

    m_pStatic  = new CStatic;
    m_pButton  = new CButton;
    m_pListBox = new CListBox;
    m_pEdit    = new CEdit;
    m_expanded = false;
    m_width    = 640;
    m_height   = 200;
}


/* 0x00421ad0 */
SimpleListBox::~SimpleListBox()
{
    delete m_pStatic;
    delete m_pButton;
    delete m_pListBox;
    delete m_pEdit;
    list[m_iIndex] = NULL;
}


/* 0x00421b80, original name unknown */
CSize SimpleListBox::GetExtents( void )
{
    return CSize( m_width + 12, ( m_expanded ? m_height : 20 ) + 12 );
}


/* 0x00421bc0, original name unknown */
bool SimpleListBox::IsVisible( void )
{
    return Component::IsVisible();
}


/* 0x00421bd0, original name unknown */
void SimpleListBox::Update( void )
{
    if ( IsVisible() )
    {
        CRect staticRect( m_pos.x + 6, m_pos.y + 6, m_pos.x + m_labelWidth, m_pos.y + m_height + 6 );
        CRect buttonRect( m_pos.x + m_width - 12, m_pos.y + 6, m_pos.x + m_width + 6, m_pos.y + 26 );
        std::string selText;
        std::string name;
        CString     text;

        if ( !m_pStatic->m_hWnd )
        {
            m_pStatic->Create( GetLabel().c_str(), WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP | SS_NOPREFIX, staticRect, g_mainWnd, 0 );
        }
        else
        {
            m_pStatic->SetWindowPos( NULL, staticRect.left, staticRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        if ( !m_pButton->m_hWnd )
        {
            m_pButton->Create( "...", WS_CHILD | WS_VISIBLE | WS_TABSTOP, buttonRect, g_mainWnd, IDC_SIMPLELISTBOX_BUTTON_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButton, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pButton->SetWindowPos( NULL, buttonRect.left, buttonRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }
    }
    else
    {
        if ( m_pStatic->m_hWnd )
        {
            m_pStatic->DestroyWindow();
        }

#line 137
        assert( !m_pStatic->m_hWnd );

        if ( m_pButton->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pButton );
        }

        if ( m_pButton->m_hWnd )
        {
            m_pButton->DestroyWindow();
        }

#line 145
        assert( !m_pButton->m_hWnd );
    }

    if ( IsVisible() && !m_expanded )
    {
        std::string name;
        char        buffer[1025];

        updating = true;

        CRect editRect( m_pos.x + m_labelWidth + 6, m_pos.y + 6, m_pos.x + m_width - 12, m_pos.y + 26 );

        if ( !m_pEdit->m_hWnd )
        {
            m_pEdit->Create( WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, editRect, g_mainWnd, IDC_SIMPLELISTBOX_EDIT_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pEdit, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pEdit->SetWindowPos( NULL, editRect.left, editRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

#line 171
        assert( m_value->m_type->CastTypeEnum() );

        name = ( (ValueEnum *)m_value->m_value )->GetText();
        m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );

        if ( strcmp( buffer, name.c_str() ) )
        {
            m_pEdit->SetWindowText( name.c_str() );
        }

        updating = false;
    }
    else
    {
        if ( m_pEdit->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pEdit );
        }

        if ( m_pEdit->m_hWnd )
        {
            m_pEdit->DestroyWindow();
        }

#line 188
        assert( !m_pEdit->m_hWnd );
    }

    if ( IsVisible() && m_expanded )
    {
        CRect       listRect( m_pos.x + m_labelWidth + 6, m_pos.y + 6, m_pos.x + m_width - 12, m_pos.y + m_height + 6 );
        std::string selText;
        std::string name;
        CString     text;
        int         sel;
        int         i;

        if ( !m_pListBox->m_hWnd )
        {
            m_pListBox->Create( WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOINTEGRALHEIGHT | LBS_SORT | LBS_NOTIFY, listRect, g_mainWnd, IDC_SIMPLELISTBOX_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pListBox, m_tooltip.c_str() );
            }

            for ( i = 0; i < m_value->m_type->CastTypeEnum()->m_count; i++ )
            {
                m_pListBox->AddString( m_value->m_type->CastTypeEnum()->m_values[i].c_str() );
            }

            OnChange( m_value );
        }
        else
        {
            m_pListBox->SetWindowPos( NULL, listRect.left, listRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

#line 218
        assert( m_pListBox );

#line 220
        assert( m_value->m_type->CastTypeEnum() );

        name = ( (ValueEnum *)m_value->m_value )->GetText();
        sel  = m_pListBox->GetCurSel();

        if ( sel >= 0 )
        {
            m_pListBox->GetText( sel, text );
            selText = text.GetBuffer( 0 );

            if ( selText == name )
            {
                return;
            }
        }

        if ( m_pListBox->FindStringExact( 0, name.c_str() ) >= 0 )
        {
            m_pListBox->SelectString( -1, name.c_str() );
            return;
        }

        m_pListBox->SetCurSel( -1 );
    }
    else
    {
        if ( m_pListBox->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pListBox );
        }

        if ( m_pListBox->m_hWnd )
        {
            m_pListBox->DestroyWindow();
        }

#line 250
        assert( !m_pListBox->m_hWnd );
    }
}


/* 0x004224b0, original name unknown */
void SimpleListBox::SelChanged( void )
{
    CString text;
    int     sel;

    sel = m_pListBox->GetCurSel();

    if ( sel < 0 )
    {
        return;
    }

    m_pListBox->GetText( sel, text );
    m_value->SetValue( text.GetBuffer( 0 ) );
    UpdateLayout();
}


/* 0x00422550, original name unknown */
void SimpleListBox::Clicked( void )
{
    m_expanded = !m_expanded;
    UpdateLayout();
}


/* 0x00422570, original name unknown */
void SimpleListBox::Changed( void )
{
    char buffer[1025];

    if ( updating )
    {
        return;
    }

#line 282
    assert( m_value );

    m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );
    m_value->SetValue( buffer );
    UpdateLayout();
}
