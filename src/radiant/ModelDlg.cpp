#pragma optimize("y", on)
#include <afxwin.h>
#include <afxext.h>
#include <afxdisp.h>
#include <afxcmn.h>
#include <afxdlgs.h>
#include "../libs/cmdlib/cmdlib.h"
#pragma optimize("y", off)
#include <string.h>
#include <stdlib.h>
#include "qe3.h"
#include "../src/universal/assertive.h"










#include "ModelDlg.h"

IMPLEMENT_DYNAMIC(CModelDlg, CDialog)

CModelDlg::CModelDlg(CWnd *pParent) : CDialog(IDD, pParent)
{
}

CModelDlg::~CModelDlg()
{
}

void CModelDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CModelDlg, CDialog)
    ON_WM_SHOWWINDOW()
    ON_BN_CLICKED(1570, OnAddSource)
    ON_BN_CLICKED(1568, OnAddDest)
    ON_BN_CLICKED(1578, OnDeleteSource)
    ON_BN_CLICKED(1581, OnCopyToDest)
    ON_BN_CLICKED(1576, OnDeleteDest)
    ON_BN_CLICKED(1580, OnCopyToSource)
    ON_BN_CLICKED(1575, OnShuffle)
    ON_WM_CLOSE()
END_MESSAGE_MAP()

void CModelDlg::OnShowWindow(BOOL visible, UINT status)
{
    Default();
    if (visible == TRUE)
    {
        CWnd *from = GetDlgItem(1566);
        CWnd *to = GetDlgItem(1564);

        while (::SendMessageA(from->m_hWnd, LB_DELETESTRING, 0, 0) > 0)
        {
        }
        while (::SendMessageA(to->m_hWnd, LB_DELETESTRING, 0, 0) > 0)
        {
        }

        for (int i = 0; i < g_ModelOptions.GetCount(); ++i)
        {
            ::SendMessageA(from->m_hWnd, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)g_ModelOptions.GetAt(i));
        }
        for (int i = 0; i < g_ModelSelected.GetCount(); ++i)
        {
            ::SendMessageA(to->m_hWnd, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)g_ModelSelected.GetAt(i));
        }
    }
    else
    {
        MDL_SnapshotList();
    }
}

void CModelDlg::OnAddSource() // original name unknown
{
    CString base = ValueForKey(g_qeglobals.d_project_entity->epairs, "basepath");
    AddSlash(base);
    CString dir(base);
    dir += "main\\xmodel\\";

    CFileDialog dlg(TRUE, NULL, NULL, OFN_OVERWRITEPROMPT, "Model files (*)|*||", this);
    dlg.m_ofn.lpstrInitialDir = dir;
    if (dlg.DoModal() == IDOK)
    {
        CString path(dlg.GetPathName().GetBuffer(0));
        path.MakeLower();
        base.MakeLower();
        ConvertDOSToUnixName(path.GetBuffer(0), path.GetBuffer(0));
        ConvertDOSToUnixName(base.GetBuffer(0), base.GetBuffer(0));
        if (path.Find(base) == 0)
        {
            path = path.Right(path.GetLength() - base.GetLength());
            int n = path.Find("/");
            if (n != 0)
                path = path.Right(path.GetLength() - n - 1);
        }
        CWnd *list = GetDlgItem(1566);
        if (::SendMessageA(list->m_hWnd, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)(LPCSTR)path) == LB_ERR)
        {
            LRESULT index = ::SendMessageA(list->m_hWnd, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)path);
            if (index >= 0)
                ::SendMessageA(list->m_hWnd, LB_SETCURSEL, (WPARAM)index, 0);
        }
    }
}

void CModelDlg::OnAddDest() // original name unknown
{
    CString base = ValueForKey(g_qeglobals.d_project_entity->epairs, "basepath");
    AddSlash(base);
    CString dir(base);
    dir += "main\\xmodel\\";

    CFileDialog dlg(TRUE, NULL, NULL, OFN_OVERWRITEPROMPT, "Model files (*)|*||", this);
    dlg.m_ofn.lpstrInitialDir = dir;
    if (dlg.DoModal() == IDOK)
    {
        CString path(dlg.GetPathName().GetBuffer(0));
        path.MakeLower();
        base.MakeLower();
        ConvertDOSToUnixName(path.GetBuffer(0), path.GetBuffer(0));
        ConvertDOSToUnixName(base.GetBuffer(0), base.GetBuffer(0));
        if (path.Find(base) == 0)
        {
            path = path.Right(path.GetLength() - base.GetLength());
            int n = path.Find("/");
            if (n != 0)
                path = path.Right(path.GetLength() - n - 1);
        }
        CWnd *list = GetDlgItem(1564);
        if (::SendMessageA(list->m_hWnd, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)(LPCSTR)path) == LB_ERR)
        {
            LRESULT index = ::SendMessageA(list->m_hWnd, LB_ADDSTRING, 0, (LPARAM)(LPCSTR)path);
            if (index >= 0)
                ::SendMessageA(list->m_hWnd, LB_SETCURSEL, (WPARAM)index, 0);
        }
    }
}

