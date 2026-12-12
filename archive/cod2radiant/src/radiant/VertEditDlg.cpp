#include "stdafx.h"
#include "Pmesh.h"
#include "../src/universal/assertive.h"
#include "VertEditDlg.h"



struct VertEditSubclassControl
{
    int controlId;
    HWND window;
    WNDPROC previous;
};

VertEditSubclassControl g_vertEditSubclass[11] =
{
    {1528, NULL, NULL},
    {1527, NULL, NULL},
    {1533, NULL, NULL},
    {1534, NULL, NULL},
    {1535, NULL, NULL},
    {1461, NULL, NULL},
    {1463, NULL, NULL},
    {1530, NULL, NULL},
    {1529, NULL, NULL},
    {1537, NULL, NULL},
    {1526, NULL, NULL},
};










IMPLEMENT_DYNAMIC(CVertEditDlg, CDialog)

CVertEditDlg::CVertEditDlg(CWnd *pParent)
    : CDialog(IDD, pParent)
{
    m_rgb.g = 0;
    m_rgb.b = 0;
    m_rgb.r = 255;
    m_nAlpha = 255;
    m_hsl = VertEdit_RgbToHsl(m_rgb);
}

CVertEditDlg::~CVertEditDlg()
{
}

void CVertEditDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Text(pDX, 1528, m_nAlpha);
    DDX_Slider(pDX, 1527, m_nAlpha);
    DDX_Slider(pDX, 1533, m_hsl.h);
    DDX_Slider(pDX, 1534, m_hsl.s);
    DDX_Slider(pDX, 1535, m_hsl.l);
    DDX_Control(pDX, 1527, m_wndAlpha);
    DDX_Control(pDX, 1533, m_wndHue);
    DDX_Control(pDX, 1534, m_wndSaturation);
    DDX_Control(pDX, 1535, m_wndLuminance);
    DDX_Control(pDX, 1529, m_btnAlpha);
    DDX_Control(pDX, 1530, m_btnColor);
    DDX_Control(pDX, 1537, m_btnRealTime);
}

BEGIN_MESSAGE_MAP(CVertEditDlg, CDialog)
    ON_BN_CLICKED(1526, OnApply)
    ON_BN_CLICKED(1461, OnColorButton)
    ON_WM_HSCROLL()
    ON_WM_DRAWITEM()
    ON_NOTIFY(NM_CUSTOMDRAW, 1533, OnCustomdrawHue)
    ON_NOTIFY(NM_CUSTOMDRAW, 1534, OnCustomdrawSaturation)
    ON_NOTIFY(NM_CUSTOMDRAW, 1535, OnCustomdrawLuminance)
    ON_BN_CLICKED(1464, OnGrab)
END_MESSAGE_MAP()


LRESULT CALLBACK VertEditWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_KEYDOWN && wparam == 'G')
    {
        ::PostMessageA(g_pParentWnd->m_hWnd, WM_COMMAND, 0x81af, 0);
        return 0;
    }
    for (unsigned int i = 0; i < 11; ++i)
        if (window == g_vertEditSubclass[i].window)
            return g_vertEditSubclass[i].previous(window, message, wparam, lparam);
    return 0;
}


BOOL CVertEditDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    for (unsigned int i = 0; i < 11; ++i)
    {
        g_vertEditSubclass[i].window = ::GetDlgItem(GetSafeHwnd(), g_vertEditSubclass[i].controlId);
        g_vertEditSubclass[i].previous = (WNDPROC)::GetWindowLongA(g_vertEditSubclass[i].window, GWL_WNDPROC);
        ::SetWindowLongA(g_vertEditSubclass[i].window, GWL_WNDPROC, (LONG)VertEditWndProc);
    }
    m_wndAlpha.SetRange(0, 255);
    m_wndHue.SetRange(0, 240);
    m_wndSaturation.SetRange(0, 240);
    m_wndLuminance.SetRange(0, 240);
    m_btnRealTime.SetCheck(1);
    UpdateData(FALSE);
    return TRUE;
}

void CVertEditDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
    if (nSBCode <= SB_THUMBTRACK)
    {
        UpdateData(TRUE);
        m_rgb = VertEdit_HslToRgb(m_hsl);
        if (m_wndHue.GetPos() < m_wndHue.GetRangeMax())
        {
            m_wndHue.SetPos(m_wndHue.GetPos() + 1);
            m_wndHue.SetPos(m_wndHue.GetPos() - 1);
        }
        else
        {
            m_wndHue.SetPos(m_wndHue.GetPos() - 1);
            m_wndHue.SetPos(m_wndHue.GetPos() + 1);
        }
        if (m_wndSaturation.GetPos() < m_wndSaturation.GetRangeMax())
        {
            m_wndSaturation.SetPos(m_wndSaturation.GetPos() + 1);
            m_wndSaturation.SetPos(m_wndSaturation.GetPos() - 1);
        }
        else
        {
            m_wndSaturation.SetPos(m_wndSaturation.GetPos() - 1);
            m_wndSaturation.SetPos(m_wndSaturation.GetPos() + 1);
        }
        if (m_wndLuminance.GetPos() < m_wndLuminance.GetRangeMax())
        {
            m_wndLuminance.SetPos(m_wndLuminance.GetPos() + 1);
            m_wndLuminance.SetPos(m_wndLuminance.GetPos() - 1);
        }
        else
        {
            m_wndLuminance.SetPos(m_wndLuminance.GetPos() - 1);
            m_wndLuminance.SetPos(m_wndLuminance.GetPos() + 1);
        }
        Invalidate(FALSE);
        UpdateData(FALSE);
        if (m_btnRealTime.GetCheck())
            ApplyColor();
    }
    CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
}




















// 0x00446830 (609 B)
void CVertEditDlg::ApplyColor()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 199
        assert(b->patch->def == b->def->patch);
        patchMesh_t *p = b->patch->def;
        int changed = 0;
        for (int col = 0; col < p->width; col++)
        {
            for (int row = 0; row < p->height; row++)
            {
                PatchControl *c = &p->ctrl[col][row];
                if (c->flags_34 & 2)
                    continue;
                if (PointInMoveList(c) < 0)
                    continue;
                if (m_btnColor.GetCheck())
                {
                    changed = 1;
                    if (!p->undoSaved)
                    {
                        p->undoSaved = 1;
                        Undo_AddBrush(p->symbiot);
                    }
                    c->color_28[2] = (unsigned char)m_rgb.r;
                    c->color_28[1] = (unsigned char)m_rgb.g;
                    c->color_28[0] = (unsigned char)m_rgb.b;
                }
                if (m_btnAlpha.GetCheck())
                {
                    changed = 1;
                    if (!p->undoSaved)
                    {
                        p->undoSaved = 1;
                        Undo_AddBrush(p->symbiot);
                    }
                    c->color_28[3] = (unsigned char)m_nAlpha;
                }
            }
        }
        if (changed)
            Patch_Rebuild(p, true);
    }
    g_nUpdateBits = -1;
}

void CVertEditDlg::OnApply()
{
    ApplyColor();
}

void CVertEditDlg::OnColorButton()
{
    CColorDialog dlg(RGB(m_rgb.r, m_rgb.g, m_rgb.b), CC_FULLOPEN | CC_RGBINIT);
    if (dlg.DoModal() == IDOK)
    {
        COLORREF color = dlg.m_cc.rgbResult;
        m_rgb.r = GetRValue(color);
        m_rgb.g = GetGValue(color);
        m_rgb.b = GetBValue(color);
        m_hsl = VertEdit_RgbToHsl(m_rgb);
        UpdateData(FALSE);
        Invalidate(FALSE);
        if (m_btnRealTime.GetCheck())
            ApplyColor();
    }
}

void CVertEditDlg::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    if (nIDCtl == 1463)
    {
        HBRUSH brush = CreateSolidBrush(RGB(m_rgb.r, m_rgb.g, m_rgb.b));
        FillRect(lpDrawItemStruct->hDC, &lpDrawItemStruct->rcItem, brush);
        DeleteObject(brush);
        return;
    }

    CDialog::OnDrawItem(nIDCtl, lpDrawItemStruct);
}

// hue slider channel: six gradient segments
void CVertEditDlg::OnCustomdrawHue(NMHDR *pNMHDR, LRESULT *pResult)
{
    NMCUSTOMDRAW *cd = (NMCUSTOMDRAW *)pNMHDR;
    switch (cd->dwDrawStage)
    {
    case CDDS_PREPAINT:
        *pResult = CDRF_NOTIFYITEMDRAW;
        return;
    case CDDS_ITEMPREPAINT:
    {
        if (cd->dwItemSpec != TBCD_CHANNEL)
        {
            *pResult = CDRF_DODEFAULT;
            return;
        }
        CRect rc;
        m_wndHue.GetChannelRect(&rc);
        CRect part = rc;
        int step = (int)((float)(rc.Width() / 6.0f) + 0.5);
        part.right = step;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(255, 0, 0), RGB(255, 255, 0));
        part.left = step;
        part.right = step * 2;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(255, 255, 0), RGB(0, 255, 0));
        part.left = step * 2;
        part.right = step * 3;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(0, 255, 0), RGB(0, 255, 255));
        part.left = step * 3;
        part.right = step * 4;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(0, 255, 255), RGB(0, 0, 255));
        part.left = step * 4;
        part.right = step * 5;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(0, 0, 255), RGB(255, 0, 255));
        part.left = step * 5;
        part.right = rc.right;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(255, 0, 255), RGB(255, 0, 0));
        break;
    }
    default:
        *pResult = CDRF_DODEFAULT;
        return;
    }
    *pResult = CDRF_SKIPDEFAULT;
}

