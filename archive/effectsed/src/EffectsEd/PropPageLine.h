#pragma once
#include "SegmentPropertyPage.h"

class PropPageLine : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageLine)

public:
	PropPageLine();
	virtual ~PropPageLine();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	void EnableEndpointControls(BOOL enable, BOOL second, BOOL third);

	float m_endForwardMin;
	float m_endForwardMax;
	float m_endRightMin;
	float m_endRightMax;
	float m_endUpMin;
	float m_endUpMax;
	int m_relativeToAxis;
	int m_endpointIsOffset;
	int m_playEndpointEffect;
	int m_endpointMode;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnUpdateEndpoint();
	afx_msg void OnUseSpecifiedEndpoint();
	afx_msg void OnUseTraceEndpoint();
	afx_msg void OnEndpointRelativeToAxis();
	DECLARE_MESSAGE_MAP()
};
