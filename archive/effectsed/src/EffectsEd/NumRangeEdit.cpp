#include "stdafx.h"
#include "NumEdit.h"

IMPLEMENT_DYNAMIC(NumRangeEdit, NumEdit)

BEGIN_MESSAGE_MAP(NumRangeEdit, NumEdit)
END_MESSAGE_MAP()

float NumRangeEdit::GetMax()
{
	return m_max;
}

float NumRangeEdit::GetMin()
{
	return m_min;
}

void NumRangeEdit::SetMinMax(float min, float max)
{
	m_max = max;
	m_min = min;
}

void NumRangeEdit::SetNumber(float value)
{
	if (value > m_max)
	{
		if (m_wrap)
			NumEdit::SetNumber(m_min);
		else
			NumEdit::SetNumber(m_max);
	}
	else if (value < m_min)
	{
		if (m_wrap)
			NumEdit::SetNumber(m_max);
		else
			NumEdit::SetNumber(m_min);
	}
	else
	{
		NumEdit::SetNumber(value);
	}
}

void NumRangeEdit::SetWrap(bool wrap)
{
	m_wrap = wrap;
}

NumRangeEdit::NumRangeEdit()
{
}

bool NumRangeEdit::CanInsertChar(UINT nChar)
{
	if (NumEdit::CanInsertChar(nChar))
	{
		if (isdigit(nChar))
		{
			CPoint caret = GetCaretPos();
			int pos = CharFromPos(caret);
			CString text;
			GetWindowText(text);
			CString ch((char)nChar, 1);
			text.Insert(pos, ch);
			float value = (float)atof(text);
			if (value > m_max || value < m_min)
				return false;
		}
		return true;
	}
	return false;

}
