#include "stdafx.h"
#include <stdlib.h>
#include "PrefsDlg.h"
#include "../src/universal/assertive.h"








#include "VehicleDlg.h"

typedef char CVehicleDlgSize[(sizeof(CVehicleDlg) == 0x250) ? 1 : -1];

IMPLEMENT_DYNAMIC(CVehicleDlg, CDialog)

CVehicleDlg::CVehicleDlg(CWnd *pParent)
    : CDialog(IDD, pParent)
{
}

CVehicleDlg::~CVehicleDlg()
{
}
void CVehicleDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, 1597, m_editHealth);
    DDX_Control(pDX, 1617, m_editSpeed);
    DDX_Control(pDX, 1622, m_editLookahead);
    DDX_Control(pDX, 1603, m_editAccuracy);
    DDX_Control(pDX, 1600, m_slider);
    DDX_Control(pDX, 1611, m_combo);
}

BEGIN_MESSAGE_MAP(CVehicleDlg, CDialog)
    ON_COMMAND(1540, OnSpawnVehicle)
    ON_COMMAND(1542, OnMoveVehicle)
    ON_COMMAND(1543, OnDeleteVehicle)
    ON_COMMAND(1545, OnRideOnInVehicle)
    ON_COMMAND(1546, OnWalkWithVehicle)
    ON_COMMAND(1552, OnVehicleAttackGroup)
    ON_COMMAND(1553, OnVehicleFocusFire)
    ON_COMMAND(1554, OnMakeVehicleDetour)
    ON_COMMAND(1555, OnMakeVehicleGate)
    ON_COMMAND(1556, OnEnableDeathroll)
    ON_COMMAND(1558, OnDisableDeathroll)
    ON_COMMAND(1548, OnSetTeamAllies)
    ON_COMMAND(1549, OnSetTeamAxis)
    ON_COMMAND(1551, OnEnableMachineGuns)
    ON_COMMAND(1550, OnDisableMachineGuns)
    ON_COMMAND(1586, OnEnableMainTurret)
    ON_COMMAND(1587, OnDisableMainTurret)
    ON_COMMAND(1589, OnEnableBadplaces)
    ON_COMMAND(1590, OnDisableBadplaces)
    ON_COMMAND(1592, OnEnableAvoidVehicles)
    ON_COMMAND(1593, OnDisableAvoidVehicles)
    ON_COMMAND(1561, OnHelpSpawnVehicle)
    ON_COMMAND(1563, OnHelpMoveVehicle)
    ON_COMMAND(1565, OnHelpDeleteVehicle)
    ON_COMMAND(1567, OnHelpRideVehicle)
    ON_COMMAND(1569, OnHelpWalkWithVehicle)
    ON_COMMAND(1571, OnHelpAttackGroup)
    ON_COMMAND(1572, OnHelpFocusFire)
    ON_COMMAND(1574, OnHelpDetour)
    ON_COMMAND(1577, OnHelpGate)
    ON_COMMAND(1584, OnHelpDeathroll)
    ON_COMMAND(1582, OnHelpTeam)
    ON_COMMAND(1579, OnHelpMachineGuns)
    ON_COMMAND(1588, OnHelpMainTurret)
    ON_COMMAND(1591, OnHelpBadplaces)
    ON_COMMAND(1594, OnHelpAvoidVehicles)
    ON_COMMAND(1596, OnSetHealth)
    ON_COMMAND(1598, OnResetHealth)
    ON_COMMAND(1599, OnHelpHealth)
    ON_COMMAND(1602, OnSetAccuracy)
    ON_NOTIFY(NM_CUSTOMDRAW, 1600, OnCustomdrawAccuracy)
    ON_EN_CHANGE(1603, OnChangeAccuracy)
    ON_COMMAND(1604, OnResetAccuracy)
    ON_COMMAND(1601, OnHelpAccuracy)
    ON_COMMAND(1605, OnVehicleAttackOrigins)
    ON_COMMAND(1608, OnHelpAttackOrigins)
    ON_COMMAND(1609, OnEnableTurretAttackAI)
    ON_COMMAND(1607, OnDisableTurretAttackAI)
    ON_COMMAND(1610, OnHelpTurretAttackAI)
    ON_COMMAND(1612, OnSetCrashType)
    ON_COMMAND(1613, OnRemoveCrashPath)
    ON_COMMAND(1614, OnHelpCrashPath)
    ON_COMMAND(1615, OnSetSpeed)
    ON_COMMAND(1616, OnDeleteSpeedKey)
    ON_COMMAND(1620, OnDeleteLookaheadKey)
    ON_COMMAND(1619, OnSetLookahead)
    ON_COMMAND(1618, OnHelpSpeed)
    ON_COMMAND(1621, OnHelpLookahead)
