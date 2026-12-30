#pragma once
#include "SegmentPropertyPage.h"

class PropPageModel : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageModel)

public:
	PropPageModel();
	virtual ~PropPageModel();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	float m_pitchMin;
	float m_pitchMax;
	float m_yawMin;
	float m_yawMax;
	float m_rollMin;
	float m_rollMax;
	float m_pitchDeltaMin;
	float m_pitchDeltaMax;
	float m_yawDeltaMin;
	float m_yawDeltaMax;
	float m_rollDeltaMin;
	float m_rollDeltaMax;
	int m_attachModel;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnAttachModel();
	DECLARE_MESSAGE_MAP()
};
