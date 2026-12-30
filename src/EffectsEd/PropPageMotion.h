#pragma once
#include "SegmentPropertyPage.h"
#include "LaneGraphEditButton.h"

class PropPageMotion : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageMotion)

public:
	PropPageMotion();
	virtual ~PropPageMotion();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	void UpdateScaleNames();

	int m_velocityRelative;
	int m_velocity2Relative;
	int m_randomVelocity;
	int m_randomVelocity2;
	float m_scale1[3];
	float m_scale2[3];
	float m_windMin;
	float m_windMax;
	int m_affectedByWind;
	float m_gravityMin;
	float m_gravityMax;
	GraphEditButton m_graph1;
	GraphEditButton m_graph2;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnAffectedByWind();
	DECLARE_MESSAGE_MAP()
};