// saturation slider channel: grey to full saturation at the current hue
void CVertEditDlg::OnCustomdrawSaturation(NMHDR *pNMHDR, LRESULT *pResult)
{
    NMCUSTOMDRAW *cd = (NMCUSTOMDRAW *)pNMHDR;
    switch (cd->dwDrawStage)
    {
    case CDDS_PREPAINT:
        *pResult = CDRF_NOTIFYITEMDRAW;
        return;
    case CDDS_ITEMPREPAINT:
    {
        if (cd->dwItemSpec != TBCD_CHANNEL)
        {
            *pResult = CDRF_DODEFAULT;
            return;
        }
        VertEditHsl hsl = m_hsl;
        VertEditRgb lo;
        VertEditRgb hi;
        hsl.s = 0;
        hsl.l = 128;
        lo = VertEdit_HslToRgb(hsl);
        hsl.s = 240;
        hi = VertEdit_HslToRgb(hsl);
        CRect rc;
        m_wndSaturation.GetChannelRect(&rc);
        DrawGradient(CDC::FromHandle(cd->hdc), rc, RGB(lo.r, lo.g, lo.b), RGB(hi.r, hi.g, hi.b));
        break;
    }
    default:
        *pResult = CDRF_DODEFAULT;
        return;
    }
    *pResult = CDRF_SKIPDEFAULT;
}

// luminance slider channel: black to the current colour to white
void CVertEditDlg::OnCustomdrawLuminance(NMHDR *pNMHDR, LRESULT *pResult)
{
    NMCUSTOMDRAW *cd = (NMCUSTOMDRAW *)pNMHDR;
    switch (cd->dwDrawStage)
    {
    case CDDS_PREPAINT:
        *pResult = CDRF_NOTIFYITEMDRAW;
        return;
    case CDDS_ITEMPREPAINT:
    {
        if (cd->dwItemSpec != TBCD_CHANNEL)
        {
            *pResult = CDRF_DODEFAULT;
            return;
        }
        VertEditHsl hsl = m_hsl;
        CRect rc;
        m_wndLuminance.GetChannelRect(&rc);
        CRect part = rc;
        int half = (int)(rc.Width() / 2.0f + 0.5);
        hsl.l = 120;
        VertEditRgb mid = VertEdit_HslToRgb(hsl);
        COLORREF color = RGB(mid.r, mid.g, mid.b);
        part.right = half;
        DrawGradient(CDC::FromHandle(cd->hdc), part, RGB(0, 0, 0), color);
        part.left = half;
        part.right = rc.right;
        DrawGradient(CDC::FromHandle(cd->hdc), part, color, RGB(255, 255, 255));
        break;
    }
    default:
        *pResult = CDRF_DODEFAULT;
        return;
    }
    *pResult = CDRF_SKIPDEFAULT;
}

// fills rect with a left to right gradient

void CVertEditDlg::DrawGradient(CDC *dc, CRect rect, COLORREF from, COLORREF to)
{
    for (int i = 0; i < rect.Width(); i++)
    {
        CRect r;
        r.SetRect(rect.left + i, rect.top, rect.left + i + 1, rect.bottom);
        int red = (int)lerp(GetRValue(from), GetRValue(to), (float)i / (float)rect.Width());
        int green = (int)lerp(GetGValue(from), GetGValue(to), (float)i / (float)rect.Width());
        int blue = (int)lerp(GetBValue(from), GetBValue(to), (float)i / (float)rect.Width());
        dc->FillSolidRect(&r, RGB(red, green, blue));
    }
}


void PostVertEditCommand()
{
    ::PostMessageA(g_pParentWnd->m_hWnd, WM_COMMAND, 0x81af, 0);
}

