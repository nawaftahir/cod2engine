#include "stdafx.h"
#include "../src/universal/assertive.h"
#include "MainFrm.h"



extern "C" {
}

#include "FilterSettings.h"

CFilterSettings::CFilterSettings(CWnd *pParent) : CDialog(0xb4, pParent)
{
  m_text470 = "";
}
void CFilterSettings::DoDataExchange(CDataExchange *pDX)
{
  CDialog::DoDataExchange(pDX);
  DDX_Text(pDX, 0x470, m_text470);
}

BEGIN_MESSAGE_MAP(CFilterSettings, CDialog)
	ON_WM_SHOWWINDOW()
	ON_BN_CLICKED(1380, OnAddDelete)
	ON_EN_SETFOCUS(1136, OnSetfocusText)
	ON_WM_KEYDOWN()
	ON_WM_SYSKEYDOWN()
	ON_BN_CLICKED(1415, OnCheckWorld)
	ON_BN_CLICKED(1383, OnCheckCurves)
	ON_BN_CLICKED(1414, OnCheckTerrain)
	ON_BN_CLICKED(1403, OnCheckSkies)
	ON_BN_CLICKED(1404, OnCheckWater)
	ON_BN_CLICKED(1487, OnCheckTrigger)
	ON_BN_CLICKED(1386, OnCheckStructural)
	ON_BN_CLICKED(1401, OnCheckDetail)
	ON_BN_CLICKED(1397, OnCheckWeaponClip)
	ON_BN_CLICKED(1405, OnCheckNonColliding)
	ON_BN_CLICKED(1406, OnCheckTranslucent)
	ON_BN_CLICKED(1395, OnCheckCaulk)
	ON_BN_CLICKED(1384, OnCheckClip)
	ON_BN_CLICKED(1396, OnCheckHint)
	ON_BN_CLICKED(1407, OnCheckPortal)
	ON_BN_CLICKED(1408, OnCheckDecals)
	ON_BN_CLICKED(1410, OnCheckNonDecals)
	ON_BN_CLICKED(1390, OnCheckEnt)
	ON_BN_CLICKED(1400, OnCheckLights)
	ON_BN_CLICKED(1394, OnCheckEntityModels)
	ON_BN_CLICKED(1392, OnCheckStaticModels)
	ON_BN_CLICKED(1391, OnCheckAI)
	ON_BN_CLICKED(1413, OnCheckPathNodes)
	ON_BN_CLICKED(1389, OnCheckActionNodes)
	ON_BN_CLICKED(1388, OnCheckMisc)
	ON_BN_CLICKED(1393, OnCheckFuncs)
	ON_BN_CLICKED(1412, OnCheckInfo)
	ON_BN_CLICKED(1398, OnCheckWeapons)
	ON_BN_CLICKED(1488, OnCheckItems)
	ON_BN_CLICKED(1387, OnCheckNames)
	ON_BN_CLICKED(1381, OnCheckAngles)
	ON_BN_CLICKED(1399, OnCheckConnections)
	ON_BN_CLICKED(1382, OnCheckBlocks)
	ON_BN_CLICKED(1416, OnCheckCoordinates)
	ON_BN_CLICKED(1523, OnCheckGoalVolume)
	ON_BN_CLICKED(1409, OnCheckMantle)
	ON_BN_CLICKED(1539, OnCheckBCS)
	ON_BN_CLICKED(1541, OnCheckEscort)
	ON_BN_CLICKED(1547, OnCheckKill)
	ON_BN_CLICKED(1624, OnCheckSpawner)
	ON_BN_CLICKED(1544, OnCheckStopSpawn)
	ON_BN_CLICKED(1625, OnCheckFriendly)
	ON_BN_CLICKED(1623, OnCheckAmbient)
END_MESSAGE_MAP()

