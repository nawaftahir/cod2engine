#include "stdafx.h"
#include "EffectsEdShared.h"
#include "OriginDlg.h"

#include "GfxInterface.h"

OriginDlg::OriginDlg(CWnd *pParent) // original name unknown
	: CDialog(0xc0, pParent)
{
	m_x = 0.0f;
	m_y = 0.0f;
	m_z = 0.0f;
}

void OriginDlg::ApplyOrigin() // original name unknown
{
	GetEffectPlay()->SetSpawnOrigin(m_x, m_y, m_z);
	Gfx_ViewChanged();
}

void OriginDlg::DoDataExchange(CDataExchange *pDX)
{
	DDX_Text(pDX, 0x4c2, m_x);
	DDX_Text(pDX, 0x4c3, m_y);
	DDX_Text(pDX, 0x4c4, m_z);
}

BEGIN_MESSAGE_MAP(OriginDlg, CDialog)
	ON_COMMAND(IDOK, OnOkButton)
	ON_COMMAND(0x4d9, OnApply)
	ON_COMMAND(0x4da, OnResetOrigin)
END_MESSAGE_MAP()

void OriginDlg::OnOkButton()
{
	UpdateData(TRUE);
	GetEffectPlay()->SetSpawnOrigin(m_x, m_y, m_z);
	Gfx_ViewChanged();
	OnOK();
}

void OriginDlg::OnApply() // original name unknown
{
	UpdateData(TRUE);
	GetEffectPlay()->SetSpawnOrigin(m_x, m_y, m_z);
	Gfx_ViewChanged();
}

void OriginDlg::OnResetOrigin() // original name unknown
{
	m_x = 0.0f;
	m_y = 0.0f;
	m_z = 0.0f;
	UpdateData(FALSE);
}
