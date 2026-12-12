#include "stdafx.h"

#include "TerrainDensityDlg.h"

CTerrainDensityDlg::CTerrainDensityDlg(CWnd* pParent)
	: CDialog(CTerrainDensityDlg::IDD, pParent)
{
}
void CTerrainDensityDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 0x501, m_wndHeight);
	DDX_Control(pDX, 0x500, m_wndWidth);
}

BEGIN_MESSAGE_MAP(CTerrainDensityDlg, CDialog)
END_MESSAGE_MAP()

int s_nLastWidthSel = 1;
int s_nLastHeightSel = 1;

BOOL CTerrainDensityDlg::OnInitDialog()
{
	CDialog::OnInitDialog();

	m_wndWidth.SetCurSel(s_nLastWidthSel);
	m_wndHeight.SetCurSel(s_nLastHeightSel);

	return TRUE;
}

// Retail 0x0043edd0: build a terrain mesh from the chosen size (selection index + 2) and remember both indexes.
void CTerrainDensityDlg::OnOK()
{
    int w = m_wndWidth.GetCurSel() + 2;
    int h = m_wndHeight.GetCurSel() + 2;
    if (w >= 2 && w <= 15 && h >= 2 && h <= 15)
    {
        Create_Terrain(w, h, g_pParentWnd->m_pActiveXY->m_nViewType, true, false);
        g_nUpdateBits = -1;
    }
    s_nLastWidthSel = w - 2;
    s_nLastHeightSel = h - 2;
    CDialog::OnOK();
}
