/* Original: .\MainFrm.cpp (assert strings). Reference: MFC application template. Verified: 1.0 */

#include <afxdlgs.h>
#include <io.h>
#include "MainFrm.h"
#include "ScrollBox.h"
#include "Edit.h"
#include "SpinEdit.h"
#include "FloatEdit.h"
#include "FileEdit.h"
#include "MultiFileEdit.h"
#include "ListBox.h"
#include "Button.h"
#include "resdef.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"

#define ARRAY_COUNT( array ) ( sizeof( array ) / sizeof( array[0] ) )

#define IDR_MAINFRAME               128
#define ID_FILE_SAVEAS              0x8006
#define ID_XENON_CONVERT_ALL        0x8018
#define ID_XENON_CONVERT_CURRENT    0x801a
#define ID_PC_CONVERT_CURRENT       0x801b
#define ID_PC_CONVERT_ALL           0x801c

#define ID_RECENT_FIRST             ID_FILE_MRU_FIRST
#define ID_RECENT_LAST              0xe11f

#define GDT_FILTER                  "Game data (*.gdt)\0*.gdt\0"

struct mruFile_t
{
    std::string name;
    std::string entryType;          /* type picked when the file was last open */
};

/* Names from the asserts: mru.list, mru.list[0].name. */
struct mru_t
{
    mruFile_t   list[8];            /* +0x000 */
    std::string entryType;          /* +0x1c0 */
    bool        isOpen;             /* +0x1dc, list[0] is the open file */
};

static OPENFILENAME g_ofn;          /* 0x0044df30 */
static mru_t        mru;            /* 0x0044dff8 */
CToolTipCtrl        g_tooltipCtrl;      /* 0x0044df88 */

std::string FixSlashes( std::string path );
void        UpdateRecentMenu( void );

IMPLEMENT_DYNAMIC( CMainFrame, CFrameWnd )

BEGIN_MESSAGE_MAP( CMainFrame, CFrameWnd )
    ON_WM_CREATE()
    ON_WM_SETFOCUS()
    ON_COMMAND( ID_FILE_OPEN, OnFileOpen )
    ON_COMMAND( ID_FILE_SAVEAS, OnFileSaveAs )
    ON_WM_CLOSE()
    ON_COMMAND( ID_FILE_SAVE, OnFileSave )
    ON_COMMAND( ID_FILE_NEW, OnFileNew )
    ON_COMMAND_RANGE( ID_RECENT_FIRST, ID_RECENT_LAST, OnRecentFile )
    ON_UPDATE_COMMAND_UI_RANGE( ID_RECENT_FIRST, ID_RECENT_LAST, OnUpdateRecentFile )
    ON_COMMAND( ID_PC_CONVERT_CURRENT, OnPcConvertCurrent )
    ON_COMMAND( ID_PC_CONVERT_ALL, OnPcConvertAll )
    ON_COMMAND( ID_XENON_CONVERT_CURRENT, OnXenonConvertCurrent )
    ON_COMMAND( ID_XENON_CONVERT_ALL, OnXenonConvertAll )
END_MESSAGE_MAP()

static UINT indicators[] =
{
    ID_SEPARATOR,
    ID_INDICATOR_CAPS,
    ID_INDICATOR_NUM,
    ID_INDICATOR_SCRL,
};


/* 0x0040a1c0 */
CMainFrame::CMainFrame()
{
    Button::Init();
    Edit::Init();
    ListBox::Init();
    ScrollBox::Init();
    SpinEdit::Init();
    FileEdit::Init();
    MultiFileEdit::Init();
}


/* 0x0040a260 */
CMainFrame::~CMainFrame()
{
}


/* 0x0040a2e0, original name unknown */
void OpenCommandLineFile( void )
{
    char        fileName[2048];
    const char *str;
    int         len;

    str = AfxGetApp()->m_lpCmdLine;

#line 181
    assert( str );

    if ( !*str )
    {
        return;
    }

    len = strlen( str );

#line 186
    assert( len < 2048 );

    if ( str[0] == '"' && str[len - 1] == '"' )
    {
        strncpy( fileName, str + 1, len - 2 );
        fileName[len - 2] = 0;
    }
    else
    {
        strcpy( fileName, str );
    }

    OpenGuiContext( MakeRelativePath( g_sourceDir, fileName ) );
}


