#pragma once

// "Spawn Origin" dialog
class OriginDlg : public CDialog
{
public:
	OriginDlg(CWnd *pParent = NULL);

	void ApplyOrigin();

	int m_unused;
	int m_74;
	float m_x;
	float m_y;
	float m_z;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnOkButton();
	afx_msg void OnApply();
	afx_msg void OnResetOrigin();

	DECLARE_MESSAGE_MAP()
};
