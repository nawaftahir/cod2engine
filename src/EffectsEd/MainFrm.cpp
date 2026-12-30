#include "stdafx.h"
#include "../src/universal/assertive.h"
#include "EffectsEdShared.h"
#include "../src/EffectsCore/FxTemplate.h"
#include "../src/EffectsCore/CEffectSegment.h"
#include "EffectsEdListView.h"
#include "EffectsEdFormView.h"
#include "EffectsEdView.h"
#include "MainFrm.h"

#include "EffectsEdRegistry.h"
#include "EkMFCUtils.h"
#include "GamePathDlg.h"
#include "GfxInterface.h"
#include "MiscScene.h"
#include "../src/universal/com_files.h"
#include "Clipboard.h"
#include "EffectsEd.h"

#include "OriginDlg.h"
#include "PlaybackDlg.h"

IMPLEMENT_DYNCREATE(MainFrame, CFrameWnd)

BEGIN_MESSAGE_MAP(MainFrame, CFrameWnd)
	ON_WM_CREATE()
	ON_COMMAND(32785, OnScreenshot)
	ON_COMMAND(32786, OnScreenshotClipboard)
	ON_COMMAND(ID_EDIT_COPY, OnEditCopy)
	ON_COMMAND(32804, OnBackgroundColor)
	ON_COMMAND(32816, OnReloadAssets)
	ON_COMMAND(32819, OnResetView)
	ON_COMMAND(32843, OnNewSegment)
	ON_COMMAND(32844, OnDeleteSegment)
	ON_UPDATE_COMMAND_UI(32844, OnUpdateDeleteSegment)
	ON_COMMAND(32847, OnPause)
	ON_UPDATE_COMMAND_UI(32847, OnUpdatePause)
	ON_COMMAND(32852, OnPlay)
	ON_UPDATE_COMMAND_UI(32852, OnUpdatePlay)
	ON_COMMAND(32848, OnStop)
	ON_UPDATE_COMMAND_UI(32848, OnUpdateStop)
	ON_COMMAND(32850, OnOrientSideways)
	ON_UPDATE_COMMAND_UI(32850, OnUpdateOrientSideways)
	ON_COMMAND(32849, OnOrientUp)
	ON_UPDATE_COMMAND_UI(32849, OnUpdateOrientUp)
	ON_COMMAND(32851, OnOrientDown)
	ON_UPDATE_COMMAND_UI(32851, OnUpdateOrientDown)
	ON_COMMAND(32853, OnSegmentEnabled)
	ON_UPDATE_COMMAND_UI(32853, OnUpdateSegmentEnabled)
	ON_COMMAND_EX(59392, OnBarCheck)
	ON_UPDATE_COMMAND_UI(59392, OnUpdateControlBarMenu)
	ON_COMMAND(32861, OnPlaybackSettings)
	ON_UPDATE_COMMAND_UI(32861, OnUpdatePlaybackSettings)
	ON_COMMAND(32862, OnDrawAxes)
	ON_UPDATE_COMMAND_UI(32862, OnUpdateDrawAxes)
	ON_COMMAND(32784, OnDrawWindVector)
	ON_UPDATE_COMMAND_UI(32784, OnUpdateDrawWindVector)
	ON_COMMAND(32867, OnSetDefaultGamePath)
	ON_COMMAND(32869, OnDrawRoom)
	ON_UPDATE_COMMAND_UI(32869, OnUpdateDrawRoom)
	ON_COMMAND(32870, OnDrawWireframe)
	ON_UPDATE_COMMAND_UI(32870, OnUpdateDrawWireframe)
	ON_COMMAND(32871, OnWallColor)
	ON_UPDATE_COMMAND_UI(32872, OnUpdateEffectTextured)
	ON_COMMAND(32872, OnEffectTextured)
	ON_UPDATE_COMMAND_UI(32875, OnUpdateEffectWireframe)
	ON_COMMAND(32875, OnEffectWireframe)
	ON_UPDATE_COMMAND_UI(32877, OnUpdateEditWarnings)
	ON_COMMAND(32877, OnEditWarnings)
	ON_UPDATE_COMMAND_UI(32880, OnUpdatePlaybackDefaultRepeat)
	ON_COMMAND(32880, OnPlaybackDefaultRepeat)
	ON_WM_CLOSE()
	ON_COMMAND(32881, OnEffectOverdraw)
	ON_UPDATE_COMMAND_UI(32881, OnUpdateEffectOverdraw)
	ON_COMMAND(32883, OnWallNoTexture)
	ON_UPDATE_COMMAND_UI(32883, OnUpdateWallNoTexture)
	ON_COMMAND(32884, OnWallBrick)
	ON_UPDATE_COMMAND_UI(32884, OnUpdateWallBrick)
	ON_COMMAND(32885, OnWallDirt)
	ON_UPDATE_COMMAND_UI(32885, OnUpdateWallDirt)
	ON_COMMAND(32886, OnWallStucco)
	ON_UPDATE_COMMAND_UI(32886, OnUpdateWallStucco)
	ON_COMMAND_EX(32854, OnBarCheck)
	ON_UPDATE_COMMAND_UI(32854, OnUpdateControlBarMenu)
	ON_COMMAND_EX(32863, OnBarCheck)
	ON_UPDATE_COMMAND_UI(32863, OnUpdateControlBarMenu)
	ON_COMMAND_EX(32855, OnBarCheck)
	ON_UPDATE_COMMAND_UI(32855, OnUpdateControlBarMenu)
	ON_COMMAND(1221, OnSpawnOrigin)
	ON_UPDATE_COMMAND_UI(ID_EDIT_COPY, OnUpdateEditCopy)
	ON_UPDATE_COMMAND_UI(32871, OnUpdateWallColor)
