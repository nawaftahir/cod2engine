#include "stdafx.h"
#include "PrefsDlg.h"
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"



bool g_bDoCone = false; bool g_bDoSphere = false;
BOOL CALLBACK ProjectDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char value[1024];
    switch (uMsg)
    {
    case WM_INITDIALOG:
        SetDlgItemText(hwndDlg, 0x4f1, ValueForKey(g_qeglobals.d_project_entity->epairs, "basepath"));
        SetDlgItemText(hwndDlg, 0x4fa, ValueForKey(g_qeglobals.d_project_entity->epairs, "mapspath"));
        SetDlgItemText(hwndDlg, 0x4e5, ValueForKey(g_qeglobals.d_project_entity->epairs, "entitypath"));
        SetDlgItemText(hwndDlg, 0x4ec, ValueForKey(g_qeglobals.d_project_entity->epairs, "game"));
        SetDlgItemText(hwndDlg, 0x4f9, ValueForKey(g_qeglobals.d_project_entity->epairs, "basegame"));
        return TRUE;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetDlgItemText(hwndDlg, 0x4f1, value, 1024);
            SetKeyValue(g_qeglobals.d_project_entity, "basepath", value);
            GetDlgItemText(hwndDlg, 0x4fa, value, 1024);
            SetKeyValue(g_qeglobals.d_project_entity, "mapspath", value);
            GetDlgItemText(hwndDlg, 0x4e5, value, 1024);
            SetKeyValue(g_qeglobals.d_project_entity, "entitypath", value);
            GetDlgItemText(hwndDlg, 0x4ec, value, 1024);
            SetKeyValue(g_qeglobals.d_project_entity, "game", value);
            GetDlgItemText(hwndDlg, 0x4f9, value, 1024);
            SetKeyValue(g_qeglobals.d_project_entity, "basegame", value);
            EndDialog(hwndDlg, 1);
            QE_SaveProject(g_strProject);
            return TRUE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
    }
    return FALSE;
}
void DoProjectSettings(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)153, g_qeglobals.d_hwndMain, ProjectDlgProc);
}





#line 71
static void SelectBrush(int entitynum, int brushnum)
{
    assert(entityInsts.next == world_entity);
    entityInst_t *selectedEntityInst;
    for (selectedEntityInst = entityInsts.next; ; selectedEntityInst = selectedEntityInst->next)
    {
        if (selectedEntityInst == &entityInsts)
        {
            Sys_Printf("Couldn't select brush by number: no such entity.\n");
            Sys_Status("No such entity.", 0);
            return;
        }
        if (!entitynum)
            break;
        entitynum--;
    }
    brushdef_t *bdef;
    for (bdef = selectedEntityInst->def->brushes.onext; ; bdef = bdef->onext)
    {
        if (bdef == &selectedEntityInst->def->brushes)
        {
            Sys_Printf("Couldn't select brush by number: no such brush in entity.\n");
            Sys_Status("No such brush.", 0);
            return;
        }
        if (!brushnum)
            break;
        brushnum--;
    }














    brush_t *selectedBrushInst = selectedEntityInst->brushes.ownerNext;
    while (1)
    {
        assert(selectedBrushInst != &(selectedEntityInst->brushes));
        if (selectedBrushInst->def == bdef)
            break;
        selectedBrushInst = selectedBrushInst->ownerNext;
    }
    Select_Brush(selectedBrushInst, false, true, false);
    g_nUpdateBits = -1;
    if (g_pParentWnd->GetXYWnd())
        Vec3Avg(bdef->mins, bdef->maxs, g_pParentWnd->GetXYWnd()->m_vOrigin);
    Sys_Status("Selected.", 0);
}


















