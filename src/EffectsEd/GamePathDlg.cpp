#include "stdafx.h"
#include <string>
#include "../src/universal/assertive.h"
#include "../src/universal/q_shared.h"
#include "EffectsEdShared.h"

#include "../src/universal/com_files.h"


#include "generic_stuff.h"
#include "EffectsEdRegistry.h"

#include "PathDialog.h"

static const char *const s_defaultPathKey = "GameDir _DefaultPath";

CString g_defaultGamePath;
char g_currentDir[128];

class GamePathDlg : public CDialog
{
public:
	GamePathDlg(CWnd *pParent = NULL) : CDialog(170, pParent) // original name unknown
	{
		m_currentPath = _T("");
		m_newPath = _T("");
	}

	CStatic m_icon;
	CString m_currentPath;
	CString m_newPath;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnBrowse();
	DECLARE_MESSAGE_MAP()
};

void GamePath_LoadDefault() // original name unknown
{
	Registry_GetString(s_defaultPathKey, &g_defaultGamePath);
}

void GamePath_InitCurrentDir() // original name unknown
{
	GetCurrentDirectory(sizeof(g_currentDir), g_currentDir);
	strcat(g_currentDir, "\\");
}

char *GamePath_GetCurrentDir() // original name unknown
{
	return g_currentDir;
}

void GamePath_ShowInitError(const char *path) // original name unknown
{
	char title[] = "Initialization Failure";
	const char *msg = va("Filesystem failed to initialize.\n\nThis is probably because there is no valid game data at \"%s\".\nPath must point to the directory where the game is installed.\nClick 'retry' to enter a new game path, or 'cancel' to exit EffectsEd.\n", path);
	if (MessageBox(NULL, msg, title, MB_RETRYCANCEL | MB_ICONHAND) == IDCANCEL)
		ExitProcess(0);
}

void GamePathDlg::DoDataExchange(CDataExchange *pDX)
{
	DDX_Control(pDX, 1083, m_icon);
	DDX_Text(pDX, 1081, m_currentPath);
	DDX_Text(pDX, 1082, m_newPath);
	DDV_MaxChars(pDX, m_newPath, 1023);
}

BEGIN_MESSAGE_MAP(GamePathDlg, CDialog)
	ON_BN_CLICKED(1080, OnBrowse)
END_MESSAGE_MAP()

void GamePath_TryDefault()
{
	SetGamePath(g_defaultGamePath);
	if (!g_bGamedirValid)
		GamePath_ShowInitError(g_defaultGamePath);
}

void GamePathDlg::OnBrowse() // original name unknown
{
	CWnd *edit = GetDlgItem(1082);
	CString path;
	edit->GetWindowText(path);
	if (path.IsEmpty())
		GetDlgItem(1081)->GetWindowText(path);
	path.Replace('/', '\\');

	CPathDialog dlg("Select Default Game Path", "Choose the base path for locating materials, textures, sounds, and effect files when editing new effects.", path, 0);
	if (dlg.DoModal() == IDOK)
	{
		path = dlg.GetPathName();
		edit->SetWindowText(path);
	}
}

BOOL GamePathDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_icon.SetIcon(LoadIcon(NULL, IDI_QUESTION));
	return TRUE;
}

static void GamePath_Prompt() // original name unknown
{
	GamePathDlg dlg;
	dlg.m_currentPath = AppVars.gamePath;
	dlg.m_newPath = g_defaultGamePath;
	if (dlg.DoModal() == IDOK)
	{
		if (dlg.m_newPath.IsEmpty())
		{
			g_defaultGamePath.Empty();
		}
		else
		{
			char path[1024];
			strcpy(path, dlg.m_newPath);
			g_defaultGamePath = path;
		}
		Registry_SetString(s_defaultPathKey, g_defaultGamePath);
	}
}

void GamePath_Init() // original name unknown
{
	if (!g_defaultGamePath.IsEmpty())
		GamePath_TryDefault();
	while (!g_bGamedirValid)
	{
		GamePath_Prompt();
		GamePath_TryDefault();
	}
}

void GamePath_Change() // original name unknown
{
	do
	{
		GamePath_Prompt();
		GamePath_TryDefault();
	} while (!g_bGamedirValid);
}
