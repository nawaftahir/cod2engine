#include "stdafx.h"

int g_nXLat[7] = {3, 5, 7, 9, 11, 13, 15};


#include "PatchDensityDlg.h"

int s_patchLastWidthSelection = 0;
int s_patchLastHeightSelection = 0;

CPatchDensityDlg::CPatchDensityDlg(CWnd* pParent)
	: CDialog(CPatchDensityDlg::IDD, pParent)
{
}
void CPatchDensityDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 0x500, m_wndWidth);
	DDX_Control(pDX, 0x501, m_wndHeight);
}

BEGIN_MESSAGE_MAP(CPatchDensityDlg, CDialog)
END_MESSAGE_MAP()


/*
 * Retail 0x004243c0: keeps both last selection indexes whether
 * or not a patch can be made.
 */
void CPatchDensityDlg::OnOK()
{
    int nWidth = m_wndWidth.GetCurSel();
    int nHeight = m_wndHeight.GetCurSel();
    if (nWidth >= 0 && nWidth <= 6 && nHeight >= 0 && nHeight <= 6)
    {
        int viewType = g_pParentWnd->m_pActiveXY->m_nViewType;
        Patch_GenericMesh(g_nXLat[nWidth], g_nXLat[nHeight], viewType, true, false);
        g_nUpdateBits = -1;
    }
    s_patchLastWidthSelection = nWidth;
    s_patchLastHeightSelection = nHeight;
    CDialog::OnOK();
}

BOOL CPatchDensityDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_wndWidth.SetCurSel(s_patchLastWidthSelection);
	m_wndHeight.SetCurSel(s_patchLastHeightSelection);

	return TRUE;
}
