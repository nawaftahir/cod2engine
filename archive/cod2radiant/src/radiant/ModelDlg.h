#pragma once

class CModelDlg : public CDialog
{
    DECLARE_DYNAMIC(CModelDlg)

public:
    enum { IDD = 229 };

    CModelDlg(CWnd *pParent = NULL);
    virtual ~CModelDlg();

protected:
    virtual void DoDataExchange(CDataExchange *pDX);
    afx_msg void OnShowWindow(BOOL visible, UINT status);
    afx_msg void OnAddSource();
    afx_msg void OnAddDest();
    afx_msg void OnDeleteSource();
    afx_msg void OnCopyToDest();
    afx_msg void OnDeleteDest();
    afx_msg void OnCopyToSource();
    afx_msg void OnShuffle();
    afx_msg void MDL_SnapshotList();
    afx_msg void OnClose();
    DECLARE_MESSAGE_MAP()
};