static void GetSelectionIndex(int *ent, int *brush)
{
    *ent = 0; *brush = 0;
    brush_t *selectedBrushInst = selected_brushes.next;
    if (selectedBrushInst == &selected_brushes)
        return;


    assert(entityInsts.next == world_entity);


    entityInst_t *iterEntityInst = entityInsts.next;
    for (; ; iterEntityInst = iterEntityInst->next)
    {
        assert(iterEntityInst != &entityInsts);
        if (iterEntityInst == selectedBrushInst->owner)
            break;
        (*ent)++;
    }

    brushdef_t *iterBrushDef = selectedBrushInst->owner->def->brushes.onext;







    for (; ; iterBrushDef = iterBrushDef->onext)
    {
        assert(iterBrushDef != &(selectedBrushInst->owner->def->brushes));
        if (iterBrushDef == selectedBrushInst->def)
            break;
        (*brush)++;
    }
}

BOOL CALLBACK FindBrushDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char entstr[256];
    char brushstr[256];
    int ent, brush;

    switch (uMsg)
    {
    case WM_INITDIALOG:
        GetSelectionIndex(&ent, &brush);
        sprintf(entstr, "%i", ent);
        sprintf(brushstr, "%i", brush);
        SetWindowText(GetDlgItem(hwndDlg, 0x4cf), entstr);
        SetWindowText(GetDlgItem(hwndDlg, 0x4c9), brushstr);
        SetFocus(GetDlgItem(hwndDlg, 0x4cf));
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetWindowText(GetDlgItem(hwndDlg, 0x4cf), entstr, 255);
            GetWindowText(GetDlgItem(hwndDlg, 0x4c9), brushstr, 255);
            SelectBrush(atoi(entstr), atoi(brushstr));
            EndDialog(hwndDlg, 1);
            return TRUE;

        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
    }
    return FALSE;
}

void DoFind(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)110, g_qeglobals.d_hwndMain, FindBrushDlgProc);
}


BOOL CALLBACK GotoPositionDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char sz[128];
    CString str;

    switch (uMsg)
    {
    case WM_INITDIALOG:
        SetFocus(GetDlgItem(hwndDlg, 0x589));
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetWindowText(GetDlgItem(hwndDlg, 0x589), sz, 128);
            str = sz;
            if (str.GetLength() > 0)
            {
                float x, y, z;
                g_pParentWnd->GetCamera()->Camera().origin[0] = 0.0f;
                g_pParentWnd->GetCamera()->Camera().origin[1] = 0.0f;
                g_pParentWnd->GetCamera()->Camera().origin[2] = 0.0f;
                if (sscanf(str, "%f, %f, %f", &x, &y, &z) == 3)
                {
                    g_pParentWnd->GetCamera()->Camera().origin[0] = x;
                    g_pParentWnd->GetCamera()->Camera().origin[1] = y;
                    g_pParentWnd->GetCamera()->Camera().origin[2] = z;
                }
                if (sscanf(str, "(%f, %f, %f)", &x, &y, &z) == 3)
                {
                    g_pParentWnd->GetCamera()->Camera().origin[0] = x;
                    g_pParentWnd->GetCamera()->Camera().origin[1] = y;
                    g_pParentWnd->GetCamera()->Camera().origin[2] = z;
                }
                if (sscanf(str, "%f %f %f", &x, &y, &z) == 3)
                {
                    g_pParentWnd->GetCamera()->Camera().origin[0] = x;
                    g_pParentWnd->GetCamera()->Camera().origin[1] = y;
                    g_pParentWnd->GetCamera()->Camera().origin[2] = z;
                }
                if (sscanf(str, "(%f %f %f)", &x, &y, &z) == 3)
                {
                    g_pParentWnd->GetCamera()->Camera().origin[0] = x;
                    g_pParentWnd->GetCamera()->Camera().origin[1] = y;
                    g_pParentWnd->GetCamera()->Camera().origin[2] = z;
                }
                g_pParentWnd->GetXYWnd()->PositionView();
            }
            Sys_UpdateWindows(5);
            EndDialog(hwndDlg, 1);
            return TRUE;

        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
    }
    return FALSE;
}

/* CoD2-specific Go to position dialog (184), target callback 0x00476110. */
void DoGotoPosition(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)184, g_qeglobals.d_hwndMain, GotoPositionDlgProc);
}


