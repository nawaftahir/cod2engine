// PropPageFxRunner.cpp : implementation file
//

#include "stdafx.h"
#include "PropPageFxRunner.h"

IMPLEMENT_DYNCREATE(PropPageFxRunner, SegmentPropertyPage)

PropPageFxRunner::PropPageFxRunner()
	: SegmentPropertyPage(0xad)
{
	m_randomRotation = 0;
	SetMediaType(2);
}

PropPageFxRunner::~PropPageFxRunner()
{
}

void PropPageFxRunner::ExchangePrimitive(bool save)
{
	PrimitiveTemplate *prim = m_prim;
	unsigned flags = prim->mSpawnFlags;

	if (save)
	{
		prim->mSpawnFlags = (m_randomRotation ? FX_RAND_ROT_AROUND_FWD : 0) | (flags & ~FX_RAND_ROT_AROUND_FWD);
		SaveMediaHandles(&m_prim->mPlayFxHandles);
	}
	else
	{
		m_randomRotation = (flags & FX_RAND_ROT_AROUND_FWD) != 0;
		LoadMediaHandles(&prim->mPlayFxHandles);
	}
	SegmentPropertyPage::ExchangePrimitive(save);
}

void PropPageFxRunner::DoDataExchange(CDataExchange *pDX)
{
	SegmentPropertyPage::DoDataExchange(pDX);
	DDX_Check(pDX, 0x454, m_randomRotation);
}

BEGIN_MESSAGE_MAP(PropPageFxRunner, SegmentPropertyPage)
	ON_BN_CLICKED(1108, OnControlChanged)
END_MESSAGE_MAP()
