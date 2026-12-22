/* Reference: MFC application template. File and class names from the template, not from the binary. Verified: 1.0 */

#include <afxwin.h>
#include <afxdisp.h>
#include "MainFrm.h"

#define IDD_ABOUTBOX    100
#define IDR_MAINFRAME   128

class CAssetManagerApp : public CWinApp
{
public:
    CAssetManagerApp();

    virtual BOOL InitInstance();
    afx_msg void OnAppAbout();

    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP( CAssetManagerApp, CWinApp )
    ON_COMMAND( ID_APP_ABOUT, OnAppAbout )
END_MESSAGE_MAP()

CAssetManagerApp::CAssetManagerApp()
{
}

CAssetManagerApp theApp;

BOOL CAssetManagerApp::InitInstance()
{
    AfxEnableControlContainer();
    SetRegistryKey( "Local AppWizard-Generated Applications" );

    CMainFrame *frame = new CMainFrame;
    m_pMainWnd = frame;
    frame->LoadFrame( IDR_MAINFRAME, WS_OVERLAPPEDWINDOW | FWS_ADDTOTITLE, NULL, NULL );
    frame->ShowWindow( SW_SHOW );
    frame->UpdateWindow();

    return TRUE;
}

class CAboutDlg : public CDialog
{
public:
    CAboutDlg();

    enum { IDD = IDD_ABOUTBOX };

protected:
    virtual void DoDataExchange( CDataExchange *pDX );

    DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog( CAboutDlg::IDD )
{
}

void CAboutDlg::DoDataExchange( CDataExchange *pDX )
{
    CDialog::DoDataExchange( pDX );
}

BEGIN_MESSAGE_MAP( CAboutDlg, CDialog )
END_MESSAGE_MAP()

void CAssetManagerApp::OnAppAbout()
{
    CAboutDlg aboutDlg;
    aboutDlg.DoModal();
}
