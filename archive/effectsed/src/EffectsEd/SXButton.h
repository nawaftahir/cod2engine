#pragma once

// CSXButton, a published MFC button with an image and a text; member names are ours
class CSXButton : public CButton
{
public:
	CSXButton();
	virtual ~CSXButton();

	BOOL HasImage() { return m_icon || m_bitmap; }

	void Redraw();
	BOOL SetIcon(UINT id, int width, int height);
	BOOL SetBitmapCommon(UINT id, int width, int height, COLORREF transparent, BOOL flag);
	void SetCornerColor(COLORREF color);
	int SetImageOffset(int value);
	int SetTextOffset(int value);
	CPoint SetImagePos(CPoint pos);
	CPoint SetTextPos(CPoint pos);
	void CenterPoint(CPoint *pos, int width, int height);
	virtual BOOL PreTranslateMessage(MSG *pMsg);
	BOOL SetBitmap(UINT id, int width, int height);
	BOOL SetMaskedBitmap(UINT id, int width, int height, COLORREF transparent);
	BOOL SetDefaultButton(BOOL value);
	virtual void DrawItem(LPDRAWITEMSTRUCT lpDIS);

	BOOL m_useOffset;
	CPoint m_imagePos;
	CPoint m_textPos;
	int m_imageOffset;
	int m_textOffset;
	HGDIOBJ m_icon;
	HGDIOBJ m_bitmap;
	HGDIOBJ m_disabledBitmap;
	int m_width;
	int m_height;
	bool m_hasCornerColor;
	COLORREF m_cornerColor;
	BOOL m_default;
	int m_prevAction;
	int m_prevState;

	DECLARE_MESSAGE_MAP()
};
