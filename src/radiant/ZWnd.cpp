#include "stdafx.h"
#include "z.h"
#include <math.h>
#include <string.h>
#include "radiant_wnd.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/com_memory.h"

#define COLOR_GRIDBACK 1
#define QE3_STYLE (WS_OVERLAPPED | WS_CLIPCHILDREN | WS_CLIPSIBLINGS | WS_VISIBLE | WS_CHILD)
#define QE3_CHILDSTYLE (QE3_STYLE | WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX)


struct ZWndSavedInfo_t
{
	float colors[12][4];
};


#include "refexport.h"




















IMPLEMENT_DYNCREATE(CZWnd, CWnd)

CZWnd::CZWnd()
{
}

CZWnd::~CZWnd()
{
}

BEGIN_MESSAGE_MAP(CZWnd, CWnd)
	ON_WM_CREATE()
	ON_WM_DESTROY()
	ON_WM_KEYDOWN()
	ON_WM_LBUTTONDOWN()
	ON_WM_MBUTTONDOWN()
	ON_WM_RBUTTONDOWN()
	ON_WM_PAINT()
	ON_WM_GETMINMAXINFO()
	ON_WM_MOUSEMOVE()
	ON_WM_SIZE()
	ON_WM_NCCALCSIZE()
	ON_WM_KILLFOCUS()
	ON_WM_SETFOCUS()
	ON_WM_CLOSE()
	ON_WM_LBUTTONUP()
	ON_WM_MBUTTONUP()
	ON_WM_RBUTTONUP()
	ON_WM_KEYUP()
	ON_WM_MOUSEWHEEL()
	ON_WM_SYSKEYDOWN()
END_MESSAGE_MAP()

int CZWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CWnd::OnCreate(lpCreateStruct) == -1)
		return -1;

	g_qeglobals.d_hwndZ = GetSafeHwnd();
	return 0;
}

void CZWnd::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	g_pParentWnd->OnKeyDown(nChar, nRepCnt, nFlags);
}

void CZWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
	SetFocus();
	SetCapture();
	CRect rect;
	GetClientRect(&rect);
	Z_MouseDown(point.x, rect.Height() - 1 - point.y, nFlags);
}

void CZWnd::OnMButtonDown(UINT nFlags, CPoint point)
{
	SetFocus();
	SetCapture();
	CRect rect;
	GetClientRect(&rect);
	Z_MouseDown(point.x, rect.Height() - 1 - point.y, nFlags);
}

void CZWnd::OnRButtonDown(UINT nFlags, CPoint point)
{
	SetFocus();
	SetCapture();
	CRect rect;
	GetClientRect(&rect);
	Z_MouseDown(point.x, rect.Height() - 1 - point.y, nFlags);
}

void CZWnd::OnPaint()
{
	PAINTSTRUCT ps;
	if (re.SetupRendertarget_CheckDevice && re.SetupRendertarget_CheckDevice(g_qeglobals.d_hwndZ))
	{
		CDC::FromHandle(::BeginPaint(m_hWnd, &ps));
		re.BeginFrame();
		re.ClearScreen(7, g_qeglobals.d_savedinfo.colors[COLOR_GRIDBACK], 1.0f, 0);
		Z_Draw();
		re.EndFrame();
		re.CheckTargetWindow(g_qeglobals.d_hwndZ);
		Hunk_ClearTempMemory();

		::EndPaint(m_hWnd, &ps);
	}
}

void CZWnd::OnGetMinMaxInfo(MINMAXINFO *lpMMI)
{
	lpMMI->ptMinTrackSize.x = 40;
}

void CZWnd::OnMouseMove(UINT nFlags, CPoint point)
{
	CRect rect;
	GetClientRect(&rect);
	float fz = z.origin[2] + ((rect.Height() - 1 - point.y) - (z.height / 2)) / z.scale;
	fz = floor(fz / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
	CString strStatus;
	strStatus.Format("Z:: %.1f", fz);
	g_pParentWnd->SetStatusText(1, strStatus);
	Z_MouseMoved(point.x, rect.Height() - 1 - point.y, nFlags);
}

void CZWnd::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);
	CRect rctZ;
	GetClientRect(&rctZ);
	z.width = rctZ.right;
	z.height = rctZ.bottom;
	if (z.width < 10)
		z.width = 10;
	if (z.height < 10)
		z.height = 10;
	if (re.ResizeWindow)
		re.ResizeWindow(g_qeglobals.d_hwndZ, z.width, z.height);
	Invalidate(TRUE);
}

void CZWnd::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS *lpncsp)
{
	CWnd::OnNcCalcSize(bCalcValidRects, lpncsp);
}

void CZWnd::OnKillFocus(CWnd *pNewWnd)
{
	CWnd::OnKillFocus(pNewWnd);
	SendMessage(WM_NCACTIVATE, FALSE, 0);
}

void CZWnd::OnSetFocus(CWnd *pOldWnd)
{
	CWnd::OnSetFocus(pOldWnd);
	SendMessage(WM_NCACTIVATE, TRUE, 0);
}

void CZWnd::OnClose()
{
	CWnd::OnClose();
}

void CZWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
	CRect rect;
	GetClientRect(&rect);
	Drag_MouseUp(nFlags);
	if (!(nFlags & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
		::ReleaseCapture();
}

void CZWnd::OnMButtonUp(UINT nFlags, CPoint point)
{
	CRect rect;
	GetClientRect(&rect);
	Drag_MouseUp(nFlags);
	if (!(nFlags & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
		::ReleaseCapture();
}

void CZWnd::OnRButtonUp(UINT nFlags, CPoint point)
{
	CRect rect;
	GetClientRect(&rect);
	Drag_MouseUp(nFlags);
	if (!(nFlags & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
		::ReleaseCapture();
}

BOOL CZWnd::PreCreateWindow(CREATESTRUCT& cs)
{
	WNDCLASS wc;
	if (!::GetClassInfo(AfxGetInstanceHandle(), "QZ", &wc))
	{
		memset(&wc, 0, sizeof(wc));
		wc.style = CS_NOCLOSE;
		wc.lpszClassName = "QZ";
		wc.hCursor = ::LoadCursor(NULL, IDC_ARROW);
		wc.lpfnWndProc = ::DefWindowProc;
		if (!AfxRegisterClass(&wc))
			QE_Error("CZWnd RegisterClass: failed");
	}

	cs.lpszClass = "QZ";
	cs.lpszName = "Z";
	if (cs.style != QE3_CHILDSTYLE)
		cs.style = QE3_STYLE;

	return CWnd::PreCreateWindow(cs);
}

void CZWnd::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	g_pParentWnd->HandleKey(nChar, nRepCnt, nFlags, false);
}

BOOL CZWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
	return g_pParentWnd->OnMouseWheel(nFlags, zDelta, pt);
}

void CZWnd::OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	g_pParentWnd->OnKeyDown(nChar, nRepCnt, nFlags);
}
