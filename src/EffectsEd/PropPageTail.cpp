#include "stdafx.h"
#include "PropPageTail.h"

IMPLEMENT_DYNCREATE(PropPageTail, SegmentPropertyPage)

PropPageTail::PropPageTail()
	: SegmentPropertyPage(0xb1)
{
	m_sizeScale = 1.0f;
	m_size2Scale = 1.0f;
	m_nonuniformScale = 0;
	m_randomSize = 0;
	m_randomSize2 = 0;
	m_randomLength = 0;
	m_useLength = 0;
	AddSpinEdit(0x4f2, 3, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x4e9, 3, 1.0f, 0, 0x7fffffff, 0, 0);
	AddSpinEdit(0x4ec, 3, 1.0f, 0, 0x7fffffff, 0, 0);
	m_graph1.InitGraph(0, 1, 0);
	m_graph2.InitGraph(0, 1, 0);
	m_graph3.InitGraph(0, 1, 0);
}

PropPageTail::~PropPageTail()
{
}

void PropPageTail::ExchangePrimitive(bool save) // original name unknown
{
	unsigned flags = m_prim->mAttributeFlags;

	ExchangeChannel(save, 1, 0, &m_prim->mFxChannels[FXCHAN_LENGTH], &m_graph1, &m_lengthScale, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_LENGTH_RAND], &m_graph1, NULL, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 1, 0, &m_prim->mFxChannels[FXCHAN_SIZE], &m_graph2, &m_sizeScale, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_SIZE_RAND], &m_graph2, NULL, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 1, 0, &m_prim->mFxChannels[FXCHAN_SIZE2], &m_graph3, &m_size2Scale, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_SIZE2_RAND], &m_graph3, NULL, NULL, 0.0f, 0.0f);
	if (save)
	{
		m_prim->mNonUniformScale = m_nonuniformScale != 0;
		m_prim->useLength = m_useLength != 0;
		m_prim->mAttributeFlags = (m_randomLength ? FX_RAND_LENGTH : 0) | (m_randomSize2 ? FX_RAND_SIZE2 : 0) | (m_randomSize ? FX_RAND_SIZE : 0) | (flags & ~(FX_RAND_SIZE | FX_RAND_SIZE2 | FX_RAND_LENGTH));
	}
	else
	{
		m_nonuniformScale = m_prim->mNonUniformScale;
		m_useLength = m_prim->useLength;
		m_randomSize = (flags & FX_RAND_SIZE) != 0;
		m_randomSize2 = (flags & FX_RAND_SIZE2) != 0;
		m_randomLength = (flags & FX_RAND_LENGTH) != 0;
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageTail::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Text(pDX, 0x4e9, m_sizeScale);
	DDX_Text(pDX, 0x4ec, m_size2Scale);
	DDX_Text(pDX, 0x4f2, m_lengthScale);
	DDX_Check(pDX, 0x4d6, m_nonuniformScale);
	DDX_Check(pDX, 0x410, m_randomSize);
	DDX_Check(pDX, 0x506, m_randomSize2);
	DDX_Check(pDX, 0x507, m_randomLength);
	DDX_Check(pDX, 0x4d7, m_useLength);
	DDV_NonNegative(pDX, 0x4e9, m_sizeScale);
	DDV_NonNegative(pDX, 0x4ec, m_size2Scale);
	DDV_NonNegative(pDX, 0x4f2, m_lengthScale);
	if (!pDX->m_bSaveAndValidate)
		UpdateSizeControls();
}

void PropPageTail::OnNonuniformScale() // original name unknown
{
	UpdateSizeControls();
	m_graph3.InvalidateRect(NULL);
	OnControlChanged();
}

void PropPageTail::OnUseLength() // original name unknown
{
	UpdateSizeControls();
	m_graph1.InvalidateRect(NULL);
	OnControlChanged();
}

BEGIN_MESSAGE_MAP(PropPageTail, SegmentPropertyPage)
	ON_EN_CHANGE(1257, OnControlChanged)
	ON_EN_CHANGE(1260, OnControlChanged)
	ON_EN_CHANGE(1266, OnControlChanged)
	ON_NOTIFY(1, 1253, OnGraphChanged)
	ON_NOTIFY(1, 1258, OnGraphChanged)
	ON_NOTIFY(1, 1263, OnGraphChanged)
	ON_BN_CLICKED(1238, OnNonuniformScale)
	ON_BN_CLICKED(1286, OnControlChanged)
	ON_BN_CLICKED(1287, OnControlChanged)
	ON_BN_CLICKED(1040, OnControlChanged)
	ON_BN_CLICKED(1239, OnUseLength)
END_MESSAGE_MAP()

void PropPageTail::EnableSize2Controls(bool enable) // original name unknown
{
	GetDlgItem(0x48b)->EnableWindow(enable);
	GetDlgItem(0x4ea)->EnableWindow(enable);
	GetDlgItem(0x4eb)->EnableWindow(enable);
	GetDlgItem(0x4ec)->EnableWindow(enable);
	GetDlgItem(0x506)->EnableWindow(enable);
}

void PropPageTail::EnableLengthControls(bool enable) // original name unknown
{
	GetDlgItem(0x4d2)->EnableWindow(enable);
	GetDlgItem(0x4ef)->EnableWindow(enable);
	GetDlgItem(0x4f3)->EnableWindow(enable);
	GetDlgItem(0x4f2)->EnableWindow(enable);
	GetDlgItem(0x507)->EnableWindow(enable);
}

void PropPageTail::UpdateSizeControls() // original name unknown
{
	bool enableX;
	bool enableA;
	bool enableB;
	bool enableY;

	switch (m_prim->mType)
	{
	case PT_CYLINDER:
		enableA = true;
		enableX = false;
		enableB = false;
		enableY = false;
		break;
	case PT_ORIENTEDPARTICLE:
		enableX = true;
		enableA = ((CButton *)GetDlgItem(0x4d6))->GetCheck() == 1;
		enableY = false;
		enableB = false;
		break;
	case PT_PARTICLE:
		enableX = true;
		enableA = ((CButton *)GetDlgItem(0x4d6))->GetCheck() == 1;
		enableB = false;
		enableY = false;
		break;
	case PT_CLOUD:
		enableX = true;
		enableA = ((CButton *)GetDlgItem(0x4d6))->GetCheck() == 1;
		enableB = ((CButton *)GetDlgItem(0x4d7))->GetCheck() == 1;
		enableY = true;
		break;
	case PT_TAIL:
		enableX = false;
		enableA = false;
		enableB = true;
		enableY = false;
		break;
	case PT_LINE: // original type unknown
		enableA = false;
		enableX = false;
		enableB = false;
		enableY = false;
		break;
	default:
		enableA = false;
		enableX = false;
		enableB = false;
		enableY = false;
		break;
	}
	EnableLengthControls(enableB);
	EnableSize2Controls(enableA);
	GetDlgItem(0x4d6)->EnableWindow(enableX);
	GetDlgItem(0x4d7)->EnableWindow(enableY);
}

BOOL PropPageTail::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	m_graph2.SubclassDlgItem(0x4e5, this);
	m_graph3.SubclassDlgItem(0x4ea, this);
	m_graph1.SubclassDlgItem(0x4ef, this);
	UpdateSizeControls();
	return TRUE;
}