#define ROTATE_AXIS_INLINE(axisVal, degVal) \
    { \
        vec3_t mid; float matrix[3][3]; float s, c; \
        Select_GetMid(mid); float deg = -(degVal); SinCosDegrees(deg, &s, &c); AxisClear(matrix); \
        if ((axisVal) == 0) { matrix[1][1] = c; matrix[1][2] = -s; matrix[2][1] = s; matrix[2][2] = c; } \
        else if ((axisVal) == 1) { matrix[0][0] = c; matrix[0][2] = s; matrix[2][0] = -s; matrix[2][2] = c; } \
        else { matrix[0][0] = c; matrix[0][1] = -s; matrix[1][0] = s; matrix[1][1] = c; } \
        Select_ApplyMatrix_SelectedBrushes(mid, matrix[0], 1, (axisVal), deg, false); \
        g_nUpdateBits = -1; \
    }

BOOL CALLBACK RotateDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char str[256];
    float v;

    switch (uMsg)
    {
    case WM_INITDIALOG:
        SetFocus(GetDlgItem(hwndDlg, 0x4cf));
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetWindowText(GetDlgItem(hwndDlg, 0x4d4), str, 255);
            v = (float)atof(str);
            if (v)
                ROTATE_AXIS_INLINE(0, v);

            GetWindowText(GetDlgItem(hwndDlg, 0x478), str, 255);
            v = (float)atof(str);
            if (v)
                ROTATE_AXIS_INLINE(1, v);

            GetWindowText(GetDlgItem(hwndDlg, 0x473), str, 255);
            v = (float)atof(str);
            if (v)
                ROTATE_AXIS_INLINE(2, v);

            EndDialog(hwndDlg, 1);
            return TRUE;

        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return TRUE;
        }
    }
    return FALSE;
}

void DoRotate(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)112, g_qeglobals.d_hwndMain, RotateDlgProc);
}

BOOL CALLBACK SidesDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char sz[256];

    switch (uMsg)
    {
    case WM_INITDIALOG:
        SetFocus(GetDlgItem(hwndDlg, 1233));
        return FALSE;
    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetWindowText(GetDlgItem(hwndDlg, 1233), sz, 255);
            if (g_bDoCone)
                Brush_MakeSidedCone(atoi(sz));
            else if (g_bDoSphere)
                Brush_MakeSidedSphere(atoi(sz));
            else
                Brush_MakeSided(atoi(sz));
            EndDialog(hwndDlg, 1);
            return FALSE;
        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return FALSE;
        }
    }
    return FALSE;
}

void DoSides(bool bCone, bool bSphere, bool bTorus)
{
    g_bDoCone = bCone;
    g_bDoSphere = bSphere;
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)113, g_qeglobals.d_hwndMain, SidesDlgProc);
}

BOOL CALLBACK ScriptGroupDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char sz[256];
    CString str;

    switch (uMsg)
    {
    case WM_INITDIALOG:
    {
        HWND h = GetDlgItem(hwndDlg, 0x5a1);
        SetDlgItemText(hwndDlg, 0x5a1, g_PrefsDlg.m_strScriptGroup);
        SetFocus(h);
        return FALSE;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetWindowText(GetDlgItem(hwndDlg, 0x5a1), sz, 255);
            str = sz;
            if (str.GetLength() > 0)
            {
                g_PrefsDlg.m_strScriptGroup = sz;
                g_PrefsDlg.SavePrefs();
                ScriptGroup_AssignNextNumber();
                g_nUpdateBits = -1;
            }
            EndDialog(hwndDlg, 1);
            break;

        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            break;

        case 0x5a2:
            g_PrefsDlg.m_strScriptGroup = "script_health";
            goto apply;
        case 0x5a7:
            g_PrefsDlg.m_strScriptGroup = "script_killspawner";
            goto apply;
        case 0x5ab:
            g_PrefsDlg.m_strScriptGroup = "script_moveoverride";
            goto apply;
        case 0x5ac:
            g_PrefsDlg.m_strScriptGroup = "script_emptyspawner";
            goto apply;
        case 0x5ae:
            g_PrefsDlg.m_strScriptGroup = "script_flanker";
            goto apply;
        case 0x5ad:
            g_PrefsDlg.m_strScriptGroup = "script_sharetarget";
            goto apply;
        case 0x5b0:
            g_PrefsDlg.m_strScriptGroup = "script_escape";
            goto apply;
        case 0x5a9:
            g_PrefsDlg.m_strScriptGroup = "script_mg42";
        apply:
            g_PrefsDlg.SavePrefs();
            ScriptGroup_AssignNextNumber();
            g_nUpdateBits = -1;
            EndDialog(hwndDlg, 1);
            break;
        }
    }
    return FALSE;
}

