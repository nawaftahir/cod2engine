#include "stdafx.h"
#include "EffectsEdShared.h"
#include <math.h>
#include "WorldToolBar.h"

WorldToolBar::WorldToolBar() // original name unknown
{
}

WorldToolBar::~WorldToolBar() // original name unknown
{
}

BEGIN_MESSAGE_MAP(WorldToolBar, CToolBar)
	ON_COMMAND(0x8064, OnTimeScaleChanged)
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

BOOL WorldToolBar::CreateEx(CWnd *pParentWnd, DWORD dwCtrlStyle, DWORD dwStyle, CRect rcBorders, UINT nID)
{
	if (!CToolBar::CreateEx(pParentWnd, dwCtrlStyle, dwStyle, rcBorders, nID) || !LoadToolBar(167))
		return FALSE;

	SetHeight(30);
	SetButtonInfo(0, 0x8058, TBBS_SEPARATOR, 60);
	SetButtonInfo(1, 0x8059, TBBS_SEPARATOR, 150);
	GetItemRect(0, &rcBorders);
	rcBorders.left += 4;
	rcBorders.right -= 4;
	m_edit.Create(WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL | ES_RIGHT, rcBorders, this, 0x8058);
	GetItemRect(1, &rcBorders);
	m_slider.Create(WS_CHILD | WS_VISIBLE, rcBorders, this, 0x8059);
	m_edit.SetDecimals(2);
	m_edit.SetValue(GetEffectPlay()->GetTimeScale());
	m_slider.SetRange(0, 1000);
	m_slider.ClearTics();
	m_slider.SetPos(500 - (int)(log10(GetEffectPlay()->GetTimeScale()) * -500.0));

	float step = 0.1f;
	float value = 0.2f;
	do
	{
		m_slider.SetTic(500 - (int)(log10(value) * -500.0));
		if (value >= step * 10.0f)
			step *= 10.0f;
		value += step;
	} while (value < 10.0);
	return TRUE;
}

void WorldToolBar::OnTimeScaleChanged() // original name unknown
{
	float value = m_edit.GetValue();
	GetEffectPlay()->SetTimeScale(value);
	m_slider.SetPos(500 - (int)(log10(GetEffectPlay()->GetTimeScale()) * -500.0));
}

void WorldToolBar::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	if (pScrollBar->GetDlgCtrlID() != 0x8059)
	{
		CToolBar::OnHScroll(nSBCode, nPos, pScrollBar);
		return;
	}
	float value = (float)pow(10.0, (m_slider.GetPos() - 500) * 0.002);
	GetEffectPlay()->SetTimeScale(value);
	m_edit.SetValue(GetEffectPlay()->GetTimeScale());
}
