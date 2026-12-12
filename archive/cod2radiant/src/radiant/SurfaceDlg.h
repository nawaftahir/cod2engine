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

// Layout from the retail ctor/dtor 0x43c880 / 0x43c7c0: eight spin controls at 0x8c + n * 0x50, then four floats.
// The five named spins reuse the CTextureBar control ids; the other three are named by their dialog id.
class CSurfaceDlg : public CDialog
{
public:
	unsigned char m_bPatchTexdef;
	bool m_bTexdefEdited;
	bool m_bSampleEdited;
	unsigned char pad73[0x8c - 0x73];
	CSpinButtonCtrl m_spinVShift;     // 0x8c, id 1251
	CSpinButtonCtrl m_spinVScale;     // 0xdc, id 1254
	CSpinButtonCtrl m_spinRotate;     // 0x12c, id 1259
	CSpinButtonCtrl m_spinHShift;     // 0x17c, id 1248
	CSpinButtonCtrl m_spinHScale;     // 0x1cc, id 1257
	CSpinButtonCtrl m_spinId1260;     // 0x21c
	CSpinButtonCtrl m_spinId1453;     // 0x26c
	CSpinButtonCtrl m_spinId1455;     // 0x2bc
	float m_f30c;
	float m_f310;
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

