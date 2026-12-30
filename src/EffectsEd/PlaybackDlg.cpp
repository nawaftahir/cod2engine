#include "stdafx.h"
#include "EffectsEdShared.h"
#include <math.h>
#include "PlaybackDlg.h"

void PlaybackDlg::LoadSettings() // original name unknown
{
	switch (GetEffectPlay()->GetRepeatMode())
	{
	case 0:
		m_mode = 0;
		break;
	case 1:
		m_mode = 1;
		break;
	case 2:
		m_mode = 2;
		break;
	}
	m_playDuration = GetEffectPlay()->GetPlayDuration();
	m_perframeRespawn = GetEffectPlay()->GetPerframeRespawn();
	m_repeatRate = GetEffectPlay()->GetRepeatRate();
	m_animateSpawnPoint = GetEffectPlay()->GetAnimateSpawnPoint();
	GetEffectPlay()->GetSpawnVelocity(&m_x, &m_y, &m_z);
	m_spawnResetDuration = GetEffectPlay()->GetSpawnResetDuration();
}

void PlaybackDlg::SaveSettings() // original name unknown
{
	switch (m_mode)
	{
	case 0:
		GetEffectPlay()->SetRepeatMode(0);
		break;
	case 1:
		GetEffectPlay()->SetRepeatMode(1);
		break;
	case 2:
		GetEffectPlay()->SetRepeatMode(2);
		break;
	}
	GetEffectPlay()->SetPlayDuration(m_playDuration);
	GetEffectPlay()->SetPerframeRespawn(m_perframeRespawn != 0);
	GetEffectPlay()->SetRepeatRate(m_repeatRate);
	GetEffectPlay()->SetAnimateSpawnPoint(m_animateSpawnPoint != 0);
	GetEffectPlay()->SetSpawnVelocity(m_x, m_y, m_z);
	GetEffectPlay()->SetSpawnResetDuration(m_spawnResetDuration);
}

BEGIN_MESSAGE_MAP(PlaybackDlg, CDialog)
	ON_BN_CLICKED(0x49e, OnPlayOnce)
	ON_BN_CLICKED(0x49f, OnRepeatUntilStopped)
	ON_BN_CLICKED(0x4a0, OnRepeatForSeconds)
	ON_BN_CLICKED(0x4a6, OnUpdateControls)
	ON_BN_CLICKED(0x4a7, OnUpdateControls)
	ON_EN_CHANGE(0x4a1, OnUpdateControls)
	ON_COMMAND(0x806e, OnChangeRepeatRate)
	ON_COMMAND(0x806f, OnChangeRepeatFrequency)
	ON_WM_HSCROLL()
END_MESSAGE_MAP()

void PlaybackDlg::InitSpinEdit(NumRangeEdit *edit, Spin *spin, UINT id, int decimals, float scale, int min, int max)
{
	edit->SubclassDlgItem(id, this);
	spin->Create(WS_CHILD | WS_VISIBLE | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS, CRect(0, 0, 0, 0), this, 0);
	spin->SetBuddy(edit);
	edit->SetMinMax((float)min, (float)max);
	edit->SetDecimals(decimals);
	edit->SetWrap(false);
	spin->SetRange32(min, max);
	spin->SetScale(scale);
}

PlaybackDlg::PlaybackDlg(CWnd *pParent) // original name unknown
	: CDialog(188, pParent)
{
	m_mode = -1;
	m_playDuration = 0.0f;
	m_perframeRespawn = FALSE;
	m_repeatRate = 0.0f;
	m_animateSpawnPoint = FALSE;
	m_x = 0.0f;
	m_y = 0.0f;
	m_z = 0.0f;
	m_spawnResetDuration = 0.0f;
}

void PlaybackDlg::EnableControls(int mode, bool perframeRespawn, bool animateSpawnPoint, float a, float b) // original name unknown
{
	bool enable = mode == 1 || mode == 2;
	GetDlgItem(0x4a1)->EnableWindow(mode == 2);
	GetDlgItem(0x4ad)->EnableWindow(enable);
	GetDlgItem(0x4a6)->EnableWindow(enable);
	GetDlgItem(0x4ae)->EnableWindow(enable && !perframeRespawn);
	GetDlgItem(0x4a2)->EnableWindow(enable && !perframeRespawn);
	GetDlgItem(0x4a3)->EnableWindow(enable && !perframeRespawn);
	GetDlgItem(0x4af)->EnableWindow(enable && !perframeRespawn);
	GetDlgItem(0x4a4)->EnableWindow(enable && !perframeRespawn);
	GetDlgItem(0x4a5)->EnableWindow(enable && !perframeRespawn);
	GetDlgItem(0x4b0)->EnableWindow(mode == 2 && !perframeRespawn);
	GetDlgItem(0x4b1)->EnableWindow(mode == 2 && !perframeRespawn);
	GetDlgItem(0x4b2)->EnableWindow(enable);
	GetDlgItem(0x4a7)->EnableWindow(enable);
	GetDlgItem(0x4b3)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4b4)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4a9)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4b5)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4aa)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4b6)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4ab)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4b7)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4ac)->EnableWindow(enable && animateSpawnPoint);
	GetDlgItem(0x4b8)->EnableWindow(enable && animateSpawnPoint);
	if (mode == 2 && !perframeRespawn)
	{
		float ratio = 0.0f;
		if (a > 0.0f && b > 0.0f)
			ratio = a / b;
		CString text;
		text.Format("%d", (int)ceil(ratio));
		GetDlgItem(0x4b1)->SetWindowText(text);
	}
	else
	{
		GetDlgItem(0x4b1)->SetWindowText("n/a");
	}
}

