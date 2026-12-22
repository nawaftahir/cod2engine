/* Original: .\MainView.cpp (assert strings). Reference: none. Verified: 1.0 */

#include "MainView.h"
#include "MainFrm.h"
#include "resdef.h"
#include "assertive.h"
#include "ScrollBox.h"
#include "Edit.h"
#include "SpinEdit.h"
#include "FloatEdit.h"
#include "FileEdit.h"
#include "MultiFileEdit.h"
#include "Button.h"
#include "ListBox.h"
#include "SimpleListBox.h"
#include "CheckBox.h"
#include "ColorPicker.h"

CScrollView *g_mainWnd;

/* Entry to open after a button is done with its click. */
std::string  g_openFileName;
std::string  g_newEntryName;
std::string  g_openEntryType;

IMPLEMENT_DYNCREATE( CMainView, CFormView )

BEGIN_MESSAGE_MAP( CMainView, CFormView )
    ON_CONTROL_RANGE( CBN_SELCHANGE, IDC_SCROLLBOX_START, IDC_SCROLLBOX_END, OnScrollBoxSelChange )
    ON_CONTROL_RANGE( EN_CHANGE, IDC_EDIT_START, IDC_EDIT_END, OnEditChange )
    ON_CONTROL_RANGE( EN_CHANGE, IDC_SPINEDIT_START, IDC_SPINEDIT_END, OnSpinEditChange )
    ON_CONTROL_RANGE( EN_CHANGE, IDC_FLOATEDIT_START, IDC_FLOATEDIT_END, OnFloatEditChange )
    ON_NOTIFY_RANGE( UDN_DELTAPOS, IDC_FLOATEDITCLICKED_START, IDC_FLOATEDITCLICKED_END, OnFloatEditSpin )
    ON_CONTROL_RANGE( EN_CHANGE, IDC_FILEEDIT_START, IDC_FILEEDIT_END, OnFileEditChange )
    ON_COMMAND_RANGE( IDC_FILEEDIT_BUTTON_START, IDC_FILEEDIT_BUTTON_END, OnFileEditBrowse )
    ON_CONTROL_RANGE( EN_CHANGE, IDC_MULTIFILEEDIT_START, IDC_MULTIFILEEDIT_END, OnMultiFileEditChange )
    ON_COMMAND_RANGE( IDC_MULTIFILEEDIT_BUTTON_START, IDC_MULTIFILEEDIT_BUTTON_END, OnMultiFileEditBrowse )
    ON_COMMAND_RANGE( IDC_BUTTON_START, IDC_BUTTON_END, OnButtonClicked )
    ON_CONTROL_RANGE( LBN_SELCHANGE, IDC_LISTBOX_START, IDC_LISTBOX_END, OnListBoxSelChange )
    ON_CONTROL_RANGE( LBN_SELCHANGE, IDC_SIMPLELISTBOX_START, IDC_SIMPLELISTBOX_END, OnSimpleListBoxSelChange )
    ON_COMMAND_RANGE( IDC_SIMPLELISTBOX_BUTTON_START, IDC_SIMPLELISTBOX_BUTTON_END, OnSimpleListBoxClicked )
    ON_CONTROL_RANGE( EN_CHANGE, IDC_SIMPLELISTBOX_EDIT_START, IDC_SIMPLELISTBOX_EDIT_END, OnSimpleListBoxChange )
    ON_COMMAND_RANGE( IDC_CHECKBOX_START, IDC_CHECKBOX_END, OnCheckBoxClicked )
    ON_COMMAND_RANGE( IDC_COLORPICKER_START, IDC_COLORPICKER_END, OnColorPickerClicked )
END_MESSAGE_MAP()


CMainView::CMainView() : CFormView( IDD_MAINVIEW )
{
    g_mainWnd = this;
}


CMainView::~CMainView()
{
    g_mainWnd = NULL;
}


/* 0x0040cd90, original name unknown */
void CMainView::OnScrollBoxSelChange( UINT nID )
{
#line 116
    assert( nID >= IDC_SCROLLBOX_START && nID <= IDC_SCROLLBOX_END );

    ScrollBox::SelChanged( nID - IDC_SCROLLBOX_START );
}


/* 0x0040ce00, original name unknown */
void CMainView::OnEditChange( UINT nID )
{
#line 123
    assert( nID >= IDC_EDIT_START && nID <= IDC_EDIT_END );

    Edit::Changed( nID - IDC_EDIT_START );
}


/* 0x0040ce70, original name unknown */
void CMainView::OnSpinEditChange( UINT nID )
{
#line 130
    assert( nID >= IDC_SPINEDIT_START && nID <= IDC_SPINEDIT_END );

    SpinEdit::Changed( nID - IDC_SPINEDIT_START );
}


