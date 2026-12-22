// PropPageEmitter.cpp : implementation file
//

#include "stdafx.h"
#include "PropPageEmitter.h"

IMPLEMENT_DYNCREATE(PropPageEmitter, SegmentPropertyPage)

PropPageEmitter::PropPageEmitter()
	: SegmentPropertyPage(0xb0)
{
	m_emitEffects = 0;
	m_densityMin = 0;
	m_densityMax = 0;
	m_varianceMin = 0;
	m_varianceMax = 0;
	AddSpinEdit(0x459, 2, 1.0f, 4, 0x7fffffff, 0, 0);
	AddSpinEdit(0x45a, 2, 1.0f, 4, 0x7fffffff, 0, 0);
	AddSpinEdit(0x45b, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x45c, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	SetMediaType(2);
}

PropPageEmitter::~PropPageEmitter()
{
}

void PropPageEmitter::ExchangePrimitive(bool save)
{
	PrimitiveTemplate *prim = m_prim;
	unsigned flags = prim->mAttributeFlags;

	if (save)
	{
		prim->mDensity.mMin = m_densityMin;
		m_prim->mDensity.mMax = m_densityMax;
		m_prim->mVariance.mMin = m_varianceMin;
		m_prim->mVariance.mMax = m_varianceMax;
		m_prim->mAttributeFlags = (m_emitEffects ? FX_EMIT_FX : 0) | (flags & ~FX_EMIT_FX);
		SaveMediaHandles(&m_prim->mEmitterFxHandles);
	}
	else
	{
		m_densityMin = prim->mDensity.mMin;
		m_densityMax = prim->mDensity.mMax;
		m_varianceMin = prim->mVariance.mMin;
		m_varianceMax = prim->mVariance.mMax;
		m_emitEffects = (flags & FX_EMIT_FX) != 0;
		LoadMediaHandles(&prim->mEmitterFxHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageEmitter::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, 0x457, m_emitEffects);
	DDX_Text(pDX, 0x459, m_densityMin);
	DDX_Text(pDX, 0x45a, m_densityMax);
	DDX_Text(pDX, 0x45b, m_varianceMin);
	DDX_Text(pDX, 0x45c, m_varianceMax);
	DDV_NoLessThan(pDX, 0x459, m_densityMin, 4.0f);
	DDV_NoLessThan(pDX, 0x45a, m_densityMax, 4.0f);
	if (!pDX->m_bSaveAndValidate)
		EnableMediaList(m_emitEffects);
}

BEGIN_MESSAGE_MAP(PropPageEmitter, SegmentPropertyPage)
	ON_BN_CLICKED(1111, OnEmitEffects)
	ON_EN_CHANGE(1113, OnControlChanged)
	ON_EN_CHANGE(1114, OnControlChanged)
	ON_EN_CHANGE(1115, OnControlChanged)
	ON_EN_CHANGE(1116, OnControlChanged)
END_MESSAGE_MAP()

void PropPageEmitter::OnEmitEffects()
{
	bool enable = ((CButton *)GetDlgItem(0x457))->GetCheck() == 1;
	EnableMediaList(enable);
	OnControlChanged();
}

BOOL PropPageEmitter::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	bool enable = ((CButton *)GetDlgItem(0x457))->GetCheck() == 1;
	EnableMediaList(enable);
	return TRUE;
}
