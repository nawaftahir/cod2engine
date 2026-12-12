#include "stdafx.h"
#include "entityw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/universal/assertive.h"
#include "TexWnd.h"
#include "MainFrm.h"
#include "../libs/cmdlib/cmdlib.h"

HWND hwndEnt[EntLast];

// slots of hwndEnt used here (retail 0x11299b0 + 4 * slot)
#define EntList 0
#define EntComment 1
#define EntCheck1 2
#define EntProps 14
#define EntDir0 15
#define EntDir45 16
#define EntDir90 17
#define EntDir135 18
#define EntDir180 19
#define EntDir225 20
#define EntDir270 21
#define EntDir315 22
#define EntDirUp 23
#define EntDirDown 24
#define EntDelProp 25
#define EntKeyLabel 26
#define EntValueLabel 28
#define EntAssignModels 31
#define EntTab 32













// Q3 win_ent.cpp order
int inspector_mode;
int multiple_entities;
entity_t *edit_entity;
int entWndWidth;
int entWndHeight;
WNDPROC OldFieldWindowProc;
WNDPROC OldEntityListWindowProc;
HDWP defer; int col; // Q3 win_ent.cpp: defer is unreferenced in retail


CTabCtrl g_wndTabs;

int rgIds[EntLast] = {
    0x47f, 0x481, 0x414, 0x416, 0x418, 0x41a, 0x41c, 0x41f, 0x421, 0x423, 0x425,
    0x428, 0x42a, 0x42c, 0x484, 0x492, 0x490, 0x48e, 0x486, 0x488, 0x48a, 0x48c,
    0x494, 0x496, 0x498, 0x49e, 0x4c8, 0x4cd, 0x4cb, 0x47c, 0x4d7, 0x50e, 0};

// Q3Radiant Win_ent.cpp FieldWndProc shape
LRESULT CALLBACK FieldWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CHAR:
        if (LOWORD(wParam) == VK_TAB)
            return FALSE;
        if (LOWORD(wParam) == VK_RETURN)
            return FALSE;
        if (LOWORD(wParam) == VK_ESCAPE)
        {
            SetFocus(g_qeglobals.d_hwndCamera);
            return FALSE;
        }
        break;
    case WM_KEYDOWN:
        if (LOWORD(wParam) == VK_TAB)
        {
            if (hwnd == hwndEnt[EntKeyField])
            {
                SendMessage(hwndEnt[EntValueField], WM_SETTEXT, 0, (LPARAM)"");
                SetFocus(hwndEnt[EntValueField]);
            }
            else
                SetFocus(hwndEnt[EntKeyField]);
        }
        if (LOWORD(wParam) == VK_RETURN)
        {
            if (hwnd == hwndEnt[EntKeyField])
            {
                SendMessage(hwndEnt[EntValueField], WM_SETTEXT, 0, (LPARAM)"");
                SetFocus(hwndEnt[EntValueField]);
            }
            else
            {
                AddProp();
                SetFocus(g_qeglobals.d_hwndCamera);
            }
        }
        break;
    case WM_LBUTTONDOWN:
        SetFocus(hwnd);
        break;
    }
    return CallWindowProc(OldFieldWindowProc, hwnd, uMsg, wParam, lParam);
}

// Q3Radiant Win_ent.cpp EntityListWndProc shape
LRESULT CALLBACK EntityListWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_KEYDOWN:
        if (LOWORD(wParam) == VK_RETURN)
        {
            SendMessage(g_qeglobals.d_hwndEntity, WM_COMMAND, (LBN_DBLCLK << 16) + 0x47f, 0);
            return 0;
        }
        break;
    }
    return CallWindowProc(OldEntityListWindowProc, hwnd, uMsg, wParam, lParam);
}

