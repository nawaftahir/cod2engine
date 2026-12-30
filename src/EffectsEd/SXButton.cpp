#include "stdafx.h"
#include "SXButton.h"

CSXButton::CSXButton() // original name unknown
{
	m_hasCornerColor = false;
	m_icon = 0;
	m_bitmap = 0;
	m_disabledBitmap = 0;
	m_default = 0;
	m_prevState = 0;
	m_prevAction = 0;
	m_imageOffset = 4;
	m_textOffset = 8;
	m_useOffset = 1;
}

CSXButton::~CSXButton() // original name unknown
{
	if (m_icon)
		DeleteObject(m_icon);
	if (m_bitmap)
		DeleteObject(m_bitmap);
	if (m_disabledBitmap)
		DeleteObject(m_disabledBitmap);
}

BEGIN_MESSAGE_MAP(CSXButton, CButton)
END_MESSAGE_MAP()

void CSXButton::Redraw()
{
	if (m_hWnd)
		::InvalidateRect(m_hWnd, NULL, TRUE);
}

BOOL CSXButton::SetIcon(UINT id, int width, int height)
{
	m_icon = LoadImage(AfxGetResourceHandle(), MAKEINTRESOURCE(id), IMAGE_ICON, width, height, 0);
	if (!m_icon)
		return FALSE;
	m_width = width;
	m_height = height;
	m_bitmap = 0;
	Redraw();
	return TRUE;
}

BOOL CSXButton::SetBitmap(UINT id, int width, int height)
{
	return SetBitmapCommon(id, width, height, 0, FALSE);
}

BOOL CSXButton::SetMaskedBitmap(UINT id, int width, int height, COLORREF transparent) // original name unknown
{
	return SetBitmapCommon(id, width, height, transparent, TRUE);
}

BOOL CSXButton::SetBitmapCommon(UINT id, int width, int height, COLORREF transparent, BOOL flag) // original name unknown
{
	HINSTANCE inst = AfxGetResourceHandle();
	COLORMAP map;
	map.from = transparent;
	map.to = GetSysColor(COLOR_BTNFACE);
	HBITMAP bitmap = CreateMappedBitmap(inst, id, 0, &map, flag != 0);
	m_bitmap = CopyImage(bitmap, IMAGE_BITMAP, width, height, LR_COPYDELETEORG);
	map.to = 0xffffff;
	bitmap = CreateMappedBitmap(inst, id, 0, &map, flag != 0);
	m_disabledBitmap = CopyImage(bitmap, IMAGE_BITMAP, width, height, LR_COPYDELETEORG);
	if (!m_bitmap || !m_disabledBitmap)
		return FALSE;
	m_width = width;
	m_height = height;
	m_icon = 0;
	Redraw();
	return TRUE;
}

void CSXButton::SetCornerColor(COLORREF color) // original name unknown
{
	m_hasCornerColor = true;
	m_cornerColor = color;
	Redraw();
}

int CSXButton::SetImageOffset(int value) // original name unknown
{
	int old = m_imageOffset;
	m_useOffset = 1;
	m_imageOffset = value;
	Redraw();
	return old;
}

int CSXButton::SetTextOffset(int value) // original name unknown
{
	int old = m_textOffset;
	m_useOffset = 1;
	m_textOffset = value;
	Redraw();
	return old;
}

CPoint CSXButton::SetImagePos(CPoint pos) // original name unknown
{
	CPoint old = m_imagePos;
	m_useOffset = 0;
	m_imagePos = pos;
	Redraw();
	return old;
}

CPoint CSXButton::SetTextPos(CPoint pos) // original name unknown
{
	CPoint old = m_textPos;
	m_useOffset = 0;
	m_textPos = pos;
	Redraw();
	return old;
}

void CSXButton::CenterPoint(CPoint *pos, int width, int height) // original name unknown
{
	CRect rect;
	GetClientRect(&rect);
	if (pos->x == -1)
		pos->x = (rect.right - rect.left - width) >> 1;
	if (pos->y == -1)
		pos->y = (rect.bottom - rect.top - height) >> 1;
}

BOOL CSXButton::PreTranslateMessage(MSG *pMsg)
{
	if (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ADD && !(pMsg->lParam & 0x4000000))
	{
		SendMessage(BM_CLICK, 0, 0);
		return TRUE;
	}
	return CButton::PreTranslateMessage(pMsg);
}