END_MESSAGE_MAP()

extern const char *const g_regMainFrameSaveWindow = "MainFrame SaveWindow";
extern const char *const g_regMainFrameShow = "MainFrame Show";
extern const char *const g_regMainFrameFlags = "MainFrame Flags";
extern const char *const g_regMainFrameMinX = "MainFrame MinX";
extern const char *const g_regMainFrameMinY = "MainFrame MinY";
extern const char *const g_regMainFrameMaxX = "MainFrame MaxX";
extern const char *const g_regMainFrameMaxY = "MainFrame MaxY";
extern const char *const g_regMainFrameLeft = "MainFrame Left";
extern const char *const g_regMainFrameTop = "MainFrame Top";
extern const char *const g_regMainFrameRight = "MainFrame Right";
extern const char *const g_regMainFrameBottom = "MainFrame Bottom";
extern const char *const g_regMainFrameSplitLR = "MainFrame SplitLR";
extern const char *const g_regMainFrameSplitTB = "MainFrame SplitTB";
extern const char *const g_regMainFrameEditWarnings = "MainFrame EditWarnings";

static UINT indicators[] =
{
	ID_SEPARATOR,
	ID_SEPARATOR,
	ID_SEPARATOR,
	ID_SEPARATOR,
	ID_SEPARATOR,
	ID_INDICATOR_CAPS,
	ID_INDICATOR_NUM,
	ID_INDICATOR_SCRL,
};

bool g_editWarnings = true;
const char *g_regPlaybackDefaultRepeat = "Playback DefaultRepeat";
bool g_playbackDefaultRepeat = true;

MainFrame::MainFrame()
{
}

MainFrame::~MainFrame()
{
}

void SetStatusText(const char *text) // original name unknown
{
	MainFrame *frame = (MainFrame *)AfxGetMainWnd();
	if (frame)
		frame->SetStatusText(text);
}

void MainFrame::SetStatusText(const char *text)
{
	if (this && gbMainFrameInitialised)
		m_wndStatusBar.SetWindowText(text && *text ? text : "Ready");
}

int MainFrame::CreateToolBars() // original name unknown
{
	if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 0, 0, 0), AFX_IDW_TOOLBAR)
		|| !m_wndToolBar.LoadToolBar(128))
		return -1;
	if (!m_wndToolBar2.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 0, 0, 0), 32854)
		|| !m_wndToolBar2.LoadToolBar(155))
		return -1;
	if (!m_wndToolBar3.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 0, 0, 0), 32855))
		return -1;
	if (!m_wndToolBar4.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP | CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC, CRect(0, 0, 0, 0), 32863))
		return -1;
	return 0;
}

