#include "stdafx.h"
#include "PropPageLine.h"

IMPLEMENT_DYNCREATE(PropPageLine, SegmentPropertyPage)

PropPageLine::PropPageLine()
	: SegmentPropertyPage(0xac)
{
	m_endForwardMin = 0;
	m_endForwardMax = 0;
	m_endRightMin = 0;
	m_endRightMax = 0;
	m_endUpMin = 0;
	m_endUpMax = 0;
	m_relativeToAxis = 0;
	m_endpointIsOffset = 0;
	m_playEndpointEffect = 0;
	m_endpointMode = -1;
	AddSpinEdit(0x3f7, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f8, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ee, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3f0, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3fd, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x3ff, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	SetMediaType(2);
}

PropPageLine::~PropPageLine()
{
}

void PropPageLine::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Text(pDX, 0x3f7, m_endForwardMin);
	DDX_Text(pDX, 0x3f8, m_endForwardMax);
	DDX_Text(pDX, 0x3ee, m_endRightMin);
	DDX_Text(pDX, 0x3f0, m_endRightMax);
	DDX_Text(pDX, 0x3fd, m_endUpMin);
	DDX_Text(pDX, 0x3ff, m_endUpMax);
	DDX_Check(pDX, 0x401, m_relativeToAxis);
	DDX_Check(pDX, 0x40e, m_endpointIsOffset);
	DDX_Check(pDX, 0x410, m_playEndpointEffect);
	DDX_Radio(pDX, 0x452, m_endpointMode);
	if (!pDX->m_bSaveAndValidate)
	{
		((CButton *)GetDlgItem(0x452))->SetCheck(m_endpointMode == 0);
		((CButton *)GetDlgItem(0x451))->SetCheck(m_endpointMode != 0);
		SetAxisLabels(m_relativeToAxis, 0x464, 0x465, 0x466);
		EnableEndpointControls(m_endpointMode == 1, m_endpointIsOffset, m_playEndpointEffect);
	}
}

void PropPageLine::ExchangePrimitive(bool save) // original name unknown
{
	PrimitiveTemplate *prim = m_prim;
	unsigned spawnFlags = prim->mSpawnFlags;
	unsigned attributeFlags = prim->mAttributeFlags;

	if (save)
	{
		prim->mOrigin2X.mMin = m_endForwardMin;
		m_prim->mOrigin2X.mMax = m_endForwardMax;
		m_prim->mOrigin2Y.mMin = m_endRightMin;
		m_prim->mOrigin2Y.mMax = m_endRightMax;
		m_prim->mOrigin2Z.mMin = m_endUpMin;
		m_prim->mOrigin2Z.mMax = m_endUpMax;
		m_prim->mSpawnFlags = (m_relativeToAxis ? 0 : FX_CHEAP_ORG2_CALC) | (m_endpointIsOffset ? FX_ORG2_IS_OFFSET : 0) | (m_playEndpointEffect ? FX_TRACE_IMPACT_FX : 0) | (m_endpointMode == 1 ? FX_ORG2_FROM_TRACE : 0) | (spawnFlags & ~(FX_ORG2_FROM_TRACE | FX_TRACE_IMPACT_FX | FX_ORG2_IS_OFFSET | FX_CHEAP_ORG2_CALC));
		m_prim->mAttributeFlags = attributeFlags;
		SaveMediaHandles(&m_prim->mImpactFxHandles);
	}
	else
	{
		m_endForwardMin = prim->mOrigin2X.mMin;
		m_endForwardMax = prim->mOrigin2X.mMax;
		m_endRightMin = prim->mOrigin2Y.mMin;
		m_endRightMax = prim->mOrigin2Y.mMax;
		m_endUpMin = prim->mOrigin2Z.mMin;
		m_endUpMax = prim->mOrigin2Z.mMax;
		m_endpointMode = (spawnFlags & FX_ORG2_FROM_TRACE) != 0;
		m_endpointIsOffset = (spawnFlags & FX_ORG2_IS_OFFSET) != 0;
		m_relativeToAxis = (spawnFlags & FX_CHEAP_ORG2_CALC) == 0;
		m_playEndpointEffect = (spawnFlags & FX_TRACE_IMPACT_FX) != 0;
		LoadMediaHandles(&prim->mImpactFxHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

BEGIN_MESSAGE_MAP(PropPageLine, SegmentPropertyPage)
	ON_BN_CLICKED(1040, OnUpdateEndpoint)
	ON_BN_CLICKED(1106, OnUseSpecifiedEndpoint)
	ON_BN_CLICKED(1105, OnUseTraceEndpoint)
	ON_BN_CLICKED(1025, OnEndpointRelativeToAxis)
	ON_BN_CLICKED(1038, OnUpdateEndpoint)
	ON_EN_CHANGE(1015, OnControlChanged)
	ON_EN_CHANGE(1016, OnControlChanged)
	ON_EN_CHANGE(1006, OnControlChanged)
	ON_EN_CHANGE(1008, OnControlChanged)
	ON_EN_CHANGE(1021, OnControlChanged)
	ON_EN_CHANGE(1023, OnControlChanged)
END_MESSAGE_MAP()

void PropPageLine::EnableEndpointControls(BOOL enable, BOOL second, BOOL third) // original name unknown
{
	GetDlgItem(0x40e)->EnableWindow(enable);
	GetDlgItem(0x3f7)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x3f8)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x3ee)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x3f0)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x3fd)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x3ff)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x463)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x464)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x465)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x466)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x401)->EnableWindow((!second && enable) ? FALSE : TRUE);
	GetDlgItem(0x410)->EnableWindow(enable);
	GetDlgItem(0x476)->EnableWindow(enable);
	EnableMediaList(enable && third);
}