/* 0x0040a460 */
BOOL CMainFrame::PreCreateWindow( CREATESTRUCT &cs )
{
    if ( !CFrameWnd::PreCreateWindow( cs ) )
    {
        return FALSE;
    }

    cs.dwExStyle &= ~WS_EX_CLIENTEDGE;
    cs.lpszClass  = AfxRegisterWndClass( 0 );

    return TRUE;
}


/* 0x0040a4a0 */
BOOL CMainFrame::PreTranslateMessage( MSG *pMsg )
{
    g_tooltipCtrl.RelayEvent( pMsg );

    return CFrameWnd::PreTranslateMessage( pMsg );
}


/* 0x0040a4d0, original name unknown */
bool CanLoseChanges( void )
{
    return !( currentGuiContext->m_archive && currentGuiContext->m_archive->m_modified
              && MessageBox( g_mainWnd->m_hWnd, "This will lose changes", "warning", MB_OKCANCEL ) == IDCANCEL );
}


/* 0x0040a510 */
void CMainFrame::OnSetFocus( CWnd *pOldWnd )
{
    LoadGdtFiles();
    m_wndView.SetFocus();
}


/* 0x0040a530 */
BOOL CMainFrame::OnCmdMsg( UINT nID, int nCode, void *pExtra, AFX_CMDHANDLERINFO *pHandlerInfo )
{
    if ( m_wndView.OnCmdMsg( nID, nCode, pExtra, pHandlerInfo ) )
    {
        return TRUE;
    }

    return CFrameWnd::OnCmdMsg( nID, nCode, pExtra, pHandlerInfo );
}


/* 0x0040a580, original name unknown. Nothing calls it. */
void EmptyFunction( void )
{
}


/* 0x0040a590, original name unknown */
void UpdateRecentMenu( void )
{
    char         text[1024];
    HMENU        menu;
    unsigned int i;

    menu = GetMenu( AfxGetMainWnd()->GetSafeHwnd() );

    if ( !menu )
    {
        return;
    }

    menu = GetSubMenu( menu, 0 );

    if ( !menu )
    {
        return;
    }

    for ( i = 0; i < ARRAY_COUNT( mru.list ); i++ )
    {
        DeleteMenu( menu, ID_RECENT_FIRST + i, MF_BYCOMMAND );
    }

    DeleteMenu( menu, ID_RECENT_LAST, MF_BYCOMMAND );

    if ( mru.list[0].name.length() )
    {
        for ( i = 0; i < ARRAY_COUNT( mru.list ); i++ )
        {
            if ( !mru.list[i].name.length() )
            {
                break;
            }

            sprintf( text, "&%i %s", i + 1, mru.list[i].name.c_str() );
            InsertMenu( menu, ID_APP_EXIT, MF_BYCOMMAND, ID_RECENT_FIRST + i, text );
        }

        InsertMenu( menu, ID_APP_EXIT, MF_SEPARATOR, ID_RECENT_LAST, NULL );
    }
}


/* 0x0040a6a0, original name unknown */
char *ParseToken( char **text )
{
    char *s = *text;
    char *start;

    while ( isspace( *s ) )
    {
        s++;
    }

    if ( *s == '"' )
    {
        s++;
        start = s;

        while ( *s != 0 && *s != '"' )
        {
            s++;
        }
    }
    else
    {
        start = s;

        while ( *s != 0 && !isspace( *s ) )
        {
            s++;
        }
    }

    if ( *s != 0 )
    {
        *s = 0;
        s++;
    }

    *text = s;

    return start;
}


/* 0x0040a720, original name unknown */
void SaveRecentFiles( void )
{
    char         path[MAX_PATH];
    FILE        *file;
    unsigned int i;

    sprintf( path, "%sbin\\AssetManagerMru.txt", g_sourceDir.c_str() );
    file = fopen( path, "wt" );

    if ( !file )
    {
        return;
    }

    for ( i = 0; i < ARRAY_COUNT( mru.list ); i++ )
    {
        if ( !mru.list[i].name.length() )
        {
            break;
        }

        fprintf( file, "\"%s\" \"%s\"\n", mru.list[i].name.c_str(), mru.list[i].entryType.c_str() );
    }

    fclose( file );
}


/* 0x0040acb0, original name unknown */
bool FileExists( const std::string &fileName )
{
    std::string path;
    FILE       *file;

    path = g_sourceDir + fileName;
    file = fopen( path.c_str(), "rb" );

    if ( !file )
    {
        return false;
    }

    fclose( file );

    return true;
}


