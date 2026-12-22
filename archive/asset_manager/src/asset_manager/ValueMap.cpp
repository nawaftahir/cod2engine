/* Original: e:\trees\asset_manager\asset_manager\ValueMap.cpp */

#include <afxwin.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"
#include "q_import.h"
#include "assertive.h"

#define ENTRYNAME_LENGTH    0x400

/* Resource ids, original names unknown. */
#define IDD_ENTRYNAME       134
#define IDC_ENTRYNAME       1015

typedef std::map< std::string, std::string >    stringMap_t;
typedef std::map< std::string, stringMap_t >    gdfMap_t;

extern CScrollView *g_mainWnd;          /* 0x0044e1ec */
extern gdfMap_t     g_gdfs;       /* 0x0044f2ac */
extern ValueMap    *g_defFileMap;       /* 0x00462564 */
extern defFileMap_t g_dataFiles;         /* 0x00465578 */

static char        s_entryName[ENTRYNAME_LENGTH];   /* 0x00465608 */
static const char *s_entryTitle = NULL;                    /* 0x00465a08 */


/* 0x00429d60 */
std::string ValueMap::toScript( int indent )
{
    std::string  script;
    Variable    *var;

    script += "\n" + Indent( indent ) + "{\n";

    for ( var = m_scope.m_head.m_next; var != &m_scope.m_head; var = var->m_next )
    {
        script += var->toScript( indent + 1 );
    }

    script += Indent( indent ) + "}\n";

    return script;
}


/* 0x00429f30 */
bool ValueMap::fromScript( char **text )
{
    std::string  token;
    Variable    *var;

    token = COM_Parse( text );

    if ( token != "{" )
    {
        return false;
    }

    for ( ;; )
    {
        token = COM_Parse( text );

        if ( !*text )
        {
            break;
        }

        if ( token == "}" )
        {
            COM_RestoreParseSession( text );
            break;
        }

        if ( m_scope.GetVariable( token ) )
        {
            printf( "duplicate entry '%s'\n", token.c_str() );
            return false;
        }

        var = AddEntry( token );

        if ( !var || !var->fromScript( text ) )
        {
            return false;
        }
    }

    token = COM_Parse( text );

    if ( token != "}" )
    {
        return false;
    }

    SetModified();

    return true;
}


/* 0x00429a50 */
ValueMap::ValueMap( Variable *variable, Type *valueType ) : Value( variable )
{
    m_valueType     = valueType;
    m_scope.m_owner = this;
}


/* 0x00429ab0, original name unknown */
static INT_PTR CALLBACK EntryNameProc( HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam )
{
    char message[260];
    HWND edit;
    int  length;

    switch ( msg )
    {
        case WM_INITDIALOG:
            SetWindowText( hwnd, s_entryTitle );
            edit = GetDlgItem( hwnd, IDC_ENTRYNAME );
            SetWindowText( edit, s_entryName );
            SetFocus( edit );
            return FALSE;

        case WM_COMMAND:
            switch ( LOWORD( wParam ) )
            {
                case IDOK:
                    GetWindowText( GetDlgItem( hwnd, IDC_ENTRYNAME ), s_entryName, ENTRYNAME_LENGTH - 1 );

                    length = strlen( s_entryName );

                    if ( !length )
                    {
                        sprintf( message, "Current entry name has zero characters." );
                        MessageBox( hwnd, message, "Error", MB_OK );
                        return TRUE;
                    }

                    EndDialog( hwnd, 1 );
                    return TRUE;

                case IDCANCEL:
                    EndDialog( hwnd, 0 );
                    return TRUE;
            }
            break;
    }

    return FALSE;
}


/* 0x00429c10 */
void ValueMap::fromString( std::string value )
{
#line 430
    assertmsg( false, "ValueMap::fromString called" );
}


/* 0x00429c60, original name unknown */
void ValueMap::Clear( void )
{
    m_scope.Clear();
}


/* 0x00429c70 */
void ValueMap::Finalize( Variable *variable )
{
    m_scope.Finalize( variable );
}


/* 0x00429c80 */
Variable *ValueMap::AddEntry( std::string name )
{
    return m_scope.CreateVariable( name, m_valueType );
}


/* 0x00429cf0 */
ValueMap::~ValueMap()
{
    m_scope.Clear();
}


