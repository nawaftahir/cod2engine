// PropPageModel.cpp : implementation file
//

#include "stdafx.h"
#include "PropPageModel.h"

IMPLEMENT_DYNCREATE(PropPageModel, SegmentPropertyPage)

PropPageModel::PropPageModel()
	: SegmentPropertyPage(0xb3)
{
	m_pitchMin = 0;
	m_pitchMax = 0;
	m_yawMin = 0;
	m_yawMax = 0;
	m_rollMin = 0;
	m_rollMax = 0;
	m_pitchDeltaMin = 0;
	m_pitchDeltaMax = 0;
	m_yawDeltaMin = 0;
	m_yawDeltaMax = 0;
	m_rollDeltaMin = 0;
	m_rollDeltaMax = 0;
	m_attachModel = 0;
	AddSpinEdit(0x404, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f7, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x406, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f8, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x408, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ee, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x40a, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f0, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x40c, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3fd, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x411, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ff, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	SetMediaType(1);
}

PropPageModel::~PropPageModel()
{
}

void PropPageModel::ExchangePrimitive(bool save)
{
	PrimitiveTemplate *prim = m_prim;
	unsigned flags = prim->mAttributeFlags;

	if (save)
	{
		prim->mAngle1.mMin = m_pitchMin;
		m_prim->mAngle1.mMax = m_pitchMax;
		m_prim->mAngle2.mMin = m_yawMin;
		m_prim->mAngle2.mMax = m_yawMax;
		m_prim->mAngle3.mMin = m_rollMin;
		m_prim->mAngle3.mMax = m_rollMax;
		m_prim->mAngle1Delta.mMin = m_pitchDeltaMin;
		m_prim->mAngle1Delta.mMax = m_pitchDeltaMax;
		m_prim->mAngle2Delta.mMin = m_yawDeltaMin;
		m_prim->mAngle2Delta.mMax = m_yawDeltaMax;
		m_prim->mAngle3Delta.mMin = m_rollDeltaMin;
		m_prim->mAngle3Delta.mMax = m_rollDeltaMax;
		m_prim->mAttributeFlags = (m_attachModel ? FX_USE_MODEL : 0) | (flags & ~FX_USE_MODEL);
		SaveMediaHandles(&m_prim->mMediaHandles);
	}
	else
	{
		m_pitchMin = prim->mAngle1.mMin;
		m_pitchMax = prim->mAngle1.mMax;
		m_yawMin = prim->mAngle2.mMin;
		m_yawMax = prim->mAngle2.mMax;
		m_rollMin = prim->mAngle3.mMin;
		m_rollMax = prim->mAngle3.mMax;
		m_pitchDeltaMin = prim->mAngle1Delta.mMin;
		m_pitchDeltaMax = prim->mAngle1Delta.mMax;
		m_yawDeltaMin = prim->mAngle2Delta.mMin;
		m_yawDeltaMax = prim->mAngle2Delta.mMax;
		m_rollDeltaMin = prim->mAngle3Delta.mMin;
		m_rollDeltaMax = prim->mAngle3Delta.mMax;
		m_attachModel = (flags & FX_USE_MODEL) != 0;
		LoadMediaHandles(&prim->mMediaHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageModel::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Text(pDX, 0x404, m_pitchMin);
	DDX_Text(pDX, 0x3f7, m_pitchMax);
	DDX_Text(pDX, 0x406, m_yawMin);
	DDX_Text(pDX, 0x3f8, m_yawMax);
	DDX_Text(pDX, 0x408, m_rollMin);
	DDX_Text(pDX, 0x3ee, m_rollMax);
	DDX_Text(pDX, 0x40a, m_pitchDeltaMin);
	DDX_Text(pDX, 0x3f0, m_pitchDeltaMax);
	DDX_Text(pDX, 0x40c, m_yawDeltaMin);
	DDX_Text(pDX, 0x3fd, m_yawDeltaMax);
	DDX_Text(pDX, 0x411, m_rollDeltaMin);
	DDX_Text(pDX, 0x3ff, m_rollDeltaMax);
	DDX_Check(pDX, 0x401, m_attachModel);
	if (!pDX->m_bSaveAndValidate)
		EnableMediaList(m_attachModel);
}

BEGIN_MESSAGE_MAP(PropPageModel, SegmentPropertyPage)
	ON_BN_CLICKED(1025, OnAttachModel)
	ON_EN_CHANGE(1028, OnControlChanged)
	ON_EN_CHANGE(1015, OnControlChanged)
	ON_EN_CHANGE(1030, OnControlChanged)
	ON_EN_CHANGE(1016, OnControlChanged)
	ON_EN_CHANGE(1032, OnControlChanged)
	ON_EN_CHANGE(1006, OnControlChanged)
	ON_EN_CHANGE(1034, OnControlChanged)
	ON_EN_CHANGE(1008, OnControlChanged)
	ON_EN_CHANGE(1036, OnControlChanged)
	ON_EN_CHANGE(1021, OnControlChanged)
	ON_EN_CHANGE(1041, OnControlChanged)
	ON_EN_CHANGE(1023, OnControlChanged)
END_MESSAGE_MAP()

void PropPageModel::OnAttachModel()
{
	bool enable = ((CButton *)GetDlgItem(0x401))->GetCheck() == 1;
	EnableMediaList(enable);
	OnControlChanged();
}

BOOL PropPageModel::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	bool enable = ((CButton *)GetDlgItem(0x401))->GetCheck() == 1;
	EnableMediaList(enable);
	return TRUE;
}
