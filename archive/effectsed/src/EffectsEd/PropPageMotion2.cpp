// PropPageMotion2.cpp : implementation file
//

#include "stdafx.h"
#include "PropPageMotion2.h"

IMPLEMENT_DYNCREATE(PropPageMotion2, SegmentPropertyPage)

PropPageMotion2::PropPageMotion2()
	: SegmentPropertyPage(0x50d)
{
	m_rotationMin = 0;
	m_rotationMax = 0;
	m_randomRotationDelta = 0;
	AddSpinEdit(0x3f7, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f8, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	m_graph.InitGraph(0, 1, 1);
}

PropPageMotion2::~PropPageMotion2()
{
}

void PropPageMotion2::ExchangePrimitive(bool save)
{
	unsigned flags = m_prim->mAttributeFlags;

	ExchangeChannel(save, 1, 0, &m_prim->mFxChannels[FXCHAN_ROTATION_DELTA], &m_graph, &m_rotationScale, NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_ROTATION_DELTA_RAND], &m_graph, NULL, NULL, 0.0f, 0.5f);
	if (save)
	{
		m_prim->mRotation.mMin = m_rotationMin;
		m_prim->mRotation.mMax = m_rotationMax;
		m_prim->mAttributeFlags = (m_randomRotationDelta ? FX_RAND_ROTATION_DELTA : 0) | (flags & ~FX_RAND_ROTATION_DELTA);
	}
	else
	{
		m_rotationMin = m_prim->mRotation.mMin;
		m_rotationMax = m_prim->mRotation.mMax;
		m_randomRotationDelta = (flags & FX_RAND_ROTATION_DELTA) != 0;
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageMotion2::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Text(pDX, 0x3f7, m_rotationMin);
	DDX_Text(pDX, 0x3f8, m_rotationMax);
	DDX_Text(pDX, 0x3f9, m_rotationScale);
	DDX_Check(pDX, 1099, m_randomRotationDelta);
	DDV_NonNegative(pDX, 0x3f9, m_rotationScale);
}

BEGIN_MESSAGE_MAP(PropPageMotion2, SegmentPropertyPage)
	ON_EN_CHANGE(1015, OnControlChanged)
	ON_EN_CHANGE(1016, OnControlChanged)
	ON_EN_CHANGE(1017, OnControlChanged)
	ON_NOTIFY(1, 1287, OnGraphChanged)
	ON_BN_CLICKED(1099, OnControlChanged)
END_MESSAGE_MAP()

BOOL PropPageMotion2::OnInitDialog()
{
	bool enable = false;

	SegmentPropertyPage::OnInitDialog();
	m_graph.SubclassDlgItem(0x507, this);
	switch (m_prim->mType)
	{
	case PT_PARTICLE:
	case PT_ORIENTEDPARTICLE:
	case PT_CLOUD:
		enable = true;
	}
	GetDlgItem(0x3f7)->EnableWindow(enable);
	GetDlgItem(0x3f8)->EnableWindow(enable);
	GetDlgItem(0x507)->EnableWindow(enable);
	GetDlgItem(1099)->EnableWindow(enable);
	GetDlgItem(0x3f9)->EnableWindow(enable);
	GetDlgItem(0x467)->EnableWindow(enable);
	return TRUE;
}
