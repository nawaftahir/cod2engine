#include "CheckBox.h"
#include "ValueInteger.h"
#include "assertive.h"

CheckBox *CheckBox::list[MAX_CHECKBOX];


/* original name unknown */
void CheckBox::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* original name unknown */
void CheckBox::Clicked( int i )
{
#line 26
    assert( i >= 0 && i < MAX_CHECKBOX );
    assert( list[i] );

    list[i]->Clicked();
}


CheckBox::CheckBox()
{
    for ( m_iIndex = 0; m_iIndex < MAX_CHECKBOX; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 47
    assert( m_iIndex != MAX_CHECKBOX );

    m_pButton   = new CButton;
    m_width   = 0;
    m_height   = 20;
    m_rightText = false;
}


CheckBox::~CheckBox()
{
    delete m_pButton;
    list[m_iIndex] = NULL;
}


/* original name unknown */
CSize CheckBox::GetExtents( void )
{
    return CSize( m_labelWidth + 23, m_height + 8 );
}


/* original name unknown */
void CheckBox::Update( void )
{
    if ( IsVisible() )
    {
        int style;
        int checked;

#line 75
        assert( m_value && m_value->m_value );

        CRect rect( m_pos.x + 4, m_pos.y + 4, m_pos.x + m_labelWidth + 19, m_pos.y + m_height + 4 );

        if ( !m_pButton->m_hWnd )
        {
            style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX;

            if ( !m_rightText )
            {
                style |= BS_LEFTTEXT;
            }

            m_pButton->Create( GetLabel().c_str(), style, rect, g_mainWnd, IDC_CHECKBOX_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButton, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pButton->SetWindowPos( NULL, rect.left, rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        checked = ( (ValueInteger *)m_value->m_value )->GetValue() != 0;

        if ( ( m_pButton->GetState() & 3 ) != checked )
        {
            m_pButton->SetCheck( checked );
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

#line 109
        assert( !m_pButton->m_hWnd );
    }
}


/* original name unknown */
void CheckBox::Clicked( void )
{
#line 115
    assert( m_value && m_value->m_value );

    ( (ValueInteger *)m_value->m_value )->SetValue( m_pButton->GetState() & 3 );
    UpdateLayout();
}


void CheckBox::ProcessEvent( Command *command )
{
    if ( command->name == "righttext" )
    {
        m_rightText = true;
    }
    else
    {
        LabelComponent::ProcessEvent( command );
    }
}
