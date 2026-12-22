#pragma once
#include "SegmentPropertyPage.h"

class PropPageFxRunner : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageFxRunner)

public:
	PropPageFxRunner();
	virtual ~PropPageFxRunner();

	virtual void ExchangePrimitive(bool save);

	int m_randomRotation;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	DECLARE_MESSAGE_MAP()
};
