#pragma once

// Window classes of the editor views. Layouts from retail (CCamWnd 0x168, CXYWnd 0x120, CZWnd 0x58),
// unknown members are padding. CTexWnd and CEditWnd come from their own headers.
#include "stdafx.h"
#include <stddef.h>
#include "TexWnd.h"
#include "EditWnd.h"

class CXYWnd;
struct brush_t;

struct CameraState
{
    int width;
    int height;
    int timing;
    float origin[3];
    float angles[3];
    int drawMode;
    float color[3];
    float forward[3];
    float right[3];
    float up[3];
    float vup[3];
    float vpn[3];
    float vright[3];
};

class CCamWnd : public CWnd
{
    DECLARE_DYNCREATE(CCamWnd)
public:
    CCamWnd();
    virtual ~CCamWnd();
    void SetXYFriend(CXYWnd *window);
    void Cam_Init();
    void Cam_MouseControl(float dtime); void Cam_ChangeFloor(int up);
    void Cam_PointToRay(int x, int y, float *dir);
    void InitCull();
    void Cam_BuildMatrix();
    void Cam_PositionDrag();
    void Cam_PositionPan();
    void Cam_Rotate();
    void Cam_Rotate2();
    void Cam_SetupClipPlanes();
    bool CullBrush(brush_t *brush);
    void Cam_Draw();
    void DrawSolidCylinder(const float *origin, float radius, const float *color, int sideCount);
    void DrawOpenCylinder(const float *origin, float radius, float top, float bottom, const union GfxColor *color, int sideCount);
    void DrawWireCylinder(const float *origin, float radius, float height, int segments);
    void DrawLightRadius(brush_t *brush);
    void DrawTriggerRadius(brush_t *brush);
    void DrawTriggerWire(brush_t *brush);
    CXYWnd *m_pXYFriend;
    CameraState m_Camera;
    CameraState &Camera() { return m_Camera; }
    int m_nCambuttonstate;
    CPoint m_ptButton;
    CPoint m_ptCursor;
    CPoint m_ptLastCursor;
    // Retail storage between cursor state and the clip flag; fields remain undecoded.
    float m_vCull1[3];
    float m_vCull2[3];
    int m_nCullv1[3];
    int m_nCullv2[3];
    bool m_bClipMode;
    int m_nDragX;
    int m_nDragY;
    bool m_bCursorShown;
    // Retail storage before the culling vectors; fields remain undecoded.
    float m_vLocalOrigin[3];
    float cullNormals[2][3];
    int cullIndices[2][3];
protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT &create);
    void OriginalMouseDown(UINT flags, CPoint point);
    void OriginalMouseUp(UINT flags, CPoint point);
    void Cam_MouseDown(int x, int y, int buttons);
    void Cam_MouseUp(int x, int y, int buttons);
    void Cam_MouseMoved(int x, int y, int buttons);
    afx_msg void OnKeyDown(UINT key, UINT repeat, UINT flags);
    afx_msg void OnPaint();
    afx_msg void OnClose();
    afx_msg void OnMouseMove(UINT flags, CPoint point);
    afx_msg void OnLButtonDown(UINT flags, CPoint point);
    afx_msg void OnLButtonUp(UINT flags, CPoint point);
    afx_msg void OnMButtonDown(UINT flags, CPoint point);
    afx_msg void OnMButtonUp(UINT flags, CPoint point);
    afx_msg void OnRButtonDown(UINT flags, CPoint point);
    afx_msg void OnRButtonUp(UINT flags, CPoint point);
    afx_msg int OnCreate(LPCREATESTRUCT create);
    afx_msg void OnSize(UINT type, int width, int height);
    afx_msg void OnKeyUp(UINT key, UINT repeat, UINT flags);
    afx_msg BOOL OnMouseWheel(UINT flags, short delta, CPoint point);
    afx_msg void OnSysKeyDown(UINT key, UINT repeat, UINT flags);
    DECLARE_MESSAGE_MAP()
};

typedef char CameraStateSize[(sizeof(CameraState) == 0x7c) ? 1 : -1];
typedef char CamWindowSize[(sizeof(CCamWnd) == 0x168) ? 1 : -1];
typedef char CamStateOffset[(offsetof(CCamWnd, m_Camera) == 0x54) ? 1 : -1];
typedef char CamLastCursorOffset[(offsetof(CCamWnd, m_ptLastCursor) == 0xe4) ? 1 : -1];
typedef char CamClipOffset[(offsetof(CCamWnd, m_bClipMode) == 0x11c) ? 1 : -1];
typedef char CamCullOffset[(offsetof(CCamWnd, cullNormals) == 0x138) ? 1 : -1];

