/* Original: e:\trees\asset_manager\asset_manager\SpinEdit.cpp */

#include <stdio.h>
#include <string.h>

#include "SpinEdit.h"
#include "assertive.h"

SpinEdit *SpinEdit::list[MAX_SPINEDIT];    /* 0x00464538 */

bool SpinEdit::updating;                     /* 0x004654d8 */


/* 0x00422a10, original name unknown */
void SpinEdit::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00422fb0, original name unknown */
void SpinEdit::Changed( int i )
{
#line 26
    assert( i >= 0 && i < MAX_SPINEDIT );
    assert( list[i] );

    list[i]->Changed();
}


/* 0x00423050 */
SpinEdit::SpinEdit( int smallStep, int bigStep )
{
    for ( m_iIndex = 0; m_iIndex < MAX_SPINEDIT; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 48
    assert( m_iIndex != MAX_SPINEDIT );

    m_smallStep = smallStep;
    m_bigStep   = bigStep;
    m_pStatic   = new CStatic;
    m_pEdit     = new CEdit;
    m_pButtons  = new CSpinButtonCtrl;
    m_width     = 228;
    m_height    = 20;
}


/* 0x00422a30 */
SpinEdit::~SpinEdit()
{
    delete m_pStatic;
    delete m_pEdit;
    delete m_pButtons;
    list[m_iIndex] = NULL;
}


/* 0x00422ad0, original name unknown */
CSize SpinEdit::GetExtents( void )
{
    return CSize( m_width + 12, m_height + 12 );
}


/* 0x00422af0, original name unknown */
void SpinEdit::Update( void )
{
    if ( IsVisible() )
    {
        char newBuffer[128];
        char buffer[1025];

        updating = true;

        CRect staticRect( m_pos.x + 6, m_pos.y + 6, m_pos.x + m_labelWidth, m_pos.y + m_height + 6 );
        CRect editRect( m_pos.x + m_labelWidth + 6, m_pos.y + 6, m_pos.x + m_width - 12, m_pos.y + m_height + 6 );
        CRect buttonsRect( m_pos.x + m_width - 12, m_pos.y + 6, m_pos.x + m_width + 6, m_pos.y + m_height + 6 );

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
            m_pEdit->Create( WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, editRect, g_mainWnd, IDC_SPINEDIT_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pEdit, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pEdit->SetWindowPos( NULL, editRect.left, editRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        if ( !m_pButtons->m_hWnd )
        {
            m_pButtons->Create( WS_CHILD | WS_VISIBLE | UDS_SETBUDDYINT | UDS_AUTOBUDDY | UDS_ARROWKEYS | UDS_NOTHOUSANDS, buttonsRect, g_mainWnd, 0 );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButtons, m_tooltip.c_str() );
            }

            UDACCEL accel[2] = { { 0, m_smallStep }, { 1, m_bigStep } };

            m_pButtons->SetAccel( 2, accel );
            m_pButtons->SetRange32( m_value->m_type->CastTypeInteger()->GetMin(), ( (TypeInt *)m_value->m_type )->GetMax() );
        }
        else
        {
            m_pButtons->SetWindowPos( m_pEdit, buttonsRect.left, buttonsRect.top, 0, 0, SWP_NOSIZE );
        }

        sprintf( newBuffer, "%i", ( (ValueInt *)m_value->m_value )->GetInt() );
        m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );

        if ( strcmp( buffer, newBuffer ) )
        {
            m_pEdit->SetWindowText( newBuffer );
        }

        updating = false;
    }
    else
    {
        if ( m_pStatic->m_hWnd )
        {
            m_pStatic->DestroyWindow();
        }

#line 145
        assert( !m_pStatic->m_hWnd );

        if ( m_pEdit->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pEdit );
        }

        if ( m_pEdit->m_hWnd )
        {
            m_pEdit->DestroyWindow();
        }

#line 154
        assert( !m_pEdit->m_hWnd );

        if ( m_pButtons->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pButtons );
        }

        if ( m_pButtons->m_hWnd )
        {
            m_pButtons->DestroyWindow();
        }

#line 162
        assert( !m_pButtons->m_hWnd );
    }
}


/* 0x00422f40, original name unknown */
void SpinEdit::Changed( void )
{
    char buffer[1025];

    if ( !updating )
    {
        m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );
        m_value->SetValue( buffer );
        UpdateLayout();
    }
}
