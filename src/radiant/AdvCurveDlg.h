#pragma once

class CAdvCurveEditDlg : public CDialog
{
public:
    CAdvCurveEditDlg(CWnd *parent);
    virtual void DoDataExchange(CDataExchange *dx);
    DECLARE_MESSAGE_MAP()
public:
    afx_msg void OnDestroy();
    afx_msg int OnCreate(LPCREATESTRUCT create);
    afx_msg void OnHScroll(UINT code, UINT position, CScrollBar *bar);
protected:
    virtual LRESULT DefWindowProc(UINT message, WPARAM wparam, LPARAM lparam);
    virtual BOOL OnInitDialog();
    virtual void OnOK();
    virtual void OnCancel();
public:
    afx_msg void OnKillfocusRange();
    afx_msg void OnInnerRadiusPresets();
    afx_msg void OnOuterRadiusPresets();
    afx_msg void OnAmplitudePresets();
    afx_msg void OnPaintMode();
    afx_msg void OnPickColor();
    afx_msg void OnDrawItem(int id, LPDRAWITEMSTRUCT item);
    afx_msg void OnPickAlpha();
    void SetInnerRadius(float value);
    void SetOuterRadius(float value);
    void CurveEdit_InputToValue(float value);
    void CurveEdit_SetRange();
    int TrackPresetMenu(const char *const *items, int count, int x, int y);
    int GetPaintMode();
    void AdvPatchEdit_SetMode(int selected);
    bool IsSoftSelectActive();
    bool IsHeightEnabled();
    bool IsRGBEnabled();
    bool IsRedEnabled();
    bool IsGreenEnabled();
    bool IsBlueEnabled();
    bool IsAlphaEnabled();
    bool CurvEditDlg_OnSomeSetting();
    void SetColor(COLORREF value);
    COLORREF GetColor();
    void SetAlpha(BYTE value);
    BYTE GetAlpha();
    void SetHeight(float value);
    float GetHeight();


    CButton outerRadiusButton;
    CButton innerRadiusButton;
    CButton amplitudeButton;
    CEdit outerRadiusEdit;
    CEdit innerRadiusEdit;
    CEdit amplitudeEdit;
    CEdit innerRadiusMaxEdit;
    CEdit outerRadiusMaxEdit;
    CEdit edit_unbound;
    CSliderCtrl outerRadiusSlider;
    CSliderCtrl innerRadiusSlider;
    CSliderCtrl amplitudeSlider;
    CButton onlyWhileOpenCheck;
    CButton unselectedPatchesCheck;
    COLORREF color;
    BYTE alpha;
};

extern CAdvCurveEditDlg g_curveDialog;
