/* Original: e:\trees\asset_manager\asset_manager\MultiFileEdit.cpp */

#include "MultiFileEdit.h"
#include "q_import.h"
#include "assertive.h"

#define MAX_OPEN_FILES 1024

MultiFileEdit *MultiFileEdit::list[MAX_MULTIFILEEDIT];     /* 0x0044e288 */

bool MultiFileEdit::updating;                     /* 0x0044f228 */

int OpenFileDialog( std::string *fileNames, int maxFiles, const char *filter );    /* 0x0040b1a0, original name unknown */


/* 0x0040d580, original name unknown */
void MultiFileEdit::Init( void )
{
    memset( list, 0, sizeof( list ) );
}


/* 0x0040dbf0, original name unknown */
void MultiFileEdit::Changed( int i )
{
#line 25
    assert( i >= 0 && i < MAX_MULTIFILEEDIT );
    assert( list[i] );

    list[i]->Changed();
}


/* 0x0040e380, original name unknown */
void MultiFileEdit::Browse( int i )
{
#line 33
    assert( i >= 0 && i < MAX_MULTIFILEEDIT );
    assert( list[i] );

    list[i]->Browse();
}


/* 0x0040dc90 */
MultiFileEdit::MultiFileEdit()
{
    for ( m_iIndex = 0; m_iIndex < MAX_MULTIFILEEDIT; m_iIndex++ )
    {
        if ( !list[m_iIndex] )
        {
            list[m_iIndex] = this;
            break;
        }
    }

#line 55
    assert( m_iIndex != MAX_MULTIFILEEDIT );

    m_pStatic = new CStatic;
    m_pEdit   = new CEdit;
    m_pButton = new CButton;
    m_width   = 640;
    m_height  = 20;
}


/* 0x0040d5a0 */
MultiFileEdit::~MultiFileEdit()
{
    delete m_pStatic;
    delete m_pEdit;
    delete m_pButton;
    list[m_iIndex] = NULL;
}


/* 0x0040d660, original name unknown */
CSize MultiFileEdit::GetExtents( void )
{
    return CSize( m_width + 12, m_height + 12 );
}


/* 0x0040d680, original name unknown */
void MultiFileEdit::Update( void )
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
            m_pButton->Create( "...", WS_CHILD | WS_VISIBLE | WS_TABSTOP, buttonRect, g_mainWnd, IDC_MULTIFILEEDIT_BUTTON_START + m_iIndex );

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
            m_pEdit->Create( WS_CHILD | WS_VISIBLE | WS_BORDER | WS_VSCROLL | WS_TABSTOP | ES_WANTRETURN | ES_AUTOHSCROLL | ES_AUTOVSCROLL | ES_MULTILINE, editRect, g_mainWnd, IDC_MULTIFILEEDIT_START + m_iIndex );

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

#line 145
        assert( !m_pStatic->m_hWnd );

        if ( m_pButton->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pButton );
        }

        if ( m_pButton->m_hWnd )
        {
            m_pButton->DestroyWindow();
        }

#line 153
        assert( !m_pButton->m_hWnd );

        if ( m_pEdit->m_hWnd && m_tooltip.length() )
        {
            g_tooltipCtrl.DelTool( m_pEdit );
        }

        if ( m_pEdit->m_hWnd )
        {
            m_pEdit->DestroyWindow();
        }

#line 161
        assert( !m_pEdit->m_hWnd );
    }
}


/* 0x0040db40, original name unknown */
void MultiFileEdit::Changed( void )
{
    char buffer[1025];

    if ( updating )
    {
        return;
    }

#line 172
    assert( m_value );

    m_pEdit->GetWindowText( buffer, sizeof( buffer ) - 1 );
    m_value->SetValue( buffer );
    UpdateLayout();
}


/* 0x0040de40, original name unknown */
void MultiFileEdit::Browse( void )
{
    std::string files[MAX_OPEN_FILES];
    std::string path;
    std::string value;
    int         count;
    int         start;
    int         end;
    int         i;
    unsigned int k;
    unsigned int dirLength;

#line 195
    assert( m_value );
    assert( m_value->m_value );

    value = ( (ValueString *)m_value->m_value )->GetText();

    if ( path.length() )
    {
        path = value;
    }
    else
    {
        path = m_lastFile;
    }

    /* keep the directory of the first file */
    dirLength = 0;

    for ( k = 0; k < path.length(); k++ )
    {
        char c = path[k];

        if ( c == '\r' || c == '\n' )
        {
            break;
        }

        if ( c == '\\' || c == '/' )
        {
            dirLength = k + 1;
        }
    }

    path.resize( dirLength );
    files[0] = m_relDir + path;
    count    = OpenFileDialog( files, MAX_OPEN_FILES, "All files (*.*)\0*.*\0" );

    if ( !count )
    {
        return;
    }

    if ( MakeRelativePath( m_relDir, files[0] ) != "" )
    {
        path.clear();

        for ( i = 0; i < count; i++ )
        {
            path += files[i] + "\r\n";
        }

        if ( value.length() )
        {
            m_pEdit->GetSel( start, end );
            path = value.substr( 0, start ) + path + value.substr( end );
        }

        m_value->SetValue( path );
        UpdateLayout();
        return;
    }
    else
    {
        path = g_sourceDir + m_relDir;
        MessageBox( NULL, va( "Filename must be in a subdirectory of '%s'", path.c_str() ), "warning", MB_OK );
    }
}


/* 0x0040e420, original name unknown */
void MultiFileEdit::HandleEvent( Command *command )
{
    if ( command->name == "reldir" )
    {
#line 244
        assert( command->params.size() == 1 );

        m_relDir = command->params[0]->m_value->toString();
    }
    else
    {
        LabelComponent::HandleEvent( command );
    }
}
