#include "stdafx.h"
#include "PropPagePhysics.h"

IMPLEMENT_DYNCREATE(PropPagePhysics, SegmentPropertyPage)

PropPagePhysics::PropPagePhysics()
	: SegmentPropertyPage(0xa1)
{
	m_usePhysics = 0;
	m_bounceMin = 0;
	m_bounceMax = 0;
	m_impactKills = 0;
	m_impactEffects = 0;
	m_useBoundingBox = 0;
	m_boxMinX = 0;
	m_boxMaxX = 0;
	m_boxMinY = 0;
	m_boxMaxY = 0;
	m_boxMinZ = 0;
	m_boxMaxZ = 0;
	AddSpinEdit(0x3ee, 2, 0.05f, 0, 1, 0, 0);
	AddSpinEdit(0x3f0, 2, 0.05f, 0, 1, 0, 0);
	AddSpinEdit(0x3fd, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ff, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x402, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x404, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x406, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x408, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	SetMediaType(2);
}

PropPagePhysics::~PropPagePhysics()
{
}

void PropPagePhysics::ExchangePrimitive(bool save) // original name unknown
{
	PrimitiveTemplate *prim = m_prim;
	unsigned flags = prim->mAttributeFlags;

	if (save)
	{
		prim->mElasticity.mMin = m_bounceMin;
		m_prim->mElasticity.mMax = m_bounceMax;
		m_prim->mMin[0] = m_boxMinX;
		m_prim->mMin[1] = m_boxMinY;
		m_prim->mMin[2] = m_boxMinZ;
		m_prim->mMax[0] = m_boxMaxX;
		m_prim->mMax[1] = m_boxMaxY;
		m_prim->mMax[2] = m_boxMaxZ;
		m_prim->mAttributeFlags = (m_impactEffects ? FX_IMPACT_FX : 0) | (m_impactKills ? FX_IMPACT_KILLS : 0) | (m_useBoundingBox ? FX_USE_BBOX : 0) | (m_usePhysics ? FX_USE_PHYSICS : 0) | (flags & ~(FX_USE_PHYSICS | FX_USE_BBOX | FX_IMPACT_KILLS | FX_IMPACT_FX));
		SaveMediaHandles(&m_prim->mImpactFxHandles);
	}
	else
	{
		m_bounceMin = prim->mElasticity.mMin;
		m_bounceMax = prim->mElasticity.mMax;
		m_boxMinX = prim->mMin[0];
		m_boxMinY = prim->mMin[1];
		m_boxMinZ = prim->mMin[2];
		m_boxMaxX = prim->mMax[0];
		m_boxMaxY = prim->mMax[1];
		m_boxMaxZ = prim->mMax[2];
		m_usePhysics = (flags & FX_USE_PHYSICS) != 0;
		m_impactKills = (flags & FX_IMPACT_KILLS) != 0;
		m_impactEffects = (flags & FX_IMPACT_FX) != 0;
		m_useBoundingBox = (flags & FX_USE_BBOX) != 0;
		LoadMediaHandles(&prim->mImpactFxHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPagePhysics::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, 0x401, m_usePhysics);
	DDX_Text(pDX, 0x3ee, m_bounceMin);
	DDX_Text(pDX, 0x3f0, m_bounceMax);
	DDX_Check(pDX, 0x40e, m_impactKills);
	DDX_Check(pDX, 0x40f, m_impactEffects);
	DDX_Check(pDX, 0x410, m_useBoundingBox);
	DDX_Text(pDX, 0x3fd, m_boxMinX);
	DDX_Text(pDX, 0x3ff, m_boxMaxX);
	DDX_Text(pDX, 0x402, m_boxMinY);
	DDX_Text(pDX, 0x404, m_boxMaxY);
	DDX_Text(pDX, 0x406, m_boxMinZ);
	DDX_Text(pDX, 0x408, m_boxMaxZ);
	DDV_MinMax(pDX, 0x3ee, m_bounceMin, m_bounceMax, "BounceMin", "BounceMax");
	DDV_MinMax(pDX, 0x3fd, m_boxMinX, m_boxMaxX, "X min", "X max");
	DDV_MinMax(pDX, 0x402, m_boxMinY, m_boxMaxY, "Y min", "Y max");
	DDV_MinMax(pDX, 0x406, m_boxMinZ, m_boxMaxZ, "Z min", "Z max");
	DDV_MinMax(pDX, 0x3fd, m_boxMaxX - m_boxMinX, m_boxMaxZ - m_boxMinZ, "Width (X max - X min)", "Height (Z max - Z min)");
	DDV_MinMax(pDX, 0x402, m_boxMaxY - m_boxMinY, m_boxMaxZ - m_boxMinZ, "Width (Y max - Y min)", "Height (Z max - Z min)");
	if (!pDX->m_bSaveAndValidate)
		EnablePhysicsControls(m_usePhysics, m_impactEffects, m_useBoundingBox);
}

BEGIN_MESSAGE_MAP(PropPagePhysics, SegmentPropertyPage)
	ON_BN_CLICKED(1025, OnUpdatePhysics)
	ON_BN_CLICKED(1039, OnUpdatePhysics)
	ON_BN_CLICKED(1040, OnUpdatePhysics)
	ON_BN_CLICKED(1038, OnControlChanged)
	ON_EN_CHANGE(1006, OnControlChanged)
	ON_EN_CHANGE(1008, OnControlChanged)
	ON_EN_CHANGE(1021, OnControlChanged)
	ON_EN_CHANGE(1023, OnControlChanged)
	ON_EN_CHANGE(1026, OnControlChanged)
	ON_EN_CHANGE(1028, OnControlChanged)
	ON_EN_CHANGE(1030, OnControlChanged)
	ON_EN_CHANGE(1032, OnControlChanged)
END_MESSAGE_MAP()

void PropPagePhysics::EnablePhysicsControls(BOOL enable, BOOL playEffect, BOOL useBox) // original name unknown
{
	GetDlgItem(0x3ee)->EnableWindow(enable);
	GetDlgItem(0x3f0)->EnableWindow(enable);
	GetDlgItem(0x469)->EnableWindow(enable);
	GetDlgItem(0x46a)->EnableWindow(enable);
	GetDlgItem(0x46b)->EnableWindow(enable);
	GetDlgItem(0x40e)->EnableWindow(enable);
	GetDlgItem(0x40f)->EnableWindow(enable);
	EnableMediaList(enable && playEffect);
	GetDlgItem(0x410)->EnableWindow(enable);
	GetDlgItem(0x3fd)->EnableWindow(enable && useBox);
	GetDlgItem(0x3ff)->EnableWindow(enable && useBox);
	GetDlgItem(0x402)->EnableWindow(enable && useBox);
	GetDlgItem(0x404)->EnableWindow(enable && useBox);
	GetDlgItem(0x406)->EnableWindow(enable && useBox);
	GetDlgItem(0x408)->EnableWindow(enable && useBox);
	GetDlgItem(0x46c)->EnableWindow(enable && useBox);
	GetDlgItem(0x46d)->EnableWindow(enable && useBox);
	GetDlgItem(0x46e)->EnableWindow(enable && useBox);
}

void PropPagePhysics::OnUpdatePhysics() // original name unknown
{
	bool enable = ((CButton *)GetDlgItem(0x401))->GetCheck() == 1;
	bool playEffect = ((CButton *)GetDlgItem(0x40f))->GetCheck() == 1;
	bool useBox = ((CButton *)GetDlgItem(0x410))->GetCheck() == 1;
	EnablePhysicsControls(enable, playEffect, useBox);
	OnControlChanged();
}

BOOL PropPagePhysics::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	bool enable = ((CButton *)GetDlgItem(0x401))->GetCheck() == 1;
	bool playEffect = ((CButton *)GetDlgItem(0x40f))->GetCheck() == 1;
	bool useBox = ((CButton *)GetDlgItem(0x410))->GetCheck() == 1;
	EnablePhysicsControls(enable, playEffect, useBox);
	return TRUE;
}
