/* Original: e:\trees\asset_manager\asset_manager\resdef.cpp (name from .\resdef.cpp) */

#include "Component.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "resdef.h"
#include "utils.h"
#include "q_import.h"
#include "assertive.h"
#include "Button.h"
#include "CheckBox.h"
#include "ColorPicker.h"
#include "DataView.h"
#include "Edit.h"
#include "FileEdit.h"
#include "FloatEdit.h"
#include "HVContainer.h"
#include "ListBox.h"
#include "MultiFileEdit.h"
#include "ScrollBox.h"
#include "SimpleListBox.h"
#include "SpinEdit.h"

#define COMPINFOLIST_SIZE   0x400

/* A component and the events of its node, set up after the whole dialog exists. */
struct componentInfo_t
{
    Component     *component;
    parseVal_t     events;
    VariableScope *scope;
};

void SetFrameTypeName( std::string name );      /* 0x0040a910, MainFrm.cpp, original name unknown */

static componentInfo_t  componentInfoList[COMPINFOLIST_SIZE];   /* 0x0045f560 */
static int              componentInfoListSize = 0;  /* 0x00462560 */
ValueMap               *g_defFileMap = NULL;        /* 0x00462564 */
GuiContext             *currentGuiContext = NULL;   /* 0x00462568 */
eventTable_t           *g_eventTable = NULL;        /* 0x0046256c, original name unknown */

extern std::string g_missingName;           /* 0x00465a5c, set by GetVariable */
extern Variable   *archiveData;           /* 0x00465a58 */

/* MainFrm.cpp, original names unknown */
void AddRecentFile( std::string name );         /* 0x0040b010 */
void SetSavedFile( std::string name );          /* 0x0040b090 */
void UpdateFileStatus( void );                  /* 0x0040c240 */

static Component **CreateComponentList( parseVal_t val );
static void FreeComponentList( Component **components );
static void        SetComponentVariables( Component *component, parseVal_t val, VariableScope *scope );
static bool CheckPath( std::string fileName );
static Component *CreateComponent( parseVal_t val );


/* 0x00420320, original name unknown */
std::string GetDefFileName( std::string name )
{
    defFileMap_t::iterator iter;

    iter = g_dataFiles.find( name );

    return iter != g_dataFiles.end() ? iter->second->fileName : "";
}


/* 0x00420870, original name unknown. Lists the types, the most used first. */
static void ListTypes( ValueMap *map )
{
    std::string                            name;
    std::map< std::string, int >           counts;
    std::map< std::string, int >::iterator count;
    defFileMap_t::iterator                 iter;
    Variable                              *variable;
    VariableScope                         *scope;
    int                                    last;
    int                                    best;

    for ( iter = g_dataFiles.begin(); iter != g_dataFiles.end(); iter++ )
    {
        counts[iter->second->name] = 0;
    }

    if ( currentGuiContext )
    {
        scope = &( (ValueMap *)currentGuiContext->m_archive->m_value )->m_scope;

        for ( variable = scope->m_head.m_next; variable != &scope->m_head; variable = variable->m_next )
        {
            name = ( (ValueData *)variable->m_value )->m_typeName;
            counts[name]++;
        }
    }

    last = 0;

    while ( counts.size() )
    {
        best = -1;

        for ( count = counts.begin(); count != counts.end(); count++ )
        {
            if ( count->second > best )
            {
                name = count->first;
                best = count->second;
            }
        }

        if ( last && !best )
        {
            map->AddEntry( "------------------------------------------------" );
        }

        last = best;
        map->AddEntry( name );
        counts.erase( name );
    }

    map->SetModified();
}


/* Tells the main frame when the entry type changes. Class name unknown. */
class TypeNameListener : public VariableListener
{
public:
    virtual void OnChange( Variable *variable )
    {
        SetFrameTypeName( variable->m_value->toString() );
    }
};

static TypeNameListener g_typeNameListener;     /* 0x004451c8 */