void MainFrame::SizeStatusPanes() // original name unknown
{
	UINT nID;
	UINT nStyle;
	int cxWidth;
	CRect rect;

	CDC *pDC = m_wndStatusBar.GetDC();
	pDC->SelectObject(m_wndStatusBar.GetFont());

	m_wndStatusBar.GetPaneInfo(1, nID, nStyle, cxWidth);
	pDC->DrawText(va("Active: %d", 9999), -1, &rect, DT_CALCRECT | DT_SINGLELINE);
	m_wndStatusBar.SetPaneInfo(1, nID, nStyle, rect.Width());

	m_wndStatusBar.GetPaneInfo(2, nID, nStyle, cxWidth);
	pDC->DrawText(va("Drawn: %d", 9999), -1, &rect, DT_CALCRECT | DT_SINGLELINE);
	m_wndStatusBar.SetPaneInfo(2, nID, nStyle, rect.Width());

	m_wndStatusBar.GetPaneInfo(3, nID, nStyle, cxWidth);
	pDC->DrawText(va("Scheduled: %d", 9999), -1, &rect, DT_CALCRECT | DT_SINGLELINE);
	m_wndStatusBar.SetPaneInfo(3, nID, nStyle, rect.Width());

	m_wndStatusBar.GetPaneInfo(4, nID, nStyle, cxWidth);
	pDC->DrawText(va("Marks: %d", 9999), -1, &rect, DT_CALCRECT | DT_SINGLELINE);
	m_wndStatusBar.SetPaneInfo(4, nID, nStyle, rect.Width());

	m_wndStatusBar.ReleaseDC(pDC);
}

void MainFrame::DockBars() // original name unknown
{
	m_wndToolBar.SetHeight(30);
	m_wndToolBar2.SetHeight(30);
	m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
	EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndToolBar);
	m_wndToolBar4.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBar(&m_wndToolBar4);
	m_wndToolBar2.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBarNextTo(&m_wndToolBar2, &m_wndToolBar, AFX_IDW_DOCKBAR_TOP);
	m_wndToolBar3.EnableDocking(CBRS_ALIGN_ANY);
	DockControlBarNextTo(&m_wndToolBar3, &m_wndToolBar2, AFX_IDW_DOCKBAR_TOP);
}

int MainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CFrameWnd::OnCreate(lpCreateStruct) == -1)
		return -1;
	if (CreateToolBars() == -1)
		return -1;
	if (!m_wndStatusBar.Create(this) || !m_wndStatusBar.SetIndicators(indicators, sizeof(indicators) / sizeof(UINT)))
		return -1;
	SizeStatusPanes();
	DockBars();
	SetIcon(LoadIcon(AfxGetInstanceHandle(), MAKEINTRESOURCE(128)), FALSE);
	return 0;
}

BOOL MainFrame::PreCreateWindow(CREATESTRUCT &cs)
{
	if (!CFrameWnd::PreCreateWindow(cs))
		return FALSE;
	return TRUE;
}