void CModelDlg::OnDeleteSource() // original name unknown
{
    CWnd *list = GetDlgItem(1566);
    if (::SendMessageA(list->m_hWnd, LB_GETCURSEL, 0, 0) != LB_ERR)
    {
        LRESULT index = ::SendMessageA(list->m_hWnd, LB_GETCURSEL, 0, 0);
        ::SendMessageA(list->m_hWnd, LB_DELETESTRING, (WPARAM)index, 0);
        ::SendMessageA(list->m_hWnd, LB_SETCURSEL, (WPARAM)-1, 0);
    }
}

void CModelDlg::OnCopyToDest() // original name unknown
{
    CWnd *from = GetDlgItem(1566);
    CWnd *to = GetDlgItem(1564);
    char text[256];

    if (::SendMessageA(from->m_hWnd, LB_GETCURSEL, 0, 0) != LB_ERR)
    {
        LRESULT selection = ::SendMessageA(from->m_hWnd, LB_GETCURSEL, 0, 0);
        ::SendMessageA(from->m_hWnd, LB_GETTEXT, (WPARAM)selection,
                       (LPARAM)text);
        if (::SendMessageA(to->m_hWnd, LB_FINDSTRINGEXACT, (WPARAM)-1,
                           (LPARAM)text) == LB_ERR)
        {
            LRESULT index = ::SendMessageA(to->m_hWnd, LB_ADDSTRING, 0,
                                           (LPARAM)text);
            if (index >= 0)
                ::SendMessageA(to->m_hWnd, LB_SETCURSEL, (WPARAM)index, 0);
        }
    }
}

void CModelDlg::OnDeleteDest() // original name unknown
{
    CWnd *list = GetDlgItem(1564);
    if (::SendMessageA(list->m_hWnd, LB_GETCURSEL, 0, 0) != LB_ERR)
    {
        LRESULT index = ::SendMessageA(list->m_hWnd, LB_GETCURSEL, 0, 0);
        ::SendMessageA(list->m_hWnd, LB_DELETESTRING, (WPARAM)index, 0);
        ::SendMessageA(list->m_hWnd, LB_SETCURSEL, (WPARAM)-1, 0);
    }
}

void CModelDlg::OnCopyToSource() // original name unknown
{
    CWnd *to = GetDlgItem(1566);
    CWnd *from = GetDlgItem(1564);
    char text[256];

    if (::SendMessageA(from->m_hWnd, LB_GETCURSEL, 0, 0) != LB_ERR)
    {
        LRESULT selection = ::SendMessageA(from->m_hWnd, LB_GETCURSEL, 0, 0);
        ::SendMessageA(from->m_hWnd, LB_GETTEXT, (WPARAM)selection,
                       (LPARAM)text);
        if (::SendMessageA(to->m_hWnd, LB_FINDSTRINGEXACT, (WPARAM)-1,
                           (LPARAM)text) == LB_ERR)
        {
            LRESULT index = ::SendMessageA(to->m_hWnd, LB_ADDSTRING, 0,
                                           (LPARAM)text);
            if (index >= 0)
                ::SendMessageA(to->m_hWnd, LB_SETCURSEL, (WPARAM)index, 0);
        }
    }
}

void CModelDlg::OnShuffle() // original name unknown
{
    MDL_SnapshotList();
    if (g_ModelOptions.GetCount() == 0)
        return;
    if (g_ModelSelected.GetCount() == 0)
        return;
    for (brush_t *brush = active_brushes.next; brush != &active_brushes;)
    {
        brush_t *next = brush->next;
        if (!FilterBrush(brush) && brush->owner != world_entity)
        {
#line 240
            assert(brush->owner->def == brush->def->owner);
            entity_t *e = brush->owner->def;
            for (int i = 0; i < g_ModelOptions.GetCount(); ++i)
            {
                if (strcmp(e->eclass->name, "misc_model") == 0 && KeyValueEquals(e, "model", g_ModelOptions.GetAt(i)))
                {
                    SetKeyValue(e, "model", g_ModelSelected.GetAt(rand() % g_ModelSelected.GetCount()));
                    i = g_ModelOptions.GetCount();
                }
            }
        }
        brush = next;
    }
    g_nUpdateBits = -1;
}

void CModelDlg::MDL_SnapshotList()
{
    CListBox *options = (CListBox *)GetDlgItem(1566);
    CListBox *selected = (CListBox *)GetDlgItem(1564);

    g_ModelOptions.RemoveAll();
    for (int i = 0; i < options->GetCount(); ++i)
    {
        CString item;
        options->GetText(i, item);
        g_ModelOptions.Add(item);
    }

    g_ModelSelected.RemoveAll();
    for (int i = 0; i < selected->GetCount(); ++i)
    {
        CString item;
        selected->GetText(i, item);
        g_ModelSelected.Add(item);
    }
}

void CModelDlg::OnClose()
{
    MDL_SnapshotList();
    Default();
}

