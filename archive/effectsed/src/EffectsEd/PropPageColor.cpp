// PropPageColor.cpp : implementation file
//

#include "stdafx.h"
#include "PropPageColor.h"

IMPLEMENT_DYNCREATE(PropPageColor, SegmentPropertyPage)

PropPageColor::PropPageColor()
	: SegmentPropertyPage(0xa2)
{
	m_modulateByAlpha = 0;
	m_randomColor = 0;
	m_randomAlpha = 0;
	m_hasAlpha = false;
	m_hasColor = false;
	m_alphaGraph.InitGraph(0, 1, 0);
	m_colorGraph.InitGraph(1, 1, 0);
}

PropPageColor::~PropPageColor()
{
}

void PropPageColor::ExchangePrimitive(bool save)
{
	PrimitiveTemplate *prim = m_prim;
	unsigned flags2 = prim->mSpawnFlags;
	unsigned flags = prim->mAttributeFlags;

	ExchangeChannel(save, 1, 0, &prim->mFxChannels[FXCHAN_ALPHA], &m_alphaGraph, NULL, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 1, 1, &m_prim->mFxChannels[FXCHAN_ALPHA_RAND], &m_alphaGraph, NULL, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 3, 0, &m_prim->mFxChannels[FXCHAN_COLOR], &m_colorGraph, NULL, NULL, 0.0f, 0.0f);
	ExchangeChannel(save, 3, 1, &m_prim->mFxChannels[FXCHAN_COLOR_RAND], &m_colorGraph, NULL, NULL, 0.0f, 0.0f);
	if (save)
	{
		m_prim->mAttributeFlags = (m_randomAlpha ? FX_RAND_ALPHA : 0) | (m_randomColor ? FX_RAND_COLORS : 0) | (m_modulateByAlpha ? 0 : FX_USE_ALPHA) | (flags & ~(FX_USE_ALPHA | FX_RAND_COLORS | FX_RAND_ALPHA));
		m_prim->mSpawnFlags = flags2;
	}
	else
	{
		m_modulateByAlpha = (flags & FX_USE_ALPHA) == 0;
		m_randomColor = (flags & FX_RAND_COLORS) != 0;
		m_randomAlpha = (flags & FX_RAND_ALPHA) != 0;
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageColor::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, 0x401, m_modulateByAlpha);
	DDX_Check(pDX, 0x503, m_randomColor);
	DDX_Check(pDX, 0x504, m_randomAlpha);
	if (!pDX->m_bSaveAndValidate)
	{
		GetDlgItem(0x433)->EnableWindow(m_hasColor);
		GetDlgItem(0x4dd)->EnableWindow(m_hasAlpha && m_hasColor);
	}
}

BEGIN_MESSAGE_MAP(PropPageColor, SegmentPropertyPage)
	ON_BN_CLICKED(1025, OnControlChanged)
	ON_BN_CLICKED(1283, OnControlChanged)
	ON_BN_CLICKED(1284, OnControlChanged)
	ON_NOTIFY(1, 1245, OnGraphChanged)
	ON_NOTIFY(1, 1075, OnGraphChanged)
END_MESSAGE_MAP()

BOOL PropPageColor::OnInitDialog()
{
	SegmentPropertyPage::OnInitDialog();
	m_alphaGraph.SubclassDlgItem(0x4dd, this);
	m_colorGraph.SubclassDlgItem(0x433, this);
	m_hasAlpha = m_prim->mType != PT_LIGHT;
	m_hasColor = true;
	GetDlgItem(0x401)->EnableWindow(m_hasAlpha && m_hasColor);
	GetDlgItem(0x503)->EnableWindow(m_hasColor);
	GetDlgItem(0x433)->EnableWindow(m_hasColor);
	GetDlgItem(0x4dd)->EnableWindow(m_hasAlpha && m_hasColor);
	return TRUE;
}
