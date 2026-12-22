#pragma once
#include "SegmentPropertyPage.h"
#include "LaneGraphEditButton.h"

class PropPageMotion2 : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageMotion2)

public:
	PropPageMotion2();
	virtual ~PropPageMotion2();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	float m_rotationMin;
	float m_rotationMax;
	float m_rotationScale;
	int m_randomRotationDelta;
	GraphEditButton m_graph;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	DECLARE_MESSAGE_MAP()
};