void PropPageLine::OnUpdateEndpoint() // original name unknown
{
	bool enable = ((CButton *)GetDlgItem(0x451))->GetCheck() == 1;
	bool second = ((CButton *)GetDlgItem(0x40e))->GetCheck() == 1;
	bool third = ((CButton *)GetDlgItem(0x410))->GetCheck() == 1;
	EnableEndpointControls(enable, second, third);
	OnControlChanged();
}

void PropPageLine::OnUseSpecifiedEndpoint() // original name unknown
{
	BOOL second = ((CButton *)GetDlgItem(0x40e))->GetCheck() == 1;
	BOOL third = ((CButton *)GetDlgItem(0x410))->GetCheck() == 1;
	((CButton *)GetDlgItem(0x452))->SetCheck(1);
	((CButton *)GetDlgItem(0x451))->SetCheck(0);
	EnableEndpointControls(FALSE, second, third);
	OnControlChanged();
}

void PropPageLine::OnUseTraceEndpoint() // original name unknown
{
	bool second = ((CButton *)GetDlgItem(0x40e))->GetCheck() == 1;
	bool third = ((CButton *)GetDlgItem(0x410))->GetCheck() == 1;
	((CButton *)GetDlgItem(0x452))->SetCheck(0);
	((CButton *)GetDlgItem(0x451))->SetCheck(1);
	EnableEndpointControls(TRUE, second, third);
	OnControlChanged();
}

void PropPageLine::OnEndpointRelativeToAxis() // original name unknown
{
	bool axis = ((CButton *)GetDlgItem(0x401))->GetCheck() == 1;
	SetAxisLabels(axis, 0x464, 0x465, 0x466);
	OnControlChanged();
}

BOOL PropPageLine::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	bool enable = ((CButton *)GetDlgItem(0x451))->GetCheck() == 1;
	bool second = ((CButton *)GetDlgItem(0x40e))->GetCheck() == 1;
	bool third = ((CButton *)GetDlgItem(0x410))->GetCheck() == 1;
	EnableEndpointControls(enable, second, third);
	bool axis = ((CButton *)GetDlgItem(0x401))->GetCheck() == 1;
	SetAxisLabels(axis, 0x464, 0x465, 0x466);
	return TRUE;
}