#define SET_CHECK(id, expr) ((CButton *)dlg->GetDlgItem(id))->SetCheck(!(expr))
extern "C" void FilterSettings_UpdateChecks(CWnd *dlg)
{
  SET_CHECK(0x56e, g_qeglobals.d_savedinfo.exclude & 0x2);
  SET_CHECK(0x578, g_qeglobals.d_savedinfo.exclude & 1);
  SET_CHECK(0x57c, g_qeglobals.d_savedinfo.exclude & 0x8);
  SET_CHECK(0x568, g_qeglobals.d_savedinfo.exclude & 0x20);
  SET_CHECK(0x587, g_qeglobals.d_savedinfo.exclude & 0x10);
  SET_CHECK(0x579, g_qeglobals.d_savedinfo.exclude & 0x40);
  SET_CHECK(0x56a, g_qeglobals.d_savedinfo.exclude & 0x20000000);
  SET_CHECK(0x57e, g_qeglobals.d_savedinfo.exclude & 0x10000000);
  SET_CHECK(0x57f, g_qeglobals.d_savedinfo.exclude2 & 0x2);
  SET_CHECK(0x575, g_qeglobals.d_savedinfo.exclude & 0x2000000);
  SET_CHECK(0x57d, g_qeglobals.d_savedinfo.exclude2 & 0x10);
  SET_CHECK(0x57b, g_qeglobals.d_savedinfo.exclude & 0x8000000);
  SET_CHECK(0x581, g_qeglobals.d_savedinfo.exclude & (int)0x80000000);
  SET_CHECK(0x603, g_qeglobals.d_savedinfo.exclude2 & 0x200);
  SET_CHECK(0x605, g_qeglobals.d_savedinfo.exclude2 & 0x800);
  SET_CHECK(0x60b, g_qeglobals.d_savedinfo.exclude2 & 0x1000);
  SET_CHECK(0x658, g_qeglobals.d_savedinfo.exclude2 & 0x2000);
  SET_CHECK(0x608, g_qeglobals.d_savedinfo.exclude2 & 0x4000);
  SET_CHECK(0x659, g_qeglobals.d_savedinfo.exclude2 & 0x8000);
  SET_CHECK(0x657, *((unsigned short *)&g_qeglobals.d_savedinfo.exclude2 + 1) & 1);
  SET_CHECK(0x574, g_qeglobals.d_savedinfo.exclude & 0x1000);
  SET_CHECK(0x567, g_qeglobals.d_savedinfo.exclude & 0x80);
  SET_CHECK(0x586, g_qeglobals.d_savedinfo.exclude & 0x8000);
  SET_CHECK(0x565, g_qeglobals.d_savedinfo.exclude & 0x4000);
  SET_CHECK(0x5cf, g_qeglobals.d_savedinfo.exclude & 0x800000);
  SET_CHECK(0x5d0, *((unsigned short *)&g_qeglobals.d_savedinfo.exclude + 1) & 1);
  SET_CHECK(0x56f, g_qeglobals.d_savedinfo.exclude & 0x20000);
  SET_CHECK(0x584, g_qeglobals.d_savedinfo.exclude & 0x40000);
  SET_CHECK(0x570, g_qeglobals.d_savedinfo.exclude & 0x80000);
  SET_CHECK(0x576, g_qeglobals.d_savedinfo.exclude & 0x100000);
  SET_CHECK(0x571, g_qeglobals.d_savedinfo.exclude & 0x200000);
  SET_CHECK(0x56c, *((unsigned char *)&g_qeglobals.d_savedinfo.exclude + 3) & 1);
  SET_CHECK(0x577, g_qeglobals.d_savedinfo.exclude & 0x4);
  SET_CHECK(0x573, g_qeglobals.d_savedinfo.exclude & 0x2000);
  SET_CHECK(0x57b, g_qeglobals.d_savedinfo.exclude & 0x8000000);
  SET_CHECK(0x572, g_qeglobals.d_savedinfo.exclude & 0x40000000);
  SET_CHECK(0x585, g_qeglobals.d_savedinfo.exclude2 & 1);
  SET_CHECK(0x580, g_qeglobals.d_savedinfo.exclude2 & 0x8);
  SET_CHECK(0x582, g_qeglobals.d_savedinfo.exclude2 & 0x400);
  SET_CHECK(0x56d, g_qeglobals.d_savedinfo.exclude2 & 0x4);
  SET_CHECK(0x56b, g_qeglobals.d_savedinfo.exclude2 & 0x20);
  SET_CHECK(0x566, g_qeglobals.d_savedinfo.exclude2 & 0x40);
  SET_CHECK(0x588, g_qeglobals.d_savedinfo.exclude2 & 0x80);
  SET_CHECK(0x5f3, g_qeglobals.d_savedinfo.exclude2 & 0x100);
}

