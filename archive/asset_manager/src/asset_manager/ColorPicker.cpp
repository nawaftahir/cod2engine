/* Original: e:\trees\asset_manager\asset_manager\ColorPicker.cpp */

#include <afxdlgs.h>

#include "ColorPicker.h"
#include "assertive.h"

ColorPicker *ColorPicker::list[MAX_COLORPICKER];    /* 0x00448fb8 */


BEGIN_MESSAGE_MAP( CColorEdit, CEdit )
    ON_WM_CTLCOLOR_REFLECT()
END_MESSAGE_MAP()


/* 0x00404c40 */
CColorEdit::CColorEdit()
{
    m_brush = new CBrush( (COLORREF)0 );
}


/* 0x00404cc0 */
CColorEdit::~CColorEdit()
{
    delete m_brush;
    m_brush = NULL;
}


/* 0x00404d20 */
void CColorEdit::SetColor( COLORREF color )
{
    delete m_brush;
    m_brush = new CBrush( color );

    if ( m_hWnd )
    {
        RECT rect;

        GetRect( &rect );
        rect.left--;
        rect.top--;
        rect.right++;
        rect.bottom++;
        InvalidateRect( &rect );
    }
}


/* 0x00404de0 */
HBRUSH CColorEdit::CtlColor( CDC *pDC, UINT nCtlColor )
{
    return (HBRUSH)m_brush->GetSafeHandle();
}


/* 0x00404df0, original name unknown */
void ColorPicker::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00405490, original name unknown */
void ColorPicker::Clicked( int i )
{
#line 66
    assert( i >= 0 && i < MAX_COLORPICKER );
    assert( list[i] );

    list[i]->Clicked();
}


/* 0x00405260 */
ColorPicker::ColorPicker()
{
    for ( m_iIndex = 0; m_iIndex < MAX_COLORPICKER; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 88
    assert( m_iIndex != MAX_COLORPICKER );

    m_pPreview = new CColorEdit;
    m_pButton  = new CButton;
    m_width  = 196;
    m_height  = 20;
}


/* 0x00404e10 */
ColorPicker::~ColorPicker()
{
    delete m_pPreview;
    delete m_pButton;
    list[m_iIndex] = NULL;
}


/* 0x00404ea0, original name unknown */
CSize ColorPicker::GetExtents( void )
{
    return CSize( m_labelWidth + 74, m_height + 12 );
}


/* 0x00404ec0, original name unknown */
void ColorPicker::Update( void )
{
    if ( IsVisible() )
    {
#line 115
        assert( m_value );

        CRect buttonRect( m_pos.x + 6, m_pos.y + 6, m_pos.x + m_labelWidth + 6, m_pos.y + m_height + 6 );
        CRect previewRect( m_pos.x + m_labelWidth + 12, m_pos.y + 6, m_pos.x + m_labelWidth + 62, m_pos.y + m_height + 6 );

        if ( !m_pButton->m_hWnd )
        {
            m_pButton->Create( GetLabel().c_str(), WS_CHILD | WS_VISIBLE | WS_TABSTOP, buttonRect, g_mainWnd, IDC_COLORPICKER_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButton, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pButton->SetWindowPos( NULL, buttonRect.left, buttonRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        if ( !m_pPreview->m_hWnd )
        {
            m_pPreview->Create( WS_CHILD | WS_VISIBLE | WS_DISABLED | WS_BORDER, previewRect, g_mainWnd, 0 );
        }
        else
        {
            m_pPreview->SetWindowPos( NULL, previewRect.left, previewRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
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

#line 157
        assert( !m_pButton->m_hWnd );

        if ( m_pPreview->m_hWnd )
        {
            m_pPreview->DestroyWindow();
        }

#line 161
        assert( !m_pPreview->m_hWnd );
    }
}


/* 0x004053c0, original name unknown */
void ColorPicker::Clicked( void )
{
    ValueColor *value;

    value = (ValueColor *)m_value->m_value;

    CColorDialog dialog( value->GetColor() );

    dialog.m_cc.Flags = CC_RGBINIT | CC_FULLOPEN | CC_ENABLEHOOK;

    if ( dialog.DoModal() == IDOK )
    {
        value->SetColor( dialog.GetColor() );
        UpdateLayout();
    }
}


/* 0x00405190, original name unknown */
void ColorPicker::OnChange( Variable *value )
{
#line 180
    assert( value == m_value || value == m_VisibilityVariable );

    Component::OnChange( value );

    if ( m_value && value == m_value )
    {
        m_pPreview->SetColor( ( (ValueColor *)m_value->m_value )->GetColor() );
    }
}
