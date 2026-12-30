#include "stdafx.h"
#include "dlgcamera.h"
#include "DlgEvent.h"
#include "NameDlg.h"
#include "CameraTargetDlg.h"



extern idCameraDef *g_splineList;

class CMainFrame;

CDlgCamera g_dlgCamera;

void showCameraInspector()
{
	if (g_dlgCamera.GetSafeHwnd() == NULL)
	{
		g_dlgCamera.Create(CDlgCamera::IDD);
		CRect rct;
		LONG lSize = sizeof(rct);
		if (LoadRegistryInfo("Radiant::CameraInspector", &rct, &lSize))
		{
			g_dlgCamera.SetWindowPos(NULL, rct.left, rct.top, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
		}
		g_nUpdateBits = -1;
	}
	g_dlgCamera.ShowWindow(SW_SHOW);
	g_dlgCamera.setupFromCamera();
}

CDlgCamera::CDlgCamera(CWnd* pParent /*=NULL*/)
	: CDialog(CDlgCamera::IDD, pParent)
{
	m_strName = _T("");
	m_fSeconds = 0.0f;
	m_trackCamera = TRUE;
	m_numSegments = 0;
	m_currentSegment = 0;
	m_strType = _T("");
	m_editPoints = 0;
}
void CDlgCamera::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 1353, m_wndSegments);
	DDX_Control(pDX, 1299, m_wndEvents);
	DDX_Control(pDX, 1352, m_wndSplines);
	DDX_Text(pDX, 1351, m_strName);
	DDX_Text(pDX, 1354, m_fSeconds);
	DDX_Check(pDX, 1358, m_trackCamera);
	DDX_Text(pDX, 1360, m_numSegments);
	DDX_Text(pDX, 1355, m_currentSegment);
	DDX_Text(pDX, 1375, m_strType);
	DDX_Radio(pDX, 1370, m_editPoints);
}

