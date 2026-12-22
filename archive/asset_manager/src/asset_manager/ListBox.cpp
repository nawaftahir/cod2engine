/* Original: e:\trees\asset_manager\asset_manager\ListBox.cpp */

#include "ListBox.h"
#include "assertive.h"

ListBox *ListBox::list[MAX_LISTBOX];        /* 0x0044cf48 */


/* 0x00409530, original name unknown */
void ListBox::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x00409a50, original name unknown */
void ListBox::SelChanged( int i )
{
#line 26
    assert( i >= 0 && i < MAX_LISTBOX );
    assert( list[i] );

    list[i]->SelChanged();
}


/* 0x00409550 */
ListBox::ListBox()
{
    for ( m_iIndex = 0; m_iIndex < MAX_LISTBOX; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 46
    assert( m_iIndex != MAX_LISTBOX );

    m_pListBox = new CListBox;
    m_width    = 200;
    m_height   = 200;
    m_mapVal   = NULL;
    m_selVal   = NULL;
    m_iterExpr = NULL;
    m_iterVar  = NULL;
    m_filling  = false;
    m_unsorted = false;
}


/* 0x00409f70 */
ListBox::~ListBox()
{
    SetVariables( NULL, NULL );

    if ( m_iterExpr )
    {
        m_iterExpr->RemoveListener( this );
    }

    if ( m_iterVar )
    {
        m_iterVar->RemoveListener( this );
    }

    delete m_pListBox;
    list[m_iIndex] = NULL;
}


/* 0x00409af0, original name unknown */
void ListBox::SetVariables( Variable *mapVal, Variable *selVal )
{
    if ( m_mapVal )
    {
        m_mapVal->RemoveListener( this );
    }

    m_mapVal = mapVal;

    if ( m_mapVal )
    {
        m_mapVal->AddListener( this );
    }

    if ( m_selVal )
    {
        m_selVal->RemoveListener( this );
    }

    m_selVal = selVal;

    if ( m_selVal )
    {
#line 90
        assert( m_selVal->m_name != "type_idle" );

        m_selVal->AddListener( this );
    }

    Fill();
}


/* 0x00409660, original name unknown */
CSize ListBox::GetExtents( void )
{
    return CSize( m_width, m_height );
}


/* 0x00409680, original name unknown */
bool ListBox::IsVisible( void )
{
    return Component::IsVisible() && m_mapVal && m_mapVal->m_value;
}


/* 0x00409ba0, original name unknown */
void ListBox::Update( void )
{
    if ( IsVisible() )
    {
#line 111
        assert( m_mapVal );

        CRect       rect( m_pos.x, m_pos.y, m_pos.x + m_width, m_pos.y + m_height );
        std::string selText;
        std::string name;
        CString     text;
        int         sel;

        if ( !m_pListBox->m_hWnd )
        {
            int style;

            style = WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOINTEGRALHEIGHT | LBS_NOTIFY;

            if ( !m_unsorted )
            {
                style |= LBS_SORT;
            }

            m_pListBox->Create( style, rect, g_mainWnd, IDC_LISTBOX_START + m_iIndex );
            Fill();

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pListBox, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pListBox->SetWindowPos( NULL, rect.left, rect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

#line 138
        assert( m_pListBox );

        if ( m_selVal && m_selVal->m_value )
        {
#line 142
            assert( m_selVal->m_type->CastTypeString() );

            name = ( (ValueString *)m_selVal->m_value )->GetText();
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

#line 173
        assert( !m_pListBox->m_hWnd );
    }
}


/* 0x004096b0, original name unknown */
void ListBox::SelChanged( void )
{
    CString text;
    int     sel;

    sel = m_pListBox->GetCurSel();

    if ( sel >= 0 )
    {
#line 185
        assert( m_selVal );

        m_pListBox->GetText( sel, text );
        m_selVal->SetValue( text.GetBuffer( 0 ) );
        UpdateLayout();
    }
}


/* 0x00409790, original name unknown */
void ListBox::Fill( void )
{
    std::string  name;
    Variable    *variable;

    if ( m_pListBox->m_hWnd && m_mapVal && m_mapVal->m_value && !m_filling )
    {
        m_filling = true;
        m_pListBox->ResetContent();

        for ( variable = ( (ValueMap *)m_mapVal->m_value )->m_scope.m_head.m_next; variable != &( (ValueMap *)m_mapVal->m_value )->m_scope.m_head; variable = variable->m_next )
        {
            name = variable->m_name.c_str();

            if ( m_iterVar && m_iterExpr && m_iterVar->m_value && m_iterExpr->m_value )
            {
                m_iterVar->SetValue( name );

#line 214
                assert( m_iterExpr->m_type->CastTypeInteger() );

                if ( !( (ValueInt *)m_iterExpr->m_value )->GetInt() )
                {
                    continue;
                }
            }

            m_pListBox->AddString( name.c_str() );
        }

        if ( m_typeName.length() )
        {
            m_selVal->SetValue( m_typeName );
            UpdateLayout();
        }
        else if ( m_unsorted )
        {
            m_pListBox->SetCurSel( 0 );
            SelChanged();
        }

        m_filling = false;
    }
}


/* 0x00409980, original name unknown */
void ListBox::OnChange( Variable *value )
{
#line 237
    assert( value == m_mapVal || value == m_selVal || value == m_iterExpr );

    if ( value == m_mapVal || value == m_iterExpr )
    {
        Fill();
    }
}


/* 0x00409f20, original name unknown */
void ListBox::OnDestroy( Variable *value )
{
    if ( value == m_mapVal || value == m_selVal )
    {
        SetVariables( NULL, NULL );
    }
    else
    {
        Component::OnDestroy( value );
    }
}


/* 0x004099f0, original name unknown */
void ListBox::HandleEvent( Command *command )
{
    if ( command->name == "unsorted" )
    {
        m_unsorted = true;
    }
    else if ( command->name == "typename" )
    {
        m_typeName = g_openEntryType;
    }
    else
    {
        Component::HandleEvent( command );
    }
}
