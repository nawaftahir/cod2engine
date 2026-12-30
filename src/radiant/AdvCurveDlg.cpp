#include "stdafx.h"
#include "win_main.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>

struct CurveControl
{
    int sliderId;
    int editId;
    float value;
    float minimum;
    float maximum;
    float step;
    HWND slider;
    HWND edit;
};

typedef char CurveControlSize[(sizeof(CurveControl) == 32) ? 1 : -1];
typedef char CurveControlValue[(offsetof(CurveControl, value) == 8) ? 1 : -1];
typedef char CurveControlEdit[(offsetof(CurveControl, edit) == 28) ? 1 : -1];

struct CurveSelection
{
    int controlId;
    int value;
    int unused08;
};

struct CurveSubclass
{
    int controlId;
    HWND window;
    WNDPROC previous;
};

typedef char CurveSelectionSize[(sizeof(CurveSelection) == 12) ? 1 : -1];
typedef char CurveSubclassSize[(sizeof(CurveSubclass) == 12) ? 1 : -1];

CurveSelection g_curveSelection[7] =
{
    {1435, 0, 0},
    {1439, 1, 1},
    {1437, 2, 0},
    {1436, 3, 0},
    {1438, 4, 0},
    {1468, 5, 0},
    {1440, 6, 0},
};

CurveSubclass g_curveSubclass[17] =
{
    {1424, NULL, NULL},
    {1425, NULL, NULL},
    {1426, NULL, NULL},
    {1431, NULL, NULL},
    {1432, NULL, NULL},
    {1435, NULL, NULL},
    {1439, NULL, NULL},
    {1437, NULL, NULL},
    {1436, NULL, NULL},
    {1438, NULL, NULL},
    {1440, NULL, NULL},
    {1069, NULL, NULL},
    {1070, NULL, NULL},
    {1071, NULL, NULL},
    {1428, NULL, NULL},
    {1429, NULL, NULL},
    {1430, NULL, NULL},
};

CurveControl g_curveControls[3] =
{
    {1424, 1428, 16.0f, 0.0f, 1024.0f, 16.0f, NULL, NULL},
    {1425, 1429, 64.0f, 0.0f, 1024.0f, 16.0f, NULL, NULL},
    {1426, 1430,  8.0f, 0.0f,   16.0f,  1.0f, NULL, NULL}
};
int g_curveEditUnused = 0; // original name unknown
typedef char CurveParentWindowOffset[(offsetof(CWnd, m_hWnd) == 0x1c) ? 1 : -1];


void CurveEdit_DisplayValue(int index)
{
    char text[64];
    if (index >= 0 && index < sizeof(g_curveControls) / sizeof(g_curveControls[0]) && g_curveControls[index].edit)
    {
        if (g_curveControls[index].sliderId == 1426)
            sprintf(text, "%g", CurveEdit_GetAmplitude());
        else
            sprintf(text, "%g", g_curveControls[index].value);
        SetWindowTextA(g_curveControls[index].edit, text);
        g_nUpdateBits |= 1;
    }
}

float CurveEdit_GetSliderValue(int id) // original name unknown
{
    for (unsigned int i = 0; i < 3; ++i)
        if (g_curveControls[i].sliderId == id)
            return g_curveControls[i].value;
    return 0.0f;
}

void CurveEdit_BindData(int id, float value)
{
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (g_curveControls[i].sliderId == id)
        {
            if (value <= g_curveControls[i].minimum)
                value = g_curveControls[i].minimum;
            else if (value >= g_curveControls[i].maximum)
                value = g_curveControls[i].maximum;
            int position = (int)floor((float)((value - g_curveControls[i].minimum) / g_curveControls[i].step + 0.5f));
            g_curveControls[i].value = (float)position * g_curveControls[i].step + g_curveControls[i].minimum;
            if (g_curveControls[i].slider)
                SendMessageA(g_curveControls[i].slider, 0x405, TRUE, position);
            CurveEdit_DisplayValue(i);
        }
    }
}

#include "AdvCurveDlg.h"