END_MESSAGE_MAP()

BOOL CVehicleDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_slider.SetRange(0, 100);
    m_slider.SetPos(44);
    m_combo.SetCurSel(0);
    return TRUE;
}

void VehicleDlg_Close() // original name unknown
{
    HWND hWnd = GetActiveWindow();
    EndDialog(hWnd, 1);
    SetFocus(g_qeglobals.d_hwndCamera);
}

void VehicleDlg_SetScriptGroupKey(const char *group)
{
    g_PrefsDlg.m_strScriptGroup = group;
    ScriptGroup_AssignNextNumber();
    HWND hWnd = GetActiveWindow();
    EndDialog(hWnd, 1);
    SetFocus(g_qeglobals.d_hwndCamera);
    g_nUpdateBits = -1;
}

void VehicleDlg_SetPair(const char *key, const char *value)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->owner && b->owner != world_entity)
        {
#line 133
            assert(b->owner->def == b->def->owner);
            SetKeyValue(b->owner->def, key, value);
        }
    }
    HWND hWnd = GetActiveWindow();
    EndDialog(hWnd, 1);
    SetFocus(g_qeglobals.d_hwndCamera);
    g_nUpdateBits = -1;
}

void VehicleDlg_RemovePair(const char *key)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->owner && b->owner != world_entity)
        {
#line 151
            assert(b->owner->def == b->def->owner);
            entity_t *e = b->owner->def;
            DeleteKey(e, key);


        }
    }
    HWND hWnd = GetActiveWindow();
    EndDialog(hWnd, 1);
    SetFocus(g_qeglobals.d_hwndCamera);
    g_nUpdateBits = -1;
}

void VehicleDlg_ShowHelp(const char *text) // original name unknown
{
    HWND hWnd = GetActiveWindow();
    MessageBox(hWnd, text, "Help", MB_ICONASTERISK);
}

#define ShowHelp VehicleDlg_ShowHelp

void CVehicleDlg::OnSpawnVehicle() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehiclespawngroup");
}

void CVehicleDlg::OnMoveVehicle() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehiclestartmove");
}

void CVehicleDlg::OnDeleteVehicle() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehiclegroupdelete");
}

void CVehicleDlg::OnRideOnInVehicle() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehicleride");
}

void CVehicleDlg::OnWalkWithVehicle() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehiclewalk");
}

void CVehicleDlg::OnVehicleAttackGroup() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehicleattackgroup");
}

void CVehicleDlg::OnVehicleFocusFire() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehiclefocusfiregroup");
}

void CVehicleDlg::OnMakeVehicleDetour() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_vehicledetour");
}

void CVehicleDlg::OnMakeVehicleGate() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_gatetrigger");
}

void CVehicleDlg::OnEnableDeathroll() // original name unknown
{
    VehicleDlg_SetPair("script_deathroll", "1");
}

void CVehicleDlg::OnDisableDeathroll() // original name unknown
{
    VehicleDlg_SetPair("script_deathroll", "0");
}

void CVehicleDlg::OnSetTeamAllies() // original name unknown
{
    VehicleDlg_SetPair("script_team", "allies");
}

void CVehicleDlg::OnSetTeamAxis() // original name unknown
{
    VehicleDlg_SetPair("script_team", "axis");
}

