#include "stdafx.h"
#include <math.h>
#include "PositiveNumEdit.h"

PositiveNumEdit::PositiveNumEdit() // original name unknown
{
	m_decimals = 0;
	m_id = 0x8064;
}

PositiveNumEdit::~PositiveNumEdit() // original name unknown
{
}

void PositiveNumEdit::SetDecimals(int decimals) // original name unknown
{
	m_decimals = decimals;
}

void PositiveNumEdit::SetCommandId(UINT id) // original name unknown
{
	m_id = id;
}

BEGIN_MESSAGE_MAP(PositiveNumEdit, CEdit)
	ON_WM_CHAR()
	ON_CONTROL_REFLECT(EN_KILLFOCUS, OnKillfocus)
END_MESSAGE_MAP()

float PositiveNumEdit::GetValue()
{
	CString text;
	GetWindowText(text);
	float value = (float)atof(text);
	return value;
}

float PositiveNumEdit::SetValue(double value)
{
	CString format;
	format.Format("%%0.%df", m_decimals);
	int minValue = pow(10, -m_decimals);
	if (value < minValue)
		value = minValue;
	CString text;
	text.Format(format, 0.5 / pow(10, m_decimals + 1) + value);
	SetWindowText(text);
	return (float)atof(text);
}

void PositiveNumEdit::ValidateText() // original name unknown
{
	CString text;
	GetWindowText(text);
	bool dot = false;
	int decimals = 0;
	for (int i = 0; i < text.GetLength(); i++)
	{
		int c = text[i];
		if (isdigit(c))
		{
			if (dot)
				decimals++;
		}
		else if (c == '.' && !dot)
		{
			dot = true;
		}
		else
		{
			text.Delete(i);
			i--;
		}
	}
	if (decimals > m_decimals)
	{
		int count = decimals - m_decimals;
		if (m_decimals == 0 && dot)
			count++;
		text.Delete(text.GetLength() - count, count);
	}
	if (text.GetLength() == 0 || atof(text) <= 0.0)
	{
		CString format;
		format.Format("%%0.%df", m_decimals);
		double minValue = pow(10, -m_decimals);
		text.Empty();
		text.Format(format, 0.5 / pow(10, m_decimals + 1) + minValue);
	}
	SetWindowText(text);
	HWND hWnd = m_hWnd;
	CWnd *pParent = CWnd::FromHandle(::GetParent(hWnd));
	pParent->SendMessage(WM_COMMAND, MAKEWPARAM(m_id, 0), (LPARAM)hWnd);
}

BOOL PositiveNumEdit::PreTranslateMessage(MSG *pMsg)
{
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_RETURN && !(pMsg->lParam & 0x4000000))
	{
		ValidateText();
		return TRUE;
	}
	return CEdit::PreTranslateMessage(pMsg);
}

void PositiveNumEdit::OnKillfocus() // original name unknown
{
	ValidateText();
}

bool PositiveNumEdit::IsValidChar(UINT nChar) // original name unknown
{
	CString text;
	GetWindowText(text);
	int start, end;
	GetSel(start, end);
	CString left = text.Left(start);
	CString(left) += (char)nChar;
	left += text.Right(text.GetLength() - end);
	bool dot = false;
	int decimals = 0;
	for (int i = 0; i < left.GetLength(); i++)
	{
		int c = left[i];
		if (isdigit(c))
		{
			if (dot)
				decimals++;
		}
		else if (c == '.')
		{
			if (dot)
				return false;
			dot = true;
		}
		else
		{
			return false;
		}
	}
	if (decimals > m_decimals)
		return false;
	return true;
}

void PositiveNumEdit::OnChar(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	if ((isdigit(nChar) || nChar == '.') && IsValidChar(nChar) || nChar == VK_BACK)
		CEdit::OnChar(nChar, nRepCnt, nFlags);
}
