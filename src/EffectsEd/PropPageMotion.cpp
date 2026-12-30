#include "stdafx.h"
#include "PropPageMotion.h"

#include "EffectsEdShared.h"

IMPLEMENT_DYNCREATE(PropPageMotion, SegmentPropertyPage)

PropPageMotion::PropPageMotion()
	: SegmentPropertyPage(0xa0)
{
	m_velocityRelative = 0;
	m_velocity2Relative = 0;
	m_randomVelocity = 0;
	m_randomVelocity2 = 0;
	for (int i = 0; i < 3; i++)
		m_scale1[i] = 1.0f;
	for (int i = 0; i < 3; i++)
		m_scale2[i] = 1.0f;
	m_windMin = 0;
	m_windMax = 0;
	m_affectedByWind = 0;
	m_gravityMin = 0;
	m_gravityMax = 0;
	AddSpinEdit(0x449, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x44a, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x411, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	AddSpinEdit(0x413, 2, 1.0f, 0x80000000, 0x7fffffff, 0, 0);
	m_graph1.InitGraph(2, 1, 1);
	m_graph2.InitGraph(2, 1, 1);
}

PropPageMotion::~PropPageMotion()
{
}

void PropPageMotion::ExchangePrimitive(bool save) // original name unknown
{
	unsigned flags = m_prim->mAttributeFlags;

	ExchangeChannel(save, 1, 0, &m_prim->mFxChannels[FXCHAN_VELOCITY_X], &m_graph1, &m_scale1[0], NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_VELOCITY_Y], &m_graph1, &m_scale1[1], NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 2, &m_prim->mFxChannels[FXCHAN_VELOCITY_Z], &m_graph1, &m_scale1[2], NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 3, &m_prim->mFxChannels[FXCHAN_VELOCITY_X_RAND], &m_graph1, NULL, NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 4, &m_prim->mFxChannels[FXCHAN_VELOCITY_Y_RAND], &m_graph1, NULL, NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 5, &m_prim->mFxChannels[FXCHAN_VELOCITY_Z_RAND], &m_graph1, NULL, NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 0, &m_prim->mFxChannels[FXCHAN_VELOCITY2_X], &m_graph2, &m_scale2[0], NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_VELOCITY2_Y], &m_graph2, &m_scale2[1], NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 2, &m_prim->mFxChannels[FXCHAN_VELOCITY2_Z], &m_graph2, &m_scale2[2], NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 3, &m_prim->mFxChannels[FXCHAN_VELOCITY2_X_RAND], &m_graph2, NULL, NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 4, &m_prim->mFxChannels[FXCHAN_VELOCITY2_Y_RAND], &m_graph2, NULL, NULL, 0.0f, 0.5f);
	ExchangeChannel(save, 1, 5, &m_prim->mFxChannels[FXCHAN_VELOCITY2_Z_RAND], &m_graph2, NULL, NULL, 0.0f, 0.5f);
	if (save)
	{
		m_prim->mWindModifier.mMin = m_windMin;
		m_prim->mWindModifier.mMax = m_windMax;
		m_prim->mGravity.mMin = m_gravityMin;
		m_prim->mGravity.mMax = m_gravityMax;
		m_prim->mAttributeFlags = (m_affectedByWind ? FX_AFFECTED_BY_WIND : 0) | (m_velocity2Relative ? 0 : FX_ABSOLUTE_VEL2) | (m_velocityRelative ? 0 : FX_ABSOLUTE_VEL)
			| (m_randomVelocity2 ? FX_RAND_VELOCITY2 : 0) | (m_randomVelocity ? FX_RAND_VELOCITY : 0) | (flags & ~(FX_RAND_VELOCITY | FX_RAND_VELOCITY2 | FX_ABSOLUTE_VEL | FX_ABSOLUTE_VEL2 | FX_AFFECTED_BY_WIND));
	}
	else
	{
		PrimitiveTemplate *prim = m_prim;
		m_windMin = prim->mWindModifier.mMin;
		m_windMax = prim->mWindModifier.mMax;
		m_gravityMin = prim->mGravity.mMin;
		m_gravityMax = prim->mGravity.mMax;
		m_velocityRelative = (flags & FX_ABSOLUTE_VEL) == 0;
		m_velocity2Relative = (flags & FX_ABSOLUTE_VEL2) == 0;
		m_affectedByWind = (flags & FX_AFFECTED_BY_WIND) != 0;
		m_randomVelocity = (flags & FX_RAND_VELOCITY) != 0;
		m_randomVelocity2 = (flags & FX_RAND_VELOCITY2) != 0;
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageMotion::UpdateScaleNames() // original name unknown
{
	const char **names;

	m_graph1.SetRelativeToAxis(m_velocityRelative != 0);
	m_graph2.SetRelativeToAxis(m_velocity2Relative != 0);
	names = g_axisNames[1];
	if (!m_velocityRelative)
		names = g_axisNames[0];
	GetDlgItem(0x46a)->SetWindowText(va("%s Scale", names[0]));
	GetDlgItem(0x46b)->SetWindowText(va("%s Scale", names[1]));
	GetDlgItem(0x46c)->SetWindowText(va("%s Scale", names[2]));
	names = g_axisNames[1];
	if (!m_velocity2Relative)
		names = g_axisNames[0];
	GetDlgItem(0x46d)->SetWindowText(va("%s Scale", names[0]));
	GetDlgItem(0x46e)->SetWindowText(va("%s Scale", names[1]));
	GetDlgItem(0x46f)->SetWindowText(va("%s Scale", names[2]));
}

void PropPageMotion::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, 0x442, m_velocityRelative);
	DDX_Check(pDX, 0x447, m_velocity2Relative);
	DDX_Text(pDX, 0x3fb, m_scale1[0]);
	DDX_Text(pDX, 0x3fc, m_scale1[1]);
	DDX_Text(pDX, 0x3fd, m_scale1[2]);
	DDX_Text(pDX, 0x3fe, m_scale2[0]);
	DDX_Text(pDX, 0x3ff, m_scale2[1]);
	DDX_Text(pDX, 0x400, m_scale2[2]);
	DDX_Check(pDX, 0x44d, m_randomVelocity);
	DDX_Check(pDX, 0x44c, m_randomVelocity2);
	DDX_Check(pDX, 0x448, m_affectedByWind);
	DDX_Text(pDX, 0x449, m_windMin);
	DDX_Text(pDX, 0x44a, m_windMax);
	DDX_Text(pDX, 0x411, m_gravityMin);
	DDX_Text(pDX, 0x413, m_gravityMax);
	DDV_NonNegative(pDX, 0x3fb, m_scale1[0]);
	DDV_NonNegative(pDX, 0x3fc, m_scale1[1]);
	DDV_NonNegative(pDX, 0x3fd, m_scale1[2]);
	DDV_NonNegative(pDX, 0x3fe, m_scale2[0]);
	DDV_NonNegative(pDX, 0x3ff, m_scale2[1]);
	DDV_NonNegative(pDX, 0x400, m_scale2[2]);
	UpdateScaleNames();
}