int MainFrame::LoadWindowPlacement() // original name unknown
{
	WINDOWPLACEMENT wp;
	WINDOWPLACEMENT saved;

	wp.length = sizeof(wp);
	GetWindowPlacement(&wp);
	saved = wp;

	Registry_GetBool("MainFrame EditWarnings", (char *)&g_editWarnings);
	Registry_GetUInt("MainFrame Show", &saved.showCmd);
	Registry_GetUInt("MainFrame Flags", &saved.flags);
	Registry_GetLong("MainFrame MinX", &saved.ptMinPosition.x);
	Registry_GetLong("MainFrame MinY", &saved.ptMinPosition.y);
	Registry_GetLong("MainFrame MaxX", &saved.ptMaxPosition.x);
	Registry_GetLong("MainFrame MaxY", &saved.ptMaxPosition.y);
	Registry_GetLong("MainFrame Left", &saved.rcNormalPosition.left);
	Registry_GetLong("MainFrame Top", &saved.rcNormalPosition.top);
	Registry_GetLong("MainFrame Right", &saved.rcNormalPosition.right);
	Registry_GetLong("MainFrame Bottom", &saved.rcNormalPosition.bottom);

	CRect rect;
	CRect screen(0, 0, GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN));
	SystemParametersInfo(SPI_GETWORKAREA, 0, &screen, 0);

	rect = saved.rcNormalPosition;
	rect.NormalizeRect();
	saved.rcNormalPosition = rect;
	if (IntersectRect(&saved.rcNormalPosition, rect, screen))
	{
		if (rect != saved.rcNormalPosition)
		{
			if (rect.left < screen.left)
				rect.OffsetRect(screen.left - rect.left, 0);
			if (rect.right > screen.right)
				rect.OffsetRect(screen.right - rect.right, 0);
			if (rect.left < screen.left)
				rect.left = screen.left;
			if (rect.top < screen.top)
				rect.OffsetRect(0, screen.top - rect.top);
			if (rect.bottom > screen.bottom)
				rect.OffsetRect(0, screen.bottom - rect.bottom);
			if (rect.top < screen.top)
				rect.top = screen.top;
			saved.rcNormalPosition = rect;
		}
	}
	else
	{
		saved = wp;
	}

	if (saved.showCmd == SW_SHOWMINIMIZED)
	{
		if (wp.showCmd != SW_SHOWMINIMIZED)
			saved.showCmd = SW_RESTORE;
	}
	if (saved.showCmd != SW_SHOWMAXIMIZED && wp.showCmd == SW_SHOWMAXIMIZED)
	{
		saved.showCmd = wp.showCmd;
	}

	SetWindowPlacement(&saved);
	return saved.showCmd;
}

void MainFrame::SetSplitters() // original name unknown
{
	int cxLeft = 640;
	int cyTop = 480;

	Registry_GetInt("MainFrame SplitLR", &cxLeft);
	Registry_GetInt("MainFrame SplitTB", &cyTop);
	m_wndSplitterLR.SetColumnInfo(0, cxLeft, 0);
	m_wndSplitterTB.SetRowInfo(0, cyTop, 0);
}

void MainFrame::OnClose()
{
	SaveWindowPlacement();
	CFrameWnd::OnClose();
}

void MainFrame::SaveWindowPlacement() // original name unknown
{
	char save = 1;

	Registry_GetBool("MainFrame SaveWindow", &save);
	if (!save)
		return;

	Registry_SetBool("MainFrame SaveWindow", save);

	WINDOWPLACEMENT wp;
	wp.length = sizeof(wp);
	GetWindowPlacement(&wp);
	Registry_SetInt("MainFrame Show", wp.showCmd);
	Registry_SetInt("MainFrame Flags", wp.flags);
	Registry_SetInt("MainFrame MinX", wp.ptMinPosition.x);
	Registry_SetInt("MainFrame MinY", wp.ptMinPosition.y);
	Registry_SetInt("MainFrame MaxX", wp.ptMaxPosition.x);
	Registry_SetInt("MainFrame MaxY", wp.ptMaxPosition.y);
	Registry_SetInt("MainFrame Left", wp.rcNormalPosition.left);
	Registry_SetInt("MainFrame Top", wp.rcNormalPosition.top);
	Registry_SetInt("MainFrame Right", wp.rcNormalPosition.right);
	Registry_SetInt("MainFrame Bottom", wp.rcNormalPosition.bottom);

	int cxCur, cxMin, cyCur;
	m_wndSplitterLR.GetColumnInfo(0, cxCur, cxMin);
	m_wndSplitterTB.GetRowInfo(0, cyCur, cxMin);
	Registry_SetInt("MainFrame SplitLR", cxCur);
	Registry_SetInt("MainFrame SplitTB", cyCur);
}

BOOL MainFrame::OnBarCheck(UINT nID)
{
	CControlBar *pBar = GetControlBar(nID);
	if (pBar != NULL)
	{
		ShowControlBar(pBar, (pBar->GetStyle() & WS_VISIBLE) == 0, FALSE);
		return TRUE;
	}
	return FALSE;
}

void MainFrame::OnUpdateControlBarMenu(CCmdUI *pCmdUI)
{
	CControlBar *pBar = GetControlBar(pCmdUI->m_nID);
	if (pBar != NULL)
	{
		pCmdUI->SetCheck((pBar->GetStyle() & WS_VISIBLE) != 0);
		return;
	}
	pCmdUI->ContinueRouting();
}