void CFilterSettings::OnShowWindow(BOOL bShow, UINT nStatus)
{
  char buffer[1024];
  CDialog::OnShowWindow(bShow, nStatus);
  if (bShow == 1)
  {
    FilterSettings_UpdateChecks(this);
    GetDlgItem(0x470)->SetWindowText("");
    CListBox *list = (CListBox *)GetDlgItem(0x511);
    while (list->DeleteString(0) > 0)
      ;
    const char *src = g_strFilter;
    char *dst = buffer;
    while ((*dst++ = *src++))
      ;
    if (g_strFilter.GetLength() > 0)
    {
      char *token = strtok(buffer, ",;");
      if (token)
      {
        while (*token == ' ')
          token++;
        do
        {
          list->AddString(token);
          token = strtok(NULL, ",;");
        } while (token);
      }
    }
  }
}

BOOL CFilterSettings::OnInitDialog()
{
  CDialog::OnInitDialog();
  GetDlgItem(0x578)->SetWindowText("Lights");
  GetDlgItem(0x56e)->SetWindowText("Entities");
  GetDlgItem(0x577)->SetWindowText("Connections");
  GetDlgItem(0x585)->SetWindowText("Path Nodes");
  GetDlgItem(0x57c)->SetWindowText("Water");
  GetDlgItem(0x587)->SetWindowText("World");
  GetDlgItem(0x568)->SetWindowText("Clip");
  GetDlgItem(0x579)->SetWindowText("Detail");
  GetDlgItem(0x56a)->SetWindowText("Structural");
  GetDlgItem(0x57e)->SetWindowText("Translucent");
  GetDlgItem(0x57f)->SetWindowText("Portals");
  GetDlgItem(0x567)->SetWindowText("Curves");
  GetDlgItem(0x586)->SetWindowText("Terrain");
  GetDlgItem(0x574)->SetWindowText("Hint/Skip");
  GetDlgItem(0x573)->SetWindowText("Caulk");
  GetDlgItem(0x56b)->SetWindowText("Names");
  GetDlgItem(0x566)->SetWindowText("Blocks");
  GetDlgItem(0x588)->SetWindowText("Coordinates");
  GetDlgItem(0x565)->SetWindowText("Angles");
  GetDlgItem(0x5cf)->SetWindowText("Triggers");
  GetDlgItem(0x5d0)->SetWindowText("Ammo/Items");
  GetDlgItem(0x56f)->SetWindowText("AI/Spawners");
  GetDlgItem(0x584)->SetWindowText("Info");
  GetDlgItem(0x570)->SetWindowText("Static Models");
  GetDlgItem(0x576)->SetWindowText("Weapons");
  GetDlgItem(0x571)->SetWindowText("Funcs");
  GetDlgItem(0x575)->SetWindowText("Weapon Clip");
  GetDlgItem(0x57d)->SetWindowText("Non-Colliding");
  GetDlgItem(0x57b)->SetWindowText("Sky");
  GetDlgItem(0x56c)->SetWindowText("Misc");
  GetDlgItem(0x580)->SetWindowText("Decals");
  GetDlgItem(0x56d)->SetWindowText("Action Nodes");
  GetDlgItem(0x572)->SetWindowText("Entity Models");
  GetDlgItem(0x5f3)->SetWindowText("Goal Volumes");
  GetDlgItem(0x581)->SetWindowText("Mantle");
  GetDlgItem(0x603)->SetWindowText("BCS");
  GetDlgItem(0x605)->SetWindowText("Escort");
  GetDlgItem(0x60b)->SetWindowText("Kill");
  GetDlgItem(0x658)->SetWindowText("Spawner");
  GetDlgItem(0x608)->SetWindowText("Stop Spawner");
  GetDlgItem(0x659)->SetWindowText("Friendly Chain");
  GetDlgItem(0x657)->SetWindowText("Ambient");
  GetDlgItem(0x582)->SetWindowText("NonDecals");
  return TRUE;
}

#define CHECK(id, field, mask) \
  if (!((CButton *)GetDlgItem(id))->GetCheck()) \
    g_qeglobals.field |= (mask); \
  else \
    g_qeglobals.field &= ~(mask)
