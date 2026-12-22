/* Original: e:\trees\asset_manager\asset_manager\FloatEdit.cpp */

#include <stdio.h>
#include <string.h>

#include "FloatEdit.h"
#include "assertive.h"

FloatEdit *FloatEdit::list[MAX_FLOATEDIT];  /* 0x0044bf68 */

bool FloatEdit::updating;                    /* 0x0044cf08 */


/* 0x004081d0, original name unknown */
void FloatEdit::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00408a90, original name unknown */
void FloatEdit::Changed( int i )
{
#line 26
    assert( i >= 0 && i < MAX_FLOATEDIT );
    assert( list[i] );

    list[i]->Changed();
}


/* 0x00408b30, original name unknown */
void FloatEdit::Spin( int i )
{
#line 34
    assert( i >= 0 && i < MAX_FLOATEDIT );
    assert( list[i] );

    list[i]->Spin();
}


/* 0x00408bd0 */
FloatEdit::FloatEdit( float smallStep, float bigStep )
{
    for ( m_iIndex = 0; m_iIndex < MAX_FLOATEDIT; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 56
    assert( m_iIndex != MAX_FLOATEDIT );

    m_smallStep      = smallStep;
    m_bigStep        = bigStep;
    m_noLeadingDigit = 0;
    m_leadingZeros   = 0;
    m_trailingZeros  = 0;
    m_pStatic        = new CStatic;
    m_pEdit          = new CEdit;
    m_pButtons       = new CSpinButtonCtrl;
    m_width          = 228;
    m_height         = 20;
}


/* 0x004081f0 */
FloatEdit::~FloatEdit()
{
    delete m_pStatic;
    delete m_pEdit;
    delete m_pButtons;
    list[m_iIndex] = NULL;
}


/* 0x00408290, original name unknown */
CSize FloatEdit::GetExtents( void )
{
    return CSize( m_width + 12, m_height + 12 );
}


/* 0x004082b0, original name unknown */
void FloatEdit::Update( void )
{
    if ( IsVisible() )
    {
        char    newBuffer[128];
        char    buffer[1025];
        char   *text;
        double  value;
        bool    hasFocus;

        updating = true;

        CRect staticRect( m_pos.x + 6, m_pos.y + 6, m_pos.x + m_labelWidth, m_pos.y + m_height + 6 );
        CRect editRect( m_pos.x + m_labelWidth + 6, m_pos.y + 6, m_pos.x + m_width - 12, m_pos.y + m_height + 6 );
        CRect buttonRect( m_pos.x + m_width - 12, m_pos.y + 6, m_pos.x + m_width + 6, m_pos.y + m_height + 6 );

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
            m_pEdit->Create( WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, editRect, g_mainWnd, IDC_FLOATEDIT_START + m_iIndex );
            hasFocus = false;

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pEdit, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pEdit->SetWindowPos( NULL, editRect.left, editRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
            hasFocus = GetFocus() == m_pEdit->m_hWnd;
        }

        if ( !m_pButtons->m_hWnd )
        {
            m_pButtons->Create( WS_CHILD | WS_VISIBLE | UDS_AUTOBUDDY | UDS_ARROWKEYS | UDS_NOTHOUSANDS, buttonRect, g_mainWnd, IDC_FLOATEDITCLICKED_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButtons, m_tooltip.c_str() );
            }

            UDACCEL accel[2];

            accel[0].nSec = 0;
            accel[1].nSec = 1;
            accel[0].nInc = 1;
            accel[1].nInc = 2;

            m_pButtons->SetAccel( 2, accel );
            m_pButtons->SetRange( -2, 2 );
        }
        else
        {
            m_pButtons->SetWindowPos( m_pEdit, buttonRect.left, buttonRect.top, 0, 0, SWP_NOSIZE );
        }

        if ( !hasFocus )
        {
            m_noLeadingDigit = 0;
            m_leadingZeros   = 0;
            m_trailingZeros  = 0;
        }

        memset( newBuffer, '0', m_leadingZeros );
        value = ( (ValueFloat *)m_value->m_value )->GetFloat();
        sprintf( newBuffer + m_leadingZeros, "%.5f", value );

#line 160
        assert( strstr(newBuffer, ".") );

        newBuffer[16] = 0;

        if ( strstr( newBuffer, "." ) )
        {
            int   zeros;
            char *pos;

            zeros = 0;

            for ( pos = newBuffer + strlen( newBuffer ) - 1; *pos == '0'; pos-- )
            {
                zeros++;
            }

            if ( *pos == '.' )
            {
                zeros++;
            }

            zeros -= m_trailingZeros;

            if ( zeros > 0 )
            {
                for ( pos = newBuffer + strlen( newBuffer ) - 1; zeros; zeros-- )
                {
#line 176
                    assert( *pos == '0' || *pos == '.' );

                    *pos = 0;
                    pos--;
                }
            }
        }

        text = m_noLeadingDigit ? newBuffer + 1 : newBuffer;
        m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );

        if ( strcmp( buffer, text ) )
        {
            m_pEdit->SetWindowText( text );
        }

        updating = false;
    }
    else
    {
        if ( m_pStatic->m_hWnd )
        {
            m_pStatic->DestroyWindow();
        }

#line 194
        assert( !m_pStatic->m_hWnd );

        if ( m_pEdit->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pEdit );
        }

        if ( m_pEdit->m_hWnd )
        {
            m_pEdit->DestroyWindow();
        }

#line 203
        assert( !m_pEdit->m_hWnd );

        if ( m_pButtons->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pButtons );
        }

        if ( m_pButtons->m_hWnd )
        {
            m_pButtons->DestroyWindow();
        }

#line 211
        assert( !m_pButtons->m_hWnd );
    }
}


/* 0x00408850, original name unknown */
void FloatEdit::Changed( void )
{
    char  buffer[1025];
    char *text;
    char *pos;

    if ( updating )
    {
        return;
    }

    m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );

    m_leadingZeros = 0;

    for ( text = buffer; *text == '0'; text++ )
    {
        m_leadingZeros++;
    }

    m_noLeadingDigit = !*text || *text == '.';
    m_trailingZeros  = 0;

    if ( strstr( text, "." ) )
    {
        for ( pos = text + strlen( text ) - 1; *pos == '0'; pos-- )
        {
            m_trailingZeros++;
        }

        if ( *pos == '.' )
        {
            m_trailingZeros++;
        }
    }

    m_value->SetValue( text );
    UpdateLayout();
}


/* 0x00408960, original name unknown */
void FloatEdit::Spin( void )
{
    int    pos;
    double value;
    double newValue;
    float  minValue;
    float  maxValue;

    pos = m_pButtons->GetPos();
    m_pButtons->SetPos( 0 );

    value = ( (ValueFloat *)m_value->m_value )->GetFloat();

    switch ( (short)pos )
    {
        case 1:
            newValue = value + m_smallStep;
            break;

        case 2:
            newValue = value + m_bigStep;
            break;

        case -2:
            newValue = value - m_bigStep;
            break;

        case -1:
            newValue = value - m_smallStep;
            break;

        default:
            return;
    }

    minValue = m_value->m_type->CastTypeFloat()->GetMin();
    maxValue = m_value->m_type->CastTypeFloat()->GetMax();

    if ( newValue < minValue )
    {
        newValue = minValue;
    }
    else if ( newValue > maxValue )
    {
        newValue = maxValue;
    }

    m_noLeadingDigit = 0;
    m_leadingZeros   = 0;
    m_trailingZeros  = 0;
    ( (ValueFloat *)m_value->m_value )->SetFloat( newValue );
    UpdateLayout();
}