// Q3Radiant CClipPoint: one placed point of the clip, point or path tools.
class CClipPoint
{
public:
    CClipPoint() { Reset(); }
    void Reset()
    {
        m_ptClip[0] = m_ptClip[1] = m_ptClip[2] = 0;
        m_bSet = false;
        m_pVec3 = NULL;
    }
    void UpdatePointPtr()
    {
        float *p = m_pVec3;
        if (p)
        {
            p[0] = m_ptClip[0];
            p[1] = m_ptClip[1];
            p[2] = m_ptClip[2];
        }
    }
    void SetPointPtr(float *p) { m_pVec3 = p; }
    bool Set() { return m_bSet; }
    void Set(bool b) { m_bSet = b; }

    float m_ptClip[3];
    float *m_pVec3;
    CPoint m_ptScreen;
    bool m_bSet;
    operator vec3_t&() { return m_ptClip; }
    operator vec3_t*() { return &m_ptClip; }
};

// Retail list node hanging off the window (owner and name still unknown).
struct XYWndNode
{
    XYWndNode()
    {
        Reset();
    }
    XYWndNode(int id, const char *name)
    {
        Reset();
        m_id = id;
        m_name = name;
    }
    // retail tail copy, no callers
    void Reset() { m_id = 0; next = NULL; }
    int m_id;
    CString m_name;
    XYWndNode *next;
};

class CXYWnd : public CWnd
{
    DECLARE_DYNCREATE(CXYWnd)
public:
    CXYWnd();
    virtual ~CXYWnd();
    XYWndNode *DropMenu_FindNode(int id);
    void Redraw(unsigned int nBits);
    void XY_Init();
    void SnapToPoint(int x, int y, float point[3]);
    void XY_ToPoint(int x, int y, float point[3]);
    void XY_ToGridPoint(int x, int y, float point[3]);
    void GetPickRay(int x, int y, float origin[3], float dir[3]);
    void ResetOrigin();
    void VectorCopyXY(float in[3], float out[3]);
    void SetViewType(int n);
    bool ClipMode();
    bool RogueClipMode();
    bool PointMode();
    void SetPointMode(bool b);
    void SetClipMode(bool bMode);
    void RetainClipMode(bool bMode);
    float (&GetOrigin())[3];
    void SetOrigin(float org[3]);
    bool RotateMode();
    bool ScaleMode();
    void SetScaleMode(bool bMode);
    float (&RotateOrigin())[3];
    float (&Rotation())[3];
    BOOL AreaSelectOK();
    void XY_MouseUp(int x, int y, int buttons);
    BOOL DragDelta(int x, int y, float move[3]);
    void DropMenu_SetNode(const char *name, int id);
    void BuildDropMenu();
    void HandleDrop();
    bool Active() { return m_bActive; }
    void SetActive(bool b) { m_bActive = b; }