void CFilterSettings::OnOK()
{
  CString text;
  CListBox *list = (CListBox *)GetDlgItem(0x511);
  int count = list->GetCount();
  g_strFilter.Empty();
  for (int i = 0; i < count; i++)
  {
    list->GetText(i, text);
    g_strFilter += text;
    g_strFilter += ",";
  }
  CHECK(0x573, d_savedinfo.exclude, 0x2000);
  CHECK(0x56e, d_savedinfo.exclude, 2);
  CHECK(0x577, d_savedinfo.exclude, 4);
  CHECK(0x575, d_savedinfo.exclude, 0x2000000);
  CHECK(0x57b, d_savedinfo.exclude, 0x8000000);
  CHECK(0x581, d_savedinfo.exclude, 0x80000000);
  CHECK(0x603, d_savedinfo.exclude, 0x200);
  CHECK(0x605, d_savedinfo.exclude, 0x800);
  CHECK(0x60b, d_savedinfo.exclude, 0x1000);
  CHECK(0x658, d_savedinfo.exclude, 0x2000);
  CHECK(0x608, d_savedinfo.exclude, 0x4000);
  CHECK(0x659, d_savedinfo.exclude, 0x8000);
  CHECK(0x657, d_savedinfo.exclude, 0x10000);
  CHECK(0x578, d_savedinfo.exclude, 1);
  CHECK(0x57c, d_savedinfo.exclude, 8);
  CHECK(0x568, d_savedinfo.exclude, 0x20);
  CHECK(0x587, d_savedinfo.exclude, 0x10);
  CHECK(0x579, d_savedinfo.exclude, 0x40);
  CHECK(0x56a, d_savedinfo.exclude, 0x20000000);
  CHECK(0x57e, d_savedinfo.exclude, 0x10000000);
  CHECK(0x574, d_savedinfo.exclude, 0x1000);
  CHECK(0x567, d_savedinfo.exclude, 0x80);
  CHECK(0x586, d_savedinfo.exclude, 0x8000);
  CHECK(0x565, d_savedinfo.exclude, 0x4000);
  CHECK(0x5cf, d_savedinfo.exclude, 0x800000);
  CHECK(0x5d0, d_savedinfo.exclude, 0x10000);
  CHECK(0x56f, d_savedinfo.exclude, 0x20000);
  CHECK(0x584, d_savedinfo.exclude, 0x40000);
  CHECK(0x570, d_savedinfo.exclude, 0x80000);
  CHECK(0x576, d_savedinfo.exclude, 0x100000);
  CHECK(0x571, d_savedinfo.exclude, 0x200000);
  CHECK(0x56c, d_savedinfo.exclude, 0x1000000);
  CHECK(0x572, d_savedinfo.exclude, 0x40000000);
  CHECK(0x585, d_savedinfo.exclude2, 1);
  CHECK(0x57d, d_savedinfo.exclude2, 0x10);
  CHECK(0x57f, d_savedinfo.exclude2, 2);
  CHECK(0x580, d_savedinfo.exclude2, 8);
  CHECK(0x582, d_savedinfo.exclude2, 0x400);
  CHECK(0x56d, d_savedinfo.exclude2, 4);
  CHECK(0x56b, d_savedinfo.exclude2, 0x20);
  CHECK(0x566, d_savedinfo.exclude2, 0x40);
  CHECK(0x588, d_savedinfo.exclude2, 0x80);
  CHECK(0x5f3, d_savedinfo.exclude2, 0x100);
  g_nUpdateBits |= 0xb;
}

void CFilterSettings::OnCancel() {}

void CFilterSettings::OnAddDelete()
{
  CString text;
  CListBox *list = (CListBox *)GetDlgItem(0x511);
  if (!list)
    return;
  CEdit *edit = (CEdit *)GetDlgItem(0x470);
  if (edit)
  {
    edit->GetWindowText(text);
    if (text.GetLength() < 1)
      return;
    int found = list->FindStringExact(-1, text);
    if (found != -1)
    {
      list->DeleteString(found);
      list->SetCurSel(-1);
      edit->SetWindowText("");
    }
    else
    {
      int added = list->AddString(text);
      if (added >= 0)
        list->SetCurSel(added);
      edit->SetSel(0, -1);
    }
  }
}

