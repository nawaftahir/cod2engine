#pragma once

class CVehicleDlg : public CDialog
{
    DECLARE_DYNAMIC(CVehicleDlg)

public:
    enum { IDD = 228 };

    CVehicleDlg(CWnd *pParent = NULL);
    virtual ~CVehicleDlg();

protected:
    virtual void DoDataExchange(CDataExchange *pDX);
    virtual BOOL OnInitDialog();
    afx_msg void OnSpawnVehicle();
    afx_msg void OnMoveVehicle();
    afx_msg void OnDeleteVehicle();
    afx_msg void OnRideOnInVehicle();
    afx_msg void OnWalkWithVehicle();
    afx_msg void OnVehicleAttackGroup();
    afx_msg void OnVehicleFocusFire();
    afx_msg void OnMakeVehicleDetour();
    afx_msg void OnMakeVehicleGate();
    afx_msg void OnEnableDeathroll();
    afx_msg void OnDisableDeathroll();
    afx_msg void OnSetTeamAllies();
    afx_msg void OnSetTeamAxis();
    afx_msg void OnEnableMachineGuns();
    afx_msg void OnDisableMachineGuns();
    afx_msg void OnEnableMainTurret();
    afx_msg void OnDisableMainTurret();
    afx_msg void OnEnableBadplaces();
    afx_msg void OnDisableBadplaces();
    afx_msg void OnEnableAvoidVehicles();
    afx_msg void OnDisableAvoidVehicles();
    afx_msg void OnHelpSpawnVehicle();
    afx_msg void OnHelpMoveVehicle();
    afx_msg void OnHelpDeleteVehicle();
    afx_msg void OnHelpRideVehicle();
    afx_msg void OnHelpWalkWithVehicle();
    afx_msg void OnHelpAttackGroup();
    afx_msg void OnHelpFocusFire();
    afx_msg void OnHelpDetour();
    afx_msg void OnHelpGate();
    afx_msg void OnHelpDeathroll();
    afx_msg void OnHelpTeam();
    afx_msg void OnHelpMachineGuns();
    afx_msg void OnHelpMainTurret();
    afx_msg void OnHelpBadplaces();
    afx_msg void OnHelpAvoidVehicles();
    afx_msg void OnSetHealth();
    afx_msg void OnResetHealth();
    afx_msg void OnHelpHealth();
    afx_msg void OnSetAccuracy();
    afx_msg void OnCustomdrawAccuracy(NMHDR *pNMHDR, LRESULT *pResult);
    afx_msg void OnChangeAccuracy();
    afx_msg void OnResetAccuracy();
    afx_msg void OnHelpAccuracy();
    afx_msg void OnVehicleAttackOrigins();
    afx_msg void OnHelpAttackOrigins();
    afx_msg void OnEnableTurretAttackAI();
    afx_msg void OnDisableTurretAttackAI();
    afx_msg void OnHelpTurretAttackAI();
    afx_msg void OnSetCrashType();
    afx_msg void OnRemoveCrashPath();
    afx_msg void OnHelpCrashPath();
    afx_msg void OnSetSpeed();
    afx_msg void OnDeleteSpeedKey();
    afx_msg void OnHelpSpeed();
    afx_msg void OnSetLookahead();
    afx_msg void OnDeleteLookaheadKey();
    afx_msg void OnHelpLookahead();
    DECLARE_MESSAGE_MAP()

    CEdit m_editHealth;
    CEdit m_editAccuracy;
    CEdit m_editSpeed;
    CEdit m_editLookahead;
    CSliderCtrl m_slider;
    CComboBox m_combo;
};
