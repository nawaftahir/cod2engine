#pragma once

class CCapDialog : public CDialog
{
public:
	enum { IDD = 161 };
	CCapDialog(CWnd* pParent = NULL);
	int m_nCap;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	DECLARE_MESSAGE_MAP()
};