/* 0x0040ad90, original name unknown */
void LoadRecentFiles( void )
{
    char         line[1024];
    char         path[MAX_PATH];
    char        *text;
    FILE        *file;
    unsigned int i;

    sprintf( path, "%sbin\\AssetManagerMru.txt", g_sourceDir.c_str() );
    file = fopen( path, "rt" );

    if ( !file )
    {
        return;
    }

    for ( i = 0; i < ARRAY_COUNT( mru.list ); )
    {
        if ( !fgets( line, sizeof( line ), file ) )
        {
            break;
        }

        text = line;

        mru.list[i].name      = ParseToken( &text );
        mru.list[i].entryType = ParseToken( &text );

        if ( FileExists( mru.list[i].name.c_str() ) )
        {
            i++;
        }
    }

    fclose( file );
    UpdateRecentMenu();
}


/* 0x0040aef0, original name unknown */
void AddRecentFile( std::string name, std::string entryType )
{
    int i;

    for ( i = 0; i < ARRAY_COUNT( mru.list ); i++ )
    {
        if ( mru.list[i].name == name )
        {
            if ( !entryType.length() )
            {
                entryType = mru.list[i].entryType;
            }

            break;
        }
    }

    if ( i == ARRAY_COUNT( mru.list ) )
    {
        i = ARRAY_COUNT( mru.list ) - 1;
    }

    for ( ; i > 0; i-- )
    {
        mru.list[i] = mru.list[i - 1];
    }

    mru.isOpen            = true;
    mru.list[0].name      = name;
    mru.list[0].entryType = entryType;

    SaveRecentFiles();
    UpdateRecentMenu();
}


/* 0x0040b010, original name unknown */
void AddRecentFile( std::string name )
{
    AddRecentFile( name, "" );
}


/* 0x0040a820, original name unknown */
void RemoveRecentFile( int index )
{
#line 441
    assert( index >= 0 && index < ARRAY_COUNT( mru.list ) );

    for ( ; index < ARRAY_COUNT( mru.list ) - 1; index++ )
    {
        mru.list[index] = mru.list[index + 1];
    }

#line 448
    assert( index == ARRAY_COUNT( mru.list ) - 1 );

    mru.list[index].name.clear();
    mru.list[index].entryType.clear();

    SaveRecentFiles();
    UpdateRecentMenu();
}


/* 0x0040b090, original name unknown */
void SetSavedFile( std::string name )
{
    if ( !mru.isOpen )
    {
#line 466
        assert( name != mru.list[0].name );

        AddRecentFile( name, mru.entryType );
    }
    else if ( name != mru.list[0].name )
    {
        AddRecentFile( name, mru.entryType );
    }
}


/* 0x0040b1a0, original name unknown */
int OpenFileDialog( std::string *filenameList, int filenameLimit, const char *filter )
{
    char        szFile[8192];
    _finddata_t findData;
    std::string fullname;
    std::string name;
    std::string path;
    std::string firstName;
    const char *text;
    long        handle;
    FILE       *file;
    bool        single;
    int         count;

#line 525
    assert( filenameList );
#line 526
    assert( filenameLimit > 0 );
#line 527
    assert( filter );

    g_ofn.lpstrInitialDir = NULL;
    szFile[0]           = 0;

    if ( filenameList[0] != "" )
    {
        fullname = FixSlashes( g_sourceDir + filenameList[0] );

#line 535
        assert( fullname.length() < sizeof( szFile ) );

        if ( fullname.c_str()[fullname.length() - 1] == '\\' )
        {
            path   = fullname + "*";
            handle = _findfirst( path.c_str(), &findData );

            if ( handle != -1 )
            {
                _findclose( handle );
                g_ofn.lpstrInitialDir = fullname.c_str();
            }
        }
        else
        {
            file = fopen( fullname.c_str(), "rb" );

            if ( file )
            {
                fclose( file );
                strcpy( szFile, fullname.c_str() );
            }
        }
    }

    g_ofn.lStructSize    = sizeof( g_ofn );
    g_ofn.hwndOwner      = g_mainWnd->m_hWnd;
    g_ofn.lpstrFilter    = filter;
    g_ofn.nFilterIndex   = 1;
    g_ofn.lpstrFile      = szFile;
    g_ofn.nMaxFile       = sizeof( szFile );
    g_ofn.lpstrFileTitle = NULL;
    g_ofn.nMaxFileTitle  = 0;
    g_ofn.lpstrDefExt    = "gdt";
    g_ofn.Flags          = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_SHOWHELP;

    if ( filenameLimit > 1 )
    {
        g_ofn.Flags |= OFN_EXPLORER | OFN_ALLOWMULTISELECT;
    }

    if ( !GetOpenFileName( &g_ofn ) )
    {
        return 0;
    }

    single = !g_ofn.nFileOffset || g_ofn.lpstrFile[g_ofn.nFileOffset - 1];
    name   = MakeRelativePath( g_sourceDir, g_ofn.lpstrFile );

    if ( name == "" )
    {
        if ( single || MakeRelativePath( g_sourceDir, std::string( g_ofn.lpstrFile ) + "\\@" ) != "@" )
        {
            path = g_sourceDir + filenameList[0];
            MessageBox( NULL, va( "Filename must be in a subdirectory of '%s'", path.c_str() ), "warning", MB_OK );

            return 0;
        }
    }

    if ( single )
    {
        filenameList[0] = name;

        return 1;
    }

    if ( name != "" )
    {
        name += "\\";
    }

    count = 0;

    for ( text = g_ofn.lpstrFile + strlen( g_ofn.lpstrFile ) + 1; ; text += strlen( text ) + 1 )
    {
        if ( !*text )
        {
            filenameList[count - 1] = firstName;
            break;
        }

        /* The dialog lists the picked file first, keep it for the end. */
        if ( !count )
        {
            firstName = name + text;
        }
        else
        {
            filenameList[count - 1] = name + text;
        }

        count++;

        if ( count > filenameLimit )
        {
            MessageBox( NULL, va( "Cannot select more than %i files", filenameLimit ), "warning", MB_OK );
            break;
        }
    }

    return count;
}


