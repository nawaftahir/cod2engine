#pragma once
#include "SegmentPropertyPage.h"

class PropPageEmitter : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageEmitter)

public:
	PropPageEmitter();
	virtual ~PropPageEmitter();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	int m_emitEffects;
	float m_densityMin;
	float m_densityMax;
	float m_varianceMin;
	float m_varianceMax;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnEmitEffects();
	DECLARE_MESSAGE_MAP()
};