/* 0x00420b50, original name unknown */
void SetGuiContext( GuiContext *context )
{
    Variable *variable;

    if ( currentGuiContext )
    {
        currentGuiContext->m_view->ClearHead();

        if ( currentGuiContext->m_view )
        {
            delete currentGuiContext->m_view;
        }

        if ( currentGuiContext->m_data )
        {
            delete currentGuiContext->m_data;
        }

        delete currentGuiContext;
    }

    currentGuiContext = context;

    if ( context )
    {
        context->m_view->SetHead();

        variable = context->m_data->GetSpace()->GetVariable( "current_typename" );

        if ( variable )
        {
            variable->AddListener( &g_typeNameListener );
        }
    }

    if ( g_defFileMap )
    {
        ListTypes( g_defFileMap );
        g_defFileMap = NULL;
    }

    g_newEntryName = "";
    g_openEntryType = "";
}


/* 0x0041f110, original name unknown */
static GuiContext *CreateGuiContext( std::string name )
{
    GuiContext *context;
    Variable   *dataVar;

    g_defFileMap      = NULL;
    archiveData = NULL;

    context         = new GuiContext;
    context->m_name = name;

    dataVar = ( new TypeData )->CreateVariable();
    ( (ValueData *)dataVar->m_value )->setFilename( "template.idf" );

#line 128
    assert( dataVar->m_value->m_parent->m_type->CastTypeData() );
    context->m_data = (ValueData *)dataVar->m_value;

    context->m_view = new DataView;
    context->m_view->SetValue( dataVar );

#line 134
    assert( !archiveData || archiveData->m_type->CastTypeMap() );
    context->m_archive = archiveData;

    return context;
}


/* 0x0041f2c0, original name unknown */
void SaveGuiContext( std::string name )
{
    std::string text;
    std::string path;
    char        message[1024];
    FILE       *fp;

    if ( !currentGuiContext->m_archive )
    {
        return;
    }

    text = currentGuiContext->m_archive->m_value->toScript( 0 );
    Component::UpdateLayout();

    path = g_sourceDir + name;

    if ( !CheckPath( path ) )
    {
        return;
    }

    fp = fopen( path.c_str(), "wb" );

    if ( !fp )
    {
        sprintf( message, "Unable to open file '%s'.\nIt may be in use or read only.", name.c_str() );
        MessageBox( g_mainWnd->m_hWnd, message, "warning", MB_OK );
        return;
    }

    fprintf( fp, "%s", text.c_str() );
    fclose( fp );

    currentGuiContext->m_archive->m_modified = false;
    SetSavedFile( name );
    UpdateFileStatus();
    AfxGetMainWnd()->SetWindowText( path.c_str() );
    AddGdfEntries( path, &( (ValueMap *)currentGuiContext->m_archive->m_value )->m_scope );
}


/* 0x0041dae0 */
GuiContext::~GuiContext()
{
}


/* 0x0041daf0 */
GuiContext::GuiContext()
{
}


/* 0x0041db00, original name unknown */
static bool CheckPath( std::string fileName )
{
    const char *text;
    int         length;
    int         i;

    if ( MakeRelativePath( g_sourceBaseDir, fileName ) != "" )
    {
        MessageBox( NULL, va( "Attempting to open file in subdirectory of %s", "assetsrccache" ), "warning", MB_OK );
        return false;
    }

    if ( MakeRelativePath( g_tgtBaseDir, fileName ) != "" )
    {
        MessageBox( NULL, va( "Attempting to open file in subdirectory of %s", "assettgtcache" ), "warning", MB_OK );
        return false;
    }

    length = (int)fileName.length();
    text   = fileName.c_str();

    for ( i = 1; i < length; i++ )
    {
        if ( !strnicmp( text + i, "cvs", 3 )
            && ( text[i - 1] == '\\' || text[i - 1] == '/' || text[i - 1] <= ' ' )
            && ( text[i + 3] == '\\' || text[i + 3] == '/' || text[i + 3] <= ' ' ) )
        {
            MessageBox( NULL, "Attempting to open file in a cvs directory", "warning", MB_OK );
            return false;
        }
    }

    return true;
}


/* 0x0041dcf0, original name unknown */
static void SetListVariables( Component **components, parseVal_t val, VariableScope *scope )
{
    parseListItem_t *item;
    int              i;

    i = 0;

    for ( item = val.list->head->next; item; item = item->next )
    {
        val = item->value;

        if ( val.node[0].type )
        {
            SetComponentVariables( components[i], val, scope );
            i++;
        }
    }

    components[i] = NULL;
}


