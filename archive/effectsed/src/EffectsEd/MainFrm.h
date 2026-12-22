#pragma once

#include "PlaybackToolBar.h"
#include "WorldToolBar.h"

class MainFrame : public CFrameWnd
{
	DECLARE_DYNCREATE(MainFrame)

public:
	MainFrame();
	virtual ~MainFrame();

	void SetStatusText(const char *text);
	int CreateToolBars();
	void SizeStatusPanes();
	void DockBars();
	virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
	int LoadWindowPlacement();
	void SetSplitters();
	void SaveWindowPlacement();
	void SetStatusCounts(int active, int scheduled, int drawn);
	void SetStatusMarks(int marks);
	virtual BOOL OnCreateClient(LPCREATESTRUCT lpcs, CCreateContext *pContext);

	CSplitterWnd m_wndSplitterLR;
	CSplitterWnd m_wndSplitterTB;
	CStatusBar m_wndStatusBar;
	CToolBar m_wndToolBar;
	CToolBar m_wndToolBar2;
	PlaybackToolBar m_wndToolBar3;
	WorldToolBar m_wndToolBar4;

protected:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg BOOL OnBarCheck(UINT nID);
	afx_msg void OnUpdateControlBarMenu(CCmdUI *pCmdUI);
	afx_msg void OnScreenshot();
	afx_msg void OnScreenshotClipboard();
	afx_msg void OnEditCopy();
	afx_msg void OnUpdateEditCopy(CCmdUI *pCmdUI);
	afx_msg void OnWallColor();
	afx_msg void OnUpdateWallColor(CCmdUI *pCmdUI);
	afx_msg void OnReloadAssets();
	afx_msg void OnResetView();
	afx_msg void OnNewSegment();
	afx_msg void OnDeleteSegment();
	afx_msg void OnUpdateDeleteSegment(CCmdUI *pCmdUI);
	afx_msg void OnPause();
	afx_msg void OnUpdatePause(CCmdUI *pCmdUI);
	afx_msg void OnPlay();
	afx_msg void OnUpdatePlay(CCmdUI *pCmdUI);
	afx_msg void OnStop();
	afx_msg void OnUpdateStop(CCmdUI *pCmdUI);
	afx_msg void OnOrientSideways();
	afx_msg void OnUpdateOrientSideways(CCmdUI *pCmdUI);
	afx_msg void OnOrientUp();
	afx_msg void OnUpdateOrientUp(CCmdUI *pCmdUI);
	afx_msg void OnOrientDown();
	afx_msg void OnUpdateOrientDown(CCmdUI *pCmdUI);
	afx_msg void OnSegmentEnabled();
	afx_msg void OnUpdateSegmentEnabled(CCmdUI *pCmdUI);
	afx_msg void OnUpdatePlaybackSettings(CCmdUI *pCmdUI);
	afx_msg void OnDrawAxes();
	afx_msg void OnUpdateDrawAxes(CCmdUI *pCmdUI);
	afx_msg void OnDrawWindVector();
	afx_msg void OnUpdateDrawWindVector(CCmdUI *pCmdUI);
	afx_msg void OnSetDefaultGamePath();
	afx_msg void OnDrawRoom();
	afx_msg void OnUpdateDrawRoom(CCmdUI *pCmdUI);
	afx_msg void OnDrawWireframe();
	afx_msg void OnUpdateDrawWireframe(CCmdUI *pCmdUI);
	afx_msg void OnEffectTextured();
	afx_msg void OnUpdateEffectTextured(CCmdUI *pCmdUI);
	afx_msg void OnEffectWireframe();
	afx_msg void OnUpdateEffectWireframe(CCmdUI *pCmdUI);
	afx_msg void OnEffectOverdraw();
	afx_msg void OnUpdateEffectOverdraw(CCmdUI *pCmdUI);
	afx_msg void OnEditWarnings();
	afx_msg void OnUpdateEditWarnings(CCmdUI *pCmdUI);
	afx_msg void OnPlaybackDefaultRepeat();
	afx_msg void OnUpdatePlaybackDefaultRepeat(CCmdUI *pCmdUI);
	afx_msg void OnWallNoTexture();
	afx_msg void OnUpdateWallNoTexture(CCmdUI *pCmdUI);
	afx_msg void OnWallBrick();
	afx_msg void OnUpdateWallBrick(CCmdUI *pCmdUI);
	afx_msg void OnWallDirt();
	afx_msg void OnUpdateWallDirt(CCmdUI *pCmdUI);
	afx_msg void OnWallStucco();
	afx_msg void OnUpdateWallStucco(CCmdUI *pCmdUI);
	afx_msg void OnClose();
	afx_msg void OnBackgroundColor();
	afx_msg void OnSpawnOrigin();
	afx_msg void OnPlaybackSettings();
	DECLARE_MESSAGE_MAP()
};

void SetStatusText(const char *text);

extern bool g_editWarnings;