/* 0x0042a1f0, original name unknown */
void ValueMap::HandleEvent( Command *command, Variable *variable )
{
    if ( command->name == "newentry" )
    {
        std::string key;

#line 159
        assert( command->params.size() == 1 );

        key = command->params[0]->m_value->toString();

        if ( !m_scope.GetVariable( key ) )
        {
            AddEntry( key );
            SetModified();
        }
        return;
    }
    if ( command->name == "newentry2" )
    {
        std::string            key;
        std::string            type;
        defFileMap_t::iterator def;
        Variable              *selVar;
        Variable              *dataVar;

#line 180
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->toString();
        def  = g_dataFiles.find( type );

        if ( def == g_dataFiles.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->toString();

#line 193
        assert( key.length() < ENTRYNAME_LENGTH );

        strcpy( s_entryName, key.c_str() );
        s_entryTitle = "New Entry";

        if ( !DialogBoxParam( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDD_ENTRYNAME ), g_mainWnd->m_hWnd, EntryNameProc, 0 ) )
        {
            return;
        }

        key = s_entryName;

        if ( key == "" )
        {
            MessageBox( NULL, va( "Empty string not allowed" ), "warning", MB_OK );
            return;
        }

        if ( m_scope.GetVariable( key ) )
        {
            MessageBox( NULL, va( "'%s' already exists", key.c_str() ), "warning", MB_OK );
            return;
        }

        dataVar = AddEntry( key );

#line 213
        assert( dataVar->m_type->CastTypeData() );

        ( (ValueData *)dataVar->m_value )->setFilename( def->second->fileName );

        selVar->m_value->fromString( key );
        SetModified();
        return;
    }
    if ( command->name == "deleteEntry" )
    {
        std::string            key;
        std::string            newKey;
        std::string            type;
        defFileMap_t::iterator def;
        Variable              *selVar;
        Variable              *dataVar;
        Variable              *neighbor;

#line 231
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->toString();
        def  = g_dataFiles.find( type );

        if ( def == g_dataFiles.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->toString();

        if ( key == "" )
            {
                MessageBox( NULL, va( "No entry selected" ), "warning", MB_OK );
                return;
            }

            dataVar = m_scope.GetVariable( key );

            if ( !dataVar )
            {
                MessageBox( NULL, va( "No entry selected" ), "warning", MB_OK );
                return;
            }

        if ( MessageBox( NULL, va( "Are you sure you want to delete the entry '%s'?", key.c_str() ), va( "Confirm delete of '%s'", key.c_str() ), MB_YESNO ) != IDYES )
        {
            return;
        }

#line 260
        assert( dataVar->m_type->CastTypeData() );

        neighbor = m_scope.GetNeighbor( key );
        m_scope.RemoveVariable( key );

        if ( neighbor )
        {
            selVar->m_value->fromString( neighbor->m_name );
        }

        SetModified();
        return;
    }
    if ( command->name == "renameEntry" )
    {
        std::string            key;
        std::string            newKey;
        std::string            type;
        defFileMap_t::iterator def;
        Variable              *selVar;

#line 281
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->toString();
        def  = g_dataFiles.find( type );

        if ( def == g_dataFiles.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->toString();

        if ( key == "" || !m_scope.GetVariable( key ) )
        {
            MessageBox( NULL, va( "No entry selected" ), "warning", MB_OK );
        }
        else
        {
#line 300
            assert( key.length() < ENTRYNAME_LENGTH );

            strcpy( s_entryName, key.c_str() );
            s_entryTitle = "Rename Entry";

            if ( DialogBoxParam( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDD_ENTRYNAME ), g_mainWnd->m_hWnd, EntryNameProc, 0 ) )
            {
                newKey = s_entryName;

                if ( newKey == "" )
                {
                    MessageBox( NULL, va( "Empty string not allowed" ), "warning", MB_OK );
                    return;
                }

                if ( m_scope.GetVariable( newKey ) )
                {
                    MessageBox( NULL, va( "'%s' already exists", newKey.c_str() ), "warning", MB_OK );
                    return;
                }

                m_scope.RenameVariable( key, newKey );

                selVar->m_value->fromString( newKey );
                SetModified();
                return;
            }

        }
        return;
    }
    if ( command->name == "copyEntry" )
    {
        std::string            key;
        std::string            newKey;
        std::string            type;
        defFileMap_t::iterator def;
        Variable              *selVar;
        Variable              *dataVar;

#line 335
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->toString();
        def  = g_dataFiles.find( type );

        if ( def == g_dataFiles.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->toString();

        if ( key == "" || !m_scope.GetVariable( key ) )
        {
            MessageBox( NULL, va( "No entry selected" ), "warning", MB_OK );
            return;
        }

#line 354
        assert( key.length() < ENTRYNAME_LENGTH );

        strcpy( s_entryName, key.c_str() );
        s_entryTitle = "Copy Entry";

        if ( !DialogBoxParam( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDD_ENTRYNAME ), g_mainWnd->m_hWnd, EntryNameProc, 0 ) )
        {
            return;
        }

        newKey = s_entryName;

        if ( newKey == "" )
        {
            MessageBox( NULL, va( "Empty string not allowed" ), "warning", MB_OK );
            return;
        }

        if ( m_scope.GetVariable( newKey ) )
        {
            MessageBox( NULL, va( "'%s' already exists", newKey.c_str() ), "warning", MB_OK );
            return;
        }

        dataVar = AddEntry( newKey );

#line 374
        assert( dataVar->m_type->CastTypeData() );

        m_scope.CopyVariable( key, newKey );

        selVar->m_value->fromString( newKey );
        SetModified();
        return;
    }
    if ( command->name == "findEntry" )
    {
        std::string            unused;
        std::string            unused2;
        std::string            type;
        std::string            fileName;
        std::string            key;
        gdfMap_t::iterator     gdf;
        stringMap_t::iterator  entry;
        Variable              *selVar;

#line 395
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->toString();
        gdf  = g_gdfs.find( type + ".gdf" );

        if ( gdf == g_gdfs.end() )
        {
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->toString();
        entry  = gdf->second.find( key );

        if ( entry == gdf->second.end() )
        {
            return;
        }

        fileName = MakeRelativePath( g_sourceDir, entry->second );

        if ( fileName == "" )
        {
            return;
        }

        g_openFileName  = fileName;
        g_newEntryName = key;
        g_openEntryType = type;
        return;
    }
    if ( command->name == "deffile" )
    {
        g_defFileMap = this;
        return;
    }
    Value::HandleEvent( command, variable );
}
