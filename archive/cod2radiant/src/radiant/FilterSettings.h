#pragma once

/* CFilterSettings is the retail class name (RTTI); only the members written here are declared. */
class CFilterSettings : public CDialog
{
public:
  CString m_text470; // offset 0x70, bound to edit 0x470
  CFilterSettings(CWnd *pParent);
  virtual void DoDataExchange(CDataExchange *pDX);
  virtual BOOL OnInitDialog();
  afx_msg void OnShowWindow(BOOL bShow, UINT nStatus);
  virtual void OnOK();
  virtual void OnCancel();
  void OnAddDelete();
  void OnSetfocusText();
  virtual BOOL OnCommand(WPARAM wParam, LPARAM lParam);
  void OnCheckWorld();
  void OnCheckCurves();
  void OnCheckTerrain();
  void OnCheckSkies();
  void OnCheckWater();
  void OnCheckTrigger();
  void OnCheckStructural();
  void OnCheckDetail();
  void OnCheckWeaponClip();
  void OnCheckNonColliding();
  void OnCheckTranslucent();
  void OnCheckCaulk();
  void OnCheckClip();
  void OnCheckHint();
  void OnCheckPortal();
  void OnCheckDecals();
  void OnCheckNonDecals();
  void OnCheckEnt();
  void OnCheckLights();
  void OnCheckEntityModels();
  void OnCheckStaticModels();
  void OnCheckAI();
  void OnCheckPathNodes();
  void OnCheckActionNodes();
  void OnCheckMisc();
  void OnCheckFuncs();
  void OnCheckInfo();
  void OnCheckWeapons();
  void OnCheckItems();
  void OnCheckNames();
  void OnCheckAngles();
  void OnCheckConnections();
  void OnCheckBlocks();
  void OnCheckCoordinates();
  void OnCheckGoalVolume();
  void OnCheckMantle();
  void OnCheckBCS();
  void OnCheckEscort();
  void OnCheckKill();
  void OnCheckSpawner();
  void OnCheckStopSpawn();
  void OnCheckFriendly();
  void OnCheckAmbient();
  DECLARE_MESSAGE_MAP()
};