typedef char CurveDialogSize[(sizeof(CAdvCurveEditDlg) == 0x4d8) ? 1 : -1];
typedef char CurveFirstControl[(offsetof(CAdvCurveEditDlg, outerRadiusButton) == 0x70) ? 1 : -1];
typedef char CurveColorOffset[(offsetof(CAdvCurveEditDlg, color) == 0x4d0) ? 1 : -1];
typedef char CurveAlphaOffset[(offsetof(CAdvCurveEditDlg, alpha) == 0x4d4) ? 1 : -1];

CAdvCurveEditDlg::CAdvCurveEditDlg(CWnd *parent) : CDialog(187, parent)
{
}


void CAdvCurveEditDlg::DoDataExchange(CDataExchange *dx)
{
    CDialog::DoDataExchange(dx);
    DDX_Control(dx, 0x042e, outerRadiusButton);
    DDX_Control(dx, 0x042d, innerRadiusButton);
    DDX_Control(dx, 0x042f, amplitudeButton);
    DDX_Control(dx, 0x0595, outerRadiusEdit);
    DDX_Control(dx, 0x0594, innerRadiusEdit);
    DDX_Control(dx, 0x0596, amplitudeEdit);
    DDX_Control(dx, 0x05ca, innerRadiusMaxEdit);
    DDX_Control(dx, 0x05cb, outerRadiusMaxEdit);
    DDX_Control(dx, 0x0591, outerRadiusSlider);
    DDX_Control(dx, 0x0590, innerRadiusSlider);
    DDX_Control(dx, 0x0592, amplitudeSlider);
    DDX_Control(dx, 0x0597, onlyWhileOpenCheck);
    DDX_Control(dx, 0x0598, unselectedPatchesCheck);
}


BEGIN_MESSAGE_MAP(CAdvCurveEditDlg, CDialog)
    ON_WM_DESTROY()
    ON_WM_CREATE()
    ON_WM_HSCROLL()
    ON_EN_KILLFOCUS(0x594, OnKillfocusRange)
    ON_EN_KILLFOCUS(0x5ca, OnKillfocusRange)
    ON_EN_KILLFOCUS(0x5cb, OnKillfocusRange)
    ON_BN_CLICKED(0x42d, OnInnerRadiusPresets)
    ON_BN_CLICKED(0x42e, OnOuterRadiusPresets)
    ON_BN_CLICKED(0x42f, OnAmplitudePresets)
    ON_EN_KILLFOCUS(0x595, OnKillfocusRange)
    ON_EN_KILLFOCUS(0x596, OnKillfocusRange)
    ON_BN_CLICKED(0x5a0, OnPaintMode)
    ON_BN_CLICKED(0x59f, OnPaintMode)
    ON_BN_CLICKED(0x59d, OnPaintMode)
    ON_BN_CLICKED(0x59e, OnPaintMode)
    ON_BN_CLICKED(0x59b, OnPaintMode)
    ON_BN_CLICKED(0x59c, OnPaintMode)
    ON_BN_CLICKED(0x5b4, OnPickColor)
    ON_WM_DRAWITEM()
    ON_BN_CLICKED(0x5b8, OnPickAlpha)
END_MESSAGE_MAP()

BOOL CurveEdit_ToggleDialog()
{
    return g_pParentWnd->PostMessage(WM_COMMAND, 0x816a, 0);
}

void CAdvCurveEditDlg::OnCancel()
{
    g_pParentWnd->PostMessage(WM_COMMAND, 0x816a, 0);
}

void CAdvCurveEditDlg::CurveEdit_SetRange()
{
    CString text;
    innerRadiusMaxEdit.GetWindowText(text);
    float value = (float)atof(text);
    if (value == 0.0f)
    {
        value = 1024.0f;
        GetDlgItem(0x5ca)->SetWindowText("1024");
    }
    g_curveControls[0].maximum = value;
    g_curveControls[0].step = value / 64.0f;
    outerRadiusMaxEdit.GetWindowText(text);
    value = (float)atof(text);
    if (value == 0.0f)
    {
        value = 1024.0f;
        GetDlgItem(0x5cb)->SetWindowText("1024");
    }
    g_curveControls[1].maximum = value;
    g_curveControls[1].step = value / 64.0f;
    innerRadiusEdit.GetWindowText(text);
    SetInnerRadius((float)atof(text));
    outerRadiusEdit.GetWindowText(text);
    SetOuterRadius((float)atof(text));
    amplitudeEdit.GetWindowText(text);
    CurveEdit_InputToValue((float)atof(text));
    g_nUpdateBits |= 1;
}


