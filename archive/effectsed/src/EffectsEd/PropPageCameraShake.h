#pragma once
#include "SegmentPropertyPage.h"

class PropPageCameraShake : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageCameraShake)

public:
	PropPageCameraShake();
	virtual ~PropPageCameraShake();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	float m_radiusMin;
	float m_radiusMax;
	int m_intensityMin;
	int m_intensityMax;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	DECLARE_MESSAGE_MAP()
};
