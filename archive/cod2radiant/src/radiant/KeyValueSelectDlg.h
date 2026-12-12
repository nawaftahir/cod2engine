#pragma once

class CKeyValueSelectDlg : public CDialog
{
public:
	CKeyValueSelectDlg(CWnd* pParent = NULL);

	enum { IDD = 188 };
	CString m_strValue;
	CString m_strKey;
	BOOL m_bKeySub;
	BOOL m_bValSub;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);

	DECLARE_MESSAGE_MAP()
};
