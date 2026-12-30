#pragma once

struct surfDlgGlob_t
{
    bool bFace;
    bool bNewApply;
    bool pending;
    unsigned char pad03;
    texdef_t texdef;
    texdef_t patchTexdef;
    unsigned char pad_ac[4];
    float sampleSize;
    HWND hwnd;
};
extern surfDlgGlob_t surfDlgGlob;

class CSurfaceDlg : public CDialog
{
public:
	unsigned char m_bPatchTexdef;
	bool m_bTexdefEdited;
	bool m_bSampleEdited;
	unsigned char pad73[0x8c - 0x73];
	CSpinButtonCtrl m_wndVShift;
	CSpinButtonCtrl m_wndVScale;
	CSpinButtonCtrl m_wndRotate;
	CSpinButtonCtrl m_wndHShift;
	CSpinButtonCtrl m_wndHScale;
	CSpinButtonCtrl m_wndSampleSize;
	CSpinButtonCtrl m_wndTextureX;
	CSpinButtonCtrl m_wndTextureY;
	float m_fTextureX;
	float m_fTextureY;
	float m_f314;
	float m_f318;
	CSurfaceDlg(CWnd *pParent = NULL);
	void SI_SetDlgFloat(char *buf, float f);
	void SetTexMods();
	void ReadPatchTexdef();
	texdef_t *GetTexMods();
protected:
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnClose();
	afx_msg void OnDestroy();
	afx_msg HBRUSH OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor);
	afx_msg void OnDone();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	afx_msg void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	afx_msg void OnBtnCancel();
	afx_msg void OnButton4D5();
	afx_msg void OnDeltaPosSpin(NMHDR *pNMHDR, LRESULT *pResult);
	void UpdateSpinners(UINT nSBCode, CScrollBar *pScrollBar);
	void SI_UpdateSpinners(int nID, bool bUp);
	afx_msg void OnCap();
	afx_msg void OnNaturalize();
	afx_msg void OnLightmap();
	afx_msg void OnSet();
	afx_msg void OnFit();
	afx_msg void OnTexdefEdited();
	afx_msg void OnSampleEdited();
	DECLARE_MESSAGE_MAP()
};

