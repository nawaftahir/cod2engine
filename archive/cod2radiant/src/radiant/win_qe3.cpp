// win_qe3.cpp: Win32 helpers of the editor. Bodies from Q3Radiant WIN_QE3.CPP, byte-identical to retail.
#include "stdafx.h"
#include <time.h>
#include "../src/universal/assertive.h"
#include "../src/qcommon/qcommon.h"
#include "PrefsDlg.h"
#include "../libs/cmdlib/cmdlib.h"





int screen_width;
int screen_height;
int have_quit;
int update_bits;
char translateBuffer[0x10000];

HCURSOR waitcursor;

void Sys_MarkMapModified(void)
{
    char title[1024];

    if (modified != 1)
    {
        modified = true;
        sprintf(title, "%s *", currentmap);
        ConvertDOSToUnixName(title, title);
        Sys_SetTitle(title);
    }
}

void Sys_SetTitle(char *text)
{
    SetWindowText(g_qeglobals.d_hwndMain, text);
}

void Sys_BeginWait(void)
{
    waitcursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
}

void Sys_EndWait(void)
{
    if (waitcursor)
    {
        SetCursor(waitcursor);
        waitcursor = NULL;
    }
}

void Sys_GetCursorPos(int *x, int *y)
{
    POINT lpPoint;

    GetCursorPos(&lpPoint);
    *x = lpPoint.x;
    *y = lpPoint.y;
}

void Sys_SetCursorPos(int x, int y)
{
    SetCursorPos(x, y);
}

void Sys_Beep(void)
{
    MessageBeep(MB_ICONASTERISK);
}

// 0x0047a4f0
char *TranslateString(const char *string)
{
#line 83
    assert(string);
    int out = 0;
    int i = 0;
    for (; string[i]; i++)
    {
        if (out == 0x10000)
        {
            QE_Error("TranslateString buffer exceeded");
            return 0;
        }
        if (string[i] == '\n')
        {
            translateBuffer[out++] = '\r';
            translateBuffer[out++] = '\n';
        }
        else
            translateBuffer[out++] = string[i];
    }
    translateBuffer[out] = 0;
    return translateBuffer;
}

void Sys_ClearPrintf(void)
{
    char text[4];
    text[0] = 0;

    SendMessage(g_qeglobals.d_hwndEdit, WM_SETTEXT, 0, (LPARAM)text);
}

void Sys_Printf(const char *text, ...)
{
    va_list argptr;
    char replaceText[5];
    char buf[32768];
    char *out;
    LRESULT result;
    DWORD oldPosS, oldPosE;

    va_start(argptr, text);
    vsprintf(buf, text, argptr);
    va_end(argptr);

    out = TranslateString(buf);

    result = SendMessage(g_qeglobals.d_hwndEdit, EM_GETLINECOUNT, 0, 0);
    if (result > 600)
    {
        replaceText[0] = '\0';

        SendMessage(g_qeglobals.d_hwndEdit, WM_SETREDRAW, (WPARAM)0, (LPARAM)0);
        SendMessage(g_qeglobals.d_hwndEdit, EM_GETSEL, (WPARAM)&oldPosS, (LPARAM)&oldPosE);
        SendMessage(g_qeglobals.d_hwndEdit, EM_SETSEL, 0, 500);
        SendMessage(g_qeglobals.d_hwndEdit, EM_REPLACESEL, (WPARAM)0, (LPARAM)replaceText);
        SendMessage(g_qeglobals.d_hwndEdit, EM_SETSEL, oldPosS, oldPosE);
        SendMessage(g_qeglobals.d_hwndEdit, WM_SETREDRAW, (WPARAM)1, (LPARAM)0);
    }

    SendMessage(g_qeglobals.d_hwndEdit, EM_REPLACESEL, 0, (LPARAM)out);
}

double Sys_DoubleTime(void)
{
    return clock() / 1000.0;
}

void PrintPixels(HDC hDC)
{
    int i;
    PIXELFORMATDESCRIPTOR p[64];

    printf("### flags color layer\n");
    for (i = 1; i < 64; i++)
    {
        if (!DescribePixelFormat(hDC, i, sizeof(p[0]), &p[i]))
            break;
        printf("%3i %5i %5i %5i\n", i,
               p[i].dwFlags,
               p[i].cColorBits,
               p[i].bReserved);
    }
    printf("%i modes\n", i - 1);
}

// real name unknown; cmdlib already owns Error
void QE_Error(const char *error, ...)
{
    va_list argptr;
    char text[1024];
    char text2[1024];
    int err;

    err = GetLastError();

    va_start(argptr, error);
    vsprintf(text, error, argptr);
    va_end(argptr);

    sprintf(text2, "%s\nGetLastError() = %i\nAn unrecoverable error has occured. Would you like to edit Preferences before exiting Q3Radiant?", text, err);

    if (MessageBox(g_qeglobals.d_hwndMain, text2, "Error", MB_YESNO) == IDYES)
    {
        g_PrefsDlg.LoadPrefs();
        g_PrefsDlg.DoModal();
    }

    exit(1);
}

void Warning(const char *error, ...)
{
    va_list argptr;
    char text[1024];
    int err;

    err = GetLastError();

    va_start(argptr, error);
    vsprintf(text, error, argptr);
    va_end(argptr);

    Sys_Printf(text);
}

bool ConfirmLoseChanges(void)
{
    if (MessageBox(g_qeglobals.d_hwndMain, "This will lose changes to the map", "warning", MB_OKCANCEL) == IDCANCEL)
        return false;
    return true;
}

