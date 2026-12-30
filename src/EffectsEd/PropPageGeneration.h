#pragma once
#include "SegmentPropertyPage.h"

class PropPageGeneration : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageGeneration)

public:
	PropPageGeneration();
	virtual ~PropPageGeneration();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	void EnableOffsetControls(bool enable);
	void EnableCountControls(bool enable);
	void EnableLifeControls(bool enable);
	void EnableDeathEffects(bool enable);
	void UpdateAxisNames();
	void UpdateFrustumCulling();
	void UpdateControls();

	float m_countMax;
	float m_countMin;
	float m_delayMax;
	float m_delayMin;
	float m_lifeMax;
	float m_lifeMin;
	float m_rangeMax;
	float m_rangeMin;
	int m_deathEffects;
	int m_evenDistribution;
	int m_stayAttached;
	int m_depthHack;
	int m_blocksSight;
	int m_disableFarPlaneCulling;
	float m_originForwardMin;
	float m_originForwardMax;
	float m_originRightMin;
	float m_originRightMax;
	float m_originUpMin;
	float m_originUpMax;
	int m_relativeToAxis;
	int m_specialOffset;
	int m_spherical;
	float m_radiusMin;
	float m_radiusMax;
	float m_heightMin;
	float m_heightMax;
	int m_axisFromOffset;
	int m_frustumCulling;
	float m_cullRadius;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnDeathEffects();
	afx_msg void OnSpecialOffset();
	afx_msg void OnSpherical();
	afx_msg void OnCylindrical();
	afx_msg void OnRelativeToAxis();
	afx_msg void OnFrustumCulling();
	DECLARE_MESSAGE_MAP()
};