void MainFrame::SetStatusCounts(int active, int scheduled, int drawn) // original name unknown
{
	m_wndStatusBar.SetPaneText(1, va("Active: %d", active));
	m_wndStatusBar.SetPaneText(2, va("Drawn: %d", drawn));
	m_wndStatusBar.SetPaneText(3, va("Scheduled: %d", scheduled));
}

void MainFrame::SetStatusMarks(int marks) // original name unknown
{
	m_wndStatusBar.SetPaneText(4, va("Marks: %d", marks));
}

BOOL MainFrame::OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext *pContext)
{
	if (!m_wndSplitterLR.CreateStatic(this, 1, 2, WS_CHILD | WS_VISIBLE))
		return FALSE;
	if (!m_wndSplitterTB.CreateStatic(&m_wndSplitterLR, 2, 1, WS_CHILD | WS_VISIBLE | WS_BORDER, m_wndSplitterLR.IdFromRowCol(0, 0)))
		return FALSE;
	if (!m_wndSplitterTB.CreateView(0, 0, RUNTIME_CLASS(EffectsEdView), CSize(0, 0), pContext))
		return FALSE;
	if (!m_wndSplitterTB.CreateView(1, 0, RUNTIME_CLASS(EffectsEdListView), CSize(0, 0), pContext))
		return FALSE;
	if (!m_wndSplitterLR.CreateView(0, 1, RUNTIME_CLASS(EffectsEdFormView), CSize(0, 0), pContext))
		return FALSE;
	SetSplitters();
	return TRUE;
}

void MainFrame::OnScreenshot() // original name unknown
{
	char filename[260];
	char format[] = "c:\\screenshot_%03d.bmp";
	CWaitCursor wait;
	int i;

	Scene_Frame();
	for (i = 0; i < 1000; i++)
	{
		sprintf(filename, format, i);
		if (!FS_FileExists(filename))
		{
			ScreenShot_Save(filename, "", -1, -1);
			break;
		}
	}
	if (i == 1000)
		ErrorBox(va("Couldn't find a free save slot! (tried %d slots)", 1000));
	m_wndSplitterLR.InvalidateRect(NULL, FALSE);
}

void MainFrame::OnScreenshotClipboard() // original name unknown
{
	void *data;
	unsigned int size;
	CWaitCursor wait;

	Scene_Frame();
	ScreenShot_Save(NULL, "", -1, -1);
	if (ClipBoard_GetDIB(&data, &size))
		ClipBoard_SendDIB(data, size);
	m_wndSplitterLR.InvalidateRect(NULL, FALSE);
}

void MainFrame::OnEditCopy()
{
	CEffectSegment *segment = NULL;
	CEffectSegment *copy = NULL;

	if (!gpListView->GetSelectedSegment(&segment))
		return;

	gpListView->NewSegment(segment->GetType());
	bool result = gpListView->GetSelectedSegment(&copy);
#line 601
	assert(result);
	PrimitiveTemplate *data = segment->GetPrim();
	data->CopyTo(copy->GetPrim());
	copy->SetName(va("Copy of %s", segment->GetName()));
	gpFormView->ShowSegment(copy, false);
	gpListView->OnUpdate(NULL, 0, NULL);
}

void MainFrame::OnBackgroundColor() // original name unknown
{
	BYTE rgb[3];
	for (int i = 0; i != 3; i++)
		rgb[i] = (BYTE)(AppVars.bgColor[i] * 255.0f);

	CColorDialog dlg(RGB(rgb[0], rgb[1], rgb[2]), CC_ANYCOLOR | CC_SOLIDCOLOR);
	if (dlg.DoModal() == IDOK)
	{
		COLORREF color = dlg.m_cc.rgbResult;
		AppVars.bgColor[0] = GetRValue(color) * (1.0f / 255.0f);
		AppVars.bgColor[1] = GetGValue(color) * (1.0f / 255.0f);
		AppVars.bgColor[2] = GetBValue(color) * (1.0f / 255.0f);
		AppVars.bgColor[3] = 0.0f;
		Registry_SetFloat(g_regBgColorR, AppVars.bgColor[0]);
		Registry_SetFloat(g_regBgColorG, AppVars.bgColor[1]);
		Registry_SetFloat(g_regBgColorB, AppVars.bgColor[2]);
		m_wndSplitterLR.InvalidateRect(NULL, FALSE);
	}
}