void PlaybackDlg::OnPlayOnce() // original name unknown
{
	bool perframeRespawn = ((CButton *)GetDlgItem(0x4a6))->GetCheck() == 1;
	bool animateSpawnPoint = ((CButton *)GetDlgItem(0x4a7))->GetCheck() == 1;
	((CButton *)GetDlgItem(0x49e))->SetCheck(1);
	((CButton *)GetDlgItem(0x49f))->SetCheck(0);
	((CButton *)GetDlgItem(0x4a0))->SetCheck(0);
	EnableControls(0, perframeRespawn, animateSpawnPoint, m_edit0.GetNumber(), m_edit5.GetValue());
}

void PlaybackDlg::OnRepeatUntilStopped() // original name unknown
{
	bool perframeRespawn = ((CButton *)GetDlgItem(0x4a6))->GetCheck() == 1;
	bool animateSpawnPoint = ((CButton *)GetDlgItem(0x4a7))->GetCheck() == 1;
	((CButton *)GetDlgItem(0x49e))->SetCheck(0);
	((CButton *)GetDlgItem(0x49f))->SetCheck(1);
	((CButton *)GetDlgItem(0x4a0))->SetCheck(0);
	EnableControls(1, perframeRespawn, animateSpawnPoint, m_edit0.GetNumber(), m_edit5.GetValue());
}

void PlaybackDlg::OnRepeatForSeconds() // original name unknown
{
	bool perframeRespawn = ((CButton *)GetDlgItem(0x4a6))->GetCheck() == 1;
	bool animateSpawnPoint = ((CButton *)GetDlgItem(0x4a7))->GetCheck() == 1;
	((CButton *)GetDlgItem(0x49e))->SetCheck(0);
	((CButton *)GetDlgItem(0x49f))->SetCheck(0);
	((CButton *)GetDlgItem(0x4a0))->SetCheck(1);
	EnableControls(2, perframeRespawn, animateSpawnPoint, m_edit0.GetNumber(), m_edit5.GetValue());
}

void PlaybackDlg::OnUpdateControls() // original name unknown
{
	bool perframeRespawn = ((CButton *)GetDlgItem(0x4a6))->GetCheck() == 1;
	bool animateSpawnPoint = ((CButton *)GetDlgItem(0x4a7))->GetCheck() == 1;
	int mode;
	if (((CButton *)GetDlgItem(0x49e))->GetCheck() == 1)
		mode = 0;
	else if (((CButton *)GetDlgItem(0x49f))->GetCheck() == 1)
		mode = 1;
	else if (((CButton *)GetDlgItem(0x4a0))->GetCheck() == 1)
		mode = 2;
	else
		mode = -1;
	EnableControls(mode, perframeRespawn, animateSpawnPoint, m_edit0.GetNumber(), m_edit5.GetValue());
}

void PlaybackDlg::UpdateTotalRepetitions(float b) // original name unknown
{
	bool perframeRespawn = ((CButton *)GetDlgItem(0x4a6))->GetCheck() == 1;
	if (((CButton *)GetDlgItem(0x49e))->GetCheck() != 1
		&& ((CButton *)GetDlgItem(0x49f))->GetCheck() != 1
		&& ((CButton *)GetDlgItem(0x4a0))->GetCheck() == 1 && !perframeRespawn)
	{
		float ratio = 0.0f;
		float a = m_edit0.GetNumber();
		if (a > 0.0f && b > 0.0f)
			ratio = a / b;
		CString text;
		text.Format("%d", (int)ceil(ratio));
		GetDlgItem(0x4b1)->SetWindowText(text);
		return;
	}
	GetDlgItem(0x4b1)->SetWindowText("n/a");
}

void PlaybackDlg::OnChangeRepeatRate() // original name unknown
{
	float value = m_edit5.GetValue();
	if (value > 0.0f)
	{
		float inverse = 1.0f / value;
		m_edit6.SetValue(inverse);
		m_slider0.SetPos((int)(log10(value) * 500.0 + 650.515));
		m_slider1.SetPos((int)(log10(inverse) * 500.0 + 349.485));
		UpdateTotalRepetitions(value);
	}
}

