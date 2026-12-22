// CPathDialog by Nguyen Tan Hung, a published MFC class (CMake ships it too)
#include "stdafx.h"
#include <io.h>
#include "PathDialog.h"

#define IDC_FOLDERTREE 0x3741
#define IDC_STATUSTEXT 0x3743
#define IDC_NEW_EDIT_PATH 0x3744

BEGIN_MESSAGE_MAP(CPathDialogSub, CWnd)
	ON_BN_CLICKED(IDOK, OnOK)
	ON_EN_CHANGE(IDC_NEW_EDIT_PATH, OnChangeEditPath)
END_MESSAGE_MAP()

static const char c_FolderDoesNotExist[] = "The folder:\n\n%s\n\ndoes not exist. Do you want the folder to be created?";
static const char c_szErrInvalidPath[] = "The folder:\n\n%s\n\nis invalid. Please reenter.";
static const char c_szErrCreatePath[] = "The folder:\n\n%s\n\ncan not be created. Please double check.";

void CPathDialogSub::OnChangeEditPath()
{
	::GetWindowTextA(::GetDlgItem(m_hWnd, IDC_NEW_EDIT_PATH), m_pPathDialog->m_szPathName, MAX_PATH);
	::SendMessage(m_hWnd, BFFM_ENABLEOK, 0, strlen(m_pPathDialog->m_szPathName) > 0);
}

CPathDialog::CPathDialog(const char *caption, const char *title, const char *start, CWnd *pParent)
{
	m_hWnd = NULL;
	m_PathDialogSub.m_pPathDialog = this;
	m_bParentDisabled = 0;
	m_pParentWnd = CWnd::GetSafeOwner(pParent);
	m_lpszCaption = caption;
	m_lpszInitialPath = start;
	memset(&m_bi, 0, sizeof(m_bi));
	m_bi.hwndOwner = m_pParentWnd->GetSafeHwnd();
	m_bi.pszDisplayName = NULL;
	m_bi.pidlRoot = NULL;
	m_bi.lpszTitle = title;
	m_bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_STATUSTEXT;
	m_bi.lpfn = BrowseCallbackProc;
}

CPathDialogSub::CPathDialogSub()
{
}

int CALLBACK CPathDialog::BrowseCallbackProc(HWND hwnd, UINT msg, LPARAM lParam, LPARAM data)
{
	switch (msg)
	{
	case BFFM_INITIALIZED:
	{
		CPathDialog *dlg = (CPathDialog *)data;
		dlg->m_hWnd = hwnd;
		if (dlg->m_lpszCaption)
			SetWindowTextA(hwnd, dlg->m_lpszCaption);
		dlg->m_PathDialogSub.SubclassWindow(hwnd);
		ShowWindow(GetDlgItem(hwnd, IDC_STATUSTEXT), SW_HIDE);
		RECT rc;
		GetWindowRect(GetDlgItem(hwnd, IDC_FOLDERTREE), &rc);
		rc.bottom = rc.top - 4;
		rc.top = rc.bottom - 23;
		ScreenToClient(hwnd, (POINT *)&rc.left);
		ScreenToClient(hwnd, (POINT *)&rc.right);
		HWND edit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", "", WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_AUTOHSCROLL,
			rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, hwnd, NULL, NULL, NULL);
		SetWindowLongA(edit, GWL_ID, IDC_NEW_EDIT_PATH);
		ShowWindow(edit, SW_SHOW);
		LRESULT font = SendMessageA(hwnd, WM_GETFONT, 0, 0);
		SendMessageA(edit, WM_SETFONT, font, TRUE);
		const char *start = dlg->m_lpszInitialPath;
		char cwd[MAX_PATH];
		if (!start)
		{
			GetCurrentDirectoryA(MAX_PATH, cwd);
			start = cwd;
		}
		SendMessageA(hwnd, BFFM_SETSELECTION, TRUE, (LPARAM)start);
		break;
	}
	case BFFM_SELCHANGED:
	{
		char path[MAX_PATH];
		if (SHGetPathFromIDListA((LPCITEMIDLIST)lParam, path) && path[1] == ':')
		{
			SendMessageA(hwnd, BFFM_ENABLEOK, 0, TRUE);
		}
		else
		{
			path[0] = 0;
			SendMessageA(hwnd, BFFM_ENABLEOK, 0, FALSE);
		}
		SendMessageA(hwnd, BFFM_SETSTATUSTEXT, 0, (LPARAM)path);
		SetWindowTextA(GetDlgItem(hwnd, IDC_NEW_EDIT_PATH), path);
		break;
	}
	}
	return 0;
}

