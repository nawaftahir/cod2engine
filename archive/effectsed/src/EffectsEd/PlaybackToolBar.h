#pragma once
#include "PositiveNumEdit.h"

// the "Playback Toolbar" of the View menu
class PlaybackToolBar : public CToolBar
{
public:
	PlaybackToolBar();
	virtual ~PlaybackToolBar();

	BOOL CreateEx(CWnd *pParentWnd, DWORD dwCtrlStyle, DWORD dwStyle, CRect rcBorders, UINT nID);

	PositiveNumEdit m_edit;
	CSliderCtrl m_slider;

protected:
	afx_msg void OnRepeatRateChanged();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	DECLARE_MESSAGE_MAP()
};
