#pragma once
#include "SegmentPropertyPage.h"
#include "LaneGraphEditButton.h"

class PropPageTail : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageTail)

public:
	PropPageTail();
	virtual ~PropPageTail();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	void EnableSize2Controls(bool enable);
	void EnableLengthControls(bool enable);
	void UpdateSizeControls();

	float m_lengthScale;
	float m_sizeScale;
	float m_size2Scale;
	int m_nonuniformScale;
	int m_randomSize;
	int m_randomSize2;
	int m_randomLength;
	int m_useLength;
	GraphEditButton m_graph1;
	GraphEditButton m_graph2;
	GraphEditButton m_graph3;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnNonuniformScale();
	afx_msg void OnUseLength();
	DECLARE_MESSAGE_MAP()
};