BOOL CSXButton::SetDefaultButton(BOOL value)
{
	((CDialog *)GetOwner())->SetDefID(GetDlgCtrlID());
	int old = m_default;
	m_default = value;
	Redraw();
	return old;
}

void CSXButton::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
	CDC *pDC = CDC::FromHandle(lpDIS->hDC);
	CRect rect(lpDIS->rcItem);
	int offset = 0;
	UINT frameState = 0;
	BOOL focusOnly = FALSE;
	UINT state = lpDIS->itemState;
	UINT action = lpDIS->itemAction;
	if (state & ODS_SELECTED)
	{
		frameState = DFCS_PUSHED;
		offset = 1;
	}
	HGDIOBJ image;
	UINT disabled;
	if (state & ODS_DISABLED)
	{
		image = m_disabledBitmap;
		disabled = DSS_DISABLED;
	}
	else
	{
		image = m_bitmap;
		disabled = 0;
	}
	if (action == ODA_FOCUS)
		focusOnly = TRUE;
	if (m_default)
		rect.DeflateRect(1, 1);
	if (!focusOnly)
	{
		if (m_default)
		{
			CPen *old = (CPen *)pDC->SelectStockObject(BLACK_PEN);
			pDC->Rectangle(&lpDIS->rcItem);
			pDC->SelectObject(old);
		}
		pDC->DrawFrameControl(&rect, DFC_BUTTON, frameState | DFCS_BUTTONPUSH);
		if (m_hasCornerColor)
		{
			CPen pen;
			if (pen.CreatePen(PS_SOLID, 1, m_cornerColor))
			{
				CPen *oldPen = pDC->SelectObject(&pen);
				int x = offset + 1 + rect.left;
				int y = rect.top + offset + 1;
				int x2 = x + 7;
				for (int i = 0; i < 8; i++)
				{
					pDC->MoveTo(x, y);
					pDC->LineTo(x2, y);
					y++;
					x2--;
				}
				pDC->SelectObject(oldPen);
			}
		}
		CString text;
		GetWindowText(text);
		if (HasImage())
		{
			CPoint pos;
			if (m_useOffset)
			{
				if (text.IsEmpty())
				{
					pos.x = -1;
					pos.y = -1;
				}
				else
				{
					pos.x = m_imageOffset + rect.left;
					pos.y = -1;
				}
			}
			else
			{
				pos = m_imagePos;
			}
			CenterPoint(&pos, m_width, m_height);
			pos.Offset(offset, offset);
			if (m_icon)
				pDC->DrawState(pos, CSize(m_width, m_height), (HICON)m_icon, disabled, (CBrush *)NULL);
			else if (m_bitmap)
				pDC->DrawState(pos, CSize(m_width, m_height), (HBITMAP)image, disabled | DST_BITMAP, (HBRUSH)NULL);
		}
		if (!text.IsEmpty())
		{
			CSize extent = pDC->GetTextExtent(text);
			CPoint pos;
			if (m_useOffset)
			{
				CRect client;
				GetClientRect(&client);
				if (!HasImage())
				{
					pos.x = -1;
					pos.y = -1;
				}
				else
				{
					int space = client.right - m_textOffset - m_width - m_imageOffset - extent.cx - client.left;
					pos.x = max(0, space) / 2 + m_textOffset + m_width + m_imageOffset;
					pos.y = -1;
				}
			}
			else
			{
				pos = m_textPos;
			}
			int adjust = (pos.y != -1) - 1;
			CenterPoint(&pos, extent.cx, extent.cy);
			pos.Offset(offset, adjust + offset);
			pDC->DrawState(pos, CSize(0, 0), (LPCTSTR)text, disabled, TRUE, 0, (CBrush *)NULL);
		}
	}
	if (!(state & ODS_DISABLED) && (((m_prevState ^ state) & ODS_FOCUS) || (!focusOnly && (state & ODS_FOCUS))))
	{
		CRect focus = rect;
		int inset = min(3, min(rect.Width(), rect.Height()) >> 2);
		focus.DeflateRect(inset, inset);
		pDC->DrawFocusRect(&focus);
	}
	m_prevAction = action;
	m_prevState = state;
}