void CFilterSettings::OnSetfocusText()
{
  SetDefID(0x564);
}

BOOL CFilterSettings::OnCommand(WPARAM wParam, LPARAM lParam)
{
  char buffer[256];
  if (HIWORD(wParam) == 1 && LOWORD(wParam) == 0x511)
  {
    CListBox *list = (CListBox *)GetDlgItem(0x511);
    CEdit *edit = (CEdit *)GetDlgItem(0x470);
    if (list && edit)
    {
      list->GetText(list->GetCurSel(), buffer);
      edit->SetWindowText(buffer);
      edit->SetSel(0, -1);
    }
  }
  return CDialog::OnCommand(wParam, lParam);
}
extern "C" void FilterSettings_Stub1() {} // original name unknown
extern "C" void FilterSettings_Stub2() {}

void CFilterSettings::OnCheckWorld()
{
#line 406
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterWorld();
}

void CFilterSettings::OnCheckCurves() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterCurves();
}

void CFilterSettings::OnCheckTerrain() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterTerrain();
}

void CFilterSettings::OnCheckSkies() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterSky();
}

void CFilterSettings::OnCheckWater() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterWater();
}

void CFilterSettings::OnCheckTrigger() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterTriggers();
}

void CFilterSettings::OnCheckStructural() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterStructural();
}

void CFilterSettings::OnCheckDetail() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterDetail();
}

void CFilterSettings::OnCheckWeaponClip() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterWeaponClip();
}

void CFilterSettings::OnCheckNonColliding() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterNonColliding();
}

void CFilterSettings::OnCheckTranslucent() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterTranslucent();
}

void CFilterSettings::OnCheckCaulk() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterCaulk();
}

void CFilterSettings::OnCheckClip() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterClip();
}

void CFilterSettings::OnCheckHint() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterHintSkip();
}

void CFilterSettings::OnCheckPortal() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterPortals();
}

void CFilterSettings::OnCheckDecals() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterDecals();
}

void CFilterSettings::OnCheckNonDecals() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterNonDecals();
}

void CFilterSettings::OnCheckEnt() // original name unknown
{
#line 509
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterEntities();
}

void CFilterSettings::OnCheckLights() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterLights();
}

void CFilterSettings::OnCheckEntityModels() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterEntityModels();
}

void CFilterSettings::OnCheckStaticModels() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterStaticModels();
}

void CFilterSettings::OnCheckAI() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterAI();
}

void CFilterSettings::OnCheckPathNodes() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterPathNodes();
}

void CFilterSettings::OnCheckActionNodes() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterActionNodes();
}

void CFilterSettings::OnCheckMisc() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterMisc();
}

void CFilterSettings::OnCheckFuncs() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterFuncs();
}

void CFilterSettings::OnCheckInfo() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterInfo();
}

void CFilterSettings::OnCheckWeapons() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterWeapons();
}

void CFilterSettings::OnCheckItems() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterAmmoItems();
}

void CFilterSettings::OnCheckNames() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterNames();
}

void CFilterSettings::OnCheckAngles() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterAngles();
}

void CFilterSettings::OnCheckConnections() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterConnections();
}

void CFilterSettings::OnCheckBlocks() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterBlocks();
}

void CFilterSettings::OnCheckCoordinates() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterCoordinates();
}

void CFilterSettings::OnCheckGoalVolume() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterGoalVolumes();
}

void CFilterSettings::OnCheckMantle() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterMantle();
}

void CFilterSettings::OnCheckBCS() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterBCSTriggers();
}

void CFilterSettings::OnCheckEscort() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterEscort();
}

void CFilterSettings::OnCheckKill() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterKill();
}

void CFilterSettings::OnCheckSpawner() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterSpawner();
}

void CFilterSettings::OnCheckStopSpawn() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterStopSpawn();
}

void CFilterSettings::OnCheckFriendly() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterFriendly();
}

void CFilterSettings::OnCheckAmbient() // original name unknown
{
    assert(AfxGetApp()->m_pMainWnd);
    ((CMainFrame *)AfxGetApp()->m_pMainWnd)->OnFilterAmbient();
}

