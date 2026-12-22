/* Original: e:\trees\asset_manager\asset_manager\FileEdit.cpp */

#include "FileEdit.h"
#include "q_import.h"
#include "assertive.h"

FileEdit *FileEdit::list[MAX_FILEEDIT];     /* 0x0044af90 */

bool FileEdit::updating;                     /* 0x0044bf30 */

std::string OpenFileDialog( std::string fileName, const char *filter );    /* 0x0040b990, original name unknown */


/* 0x00407350, original name unknown */
void FileEdit::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x004079e0, original name unknown */
void FileEdit::Changed( int i )
{
#line 25
    assert( i >= 0 && i < MAX_FILEEDIT );
    assert( list[i] );

    list[i]->Changed();
}


/* 0x00407f30, original name unknown */
void FileEdit::Browse( int i )
{
#line 33
    assert( i >= 0 && i < MAX_FILEEDIT );
    assert( list[i] );

    list[i]->Browse();
}


/* 0x00407a80 */
FileEdit::FileEdit()
{
    for ( m_iIndex = 0; m_iIndex < MAX_FILEEDIT; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 55
    assert( m_iIndex != MAX_FILEEDIT );

    m_pStatic = new CStatic;
    m_pEdit   = new CEdit;
    m_pButton = new CButton;
    m_width   = 640;
    m_height  = 20;
}


/* 0x00407370 */
FileEdit::~FileEdit()
{
    delete m_pStatic;
    delete m_pEdit;
    delete m_pButton;
    list[m_iIndex] = NULL;
}


/* 0x00407430, original name unknown */
CSize FileEdit::GetExtents( void )
{
    return CSize( m_width + 12, m_height + 12 );
}


/* 0x00407450, original name unknown */
void FileEdit::Update( void )
{
    if ( IsVisible() )
    {
        std::string value;
        char        buffer[1025];

#line 86
        assert( m_value && m_value->m_value );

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

        if ( !m_pButton->m_hWnd )
        {
            m_pButton->Create( "...", WS_CHILD | WS_VISIBLE | WS_TABSTOP, buttonRect, g_mainWnd, IDC_FILEEDIT_BUTTON_START + m_iIndex );

            if ( m_tooltip.length() )
            {
                g_tooltipCtrl.AddTool( m_pButton, m_tooltip.c_str() );
            }
        }
        else
        {
            m_pButton->SetWindowPos( NULL, buttonRect.left, buttonRect.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER );
        }

        if ( !m_pEdit->m_hWnd )
        {
            m_pEdit->Create( WS_CHILD | WS_VISIBLE | WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, editRect, g_mainWnd, IDC_FILEEDIT_START + m_iIndex );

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

        if ( value.length() )
        {
            m_lastFile = value;
        }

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

#line 144
        assert( !m_pStatic->m_hWnd );

        if ( m_pButton->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pButton );
        }

        if ( m_pButton->m_hWnd )
        {
            m_pButton->DestroyWindow();
        }

#line 152
        assert( !m_pButton->m_hWnd );

        if ( m_pEdit->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pEdit );
        }

        if ( m_pEdit->m_hWnd )
        {
            m_pEdit->DestroyWindow();
        }

#line 160
        assert( !m_pEdit->m_hWnd );
    }
}


/* 0x00407910, original name unknown */
void FileEdit::Changed( void )
{
    char buffer[1025];

    if ( updating )
    {
        return;
    }

#line 171
    assert( m_value );

    m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );
    m_value->SetValue( buffer );
    UpdateLayout();
}


/* 0x00407c30, original name unknown */
void FileEdit::Browse( void )
{
    std::string path;
    std::string value;

#line 186
    assert( m_value );
    assert( m_value->m_value );

    value = ( (ValueString *)m_value->m_value )->GetText();

    if ( !value.length() )
    {
        value = m_lastFile;
    }

    path = m_relDir + value;
    path = OpenFileDialog( path, "All files (*.*)\0*.*\0" );

    if ( path == "" )
    {
        return;
    }

    path = MakeRelativePath( m_relDir, path );

    if ( path != "" )
    {
        m_value->SetValue( path.c_str() );
        UpdateLayout();
    }
    else
    {
        value = g_sourceDir + m_relDir;
        MessageBox( NULL, va( "Filename must be in a subdirectory of '%s'", value.c_str() ), "warning", MB_OK );
    }
}


/* 0x00407fe0, original name unknown */
void FileEdit::HandleEvent( Command *command )
{
    if ( command->name == "reldir" )
    {
#line 213
        assert( command->params.size() == 1 );

        m_relDir = command->params[0]->m_value->toString();
    }
    else
    {
        LabelComponent::HandleEvent( command );
    }
}