/* 0x0041dd30, original name unknown */
static void FreeComponentList( Component **components )
{
    free( components );
}


/* 0x0041dd40, original name unknown */
static void SetScrollBoxVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeEnum() )
    {
        MessageBox( NULL, va( "scrollbox variable '%s' is not an enum", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041dd90, original name unknown */
static void SetSimpleListBoxVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeEnum() )
    {
        MessageBox( NULL, va( "simplelistbox variable '%s' is not an enum", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041dde0, original name unknown */
static void SetEditVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeString() )
    {
        MessageBox( NULL, va( "edit variable '%s' is not a string", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041de30, original name unknown */
static void SetSpinEditVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeInteger() )
    {
        MessageBox( NULL, va( "spinedit variable '%s' is not an int", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041de80, original name unknown */
static void SetFloatEditVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeFloat() )
    {
        MessageBox( NULL, va( "floatedit variable '%s' is not a float", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041ded0, original name unknown */
static void SetFileEditVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeString() )
    {
        MessageBox( NULL, va( "fileedit variable '%s' is not a string", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041df20, original name unknown */
static void SetMultiFileEditVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeString() )
    {
        MessageBox( NULL, va( "multifileedit variable '%s' is not a string", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041df70, original name unknown */
static void SetCheckBoxVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeInteger() )
    {
        MessageBox( NULL, va( "checkbox variable '%s' is not an int", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041dfc0, original name unknown */
static void SetColorPickerVariable( Variable *variable, ValueComponent *component )
{
    if ( !variable->m_type->CastTypeColor() )
    {
        MessageBox( NULL, va( "colorpicker variable '%s' is not a color", variable->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    component->SetValue( variable );
}


/* 0x0041e010, original name unknown */
static void SetListBoxVariables( ListBox *listBox, parseVal_t mapVal, parseVal_t selVal, VariableScope *scope )
{
    Variable *map;
    Variable *sel;

    map = GetVariable( mapVal, scope );

    if ( !map )
    {
        MessageBox( NULL, va( "Bad variable name '%s'", g_missingName.c_str() ), "warning", MB_OK );
        return;
    }

    if ( !map->m_type->CastTypeMap() )
    {
        MessageBox( NULL, va( "listbox variable '%s' is not a map", map->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    sel = GetVariable( selVal, scope );

    if ( !sel )
    {
        MessageBox( NULL, va( "Bad variable name '%s'", g_missingName.c_str() ), "warning", MB_OK );
        return;
    }

    if ( !sel->m_type->CastTypeString() )
    {
        MessageBox( NULL, va( "listbox variable '%s' is not a string", sel->m_name.c_str() ), "warning", MB_OK );
        return;
    }

    listBox->SetVariables( map, sel );
}


/* 0x0041f550, original name unknown */
static Component **CreateComponentList( parseVal_t val )
{
    parseVal_t       node;
    parseListItem_t *item;
    Component      **components;
    int              count;

    count = 0;

    for ( item = val.list->head->next; item; item = item->next )
    {
        node = item->value;

        if ( node.node[0].type )
        {
            count++;
        }
    }

    components = (Component **)malloc( ( count + 1 ) * sizeof( components[0] ) );
    count      = 0;

    for ( item = val.list->head->next; item; item = item->next )
    {
        node = item->value;

        if ( node.node[0].type )
        {
            components[count] = CreateComponent( node );
            count++;
        }
    }

    components[count] = NULL;

    return components;
}


/* 0x0041e0e0, original name unknown */
static Component *CreateContainer( parseVal_t val, bool horizontal )
{
    Component **components;
    Component  *container;

    components = CreateComponentList( val );
    container  = new HVContainer( components, horizontal );
    FreeComponentList( components );

    return container;
}


/* 0x0041e150, original name unknown */
static void SetContainerVariables( VariableScope *scope, HVContainer *container, parseVal_t val )
{
    SetListVariables( container->m_children, val, scope );
}


/* 0x0041e170, original name unknown */
static void SetDataViewVariable( Variable *variable, ValueComponent *component )
{
#line 517
    assert( variable->m_type->CastTypeData() );

    component->SetValue( variable );
}


/* 0x0041e1c0, original name unknown */
static Component *CreateComponent( parseVal_t val )
{
    switch ( val.node[0].type )
    {
    case ENUM_hcontainer:
        return CreateContainer( val.node[1], true );

    case ENUM_vcontainer:
        return CreateContainer( val.node[1], false );

    case ENUM_scrollbox:
        return new ScrollBox;

    case ENUM_simplelistbox:
        return new SimpleListBox;

    case ENUM_edit:
        return new Edit( false );

    case ENUM_multiedit:
        return new Edit( true );

    case ENUM_checkbox:
        return new CheckBox;

    case ENUM_colorpicker:
        return new ColorPicker;

    case ENUM_spinedit:
        return new SpinEdit( val.node[2].integer, val.node[3].integer );

    case ENUM_floatedit:
        return new FloatEdit( GetFloat( val.node[2] ), GetFloat( val.node[3] ) );

    case ENUM_fileedit:
        return new FileEdit;

    case ENUM_multifileedit:
        return new MultiFileEdit;

    case ENUM_listbox:
        return new ListBox;

    case ENUM_button:
        return new Button( val.node[1].string, val.node[2].string );

    case ENUM_dataview:
        return new DataView;

    case ENUM_variable_exec:
        return CreateComponent( val.node[1] );
    }

    return NULL;
}


/* 0x0041e620, original name unknown */
static void SetComponentVariables( Component *component, parseVal_t val, VariableScope *scope )
{
    Variable *variable;

    switch ( val.node[0].type )
    {
    case ENUM_hcontainer:
    case ENUM_vcontainer:
        SetContainerVariables( scope, static_cast< HVContainer * >( component ), val.node[1] );
        return;

    case ENUM_listbox:
        SetListBoxVariables( static_cast< ListBox * >( component ), val.node[1], val.node[2], scope );
        return;

    case ENUM_button:
        return;

    case ENUM_variable_exec:
        SetComponentVariables( component, val.node[1], scope );

#line 612
        assert( componentInfoListSize < COMPINFOLIST_SIZE );

        componentInfoList[componentInfoListSize].component = component;
        componentInfoList[componentInfoListSize].events    = val.node[2];
        componentInfoList[componentInfoListSize].scope     = scope;
        componentInfoListSize++;
        return;
    }

    variable = GetVariable( val.node[1], scope );

    if ( !variable )
    {
        MessageBox( NULL, va( "Bad variable name '%s'", g_missingName.c_str() ), "warning", MB_OK );
        return;
    }

    if ( variable->m_type->CastTypeVoid() )
    {
        return;
    }

    switch ( val.node[0].type )
    {
    case ENUM_scrollbox:
        SetScrollBoxVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_simplelistbox:
        SetSimpleListBoxVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_edit:
    case ENUM_multiedit:
        SetEditVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_checkbox:
        SetCheckBoxVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_colorpicker:
        SetColorPickerVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_spinedit:
        SetSpinEditVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_floatedit:
        SetFloatEditVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_fileedit:
        SetFileEditVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_multifileedit:
        SetMultiFileEditVariable( variable, static_cast< ValueComponent * >( component ) );
        break;

    case ENUM_dataview:
        SetDataViewVariable( variable, static_cast< ValueComponent * >( component ) );
        break;
    }
}


/* 0x0041e8a0, original name unknown */
void SetDataVariables( ListBox *listBox, parseVal_t iterExpr, parseVal_t iterVar, VariableScope *scope )
{
    if ( listBox->m_iterExpr )
    {
        listBox->m_iterExpr->RemoveListener( listBox );
    }

    if ( listBox->m_iterVar )
    {
        listBox->m_iterVar->Release();
    }

    listBox->m_iterExpr = GetVariable( iterExpr, scope );
    listBox->m_iterVar  = GetVariable( iterVar, scope );
    listBox->m_iterExpr->AddListener( listBox );
}


/* 0x0041f5c0, original name unknown */
Component *CreateDataComponent( ValueData *data )
{
    parseVal_t *parseData;

    parseData = GetParseData( data->GetFileName() );

    if ( !parseData )
    {
        return NULL;
    }

    return CreateComponentList( parseData->node[2] )[0];
}


/* 0x0041e8f0, original name unknown */
void SetDataComponent( Component *component, ValueData *data )
{
    parseVal_t *parseData;
    int         first;
    int         i;

    parseData = GetParseData( data->GetFileName() );

#line 709
    assert( parseData );

    first = componentInfoListSize;

    SetComponentVariables( component, parseData->node[2].list->head->next->value, data->m_list );

    for ( i = first; i < componentInfoListSize; i++ )
    {
        EmitInfoList( componentInfoList[i].component, componentInfoList[i].events, componentInfoList[i].scope );
    }

    componentInfoListSize = first;
}


/* 0x0041e9c0, original name unknown */
int __stdcall ListBoxSelectString( HWND hwnd, const char *text )
{
    int id;

    id = ::GetDlgCtrlID( hwnd );

    if ( id >= IDC_LISTBOX_START && id <= IDC_LISTBOX_END )
    {
        if ( ::SendMessage( hwnd, LB_SELECTSTRING, 0, (LPARAM)text ) != LB_ERR )
        {
            ListBox::SelChanged( id - IDC_LISTBOX_START );
            return 0;
        }
    }

    return 1;
}


/* 0x0041ea20, original name unknown */
void GetNewEntryName( std::string &name )
{
    char text[1024];

    memset( text, 0, sizeof( text ) );
    Edit::GetText( "name", text, sizeof( text ) );
    name = text;
}


/* 0x0041ea80, original name unknown */
void GetGuiFileName( std::string &name )
{
#line 772
    assert( currentGuiContext );

    name = currentGuiContext->m_name;
}


/* 0x0041eaf0, original name unknown */
void GetCurrentTypeName( std::string &name )
{
    VariableSpace *space;
    Variable      *variable;

#line 783
    assert( currentGuiContext );
    assert( currentGuiContext->m_data );

    name.clear();

    space = currentGuiContext->m_data->GetSpace();

    if ( space )
    {
        variable = space->GetVariable( "current_typename" );

        if ( variable && variable->m_value )
        {
            name = variable->m_value->toString();
        }
    }
}


/* 0x00420c60, original name unknown */
void OpenGuiContext( std::string name )
{
    std::string unused;
    std::string path;
    FILE       *fp;
    int         size;
    char       *buf;
    char       *data;
    GuiContext *context;

    path = g_sourceDir + name;

    if ( !CheckPath( path ) )
    {
        return;
    }

    fp = fopen( path.c_str(), "rb" );

    if ( !fp )
    {
        return;
    }

    fseek( fp, 0, SEEK_END );
    size = ftell( fp );

    if ( size < 0 )
    {
        fclose( fp );
        return;
    }

    fseek( fp, 0, SEEK_SET );
    buf  = (char *)malloc( size + 1 );
    data = buf;

    if ( fread( buf, 1, size, fp ) != size )
    {
        printf( "ERROR: Short read in ParseDefFiles\n" );
        fclose( fp );
        return;
    }

    fclose( fp );
    buf[size] = 0;

    context = CreateGuiContext( name );

    if ( !context->m_archive )
    {
        return;
    }

    if ( !context->m_archive->fromScript( &data ) )
    {
        std::string lineText;
        std::string marker;
        int         line;

        COM_RestoreParseSession( &data );
        GetParseErrorLine( buf, data, &line, &lineText, &marker );
        MessageBox( NULL, va( "Error in parsing '%s' on line %d:\n%s\n%s", path.c_str(), line, lineText.c_str(), marker.c_str() ), "warning", MB_OK );
        free( buf );
        return;
    }

    context->m_archive->m_modified = false;
    free( buf );

    SetGuiContext( context );
    UpdateFileStatus();
    AddRecentFile( name );
    AfxGetMainWnd()->SetWindowText( path.c_str() );
    AddGdfEntries( path, &( (ValueMap *)currentGuiContext->m_archive->m_value )->m_scope );
}


/* 0x00420fb0, original name unknown */
void NewGuiContext( void )
{
    SetGuiContext( CreateGuiContext( "" ) );
}