/* 0x0040b990, original name unknown */
std::string OpenFileDialog( std::string fileName, const char *filter )
{
    if ( OpenFileDialog( &fileName, 1, filter ) )
    {
        return fileName;
    }

    return "";
}


/* 0x0040ba20, original name unknown */
std::string SaveFileDialog( std::string fileName, const char *filter )
{
    char        szFile[1024];
    _finddata_t findData;
    std::string fullname;
    std::string name;
    std::string path;
    long        handle;
    FILE       *file;

    g_ofn.lpstrInitialDir = NULL;
    szFile[0]           = 0;

    if ( fileName != "" )
    {
        fullname = FixSlashes( g_sourceDir + fileName );

#line 646
        assert( fullname.length() < 1024 );

        if ( fullname.c_str()[fullname.length() - 1] == '\\' )
        {
            path   = fullname + "*";
            handle = _findfirst( path.c_str(), &findData );

            if ( handle != -1 )
            {
                _findclose( handle );
                g_ofn.lpstrInitialDir = fullname.c_str();
            }
        }
        else
        {
            file = fopen( fullname.c_str(), "rb" );

            if ( file )
            {
                fclose( file );
                strcpy( szFile, fullname.c_str() );
            }
        }
    }

    g_ofn.lStructSize    = sizeof( g_ofn );
    g_ofn.hwndOwner      = g_mainWnd->m_hWnd;
    g_ofn.lpstrFilter    = filter;
    g_ofn.nFilterIndex   = 1;
    g_ofn.lpstrFile      = szFile;
    g_ofn.nMaxFile       = sizeof( szFile );
    g_ofn.lpstrFileTitle = NULL;
    g_ofn.nMaxFileTitle  = 0;
    g_ofn.lpstrDefExt    = "gdt";
    g_ofn.Flags          = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_SHOWHELP;

    if ( !GetSaveFileName( &g_ofn ) )
    {
        return "";
    }

    name = MakeRelativePath( g_sourceDir, g_ofn.lpstrFile );

    if ( name != currentGuiContext->m_name )
    {
        file = fopen( g_ofn.lpstrFile, "rb" );

        if ( file )
        {
            fclose( file );
            MessageBox( NULL, va( "Cannot save over the existing file '%s'. Open this file first.", name.c_str() ), "warning", MB_OK );

            return "";
        }
    }

    return name;
}


/* 0x0040be50 */
void CMainFrame::OnFileOpen( void )
{
    std::string fileName;

    if ( !CanLoseChanges() )
    {
        return;
    }

    fileName = OpenFileDialog( "", GDT_FILTER );

    if ( fileName == "" )
    {
        return;
    }

    OpenGuiContext( fileName );
}