int CPathDialog::DoModal()
{
	char displayName[260];
	IMalloc *pMalloc;
	int result;

	m_bi.lpfn = BrowseCallbackProc;
	m_bi.lParam = (LPARAM)this;
	m_bi.pszDisplayName = displayName;
	result = -1;
	if (SUCCEEDED(SHGetMalloc(&pMalloc)))
	{
		m_bGetSuccess = 0;
		LPITEMIDLIST pidl = SHBrowseForFolderA(&m_bi);
		if (pidl)
			pMalloc->Free(pidl);
		if (m_bGetSuccess)
			result = IDOK;
		pMalloc->Release();
	}
	if (m_bParentDisabled && m_pParentWnd)
		m_pParentWnd->EnableWindow(TRUE);
	m_bParentDisabled = 0;
	return result;
}

// true when name is a valid file or folder name
int CPathDialog::IsFileNameValid(const char *name)
{
	if (!name)
		return 0;
	int len = strlen(name);
	if (len <= 0)
		return 0;
	if (name[0] == '\t' || name[0] == ' ' || name[0] == '.')
		return 0;
	if (name[len - 1] == '\t' || name[len - 1] == ' ' || name[len - 1] == '.')
		return 0;
	if (!name[0])
		return 1;
	const char *p = name;
	do
	{
		switch (*p)
		{
		case '"':
		case '*':
		case '/':
		case ':':
		case '<':
		case '>':
		case '?':
		case '\\':
		case '|':
			return 0;
		}
		p++;
	} while (*p);
	return 1;
}

// 0 when the folder path is valid (and created), 1 when invalid, 2 when it could not be created
int CPathDialog::Touch(const char *path, int bValidate)
{
	char buf[MAX_PATH];
	if (path)
	{
		strcpy(buf, path);
		int len = strlen(buf);
		if (len >= 3 && (buf[0] >= 'A' && buf[0] <= 'Z' || buf[0] >= 'a' && buf[0] <= 'z') && buf[1] == ':' && buf[2] == '\\')
		{
			if (len == 3)
			{
				if (!bValidate && _access(buf, 0))
					return 2;
				return 0;
			}
			int i = 3;
			BOOL last = TRUE;
			while (buf[i])
			{
				char *name = &buf[i];
				while (buf[i] && buf[i] != '\\')
					i++;
				last = buf[i] == 0;
				buf[i] = 0;
				if (!CPathDialog::IsFileNameValid(name))
					return 1;
				if (!bValidate)
				{
					CreateDirectoryA(buf, NULL);
					if (_access(buf, 0))
						return 2;
				}
				if (last)
					break;
				buf[i] = '\\';
				i++;
			}
			return !last;
		}
	}
	return 1;
}

// appends name to a folder path; 1 when the path is missing or too short
int CPathDialog::ConcatPath(char *path, const char *name)
{
	if (!path)
		return 1;
	int len = strlen(path);
	if (len < 3)
		return 1;
	if (name)
	{
		if (len == 3)
		{
			strcat(path, name);
		}
		else
		{
			strcat(path, "\\");
			strcat(path, name);
		}
	}
	return 0;
}

// 0 when the folder is usable, -1 when the user declined to create it
int CPathDialog::MakeSurePathExists(const char *path)
{
	int err;
	CString msg;
	try
	{
		err = CPathDialog::Touch(path, 1);
		if (err)
			throw err;
		if (!access(path, 0))
			return 0;
		msg.Format(c_FolderDoesNotExist, path);
		if (AfxMessageBox(msg, MB_YESNO | MB_ICONQUESTION) != IDYES)
			return -1;
		err = CPathDialog::Touch(path, 0);
		if (err)
			throw err;
		return 0;
	}
	catch (int e)
	{
		switch (e)
		{
		case 1:
			msg.Format(c_szErrInvalidPath, path);
			break;
		default:
			msg.Format(c_szErrCreatePath, path);
			break;
		}
		AfxMessageBox(msg, MB_ICONEXCLAMATION);
	}
	return err;
}

void CPathDialogSub::OnOK()
{
	::GetWindowTextA(::GetDlgItem(m_hWnd, IDC_NEW_EDIT_PATH), m_pPathDialog->m_szPathName, MAX_PATH);
	if (CPathDialog::MakeSurePathExists(m_pPathDialog->m_szPathName) == 0)
	{
		m_pPathDialog->m_bGetSuccess = 1;
		::EndDialog(m_pPathDialog->m_hWnd, IDOK);
	}
	else
	{
		::SetFocus(::GetDlgItem(m_hWnd, IDC_NEW_EDIT_PATH));
	}
}

CString CPathDialog::GetPathName()
{
	return m_szPathName;
}
