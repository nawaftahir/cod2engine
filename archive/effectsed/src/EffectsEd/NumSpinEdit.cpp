// NumSpinEdit.cpp : implementation file
//

#include "stdafx.h"
#include "NumSpinEdit.h"
#include "NumEdit.h"
#include "Spin.h"
#include "../src/universal/assertive.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// NumSpinEdit

IMPLEMENT_DYNAMIC(NumSpinEdit, CWnd)

BEGIN_MESSAGE_MAP(NumSpinEdit, CWnd)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_KEYDOWN()
	ON_WM_SETFOCUS()
	ON_WM_CTLCOLOR()
END_MESSAGE_MAP()

NumSpinEdit::NumSpinEdit()
{
	m_spin = new Spin;
	m_edit = new NumRangeEdit;
}

NumSpinEdit::~NumSpinEdit()
{
	delete m_spin;
	delete m_edit;
}

/////////////////////////////////////////////////////////////////////////////
// NumSpinEdit message handlers

int NumSpinEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	CWnd::OnCreate(lpCreateStruct);

	int cx = lpCreateStruct->cx;
	int cy = lpCreateStruct->cy;
	int x = lpCreateStruct->x;
	int y = lpCreateStruct->y;
	CRect editRect(x, y, cx - 15, cy);
	CRect spinRect(x + cx, y, 15, y + cy);

	m_edit->Create(WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | ES_AUTOHSCROLL | ES_RIGHT, editRect, this, 1);
	m_spin->Create(WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | UDS_ARROWKEYS, spinRect, this, 2);
	m_spin->SetBuddy(m_edit);
	return 0;
}

void NumSpinEdit::OnSize(UINT nType, int cx, int cy)
{
	CWnd::OnSize(nType, cx, cy);

	if (cx < 60)
	{
		m_edit->MoveWindow(0, 0, cx, cy);
		m_spin->MoveWindow(cx - 15, 0, 0, cy);
		return;
	}
	m_edit->MoveWindow(0, 0, cx - 15, cy);
	m_spin->MoveWindow(cx - 15, 0, 15, cy);
}

void NumSpinEdit::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	switch (nChar)
	{
	case VK_PRIOR:
		m_spin->StepValue(10);
		break;
	case VK_NEXT:
		m_spin->StepValue(-10);
		break;
	default:
		CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
		break;
	}
}

inline Spin *NumSpinEdit::GetSpin()
{
	return m_spin;
}

inline NumRangeEdit *NumSpinEdit::GetEdit()
{
	return m_edit;
}

#line 89
void NumSpinEdit::OnSetFocus(CWnd *pOldWnd)
{
	GetEdit()->SetFocus();
}

BOOL NumSpinEdit::PreTranslateMessage(MSG *pMsg)
{
	if (pMsg->message == WM_KEYDOWN && (pMsg->wParam == VK_PRIOR || pMsg->wParam == VK_NEXT))
	{
		OnKeyDown(pMsg->wParam, 0, 0);
		return TRUE;
	}
	return FALSE;
}

void NumSpinEdit::SetEditDecimals(int nDecimals)
{
	assert(m_edit);
	m_edit->SetDecimals(nDecimals);
}

void NumSpinEdit::SetEditRange(float min, float max, bool wrap)
{
	assert(m_edit);
	m_edit->SetMinMax(min, max);
	m_edit->SetWrap(wrap);
	GetSpin()->SetRange((short)min, (short)max);
}

void NumSpinEdit::SetSpinScale(float scale)
{
	assert(m_spin);
	m_spin->SetScale(scale);
}

void NumSpinEdit::SetEditFont(CFont *pFont, BOOL bRedraw)
{
	m_edit->SetFont(pFont, bRedraw);
}

HBRUSH NumSpinEdit::OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor)
{
	HBRUSH hbr = CWnd::OnCtlColor(pDC, pWnd, nCtlColor);
	if (pWnd == m_edit)
		pDC->SetTextColor(m_textColor);
	return hbr;
}

void NumSpinEdit::SetEditTextColor(BYTE a1, BYTE a2, BYTE a3)
{
	m_textColor = RGB(a1, a3, a2);
}

float NumSpinEdit::GetEditNumber()
{
	return m_edit->GetNumber();
}

void NumSpinEdit::SetEditNumber(float value)
{
	m_edit->SetNumber(value);
}