/* 0x0040bf60, original name unknown */
void CMainFrame::OnRecentFile( UINT nID )
{
    std::string fileName;
    int         mruIndex;

    if ( !CanLoseChanges() )
    {
        return;
    }

    mruIndex = nID - ID_RECENT_FIRST;

#line 722
    assert( mruIndex >= 0 && mruIndex < ARRAY_COUNT( mru.list ) );

    if ( !mru.list[mruIndex].name.length() )
    {
        return;
    }

    if ( !FileExists( mru.list[mruIndex].name.c_str() ) )
    {
        RemoveRecentFile( mruIndex );
        MessageBox( "File not found", "Error", MB_OK );

        return;
    }

    fileName = mru.list[mruIndex].name;
    OpenGuiContext( fileName );
}


/* 0x0040c0f0, original name unknown */
bool IsFileUnchanged( void )
{
    _finddata_t findData;
    std::string path;
    long        handle;

    path   = g_sourceDir + currentGuiContext->m_name;
    handle = _findfirst( path.c_str(), &findData );

    if ( handle != -1 && findData.time_write != currentGuiContext->m_fileTime )
    {
        return false;
    }

    return true;
}


/* 0x0040c1f0, original name unknown */
bool CanSaveOver( void )
{
    bool unchanged;

    unchanged = IsFileUnchanged();

    if ( !unchanged )
    {
        MessageBox( NULL, va( "Cannot save over '%s'. It has changed since when it was opened.", currentGuiContext->m_name.c_str() ), "warning", MB_OK );
    }

    return unchanged;
}


/* 0x0040c240, original name unknown */
void UpdateFileStatus( void )
{
    _finddata_t findData;
    std::string path;
    long        handle;

    path   = g_sourceDir + currentGuiContext->m_name;
    handle = _findfirst( path.c_str(), &findData );

    if ( handle == -1 )
    {
        return;
    }

    currentGuiContext->m_fileTime = findData.time_write;
}


/* 0x0040c320 */
void CMainFrame::OnFileSaveAs( void )
{
    std::string fileName;

    fileName = SaveFileDialog( "", GDT_FILTER );

    if ( fileName == "" )
    {
        return;
    }

    if ( currentGuiContext->m_name != fileName )
    {
        currentGuiContext->m_name     = fileName;
        currentGuiContext->m_fileTime = 0;
    }
    else if ( !CanSaveOver() )
    {
        return;
    }

    SaveGuiContext( fileName );
}


/* 0x0040c440 */
void CMainFrame::OnFileSave( void )
{
    std::string fileName;

    fileName = currentGuiContext->m_name;

    if ( fileName == "" )
    {
        fileName = SaveFileDialog( "", GDT_FILTER );

        if ( fileName == "" )
        {
            return;
        }

        currentGuiContext->m_name     = fileName;
        currentGuiContext->m_fileTime = 0;
    }
    else if ( !CanSaveOver() )
    {
        return;
    }

    SaveGuiContext( fileName );
}


/* 0x0040c5a0, original name unknown */
void CMainFrame::OnPcConvertCurrent( void )
{
    std::string fileName;
    std::string entryName;
    std::string msg;

    GetNewEntryName( entryName );
    GetGuiFileName( fileName );

    if ( entryName.length() && fileName.length() )
    {
        SaveChanges( false );

        if ( !RunCommand( va( "%s -single \"%s\" \"%s\"", "converter.exe", fileName.c_str(), entryName.c_str() ) ) )
        {
            m_wndStatusBar.SetWindowText( "Asset manager was not able to PC single convert" );
        }

        return;
    }

    if ( !entryName.length() )
    {
        msg = "No asset selected";
    }
    else
    {
        msg = "Invalid GDT loaded";
    }

    m_wndStatusBar.SetWindowText( msg.c_str() );
    MessageBox( msg.c_str(), "Error", MB_OK );
}


/* 0x0040c710, original name unknown */
void CMainFrame::OnPcConvertAll( void )
{
    std::string entryName = "";

    SaveChanges( true );

    bool ok = RunCommand( "pcUpdate.bat" );

    if ( !ok )
    {
        m_wndStatusBar.SetWindowText( "Asset manager was not able to PC all convert" );
    }
}