bool ConfirmModified(void)
{
    if (!modified)
        return true;

    if (MessageBox(g_qeglobals.d_hwndMain, "This will lose changes to the map", "warning", MB_OKCANCEL) == IDCANCEL)
        return false;
    return true;
}

bool ConfirmAllModified(void)
{
    if (Map_IsAnyLevelModified())
    {
        if (MessageBox(g_qeglobals.d_hwndMain, "This will lose changes to the map", "warning", MB_OKCANCEL) == IDCANCEL)
            return false;
    }
    Prefab_LevelBack();
    return true;
}

static OPENFILENAME ofn;
static char szDirName[MAX_PATH];
static char szFile[260];
static char szFileTitle[260];
static char szFilter[260] = "Map file (*.map, *.reg)\0*.map\0*.reg\0\0";
static char szProjectFilter[260] = "CoD2Radiant project (*.prj)\0*.prj\0\0";

// Q3Radiant WIN_QE3.CPP OpenDialog shape, retail adds the lpstrDefExt
void OpenDialog(void)
{
    strcpy(szDirName, ValueForKey(g_qeglobals.d_project_entity, "mapspath"));
    if (strlen(szDirName) == 0)
    {
        strcpy(szDirName, ValueForKey(g_qeglobals.d_project_entity, "basepath"));
        strcat(szDirName, "\\main\\maps");
    }
    szFile[0] = '\0';
    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = g_qeglobals.d_hwndCamera;
    ofn.lpstrFilter = szFilter;
    ofn.lpstrDefExt = "map";
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFileTitle = szFileTitle;
    ofn.nMaxFileTitle = sizeof(szFileTitle);
    ofn.lpstrInitialDir = szDirName;
    ofn.Flags = OFN_SHOWHELP | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (!GetOpenFileName(&ofn))
        return;
    AddNewItem(g_qeglobals.d_lpMruMenu, ofn.lpstrFile);
    PlaceMenuMRUItem(g_qeglobals.d_lpMruMenu, GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 0), 0x80b7);
    Map_LoadFile(ofn.lpstrFile);
}

// Q3Radiant WIN_QE3.CPP ProjectDialog shape
void ProjectDialog(void)
{
    strcpy(szDirName, ValueForKey(g_qeglobals.d_project_entity, "basepath"));
    strcat(szDirName, "\\main\\scripts");
    szFile[0] = '\0';
    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = g_qeglobals.d_hwndCamera;
    ofn.lpstrFilter = szProjectFilter;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFileTitle = szFileTitle;
    ofn.nMaxFileTitle = sizeof(szFileTitle);
    ofn.lpstrInitialDir = szDirName;
    ofn.Flags = OFN_SHOWHELP | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    if (!GetOpenFileName(&ofn))
        return;
    PlaceMenuMRUItem(g_qeglobals.d_lpMruMenu, GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 0), 0x80b7);
    if (!QE_LoadProject(ofn.lpstrFile))
        QE_Error("Couldn't load project file");
}

// Q3Radiant WIN_QE3.CPP SaveAsDialog shape, retail uses the same mapspath/basepath fallback as OpenDialog
void SaveAsDialog(bool bRegion)
{
    strcpy(szDirName, ValueForKey(g_qeglobals.d_project_entity, "mapspath"));
    if (strlen(szDirName) == 0)
    {
        strcpy(szDirName, ValueForKey(g_qeglobals.d_project_entity, "basepath"));
        strcat(szDirName, "\\main\\maps");
    }
    szFile[0] = '\0';
    ofn.lStructSize = sizeof(OPENFILENAME);
    ofn.hwndOwner = g_qeglobals.d_hwndCamera;
    ofn.lpstrFilter = szFilter;
    ofn.nFilterIndex = 1;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFileTitle = szFileTitle;
    ofn.nMaxFileTitle = sizeof(szFileTitle);
    ofn.lpstrInitialDir = szDirName;
    ofn.Flags = OFN_SHOWHELP | OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST | OFN_OVERWRITEPROMPT;
    if (!GetSaveFileName(&ofn))
        return;
    if (bRegion)
        DefaultExtension(ofn.lpstrFile, ".reg");
    else
    {
        DefaultExtension(ofn.lpstrFile, ".map");
        strcpy(currentmap, ofn.lpstrFile);
        AddNewItem(g_qeglobals.d_lpMruMenu, ofn.lpstrFile);
        PlaceMenuMRUItem(g_qeglobals.d_lpMruMenu, GetSubMenu(GetMenu(g_qeglobals.d_hwndMain), 0), 0x80b7);
    }
    Map_SaveFile(ofn.lpstrFile, bRegion);
}

void AddSlash(CString &strPath)
{
    if (strPath.GetLength() > 0)
    {
        if (strPath.GetAt(strPath.GetLength() - 1) != '\\')
        {
            strPath += '\\';
        }
    }
}


// splits a path at the last backslash; called by Map_Snapshot (0x46cc60) with the path in edi
bool ExtractPath_and_Filename(const char *path, CString &dir, CString &file)
{
    CString str(path);
    int n = str.ReverseFind('\\');
    if (n >= 0)
    {
        dir = str.Left(n + 1);
        file = str.Right(str.GetLength() - n - 1);
    }
    else
        file = path;
    return true;
}

// 0x0047ae50
extern "C" void Com_Error(errorParm_t code, const char *fmt, ...)
{
    char text[0x8000];
    va_list argptr;

    va_start(argptr, fmt);
    vsprintf(text, fmt, argptr);
    va_end(argptr);
    QE_Error("FATAL ERROR: %s", TranslateString(text));
}
