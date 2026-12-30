#pragma once

#include "stdafx.h"

class CDlgCamera : public CDialog
{
public:
	CDlgCamera(CWnd* pParent = NULL);

	void setupFromCamera();

	enum { IDD = 181 };
	CScrollBar m_wndSegments;
	CListBox m_wndEvents;
	CComboBox m_wndSplines;
	CString m_strName;
	float m_fSeconds;
	BOOL m_trackCamera;
	int m_numSegments;
	int m_currentSegment;
	CString m_strType;
	int m_editPoints;

protected:
	virtual void DoDataExchange(CDataExchange* pDX);
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnBtnDeltarget();

	afx_msg void OnBtnAddevent();
	afx_msg void OnBtnAddtarget();
	afx_msg void OnSelchangeComboSplines();
	afx_msg void OnDestroy();
	afx_msg void OnApply();
	afx_msg void OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar);
	afx_msg void OnFileNew();
	afx_msg void OnFileOpen();
	afx_msg void OnFileSave();
	afx_msg void OnBtnDelevent();
	afx_msg void OnDblclkComboSplines();
	afx_msg void OnSelchangeListEvents();
	afx_msg void OnDblclkListEvents();
	afx_msg void OnTestcamera();
	afx_msg void OnBtnDeletepoints();
	afx_msg void OnBtnSelectall();
	afx_msg void OnRadioEditpoints();
	afx_msg void OnRadioAddPoints();

	DECLARE_MESSAGE_MAP()
};
