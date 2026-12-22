/* Original: e:\trees\asset_manager\asset_manager\MainView.h (name from .\MainView.cpp) */

#ifndef MAINVIEW_H
#define MAINVIEW_H

#include <afxext.h>
#include "Component.h"

#define IDD_MAINVIEW    101

/* The view that holds the gdf dialog. Class name from its runtime class record. Handler names unknown. */
class CMainView : public CFormView
{
public:
    CMainView();
    virtual ~CMainView();

    virtual void PostNcDestroy( void ) {}
    virtual void DoDataExchange( CDataExchange *pDX ) {}
    virtual BOOL Create( LPCTSTR className, LPCTSTR windowName, DWORD style, const RECT &rect, CWnd *parent, UINT nID, CCreateContext *context )
    {
        return CFormView::Create( className, windowName, style, rect, parent, nID, context );
    }

protected:
    DECLARE_DYNCREATE( CMainView )

    afx_msg void OnScrollBoxSelChange( UINT nID );
    afx_msg void OnEditChange( UINT nID );
    afx_msg void OnSpinEditChange( UINT nID );
    afx_msg void OnFloatEditChange( UINT nID );
    afx_msg void OnFloatEditSpin( UINT nID, NMHDR *pNMHDR, LRESULT *pResult );
    afx_msg void OnFileEditChange( UINT nID );
    afx_msg void OnFileEditBrowse( UINT nID );
    afx_msg void OnMultiFileEditChange( UINT nID );
    afx_msg void OnMultiFileEditBrowse( UINT nID );
    afx_msg void OnButtonClicked( UINT nID );
    afx_msg void OnListBoxSelChange( UINT nID );
    afx_msg void OnSimpleListBoxSelChange( UINT nID );
    afx_msg void OnSimpleListBoxClicked( UINT nID );
    afx_msg void OnSimpleListBoxChange( UINT nID );
    afx_msg void OnCheckBoxClicked( UINT nID );
    afx_msg void OnColorPickerClicked( UINT nID );

    DECLARE_MESSAGE_MAP()
};

#endif