    bool m_bActive;
    unsigned char pad_51[3];
    int m_nUpdateBits;
    int m_nWidth;
    int m_nHeight;
    float m_fScale;
    float m_TopClip;
    float m_BottomClip;
    bool m_bDirty;
    float m_vOrigin[3];
    CPoint m_ptCursor;
    bool m_bRButtonDown;
    int m_nButtonstate;
    int m_nPressx;
    int m_nPressy;
    float m_vPressdelta[3];
    bool m_bPress_selection;
    unsigned char pad_a1[3];
    // Retail view-axis and visible-rectangle state used by the 2D culling.
    int m_nAxisH;
    int m_nAxisV;
    int m_nAxisDepth;
    float m_vViewMins[2];
    float m_vViewMaxs[2];
    float m_vCullNormal[2][2];
    float m_fCullMin[2];
    float m_fCullMax[2];
    CMenu m_mnuDrop;
    XYWndNode m_dropNodes;
    int m_nViewType;
    int GetViewType() { return m_nViewType; }
    void SetScale(float f) { m_fScale = f; }
    float Scale() { return m_fScale; } int Width() { return m_nWidth; } int Height() { return m_nHeight; }
    // xy origin save/restore for prefab levels (map.cpp); copies land at the map.obj tail
    void RestoreOrigin(const float *v) { VectorCopy(v, m_vOrigin); }
    void CopyOrigin(float *v) { VectorCopy(m_vOrigin, v); }
    int m_nTimerID;
    int m_nScrollFlags;
    CPoint m_ptDrag;
    CPoint m_ptDragAdj;
    CPoint m_ptDragTotal;
    CPoint m_ptDown;
protected:
    friend class CMainFrame;
    friend class CCamWnd;
    friend void Select_Brush(brush_t *brush, bool bComplete, bool bStatus, bool bPositionView);
    friend void Prefab_PrevLevel();
    friend BOOL CALLBACK GotoPositionDlgProc(HWND hwndDlg, UINT uMsg, WPARAM wParam, LPARAM lParam);
    virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
    afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSelectMouserotate();
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS *lpncsp);
    afx_msg void OnKillFocus(CWnd *pNewWnd);
    afx_msg void OnSetFocus(CWnd *pOldWnd);
    afx_msg void OnClose();
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
    afx_msg void OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnMButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnPaint();
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnTimer(UINT nIDEvent);
    afx_msg void OnEntityCreate(UINT nID);
    void OriginalButtonDown(UINT nFlags, CPoint point);
    void OriginalButtonUp(UINT nFlags, CPoint point);
    void DropClipPoint(UINT nFlags, CPoint point);
    void XY_MouseDown(int x, int y, int buttons);
    void XY_MouseMoved(int x, int y, int buttons);
    void NewBrushDrag(int x, int y);
    void DrawCrosshairs();
    void DrawClipPoints();
    void BuildIconClipPlanes();
    void XY_DrawGrid();
    void XY_DrawBlockGrid();
    void PaintSizeInfo(int nDim1, int nDim2, float vMinBounds[3], float vMaxBounds[3]);
    void DrawRotateIcon();
    void DrawCameraIcon();
    void DrawZIcon();
    void XY_Draw();
    void SetupViewRect();
    void Clip();
    void SplitClip();
    void PositionView();
    bool SetRotateMode(bool bMode);
public:
    void SetupCullPlanes();
    bool IsBrushInView(brush_t *b);
    void DrawLightRadiusIcon(const float *center, int width, float radius, int segments, unsigned *color);
    void DrawLight_Radius(brush_t *b, int width, unsigned *color);
    void DrawLight_Color(brush_t *b, int width);
    void DrawLight_Box(const float *center, unsigned *color, int width, float radius, float up, float down, int segments);
    void DrawLight_ConeHeight(brush_t *b, int width, unsigned *color);
    void Copy();
    void Paste();

    DECLARE_MESSAGE_MAP()
};

typedef char XYWndSize[(sizeof(CXYWnd) == 0x120) ? 1 : -1];
typedef char XYWndUpdateOffset[(offsetof(CXYWnd, m_nUpdateBits) == 0x54) ? 1 : -1];
typedef char XYWndScaleOffset[(offsetof(CXYWnd, m_fScale) == 0x60) ? 1 : -1];
typedef char XYWndOriginOffset[(offsetof(CXYWnd, m_vOrigin) == 0x70) ? 1 : -1];
typedef char XYWndButtonOffset[(offsetof(CXYWnd, m_nButtonstate) == 0x88) ? 1 : -1];
typedef char XYWndPressOffset[(offsetof(CXYWnd, m_bPress_selection) == 0xa0) ? 1 : -1];
typedef char XYWndMenuOffset[(offsetof(CXYWnd, m_mnuDrop) == 0xe0) ? 1 : -1];
typedef char XYWndStringOffset[(offsetof(CXYWnd, m_dropNodes) == 0xe8) ? 1 : -1];
typedef char XYWndViewOffset[(offsetof(CXYWnd, m_nViewType) == 0xf4) ? 1 : -1];
typedef char XYWndTimerOffset[(offsetof(CXYWnd, m_nTimerID) == 0xf8) ? 1 : -1];

class CZWnd : public CWnd
{
	DECLARE_DYNCREATE(CZWnd)

public:
	CZWnd();

public:
	virtual ~CZWnd();

	HDC m_hDC;
	HGLRC m_hRC;

protected:
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

protected:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnMButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnPaint();
	afx_msg void OnGetMinMaxInfo(MINMAXINFO *lpMMI);
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS *lpncsp);
	afx_msg void OnKillFocus(CWnd *pNewWnd);
	afx_msg void OnSetFocus(CWnd *pOldWnd);
	afx_msg void OnClose();
	afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnMButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnRButtonUp(UINT nFlags, CPoint point);
	afx_msg void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	afx_msg void OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);

	DECLARE_MESSAGE_MAP()
};

typedef char ZWndSize[(sizeof(CZWnd) == 0x58) ? 1 : -1];
