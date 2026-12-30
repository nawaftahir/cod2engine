#pragma once
#include <string>
#include <vector>

class CMediaBrowserDlg : public CDialog
{
public:
	CMediaBrowserDlg(CWnd *pParent = NULL);
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	virtual void OnCancel();

	void FillList();

	CListBox m_list;
	std::vector<std::string> *m_pList;
	BOOL m_showAll;

protected:
	afx_msg void OnNoMedia();
	afx_msg void OnPreview();
	afx_msg void OnShowAll();
	DECLARE_MESSAGE_MAP()
};

void Media_Browse(int type, std::vector<std::string> *pList, CWnd *pParent);