void PlaybackDlg::OnChangeRepeatFrequency() // original name unknown
{
	float value = m_edit6.GetValue();
	if (value > 0.0f)
	{
		float inverse = 1.0f / value;
		m_edit5.SetValue(inverse);
		m_slider1.SetPos((int)(log10(value) * 500.0 + 650.515));
		m_slider0.SetPos((int)(log10(inverse) * 500.0 + 349.485));
		UpdateTotalRepetitions(inverse);
	}
}

void PlaybackDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	float value;
	float inverse;
	switch (pScrollBar->GetDlgCtrlID())
	{
	case 0x4a3:
	{
		value = (float)pow(10.0, (m_slider0.GetPos() - 650.515) * 0.002);
		if (value > 0.0f)
		{
			inverse = 1.0f / value;
			m_edit5.SetValue(value);
			m_edit6.SetValue(inverse);
			m_slider1.SetPos((int)(log10(inverse) * 500.0 + 349.485));
			UpdateTotalRepetitions(value);
		}
		break;
	}
	case 0x4a5:
	{
		value = (float)pow(10.0, (m_slider1.GetPos() - 349.485) * 0.002);
		if (value > 0.0f)
		{
			inverse = 1.0f / value;
			m_edit6.SetValue(value);
			m_edit5.SetValue(inverse);
			m_slider0.SetPos((int)(log10(inverse) * 500.0 + 650.515));
			UpdateTotalRepetitions(inverse);
		}
		break;
	}
	default:
		CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
		break;
	}
}

void PlaybackDlg::DoDataExchange(CDataExchange *pDX)
{
	DDX_Radio(pDX, 0x49e, m_mode);
	DDX_Text(pDX, 0x4a1, m_playDuration);
	DDX_Check(pDX, 0x4a6, m_perframeRespawn);
	DDX_Text(pDX, 0x4a2, m_repeatRate);
	DDX_Check(pDX, 0x4a7, m_animateSpawnPoint);
	DDX_Text(pDX, 0x4a9, m_x);
	DDX_Text(pDX, 0x4aa, m_y);
	DDX_Text(pDX, 0x4ab, m_z);
	DDX_Text(pDX, 0x4ac, m_spawnResetDuration);
	if (!pDX->m_bSaveAndValidate)
	{
		((CButton *)GetDlgItem(0x49e))->SetCheck(m_mode == 0);
		((CButton *)GetDlgItem(0x49f))->SetCheck(m_mode == 1);
		((CButton *)GetDlgItem(0x4a0))->SetCheck(m_mode == 2);
		EnableControls(m_mode, m_perframeRespawn != 0, m_animateSpawnPoint != 0, m_playDuration, m_repeatRate);
	}
}

BOOL PlaybackDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	InitSpinEdit(&m_edit0, &m_spin0, 0x4a1, 2, 1.0f, 0, 0x7fffffff);
	InitSpinEdit(&m_edit1, &m_spin1, 0x4a9, 2, 1.0f, 0x80000000, 0x7fffffff);
	InitSpinEdit(&m_edit2, &m_spin2, 0x4aa, 2, 1.0f, 0x80000000, 0x7fffffff);
	InitSpinEdit(&m_edit3, &m_spin3, 0x4ab, 2, 1.0f, 0x80000000, 0x7fffffff);
	InitSpinEdit(&m_edit4, &m_spin4, 0x4ac, 2, 1.0f, 0, 0x7fffffff);

	float value = GetEffectPlay()->GetRepeatRate();
	float inverse;
	if (value > 0.0f)
	{
		inverse = 1.0f / value;
	}
	else
	{
		value = 0.0f;
		inverse = 0.0f;
	}
	m_edit5.SubclassDlgItem(0x4a2, this);
	m_edit6.SubclassDlgItem(0x4a4, this);
	m_edit5.SetCommandId(0x806e);
	m_edit6.SetCommandId(0x806f);
	m_edit5.SetDecimals(3);
	m_edit6.SetDecimals(3);
	m_edit5.SetValue(value);
	m_edit6.SetValue(inverse);
	m_slider0.SubclassDlgItem(0x4a3, this);
	m_slider1.SubclassDlgItem(0x4a5, this);
	m_slider0.SetRange(0, 1000);
	m_slider1.SetRange(0, 1000);
	m_slider0.ClearTics();
	m_slider1.ClearTics();
	m_slider0.SetPos((int)((log10(value) * 500.0) + 650.515));
	m_slider1.SetPos((int)(log10(inverse) * 500.0 + 349.485));

	float step = 0.01f;
	float tic = 0.06f;
	do
	{
		m_slider0.SetTic((int)(log10(tic) * 500.0 + 650.515));
		if (tic >= step * 10.0f)
			step *= 10.0f;
		tic += step;
	} while (tic < 5.0);
	step = 0.1f;
	tic = 0.3f;
	do
	{
		m_slider1.SetTic((int)(log10(tic) * 500.0 + 349.485));
		if (tic >= step * 10.0f)
			step *= 10.0f;
		tic += step;
	} while (tic < 20.0);
	OnUpdateControls();
	return TRUE;
}