void CVehicleDlg::OnEnableMachineGuns() // original name unknown
{
    VehicleDlg_SetPair("script_turretmg", "1");
}

void CVehicleDlg::OnDisableMachineGuns() // original name unknown
{
    VehicleDlg_SetPair("script_turretmg", "0");
}

void CVehicleDlg::OnEnableMainTurret() // original name unknown
{
    VehicleDlg_SetPair("script_turret", "1");
}

void CVehicleDlg::OnDisableMainTurret() // original name unknown
{
    VehicleDlg_SetPair("script_turret", "0");
}

void CVehicleDlg::OnEnableBadplaces() // original name unknown
{
    VehicleDlg_SetPair("script_badplace", "1");
}

void CVehicleDlg::OnDisableBadplaces() // original name unknown
{
    VehicleDlg_SetPair("script_badplace", "0");
}

void CVehicleDlg::OnEnableAvoidVehicles() // original name unknown
{
    VehicleDlg_SetPair("script_avoidvehicles", "1");
}

void CVehicleDlg::OnDisableAvoidVehicles() // original name unknown
{
    VehicleDlg_SetPair("script_avoidvehicles", "0");
}

void CVehicleDlg::OnHelpSpawnVehicle() // original name unknown
{
    ShowHelp("Must have trigger(s) and vehicle(s) selected.\n\nWhen one of the grouped triggers is triggered all of the grouped vehicles will spawn and attach to their targeted path nodes.");
}

void CVehicleDlg::OnHelpMoveVehicle() // original name unknown
{
    ShowHelp("Must have trigger(s) and vehicle(s) selected.\n\nWhen one of the grouped triggers is triggered all of the grouped vehicles will start moving along their vehicle paths (vehicle must be spawned first)");
}

void CVehicleDlg::OnHelpDeleteVehicle() // original name unknown
{
    ShowHelp("Must have trigger(s) and vehicle(s) selected\n\nWhen one of the grouped triggers is triggered all of the grouped vehicles will be deleted (works well to get rid of a vehicle that will never be seen by the player again)");
}

void CVehicleDlg::OnHelpRideVehicle() // original name unknown
{
    ShowHelp("Must have spawner(s) and 1 vehicle selected\n\nThe grouped AI will ride on/in the grouped vehicle. The spawners automatically spawn when the vehicle is spawned");
}

void CVehicleDlg::OnHelpWalkWithVehicle() // original name unknown
{
    ShowHelp("Must have spawner(s) and 1 vehicle selected\n\nThe grouped AI will walk beside the grouped vehicle. The spawners automatically spawn when the vehicle is spawned");
}

void CVehicleDlg::OnHelpAttackGroup() // original name unknown
{
    ShowHelp("Must have am vehicle node and vehicle(s) selected\n\nWhen a vehicle gets to the selected vehicle node it will begin to attack all of the grouped vehicles on the opposing team. These grouped vehicles will automatically return fire");
}

void CVehicleDlg::OnHelpFocusFire() // original name unknown
{
    ShowHelp("Must have a vehicle node and vehicle(s) selected\n\nWorks opposite of attack groups. When a vehicle gets to the selected vehicle node all grouped enemy vehicles will begin attacking the triggering vehicle");
}

void CVehicleDlg::OnHelpDetour() // original name unknown
{
    ShowHelp("Must have 2 vehicle nodes from seperate paths selected\n\nWhen a vehicle gets to a detour node it will drive to the other grouped detour node. Use this to make a vehicle at the end of it's path merge into another path. Can also be used to make one path split off into a fork");
}

void CVehicleDlg::OnHelpGate() // original name unknown
{
    ShowHelp("Must have trigger(s) and vehicle node(s) selected\n\nVehicles will not be allowed to drive past the selected vehicle nodes until the grouped trigger has been hit. Vehicles stop at the node and wait for the trigger. If the trigger is hit before the vehicle gets to the node then the vehicle will not stop");
}

