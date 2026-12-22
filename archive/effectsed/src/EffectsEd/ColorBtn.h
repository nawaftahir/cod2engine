#pragma once

class CColorBtn;

// colour palette popup shown by CColorBtn
class CColorBtnDlg : public CDialog
{
public:
	CColorBtnDlg(CWnd *pParent = NULL);

	static COLORREF colors[20];
	static BYTE used[20];

	CColorBtn *parent;
	int colorindex;
	COLORREF color;

	void EndDialog(int nResult);

protected:
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
	afx_msg void OnColor(UINT id);
	afx_msg void OnOther();
	DECLARE_MESSAGE_MAP()
};

// owner-drawn button that shows and picks a colour
class CColorBtn : public CButton
{
public:
	CColorBtn();
	virtual ~CColorBtn();

	COLORREF currentcolor;
	CPen *oldpen;
	CBrush *oldbrush;
	CPen blackpen;
	CPen dkgray;
	CPen whitepen;
	CBrush backbrush;
	CBrush nullbrush;
	CPen nullpen;
	CColorBtnDlg dlg;

	static void Reset();
	virtual void Serialize(CArchive &ar);
	static BOOL Load();
	static BOOL Store();

	virtual void DrawItem(LPDRAWITEMSTRUCT lpd);

protected:
	virtual void PreSubclassWindow();
	afx_msg BOOL OnClicked();
	DECLARE_MESSAGE_MAP()
};