void CAdvCurveEditDlg::OnOK()
{
    CurveEdit_SetRange();
}


void CAdvCurveEditDlg::OnDestroy()
{
    CDialog::OnDestroy();
    SaveWindowPlacement(GetSafeHwnd(), "Radiant::AdvCurveDlgPlace");
}

int CAdvCurveEditDlg::OnCreate(LPCREATESTRUCT create)
{
    if (CDialog::OnCreate(create) == -1)
        return -1;
    WINDOWPLACEMENT current;
    GetWindowPlacement(&current);
    LoadWindowPlacement("Radiant::AdvCurveDlgPlace", GetSafeHwnd());
    SetWindowPos(NULL, 0, 0, current.rcNormalPosition.right - current.rcNormalPosition.left,
                 current.rcNormalPosition.bottom - current.rcNormalPosition.top, SWP_NOMOVE | SWP_NOZORDER);
    return 0;
}

LRESULT CALLBACK CurveEdit_ControlProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) // original name unknown
{
    if (message == WM_KEYDOWN && wparam == 'Y')
    {
        g_pParentWnd->PostMessage(WM_COMMAND, 0x816a, 0);
        return 0;
    }
    for (unsigned int i = 0; i < 17; ++i)
        if (window == g_curveSubclass[i].window)
            return g_curveSubclass[i].previous(window, message, wparam, lparam);
    return 0;
}

BOOL CAdvCurveEditDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    for (unsigned int i = 0; i < 17; ++i)
    {
        g_curveSubclass[i].window = ::GetDlgItem(GetSafeHwnd(), g_curveSubclass[i].controlId);
        g_curveSubclass[i].previous = (WNDPROC)::GetWindowLongA(g_curveSubclass[i].window, GWL_WNDPROC);
        ::SetWindowLongA(g_curveSubclass[i].window, GWL_WNDPROC, (LONG)CurveEdit_ControlProc);
    }
    for (unsigned int i = 0; i < 3; ++i)
    {
        CSliderCtrl *slider = (CSliderCtrl *)GetDlgItem(g_curveControls[i].sliderId);
        if (slider)
        {
            int maximum = (int)floor((float)((g_curveControls[i].maximum - g_curveControls[i].minimum) / g_curveControls[i].step + 0.5f));
            int position = (int)floor((float)((g_curveControls[i].value - g_curveControls[i].minimum) / g_curveControls[i].step + 0.5f));
            slider->SetRange(0, maximum, FALSE);
            slider->SetPos(position);
            g_curveControls[i].slider = slider->m_hWnd;
            g_curveControls[i].edit = ::GetDlgItem(GetSafeHwnd(), g_curveControls[i].editId);
            CurveEdit_DisplayValue(i);
        }
        else
        {
            g_curveControls[i].slider = NULL;
            g_curveControls[i].edit = NULL;
        }
    }
    AdvPatchEdit_SetMode(6);
    ((CButton *)GetDlgItem(0x5bd))->SetCheck(1);
    GetDlgItem(0x5bb)->SetWindowText("0");
    onlyWhileOpenCheck.SetCheck(1);
    unselectedPatchesCheck.SetCheck(0);
    return TRUE;
}

LRESULT CAdvCurveEditDlg::DefWindowProc(UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_CLOSE)
        return 0;
    return CDialog::DefWindowProc(message, wparam, lparam);
}

void CAdvCurveEditDlg::OnHScroll(UINT code, UINT position, CScrollBar *bar)
{
    HWND window = bar->GetSafeHwnd();
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (g_curveControls[i].slider == window)
        {
            int sliderPosition = ((CSliderCtrl *)bar)->GetPos();
            g_curveControls[i].value = (float)sliderPosition * g_curveControls[i].step + g_curveControls[i].minimum;
            if (g_curveControls[i].value > g_curveControls[i].maximum)
                g_curveControls[i].value = g_curveControls[i].maximum;
            CurveEdit_DisplayValue(i);
            break;
        }
    }
    CDialog::OnHScroll(code, position, bar);
}