// Q3Radiant Win_ent.cpp GetEntityControls shape
void GetEntityControls(HWND ghwnd)
{
    int i;

    for (i = 0; i < EntLast; i++)
    {
        if (i == EntList || i == EntProps || i == EntComment)
            continue;
        if (i == EntKeyField || i == EntValueField)
            continue;
        hwndEnt[i] = GetDlgItem(ghwnd, rgIds[i]);
        if (hwndEnt[i])
        {
            SetParent(hwndEnt[i], g_qeglobals.d_hwndEntity);
            SendMessage(hwndEnt[i], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
        }
    }
    hwndEnt[EntList] = CreateWindow("listbox", NULL, 0x50a00503, 5, 5, 180, 99, g_qeglobals.d_hwndEntity, (HMENU)0x47f, g_qeglobals.d_hInstance, NULL);
    if (!hwndEnt[EntList])
        QE_Error("CreateWindow failed");
    hwndEnt[EntProps] = CreateWindow("listbox", NULL, 0x50a00183, 5, 100, 180, 99, g_qeglobals.d_hwndEntity, (HMENU)0x484, g_qeglobals.d_hInstance, NULL);
    if (!hwndEnt[EntProps])
        QE_Error("CreateWindow failed");
    hwndEnt[EntComment] = CreateWindow("edit", NULL, 0x50a00804, 5, 100, 180, 99, g_qeglobals.d_hwndEntity, (HMENU)0x481, g_qeglobals.d_hInstance, NULL);
    if (!hwndEnt[EntComment])
        QE_Error("CreateWindow failed");
    hwndEnt[EntKeyField] = CreateWindow("edit", NULL, 0x50800080, 5, 100, 180, 99, g_qeglobals.d_hwndEntity, (HMENU)0x4cd, g_qeglobals.d_hInstance, NULL);
    if (!hwndEnt[EntKeyField])
        QE_Error("CreateWindow failed");
    hwndEnt[EntValueField] = CreateWindow("edit", NULL, 0x50800080, 5, 100, 180, 99, g_qeglobals.d_hwndEntity, (HMENU)0x47c, g_qeglobals.d_hInstance, NULL);
    if (!hwndEnt[EntValueField])
        QE_Error("CreateWindow failed");
    g_wndTabs.SubclassDlgItem(0x520, CWnd::FromHandle(ghwnd));
    hwndEnt[EntTab] = g_wndTabs.GetSafeHwnd();
    ::SetParent(g_wndTabs.GetSafeHwnd(), g_qeglobals.d_hwndEntity);
    g_wndTabs.InsertItem(4, "&Filters");
    if (g_pParentWnd->CurrentStyle() > 0 && g_pParentWnd->CurrentStyle() < 3)
    {
        g_qeglobals.d_hwndEdit = CreateWindow("edit", NULL, 0x50a00804, 5, 100, 180, 99, g_qeglobals.d_hwndEntity, (HMENU)0x4a2, g_qeglobals.d_hInstance, NULL);
        if (!g_qeglobals.d_hwndEdit)
            QE_Error("CreateWindow failed");
        g_wndTabs.InsertItem(2, "C&onsole");
        g_wndTabs.InsertItem(1, "&Textures");
    }
    g_wndTabs.InsertItem(0, "E&ntities");
    g_wndTabs.ShowWindow(SW_SHOW);
    SendMessage(hwndEnt[EntList], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
    SendMessage(hwndEnt[EntProps], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
    SendMessage(hwndEnt[EntComment], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
    SendMessage(hwndEnt[EntKeyField], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
    SendMessage(hwndEnt[EntValueField], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
    SendMessage(hwndEnt[EntTab], WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
    if (g_pParentWnd->CurrentStyle() > 0 && g_pParentWnd->CurrentStyle() < 3)
        SendMessage(g_qeglobals.d_hwndEdit, WM_SETFONT, (WPARAM)GetStockObject(DEFAULT_GUI_FONT), (LPARAM)TRUE);
}

// Q3Radiant Win_ent.cpp FillClassList shape
void FillClassList()
{
    SendMessage(hwndEnt[EntList], LB_RESETCONTENT, 0, 0);
    for (eclass_t *pec = eclass; pec; pec = pec->next)
    {
        int iIndex = SendMessage(hwndEnt[EntList], LB_ADDSTRING, 0, (LPARAM)pec->name);
        SendMessage(hwndEnt[EntList], LB_SETITEMDATA, iIndex, (LPARAM)pec);
    }
}

// Q3Radiant Win_ent.cpp WEnt_Create shape
void WEnt_Create(HINSTANCE hInstance)
{
    WNDCLASS wc;
    memset(&wc, 0, sizeof(wc));
    wc.style = CS_NOCLOSE;
    wc.lpfnWndProc = EntityWndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = 0;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    wc.lpszMenuName = 0;
    wc.lpszClassName = "QENT";
    RegisterClass(&wc);
    DWORD style = g_pParentWnd->CurrentStyle() == 1 ? 0x6cf0000 : 0x6ce0000;
    g_qeglobals.d_hwndEntity = CreateWindow("QENT", "Entity", style, 20, 20, 100, 480, g_qeglobals.d_hwndMain, NULL, hInstance, NULL);
    if (!g_qeglobals.d_hwndEntity)
        QE_Error("Couldn't create Entity window");
}

// Q3Radiant Win_ent.cpp CreateEntityWindow shape
BOOL CreateEntityWindow(HINSTANCE hInstance)
{
    inspector_mode = 0x80;
    WEnt_Create(hInstance);
    HWND hwndEntityPalette = CreateDialog(hInstance, MAKEINTRESOURCE(106), g_qeglobals.d_hwndMain, NULL);
    if (!hwndEntityPalette)
        QE_Error("CreateDialog failed");
    GetEntityControls(hwndEntityPalette);
    DestroyWindow(hwndEntityPalette);
    OldFieldWindowProc = (WNDPROC)GetWindowLong(hwndEnt[EntKeyField], GWL_WNDPROC);
    SetWindowLong(hwndEnt[EntKeyField], GWL_WNDPROC, (LONG)FieldWndProc);
    SetWindowLong(hwndEnt[EntValueField], GWL_WNDPROC, (LONG)FieldWndProc);
    OldEntityListWindowProc = (WNDPROC)GetWindowLong(hwndEnt[EntList], GWL_WNDPROC);
    SetWindowLong(hwndEnt[EntList], GWL_WNDPROC, (LONG)EntityListWndProc);
    FillClassList();
    LoadWindowPlacement("EntityWindowPlace", g_qeglobals.d_hwndEntity);
    ShowWindow(g_qeglobals.d_hwndEntity, SW_HIDE);
    SetInspectorMode(0x40);












    return TRUE;
}

// Q3Radiant Win_ent.cpp SetInspectorMode shape
void SetInspectorMode(int iType)
{
    RECT rc;
    HMENU hMenu = GetMenu(g_qeglobals.d_hwndMain);

    if ((g_pParentWnd->CurrentStyle() == 0 || g_pParentWnd->CurrentStyle() == 3) && (iType == 0x10 || iType == 0x40))
        return;
    if (iType == -1)
    {
        if (inspector_mode == 0x80)
            iType = 0x10;
        else if (inspector_mode == 0x10)
            iType = 0x40;
        else if (inspector_mode == 0x40)
            iType = 0x800;
        else
        {
            iType = 0x2000;
            if (inspector_mode != 0x800)
                iType = 0x80;
        }
    }
    inspector_mode = iType;
    switch (iType)
    {
    case 0x80:
        SetWindowText(g_qeglobals.d_hwndEntity, "Entity");
        EnableMenuItem(hMenu, 0x810c, MF_BYCOMMAND);
        g_wndTabs.SetCurSel(0);
        break;
    case 0x10:
        SetWindowText(g_qeglobals.d_hwndEntity, "Textures");
        g_pParentWnd->GetTexWnd()->FocusEdit();
        EnableMenuItem(hMenu, 0x810c, MF_DISABLED | MF_GRAYED);
        g_wndTabs.SetCurSel(2);
        break;
    case 0x40:
        SetWindowText(g_qeglobals.d_hwndEntity, "Console");
        EnableMenuItem(hMenu, 0x810c, MF_DISABLED | MF_GRAYED);
        g_wndTabs.SetCurSel(3);
        break;
    case 0x2000:
        SetWindowText(g_qeglobals.d_hwndEntity, "Filters");
        EnableMenuItem(hMenu, 0x810c, MF_DISABLED | MF_GRAYED);
        if (g_pParentWnd->CurrentStyle() > 0 && g_pParentWnd->CurrentStyle() < 3)
            g_wndTabs.SetCurSel(1);
        else
            g_wndTabs.SetCurSel(1);
        break;
    }
    GetWindowRect(g_qeglobals.d_hwndEntity, &rc);
    LayoutForMode(rc.right - rc.left - 8, rc.bottom - rc.top - 20);
    SetWindowPos(g_qeglobals.d_hwndEntity, g_pParentWnd->CurrentStyle() == 1 ? HWND_TOP : HWND_TOPMOST, rc.left, rc.top, rc.right - rc.left, rc.bottom - rc.top, SWP_NOMOVE | SWP_NOSIZE);
    RedrawWindow(g_qeglobals.d_hwndEntity, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW | RDW_ERASENOW);
}

// Q3Radiant Win_ent.cpp SetKeyValuePairs shape
void SetKeyValuePairs()
{
    if (!edit_entity)
        return;
    RECT rc;
    char sz[4096];
    GetWindowRect(hwndEnt[EntProps], &rc);
    SendMessage(hwndEnt[EntProps], LB_SETCOLUMNWIDTH, (rc.right - rc.left) / 2, 0);
    SendMessage(hwndEnt[EntProps], LB_RESETCONTENT, 0, 0);
    for (epair_t *ep = edit_entity->epairs; ep; ep = ep->next)
    {
        if (!strcmp(ep->key, "origin"))
            continue;
        if (strlen(ep->key) > 8)
            sprintf(sz, "%s\t%s", ep->key, ep->value);
        else
            sprintf(sz, "%s\t\t%s", ep->key, ep->value);
        SendMessage(hwndEnt[EntProps], LB_ADDSTRING, 0, (LPARAM)sz);
    }
    if (!VectorCompare(edit_entity->origin, vec3_origin))
    {
        sprintf(sz, "origin\t\t%g %g %g", edit_entity->origin[0], edit_entity->origin[1], edit_entity->origin[2]);
        SendMessage(hwndEnt[EntProps], LB_ADDSTRING, 0, (LPARAM)sz);
    }
    g_nUpdateBits |= 3;
}

// Q3Radiant Win_ent.cpp SetSpawnFlags shape
void SetSpawnFlags()
{
    int flags = atoi(ValueForKey(edit_entity->epairs, "spawnflags"));
    for (int i = 0; i < 12; i++)
        SendMessage(hwndEnt[EntCheck1 + i], BM_SETCHECK, (flags & (1 << i)) != 0, 0);
}

// 0x004779c0 (467 B)
void SetSpawnFlagsFromChecks()
{
    char sz[32];
    int f = 0;

    for (int i = 0; i < 12; i++)
    {
        int v = SendMessage(hwndEnt[EntCheck1 + i], BM_GETCHECK, 0, 0);
        f |= v << i;
    }
    sprintf(sz, "%i", f);
    Undo_Start("set spawnflags");

    if (multiple_entities)
    {
        for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            Undo_AddEntity(b->owner->def);
            SetKeyValue(b->owner->def, "spawnflags", sz);
        }
    }
    else
    {
        Undo_AddEntity(edit_entity);
        SetKeyValue(edit_entity, "spawnflags", sz);
    }
    SetKeyValuePairs();
    Undo_End();
}

// Q3Radiant Win_ent.cpp UpdateSel shape
int UpdateSelection(int iItem, eclass_t *pec)
{
#line 805
    assert(selected_brushes.prev);
    if (selected_brushes.prev == &selected_brushes)
    {
        edit_entity = world_entity->def;
        multiple_entities = 0;
    }
    else
    {
        edit_entity = selected_brushes.prev->owner->def;
        multiple_entities = selected_brushes.prev->prev != &selected_brushes;
    }
    if (iItem == -1)
    {
        pec = edit_entity->eclass;
        iItem = SendMessage(hwndEnt[EntList], LB_FINDSTRINGEXACT, -1, (LPARAM)pec->name);
    }
    if (iItem != -1)
        SendMessage(hwndEnt[EntList], LB_SETCURSEL, iItem, 0);
    if (!pec)
        return 1;
    SendMessage(hwndEnt[EntComment], WM_SETTEXT, 0, (LPARAM)TranslateString(pec->comments));
    for (int i = 0; i < 8; i++)
    {
        HWND hwnd = hwndEnt[EntCheck1 + i];
        if (pec->flagnames[i] && pec->flagnames[i][0])
        {
            EnableWindow(hwnd, TRUE);
            SendMessage(hwnd, WM_SETTEXT, 0, (LPARAM)pec->flagnames[i]);
        }
        else
        {
            SendMessage(hwnd, WM_SETTEXT, 0, (LPARAM)" ");
            EnableWindow(hwnd, FALSE);
        }
    }
    SetSpawnFlags();
    SetKeyValuePairs();
    return 1;
}

int RefreshEntitySelection()
{
    return UpdateSelection(-1, NULL);
}

// Q3Radiant Win_ent.cpp CreateEntity shape
void CreateEntity()
{
    char sz[1024];

    if (selected_brushes.next == &selected_brushes)
    {
        MessageBox(g_qeglobals.d_hwndMain, "You must have a selected brush to create an entity", "info", 0);
        return;
    }
    HWND hwnd = hwndEnt[EntList];
    int i = SendMessage(hwndEnt[EntList], LB_GETCURSEL, 0, 0);
    if (i < 0)
    {
        MessageBox(g_qeglobals.d_hwndMain, "You must have a selected class to create an entity", "info", 0);
        return;
    }
    SendMessage(hwnd, LB_GETTEXT, i, (LPARAM)sz);
    if (!stricmp(sz, "worldspawn"))
    {
        MessageBox(g_qeglobals.d_hwndMain, "Can't create an entity with worldspawn.", "info", 0);
        return;
    }
    eclass_t *pecNew = Eclass_ForName(sz, 0);
    entityInst_t *petNew = Entity_Create(pecNew);
    if (petNew == NULL)
    {
        MessageBox(g_qeglobals.d_hwndMain, "Failed to create entity.", "info", 0);
        return;
    }
    if (selected_brushes.next == &selected_brushes)
        edit_entity = world_entity->def;
    else
    {
        edit_entity = selected_brushes.next->owner->def;
        brush_t *brush = selected_brushes.next;
        Select_Deselect(1);
        Select_Brush(brush, 1, 1, 0);
    }
    SetKeyValuePairs();
    g_nUpdateBits = -1;
}

// Q3Radiant Win_ent.cpp AddProp shape, with the undo calls
void AddProp()
{
    char key[4096];
    char value[4096];

    if (edit_entity == NULL)
        return;
    SendMessage(hwndEnt[EntKeyField], WM_GETTEXT, sizeof(key) - 1, (LPARAM)key);
    SendMessage(hwndEnt[EntValueField], WM_GETTEXT, sizeof(value) - 1, (LPARAM)value);
    Undo_Start("set key value pair");

    if (multiple_entities)
    {
        for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            Undo_AddEntity(b->owner->def);
            SetKeyValue(b->owner->def, key, value);
        }
    }
    else
    {
        Undo_AddEntity(edit_entity);
        SetKeyValue(edit_entity, key, value);
    }
    SetKeyValuePairs();
    Undo_End();
}

// Q3Radiant Win_ent.cpp DelProp shape, with the undo calls
void DelProp()
{
    char sz[4096];

    if (edit_entity == NULL)
        return;
    SendMessage(hwndEnt[EntKeyField], WM_GETTEXT, sizeof(sz) - 1, (LPARAM)sz);
    Undo_Start("delete key value pair");

    if (multiple_entities)
    {
        for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            Undo_AddEntity(b->owner->def);
            entity_t *e = b->owner->def;
            DeleteKey(e, sz);


        }
    }
    else
    {
        Undo_AddEntity(edit_entity);
        entity_t *e = edit_entity;
        DeleteKey(e, sz);


    }
    SetKeyValuePairs();
    Undo_End();
}

// Q3Radiant Win_ent.cpp GetSelectAllCriteria shape
BOOL GetSelectAllCriteria(CString &strKey, CString &strVal)
{
    char sz[4096];
    HWND hwnd = hwndEnt[EntProps];
    int i = SendMessage(hwnd, LB_GETCURSEL, 0, 0);
    if (i >= 0 && inspector_mode == 0x80)
    {
        SendMessage(hwndEnt[EntKeyField], WM_GETTEXT, sizeof(sz), (LPARAM)sz);
        strKey = sz;
        SendMessage(hwndEnt[EntValueField], WM_GETTEXT, sizeof(sz), (LPARAM)sz);
        strVal = sz;
        return TRUE;
    }
    return FALSE;
}

// Q3Radiant Win_ent.cpp EditProp shape
void EditProp()
{
    int i;
    HWND hwnd;
    char sz[4096];
    char *val;

    if (edit_entity == NULL)
        return;
    hwnd = hwndEnt[EntProps];
    i = SendMessage(hwnd, LB_GETCURSEL, 0, 0);
    if (i < 0)
        return;
    SendMessage(hwnd, LB_GETTEXT, i, (LPARAM)sz);
    for (i = 0; sz[i] != '\t'; i++)
        ;
    sz[i] = '\0';
    val = sz + i + 1;
    if (*val == '\t')
        val++;
    SendMessage(hwndEnt[EntKeyField], WM_SETTEXT, 0, (LPARAM)sz);
    SendMessage(hwndEnt[EntValueField], WM_SETTEXT, 0, (LPARAM)val);
}

// Q3Radiant Win_ent.cpp MOVE shape
void MOVE(HWND e, int x, int y, int w, int h, HWND hwndPlacement = HWND_TOP,
    int swp = SWP_NOACTIVATE | SWP_NOCOPYBITS | SWP_NOZORDER)
{
    SetWindowPos(e, hwndPlacement, col + x, y, w, h, swp);
}

// Q3Radiant Win_ent.cpp SizeEntityDlg shape
void LayoutForMode(int iWidth, int iHeight)
{
    int y, x, xCheck, yCheck;
    int i, iRow;
    int w, h;

    if (iWidth < 32 || iHeight < 32 || (iWidth == entWndWidth && iHeight == entWndHeight))
        return;
    entWndWidth = iWidth;
    entWndHeight = iHeight;
    SendMessage(g_qeglobals.d_hwndEntity, WM_SETREDRAW, 0, 0);
    iHeight -= 24;
    col = inspector_mode == 0x40 ? 0 : iWidth;
    if (g_pParentWnd->CurrentStyle() > 0 && g_pParentWnd->CurrentStyle() < 3)
        MOVE(g_qeglobals.d_hwndEdit, 5, 5, iWidth - 10, iHeight - 10);
    col = inspector_mode == 0x10 ? 0 : iWidth;
    if (g_pParentWnd->CurrentStyle() > 0 && g_pParentWnd->CurrentStyle() < 3)
        MOVE(g_qeglobals.d_hwndTexture, 5, 5, iWidth - 10, iHeight - 10);
    col = inspector_mode == 0x2000 ? 0 : iWidth;
    MOVE(g_qeglobals.d_hwndGroup, 5, 5, iWidth - 10, iHeight - 10);
    col = inspector_mode == 0x80 ? 0 : iWidth;
    y = iHeight / 2;
    y -= 10;
    y = y / 3;
    w = iWidth - 10;
    MOVE(hwndEnt[EntList], 5, 5, w, 2 * y);
    MOVE(hwndEnt[EntComment], 5, 10 + 2 * y, w, y - 10);
    xCheck = (iWidth - 10) / 3;
    yCheck = 18;
    x = 5;
    for (iRow = 0; iRow <= 12; iRow += 4)
    {
        y = iHeight / 2;
        for (i = 0; i < 4; i++)
        {
            MOVE(hwndEnt[EntCheck1 + i + iRow], x, y, xCheck, yCheck);
            y += yCheck;
        }
        x += xCheck;
    }
    y = iHeight / 2 + 4 * yCheck;
    w = iWidth - 10;
    h = (iHeight - (yCheck * 5 + 10)) - y;
    MOVE(hwndEnt[EntProps], 5, y, w, h);
    y += h + 5;
    w = iWidth - 50;
    MOVE(hwndEnt[EntKeyLabel], 5, y, 40, yCheck);
    MOVE(hwndEnt[EntKeyField], 45, y, w, yCheck);
    y += yCheck;
    MOVE(hwndEnt[EntValueLabel], 5, y, 40, yCheck);
    MOVE(hwndEnt[EntValueField], 45, y, w, yCheck);
    y += yCheck;
    y += 2;
    i = y;
    x = 5;
    xCheck = yCheck * 2;
    MOVE(hwndEnt[EntDir135], x, y, xCheck, yCheck);
    y += yCheck;
    MOVE(hwndEnt[EntDir180], x, y, xCheck, yCheck);
    y += yCheck;
    MOVE(hwndEnt[EntDir225], x, y, xCheck, yCheck);
    y = i;
    x += xCheck;
    MOVE(hwndEnt[EntDir90], x, y, xCheck, yCheck);
    y += yCheck;
    y += yCheck;
    MOVE(hwndEnt[EntDir270], x, y, xCheck, yCheck);
    y = i;
    x += xCheck;
    MOVE(hwndEnt[EntDir45], x, y, xCheck, yCheck);
    y += yCheck;
    MOVE(hwndEnt[EntDir0], x, y, xCheck, yCheck);
    y += yCheck;
    MOVE(hwndEnt[EntDir315], x, y, xCheck, yCheck);
    y = i + yCheck / 2;
    x += xCheck + xCheck / 2;
    MOVE(hwndEnt[EntDirUp], x, y, xCheck, yCheck);
    y += yCheck;
    MOVE(hwndEnt[EntDirDown], x, y, xCheck, yCheck);
    y = i;
    x += 1.5 * xCheck;
    MOVE(hwndEnt[EntDelProp], x, y, xCheck * 2, yCheck);
    y += yCheck + 4;
    MOVE(hwndEnt[EntAssignModels], x, y, xCheck * 2, yCheck);
    col = 0;
    iHeight += 24;
    MOVE(hwndEnt[EntTab], 0, 0, iWidth, iHeight, HWND_BOTTOM, SWP_NOACTIVATE | SWP_NOCOPYBITS);
    SendMessage(g_qeglobals.d_hwndEntity, WM_SETREDRAW, 1, 0);
}

// 0x004786c0: file dialog below the project path <key>, result goes to the key/value fields
void CEntityWnd_OpenModelDialog(const char *key, const char *subdir, const char *filter, bool bStrip)
{
    CString strBasePath = ValueForKey(g_qeglobals.d_project_entity->epairs, key);
    if (strBasePath.GetLength() > 0 && strBasePath.GetAt(strBasePath.GetLength() - 1) != '\\')
        strBasePath += '\\';
    CString strPath(strBasePath);
    strPath += subdir;

    CFileDialog dlgFile(TRUE, NULL, NULL, OFN_OVERWRITEPROMPT, filter, g_pParentWnd);
    dlgFile.m_ofn.lpstrInitialDir = strPath;
    if (dlgFile.DoModal() == IDOK)
    {
        SendMessage(hwndEnt[EntKeyField], WM_SETTEXT, 0, (LPARAM) "model");
        CString str(dlgFile.GetPathName().GetBuffer(0));
        str.MakeLower();
        strBasePath.MakeLower();
        ConvertDOSToUnixName(str.GetBuffer(0), str.GetBuffer(0));
        ConvertDOSToUnixName(strBasePath.GetBuffer(0), strBasePath.GetBuffer(0));
        if (str.Find(strBasePath) == 0)
        {
            str = str.Right(str.GetLength() - strBasePath.GetLength());
            if (bStrip)
            {
                int n = str.Find("/");
                if (n != 0)
                    str = str.Right(str.GetLength() - n - 1);
            }
        }
        SendMessage(hwndEnt[EntValueField], WM_SETTEXT, 0, (LPARAM)str.GetBuffer(0));
        AddProp();
        edit_entity->version++;
        edit_entity->modelClass = NULL;
        edit_entity->brushes.onext->modelFailed = 0;
        ((CWnd *)g_pParentWnd->GetXYWnd())->SetFocus();
    }
}

// Q3Radiant Win_ent.cpp EntityWndProc
LRESULT CALLBACK EntityWndProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    LPNMHDR lpnmh = NULL;
    RECT rc;
    float angles[3];

    GetClientRect(hwndDlg, &rc);

    switch (uMsg)
    {
    case WM_KEYDOWN:
    {
        for (int i = 0; i < g_nCommandCount; i++)
        {
            if (g_Commands[i].m_nKey == wParam)
            {
                unsigned int nModifiers = 0;
                if (GetKeyState(VK_MENU) & 0x8000)
                    nModifiers = RAD_ALT;
                if (GetKeyState(VK_CONTROL) & 0x8000)
                    nModifiers |= RAD_CONTROL;
                if (GetKeyState(VK_SHIFT) & 0x8000)
                    nModifiers |= RAD_SHIFT;
                if ((g_Commands[i].m_nModifiers & 7) == nModifiers)
                {
                    PostMessage(g_pParentWnd->m_hWnd, WM_COMMAND, g_Commands[i].m_nCommand, 0);
                    break;
                }
            }
        }
        DefWindowProc(hwndDlg, WM_KEYDOWN, wParam, lParam);
        break;
    }

    case WM_MOUSEWHEEL:
        return g_pParentWnd->OnMouseWheel(LOWORD(wParam), HIWORD(wParam), CPoint(LOWORD(lParam), HIWORD(lParam)));

    case WM_NOTIFY:
        lpnmh = reinterpret_cast<LPNMHDR>(lParam);
        if (lpnmh->hwndFrom == g_wndTabs.m_hWnd)
        {
            if (lpnmh->code == TCN_SELCHANGE)
            {
                int n = g_wndTabs.GetCurSel();
                if (g_pParentWnd->CurrentStyle() > 0 && g_pParentWnd->CurrentStyle() < 3)
                {
                    if (n == 0)
                        SetInspectorMode(0x80);
                    else if (n == 1)
                        SetInspectorMode(0x2000);
                    else if (n == 2)
                        SetInspectorMode(0x10);
                    else
                        SetInspectorMode(0x40);
                }
                else
                {
                    if (n == 0)
                        SetInspectorMode(0x80);
                    else if (n == 1)
                        SetInspectorMode(0x2000);
                    else
                        SetInspectorMode(0x800);
                }
            }
        }
        break;

    case WM_SIZE:
        DefWindowProc(hwndDlg, uMsg, wParam, lParam);
        break;

    case WM_DESTROY:
        SaveWindowPlacement(g_qeglobals.d_hwndEntity, "EntityWindowPlace");
        DefWindowProc(hwndDlg, uMsg, wParam, lParam);
        break;

    case WM_GETMINMAXINFO:
    {
        LPMINMAXINFO lpmmi = (LPMINMAXINFO)lParam;
        lpmmi->ptMinTrackSize.x = 320;
        lpmmi->ptMinTrackSize.y = 500;
        return 0;
    }

    case WM_WINDOWPOSCHANGING:
    {
        LPWINDOWPOS lpwp = (LPWINDOWPOS)lParam;
        DefWindowProc(hwndDlg, uMsg, wParam, lParam);
        lpwp->flags |= SWP_NOCOPYBITS;
        LayoutForMode(lpwp->cx - 8, lpwp->cy - 32);
        return 0;
    }

    case WM_COMMAND:
        switch (LOWORD(wParam))
        {
        case WM_MOUSEWHEEL:
            return g_pParentWnd->OnMouseWheel(LOWORD(wParam), HIWORD(wParam), CPoint(LOWORD(lParam), HIWORD(lParam)));

        case 0x50e:
            if (edit_entity->eclass->nShowFlags & 0x10)
                CEntityWnd_OpenModelDialog("mapspath", "prefabs\\", "Map files (*.map)|*.map||", false);
            else
                CEntityWnd_OpenModelDialog("basepath", "main\\xmodel\\", "Model files (*)|*||", true);
            break;

        case 0x49e:
            DelProp();
            SetFocus(g_qeglobals.d_hwndCamera);
            break;

        case 0x492:
            Entity_SetAngles(0.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x490:
            Entity_SetAngles(45.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x48e:
            Entity_SetAngles(90.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x486:
            Entity_SetAngles(135.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x488:
            Entity_SetAngles(180.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x48a:
            Entity_SetAngles(225.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x48c:
            Entity_SetAngles(270.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x494:
            Entity_SetAngles(315.0f, 1);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        case 0x496:
        {
            GetAnglesForEntity(edit_entity, angles);
            if (angles[0] == -90.0f)
                Entity_SetAngles(0.0f, 0);
            else
                Entity_SetAngles(-90.0f, 0);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        }

        case 0x498:
        {
            GetAnglesForEntity(edit_entity, angles);
            if (angles[0] == 90.0f)
                Entity_SetAngles(0.0f, 0);
            else
                Entity_SetAngles(90.0f, 0);
            SetFocus(g_qeglobals.d_hwndCamera);
            SetKeyValuePairs();
            break;
        }
        case 0x3e8:
            PostMessage(g_qeglobals.d_hwndMain, WM_COMMAND, 0x8008, 0);
            break;

        case 0x414:
        case 0x416:
        case 0x418:
        case 0x41a:
        case 0x41c:
        case 0x41f:
        case 0x421:
        case 0x423:
        case 0x425:
        case 0x428:
        case 0x42a:
        case 0x42c:
            SetSpawnFlagsFromChecks();
            SetFocus(g_qeglobals.d_hwndCamera);
            break;

        case 0x484:
            switch (HIWORD(wParam))
            {
            case LBN_SELCHANGE:
                EditProp();
                return TRUE;
            }
            break;

        case 0x47f:
            switch (HIWORD(wParam))
            {
            case LBN_SELCHANGE:
            {
                int iIndex;
                eclass_t *pec;

                iIndex = SendMessage(hwndEnt[EntList], LB_GETCURSEL, 0, 0);
                pec = (eclass_t *)SendMessage(hwndEnt[EntList], LB_GETITEMDATA, iIndex, 0);

                UpdateSelection(iIndex, pec);

                return TRUE;
            }

            case LBN_DBLCLK:
                CreateEntity();
                SetFocus(g_qeglobals.d_hwndCamera);
                break;
            }
            break;

        default:
            return DefWindowProc(hwndDlg, uMsg, wParam, lParam);
        }

        return 0;
    }

    return DefWindowProc(hwndDlg, uMsg, wParam, lParam);
}
