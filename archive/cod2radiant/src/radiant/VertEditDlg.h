#pragma once

struct VertEditRgb
{
    int r;
    int g;
    int b;
};

struct VertEditHsl
{
    int h;
    int s;
    int l;
};

class CVertEditDlg : public CDialog
{
    DECLARE_DYNAMIC(CVertEditDlg)

public:
    enum { IDD = 226 };

    CVertEditDlg(CWnd *pParent = NULL);
    virtual ~CVertEditDlg();

protected:
    virtual void DoDataExchange(CDataExchange *pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
    afx_msg void OnApply();
    afx_msg void OnColorButton();
    afx_msg void OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct);
    void ApplyColor();
    void DrawGradient(CDC *dc, CRect rect, COLORREF from, COLORREF to);
    afx_msg void OnCustomdrawHue(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnCustomdrawSaturation(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnCustomdrawLuminance(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnGrab();
    DECLARE_MESSAGE_MAP()

    int m_nAlpha;
    VertEditRgb m_rgb;
    VertEditHsl m_hsl;
    int m_nUnused8c; // retail layout proves this 4-byte member; semantics remain unknown

    CSliderCtrl m_wndAlpha;
    CSliderCtrl m_wndHue;
    CSliderCtrl m_wndSaturation;
    CSliderCtrl m_wndLuminance;
    CButton m_btnAlpha;
    CButton m_btnColor;
    CButton m_btnRealTime;

};

VertEditHsl VertEdit_RgbToHsl(VertEditRgb rgb);
VertEditRgb VertEdit_HslToRgb(VertEditHsl hsl);
