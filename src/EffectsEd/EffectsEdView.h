#pragma once

#define TH_VIEW_REFRESH 1

class EffectsEdDoc;

class EffectsEdView : public CView
{
protected:
	EffectsEdView();
	DECLARE_DYNCREATE(EffectsEdView)

public:
	EffectsEdDoc *GetDocument();
	virtual void OnDraw(CDC *pDC);
	virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
	virtual BOOL Create(LPCTSTR lpszClassName, LPCTSTR lpszWindowName, DWORD dwStyle, const RECT &rect, CWnd *pParentWnd, UINT nID, CCreateContext *pContext = NULL);
protected:
	virtual BOOL OnPreparePrinting(CPrintInfo *pInfo);
	virtual void OnBeginPrinting(CDC *pDC, CPrintInfo *pInfo);
	virtual void OnEndPrinting(CDC *pDC, CPrintInfo *pInfo);

public:
	virtual ~EffectsEdView();
	bool IsDragging();

protected:
	UINT_PTR m_ViewRefreshTimerHandle;
	bool m_bRightDrag;
	bool m_bLeftDrag;
	bool m_bMiddleDrag;
	POINT m_ptCursor;

	afx_msg void OnSetFocus(CWnd *pOldWnd);
	afx_msg void OnDestroy();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg BOOL OnEraseBkgnd(CDC *pDC);
	afx_msg void OnTimer(UINT nIDEvent);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnCancelMode();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG
inline EffectsEdDoc *EffectsEdView::GetDocument()
{
	return (EffectsEdDoc *)m_pDocument;
}
#endif
