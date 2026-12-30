#ifndef CONVERTER
#include <afxwin.h>
#endif
#include <stdio.h>
#ifndef CONVERTER
#include <string.h>
#endif

#include "ValueMap.h"
#ifndef CONVERTER
#include "Component.h"
#include "Type.h"
#include "ValueData.h"
#include "parser.h"
#include "resdef.h"
#endif
#include "utils.h"
#include "q_import.h"
#include "assertive.h"

#ifndef CONVERTER
#define ENTRYNAME_LENGTH    0x400

// original names unknown
#define IDD_ENTRYNAME       134
#define IDC_ENTRYNAME       1015

extern std::map< std::string, std::map< std::string, std::string > > g_gdfs;

// original names unknown
static char        s_entryName[ENTRYNAME_LENGTH];
static const char *s_entryTitle = NULL;

#endif

std::string ValueMap::toScript( int indent )
{
    std::string  script;
    Variable    *var;

    script += "\n" + MakeTabs( indent ) + "{\n";

    for ( var = m_list.m_head.m_next; var != &m_list.m_head; var = var->m_next )
    {
        script += var->toScript( indent + 1 );
    }

    script += MakeTabs( indent ) + "}\n";

    return script;
}


bool ValueMap::fromScript( char **text )
{
    std::string  token;
    Variable    *var;

    token = COM_Parse( text );

    if ( token != "{" )
    {
        return false;
    }

    while ( 1 )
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

        if ( m_list.GetVariable( token ) )
        {
            printf( "duplicate entry '%s'\n", token.c_str() );
            return false;
        }

        var = CreateEntry( token );

        if ( !var )
        {
            return false;
        }

        if ( !var->fromScript( text ) )
        {
            return false;
        }
    }

    token = COM_Parse( text );

    if ( token != "}" )
    {
        return false;
    }

    Updated();

    return true;
}


ValueMap::ValueMap( Variable *variable, Type *valueType ) : Value( variable )
{
    m_valueType    = valueType;
    m_list.m_owner = this;
}


#ifndef CONVERTER
// original name unknown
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


#endif
void ValueMap::ProcessEvent( Command *command, Variable *variable )
{
    if ( command->name == "newentry" )
    {
        std::string key;

#line 159
        assert( command->params.size() == 1 );

        key = command->params[0]->m_value->CastString();

        if ( !m_list.GetVariable( key ) )
        {
            CreateEntry( key );
            Updated();
        }
#ifndef CONVERTER
        return;
    }

    if ( command->name == "newentry2" )
    {
        std::string                                   key;
        std::string                                   type;
        std::map< std::string, DefFile * >::iterator  def;
        Variable                                     *selVar;
        Variable                                     *dataVar;

        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->CastString();
        def  = g_defByName.find( type );

        if ( def == g_defByName.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->CastString();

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

        if ( m_list.GetVariable( key ) )
        {
            MessageBox( NULL, va( "'%s' already exists", key.c_str() ), "warning", MB_OK );
            return;
        }

        dataVar = CreateEntry( key );

#line 213
        assert( dataVar->m_type->CastTypeData() );

        ( (ValueData *)dataVar->m_value )->setFilename( def->second->fileName );

        selVar->m_value->fromString( key );
        Updated();
        return;
    }

    if ( command->name == "deleteEntry" )
    {
        std::string                                   key;
        std::string                                   newKey;
        std::string                                   type;
        std::map< std::string, DefFile * >::iterator  def;
        Variable                                     *selVar;
        Variable                                     *dataVar;
        Variable                                     *neighbor;

#line 231
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->CastString();
        def  = g_defByName.find( type );

        if ( def == g_defByName.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->CastString();

        if ( key == "" )
        {
            MessageBox( NULL, va( "No entry selected" ), "warning", MB_OK );
            return;
        }

        dataVar = m_list.GetVariable( key );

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

        neighbor = m_list.GetNextVariable( key );
        m_list.RemoveVariable( key );

        if ( neighbor )
        {
            selVar->m_value->fromString( neighbor->m_name );
        }

        Updated();
        return;
    }

    if ( command->name == "renameEntry" )
    {
        std::string                                   key;
        std::string                                   newKey;
        std::string                                   type;
        std::map< std::string, DefFile * >::iterator  def;
        Variable                                     *selVar;

#line 281
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->CastString();
        def  = g_defByName.find( type );

        if ( def == g_defByName.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->CastString();

        if ( key == "" || !m_list.GetVariable( key ) )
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

                if ( m_list.GetVariable( newKey ) )
                {
                    MessageBox( NULL, va( "'%s' already exists", newKey.c_str() ), "warning", MB_OK );
                    return;
                }

                m_list.RenameVariable( key, newKey );

                selVar->m_value->fromString( newKey );
                Updated();
                return;
            }
        }
        return;
    }

    if ( command->name == "copyEntry" )
    {
        std::string                                   key;
        std::string                                   newKey;
        std::string                                   type;
        std::map< std::string, DefFile * >::iterator  def;
        Variable                                     *selVar;
        Variable                                     *dataVar;

#line 335
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->CastString();
        def  = g_defByName.find( type );

        if ( def == g_defByName.end() )
        {
            MessageBox( NULL, va( "No type selected" ), "warning", MB_OK );
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->CastString();

        if ( key == "" || !m_list.GetVariable( key ) )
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

        if ( m_list.GetVariable( newKey ) )
        {
            MessageBox( NULL, va( "'%s' already exists", newKey.c_str() ), "warning", MB_OK );
            return;
        }

        dataVar = CreateEntry( newKey );

#line 374
        assert( dataVar->m_type->CastTypeData() );

        m_list.DuplicateVariable( key, newKey );

        selVar->m_value->fromString( newKey );
        Updated();
        return;
    }

    if ( command->name == "findEntry" )
    {
        std::string                                                              unused;
        std::string                                                              unused2;
        std::string                                                              type;
        std::string                                                              fileName;
        std::string                                                              key;
        std::map< std::string, std::map< std::string, std::string > >::iterator  gdf;
        std::map< std::string, std::string >::iterator                           entry;
        Variable                                                                *selVar;

#line 395
        assert( command->params.size() == 2 );

        type = command->params[1]->m_value->CastString();
        gdf  = g_gdfs.find( type + ".gdf" );

        if ( gdf == g_gdfs.end() )
        {
            return;
        }

        selVar = command->params[0];
        key    = selVar->m_value->CastString();
        entry  = gdf->second.find( key );

        if ( entry == gdf->second.end() )
        {
            return;
        }

        fileName = MakeRelativePath( g_basedir, entry->second );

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
#endif
        return;
    }

    Value::ProcessEvent( command, variable );
}


void ValueMap::fromString( std::string value )
{
#line 430
    assertmsg( false, "ValueMap::fromString called" );
}


void ValueMap::Clear( void )
{
    m_list.Clear();
}


void ValueMap::InitValues( Variable *variable )
{
    m_list.InitValues( variable );
}


Variable *ValueMap::CreateEntry( std::string name )
{
    return m_list.CreateVariable( name, m_valueType );
}


ValueMap::~ValueMap()
{
    Clear();
}