BEGIN_MESSAGE_MAP(CDlgCamera, CDialog)
	ON_BN_CLICKED(1356, OnBtnAddevent)
	ON_BN_CLICKED(1076, OnBtnAddtarget)
	ON_BN_CLICKED(1357, OnBtnDelevent)
	ON_CBN_DBLCLK(1352, OnDblclkComboSplines)
	ON_CBN_SELCHANGE(1352, OnSelchangeComboSplines)
	ON_LBN_SELCHANGE(1299, OnSelchangeListEvents)
	ON_LBN_DBLCLK(1299, OnDblclkListEvents)
	ON_WM_DESTROY()
	ON_BN_CLICKED(119, OnApply)
	ON_WM_HSCROLL()
	ON_COMMAND(ID_FILE_NEW, OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ON_COMMAND(ID_FILE_SAVE, OnFileSave)
	ON_BN_CLICKED(122, OnTestcamera)
	ON_BN_CLICKED(1373, OnBtnDeletepoints)
	ON_BN_CLICKED(1377, OnBtnSelectall)
	ON_BN_CLICKED(1370, OnRadioEditpoints)
	ON_BN_CLICKED(1372, OnRadioAddPoints)
END_MESSAGE_MAP()

void CDlgCamera::OnBtnAddevent()
{
	CDlgEvent dlg;
	if (dlg.DoModal() == IDOK)
	{
		long n = (m_wndSegments.GetScrollPos() / 4) * 1000;
		g_splineList->addEvent((idCameraEvent::eventType)(dlg.m_event + 1), dlg.m_strParm, n);
		setupFromCamera();
	}
}

void CDlgCamera::OnBtnAddtarget()
{
	CCameraTargetDlg dlg;
	if (dlg.DoModal() == IDOK)
	{
		g_splineList->addTarget(dlg.m_strName, (idCameraPosition::positionType)dlg.m_nType);
		setupFromCamera();
		m_wndSplines.SetCurSel(g_splineList->numTargets());
		OnSelchangeComboSplines();
		OnRadioAddPoints();






	}
}

void CDlgCamera::OnBtnDelevent() {}
void CDlgCamera::OnBtnDeltarget() {}
void CDlgCamera::OnDblclkComboSplines() {}

void CDlgCamera::OnSelchangeComboSplines()
{
	UpdateData(TRUE);
	Select_SetMode((m_editPoints == 0) ? 9 : 8);





	g_qeglobals.d_numpoints = 0;
	g_qeglobals.d_num_move_points = 0;
	int i = m_wndSplines.GetCurSel();
	if (i > 0)
	{
		g_splineList->setActiveTarget(i - 1);
		g_qeglobals.selectObject = g_splineList->getActiveTarget(i - 1);
		g_splineList->startEdit(false);
	}
	else
	{
		g_splineList->startEdit(true);
		g_qeglobals.selectObject = g_splineList->getPositionObj();
	}
	m_wndSegments.SetScrollRange(0, g_splineList->getTotalTime() * 4.0);
	g_nUpdateBits = -1;
}

void CDlgCamera::OnSelchangeListEvents() {}
void CDlgCamera::OnDblclkListEvents() {}

void CDlgCamera::setupFromCamera()
{
	if (m_wndSplines.GetSafeHwnd())
	{
		int i;
		idStr str;
		m_strName = g_splineList->getName();
		m_strType = g_splineList->getPositionObj()->typeStr();
		m_wndSplines.ResetContent();
		m_wndSplines.AddString("Path");
		for (i = 0; i < g_splineList->numTargets(); i++)
		{
			m_wndSplines.AddString(g_splineList->getActiveTarget(i)->getName());
		}
		m_wndSplines.SetCurSel(0);
		m_fSeconds = g_splineList->getBaseTime();
		m_wndSegments.SetScrollRange(0, g_splineList->getTotalTime() * 4.0);
		m_wndEvents.ResetContent();
		for (i = 0; i < g_splineList->numEvents(); i++)
		{
			str = va("%s\t%s", g_splineList->getEvent(i)->typeStr(), g_splineList->getEvent(i)->getParam());
			m_wndEvents.AddString(str);
		}
	}
	g_splineList->startEdit(true);
	UpdateData(FALSE);
}

BOOL CDlgCamera::OnInitDialog()
{
	CDialog::OnInitDialog();
	setupFromCamera();
	return TRUE;
}

void CDlgCamera::OnOK()
{
	g_dlgCamera.ShowWindow(SW_HIDE);
	int old = g_qeglobals.d_select_mode;
	g_qeglobals.d_select_mode = 0;
	if (old == 0xb)
		CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
	else if (old == 0xa)
		SoftSelect_EndPaint();
	g_qeglobals.selectObject = NULL;
	g_splineList->stopEdit();
	g_nUpdateBits = -1;
}

void CDlgCamera::OnDestroy()
{
	if (GetSafeHwnd())
	{
		CRect rct;
		GetWindowRect(rct);
		SaveRegistryInfo("Radiant::CameraInspector", &rct, sizeof(rct));
	}
	CDialog::OnDestroy();
	g_nUpdateBits = -1;
}

void CDlgCamera::OnApply()
{
	UpdateData(TRUE);
	g_splineList->setBaseTime(m_fSeconds);
	g_splineList->setName(m_strName);
	g_splineList->buildCamera();
	m_wndSegments.SetScrollRange(0, g_splineList->getTotalTime() * 4.0);
}

void CDlgCamera::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
	int max = g_splineList->getTotalTime() * 4;
	if (max == 0)
	{
		max = 1;
	}
	int n = pScrollBar->GetScrollPos();
	switch (nSBCode)
	{
	case SB_LINEUP:
		n--;
		break;
	case SB_LINEDOWN:
		n++;
		break;
	case SB_PAGEUP:
		n -= (float)max * 0.10;
		break;
	case SB_PAGEDOWN:
		n += (float)max * 0.10;
		break;
	case SB_THUMBPOSITION:
		n = nPos;
		break;
	case SB_THUMBTRACK:
		n = nPos;
	}
	pScrollBar->SetScrollPos(n);
	if (m_trackCamera)
	{
		float p = (float)n / max;
		p *= g_splineList->getTotalTime() * 1000;
		g_splineList->startCamera(0);
		g_splineList->buildCamera();
		float dir[3] = {0};
		float fov;
		g_splineList->getCameraInfo(p, g_pParentWnd->GetCamera()->Camera().origin, dir, &fov);
		g_pParentWnd->GetCamera()->Camera().angles[1] = atan2(dir[1], dir[0]) * 180 / 3.14159;
		g_pParentWnd->GetCamera()->Camera().angles[0] = asin(dir[2]) * 180 / 3.14159;
	}
	UpdateData(FALSE);
	g_nUpdateBits |= 3;
}

void CDlgCamera::OnFileNew()
{
	g_splineList->clear();
	g_qeglobals.selectObject = g_splineList->getPositionObj();
	setupFromCamera();
	g_nUpdateBits = -1;
}

void CDlgCamera::OnFileOpen()
{
	CNameDlg dlg("Open Camera File");
	if (dlg.DoModal() == IDOK)
	{
		g_splineList->clear();
		g_qeglobals.selectObject = g_splineList->getPositionObj();
		g_splineList->load(va("cameras/%s.camera", (const char *)dlg.m_strName));
		setupFromCamera();
		g_nUpdateBits = -1;
	}
}

void CDlgCamera::OnFileSave()
{
	CNameDlg dlg("Save Camera File");
	if (dlg.DoModal() == IDOK)
	{
		g_splineList->save(va("cameras/%s.camera", (const char *)dlg.m_strName));
	}
}

void CDlgCamera::OnTestcamera() {}
void CDlgCamera::OnBtnDeletepoints() {}
void CDlgCamera::OnBtnSelectall() {}

void CDlgCamera::OnRadioEditpoints()
{
	UpdateData(TRUE);
	Select_SetMode(9);





}

void CDlgCamera::OnRadioAddPoints()
{
	UpdateData(TRUE);
	Select_SetMode(8);





}
