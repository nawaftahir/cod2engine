#pragma once
#include "SegmentPropertyPage.h"

class PropPagePhysics : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPagePhysics)

public:
	PropPagePhysics();
	virtual ~PropPagePhysics();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	void EnablePhysicsControls(BOOL enable, BOOL playEffect, BOOL useBox);

	int m_usePhysics;
	float m_bounceMin;
	float m_bounceMax;
	int m_impactKills;
	int m_impactEffects;
	int m_useBoundingBox;
	float m_boxMinX;
	float m_boxMaxX;
	float m_boxMinY;
	float m_boxMaxY;
	float m_boxMinZ;
	float m_boxMaxZ;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnUpdatePhysics();
	DECLARE_MESSAGE_MAP()
};
