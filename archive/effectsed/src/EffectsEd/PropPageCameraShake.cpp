// PropPageCameraShake.cpp : implementation file
//

#include "stdafx.h"
#include "PropPageCameraShake.h"
#include "../src/universal/com_math.h"

IMPLEMENT_DYNCREATE(PropPageCameraShake, SegmentPropertyPage)

PropPageCameraShake::PropPageCameraShake()
	: SegmentPropertyPage(0xb4)
{
	m_radiusMin = 0;
	m_radiusMax = 0;
	m_intensityMin = 0;
	m_intensityMax = 0;
	AddSpinEdit(0x3ee, 2, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f0, 2, 1.0f, 0, 0x7fffffff, 0, 0);
}

PropPageCameraShake::~PropPageCameraShake()
{
}

void PropPageCameraShake::ExchangePrimitive(bool save)
{
	if (save)
	{
		m_prim->mRadius.mMin = m_radiusMin;
		m_prim->mRadius.mMax = m_radiusMax;
		m_prim->mElasticity.mMin = 16.0f - m_intensityMin;
		m_prim->mElasticity.mMax = 16.0f - m_intensityMax;
	}
	else
	{
		m_radiusMin = m_prim->mRadius.mMin;
		m_radiusMax = m_prim->mRadius.mMax;
		m_intensityMin = 16 - I_fround(m_prim->mElasticity.mMin);
		m_intensityMax = 16 - I_fround(m_prim->mElasticity.mMax);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageCameraShake::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	if (!pDX->m_bSaveAndValidate)
	{
		CSliderCtrl *sliderX = (CSliderCtrl *)GetDlgItem(0x45d);
		CSliderCtrl *sliderY = (CSliderCtrl *)GetDlgItem(0x45e);
		sliderX->SetRange(0, 16);
		sliderY->SetRange(0, 16);
	}
	DDX_Text(pDX, 0x3ee, m_radiusMin);
	DDX_Text(pDX, 0x3f0, m_radiusMax);
	DDX_Slider(pDX, 0x45d, m_intensityMin);
	DDX_Slider(pDX, 0x45e, m_intensityMax);
	DDV_NonNegative(pDX, 0x3ee, m_radiusMin);
	DDV_NonNegative(pDX, 0x3f0, m_radiusMax);
}

BEGIN_MESSAGE_MAP(PropPageCameraShake, SegmentPropertyPage)
	ON_WM_VSCROLL()
	ON_EN_CHANGE(1006, OnControlChanged)
	ON_EN_CHANGE(1008, OnControlChanged)
END_MESSAGE_MAP()

void PropPageCameraShake::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	OnControlChanged();
	SegmentPropertyPage::OnVScroll(nSBCode, nPos, pScrollBar);
}

BOOL PropPageCameraShake::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	return TRUE;
}
