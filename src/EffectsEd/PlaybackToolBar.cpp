#include "stdafx.h"
#include "EffectsEdShared.h"
#include <math.h>
#include "PlaybackToolBar.h"

PlaybackToolBar::PlaybackToolBar() // original name unknown
{
}

PlaybackToolBar::~PlaybackToolBar() // original name unknown
{
}

BEGIN_MESSAGE_MAP(PlaybackToolBar, CToolBar)
	ON_COMMAND(0x8064, OnRepeatRateChanged)
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL PlaybackToolBar::CreateEx(CWnd *pParentWnd, DWORD dwCtrlStyle, DWORD dwStyle, CRect rcBorders, UINT nID)
{
	if (!CToolBar::CreateEx(pParentWnd, dwCtrlStyle, dwStyle, rcBorders, nID) || !LoadToolBar(158))
		return FALSE;

	SetHeight(30);
	SetButtonInfo(5, 0x805a, TBBS_SEPARATOR, 60);
	SetButtonInfo(6, 0x805b, TBBS_SEPARATOR, 150);
	GetItemRect(5, &rcBorders);
	rcBorders.right -= 4;
	rcBorders.left += 4;
	m_edit.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_RIGHT, rcBorders, this, 0x805a);
	GetItemRect(6, &rcBorders);
	m_slider.Create(WS_CHILD | WS_VISIBLE, rcBorders, this, 0x805b);
	m_edit.SetDecimals(3);
	m_edit.SetValue(GetEffectPlay()->GetRepeatRate());
	m_slider.SetRange(0, 1000);
	m_slider.ClearTics();
	m_slider.SetPos((int)(log10(GetEffectPlay()->GetRepeatRate()) * 500.0 + 650.515));

	float step = 0.01f;
	float value = 0.06f;
	do
	{
		m_slider.SetTic((int)(log10(value) * 500.0 + 650.515));
		if (value >= step * 10.0f)
			step *= 10.0f;
		value += step;
	} while (value < 5.0);
	return TRUE;
}

void PlaybackToolBar::OnRepeatRateChanged() // original name unknown
{
	float value = m_edit.GetValue();
	GetEffectPlay()->SetRepeatRate(value);
	m_slider.SetPos((int)(log10(GetEffectPlay()->GetRepeatRate()) * 500.0 + 650.515));
}

void PlaybackToolBar::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	if (pScrollBar->GetDlgCtrlID() != 0x805b)
	{
		CToolBar::OnHScroll(nSBCode, nPos, pScrollBar);
		return;
	}
	float value = (float)pow(10.0, (m_slider.GetPos() - 650.515) * 0.002);
	GetEffectPlay()->SetRepeatRate(value);
	m_edit.SetValue(GetEffectPlay()->GetRepeatRate());
}
