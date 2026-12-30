#include "stdafx.h"
#include "../src/universal/assertive.h"

BOOL CreateChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, DWORD dwStyle, DWORD dwExStyle) // original name unknown
{
	if (!pSheet->Create(pParent, dwStyle, dwExStyle))
		return FALSE;

	pSheet->ModifyStyle(0, WS_TABSTOP);
	pSheet->ModifyStyleEx(0, WS_EX_CONTROLPARENT);
	pParent->ModifyStyleEx(0, WS_EX_CONTROLPARENT);
	return TRUE;
}

void MoveChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, CRect rect) // original name unknown
{
	CTabCtrl *pTabCtrl = pSheet->GetTabControl();
#line 53
	assert(pTabCtrl != NULL);
	CRect tabRect;
	pTabCtrl->GetWindowRect(&tabRect);
	pParent->ScreenToClient(&tabRect);

	CRect sheetRect;
	pSheet->GetWindowRect(&sheetRect);
	pParent->ScreenToClient(&sheetRect);

	int dx = sheetRect.Width() - tabRect.Width();
	int dy = sheetRect.Height() - tabRect.Height();

	int height = rect.bottom - rect.top;
	int width = rect.right - rect.left;
	pSheet->MoveWindow(rect.left, rect.top, width, height);
	pTabCtrl->SetWindowPos(NULL, 0, 0, width - dx, height - dy, SWP_NOZORDER | SWP_NOMOVE | SWP_NOACTIVATE);
	pSheet->SetActivePage(pSheet->GetActiveIndex());
}

void PlaceChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, int nID) // original name unknown
{
	CWnd *pWnd = pParent->GetDlgItem(nID);
	if (!pWnd)
	{
#line 110
		assert(FALSE);
		return;
	}
	CRect rect;
	pWnd->GetWindowRect(&rect);
	pParent->ScreenToClient(&rect);
	MoveChildPropertySheet(pParent, pSheet, rect);
}

void DockControlBarNextTo(CControlBar *pBar, CControlBar *pLeftOf, UINT nDockBarID) // original name unknown
{
	CFrameWnd *pFrame = pLeftOf->GetDockingFrame();
	pFrame->RecalcLayout(TRUE);

	CRect rect;
	pLeftOf->GetWindowRect(&rect);
	rect.OffsetRect(1, 1);
	pFrame->DockControlBar(pBar, nDockBarID, &rect);
}
