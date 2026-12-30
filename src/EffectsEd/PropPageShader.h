#pragma once
#include "SegmentPropertyPage.h"

class PropPageShader : public SegmentPropertyPage
{
	DECLARE_DYNCREATE(PropPageShader)

public:
	PropPageShader();
	virtual ~PropPageShader();

	virtual void ExchangePrimitive(bool save);
	virtual BOOL OnInitDialog();

	void EnableSequenceControls(bool enable);
	void SetStartFrameRadioGroup();
	void CheckStartFrame(bool first, bool second, bool third);
	void SetPlayRateRadioGroup();
	void CheckPlayRate(bool first, bool second);
	void GetStartFrameModeSelection();
	void GetPlayRateModeSelection();
	void GetLoopModeSelection();
	void SetLoopRadioGroup();
	void CheckLoop(bool first, bool second);
	void UpdateStartFrame();
	void UpdatePlayRate();
	void UpdateLoop();

	int m_setShaderTime;
	StartFrameMode startFrameMode;
	int m_fixedFrame;
	PlayRateMode playRateMode;
	float m_fixedFps;
	LoopMode loopMode;
	float m_loopTimes;
	bool m_hasShaders;
	bool m_hasSequence;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnChangeFixedFrame();
	afx_msg void OnChangeFixedFps();
	afx_msg void OnChangeLoopTimes();
	afx_msg void OnStartFrameFixed();
	afx_msg void OnStartFrameRandom();
	afx_msg void OnStartFrameIndexed();
	afx_msg void OnPlayRateFixed();
	afx_msg void OnPlayRateSyncToLifetime();
	afx_msg void OnLoopForever();
	afx_msg void OnLoopTimes();
	DECLARE_MESSAGE_MAP()
};