float CurveEdit_GetInnerRadius() // original name unknown
{
    return CurveEdit_GetSliderValue(1424);
}

float CurveEdit_GetOuterRadius() // original name unknown
{
    return CurveEdit_GetSliderValue(1425);
}




float CurveEdit_GetAmplitude() // original name unknown
{
    return pow(2.0f, CurveEdit_GetSliderValue(1426) - 8.0f);
}

void CAdvCurveEditDlg::SetInnerRadius(float value)
{
    CurveEdit_BindData(1424, value);
}

void CAdvCurveEditDlg::SetOuterRadius(float value)
{
    CurveEdit_BindData(1425, value);
}

void CAdvCurveEditDlg::CurveEdit_InputToValue(float value)
{
    float denominator = log(2.0f);
    CurveEdit_BindData(1426, log(value) / denominator + 8.0f);
}

bool CAdvCurveEditDlg::IsSoftSelectActive()
{
    if (onlyWhileOpenCheck.GetCheck() && !IsWindowVisible())
        return false;
    if (GetPaintMode() == 6)
        return false;
    float first = CurveEdit_GetInnerRadius();
    if (CurveEdit_GetOuterRadius() <= first)
        return false;
    return true;
}

int CAdvCurveEditDlg::GetPaintMode()
{
    for (unsigned int i = 0; i < 7; ++i)
    {
        CWnd *control = GetDlgItem(g_curveSelection[i].controlId);
        if (control && ((CButton *)control)->GetCheck())
            return g_curveSelection[i].value;
    }
    return 6;
}

void CAdvCurveEditDlg::AdvPatchEdit_SetMode(int selected)
{
    for (unsigned int i = 0; i < 7; ++i)
    {
        CWnd *control = GetDlgItem(g_curveSelection[i].controlId);
        if (control)
            ((CButton *)control)->SetCheck(selected == g_curveSelection[i].value);
    }
    Invalidate(FALSE);
}

bool CAdvCurveEditDlg::IsHeightEnabled()
{
    if (!((CButton *)GetDlgItem(0x5bd))->GetCheck())
        return false;
    return true;
}

bool CAdvCurveEditDlg::IsRGBEnabled()
{
    if (!((CButton *)GetDlgItem(0x5be))->GetCheck())
        return false;
    return true;
}

bool CAdvCurveEditDlg::IsRedEnabled()
{
    if (!((CButton *)GetDlgItem(0x5bf))->GetCheck())
        return false;
    return true;
}

bool CAdvCurveEditDlg::IsGreenEnabled()
{
    if (!((CButton *)GetDlgItem(0x5c0))->GetCheck())
        return false;
    return true;
}

bool CAdvCurveEditDlg::IsBlueEnabled()
{
    if (!((CButton *)GetDlgItem(0x5c1))->GetCheck())
        return false;
    return true;
}

bool CAdvCurveEditDlg::IsAlphaEnabled()
{
    if (!((CButton *)GetDlgItem(0x5c2))->GetCheck())
        return false;
    return true;
}

bool CAdvCurveEditDlg::CurvEditDlg_OnSomeSetting()
{
    if (!unselectedPatchesCheck.GetCheck())
        return false;
    return true;
}

void CAdvCurveEditDlg::OnKillfocusRange() // original name unknown
{
    CurveEdit_SetRange();
}

int CAdvCurveEditDlg::TrackPresetMenu(const char *const *items, int count, int x, int y)
{
    CMenu menu;
    menu.CreatePopupMenu();
    for (int i = 0; i < count; ++i)
        menu.AppendMenu(MF_STRING, i + 1, items[i]);
    int result = menu.TrackPopupMenu(TPM_RETURNCMD, x, y, this);
    return result - 1;
}

