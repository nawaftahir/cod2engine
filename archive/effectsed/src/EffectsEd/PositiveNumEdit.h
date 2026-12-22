#pragma once

// edit box for a number above zero, used by the playback dialog and the toolbars; the name is ours
class PositiveNumEdit : public CEdit
{
public:
	PositiveNumEdit();
	virtual ~PositiveNumEdit();

	void SetDecimals(int decimals);
	void SetCommandId(UINT id);
	float GetValue();
	float SetValue(double value);
	void ValidateText();
	virtual BOOL PreTranslateMessage(MSG *pMsg);
	bool IsValidChar(UINT nChar);

	int m_decimals;
	UINT m_id;

protected:
	afx_msg void OnKillfocus();
	afx_msg void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags);
	DECLARE_MESSAGE_MAP()
};
