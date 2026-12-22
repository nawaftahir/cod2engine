/* Original: e:\trees\asset_manager\asset_manager\MainFrm.h (name from .\MainFrm.cpp) */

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

    CStatusBar   m_wndStatusBar;                    /* +0xd4 */
    CToolBar     m_wndToolBar;                      /* +0x16c */
    CMainView    m_wndView;                         /* +0x224 */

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
bool        CanLoseChanges( void );                                                     /* 0x0040a4d0 */
void        OpenCommandLineFile( void );                                                /* 0x0040a2e0 */
void        SetFrameTypeName( std::string name );                                       /* 0x0040a910 */
void        AddRecentFile( std::string name );                                          /* 0x0040b010 */
void        SetSavedFile( std::string name );                                           /* 0x0040b090 */
void        UpdateFileStatus( void );                                                   /* 0x0040c240 */
int         OpenFileDialog( std::string *filenameList, int filenameLimit, const char *filter );  /* 0x0040b1a0 */
std::string OpenFileDialog( std::string fileName, const char *filter );                 /* 0x0040b990 */
std::string SaveFileDialog( std::string fileName, const char *filter );                 /* 0x0040ba20 */

#endif