void CAdvCurveEditDlg::OnInnerRadiusPresets()
{
    static const char *g_curveFirstPresets[7] =
    {
        "0", "16", "32", "64", "128", "256", "512"
    };
    RECT rect;
    innerRadiusButton.GetWindowRect(&rect);
    int index = TrackPresetMenu(g_curveFirstPresets, sizeof(g_curveFirstPresets) / sizeof(g_curveFirstPresets[0]), rect.right, rect.top);
    if (index >= 0 && index < sizeof(g_curveFirstPresets) / sizeof(g_curveFirstPresets[0]))
    {
        float value = (float)atof(g_curveFirstPresets[index]);
        CurveEdit_BindData(1424, value);
    }
}

void CAdvCurveEditDlg::OnOuterRadiusPresets()
{
    static const char *g_curveSecondPresets[7] =
    {
        "16", "32", "64", "128", "256", "512", "1024"
    };
    RECT rect;
    outerRadiusButton.GetWindowRect(&rect);
    int index = TrackPresetMenu(g_curveSecondPresets, sizeof(g_curveSecondPresets) / sizeof(g_curveSecondPresets[0]), rect.right, rect.top);
    if (index >= 0 && index < sizeof(g_curveSecondPresets) / sizeof(g_curveSecondPresets[0]))
    {
        float value = (float)atof(g_curveSecondPresets[index]);
        CurveEdit_BindData(1425, value);
    }
}

void CAdvCurveEditDlg::OnAmplitudePresets()
{
    static const char *g_curveScalePresets[8] =
    {
        "0.125", "0.25", "0.5", "1.0", "2.0", "4.0", "8.0", "16.0"
    };
    RECT rect;
    amplitudeButton.GetWindowRect(&rect);
    int index = TrackPresetMenu(g_curveScalePresets, sizeof(g_curveScalePresets) / sizeof(g_curveScalePresets[0]), rect.right, rect.top);
    if (index >= 0 && index < sizeof(g_curveScalePresets) / sizeof(g_curveScalePresets[0]))
    {
        CurveEdit_InputToValue((float)atof(g_curveScalePresets[index]));
    }
}

void CAdvCurveEditDlg::OnPaintMode()
{
    g_nUpdateBits |= 1;
}

void CAdvCurveEditDlg::OnPickColor()
{
    CColorDialog dialog(color, 0, NULL);
    if (dialog.DoModal() == IDOK)
    {
        color = dialog.m_cc.rgbResult;
        Invalidate(FALSE);
    }
}

void CAdvCurveEditDlg::OnPickAlpha()
{
    CColorDialog dialog(RGB(alpha, alpha, alpha), 0, NULL);
    if (dialog.DoModal() == IDOK)
    {
        COLORREF value = dialog.m_cc.rgbResult;
        alpha = (BYTE)((GetRValue(value) + GetGValue(value) + GetBValue(value)) / 3);
        Invalidate(FALSE);
    }
}

void CAdvCurveEditDlg::SetColor(COLORREF value)
{
    color = value;
    Invalidate(FALSE);
}

COLORREF CAdvCurveEditDlg::GetColor()
{
    return color;
}

void CAdvCurveEditDlg::SetAlpha(BYTE value)
{
    alpha = value;
    Invalidate(FALSE);
}

BYTE CAdvCurveEditDlg::GetAlpha()
{
    return alpha;
}

void CAdvCurveEditDlg::SetHeight(float value)
{
    char text[256];
    sprintf(text, "%.0f", value);
    GetDlgItem(0x5bb)->SetWindowText(text);
}

float CAdvCurveEditDlg::GetHeight()
{
    char text[256];
    GetDlgItem(0x5bb)->GetWindowText(text, sizeof(text));
    return (float)atof(text);
}

void CAdvCurveEditDlg::OnDrawItem(int id, LPDRAWITEMSTRUCT item)
{
    if (id == 0x5b6)
    {
        HBRUSH brush = CreateSolidBrush(color);
        ::FillRect(item->hDC, &item->rcItem, brush);
        DeleteObject(brush);
    }
    else if (id == 0x5ba)
    {
        HBRUSH brush = CreateSolidBrush(RGB(alpha, alpha, alpha));
        ::FillRect(item->hDC, &item->rcItem, brush);
        DeleteObject(brush);
    }
    else
        CDialog::OnDrawItem(id, item);
}

