#pragma once
#include "NumEdit.h"
#include "Spin.h"
#include "PositiveNumEdit.h"

// "Playback Settings" dialog (IDD 188)
class PlaybackDlg : public CDialog
{
public:
	PlaybackDlg(CWnd *pParent = NULL);
	void LoadSettings();
	void SaveSettings();
	void InitSpinEdit(NumRangeEdit *edit, Spin *spin, UINT id, int decimals, float scale, int min, int max);
	void EnableControls(int mode, bool perframeRespawn, bool animateSpawnPoint, float a, float b);
	void UpdateTotalRepetitions(float b);

	int m_mode;
	float m_playDuration;
	BOOL m_perframeRespawn;
	float m_repeatRate;
	BOOL m_animateSpawnPoint;
	float m_x;
	float m_y;
	float m_z;
	float m_spawnResetDuration;
	NumRangeEdit m_edit0;
	Spin m_spin0;
	NumRangeEdit m_edit1;
	Spin m_spin1;
	NumRangeEdit m_edit2;
	Spin m_spin2;
	NumRangeEdit m_edit3;
	Spin m_spin3;
	NumRangeEdit m_edit4;
	Spin m_spin4;
	PositiveNumEdit m_edit5;
	CSliderCtrl m_slider0;
	PositiveNumEdit m_edit6;
	CSliderCtrl m_slider1;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual BOOL OnInitDialog();
	afx_msg void OnPlayOnce();
	afx_msg void OnRepeatUntilStopped();
	afx_msg void OnRepeatForSeconds();
	afx_msg void OnUpdateControls();
	afx_msg void OnChangeRepeatRate();
	afx_msg void OnChangeRepeatFrequency();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	DECLARE_MESSAGE_MAP()
};