/* 0x0040c850, original name unknown */
void CMainFrame::OnXenonConvertCurrent( void )
{
    std::string fileName;
    std::string entryName;
    std::string typeName;
    std::string msg;

    GetNewEntryName( entryName );
    GetCurrentTypeName( typeName );
    GetGuiFileName( fileName );

    if ( entryName.length() && typeName.length() && fileName.length() )
    {
        SaveChanges( false );

        if ( !RunCommand( va( "%s -single \"%s\" \"%s\" \"%s\"", "xenonMyChanges.bat", fileName.c_str(), entryName.c_str(), typeName.c_str() ) ) )
        {
            m_wndStatusBar.SetWindowText( "Asset manager was not able to Xenon single convert" );
        }

        return;
    }

    if ( !entryName.length() )
    {
        msg = "No asset selected";
    }
    else if ( !typeName.length() )
    {
        msg = "Invalid asset type";
    }
    else
    {
        msg = "Invalid GDT loaded";
    }

    m_wndStatusBar.SetWindowText( msg.c_str() );
    MessageBox( msg.c_str(), "Error", MB_OK );
}


/* 0x0040ca30, original name unknown */
void CMainFrame::OnXenonConvertAll( void )
{
    SaveChanges( true );

    if ( !RunCommand( "xenonMyChanges.bat" ) )
    {
        m_wndStatusBar.SetWindowText( "Asset manager was not able to Xenon all convert" );
    }
}


/* 0x0040ca70 */
int CMainFrame::OnCreate( LPCREATESTRUCT lpCreateStruct )
{
    std::vector< mruFile_t >::iterator iter;     /* unused, element type unknown */

    if ( CFrameWnd::OnCreate( lpCreateStruct ) == -1 )
    {
        return -1;
    }

    if ( !m_wndView.Create( NULL, NULL, AFX_WS_DEFAULT_VIEW, CRect( 0, 0, 0, 0 ), this, AFX_IDW_PANE_FIRST, NULL ) )
    {
        return -1;
    }

    if ( !m_wndToolBar.CreateEx( this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC )
         || !m_wndToolBar.LoadToolBar( IDR_MAINFRAME ) )
    {
        return -1;
    }

    if ( !m_wndStatusBar.Create( this ) || !m_wndStatusBar.SetIndicators( indicators, sizeof( indicators ) / sizeof( UINT ) ) )
    {
        return -1;
    }

    m_wndToolBar.EnableDocking( CBRS_ALIGN_ANY );
    EnableDocking( CBRS_ALIGN_ANY );
    DockControlBar( &m_wndToolBar );

    m_wndView.EnableToolTips( TRUE );
    g_tooltipCtrl.Create( &m_wndView, TTS_ALWAYSTIP );
    g_tooltipCtrl.Activate( TRUE );

    SetBaseDir( AfxGetApp()->m_pszHelpFilePath, 1 );
    NewGuiContext();
    LoadRecentFiles();

    return 0;
}


/* 0x0040cbe0 */
void CMainFrame::OnFileNew( void )
{
    std::vector< mruFile_t >::iterator iter;     /* unused, element type unknown */

    if ( CanLoseChanges() )
    {
        mru.isOpen = false;
        NewGuiContext();
    }
}


/* 0x0040a910, original name unknown */
void SetFrameTypeName( std::string name )
{
    mru.entryType = name;

    if ( mru.isOpen )
    {
        mru.list[0].entryType = name;
        SaveRecentFiles();
    }
}


/* 0x0040a980, original name unknown */
std::string FixSlashes( std::string path )
{
    std::string result;
    int         len;
    int         i;

    len = path.length();

    for ( i = 0; i < len; i++ )
    {
        char c = path.c_str()[i];

        if ( c == '/' )
        {
            c = '\\';
        }

        result += c;
    }

    return result;
}


/* 0x0040aa60, original name unknown */
void CMainFrame::OnUpdateRecentFile( CCmdUI *pCmdUI )
{
    pCmdUI->Enable( TRUE );
}


/* 0x0040aa70 */
void CMainFrame::OnClose( void )
{
    if ( CanLoseChanges() )
    {
        CFrameWnd::OnClose();
    }
}


/* 0x0040aac0, original name unknown */
void CMainFrame::SaveChanges( bool needName )
{
    std::string msg;

    if ( needName && currentGuiContext->m_name.length() <= 0 )
    {
        return;
    }

    if ( !currentGuiContext->m_archive->m_modified )
    {
        return;
    }

    if ( CanWriteFile( currentGuiContext->m_name ) )
    {
        SaveGuiContext( currentGuiContext->m_name );
    }
    else
    {
        msg = "The GDT file is read only.  The change can not be converted";
        m_wndStatusBar.SetWindowText( msg.c_str() );
        MessageBox( msg.c_str(), "Warning", MB_OK );
    }

}
