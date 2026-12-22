#pragma once

class Spin;
class NumRangeEdit;

// NumRangeEdit with a Spin buddy on its right
class NumSpinEdit : public CWnd
{
	DECLARE_DYNAMIC(NumSpinEdit)

public:
	NumSpinEdit();
	virtual ~NumSpinEdit();

	virtual BOOL PreTranslateMessage(MSG *pMsg);

	void SetEditDecimals(int nDecimals);
	void SetEditRange(float min, float max, bool wrap);
	void SetSpinScale(float scale);
	void SetEditFont(CFont *pFont, BOOL bRedraw);
	void SetEditTextColor(BYTE a1, BYTE a2, BYTE a3);
	float GetEditNumber();
	void SetEditNumber(float value);
	Spin *GetSpin();
	NumRangeEdit *GetEdit();

protected:
	Spin *m_spin;
	NumRangeEdit *m_edit;
	COLORREF m_textColor;

	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnSetFocus(CWnd *pOldWnd);
	afx_msg HBRUSH OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor);
	DECLARE_MESSAGE_MAP()
};
