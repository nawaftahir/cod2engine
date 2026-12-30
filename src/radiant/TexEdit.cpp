#include "stdafx.h"

#include "TexWnd.h"

CTexEdit::CTexEdit() { m_pTexWnd = NULL; }
CTexEdit::~CTexEdit() { }

BEGIN_MESSAGE_MAP(CTexEdit, CEdit)
    ON_WM_CTLCOLOR_REFLECT()
    ON_CONTROL_REFLECT(EN_CHANGE, OnChange)
    ON_WM_CREATE()
END_MESSAGE_MAP()

HBRUSH CTexEdit::CtlColor(CDC *dc, UINT type)
{
    if (type == CTLCOLOR_EDIT) {
        dc->SetBkColor(RGB(192,192,192));
        return (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    }
    return NULL;
}

void CTexEdit::OnChange()
{
    CString strTexture;
    GetWindowText(strTexture);
    if (m_pTexWnd)
        m_pTexWnd->UpdateFilter(strTexture);
}

int CTexEdit::OnCreate(LPCREATESTRUCT cs)
{
    if (CEdit::OnCreate(cs) == -1)
        return -1;
    m_Font.CreatePointFont(100, "Arial");
    SetFont(&m_Font, FALSE);
    return 0;
}
