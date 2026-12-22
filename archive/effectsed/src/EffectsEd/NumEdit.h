#pragma once

// edit box that holds a float with a fixed number of decimals
class NumEdit : public CEdit
{
	DECLARE_DYNAMIC(NumEdit)

public:
	NumEdit();

	void SetDecimals(int nDecimals);
	int GetDecimals();

	virtual float GetNumber();
	virtual void SetNumber(float value);
	virtual void OnChar(UINT nChar, UINT nRepCnt, UINT nFlags);
	virtual bool CanInsertChar(UINT nChar);

protected:
	int m_nDecimals;

	DECLARE_MESSAGE_MAP()
};

// NumEdit that clamps or wraps to a range
class NumRangeEdit : public NumEdit
{
	DECLARE_DYNAMIC(NumRangeEdit)

public:
	NumRangeEdit();
	float GetMax();
	float GetMin();
	void SetMinMax(float min, float max);
	void SetWrap(bool wrap);

	virtual void SetNumber(float value);
	virtual bool CanInsertChar(UINT nChar);

protected:
	float m_max;
	float m_min;
	bool m_wrap;

	DECLARE_MESSAGE_MAP()
};