void CVehicleDlg::OnHelpDeathroll() // original name unknown
{
    ShowHelp("Must have vehicle path node(s) selected\n\nIf deathroll is on, a vehicle that is on a path that has reached this node will continue to drive the path after it dies (and will stop when it hits a deathrolloff node). This is helpful when you never want a vehicle to die blocking another path.");
}

void CVehicleDlg::OnHelpTeam() // original name unknown
{
    ShowHelp("Must have vehicle(s) selected\n\nSpecifies which team a vehicle belongs to so other vehicles know who their enemies are");
}

void CVehicleDlg::OnHelpMachineGuns() // original name unknown
{
    ShowHelp("Must have vehicle(s) selected\n\nTurns on/off the hull mounted machine guns on tanks. Defaults to on.");
}

void CVehicleDlg::OnHelpMainTurret() // original name unknown
{
    ShowHelp("Must have vehicle(s) selected\n\nDefaults to 'enabled', which enables the automated turret behaviors. Disable if you want to manually control a turret");
}

void CVehicleDlg::OnHelpBadplaces() // original name unknown
{
    ShowHelp("Must have vehicle(s) selected\n\nDefaults to 'on', which enables the creation of badplaces around moving vehicles to make AI stay away from them");
}

void CVehicleDlg::OnHelpAvoidVehicles() // original name unknown
{
    ShowHelp("Must have vehicle(s) selected\n\nDefaults to 'enabled', which makes a vehicle avoid running into other vehicles. Setting this to 'disabled' disables vehicle avoidance forever");
}

void CVehicleDlg::OnSetHealth()
{
    CString text;
    m_editHealth.GetWindowText(text);
    if (text.GetLength() > 0)
        VehicleDlg_SetPair("script_startinghealth", text);
    else
    {
        m_editHealth.SetWindowText("");
        VehicleDlg_RemovePair("script_startinghealth");
    }
}

void CVehicleDlg::OnResetHealth() // original name unknown
{
    m_editHealth.SetWindowText("");
    VehicleDlg_RemovePair("script_startinghealth");
}

void CVehicleDlg::OnHelpHealth() // original name unknown
{
    ShowHelp("Must have vehicle(s) selected\n\nSets the health value the selected vehicles will have. Type a value into the box and hit the 'Set Health' button. Vehicles get a health value by default so if you have entered a custom value and wish to return it to default click the 'Reset Default' button.");
}

void CVehicleDlg::OnSetAccuracy()
{
    CString text;
    m_editAccuracy.GetWindowText(text);
    if (text.GetLength() > 0)
    {
        float accuracy = (float)atoi(text) / 100.0f;
        text.Format("%.2f", accuracy);
        VehicleDlg_SetPair("script_accuracy", text);
    }
    else
        OnResetAccuracy();
}

void CVehicleDlg::OnCustomdrawAccuracy(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
    CString pos;
    CString text;
    pos.Format("%i", m_slider.GetPos());
    m_editAccuracy.GetWindowText(text);
    if (pos != text)
        m_editAccuracy.SetWindowText(pos);
    *pResult = 0;
}

void CVehicleDlg::OnChangeAccuracy() // original name unknown
{
    CString text;
    m_editAccuracy.GetWindowText(text);
    m_slider.SetPos(atoi(text));
}

void CVehicleDlg::OnResetAccuracy() // original name unknown
{
    CString text;
    m_slider.SetPos(44);
    text.Format("%i", 44);
    m_editAccuracy.SetWindowText(text);
    VehicleDlg_RemovePair("script_accuracy");
}

void CVehicleDlg::OnHelpAccuracy() // original name unknown
{
    ShowHelp("Must have vehicle node(s), or vehicle(s) selected.\n\nDefines what a vehicles accuracy will be. 0 means it has poor accuracy, and higher numbers mean higher accuracy. If set on a vehicle, the vehicle will start with the set accuracy. This may also be set on vehicle path nodes causing a vehicle at that node to inherit it's accuracy value.");
}