void MainFrame::OnWallColor() // original name unknown
{
}

void MainFrame::OnReloadAssets() // original name unknown
{
	Scene_ReloadAssets();
	m_wndSplitterLR.InvalidateRect(NULL, FALSE);
}

void MainFrame::OnResetView() // original name unknown
{
	Scene_ResetView();
	m_wndSplitterLR.InvalidateRect(NULL, FALSE);
}

void MainFrame::OnNewSegment() // original name unknown
{
	gpListView->NewSegment(-1);
}

void MainFrame::OnDeleteSegment() // original name unknown
{
	gpListView->DeleteSelectedSegment();
}

void MainFrame::OnUpdateDeleteSegment(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(gpListView->GetSelectedSegment(NULL));
}

void MainFrame::OnPause() // original name unknown
{
	GetEffectPlay()->TogglePause();
}

void MainFrame::OnUpdatePause(CCmdUI *pCmdUI) // original name unknown
{
	bool enable = GetEffectPlay()->CanPlay();
	pCmdUI->Enable(enable);
	pCmdUI->SetCheck(enable && GetEffectPlay()->IsPaused());
}

void MainFrame::OnPlay() // original name unknown
{
	if (GetEffectPlay()->IsPlaying() || gpFormView->ConfirmPlay())
		GetEffectPlay()->TogglePlay();
}

void MainFrame::OnUpdatePlay(CCmdUI *pCmdUI) // original name unknown
{
	bool enable = GetEffectPlay()->HasSegments();
	pCmdUI->Enable(enable);
	pCmdUI->SetCheck(enable && GetEffectPlay()->IsPlaying());
}

void MainFrame::OnStop() // original name unknown
{
	GetEffectPlay()->Stop();
}

void MainFrame::OnUpdateStop(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(GetEffectPlay()->IsActive());
}

void MainFrame::OnOrientSideways() // original name unknown
{
	GetEffectPlay()->SetAxis(1);
}

void MainFrame::OnUpdateOrientSideways(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(GetEffectPlay()->GetAxis() == 1);
}

void MainFrame::OnOrientUp() // original name unknown
{
	GetEffectPlay()->SetAxis(0);
}

void MainFrame::OnUpdateOrientUp(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(GetEffectPlay()->GetAxis() == 0);
}

void MainFrame::OnOrientDown() // original name unknown
{
	GetEffectPlay()->SetAxis(2);
}

void MainFrame::OnUpdateOrientDown(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(GetEffectPlay()->GetAxis() == 2);
}

void MainFrame::OnSegmentEnabled() // original name unknown
{
	CEffectSegment *segment;

	gpListView->GetSelectedSegment(&segment);
	if (segment)
		gpListView->ToggleSegmentEnabled(segment);
}

void MainFrame::OnUpdateSegmentEnabled(CCmdUI *pCmdUI) // original name unknown
{
	CEffectSegment *segment;

	pCmdUI->Enable(gpListView->GetSelectedSegment(&segment));
	if (segment)
		pCmdUI->SetCheck(segment->IsEnabled() != 0);
	else
		pCmdUI->SetCheck(0);
}

void MainFrame::OnPlaybackSettings() // original name unknown
{
	PlaybackDlg dlg;

	dlg.LoadSettings();
	if (dlg.DoModal() == IDOK)
		dlg.SaveSettings();
}

void MainFrame::OnUpdatePlaybackSettings(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
}

void MainFrame::OnDrawAxes() // original name unknown
{
	AppVars.drawAxes = !AppVars.drawAxes;
	Registry_SetBool(g_regDrawAxes, AppVars.drawAxes);
}

void MainFrame::OnUpdateDrawAxes(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(AppVars.drawAxes != 0);
}

void MainFrame::OnDrawWindVector() // original name unknown
{
	AppVars.drawWindVector = !AppVars.drawWindVector;
	Registry_SetBool(g_regDrawWindVector, AppVars.drawWindVector);
}

