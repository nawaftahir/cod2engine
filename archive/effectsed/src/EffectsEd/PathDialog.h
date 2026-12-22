#pragma once
#include <shlobj.h>

class CPathDialog;

// catches the messages of the child controls
class CPathDialogSub : public CWnd
{
public:
	CPathDialogSub();

	CPathDialog *m_pPathDialog;

protected:
	afx_msg void OnChangeEditPath();
	afx_msg void OnOK();
	DECLARE_MESSAGE_MAP()
};

class CPathDialog
{
public:
	CPathDialog(const char *caption, const char *title, const char *start, CWnd *pParent = NULL);
	virtual int DoModal();
	CString GetPathName();
	static int Touch(const char *path, BOOL bValidate = TRUE);
	static int MakeSurePathExists(const char *path);
	static BOOL IsFileNameValid(const char *name);
	static int ConcatPath(char *path, const char *name);
	static int CALLBACK BrowseCallbackProc(HWND hwnd, UINT msg, LPARAM lParam, LPARAM data);

	const char *m_lpszCaption;
	const char *m_lpszInitialPath;
	char m_szPathName[MAX_PATH];
	BROWSEINFOA m_bi;
	HWND m_hWnd;
	CWnd *m_pParentWnd;
	int m_bParentDisabled;
	int m_bGetSuccess;
	CPathDialogSub m_PathDialogSub;
};
