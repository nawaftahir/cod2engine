#include "stdafx.h"
#include "../src/universal/assertive.h"

BOOL CreateChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, DWORD dwStyle, DWORD dwExStyle)
{
	if (!pSheet->Create(pParent, dwStyle, dwExStyle))
		return FALSE;

	pSheet->ModifyStyle(0, WS_TABSTOP);
	pSheet->ModifyStyleEx(0, WS_EX_CONTROLPARENT);
	pParent->ModifyStyleEx(0, WS_EX_CONTROLPARENT);
	return TRUE;
}

#line 50
void MoveChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, CRect rect)
{
	CTabCtrl *pTabCtrl = pSheet->GetTabControl();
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

#line 105
void PlaceChildPropertySheet(CWnd *pParent, CPropertySheet *pSheet, int nID)
{
	CWnd *pWnd = pParent->GetDlgItem(nID);
	if (!pWnd)
	{
		assert(FALSE);
		return;
	}
	CRect rect;
	pWnd->GetWindowRect(&rect);
	pParent->ScreenToClient(&rect);
	MoveChildPropertySheet(pParent, pSheet, rect);
}

void DockControlBarNextTo(CControlBar *pBar, CControlBar *pLeftOf, UINT nDockBarID)
{
	CFrameWnd *pFrame = pLeftOf->GetDockingFrame();
	pFrame->RecalcLayout(TRUE);

	CRect rect;
	pLeftOf->GetWindowRect(&rect);
	rect.OffsetRect(1, 1);
	pFrame->DockControlBar(pBar, nDockBarID, &rect);
}