BEGIN_MESSAGE_MAP(PropPageMotion, SegmentPropertyPage)
	ON_EN_CHANGE(1097, OnControlChanged)
	ON_EN_CHANGE(1098, OnControlChanged)
	ON_EN_CHANGE(1041, OnControlChanged)
	ON_EN_CHANGE(1043, OnControlChanged)
	ON_BN_CLICKED(1090, OnControlChanged)
	ON_BN_CLICKED(1095, OnControlChanged)
	ON_EN_CHANGE(1019, OnControlChanged)
	ON_EN_CHANGE(1020, OnControlChanged)
	ON_EN_CHANGE(1021, OnControlChanged)
	ON_EN_CHANGE(1022, OnControlChanged)
	ON_EN_CHANGE(1023, OnControlChanged)
	ON_EN_CHANGE(1024, OnControlChanged)
	ON_NOTIFY(1, 1291, OnGraphChanged)
	ON_NOTIFY(1, 1290, OnGraphChanged)
	ON_BN_CLICKED(1101, OnControlChanged)
	ON_BN_CLICKED(1100, OnControlChanged)
	ON_BN_CLICKED(1096, OnAffectedByWind)
END_MESSAGE_MAP()

void PropPageMotion::OnAffectedByWind()
{
	bool enable = ((CButton *)GetDlgItem(0x448))->GetCheck() == 1;
	GetDlgItem(0x449)->EnableWindow(enable);
	GetDlgItem(0x44a)->EnableWindow(enable);
	GetDlgItem(0x47d)->EnableWindow(enable);
	OnControlChanged();
}

BOOL PropPageMotion::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	m_graph1.SubclassDlgItem(0x50b, this);
	m_graph2.SubclassDlgItem(0x50a, this);
	bool enable = ((CButton *)GetDlgItem(0x448))->GetCheck() == 1;
	GetDlgItem(0x449)->EnableWindow(enable);
	GetDlgItem(0x44a)->EnableWindow(enable);
	GetDlgItem(0x47d)->EnableWindow(enable);
	return TRUE;
}
