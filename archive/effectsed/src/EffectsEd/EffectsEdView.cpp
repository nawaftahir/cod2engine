#include "stdafx.h"
#include "../src/universal/assertive.h"
#include "EffectsEdShared.h"
#include "EffectsEdView.h"

#include "DragCamera.h"
#include "GfxInterface.h"
#include "MiscScene.h"



IMPLEMENT_DYNCREATE(EffectsEdView, CView)

BEGIN_MESSAGE_MAP(EffectsEdView, CView)
	ON_WM_SETFOCUS()
	ON_WM_DESTROY()
	ON_WM_SIZE()
	ON_WM_CREATE()
	ON_WM_ERASEBKGND()
	ON_WM_TIMER()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_RBUTTONDOWN()
	ON_WM_RBUTTONUP()
	ON_WM_MOUSEMOVE()
	ON_WM_MOUSEWHEEL()
	ON_COMMAND(ID_FILE_PRINT, CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_DIRECT, CView::OnFilePrint)
	ON_COMMAND(ID_FILE_PRINT_PREVIEW, CView::OnFilePrintPreview)
END_MESSAGE_MAP()

EffectsEdView::EffectsEdView()
{
}

EffectsEdView::~EffectsEdView()
{
}

BOOL EffectsEdView::PreCreateWindow(CREATESTRUCT &cs)
{
	return CView::PreCreateWindow(cs);
}

void EffectsEdView::OnSetFocus(CWnd *pOldWnd)
{
	while (ShowCursor(TRUE) < 0)
		;
	CView::OnSetFocus(pOldWnd);
}

void EffectsEdView::OnDraw(CDC *pDC)
{
	EffectsEdDoc *pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	Scene_Frame();
}

BOOL EffectsEdView::OnPreparePrinting(CPrintInfo *pInfo)
{
	return DoPreparePrinting(pInfo);
}

void EffectsEdView::OnBeginPrinting(CDC *pDC, CPrintInfo *pInfo)
{
}

void EffectsEdView::OnEndPrinting(CDC *pDC, CPrintInfo *pInfo)
{
}

BOOL EffectsEdView::Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT &rect, CWnd *pParentWnd, UINT nID, CCreateContext *pContext)
{
	m_ViewRefreshTimerHandle = 0;
	return CWnd::Create(lpszClassName, lpszWindowName, dwStyle, rect, pParentWnd, nID, pContext);
}

#line 131
// EffectsEdView diagnostics

#ifdef _DEBUG
void EffectsEdView::AssertValid() const
{
	CView::AssertValid();
}

void EffectsEdView::Dump(CDumpContext &dc) const
{
	CView::Dump(dc);
}
#endif //_DEBUG

int EffectsEdView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CView::OnCreate(lpCreateStruct) == -1)
		return -1;

	AppVars.hWnd = m_hWnd;
	m_bLeftDrag = false;
	m_bRightDrag = false;
	m_bMiddleDrag = false;

	assert(!m_ViewRefreshTimerHandle);
	m_ViewRefreshTimerHandle = SetTimer(TH_VIEW_REFRESH, 33, NULL);

	assert(m_ViewRefreshTimerHandle == TH_VIEW_REFRESH);
	if (!m_ViewRefreshTimerHandle)
		ErrorBox("Warning: no Timer available for EffectsEdView update!");

	return 0;
}



void EffectsEdView::OnDestroy()
{
	AppVars.closing = true;
	Scene_Shutdown();
	if (m_ViewRefreshTimerHandle)
	{
		if (KillTimer(m_ViewRefreshTimerHandle))
			m_ViewRefreshTimerHandle = 0;
		else
			ErrorBox("Error killing timer!");
	}
	CView::OnDestroy();
}

void EffectsEdView::OnSize(UINT nType, int cx, int cy)
{
	CView::OnSize(nType, cx, cy);
	Gfx_ResizeWindow(cx, cy);
}

BOOL EffectsEdView::OnEraseBkgnd(CDC *pDC)
{
	CBrush brush((COLORREF)0);
	CBrush *pOldBrush = pDC->SelectObject(&brush);
	CRect rect;
	pDC->GetClipBox(&rect);
	pDC->PatBlt(rect.left, rect.top, rect.Width(), rect.Height(), PATCOPY);
	pDC->SelectObject(pOldBrush);
	return TRUE;
}

void EffectsEdView::OnTimer(UINT nIDEvent)
{
	if (nIDEvent != TH_VIEW_REFRESH)
	{
		CView::OnTimer(nIDEvent);
		return;
	}
	if (GetEffectPlay()->IsPaused())
		GetEffectPlay()->ResetTick();
	else
		Invalidate(FALSE);
}

bool EffectsEdView::IsDragging()
{
	return m_bMiddleDrag | m_bLeftDrag | m_bRightDrag;
}

void EffectsEdView::OnLButtonDown(UINT nFlags, CPoint point)
{
	GetCursorPos(&m_ptCursor);
	Drag_Begin(nFlags, m_ptCursor.x, m_ptCursor.y);
	SetCapture();
	while (ShowCursor(FALSE) >= 0)
		;
	m_bLeftDrag = true;
}

void EffectsEdView::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_bLeftDrag)
	{
		ReleaseCapture();
		while (ShowCursor(TRUE) < 0)
			;
		Drag_End(nFlags, point.x, point.y);
		m_bLeftDrag = false;
	}
}

void EffectsEdView::OnRButtonDown(UINT nFlags, CPoint point)
{
	GetCursorPos(&m_ptCursor);
	Drag_Begin(nFlags, m_ptCursor.x, m_ptCursor.y);
	SetCapture();
	while (ShowCursor(FALSE) >= 0)
		;
	m_bRightDrag = true;
}

void EffectsEdView::OnRButtonUp(UINT nFlags, CPoint point)
{
	if (m_bRightDrag)
	{
		ReleaseCapture();
		while (ShowCursor(TRUE) < 0)
			;
		Drag_End(nFlags, point.x, point.y);
		m_bRightDrag = false;
	}
}

void EffectsEdView::OnCancelMode()
{
	if (m_bLeftDrag)
	{
		ReleaseCapture();
		while (ShowCursor(TRUE) < 0)
			;
		Drag_End(0, 0, 0);
		m_bLeftDrag = false;
	}
	if (m_bRightDrag)
	{
		ReleaseCapture();
		while (ShowCursor(TRUE) < 0)
			;
		Drag_End(0, 0, 0);
		m_bRightDrag = false;
	}
}

void EffectsEdView::OnMouseMove(UINT nFlags, CPoint point)
{
	CView::OnMouseMove(nFlags, point);
	if (IsDragging())
	{
		GetCursorPos(&point);
		if (Drag_Update(nFlags, point))
		{
			SetCursorPos(m_ptCursor.x, m_ptCursor.y);
			Invalidate(FALSE);
			Gfx_ViewChanged();
		}
	}
}

BOOL EffectsEdView::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	return CView::OnMouseWheel(nFlags, zDelta, pt);
}
