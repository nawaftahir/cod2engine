#include "stdafx.h"

#include "CommandsDlg.h"

CCommandsDlg::CCommandsDlg(CWnd *pParent)
    : CDialog(CCommandsDlg::IDD, pParent)
{
}
void CCommandsDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, 0x40c, m_lstCommands);
}

BEGIN_MESSAGE_MAP(CCommandsDlg, CDialog)
END_MESSAGE_MAP()


BOOL CCommandsDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    m_lstCommands.SetTabStops(96);
    int nCount = g_nCommandCount;

    CFile fileout;
    fileout.Open("c:/commandlist.txt", CFile::modeCreate | CFile::modeWrite);
    for (int n = 0; n < nCount; n++)
    {
        CString strLine;
        char c = g_Commands[n].m_nKey;
        CString strKeys = c;
        for (int k = 0; k < g_nKeyCount; k++)
        {
            if (g_Keys[k].m_nVKKey == g_Commands[n].m_nKey)
            {
                strKeys = g_Keys[k].m_strName;
                break;
            }
        }
        CString strMod("");
        if (g_Commands[n].m_nModifiers & RAD_SHIFT)
        {
            strMod = "Shift";
        }
        if (g_Commands[n].m_nModifiers & RAD_ALT)
        {
            strMod += (strMod.GetLength() > 0) ? " + Alt" : "Alt";
        }
        if (g_Commands[n].m_nModifiers & RAD_CONTROL)
        {
            strMod += (strMod.GetLength() > 0) ? " + Control" : "Control";
        }
        if (strMod.GetLength() > 0)
        {
            strMod += " + ";
        }
        strLine.Format("%s \t%s%s", g_Commands[n].m_strCommand, (const char *)strMod, (const char *)strKeys);
        m_lstCommands.AddString(strLine);
        strLine.Format("%s \t\t\t%s%s", g_Commands[n].m_strCommand, (const char *)strMod, (const char *)strKeys);

        fileout.Write(strLine, strLine.GetLength());
        fileout.Write("\r\n", 2);
    }
    fileout.Close();
    return TRUE;
}
