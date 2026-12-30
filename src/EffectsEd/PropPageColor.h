#pragma once
#include "SegmentPropertyPage.h"
#include "LaneGraphEditButton.h"

class PropPageColor : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageColor)

public:
	PropPageColor();
	virtual ~PropPageColor();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	int m_modulateByAlpha;
	int m_randomColor;
	int m_randomAlpha;
	GraphEditButton m_alphaGraph;
	GraphEditButton m_colorGraph;
	bool m_hasAlpha;
	bool m_hasColor;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	DECLARE_MESSAGE_MAP()
};