VertEditHsl VertEdit_RgbToHsl(VertEditRgb rgb)
{
    float rf = rgb.r / 256.0;
    float gf = rgb.g / 256.0;
    float bf = rgb.b / 256.0;
    float mx = max(rf, max(gf, bf));
    float mn = min(rf, min(gf, bf));
    float h, s, l;
    if (mn == mx)
    {
        h = 0;
        s = 0;
        l = rf;
    }
    else
    {
        float sum = mn + mx;
        l = sum / 2.0f;
        if (l < 0.5)
            s = (mx - mn) / sum;
        else
            s = (mx - mn) / (2.0 - mx - mn);
        if (rf == mx)
            h = (gf - bf) / (mx - mn);
        else if (gf == mx)
            h = (bf - rf) / (mx - mn) + 2.0;
        else
            h = (rf - gf) / (mx - mn) + 4.0;
        h = h / 6.0f;
        if (h < 0.0f)
            h += 1.0f;
    }
    VertEditHsl out;
    out.h = (int)(h * 240.0);
    out.s = (int)(s * 240.0);
    out.l = (int)(l * 240.0);
    return out;
}

VertEditRgb VertEdit_HslToRgb(VertEditHsl hsl)
{
    float h = hsl.h / 240.0;
    float s = hsl.s / 240.0;
    float l = hsl.l / 240.0;
    float r, g, b;
    if (s == 0.0f)
    {
        b = l;
        g = l;
        r = l;
    }
    else
    {
        float q;
        if (l < 0.5)
            q = (s + 1.0f) * l;
        else
            q = l + s - l * s;
        float p = 2.0f * l - q;
        float tr = h + 1.0 / 3.0;
        if (tr > 1.0)
            tr -= 1.0f;
        float tg = h;
        float tb = h - 1.0 / 3.0;
        if (tb < 0.0)
            tb += 1.0f;
#define VERTEDIT_CHANNEL(t, outv) \
    if (t < 1.0 / 6.0) \
        outv = (q - p) * t * 6.0 + p; \
    else if (t < 0.5) \
        outv = q; \
    else if (t < 2.0 / 3.0) \
        outv = (q - p) * (2.0 / 3.0 - t) * 6.0 + p; \
    else \
        outv = p;
        VERTEDIT_CHANNEL(tr, r)
        VERTEDIT_CHANNEL(tg, g)
        VERTEDIT_CHANNEL(tb, b)
#undef VERTEDIT_CHANNEL
    }
    VertEditRgb out;
    out.r = (int)(r * 255.0);
    out.g = (int)(g * 255.0);
    out.b = (int)(b * 255.0);
    return out;
}

// takes the colour of the first picked control point
void CVertEditDlg::OnGrab()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->patch)
            continue;
#line 575
        assert(b->patch->def == b->def->patch);
        patchMesh_t *p = b->patch->def;
        for (int col = 0; col < p->width; col++)
        {
            for (int row = 0; row < p->height; row++)
            {
                PatchControl *c = &p->ctrl[col][row];
                if (c->flags_34 & 2)
                    continue;
                if (PointInMoveList(c) < 0)
                    continue;
                m_rgb.r = p->ctrl[col][row].color_28[2];
                m_rgb.g = p->ctrl[col][row].color_28[1];
                m_rgb.b = p->ctrl[col][row].color_28[0];
                m_hsl = VertEdit_RgbToHsl(m_rgb);
                break;
            }
        }
    }
    // step each slider and back so it redraws
    int hueMax = m_wndHue.GetRangeMax();
    if (m_wndHue.GetPos() < hueMax)
    {
        m_wndHue.SetPos(m_wndHue.GetPos() + 1);
        m_wndHue.SetPos(m_wndHue.GetPos() - 1);
    }
    else
    {
        m_wndHue.SetPos(m_wndHue.GetPos() - 1);
        m_wndHue.SetPos(m_wndHue.GetPos() + 1);
    }
    int satMax = m_wndSaturation.GetRangeMax();
    if (m_wndSaturation.GetPos() < satMax)
    {
        m_wndSaturation.SetPos(m_wndSaturation.GetPos() + 1);
        m_wndSaturation.SetPos(m_wndSaturation.GetPos() - 1);
    }
    else
    {
        m_wndSaturation.SetPos(m_wndSaturation.GetPos() - 1);
        m_wndSaturation.SetPos(m_wndSaturation.GetPos() + 1);
    }
    int lumMax = m_wndLuminance.GetRangeMax();
    if (m_wndLuminance.GetPos() < lumMax)
    {
        m_wndLuminance.SetPos(m_wndLuminance.GetPos() + 1);
        m_wndLuminance.SetPos(m_wndLuminance.GetPos() - 1);
    }
    else
    {
        m_wndLuminance.SetPos(m_wndLuminance.GetPos() - 1);
        m_wndLuminance.SetPos(m_wndLuminance.GetPos() + 1);
    }
    UpdateData(FALSE);
    Invalidate(FALSE);
    g_nUpdateBits = -1;
}
