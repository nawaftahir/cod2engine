#include "stdafx.h"
#include "../src/universal/assertive.h"
#include "EffectsEdShared.h"
#include "EffectsEdDoc.h"
#include "EffectsEdView.h"
#include "EffectsEdFormView.h"
#include "SegmentPropertySheet.h"
#include "MainFrm.h"
#include "ColorBtn.h"

#include "EffectsEdRegistry.h"
#include "GamePathDlg.h"
#include "MiscScene.h"
#include "../src/universal/dvar.h"
#include "../src/universal/com_memory.h"
#include "../src/EffectsCore/FxMemMgr.h"

bool gbMainFrameInitialised;

class EffectsEdApp : public CWinApp
{
public:
	EffectsEdApp();

	virtual BOOL InitInstance();
	virtual BOOL OnIdle(LONG lCount);
	virtual int ExitInstance();
	virtual BOOL PreTranslateMessage(MSG *pMsg);

	afx_msg void OnAppAbout();
	DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(EffectsEdApp, CWinApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ON_COMMAND(ID_FILE_NEW, CWinApp::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinApp::OnFileOpen)
	ON_COMMAND(ID_FILE_PRINT_SETUP, CWinApp::OnFilePrintSetup)
END_MESSAGE_MAP()

EffectsEdApp::EffectsEdApp()
{
}

EffectsEdApp theApp;

static void InitGame();

BOOL EffectsEdApp::InitInstance()
{
#line 66
	assert(!gbMainFrameInitialised);
	GamePath_InitCurrentDir();
	SetRegistryKey("iw");
	Registry_SetApp(this);
	LoadStdProfileSettings(16);
	GetEffectPlay()->LoadSettings();
	CColorBtn::Load();
	GamePath_LoadDefault();

	CSingleDocTemplate *pDocTemplate = new CSingleDocTemplate(128,
		RUNTIME_CLASS(EffectsEdDoc),
		RUNTIME_CLASS(MainFrame),
		RUNTIME_CLASS(EffectsEdView));
	AddDocTemplate(pDocTemplate);

	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);
	InitGame();
	if (!ProcessShellCommand(cmdInfo))
		return FALSE;

	m_pMainWnd->ShowWindow(((MainFrame *)m_pMainWnd)->LoadWindowPlacement());
	m_pMainWnd->UpdateWindow();
	gbMainFrameInitialised = true;
	return TRUE;
}

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

protected:
	virtual void DoDataExchange(CDataExchange *pDX);
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialog(100)
{
}

void CAboutDlg::DoDataExchange(CDataExchange *pDX)
{
	CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()

void EffectsEdApp::OnAppAbout()
{
	CAboutDlg aboutDlg;
	aboutDlg.DoModal();
}

BOOL EffectsEdApp::OnIdle(LONG lCount)
{
	return CWinApp::OnIdle(lCount);
}

void EffectsEd_EmptyStub() // original name unknown
{
}

static void InitGame() // original name unknown
{
	memset(&AppVars, 0, sizeof(AppVars));
	AppVars.fov = 90.0;
	AppVars.closing = false;
	Scene_ResetView();
	for (float *c = AppVars.bgColor; c != AppVars.bgColor + 3; c++)
		*c = 0.75f;
	AppVars.bgColor[3] = 0.0f;
	Registry_GetFloat(g_regBgColorR, &AppVars.bgColor[0]);
	Registry_GetFloat(g_regBgColorG, &AppVars.bgColor[1]);
	Registry_GetFloat(g_regBgColorB, &AppVars.bgColor[2]);
	Dvar_SetIntByName("com_hunkMegs", 128);
	Com_InitHunkMemory();
	FxMem_Init();
}

int EffectsEdApp::ExitInstance()
{
	return CWinApp::ExitInstance();
}

BOOL EffectsEdApp::PreTranslateMessage(MSG *pMsg)
{
	if (pMsg->message == WM_KEYDOWN)
	{
		if (pMsg->wParam == VK_SPACE)
		{
			if (GetEffectPlay()->IsPlaying() || gpFormView->ConfirmPlay())
				GetEffectPlay()->TogglePlay();
			return TRUE;
		}
		HWND hSheet;
		if (pMsg->wParam == VK_RETURN && gpFormView && (hSheet = gpFormView->m_sheet->GetSafeHwnd()) != NULL)
		{
			HWND hWnd = pMsg->hwnd;
			while (hWnd && !(GetWindowLong(hWnd, GWL_STYLE) & ES_WANTRETURN))
			{
				hWnd = GetParent(hWnd);
				if (hWnd == hSheet)
				{
					gpFormView->ApplyChanges();
					return TRUE;
				}
			}
		}
	}
	return CWinApp::PreTranslateMessage(pMsg);
}