/* 0x0040cee0, original name unknown */
void CMainView::OnFloatEditChange( UINT nID )
{
#line 137
    assert( nID >= IDC_FLOATEDIT_START && nID <= IDC_FLOATEDIT_END );

    FloatEdit::Changed( nID - IDC_FLOATEDIT_START );
}


/* 0x0040cf50, original name unknown */
void CMainView::OnFloatEditSpin( UINT nID, NMHDR *pNMHDR, LRESULT *pResult )
{
#line 144
    assert( nID >= IDC_FLOATEDITCLICKED_START && nID <= IDC_FLOATEDITCLICKED_END );

    FloatEdit::Spin( nID - IDC_FLOATEDITCLICKED_START );
}


/* 0x0040cfc0, original name unknown */
void CMainView::OnFileEditChange( UINT nID )
{
#line 151
    assert( nID >= IDC_FILEEDIT_START && nID <= IDC_FILEEDIT_END );

    FileEdit::Changed( nID - IDC_FILEEDIT_START );
}


/* 0x0040d030, original name unknown */
void CMainView::OnFileEditBrowse( UINT nID )
{
#line 158
    assert( nID >= IDC_FILEEDIT_BUTTON_START && nID <= IDC_FILEEDIT_BUTTON_END );

    FileEdit::Browse( nID - IDC_FILEEDIT_BUTTON_START );
}


/* 0x0040d0a0, original name unknown */
void CMainView::OnMultiFileEditChange( UINT nID )
{
#line 165
    assert( nID >= IDC_MULTIFILEEDIT_START && nID <= IDC_MULTIFILEEDIT_END );

    MultiFileEdit::Changed( nID - IDC_MULTIFILEEDIT_START );
}


/* 0x0040d110, original name unknown */
void CMainView::OnMultiFileEditBrowse( UINT nID )
{
#line 172
    assert( nID >= IDC_MULTIFILEEDIT_BUTTON_START && nID <= IDC_MULTIFILEEDIT_BUTTON_END );

    MultiFileEdit::Browse( nID - IDC_MULTIFILEEDIT_BUTTON_START );
}


/* 0x0040d180, original name unknown */
void CMainView::OnButtonClicked( UINT nID )
{
#line 179
    assert( nID >= IDC_BUTTON_START && nID <= IDC_BUTTON_END );

    Button::Clicked( nID - IDC_BUTTON_START );

    if ( g_openFileName.length() )
    {
        if ( CanLoseChanges() )
        {
            OpenGuiContext( g_openFileName );
        }

        g_openFileName = "";
    }
}


/* 0x0040d220, original name unknown */
void CMainView::OnListBoxSelChange( UINT nID )
{
#line 194
    assert( nID >= IDC_LISTBOX_START && nID <= IDC_LISTBOX_END );

    ListBox::SelChanged( nID - IDC_LISTBOX_START );
}


/* 0x0040d290, original name unknown */
void CMainView::OnSimpleListBoxSelChange( UINT nID )
{
#line 201
    assert( nID >= IDC_SIMPLELISTBOX_START && nID <= IDC_SIMPLELISTBOX_END );

    SimpleListBox::SelChanged( nID - IDC_SIMPLELISTBOX_START );
}


/* 0x0040d300, original name unknown */
void CMainView::OnSimpleListBoxClicked( UINT nID )
{
#line 208
    assert( nID >= IDC_SIMPLELISTBOX_BUTTON_START && nID <= IDC_SIMPLELISTBOX_BUTTON_END );

    SimpleListBox::Clicked( nID - IDC_SIMPLELISTBOX_BUTTON_START );
}


/* 0x0040d370, original name unknown */
void CMainView::OnSimpleListBoxChange( UINT nID )
{
#line 215
    assert( nID >= IDC_SIMPLELISTBOX_EDIT_START && nID <= IDC_SIMPLELISTBOX_EDIT_END );

    SimpleListBox::Changed( nID - IDC_SIMPLELISTBOX_EDIT_START );
}


/* 0x0040d3e0, original name unknown */
void CMainView::OnCheckBoxClicked( UINT nID )
{
#line 222
    assert( nID >= IDC_CHECKBOX_START && nID <= IDC_CHECKBOX_END );

    CheckBox::Clicked( nID - IDC_CHECKBOX_START );
}


/* 0x0040d450, original name unknown */
void CMainView::OnColorPickerClicked( UINT nID )
{
#line 229
    assert( nID >= IDC_COLORPICKER_START && nID <= IDC_COLORPICKER_END );

    ColorPicker::Clicked( nID - IDC_COLORPICKER_START );
}
