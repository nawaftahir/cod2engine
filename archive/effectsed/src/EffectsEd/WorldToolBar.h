#pragma once
#include "PositiveNumEdit.h"

// the "World Toolbar" of the View menu
class WorldToolBar : public CToolBar
{
public:
	WorldToolBar();
	virtual ~WorldToolBar();

	BOOL CreateEx(CWnd *pParentWnd, DWORD dwCtrlStyle, DWORD dwStyle, CRect rcBorders, UINT nID);

	PositiveNumEdit m_edit;
	CSliderCtrl m_slider;

protected:
	afx_msg void OnTimeScaleChanged();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	DECLARE_MESSAGE_MAP()
};
