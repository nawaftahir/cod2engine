/* Original: e:\trees\asset_manager\asset_manager\Edit.cpp */

#include "Edit.h"
#include "assertive.h"

Edit *Edit::list[MAX_EDIT];                 /* 0x00449fc8 */

bool Edit::updating = false;                         /* 0x0044af68 */


/* 0x00406ab0, original name unknown */
void Edit::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00407140, original name unknown */
void Edit::Changed( int i )
{
#line 25
    assert( i >= 0 && i < MAX_EDIT );
    assert( list[i] );

    list[i]->Changed();
}


/* 0x004071e0 */
Edit::Edit( int multiLine )
{
    for ( m_iIndex = 0; m_iIndex < MAX_EDIT; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 46
    assert( m_iIndex != MAX_EDIT );

    m_pStatic   = new CStatic;
    m_pEdit     = new CEdit;
    m_multiLine = multiLine;
    m_width     = 320;
    m_height    = 20;
}


/* 0x00406ad0 */
Edit::~Edit()
{
    delete m_pStatic;
    delete m_pEdit;
    list[m_iIndex] = NULL;
}


/* 0x00406b60, original name unknown */
CSize Edit::GetExtents( void )
{
    return CSize( m_width + 12, m_height + 12 );
}


/* 0x00406b80, original name unknown */
void Edit::Update( void )
{
    if ( IsVisible() )
    {
        std::string value;
        char        buffer[1025];

#line 79
        assert( m_value && m_value->m_value );

        updating = true;

        CRect staticRect( m_pos.x + 6, m_pos.y + 6, m_pos.x + m_labelWidth, m_pos.y + m_height + 6 );
        CRect editRect( m_pos.x + m_labelWidth + 6, m_pos.y + 6, m_pos.x + m_width + 6, m_pos.y + m_height + 6 );

        if ( !m_pStatic->m_hWnd )
        {
            m_pStatic->Create( GetLabel().c_str(), WS_CHILD | WS_VISIBLE | SS_LEFTNOWORDWRAP | SS_NOPREFIX, staticRect, g_mainWnd, 0 );
        }
        else
        {
            m_pStatic->SetWindowPos( NULL, staticRect.left, staticRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        if ( !m_pEdit->m_hWnd )
        {
            int style;

            style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL;

            if ( m_multiLine == 1 )
            {
                style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | WS_VSCROLL | ES_WANTRETURN | ES_AUTOHSCROLL | ES_AUTOVSCROLL | ES_MULTILINE;
            }

            m_pEdit->Create( style, editRect, g_mainWnd, IDC_EDIT_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pEdit, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pEdit->SetWindowPos( NULL, editRect.left, editRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        value = ( (ValueString *)m_value->m_value )->GetText();
        m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );

        if ( strcmp( buffer, value.c_str() ) )
        {
            m_pEdit->SetWindowText( value.c_str() );
        }

        updating = false;
    }
    else
    {
        if ( m_pStatic->m_hWnd )
        {
            m_pStatic->DestroyWindow();
        }

#line 123
        assert( !m_pStatic->m_hWnd );

        if ( m_pEdit->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pEdit );
        }

        if ( m_pEdit->m_hWnd )
        {
            m_pEdit->DestroyWindow();
        }

#line 131
        assert( !m_pEdit->m_hWnd );
    }
}


/* 0x00406f30, original name unknown */
void Edit::Changed( void )
{
    char buffer[1025];

    if ( updating )
    {
        return;
    }

#line 142
    assert( m_value );

    m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );
    m_value->SetValue( buffer );
    UpdateLayout();
}


/* 0x00406fe0, original name unknown */
void Edit::GetText( const char *staticText, char *editText, int size )
{
    char buffer[1024];
    int  i;

#line 154
    assert( staticText || editText );

    for ( i = 0; i < MAX_EDIT; i++ )
    {
        if ( list[i] )
        {
            list[i]->m_pStatic->GetWindowText( buffer, sizeof( buffer ) );

            if ( !strcmp( buffer, staticText ) )
            {
                list[i]->m_pEdit->GetWindowText( editText, size );
                return;
            }
        }
    }
}


/* 0x004070f0, original name unknown */
void Edit::HandleEvent( Command *command )
{
    if ( command->name == "entryname" )
    {
        m_value->SetValue( g_newEntryName );
    }
    else
    {
        LabelComponent::HandleEvent( command );
    }
}