void MainFrame::OnUpdateDrawWindVector(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(AppVars.drawWindVector != 0);
}

void MainFrame::OnSetDefaultGamePath() // original name unknown
{
	GamePath_Change();
}

void MainFrame::OnDrawRoom() // original name unknown
{
	AppVars.drawRoom = !AppVars.drawRoom;
	Registry_SetBool(g_regDrawRoom, AppVars.drawRoom);
}

void MainFrame::OnUpdateDrawRoom(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(AppVars.drawRoom != 0);
}

void MainFrame::OnDrawWireframe() // original name unknown
{
	AppVars.drawWireframe = !AppVars.drawWireframe;
	Registry_SetBool(g_regDrawWireframe, AppVars.drawWireframe);
}

void MainFrame::OnUpdateDrawWireframe(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(AppVars.drawWireframe != 0);
}

void MainFrame::OnEffectTextured() // original name unknown
{
	AppVars.effectTextured = !AppVars.effectTextured;
	Registry_SetBool(g_regEffectTextured, AppVars.effectTextured);
}

void MainFrame::OnUpdateEffectTextured(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(!AppVars.effectOverdraw);
	pCmdUI->SetCheck(AppVars.effectTextured != 0);
}

void MainFrame::OnEffectWireframe() // original name unknown
{
	AppVars.effectWireframe = !AppVars.effectWireframe;
	Registry_SetBool(g_regEffectWireframe, AppVars.effectWireframe);
}

void MainFrame::OnUpdateEffectWireframe(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(!AppVars.effectOverdraw);
	pCmdUI->SetCheck(AppVars.effectWireframe != 0);
}

void MainFrame::OnEffectOverdraw() // original name unknown
{
	AppVars.effectOverdraw = !AppVars.effectOverdraw;
}

void MainFrame::OnUpdateEffectOverdraw(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(AppVars.effectOverdraw != 0);
}

void MainFrame::OnEditWarnings() // original name unknown
{
	g_editWarnings = !g_editWarnings;
	Registry_SetBool("MainFrame EditWarnings", g_editWarnings);
}

void MainFrame::OnUpdateEditWarnings(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(g_editWarnings != 0);
}

void MainFrame::OnPlaybackDefaultRepeat() // original name unknown
{
	g_playbackDefaultRepeat = !g_playbackDefaultRepeat;
	Registry_SetBool(g_regPlaybackDefaultRepeat, g_playbackDefaultRepeat);
}

void MainFrame::OnUpdatePlaybackDefaultRepeat(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(TRUE);
	pCmdUI->SetCheck(g_playbackDefaultRepeat != 0);
}

void MainFrame::OnWallNoTexture() // original name unknown
{
}

void MainFrame::OnUpdateWallNoTexture(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(FALSE);
}

void MainFrame::OnWallBrick() // original name unknown
{
}

void MainFrame::OnUpdateWallBrick(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(FALSE);
}

void MainFrame::OnWallDirt() // original name unknown
{
}

void MainFrame::OnUpdateWallDirt(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(FALSE);
}

void MainFrame::OnWallStucco() // original name unknown
{
}

void MainFrame::OnUpdateWallStucco(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(FALSE);
}

void MainFrame::OnSpawnOrigin() // original name unknown
{
	OriginDlg dlg;
	float origin[3];

	GetEffectPlay()->GetSpawnOrigin(&origin[0], &origin[1], &origin[2]);
	dlg.m_x = origin[0];
	dlg.m_y = origin[1];
	dlg.m_z = origin[2];
	if (dlg.DoModal() == IDOK)
	{
		origin[0] = dlg.m_x;
		origin[1] = dlg.m_y;
		origin[2] = dlg.m_z;
	}
	GetEffectPlay()->SetSpawnOrigin(origin[0], origin[1], origin[2]);
	Gfx_ViewChanged();
}

void MainFrame::OnUpdateEditCopy(CCmdUI *pCmdUI)
{
	pCmdUI->Enable(gpListView->GetSelectedSegment(NULL));
}

void MainFrame::OnUpdateWallColor(CCmdUI *pCmdUI) // original name unknown
{
	pCmdUI->Enable(FALSE);
}

