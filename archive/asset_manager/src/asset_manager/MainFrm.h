#ifndef MAINFRM_H
#define MAINFRM_H

#include "MainView.h"

/* Class name from its runtime class record. */
class CMainFrame : public CFrameWnd
{
public:
    CMainFrame();
    virtual ~CMainFrame();

    virtual BOOL PreCreateWindow( CREATESTRUCT &cs );
    virtual BOOL PreTranslateMessage( MSG *pMsg );
    virtual BOOL OnCmdMsg( UINT nID, int nCode, void *pExtra, AFX_CMDHANDLERINFO *pHandlerInfo );

    void         SaveChanges( bool needName );      /* original name unknown */

    CStatusBar   m_wndStatusBar;
    CToolBar     m_wndToolBar;
    CMainView    m_wndView;

protected:
    DECLARE_DYNAMIC( CMainFrame )

    /* Names of the converter commands unknown. */
    afx_msg int  OnCreate( LPCREATESTRUCT lpCreateStruct );
    afx_msg void OnSetFocus( CWnd *pOldWnd );
    afx_msg void OnFileOpen( void );
    afx_msg void OnFileSaveAs( void );
    afx_msg void OnClose( void );
    afx_msg void OnFileSave( void );
    afx_msg void OnFileNew( void );
    afx_msg void OnRecentFile( UINT nID );
    afx_msg void OnUpdateRecentFile( CCmdUI *pCmdUI );
    afx_msg void OnPcConvertCurrent( void );
    afx_msg void OnPcConvertAll( void );
    afx_msg void OnXenonConvertCurrent( void );
    afx_msg void OnXenonConvertAll( void );

    DECLARE_MESSAGE_MAP()
};

/* Original names unknown. */
bool        CanLoseChanges( void );
void        OpenCommandLineFile( void );
void        SetFrameTypeName( std::string name );
void        AddRecentFile( std::string name );
void        SetSavedFile( std::string name );
void        UpdateFileStatus( void );
int         OpenFileDialog( std::string *filenameList, int filenameLimit, const char *filter );
std::string OpenFileDialog( std::string fileName, const char *filter );
std::string SaveFileDialog( std::string fileName, const char *filter );

#endif