void DoScriptGroup(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)217, g_qeglobals.d_hwndMain, ScriptGroupDlgProc);
}

BOOL CALLBACK MayaExportDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    char sz[256];
    CString str;

    switch (uMsg)
    {
    case WM_INITDIALOG:
    {
        HWND h = GetDlgItem(hwndDlg, 0x5ee);
        GetWindowText(GetDlgItem(hwndDlg, 0x5ee), sz, 255);
        if (g_PrefsDlg.m_strMayaExport.GetLength() == 0)
            SetDlgItemText(hwndDlg, 0x5ee, "radiantImport.mel");
        else
            SetDlgItemText(hwndDlg, 0x5ee, g_PrefsDlg.m_strMayaExport);
        CheckDlgButton(hwndDlg, 0x415, 1);
        CheckDlgButton(hwndDlg, 0x5ef, 0);
        CheckDlgButton(hwndDlg, 0x5f0, 1);
        CheckDlgButton(hwndDlg, 0x5f1, 1);
        SetFocus(h);
        return FALSE;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            GetWindowText(GetDlgItem(hwndDlg, 0x5ee), sz, 255);
            str = sz;
            if (str.GetLength() > 0)
            {
                g_PrefsDlg.m_strMayaExport = sz;
                g_PrefsDlg.SavePrefs();
                bool b1 = IsDlgButtonChecked(hwndDlg, 0x415) != 0;
                bool b2 = IsDlgButtonChecked(hwndDlg, 0x5ef) != 0;
                bool b3 = IsDlgButtonChecked(hwndDlg, 0x3ee) != 0;
                float scale = 1.0f;
                if (IsDlgButtonChecked(hwndDlg, 0x5f1))
                    scale = 2.54f;
                ExportToMaya(b1, b2, scale, b3);
                g_nUpdateBits = -1;
            }
            EndDialog(hwndDlg, 1);
            break;

        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            break;
        }
    }
    return FALSE;
}

/* CoD2 Maya export dialog (224), target callback 0x00476aa0. */
void DoMayaExport(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)224, g_qeglobals.d_hwndMain, MayaExportDlgProc);
}

BOOL CALLBACK AboutDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_INITDIALOG:
        return TRUE;

    case WM_CLOSE:
        EndDialog(hwndDlg, 1);
        return TRUE;

    case WM_COMMAND:
        if (LOWORD(wParam) == IDOK)
            EndDialog(hwndDlg, 1);
        return TRUE;
    }
    return FALSE;
}

void DoAbout(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)114, g_qeglobals.d_hwndMain, AboutDlgProc);
}

// Unnamed dialog callback at retail 0x00476d70; exact ownership pending.
BOOL CALLBACK LayersDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_INITDIALOG:
        return FALSE;

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case IDOK:
            EndDialog(hwndDlg, 1);
            break;

        case IDCANCEL:
            EndDialog(hwndDlg, 0);
            return FALSE;
        }
        break;
    }
    return FALSE;
}

// CoD2 dialog (225), target callback 0x00476d70.
void DoLayers(void)
{
    DialogBox(g_qeglobals.d_hInstance, (LPCSTR)225, g_qeglobals.d_hwndMain, LayersDlgProc);
}