void CVehicleDlg::OnVehicleAttackOrigins() // original name unknown
{
    VehicleDlg_SetScriptGroupKey("script_attackorgs");
}

void CVehicleDlg::OnHelpAttackOrigins() // original name unknown
{
    ShowHelp("Must have vehicle node(s) and script_origin(s) selected\n\nVehicles that get to the selected vehicle paths will fire their turrets at the grouped script_origin. If the grouped script_origin targets other script_origins the vehicle will fire at them in the order they are linked. If a trigger_radius targets the grouped script_origin the vehicle will fire at enemy AI within the radius of the trigger.");
}

void CVehicleDlg::OnEnableTurretAttackAI() // original name unknown
{
    VehicleDlg_SetPair("script_attackai", "1");
}

void CVehicleDlg::OnDisableTurretAttackAI() // original name unknown
{
    VehicleDlg_SetPair("script_attackai", "0");
}

void CVehicleDlg::OnHelpTurretAttackAI() // original name unknown
{
    ShowHelp("Must have vehicle node(s), or vehicle(s) selected\n\nEnables or disables the vehicles ablility to seek out and shoot at enemy AI with it's main turret. It can be toggled on/off with vehicle nodes or set on the vehicle itself.");
}

void CVehicleDlg::OnSetCrashType()
{
    int sel = m_combo.GetCurSel();
    if (sel == 0)
        VehicleDlg_SetPair("script_crashtype", "default");
    else if (sel == 1)
        VehicleDlg_SetPair("script_crashtype", "plane");
    else if (sel == 2)
        VehicleDlg_SetPair("script_crashtype", "forced");
}

void CVehicleDlg::OnRemoveCrashPath() // original name unknown
{
    VehicleDlg_RemovePair("script_crashtype");
}

void CVehicleDlg::OnHelpCrashPath() // original name unknown
{
    ShowHelp("Must have vehicle node(s) selected\n\nNode must first be grouped with another node using 'vehicle detour'. Then set this value on the first node of the crash path.\n\nWhen a vehicle is killed it will find the next available crash path that it hasn't passed and take that path when it gets there.\n\ndefault: once a vehicle has used this crash path other vehicles wont be able to use it (should use this most of the time)\n\nplane: multiple vehicles can take this crash path (causing vehicles to pile up at the end of the path). This is usually only helpful for planes that pileup off the screen or get deleted at the end of their paths.\n\nforced: all vehicles (including a vehicle that is still alive) will take this crash path. Only one vehicle will use the path.");
}

void CVehicleDlg::OnSetSpeed()
{
    CString text;
    m_editSpeed.GetWindowText(text);
    if (text.GetLength() > 0)
        VehicleDlg_SetPair("speed", text);
    else
    {
        m_editSpeed.SetWindowText("");
        VehicleDlg_RemovePair("speed");
    }
}

void CVehicleDlg::OnDeleteSpeedKey() // original name unknown
{
    m_editSpeed.SetWindowText("");
    VehicleDlg_RemovePair("speed");
}

void CVehicleDlg::OnHelpSpeed() // original name unknown
{
    ShowHelp("Must have vehicle node(s) selected\n\nSpeed a vehicle will drive when it's at this node. Setting a speed on one node, and another speed on another node will make the vehicle smoothly accelerate to the next keyed speed.");
}

void CVehicleDlg::OnSetLookahead()
{
    CString text;
    m_editLookahead.GetWindowText(text);
    if (text.GetLength() > 0)
        VehicleDlg_SetPair("lookahead", text);
    else
    {
        m_editLookahead.SetWindowText("");
        VehicleDlg_RemovePair("lookahead");
    }
}

void CVehicleDlg::OnDeleteLookaheadKey() // original name unknown
{
    m_editLookahead.SetWindowText("");
    VehicleDlg_RemovePair("lookahead");
}

void CVehicleDlg::OnHelpLookahead() // original name unknown
{
    ShowHelp("Must have vehicle node(s) selected\n\nDistance the vehicle path will lookahead to calculate the spline. Use this value to tune a vehicles spline path shape.");
}

