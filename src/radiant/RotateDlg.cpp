#include "stdafx.h"


#include "RotateDlg.h"

CRotateDlg::CRotateDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CRotateDlg::IDD, pParent)
{
	m_strX = _T("");
	m_strY = _T("");
	m_strZ = _T("");
}
void CRotateDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 1004, m_wndSpin3);
	DDX_Control(pDX, 1002, m_wndSpin2);
	DDX_Control(pDX, 1001, m_wndSpin1);
	DDX_Text(pDX, 1236, m_strX);
	DDX_Text(pDX, 1144, m_strY);
	DDX_Text(pDX, 1139, m_strZ);
}

BEGIN_MESSAGE_MAP(CRotateDlg, CDialog)
	ON_BN_CLICKED(3, OnApply)
	ON_NOTIFY(UDN_DELTAPOS, 1001, OnDeltaposSpin1)
	ON_NOTIFY(UDN_DELTAPOS, 1002, OnDeltaposSpin2)
	ON_NOTIFY(UDN_DELTAPOS, 1004, OnDeltaposSpin3)
END_MESSAGE_MAP()

void CRotateDlg::OnOK()
{
	OnApply();
	CDialog::OnOK();
}

void CRotateDlg::OnApply()
{
	UpdateData(TRUE);
	float f = (float)atof(m_strX);
	if (f != 0.0)
		Select_RotateAxis(0, f, true, false);
	f = (float)atof(m_strY);
	if (f != 0.0)
		Select_RotateAxis(1, f, true, false);
	f = (float)atof(m_strZ);
	if (f != 0.0)
		Select_RotateAxis(2, f, true, false);
}

BOOL CRotateDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	m_wndSpin1.SetRange(0, 359);
	m_wndSpin2.SetRange(0, 359);
	m_wndSpin3.SetRange(0, 359);
	return TRUE;
}

void CRotateDlg::OnDeltaposSpin1(NMHDR* pNMHDR, LRESULT* pResult)
{
	NM_UPDOWN* pNMUpDown = (NM_UPDOWN*)pNMHDR;
	Select_RotateAxis(0, (float)pNMUpDown->iDelta, true, false);
	*pResult = 0;
}

void CRotateDlg::OnDeltaposSpin2(NMHDR* pNMHDR, LRESULT* pResult)
{
	NM_UPDOWN* pNMUpDown = (NM_UPDOWN*)pNMHDR;
	Select_RotateAxis(1, (float)pNMUpDown->iDelta, true, false);
	*pResult = 0;
}

void CRotateDlg::OnDeltaposSpin3(NMHDR* pNMHDR, LRESULT* pResult)
{
	NM_UPDOWN* pNMUpDown = (NM_UPDOWN*)pNMHDR;
	Select_RotateAxis(2, (float)pNMUpDown->iDelta, true, false);
	*pResult = 0;
}

void CRotateDlg::ApplyNoPaint()
{
}
