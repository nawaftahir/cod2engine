#pragma once

// spin button that steps its NumEdit buddy by a scaled amount
class Spin : public CSpinButtonCtrl
{
	DECLARE_DYNAMIC(Spin)

public:
	Spin();
	void StepValue(int delta);
	void SetScale(float scale);

protected:
	float m_scale;

	afx_msg void OnDeltaPos(NMHDR *pNMHDR, LRESULT *pResult);
	DECLARE_MESSAGE_MAP()
};
