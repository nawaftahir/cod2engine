#include "stdafx.h"
#include <math.h>
#include "NumEdit.h"

IMPLEMENT_DYNAMIC(NumEdit, CEdit)

BEGIN_MESSAGE_MAP(NumEdit, CEdit)
	ON_WM_CHAR()
END_MESSAGE_MAP()

NumEdit::NumEdit()
{
	m_nDecimals = 0;
}

void NumEdit::SetDecimals(int nDecimals) // original name unknown
{
	m_nDecimals = nDecimals;
}

int NumEdit::GetDecimals() // original name unknown
{
	return m_nDecimals;
}

void NumEdit::OnChar(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	CEdit::OnChar(nChar, nRepCnt, nFlags);
}

float NumEdit::GetNumber() // original name unknown
{
	CString text;
	GetWindowText(text);
	float value = (float)atof(text);
	return value;
}

bool NumEdit::CanInsertChar(UINT nChar) // original name unknown
{
	CPoint caret = GetCaretPos();
	int pos = CharFromPos(caret);
	CString text;
	GetWindowText(text);
	int len = text.GetLength();

	if (pos <= text.Find('-'))
		return false;

	int dot = text.ReverseFind('.');
	if (dot == -1)
	{
		if (pos < len - m_nDecimals)
			return false;
		return true;
	}
	if (len - pos < dot)
	{
		if (pos - dot > m_nDecimals)
			return false;
		if (len - dot > m_nDecimals)
			return false;
	}
	return true;
}

void NumEdit::SetNumber(float value) // original name unknown
{
	CString text;
	CString format;
	format.Format("%%0.%df", m_nDecimals);
	text.Format(format, value + 0.5 / pow(10, m_nDecimals + 1));

	if (m_nDecimals > 0)
	{
		int len = text.GetLength();
		while (len > 0)
		{
			char ch = text[len - 1];
			if (ch == '0')
				text.Delete(len - 1);
			else
			{
				if (ch == '.')
					text.Delete(len - 1);
				break;
			}
			len--;
		}
	}
	SetWindowText(text);
}
