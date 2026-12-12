// XYWnd.cpp: top-down/side 2D editor view. Q3Radiant XYWnd.cpp layout, retail order.
#include "stdafx.h"
#include "PatchDialog.h"
#include "z.h"
#include <stddef.h>
#include <string.h>
#include <math.h>
#include "PrefsDlg.h"
#include "../src/universal/assertive.h"
#include "radiant_wnd.h"
#include "MainFrm.h"
#include "../src/universal/com_math.h"
#include "../src/universal/com_memory.h"

#define W_XY 2

enum { YZ, XZ, XY };



class CClipPoint;
// Q3 XYWnd.cpp globals
const char* g_pDimStrings[] = {"x:%.f", "y:%.f", "z:%.f"};
const char* g_pOrgStrings[] = {"(x:%.f  y:%.f)", "(x:%.f  z:%.f)", "(y:%.f  z:%.f)"};
bool g_bCrossHairs = false;
bool g_bScaleMode;
int g_nScaleHow;
bool g_bRotateMode;
bool g_bClipMode;
bool g_bRogueClipMode;
bool g_bSwitch;
CClipPoint* g_pMovingClip;
brush_t g_brFrontSplits;
brush_t g_brBackSplits;
float g_vRotateOrigin[3];
float g_vRotation[3];
bool g_bPointMode;
CClipPoint* g_pMovingPoint;
int g_nPointCount;
int g_nPointLimit;



// The three CMainFrame methods called through g_pParentWnd (same projection as TexWnd.cpp).

typedef char ClipPointSize[(sizeof(CClipPoint) == 0x1c) ? 1 : -1];
CString g_strDim;
CString g_strStatus;
CClipPoint g_PointPoints[512];
CMemFile g_Clipboard(4096);
CClipPoint g_Clip1;
CClipPoint g_Clip2;
CClipPoint g_Clip3;
float tdp[3];
extern int pressy;





#include "refexport.h"













struct XYVert
{
    float xyz[3];
    unsigned color;
};



bool Vector4Compare(const float *a, const float *b);

typedef float vec3_t[3];










IMPLEMENT_DYNCREATE(CXYWnd, CWnd)

CXYWnd::CXYWnd()
{
    g_brFrontSplits.next = &g_brFrontSplits;
    g_brBackSplits.next = &g_brBackSplits;
    g_nScaleHow = 0;
    g_bRotateMode = false;
    g_bClipMode = false;
    g_bRogueClipMode = false;
    g_bSwitch = true;
    g_pMovingClip = NULL;
    m_bActive = false;
    m_bRButtonDown = false;
    m_nUpdateBits = W_XY;
    m_nTimerID = -1;
    XY_Init();
}

CXYWnd::~CXYWnd()
{
    while (m_dropNodes.next)
    {
        XYWndNode *node = m_dropNodes.next;
        m_dropNodes.next = m_dropNodes.next->next;
        delete node;
    }
    m_mnuDrop.DestroyMenu();
}

// Retail order; entries for the other handlers are added as their bodies land.
BEGIN_MESSAGE_MAP(CXYWnd, CWnd)
    ON_WM_CREATE()
    ON_WM_LBUTTONDOWN()
    ON_WM_MBUTTONDOWN()
    ON_WM_RBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MBUTTONUP()
    ON_WM_RBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_WM_PAINT()
    ON_WM_KEYDOWN()
    ON_WM_SIZE()
    ON_WM_DESTROY()
    ON_COMMAND(0x802a, OnSelectMouserotate)
    ON_WM_TIMER()
    ON_WM_KEYUP()
    ON_WM_NCCALCSIZE()
    ON_WM_KILLFOCUS()
    ON_WM_SETFOCUS()
    ON_WM_CLOSE()
    ON_COMMAND(0x8112, &CMainFrame::OnSelectionMakeDetail)
    ON_COMMAND(0x8113, &CMainFrame::OnSelectionMakeStructural)
    ON_COMMAND(0xc4, &CMainFrame::OnSelectionMakeWeaponclip)
    ON_COMMAND(0xc5, &CMainFrame::OnSelectionMakeNonColliding)
    ON_COMMAND(0x81c7, &CMainFrame::OnSelectionMakeSplitCoplanar)
    ON_COMMAND(0x81c8, &CMainFrame::OnSelectionMakeDontSplitCoplanar)
    ON_COMMAND(0x80d8, &CMainFrame::OnSelectionCompleteTall)
    ON_COMMAND(0x80f0, &CMainFrame::OnSelectionInside)
    ON_COMMAND(0x80d7, &CMainFrame::OnSelectionPartialTall)
    ON_COMMAND(0x80da, &CMainFrame::OnSelectionTouching)
    ON_COMMAND(0x810b, &CMainFrame::OnSelectionUngroupentity)
    ON_COMMAND(0x816c, &CMainFrame::OnSelectionTargetname)
    ON_COMMAND(0x8195, &CMainFrame::OnPrefabEnter)
    ON_COMMAND(0x8196, &CMainFrame::OnPrefabLeave)
    ON_WM_MOUSEWHEEL()
    ON_WM_SYSKEYDOWN()
    ON_COMMAND_RANGE(0x5910, 0x80b4, OnEntityCreate)
END_MESSAGE_MAP()

BOOL CXYWnd::PreCreateWindow(CREATESTRUCT &cs)
{
    WNDCLASSA windowClass;
    HINSTANCE instance = AfxGetInstanceHandle();
    if (!::GetClassInfoA(instance, "QXY", &windowClass))
    {
        memset(&windowClass, 0, sizeof(windowClass));
        windowClass.style = CS_NOCLOSE;
        windowClass.lpszClassName = "QXY";
        windowClass.hCursor = NULL;
        windowClass.lpfnWndProc = ::DefWindowProcA;
        if (!AfxRegisterClass(&windowClass))
            QE_Error("CCamWnd RegisterClass: failed");
    }
    cs.lpszClass = "QXY";
    cs.lpszName = "VIEW";
    if (cs.style != 0x56c70000)
        cs.style = 0x56000000;
    return CWnd::PreCreateWindow(cs);
}

// 0x00449760: grid size to rotation step.
int GridSizeToRotateStep()
{
    switch (g_qeglobals.d_gridsize)
    {
    case 1:
        return 1;
    case 2:
        return 2;
    case 4:
        return 5;
    case 8:
        return 15;
    case 16:
        return 30;
    case 32:
    case 64:
        return 45;
    default:
        return 90;
    }
}

// 0x00449800: Q3Radiant WXY_Print.
void WXY_Print()
{
    PRINTDLG pd;
    DOCINFO di;

    memset(&pd, 0, sizeof(pd));
    pd.lStructSize = sizeof(pd);
    pd.hwndOwner = g_qeglobals.d_hwndXY;
    pd.Flags = PD_RETURNDC;
    pd.hInstance = 0;
    if (!PrintDlg(&pd) || !pd.hDC)
    {
        MessageBox(g_qeglobals.d_hwndMain, "Could not PrintDlg()", "QE4 Print Error", MB_ICONERROR);
        return;
    }

    memset(&di, 0, sizeof(di));
    di.cbSize = sizeof(di);
    di.lpszDocName = "QE4";
    if (StartDoc(pd.hDC, &di) <= 0)
    {
        MessageBox(g_qeglobals.d_hwndMain, "Could not StartDoc()", "QE4 Print Error", MB_ICONERROR);
        return;
    }

    if (StartPage(pd.hDC) <= 0)
    {
        MessageBox(g_qeglobals.d_hwndMain, "Could not StartPage()", "QE4 Print Error", MB_ICONERROR);
        return;
    }

    {
        RECT r;
        GetWindowRect(g_qeglobals.d_hwndXY, &r);
        int bmwidth = r.right - r.left;
        int bmheight = r.bottom - r.top;
        int pwidth = GetDeviceCaps(pd.hDC, PHYSICALWIDTH) - GetDeviceCaps(pd.hDC, PHYSICALOFFSETX);
        int pheight = GetDeviceCaps(pd.hDC, PHYSICALHEIGHT) - GetDeviceCaps(pd.hDC, PHYSICALOFFSETY);
        HDC hdcXY = GetDC(g_qeglobals.d_hwndXY);
        StretchBlt(pd.hDC, 0, 0, pwidth, pheight, hdcXY, 0, 0, bmwidth, bmheight, SRCCOPY);
        ReleaseDC(g_qeglobals.d_hwndXY, hdcXY);
    }

    if (EndPage(pd.hDC) <= 0)
    {
        MessageBox(g_qeglobals.d_hwndMain, "QE4 Print Error", "Could not EndPage()", MB_ICONERROR);
        return;
    }

    if (EndDoc(pd.hDC) <= 0)
    {
        MessageBox(g_qeglobals.d_hwndMain, "QE4 Print Error", "Could not EndDoc()", MB_ICONERROR);
        return;
    }
}

int CXYWnd::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (Default() == -1)
        return -1;
    g_qeglobals.d_hwndXY = GetSafeHwnd();
    return 0;
}

extern "C" float VectorSum(const float *v)
{
    return v[2] + v[1] + v[0];
}

// retail calls it from OnLButtonDown 0x449c12

// 0x00449a30: Q3Radiant CXYWnd::DropClipPoint.
void CXYWnd::DropClipPoint(UINT nFlags, CPoint point)
{
    CRect rctZ;
    GetClientRect(rctZ);
    if (g_pMovingClip)
    {
        SetCapture();
        SnapToPoint(point.x, rctZ.Height() - 1 - point.y, *g_pMovingClip);
    }
    else
    {
        vec3_t *pPt = NULL;
        if (g_Clip1.m_bSet == false)
        {
            pPt = g_Clip1;
            g_Clip1.Set(true);
            g_Clip1.m_ptScreen = point;
        }
        else if (g_Clip2.m_bSet == false)
        {
            pPt = g_Clip2;
            g_Clip2.Set(true);
            g_Clip2.m_ptScreen = point;
        }
        else if (g_Clip3.m_bSet == false)
        {
            pPt = g_Clip3;
            g_Clip3.Set(true);
            g_Clip3.m_ptScreen = point;
        }
        else
        {
            RetainClipMode(true);
            pPt = g_Clip1;
            g_Clip1.Set(true);
            g_Clip1.m_ptScreen = point;
        }
        SnapToPoint(point.x, rctZ.Height() - 1 - point.y, *pPt);
    }
    g_nUpdateBits |= 0x102;
}


// 0x00449b80: Q3Radiant CXYWnd::AddPointPoint.
void AddPointPoint(float *pVec)
{
    g_PointPoints[g_nPointCount].Set(true);
    g_PointPoints[g_nPointCount].m_ptClip[0] = pVec[0];
    g_PointPoints[g_nPointCount].m_ptClip[1] = pVec[1];
    g_PointPoints[g_nPointCount].m_ptClip[2] = pVec[2];
    g_PointPoints[g_nPointCount].SetPointPtr(pVec);
    g_nPointCount++;
    g_nUpdateBits |= 0x102;
}


// 0x00449bd0: Q3Radiant CXYWnd::OnLButtonDown.
void CXYWnd::OnLButtonDown(UINT nFlags, CPoint point)
{
    if (g_pParentWnd->m_pActiveXY)
        g_pParentWnd->m_pActiveXY->m_bActive = false;
    g_pParentWnd->m_pActiveXY = this;
    if (this)
        m_bActive = true;
    if (ClipMode() && !RogueClipMode())
        DropClipPoint(nFlags, point);
    else
        OriginalButtonDown(nFlags, point);
}

// 0x00449c40
void CXYWnd::OnMButtonDown(UINT nFlags, CPoint point)
{
    OriginalButtonDown(nFlags, point);
}

// 0x00449c60: Q3Radiant CleanList.
void CleanList(brush_t *list)
{
    brush_t *b = list->next;
    while (b != NULL && b != list)
    {
        brush_t *next = b->next;
        Brush_Free(b);
        b = next;
    }
}

// 0x00449c90: Q3Radiant CXYWnd::ProduceSplitLists
void ProduceSplitLists(void)
{
    bool bPatches = false;
    bool bFixed = false;
    brush_t *pBrush = selected_brushes.next;
    while (pBrush != &selected_brushes)
    {
        brush_t *pNext = pBrush->next;
        if (pBrush->patch)
        {
            if (!bPatches)
            {
                bPatches = true;
                Sys_Printf("Deslecting patches for clip operation.\n");
            }
            Brush_RemoveFromList(pBrush);
            Brush_AddToList(pBrush, &active_brushes);
            if (g_PatchDialog.GetSafeHwnd())
                g_PatchDialog.GetPatchInfo();
        }
        else if (pBrush->owner->def->eclass->fixedsize != 0)
        {
            if (!bFixed)
            {
                bFixed = true;
                Sys_Printf("Deslecting fixed size entities for clip operation.\n");
            }
            Brush_RemoveFromList(pBrush);
            Brush_AddToList(pBrush, &active_brushes);
        }
        pBrush = pNext;
    }
    CleanList(&g_brFrontSplits);
    CleanList(&g_brBackSplits);
    g_brFrontSplits.next = &g_brFrontSplits;
    g_brBackSplits.next = &g_brBackSplits;
    if (!g_bClipMode || !g_Clip1.m_bSet || !g_Clip2.m_bSet)
        return;
    for (pBrush = selected_brushes.next; pBrush != NULL && pBrush != &selected_brushes; pBrush = pBrush->next)
    {
        face_t face;
        memset(&face, 0, sizeof(face));
        brushdef_t *front = NULL;
        brushdef_t *back = NULL;
        radMat_t *caulk = Texture_GetHandle("caulk");
        face.texdef[0].radMat = caulk;
        face.texdef[0].scale[0] = (float)caulk->size[0] * 0.25f;
        face.texdef[0].scale[1] = (float)caulk->size[1] * 0.25f;
        radMat_t *gray = Texture_GetHandle("lightmap_gray");
        face.texdef[1].radMat = gray;
        face.texdef[1].scale[0] = (float)gray->size[0] * 16.0f;
        face.texdef[1].scale[1] = (float)gray->size[1] * 16.0f;
        VectorCopy(g_Clip1.m_ptClip, face.planepts[0]);
        VectorCopy(g_Clip2.m_ptClip, face.planepts[1]);
        VectorCopy(g_Clip3.m_ptClip, face.planepts[2]);
        if (!g_Clip3.m_bSet)
        {
            int viewType = g_pParentWnd->m_pActiveXY->m_nViewType;
            if (viewType == XY)
            {
                face.planepts[2][0] = face.planepts[0][0];
                face.planepts[2][1] = face.planepts[0][1];
                face.planepts[2][2] = face.planepts[0][2] + 32.0f;
            }
            else if (viewType == YZ)
            {
                face.planepts[2][0] = face.planepts[0][0] + 32.0f;
                face.planepts[2][1] = face.planepts[0][1];
                face.planepts[2][2] = face.planepts[0][2];
            }
            else
            {
                face.planepts[2][0] = face.planepts[0][0];
                face.planepts[2][1] = face.planepts[0][1] + 32.0f;
                face.planepts[2][2] = face.planepts[0][2];
            }
        }
        Brush_SplitBrushByFace(pBrush->def, &face, &front, &back);
        if (back)
            Brush_AddToList(Brush_AddInstance(back, pBrush->owner), &g_brBackSplits);
        if (front)
            Brush_AddToList(Brush_AddInstance(front, pBrush->owner), &g_brFrontSplits);
    }
}

// 0x00449ff0: moves every brush of a list into another list.
void Brush_CopyList(brush_t *to, brush_t *from)
{
    brush_t *b = from->next;
    while (b != NULL && b != from)
    {
        brush_t *next = b->next;
        Brush_RemoveFromList(b);
        Brush_AddToList(b, to);
        b = next;
    }
}

// 0x0044a030: Q3Radiant CXYWnd::OnRButtonDown.
void CXYWnd::OnRButtonDown(UINT nFlags, CPoint point)
{
    if (g_pParentWnd->m_pActiveXY)
        g_pParentWnd->m_pActiveXY->m_bActive = false;
    g_pParentWnd->m_pActiveXY = this;
    if (this)
        m_bActive = true;
    m_ptDown = point;
    m_bRButtonDown = true;
    if (g_PrefsDlg.m_nMouseButtons == 3)
    {
        if ((GetKeyState(VK_CONTROL) & 0x8000))
        {
            if (ClipMode())
                DropClipPoint(nFlags, point);
            else
            {
                SetClipMode(true);
                g_bRogueClipMode = true;
                DropClipPoint(nFlags, point);
            }
            return;
        }
    }
    OriginalButtonDown(nFlags, point);
}

// 0x0044a0d0: Q3Radiant CXYWnd::OnLButtonUp.
void CXYWnd::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (ClipMode())
    {
        if (g_pMovingClip)
        {
            ReleaseCapture();
            g_pMovingClip = NULL;
        }
    }
    OriginalButtonUp(nFlags, point);
}

// 0x0044a130
void CXYWnd::OnMButtonUp(UINT nFlags, CPoint point)
{
    OriginalButtonUp(nFlags, point);
}

// 0x0044a170: Q3Radiant CXYWnd::OnRButtonUp.
void CXYWnd::OnRButtonUp(UINT nFlags, CPoint point)
{
    m_bRButtonDown = false;
    if (point == m_ptDown)
    {
        bool bGo = true;
        if (GetKeyState(VK_MENU) & 0x8000)
            bGo = false;
        if (GetKeyState(VK_CONTROL) & 0x8000)
            bGo = false;
        if (GetKeyState(VK_SHIFT) & 0x8000)
            bGo = false;
        if (bGo)
            HandleDrop();
    }
    OriginalButtonUp(nFlags, point);
}

// 0x0044a210: Q3Radiant CXYWnd::OriginalButtonDown.
void CXYWnd::OriginalButtonDown(UINT nFlags, CPoint point)
{
    CRect rctZ;
    GetClientRect(rctZ);
    SetWindowPos(&wndTop, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    if (::GetTopWindow(g_qeglobals.d_hwndMain) != GetSafeHwnd())
        ::BringWindowToTop(GetSafeHwnd());
    SetFocus();
    SetCapture();
    XY_MouseDown(point.x, rctZ.Height() - 1 - point.y, nFlags);
    m_nScrollFlags = nFlags;
}

// 0x0044a2a0: Q3Radiant CXYWnd::OriginalButtonUp.
void CXYWnd::OriginalButtonUp(UINT nFlags, CPoint point)
{
    CRect rctZ;
    GetClientRect(rctZ);
    XY_MouseUp(point.x, rctZ.Height() - 1 - point.y, nFlags);
    if (!(nFlags & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
        ReleaseCapture();
}

float fDiff(float f1, float f2)
{
  if (f1 > f2)
    return f1 - f2;
  else
    return f2 - f1;
}

// 0x0044a2f0: Q3Radiant CXYWnd::OnMouseMove.

void CXYWnd::OnMouseMove(UINT nFlags, CPoint point)
{
    m_ptDown.x = 0;
    m_ptDown.y = 0;

    if (g_PrefsDlg.m_bChaseMouse == TRUE && GetCapture() == this
        && (point.x < 32.0f || point.y < 32.0f || point.x > m_nWidth - 32.0f || point.y > m_nHeight - 32.0f))
    {
        m_ptDragAdj.x = 0;
        m_ptDragAdj.y = 0;
        if (point.x < 0 || point.y < 0 || point.x > m_nWidth || point.y > m_nHeight)
        {
            int dx = 0;
            int dy = 0;
            if (point.x < 0)
                dx = -point.x;
            else if (point.x > m_nWidth)
                dx = m_nWidth - point.x;
            if (point.y < 0)
                dy = -point.y;
            else if (point.y > m_nHeight)
                dy = m_nHeight - point.y;
            point.x += dx;
            point.y += dy;
            int x, y;
            Sys_GetCursorPos(&x, &y);
            Sys_SetCursorPos(x + dx, y + dy);
        }
        if (point.x < 32.0f)
            m_ptDragAdj.x = (int)(32.0f - point.x);
        else if (point.x > m_nWidth - 32.0f)
            m_ptDragAdj.x = (int)(m_nWidth - 32.0f - point.x);
        if (point.y < 32.0f)
            m_ptDragAdj.y = (int)(32.0f - point.y);
        else if (point.y > m_nHeight - 32.0f)
            m_ptDragAdj.y = (int)(m_nHeight - 32.0f - point.y);
        if (m_nTimerID == -1)
        {
            m_nTimerID = SetTimer(100, 50, NULL);
            m_ptDrag = point;
            m_ptDragTotal = 0;
        }
        return;
    }
    if (m_nTimerID != -1)
    {
        KillTimer(m_nTimerID);
        pressx -= m_ptDragTotal.x;
        pressy += m_ptDragTotal.y;
        m_nTimerID = -1;
    }

    bool bCrossHair = false;
    if (!m_bRButtonDown)
    {
        tdp[0] = tdp[1] = tdp[2] = 0.0f;
        SnapToPoint(point.x, m_nHeight - 1 - point.y, tdp);

        g_strStatus.Format("x:: %.1f  y:: %.1f  z:: %.1f", tdp[0], tdp[1], tdp[2]);
        g_pParentWnd->SetStatusText(1, g_strStatus);

        if (PointMode())
        {
            if (g_pMovingPoint && GetCapture() == this)
            {
                bCrossHair = true;
                SnapToPoint(point.x, m_nHeight - 1 - point.y, g_pMovingPoint->m_ptClip);
                g_pMovingPoint->UpdatePointPtr();
                g_nUpdateBits |= 0x102;
            }
            else
            {
                g_pMovingPoint = NULL;
                int nDim1 = (m_nViewType == YZ) ? 1 : 0;
                int nDim2 = (m_nViewType == XY) ? 1 : 2;
                for (int n = 0; n < g_nPointCount; n++)
                {
                    if (fDiff(g_PointPoints[n].m_ptClip[nDim1], tdp[nDim1]) < 3 && fDiff(g_PointPoints[n].m_ptClip[nDim2], tdp[nDim2]) < 3)
                    {
                        bCrossHair = true;
                        g_pMovingPoint = &g_PointPoints[n];
                    }
                }
            }
        }
        else if (ClipMode())
        {
            if (g_pMovingClip && GetCapture() == this)
            {
                bCrossHair = true;
                SnapToPoint(point.x, m_nHeight - 1 - point.y, g_pMovingClip->m_ptClip);
                g_nUpdateBits |= 0x102;
            }
            else
            {
                g_pMovingClip = NULL;
                int nDim1 = (m_nViewType == YZ) ? 1 : 0;
                int nDim2 = (m_nViewType == XY) ? 1 : 2;
                if (g_Clip1.m_bSet)
                {
                    if (fDiff(g_Clip1.m_ptClip[nDim1], tdp[nDim1]) < 3 && fDiff(g_Clip1.m_ptClip[nDim2], tdp[nDim2]) < 3)
                    {
                        bCrossHair = true;
                        g_pMovingClip = &g_Clip1;
                    }
                }
                if (g_Clip2.m_bSet)
                {
                    if (fDiff(g_Clip2.m_ptClip[nDim1], tdp[nDim1]) < 3 && fDiff(g_Clip2.m_ptClip[nDim2], tdp[nDim2]) < 3)
                    {
                        bCrossHair = true;
                        g_pMovingClip = &g_Clip2;
                    }
                }
                if (g_Clip3.m_bSet)
                {
                    if (fDiff(g_Clip3.m_ptClip[nDim1], tdp[nDim1]) < 3 && fDiff(g_Clip3.m_ptClip[nDim2], tdp[nDim2]) < 3)
                    {
                        bCrossHair = true;
                        g_pMovingClip = &g_Clip3;
                    }
                }
            }
            if (bCrossHair == false)
                XY_MouseMoved(point.x, m_nHeight - 1 - point.y, nFlags);
        }
        else
        {
            XY_MouseMoved(point.x, m_nHeight - 1 - point.y, nFlags);
        }
    }
    else
    {
        XY_MouseMoved(point.x, m_nHeight - 1 - point.y, nFlags);
    }
    if (bCrossHair)
        SetCursor(::LoadCursor(NULL, IDC_CROSS));
    else
        SetCursor(::LoadCursor(NULL, IDC_ARROW));
}

// 0x0044abc0 / 0x0044abf0: Q3Radiant CXYWnd::RetainClipMode / SetClipMode.
void CXYWnd::RetainClipMode(bool bMode)
{
    bool bSave = g_bRogueClipMode;
    SetClipMode(bMode);
    g_bRogueClipMode = (bMode == true) ? bSave : false;
}

void CXYWnd::SetClipMode(bool bMode)
{
    g_bClipMode = bMode;
    g_bRogueClipMode = false;
    if (bMode)
    {
        g_Clip1.Reset();
        g_Clip2.Reset();
        g_Clip3.Reset();
        CleanList(&g_brFrontSplits);
        CleanList(&g_brBackSplits);
    }
    else
    {
        if (g_pMovingClip)
        {
            ReleaseCapture();
            g_pMovingClip = NULL;
        }
        CleanList(&g_brFrontSplits);
        CleanList(&g_brBackSplits);
        g_nUpdateBits |= 0x102;
    }
    g_brFrontSplits.next = &g_brFrontSplits;
    g_brBackSplits.next = &g_brBackSplits;
}

bool CXYWnd::ClipMode()
{
    return g_bClipMode;
}

bool CXYWnd::RogueClipMode()
{
    return g_bRogueClipMode;
}

bool CXYWnd::PointMode()
{
    return g_bPointMode;
}

void CXYWnd::SetPointMode(bool b)
{
    g_bPointMode = b;
    if (!b)
        g_nPointCount = 0;
}














// 0x0044ad80: cross lines through the mouse point (Q3Radiant g_bCrossHairs block of OnPaint)
void CXYWnd::DrawCrosshairs()
{
    GfxPointVertex verts[4];
    unsigned color;

    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    vec4_t crossColor = { 0.2f, 0.9f, 0.2f, 0.8f };
    re.ColorToBytes(crossColor, &color);
    VectorCopy(tdp, verts[0].xyz);
    VectorCopy(tdp, verts[1].xyz);
    VectorCopy(tdp, verts[2].xyz);
    VectorCopy(tdp, verts[3].xyz);
    verts[0].xyz[nDim1] = -131072.0f;
    verts[1].xyz[nDim1] = 131072.0f;
    verts[2].xyz[nDim2] = -131072.0f;
    verts[3].xyz[nDim2] = 131072.0f;
    *(unsigned *)verts[0].color = color;
    *(unsigned *)verts[1].color = color;
    *(unsigned *)verts[2].color = color;
    *(unsigned *)verts[3].color = color;
    re.AddLines(2, 1, verts);
}

// 0x0044ae60: clip points, their numbers and the split brushes in the XY view
void CXYWnd::DrawClipPoints()
{
    GfxPointVertex verts[3];
    unsigned color;
    vec3_t at, up, pos, right;

    re.ColorToBytes(g_qeglobals.d_savedinfo.colors[12], &color);
    int vertCount = 0;
    if (g_Clip1.m_bSet)
        vertCount = Draw_AddPoint(g_Clip1.m_ptClip, &color, 4, vertCount, 3, verts);
    if (g_Clip2.m_bSet)
        vertCount = Draw_AddPoint(g_Clip2.m_ptClip, &color, 4, vertCount, 3, verts);
    if (g_Clip3.m_bSet)
        vertCount = Draw_AddPoint(g_Clip3.m_ptClip, &color, 4, vertCount, 3, verts);
    vertCount = Draw_FlushPoints(vertCount, 4, verts);

    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    int nDim3 = 3 - nDim2 - nDim1;
    right[nDim1] = 1.0f / m_fScale;
    right[nDim2] = 0;
    right[nDim3] = 0;
    up[nDim1] = 0;
    up[nDim2] = -1.0f / m_fScale;
    up[nDim3] = 0;
    if (g_Clip1.m_bSet)
    {
        VectorSet(at, g_Clip1.m_ptClip[0] + 2, g_Clip1.m_ptClip[1] + 2, g_Clip1.m_ptClip[2] + 2);
        Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, at, pos);
        re.DrawText("1", g_qeglobals.d_font_list, pos, right, up, g_qeglobals.d_savedinfo.colors[12]);
    }
    if (g_Clip2.m_bSet)
    {
        VectorSet(at, g_Clip2.m_ptClip[0] + 2, g_Clip2.m_ptClip[1] + 2, g_Clip2.m_ptClip[2] + 2);
        Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, at, pos);
        re.DrawText("2", g_qeglobals.d_font_list, pos, right, up, g_qeglobals.d_savedinfo.colors[12]);
    }
    if (g_Clip3.m_bSet)
    {
        VectorSet(at, g_Clip3.m_ptClip[0] + 2, g_Clip3.m_ptClip[1] + 2, g_Clip3.m_ptClip[2] + 2);
        Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, at, pos);
        re.DrawText("3", g_qeglobals.d_font_list, pos, right, up, g_qeglobals.d_savedinfo.colors[12]);
    }
    if (!g_Clip1.m_bSet || !g_Clip2.m_bSet)
        return;
    ProduceSplitLists();
    brush_t *pList = ((m_nViewType == XZ) ? !g_bSwitch : g_bSwitch) ? &g_brBackSplits : &g_brFrontSplits;
    re.ColorToBytes(colorMagenta, &color);
    for (brush_t *brush = pList->next; brush != NULL && brush != pList; brush = brush->next)
    {
        for (int faceIndex = 0; faceIndex < brush->def->faceCount; faceIndex++)
        {
#line 932
            assert(brush->def->faces[faceIndex].w);
            vertCount = Face_AddOutline((face_t *)&brush->def->faces[faceIndex], -1, &color, 1, vertCount, 3, verts);
        }
    }
    if (vertCount)
        re.AddLines(vertCount / 2, 1, verts);
}

// 0x0044b2a0
void CXYWnd::OnPaint()
{
    PAINTSTRUCT ps;
    if (re.BeginWindow && re.BeginWindow(g_qeglobals.d_hwndXY))
    {
        BeginPaint(&ps);
        re.BeginScene();
        re.ClearScreen(7, g_qeglobals.d_savedinfo.colors[1], 1.0f, 0);
        XY_Draw();
        if (g_bCrossHairs)
            DrawCrosshairs();
        if (g_bClipMode)
            DrawClipPoints();
        re.EndScene();
        re.EndWindow(g_qeglobals.d_hwndXY);
        Hunk_ClearTempMemoryInternal();

        EndPaint(&ps);
    }
}

void CXYWnd::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    g_pParentWnd->OnKeyDown(nChar, nRepCnt, nFlags);
}

// retail assert with the first flag set (CreateEntityFromName)
#define xy_assert1(expr) \
    { \
        static bool s_assertDisable = false; \
        if (!(expr) && !s_assertDisable) \
        { \
            switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) \
            { \
            case 0: \
                DebugBreak(); \
                break; \
            case 2: \
                s_assertDisable = true; \
                break; \
            } \
        } \
    }



// 0x0044b380: Q3Radiant CreateEntityFromName
void CreateEntityFromName(const char *name)
{
    if (!stricmp(name, "worldspawn"))
    {
        MessageBox(g_qeglobals.d_hwndMain, "Can't create an entity with worldspawn.", "info", 0);
        return;
    }
    eclass_t *pecNew = Eclass_ForName(name, 0);
    eclass_t *ec = (eclass_t *)pecNew;
    Undo_AddBrushList((brush_t *)&selected_brushes);
    entityInst_t *petNew = (entityInst_t *)Entity_Create(pecNew);
    if (!petNew)
    {
        if (selected_brushes.next != &selected_brushes && selected_brushes.next->next == &selected_brushes)
        {
            brush_t *b = selected_brushes.next;
#line 999
            assert(b->owner->def == b->def->owner);
            if ((void *)b->owner != (void *)world_entity && b->owner->def->eclass->fixedsize && ec->fixedsize)
            {
                Undo_AddEntity(b->owner->def);
                vec3_t origin, mins, maxs;
                VectorSubtract(b->def->mins, ec->mins, origin);
                VectorAdd(origin, ec->mins, mins);
                VectorAdd(origin, ec->maxs, maxs);
                b->owner->def->eclass = ec;
                SetKeyValue(b->owner->def, "classname", name);
                brushdef_t *nb = BrushDef_Create(mins, maxs, pecNew, &ec->texdef);
                Entity_LinkBrush(b->owner->def, nb);
                if (Entity_IsExportable(b->owner->def))
                {
                    CString strExport;
                    Map_GetNextExportId(strExport);
                    SetKeyValue(b->owner->def, "export", strExport);
                }
                Brush_BuildWindings(nb, 1);
                if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 2)
                    SetupVertexSelection();
                Sys_MarkMapModified();
                nb->version++;
                entityInst_t *own = b->owner;
                Brush_Free(b);
                b = Brush_AddInstance(nb, own);
#line 1025
                xy_assert1(b->owner->def == b->def->owner);
                Brush_AddToList(b, &active_brushes);
                Select_Brush(b, 1, 1, 0);
                Entity_SetDefaultModelKey(pecNew, nb);
#line 1029
                assert(selected_brushes.next->def == nb && selected_brushes.prev->def == nb);
                Undo_TouchBrushList((brush_t *)&selected_brushes);
                return;
            }
        }
        MessageBox(g_qeglobals.d_hwndMain, "Failed to create entity.", "info", 0);
    }
    else
    {
        EntityAssignModel(petNew->def);
        brush_t *b = petNew->brushes.ownerNext;
#line 1042
        xy_assert1(b != &petNew->brushes);
        xy_assert1(b->owner->def == b->def->owner);
        Select_Deselect(1);
        Select_Brush(b, 1, 1, 0);
        if (Entity_IsExportable(petNew->def))
        {
            CString strExport;
            Map_GetNextExportId(strExport);
            SetKeyValue(petNew->def, "export", strExport);
        }
        if (stricmp(name, "misc_model") && stricmp(name, "misc_prefab") && stricmp(name, "script_model") && stricmp(name, "script_vehicle"))
        {
            if (ec->nShowFlags & 0x40)
            {
                SetKeyValue(petNew->def, "radius", "256");
                SetKeyValue(petNew->def, "height", "128");
            }
            else if (ec->nShowFlags & 0x80)
                SetKeyValue(petNew->def, "radius", "256");
            else if (!stricmp(name, "trigger_multiple") || !stricmp(name, "trigger_damage") || !stricmp(name, "trigger_once") ||
                     !stricmp(name, "trigger_hurt") || !stricmp(name, "trigger_lookat") || !stricmp(name, "trigger_use") ||
                     !stricmp(name, "trigger_use_touch"))
                Trigger_SetCurrentDefaultMaterial("trigger");
            else if (!stricmp(name, "trigger_friendlychain"))
                Trigger_SetCurrentDefaultMaterial("aitrig");
            else if (!stricmp(name, "info_volume"))
                Trigger_SetCurrentDefaultMaterial("volume");
        }
        else
        {
            SetInspectorMode(0x80);
            PostMessage(g_qeglobals.d_hwndEntity, WM_COMMAND, 0x50e, 0);
        }
        Undo_TouchEntity(petNew->def);
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
}

// 0x0044b9b0: Q3Radiant CreateEntityBrush, a 32 unit placeholder brush at the click
brush_t *CreateEntityBrush(int x, int y, CXYWnd *pWnd)
{
    float mins[3], maxs[3];
    pWnd->SnapToPoint(x, y, mins);
    x += 32;
    y += 32;
    pWnd->SnapToPoint(x, y, maxs);
    int nDim = (pWnd->m_nViewType == XY) ? 2 : (pWnd->m_nViewType == YZ) ? 0 : 1;
    mins[nDim] = g_qeglobals.d_gridsize * ((int)(g_qeglobals.d_new_brush_bottom[nDim] / g_qeglobals.d_gridsize));
    maxs[nDim] = g_qeglobals.d_gridsize * ((int)(g_qeglobals.d_new_brush_top[nDim] / g_qeglobals.d_gridsize));
    if (maxs[nDim] <= mins[nDim])
        maxs[nDim] = mins[nDim] + g_qeglobals.d_gridsize;
    int i = 0;
    do
    {
        if (mins[i] == maxs[i])
            maxs[i] += 16.0f;
        if (mins[i] > maxs[i])
        {
            float temp = mins[i];
            mins[i] = maxs[i];
            maxs[i] = temp;
        }
            i++;
    } while (i < 3);
    brushdef_t *n = Brush_CreateFromTexdef(NULL, &g_qeglobals.d_texturewin.texdef);
    Brush_InitSolid(n, mins, maxs, 0);
    if (!n)
        return NULL;
    Brush_BuildWindings(n, true);
    if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 2)
        SetupVertexSelection();
    Sys_MarkMapModified();
    n->version++;
    Entity_LinkBrush(world_entity->def, n);
    brush_t *b = Brush_AddInstance(n, world_entity);
    Brush_AddToList(b, &selected_brushes);
    return b;
}

// 0x0044bb80: Q3Radiant CreateRightClickEntity
void CreateRightClickEntity(CXYWnd *pWnd, const char *name, int x, int y)
{
    CRect rect;
    pWnd->GetClientRect(rect);
    if (((eclass_t *)Eclass_ForName(name, 0))->fixedsize != 0)
    {
        brush_t *b = selected_brushes.next;
        if (b != &selected_brushes && !stricmp(b->owner->def->eclass->name, "worldspawn"))
        {
            Sys_Printf("Can not create a fixed size entity with brushes selected\n");
            return;
        }
    }
    Undo_Start("create entity");

    if (selected_brushes.next == &selected_brushes)
        CreateEntityBrush(x, rect.Height() - 1 - y, pWnd);
    CreateEntityFromName(name);
    Undo_End();
}

XYWndNode *CXYWnd::DropMenu_FindNode(int id)
{
    for (XYWndNode *node = m_dropNodes.next; node; node = node->next)
    {
        if (node->m_id == id)
            return node;
    }
    return NULL;
}

void CXYWnd::DropMenu_SetNode(const char *name, int id)
{
    for (XYWndNode *node = m_dropNodes.next; node; node = node->next)
    {
        if (node->m_id == id)
        {
            node->m_name = name;
            return;
        }
    }
    XYWndNode *tail = &m_dropNodes;
    while (tail->next)
        tail = tail->next;
    tail->next = new XYWndNode(id, name);
}

// 0x0044bd30: right-click menu entry creates the entity named by the item
void CXYWnd::OnEntityCreate(UINT nID)
{
    if (m_mnuDrop.GetSafeHmenu())
    {
        CString strItem;
        m_mnuDrop.GetMenuString(nID, strItem, MF_BYCOMMAND);
        XYWndNode *node = DropMenu_FindNode(nID);
        if (node)
            CreateRightClickEntity(this, node->m_name, m_ptDown.x, m_ptDown.y);
        else
            CreateRightClickEntity(this, strItem, m_ptDown.x, m_ptDown.y);
        g_nUpdateBits = -1;
    }
}

void CXYWnd::BuildDropMenu()
{
    CString strActive;
    CString strName;
    if (m_mnuDrop.GetSafeHmenu())
        return;
    {
        m_mnuDrop.CreatePopupMenu();
        int nID = 0x5910;

        HMENU hSelect = ::CreateMenu();
        ::AppendMenu(hSelect, MF_STRING, 0x80d8, "Select Complete Tall");
        ::AppendMenu(hSelect, MF_STRING, 0x80d7, "Select Partial Tall");
        ::AppendMenu(hSelect, MF_STRING, 0x80da, "Select Touching");
        ::AppendMenu(hSelect, MF_STRING, 0x80f0, "Select Inside");
        ::AppendMenu(hSelect, MF_STRING, 0x816c, "Select Targetname");
        m_mnuDrop.AppendMenu(MF_POPUP, (UINT)hSelect, "Select");

        HMENU hPrefab = ::CreateMenu();
        ::AppendMenu(hPrefab, MF_STRING, 0x8195, "Enter Prefab");
        ::AppendMenu(hPrefab, MF_STRING, 0x8196, "Leave Prefab");
        m_mnuDrop.AppendMenu(MF_POPUP, (UINT)hPrefab, "Prefab");
        m_mnuDrop.AppendMenu(MF_SEPARATOR, nID++, "");

        m_mnuDrop.AppendMenu(MF_STRING, 0x810b, "Ungroup Entity");
        m_mnuDrop.AppendMenu(MF_STRING, 0x8113, "Make Structural");
        m_mnuDrop.AppendMenu(MF_STRING, 0x8112, "Make Detail");
        m_mnuDrop.AppendMenu(MF_STRING, 196, "Make Weapon Clip");
        m_mnuDrop.AppendMenu(MF_STRING, 197, "Make Non-Colliding");
        m_mnuDrop.AppendMenu(MF_SEPARATOR, nID++, "");

        m_mnuDrop.AppendMenu(MF_STRING, 0x81c7, "Make Split Coplanar Geo");
        m_mnuDrop.AppendMenu(MF_STRING, 0x81c8, "Make Don't Split Coplanar Geo");
        m_mnuDrop.AppendMenu(MF_SEPARATOR, nID++, "");

        HMENU menu = NULL;
        for (eclass_t *e = eclass; e; e = e->next)
        {
            strName = e->name;
            int n_ = strName.Find("_");
            if (n_ > 0)
            {
                CString strLeft = strName.Left(n_);
                CString strRight = strName.Right(strName.GetLength() - n_ - 1);
                if (strLeft == strActive)
                {
#line 1264
                    assert(menu);
                    DropMenu_SetNode(strName, nID);
                    ::AppendMenu(menu, MF_STRING, nID++, strRight);
                }
                else
                {
                    if (menu)
                        m_mnuDrop.AppendMenu(MF_POPUP, (UINT)menu, strActive);
                    strActive = strLeft;
                    DropMenu_SetNode(strName, nID);
                    menu = ::CreateMenu();
                    ::AppendMenu(menu, MF_STRING, nID++, strRight);
                }
            }
            else
            {
                if (menu)
                {
                    m_mnuDrop.AppendMenu(MF_POPUP, (UINT)menu, strActive);
                    menu = NULL;
                }
                strActive = "";
                m_mnuDrop.AppendMenu(MF_STRING, nID++, strName);
            }
        }
    }
}

void CXYWnd::HandleDrop()
{
    if (g_PrefsDlg.m_bRightClick)
    {
        if (!m_mnuDrop.GetSafeHmenu())
            BuildDropMenu();
        CPoint ptMouse;
        GetCursorPos(&ptMouse);
        m_mnuDrop.TrackPopupMenu(TPM_RIGHTBUTTON, ptMouse.x, ptMouse.y, this);
    }
}


void CXYWnd::XY_Init()
{
    m_vOrigin[0] = 0;
    m_vOrigin[1] = 20;
    m_vOrigin[2] = 46;
    m_fScale = 1;
}

void CXYWnd::SnapToPoint(int x, int y, float point[3])
{
    if (g_PrefsDlg.m_bNoClamp)
        XY_ToPoint(x, y, point);
    else
        XY_ToGridPoint(x, y, point);
}

void CXYWnd::XY_ToPoint(int x, int y, float point[3])
{
    float fx = x;
    float fy = y;
    float fw = m_nWidth;
    float fh = m_nHeight;
    if (m_nViewType == XY)
    {
        point[0] = m_vOrigin[0] + (fx - fw / 2) / m_fScale;
        point[1] = m_vOrigin[1] + (fy - fh / 2) / m_fScale;
    }
    else
    {
        if (m_nViewType == YZ)
            point[1] = m_vOrigin[1] + (fx - fw / 2) / m_fScale;
        else
            point[0] = m_vOrigin[0] + (fx - fw / 2) / m_fScale;
        point[2] = m_vOrigin[2] + (fy - fh / 2) / m_fScale;
    }
}

void CXYWnd::XY_ToGridPoint(int x, int y, float point[3])
{
    if (m_nViewType == XY)
    {
        point[0] = m_vOrigin[0] + (x - m_nWidth / 2) / m_fScale;
        point[1] = m_vOrigin[1] + (y - m_nHeight / 2) / m_fScale;
        point[0] = floor(point[0] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
        point[1] = floor(point[1] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
    }
    else if (m_nViewType == YZ)
    {
        point[1] = m_vOrigin[1] + (x - m_nWidth / 2) / m_fScale;
        point[2] = m_vOrigin[2] + (y - m_nHeight / 2) / m_fScale;
        point[1] = floor(point[1] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
        point[2] = floor(point[2] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
    }
    else
    {
        point[0] = m_vOrigin[0] + (x - m_nWidth / 2) / m_fScale;
        point[2] = m_vOrigin[2] + (y - m_nHeight / 2) / m_fScale;
        point[0] = floor(point[0] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
        point[2] = floor(point[2] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
    }
}

// Pick-ray start and direction for a view point (the head of Q3 XY_MouseDown).
void CXYWnd::GetPickRay(int x, int y, float origin[3], float dir[3])
{
    XY_ToPoint(x, y, origin);
    dir[0] = 0;
    dir[1] = 0;
    dir[2] = 0;
    if (m_nViewType == XY)
    {
        origin[2] = 131072;
        dir[2] = -1;
    }
    else if (m_nViewType == YZ)
    {
        origin[0] = 131072;
        dir[0] = -1;
    }
    else
    {
        origin[1] = 131072;
        dir[1] = -1;
    }
}




// 0x0044c620: drag-select volume callback, four side planes from the rectangle corners.
void XY_DragSelectPlanes(int left, int top, int right, int bottom, float *out)
{
    plane_t *planes = (plane_t *)out;
    vec3_t origin[4];
    vec3_t dir, edge;
    int x0 = (left < right) ? left : right;
    int x1 = left - x0 + right;
    int y0 = (top < bottom) ? top : bottom;
    int y1 = top - y0 + bottom;
    CXYWnd *xy = g_pParentWnd->m_pActiveXY;

    if (xy->m_nViewType == XZ)
    {
        xy->GetPickRay(x0, y0, origin[0], dir);
        xy->GetPickRay(x1, y0, origin[1], dir);
        xy->GetPickRay(x1, y1, origin[2], dir);
        xy->GetPickRay(x0, y1, origin[3], dir);
    }
    else
    {
        xy->GetPickRay(x0, y0, origin[0], dir);
        xy->GetPickRay(x0, y1, origin[1], dir);
        xy->GetPickRay(x1, y1, origin[2], dir);
        xy->GetPickRay(x1, y0, origin[3], dir);
    }
    for (int i = 0; i < 4; i++)
    {
        VectorSubtract(origin[i], origin[(i + 3) & 3], edge);
        Vec3Cross(edge, dir, planes[i].normal);
        const float *normal = planes[i].normal;
        planes[i].dist = origin[i][0] * normal[0] + origin[i][1] * normal[1] + origin[i][2] * normal[2];
        planes[i].type = -1;
    }
}

// 0x0044c8a0: Q3Radiant CXYWnd::XY_MouseDown plus the CoD2 alt-click move/clone paths.
#define AltDown() ((bool)((unsigned)GetAsyncKeyState(VK_MENU) >> 15 & 1))

void CXYWnd::XY_MouseDown(int x, int y, int buttons)
{
    float point[3];
    float origin[3], dir[3], right[3], up[3];
    int nMouseButton = g_PrefsDlg.m_nMouseButtons == 2 ? MK_RBUTTON : MK_MBUTTON;

    m_nButtonstate = buttons;
    m_nPressx = x;
    m_nPressy = y;
    VectorClear(m_vPressdelta);

    GetPickRay(x, y, origin, dir);
    XY_ToPoint(x, y, point);

    float fScale = 1 / m_fScale;
    if (m_nViewType == 2)
    {
        right[0] = fScale;
        right[1] = 0;
        right[2] = 0;
        up[0] = 0;
        up[1] = fScale;
        up[2] = 0;
    }
    else if (m_nViewType == 0)
    {
        right[1] = fScale;
        right[2] = 0;
        right[0] = 0;
        up[0] = 0;
        up[2] = fScale;
        up[1] = 0;
    }
    else
    {
        right[0] = fScale;
        right[2] = 0;
        right[1] = 0;
        up[0] = 0;
        up[2] = fScale;
        up[1] = 0;
    }

    m_bPress_selection = (selected_brushes.next != &selected_brushes);
    GetCursorPos(&m_ptCursor);

    if (buttons == (MK_CONTROL | nMouseButton) && AltDown())
    {
        if (selected_brushes.next == &selected_brushes)
            return;
        Select_ResetMode();
        float mid[3], dst[3], move[3];
        Select_GetMid(mid);
        dst[0] = mid[0];
        dst[1] = mid[1];
        dst[2] = mid[2];
        SnapToPoint(x, y, dst);
        move[0] = dst[0] - mid[0];
        move[1] = dst[1] - mid[1];
        move[2] = dst[2] - mid[2];
        Select_Move(move, 0);
        g_nUpdateBits = -1;
        return;
    }

    if (AltDown() && (buttons == (MK_LBUTTON | MK_CONTROL) || buttons == (MK_SHIFT | nMouseButton))
        && g_qeglobals.d_select_mode != 4)
    {
        if (selected_brushes.next == &selected_brushes)
            return;
        Select_ResetMode();
        brush_t *single = NULL;
        if (buttons & MK_SHIFT)
        {
            if (selected_brushes.next->next != &selected_brushes)
            {
                Sys_Printf("can only alt + shift + middle click if a single brush is selected");
                return;
            }
            single = selected_brushes.next;
        }
        float mid[3], dst[3], move[3];
        Select_GetMid(mid);
        int save = g_qeglobals.d_gridsize;
        g_qeglobals.d_gridsize = 0;
        Clone_Selection();
        g_qeglobals.d_gridsize = save;
        Undo_Start("duplicate");

        Undo_AddBrushList((brush_t *)&selected_brushes);
        dst[0] = mid[0];
        dst[1] = mid[1];
        dst[2] = mid[2];
        SnapToPoint(x, y, dst);
        move[0] = dst[0] - mid[0];
        move[1] = dst[1] - mid[1];
        move[2] = dst[2] - mid[2];
        Select_Move(move, 0);
        if (single)
        {
#line 1614
            assert(selected_brushes.next != &selected_brushes);
            brush_t *clone = selected_brushes.next;
            Select_Deselect(1);
            Select_Brush(single, 1, 0, 0);
            Select_Brush(clone, 1, 0, 0);
            ConnectEntities();
        }
        Undo_TouchBrushList((brush_t *)&selected_brushes);
        Undo_End();
        g_nUpdateBits = -1;
        return;
    }

    if (buttons == MK_LBUTTON || buttons == (MK_LBUTTON | MK_SHIFT) || buttons == (MK_LBUTTON | MK_CONTROL)
        || buttons == (MK_LBUTTON | MK_CONTROL | MK_SHIFT)
        || ((buttons == MK_RBUTTON || buttons == (MK_RBUTTON | MK_SHIFT)) && AltDown()))
    {
        if (g_qeglobals.d_select_mode == 8)
        {
            XY_ToGridPoint(x, y, point);
            if (g_qeglobals.selectObject)
                g_qeglobals.selectObject->addPoint(point[0], point[1], point[2]);
            return;
        }
        int nView = (m_nViewType == 2) ? 2 : (m_nViewType == 0) ? 0x400 : 0x200;
        g_bSameView = (nView == g_nPatchClickedView);
        g_nPatchClickedView = nView;
        Drag_Begin(x, y, buttons, right, up, origin, dir, XY_DragSelectPlanes);
        return;
    }

    if (m_nButtonstate == (MK_CONTROL | nMouseButton))
    {
        VectorCopyXY(point, g_pParentWnd->m_pCamWnd->m_Camera.origin);
        g_nUpdateBits |= 5;
    }

    if ((g_PrefsDlg.m_nMouseButtons == 3 && m_nButtonstate == MK_MBUTTON)
        || (g_PrefsDlg.m_nMouseButtons == 2 && m_nButtonstate == (MK_SHIFT | MK_CONTROL | MK_RBUTTON)))
    {
        CCamWnd *cam = g_pParentWnd->m_pCamWnd;
        point[0] -= cam->m_Camera.origin[0];
        point[1] -= cam->m_Camera.origin[1];
        point[2] -= cam->m_Camera.origin[2];
        int n1 = (m_nViewType == 2) ? 1 : 2;
        int n2 = (m_nViewType == 0) ? 1 : 0;
        int nAngle = (m_nViewType == 2) ? 1 : 0;
        if (point[n1] || point[n2])
        {
            cam->m_Camera.angles[nAngle] = atan2(point[n1], point[n2]) * (180 / 3.14159265358979323846f);
            g_nUpdateBits |= 0x104;
        }
    }

    if (m_nButtonstate == (MK_SHIFT | nMouseButton))
    {
        if (RotateMode() || g_bPatchBendMode)
        {
            SnapToPoint(x, y, point);
            VectorCopyXY(point, g_vRotateOrigin);
            if (g_bPatchBendMode)
            {
                g_vBendOrigin[0] = point[0];
                g_vBendOrigin[1] = point[1];
                g_vBendOrigin[2] = point[2];
            }
            g_nUpdateBits |= 2;
            return;
        }
        SnapToPoint(x, y, point);
        if (m_nViewType == 2)
        {
            z.origin[0] = point[0];
            z.origin[1] = point[1];
        }
        else if (m_nViewType == 0)
        {
            z.origin[0] = point[1];
            z.origin[1] = point[2];
        }
        else
        {
            z.origin[0] = point[0];
            z.origin[1] = point[2];
        }
        g_nUpdateBits |= 0xc;
    }
}

void CXYWnd::XY_MouseUp(int x, int y, int buttons)
{
    Drag_MouseUp(buttons);
    if (!m_bPress_selection)
        g_nUpdateBits = -1;
    m_nButtonstate = 0;
    while (ShowCursor(TRUE) < 0)
        ;
}

BOOL CXYWnd::DragDelta(int x, int y, float move[3])
{
    float xvec[3];
    float yvec[3];
    float delta[3];
    int i;

    xvec[0] = 1.0f / m_fScale;
    xvec[1] = xvec[2] = 0;
    yvec[1] = 1.0f / m_fScale;
    yvec[0] = yvec[2] = 0;

    for (i = 0; i < 3; i++)
    {
        delta[i] = (x - m_nPressx) * xvec[i] + (y - m_nPressy) * yvec[i];
        if (!g_PrefsDlg.m_bNoClamp)
            delta[i] = (float)(floor(delta[i] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize);
    }
    move[0] = delta[0] - m_vPressdelta[0];
    move[1] = delta[1] - m_vPressdelta[1];
    move[2] = delta[2] - m_vPressdelta[2];
    m_vPressdelta[0] = delta[0];
    m_vPressdelta[1] = delta[1];
    m_vPressdelta[2] = delta[2];

    if (move[0] || move[1] || move[2])
        return TRUE;
    return FALSE;
}

// 0x0044d0c0: Q3Radiant CXYWnd::NewBrushDrag.
void CXYWnd::NewBrushDrag(int x, int y)
{
    float mins[3], maxs[3], junk[3];
    int i;
    float temp;

    if (!DragDelta(x, y, junk))
        return;

    int nDim = (m_nViewType == XY) ? 2 : (m_nViewType == YZ) ? 0 : 1;

    SnapToPoint(m_nPressx, m_nPressy, mins);
    mins[nDim] = g_qeglobals.d_gridsize * ((int)(g_qeglobals.d_new_brush_bottom[nDim] / g_qeglobals.d_gridsize));
    SnapToPoint(x, y, maxs);
    maxs[nDim] = g_qeglobals.d_gridsize * ((int)(g_qeglobals.d_new_brush_top[nDim] / g_qeglobals.d_gridsize));
    if (maxs[nDim] <= mins[nDim])
        maxs[nDim] = mins[nDim] + g_qeglobals.d_gridsize;

    for (i = 0; i < 3; i++)
    {
        if (mins[i] == maxs[i])
            return;
        if (mins[i] > maxs[i])
        {
            temp = mins[i];
            mins[i] = maxs[i];
            maxs[i] = temp;
        }
    }

    if (selected_brushes.next != &selected_brushes)
    {
        Brush_Build(selected_brushes.next->def, mins, maxs);
    }
    else
    {
        brushdef_t *n = Brush_CreateFromTexdef(NULL, &g_qeglobals.d_texturewin.texdef);
        Brush_InitSolid(n, mins, maxs, 0);
        if (!n)
            return;
        Brush_BuildWindings(n, true);
        if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 2)
            SetupVertexSelection();
        Sys_MarkMapModified();
        n->version++;
        Entity_LinkBrush(world_entity->def, n);
        Brush_AddToList(Brush_AddInstance(n, world_entity), &selected_brushes);
    }

    float vSize[3];
    vSize[0] = maxs[0] - mins[0];
    vSize[1] = maxs[1] - mins[1];
    vSize[2] = maxs[2] - mins[2];
    g_strStatus.Format("Size X:: %.1f  Y:: %.1f  Z:: %.1f", vSize[0], vSize[1], vSize[2]);
    g_pParentWnd->SetStatusText(2, g_strStatus);
    g_nUpdateBits |= 3;
}

// 0x0044d320: Q3Radiant CXYWnd::XY_MouseMoved.
void CXYWnd::XY_MouseMoved(int x, int y, int buttons)
{
    float point[3];
    float origin[3], dir[3];

    if (!m_nButtonstate)
    {
        if (g_bCrossHairs)
        {
            ::ShowCursor(FALSE);
            g_nUpdateBits |= 6;
            ::ShowCursor(TRUE);
        }
        return;
    }

    if (m_nButtonstate == MK_LBUTTON && !m_bPress_selection && g_qeglobals.d_select_mode == 0)
    {
        NewBrushDrag(x, y);
        return;
    }

    if ((m_nButtonstate & MK_LBUTTON) || (m_nButtonstate == (MK_RBUTTON | MK_SHIFT) && AltDown()))
    {
        if (!g_qeglobals.d_dragSelected && !g_qeglobals.d_dragDeselected)
        {
            GetPickRay(x, y, origin, dir);
            Drag_MouseMoved(x, y, buttons, origin, dir);
            g_nUpdateBits |= 0x10c;
            return;
        }
        if (g_qeglobals.d_select_mode == 14 || g_qeglobals.d_select_mode == 15 || g_qeglobals.d_select_mode == 16 || g_qeglobals.d_select_mode == 17)
        {
            g_qeglobals.d_dragSelected = false;
            g_qeglobals.d_dragDeselected = false;
            return;
        }
        if (buttons == 5 || buttons == 9 && AltDown() || buttons == 13)
        {
            XY_MouseDown(x, y, buttons);
            return;
        }
        g_qeglobals.d_dragSelected = false;
        g_qeglobals.d_dragDeselected = false;
        return;
    }

    if (g_qeglobals.d_select_mode == 10 && m_nButtonstate == MK_RBUTTON && AltDown())
    {
        GetPickRay(x, y, origin, dir);
        Drag_MouseMoved(x, y, buttons, origin, dir);
        g_nUpdateBits |= 0x10c;
        return;
    }

    int nMouseButton = g_PrefsDlg.m_nMouseButtons == 2 ? MK_RBUTTON : MK_MBUTTON;

    if (m_nButtonstate == (MK_CONTROL | nMouseButton) && !AltDown())
    {
        SnapToPoint(x, y, point);
        VectorCopyXY(point, g_pParentWnd->m_pCamWnd->m_Camera.origin);
        g_nUpdateBits |= 5;
        return;
    }

    if (m_nButtonstate == (MK_SHIFT | nMouseButton))
    {
        if (RotateMode() || g_bPatchBendMode)
        {
            SnapToPoint(x, y, point);
            VectorCopyXY(point, g_vRotateOrigin);
            if (g_bPatchBendMode)
            {
                g_vBendOrigin[0] = point[0];
                g_vBendOrigin[1] = point[1];
                g_vBendOrigin[2] = point[2];
            }
            g_nUpdateBits |= 2;
            return;
        }
        SnapToPoint(x, y, point);
        if (m_nViewType == XY)
        {
            z.origin[0] = point[0];
            z.origin[1] = point[1];
            g_nUpdateBits |= 0xc;
            return;
        }
        if (m_nViewType == YZ)
        {
            z.origin[0] = point[1];
            z.origin[1] = point[2];
            g_nUpdateBits |= 0xc;
            return;
        }
        z.origin[0] = point[0];
        z.origin[1] = point[2];
        g_nUpdateBits |= 0xc;
        return;
    }

    if ((g_PrefsDlg.m_nMouseButtons == 3 && m_nButtonstate == MK_MBUTTON)
        || (g_PrefsDlg.m_nMouseButtons == 2 && m_nButtonstate == (MK_SHIFT | MK_CONTROL | MK_RBUTTON)))
    {
        SnapToPoint(x, y, point);
        CCamWnd *cam = g_pParentWnd->m_pCamWnd;
        point[0] -= cam->m_Camera.origin[0];
        point[1] -= cam->m_Camera.origin[1];
        point[2] -= cam->m_Camera.origin[2];
        int n1 = (m_nViewType == XY) ? 1 : 2;
        int n2 = (m_nViewType == YZ) ? 1 : 0;
        int nAngle = (m_nViewType == XY) ? 1 : 0;
        if (point[n1] || point[n2])
        {
            cam->m_Camera.angles[nAngle] = atan2(point[n1], point[n2]) * (180 / 3.14159265358979323846f);
            g_nUpdateBits |= 0x104;
        }
        return;
    }

    if (m_nButtonstate == MK_RBUTTON)
    {
        Sys_GetCursorPos(&x, &y);
        if (x != m_ptCursor.x || y != m_ptCursor.y)
        {
            int nDim1 = (m_nViewType == YZ) ? 1 : 0;
            int nDim2 = (m_nViewType == XY) ? 1 : 2;
            m_vOrigin[nDim1] -= (x - m_ptCursor.x) / m_fScale;
            m_vOrigin[nDim2] += (y - m_ptCursor.y) / m_fScale;
            SetCursorPos(m_ptCursor.x, m_ptCursor.y);
            ::ShowCursor(FALSE);
            g_nUpdateBits |= 6;
        }
    }
}


static inline int XYAddLine(XYVert *verts, int n, int d1, int d2, int d3, float x0, float y0, float x1, float y1, float z, unsigned color)
{
    verts[n].xyz[d1] = x0;
    verts[n].xyz[d2] = y0;
    verts[n].xyz[d3] = z;
    verts[n].color = color;
    verts[n + 1].xyz[d1] = x1;
    verts[n + 1].xyz[d2] = y1;
    verts[n + 1].xyz[d3] = z;
    verts[n + 1].color = color;
    return n + 2;
}

#define XY_ADDLINE(x0, y0, x1, y1) \
    { \
        verts[n].xyz[nDim1] = (x0); verts[n].xyz[nDim2] = (y0); verts[n].xyz[nDim3] = -131072.0f; *(unsigned *)verts[n].color = color; n++; \
        verts[n].xyz[nDim1] = (x1); verts[n].xyz[nDim2] = (y1); verts[n].xyz[nDim3] = -131072.0f; *(unsigned *)verts[n].color = color; n++; \
    }

// 0x0044d7e0: coordinate grid with minor/major lines and labels
void CXYWnd::XY_DrawGrid()
{
    GfxPointVertex verts[4096];
    char text[32];
    unsigned color;
    float x, y;
    vec3_t pos, pos2, up, right;

    float w = (float)(m_nWidth / 2) / m_fScale;
    float h = (float)(m_nHeight / 2) / m_fScale;
    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    int nDim3 = 3 - nDim1 - nDim2;

    float xb = m_vOrigin[nDim1] - w;
    if (xb < region_mins[nDim1])
        xb = region_mins[nDim1];
    xb = floorf(xb / 64) * 64;
    float xe = w + m_vOrigin[nDim1];
    if (xe > region_maxs[nDim1])
        xe = region_maxs[nDim1];
    xe = ceil(xe / 64) * 64;
    float yb = m_vOrigin[nDim2] - h;
    if (yb < region_mins[nDim2])
        yb = region_mins[nDim2];
    yb = floorf(yb / 64) * 64;
    float ye = h + m_vOrigin[nDim2];
    if (ye > region_maxs[nDim2])
        ye = region_maxs[nDim2];
    ye = ceil(ye / 64) * 64;

    int step = (int)(6.4 / m_fScale);
    if (step < 64)
        step = 64;
    else
    {
        int s = 1;
        while (s < step)
            s <<= 1;
        step = s;
    }

    if (g_qeglobals.d_showgrid)
    {
        int n = 0;
        if (m_fScale > 0.1f && (float)g_qeglobals.d_gridsize * m_fScale >= 4.0f && !Vector4Compare(g_qeglobals.d_savedinfo.colors[2], g_qeglobals.d_savedinfo.colors[1]))
        {
            re.ColorToBytes(g_qeglobals.d_savedinfo.colors[2], &color);
            for (x = xb; x < xe; x += (float)g_qeglobals.d_gridsize)
                if (((int)x & 63) != 0)
                    XY_ADDLINE(x, yb, x, ye);
            for (y = yb; y < ye; y += (float)g_qeglobals.d_gridsize)
                if (((int)y & 63) != 0)
                    XY_ADDLINE(xb, y, xe, y);
        }
        re.ColorToBytes(g_qeglobals.d_savedinfo.colors[3], &color);
        for (x = xb; x <= xe; x += (float)step)
            XY_ADDLINE(x, yb, x, ye);
        for (y = yb; y <= ye; y += (float)step)
            XY_ADDLINE(xb, y, xe, y);
        re.AddLines(n / 2, 1, verts);
    }

    if (g_qeglobals.d_savedinfo.exclude2 & 0x80)
        return;

    VectorClear(right);
    right[nDim2] = -1.0f / m_fScale;
    VectorClear(up);
    up[nDim1] = -1.0f / m_fScale;
    pos[nDim2] = (float)(h + m_vOrigin[nDim2] - 1.0f / m_fScale);
    pos[nDim3] = 0;
    for (x = xb; x < xe; x += (float)step)
    {
        sprintf(text, "%.0f", x);
        pos[nDim1] = x;
        Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pos, pos2);
        re.DrawText(text, g_qeglobals.d_font_list, pos2, right, up, g_qeglobals.d_savedinfo.colors[8]);
    }

    VectorClear(right);
    right[nDim1] = 1.0f / m_fScale;
    VectorClear(up);
    up[nDim2] = -1.0f / m_fScale;
    pos[nDim1] = (float)(m_vOrigin[nDim1] - w + 1.0f / m_fScale);
    pos[nDim3] = 0;
    for (y = yb; y < ye; y += (float)step)
    {
        sprintf(text, "%.0f", y);
        pos[nDim2] = 1.0f / m_fScale + y;
        Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pos, pos2);
        re.DrawText(text, g_qeglobals.d_font_list, pos2, right, up, g_qeglobals.d_savedinfo.colors[8]);
    }

    const char *name;
    if (m_nViewType == XY)
        name = "XY Top";
    else if (m_nViewType == XZ)
        name = "XZ Front";
    else
        name = "YZ Side";
    pos[nDim1] = m_vOrigin[nDim1] - w + 35.0f / m_fScale;
    pos[nDim2] = h + m_vOrigin[nDim2] - 20.0f / m_fScale;
    Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pos, pos2);
    re.DrawText(name, g_qeglobals.d_font_list, pos2, right, up, g_qeglobals.d_savedinfo.colors[m_bActive ? 13 : 8]);
}


// 0x0044e4b0: 1024-unit block grid with "%i,%i" block labels (Q3 XY_DrawBlockGrid)
void CXYWnd::XY_DrawBlockGrid()
{
    GfxPointVertex verts[0x552];
    char text[32];
    unsigned color;
    float x, y;
    vec3_t pts[2], right, up, pos2;

    float scale = 0.5f / m_fScale;
    int w = (int)(m_nWidth * scale);
    int h = (int)(m_nHeight * scale);
    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    int nDim3 = 3 - nDim1 - nDim2;

    float xb = m_vOrigin[nDim1] - w;
    if (xb < region_mins[nDim1])
        xb = region_mins[nDim1];
    xb = floorf(xb / 1024) * 1024;
    float xe = w + m_vOrigin[nDim1];
    if (xe > region_maxs[nDim1])
        xe = region_maxs[nDim1];
    xe = ceil(xe / 1024) * 1024;
    float yb = m_vOrigin[nDim2] - h;
    if (yb < region_mins[nDim2])
        yb = region_mins[nDim2];
    yb = floorf(yb / 1024) * 1024;
    float ye = h + m_vOrigin[nDim2];
    if (ye > region_maxs[nDim2])
        ye = region_maxs[nDim2];
    ye = ceil(ye / 1024) * 1024;

    re.ColorToBytes(g_qeglobals.d_savedinfo.colors[7], &color);
    pts[0][nDim3] = 131072.0f;
    pts[1][nDim3] = 131072.0f;
    pts[0][nDim2] = yb;
    pts[1][nDim2] = ye;
    int n = 0;
    for (x = xb; x <= xe; x += 1024.0f)
    {
        pts[0][nDim1] = x;
        pts[1][nDim1] = x;
        n = R_Add3DLine(verts, pts[0], pts[1], &color, 2, n, 0x552);
    }
    pts[0][nDim1] = xb;
    pts[1][nDim1] = xe;
    for (y = yb; y <= ye; y += 1024.0f)
    {
        pts[0][nDim2] = y;
        pts[1][nDim2] = y;
        n = R_Add3DLine(verts, pts[0], pts[1], &color, 2, n, 0x552);
    }
    if (n)
        re.AddLines(n / 2, 2, verts);

    up[nDim1] = 0;
    right[nDim1] = 1.0f / m_fScale;
    right[nDim2] = 0;
    right[nDim3] = 0;
    up[nDim2] = -1.0f / m_fScale;
    up[nDim3] = 0;
    for (x = xb; x < xe; x += 1024.0f)
    {
        for (y = yb; y < ye; y += 1024.0f)
        {
            sprintf(text, "%i,%i", I_ffloor(x / 1024), I_ffloor(y / 1024));
            pts[0][nDim1] = x + 512.0f;
            pts[0][nDim2] = y + 512.0f;
            pts[0][nDim3] = 131072.0f;
            Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pts[0], pos2);
            re.DrawText(text, g_qeglobals.d_font_list, pos2, right, up, g_qeglobals.d_savedinfo.colors[7]);
        }
    }
}

extern const float colorBlue[4];

// 0x0044eb10: small quad and point at the rotate origin
void CXYWnd::DrawRotateIcon()
{
    float fillColor[4] = {0.8f, 0.1f, 0.9f, 0.25f};
    float pointColor[4] = {1.0f, 0.2f, 1.0f, 1.0f};
    vec3_t c, a, b;
    unsigned color;
    float xyzw[4][4];
    float normal[4][3];
    float st[4][2];
    GfxPointVertex point;
    unsigned char colors[4][4];
    unsigned short indices[6];

    if (m_nViewType == XY)
    {
        c[0] = g_vRotateOrigin[0];
        c[1] = g_vRotateOrigin[1];
        c[2] = 131072.0f;
        VectorSet(a, 0.0f, 4.0f, 0.0f);
        VectorSet(b, 4.0f, 0.0f, 0.0f);
    }
    else if (m_nViewType == YZ)
    {
        c[0] = 131072.0f;
        c[1] = g_vRotateOrigin[1];
        c[2] = g_vRotateOrigin[2];
        VectorSet(b, 0.0f, 4.0f, 0.0f);
        VectorSet(a, 0.0f, 0.0f, 4.0f);
    }
    else
    {
        c[0] = g_vRotateOrigin[0];
        c[1] = 131072.0f;
        c[2] = g_vRotateOrigin[2];
        VectorSet(b, 4.0f, 0.0f, 0.0f);
        VectorSet(a, 0.0f, 0.0f, 4.0f);
    }
    re.ColorToBytes(fillColor, &color);
    {
        vec3_t p;
        VectorSubtract(c, b, p);
        VectorSubtract(p, a, p);
        Vector4Set(xyzw[0], p[0], p[1], p[2], 1.0f);
    }
    VectorSet(normal[0], 0.0f, 0.0f, 1.0f);
    st[0][0] = 0.0f;
    st[0][1] = 0.0f;
    *(unsigned *)colors[0] = color;
    {
        vec3_t p;
        VectorAdd(c, b, p);
        VectorSubtract(p, a, p);
        Vector4Set(xyzw[1], p[0], p[1], p[2], 1.0f);
    }
    VectorSet(normal[1], 0.0f, 0.0f, 1.0f);
    st[1][0] = 0.0f;
    st[1][1] = 0.0f;
    *(unsigned *)colors[1] = color;
    {
        vec3_t p;
        VectorAdd(c, b, p);
        VectorAdd(p, a, p);
        Vector4Set(xyzw[2], p[0], p[1], p[2], 1.0f);
    }
    VectorSet(normal[2], 0.0f, 0.0f, 1.0f);
    st[2][0] = 0.0f;
    st[2][1] = 0.0f;
    *(unsigned *)colors[2] = color;
    {
        vec3_t p;
        VectorSubtract(c, b, p);
        VectorAdd(p, a, p);
        Vector4Set(xyzw[3], p[0], p[1], p[2], 1.0f);
    }
    VectorSet(normal[3], 0.0f, 0.0f, 1.0f);
    st[3][0] = 0.0f;
    st[3][1] = 0.0f;
    *(unsigned *)colors[3] = color;
    indices[0] = 1;
    indices[1] = 0;
    indices[2] = 2;
    indices[3] = 2;
    indices[4] = 0;
    indices[5] = 3;
    re.DrawTris(g_qeglobals.d_white, 3, 6, indices, 4, xyzw, normal, (const unsigned int *)colors, st);
    VectorCopy(c, point.xyz);
    re.ColorToBytes(pointColor, point.color);
    re.DrawPoints(1, 1, &point);
}

// 0x0044eea0: camera position marker with view direction
void CXYWnd::DrawCameraIcon()
{
    GfxPointVertex verts[14];
    unsigned color;
    int d1, d2;
    vec3_t org;
    CCamWnd *cam;
    float a;
    if (m_nViewType == XY)
    {
        d1 = 0;
        d2 = 1;
        cam = g_pParentWnd->m_pCamWnd;
        a = (float)((cam->m_Camera.angles[1] + 45.0f) * 0.017453292f);
    }
    else if (m_nViewType == YZ)
    {
        d1 = 1;
        d2 = 2;
        cam = g_pParentWnd->m_pCamWnd;
        a = (float)((cam->m_Camera.angles[0] + 45.0f) * 0.017453292f);
    }
    else
    {
        d1 = 0;
        d2 = 2;
        cam = g_pParentWnd->m_pCamWnd;
        a = (float)((cam->m_Camera.angles[0] + 45.0f) * 0.017453292f);
    }
    VectorCopy(cam->m_Camera.origin, org);
    org[3 - d1 - d2] = 131072.0f;
    float s, cs;
    FastSinCos(a, &s, &cs);

    VectorCopy(org, verts[0].xyz);
    verts[0].xyz[d1] -= 16.0f;
    VectorCopy(org, verts[1].xyz);
    verts[1].xyz[d2] += 8.0f;
    VectorCopy(verts[1].xyz, verts[2].xyz);
    VectorCopy(org, verts[3].xyz);
    verts[3].xyz[d1] += 16.0f;
    VectorCopy(verts[3].xyz, verts[4].xyz);
    VectorCopy(org, verts[5].xyz);
    verts[5].xyz[d2] -= 8.0f;
    VectorCopy(verts[5].xyz, verts[6].xyz);
    VectorCopy(org, verts[7].xyz);
    verts[7].xyz[d1] -= 16.0f;
    VectorCopy(verts[7].xyz, verts[8].xyz);
    VectorCopy(verts[3].xyz, verts[9].xyz);

    VectorCopy(org, verts[10].xyz);
    verts[10].xyz[d1] += cs * 48.0f;
    verts[10].xyz[d2] += s * 48.0f;
    VectorCopy(org, verts[11].xyz);
    VectorCopy(org, verts[12].xyz);
    verts[12].xyz[d1] += s * 48.0f;
    verts[12].xyz[d2] -= cs * 48.0f;
    VectorCopy(org, verts[13].xyz);

    re.ColorToBytes(colorBlue, &color);
    for (int i = 0; i < 14; i++)
        *(unsigned *)verts[i].color = color;
    re.AddLines(7, 1, verts);
}

// 0x0044f1a0: Z view marker at the z window position (XY view only)
void CXYWnd::DrawZIcon()
{
    if (m_nViewType != XY)
        return;
    float x = z.origin[0];
    float y = z.origin[1];
    unsigned char color[4];
    float xyzw[4][4];
    float normal[4][3];
    float st[4][2];
    unsigned char colors[4][4];
    unsigned short indices[6];
    GfxPointVertex verts[14];

    re.ColorToBytes(colorBlue, color);
    color[3] = 0x40;

    xyzw[0][0] = x - 8.0f; xyzw[0][1] = y - 8.0f; xyzw[0][2] = 131072.0f; xyzw[0][3] = 1.0f;
    st[0][0] = 0.0f; st[0][1] = 0.0f;
    VectorSet(normal[0], 0.0f, 0.0f, 1.0f);
    *(unsigned *)colors[0] = *(unsigned *)color;

    xyzw[1][0] = x + 8.0f; xyzw[1][1] = y - 8.0f; xyzw[1][2] = 131072.0f; xyzw[1][3] = 1.0f;
    st[1][0] = 1.0f; st[1][1] = 0.0f;
    VectorSet(normal[1], 0.0f, 0.0f, 1.0f);
    *(unsigned *)colors[1] = *(unsigned *)color;

    xyzw[2][0] = x + 8.0f; xyzw[2][1] = y + 8.0f; xyzw[2][2] = 131072.0f; xyzw[2][3] = 1.0f;
    st[2][0] = 1.0f; st[2][1] = 1.0f;
    VectorSet(normal[2], 0.0f, 0.0f, 1.0f);
    *(unsigned *)colors[2] = *(unsigned *)color;

    xyzw[3][0] = x - 8.0f; xyzw[3][1] = y + 8.0f; xyzw[3][2] = 131072.0f; xyzw[3][3] = 1.0f;
    st[3][0] = 0.0f; st[3][1] = 1.0f;
    VectorSet(normal[3], 0.0f, 0.0f, 1.0f);
    *(unsigned *)colors[3] = *(unsigned *)color;

    indices[0] = 1;
    indices[1] = 0;
    indices[2] = 2;
    indices[3] = 2;
    indices[4] = 0;
    indices[5] = 3;
    re.DrawTris(g_qeglobals.d_white, 3, 6, indices, 4, xyzw, normal, (const unsigned int *)colors, st);

    VectorSet(verts[0].xyz, x - 8.0f, y - 8.0f, 131072.0f);
    VectorSet(verts[1].xyz, x + 8.0f, y - 8.0f, 131072.0f);
    VectorSet(verts[2].xyz, x + 8.0f, y - 8.0f, 131072.0f);
    VectorSet(verts[3].xyz, x + 8.0f, y + 8.0f, 131072.0f);
    VectorSet(verts[4].xyz, x + 8.0f, y + 8.0f, 131072.0f);
    VectorSet(verts[5].xyz, x - 8.0f, y + 8.0f, 131072.0f);
    VectorSet(verts[6].xyz, x - 8.0f, y + 8.0f, 131072.0f);
    VectorSet(verts[7].xyz, x - 8.0f, y - 8.0f, 131072.0f);
    VectorSet(verts[8].xyz, x - 4.0f, y + 4.0f, 131072.0f);
    VectorSet(verts[9].xyz, x + 4.0f, y + 4.0f, 131072.0f);
    VectorSet(verts[10].xyz, x + 4.0f, y + 4.0f, 131072.0f);
    VectorSet(verts[11].xyz, x - 4.0f, y - 4.0f, 131072.0f);
    VectorSet(verts[12].xyz, x - 4.0f, y - 4.0f, 131072.0f);
    VectorSet(verts[13].xyz, x + 4.0f, y - 4.0f, 131072.0f);

    re.ColorToBytes(colorBlue, color);
    for (int i = 0; i < 14; i++)
        *(unsigned *)verts[i].color = *(unsigned *)color;
    re.AddLines(7, 1, verts);
}

// 0x0044f530: every face has a surface flag in the mask (flag word at +0x20)
bool brushdef_t::AllFacesHaveSurfaceFlags(int mask)
{
    for (int i = 0; i < faceCount; i++)
    {
        if (!(faces[i].texdef[0].radMat->flags & mask))
            return false;
    }
    return true;
}

// 0x0044f560: any face has a content flag in the mask (retail calls it at 0x44fd30 in 0x44f630)

bool brushdef_t::AnyFaceHasContents(int mask)
{
    for (int i = 0; i < faceCount; i++)
    {
        if (faces[i].texdef[0].radMat->contents & mask)
            return true;
    }
    return false;
}


// 0x0044f590: any face has a surface flag byte in the mask
bool Brush_AnyFaceHasLayerFlags(brushdef_t *b, int flag)
{
    for (int i = 0; i < b->faceCount; i++)
    {
        if (b->faces[i].texdef[0].radMat->drawFlags & flag)
            return true;
    }
    return false;
}


#line 2572
bool FilterBrush(brush_t *b)
{
    assert(b);
    if (b->hiddenBrush)
        return true;
    return BrushDef_IsFiltered(b->def);
}





static bool AllFacesNameContain(brushdef_t *d, const char *s)
{
    int i = 0;
    while (i < d->faceCount && strstr(d->faces[i].texdef[0].radMat->name, s))
        i++;
    return i == d->faceCount;
}

// 0x0044f630: true when the brush is hidden by the view filters
bool BrushDef_IsFiltered(brushdef_t *b)
{
    char buf[1024];
    char token[1024];
#line 2589
    assert(b);
    if (!b->owner)
        return true;
    if (g_qeglobals.activeMaterial == 1 && !b->owner->eclass->fixedsize && !Brush_AnyFaceHasLayerFlags(b, 2))
        return true;
    const char *name = b->faces[0].texdef[0].radMat->name;
    int i;
    if (g_qeglobals.d_savedinfo.exclude & 0x2000)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "caulk") && !strstr(b->faces[i].texdef[0].radMat->name, "nodraw_decal"))
                break;
        }
        if (i == b->faceCount)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x8000000)
    {
        if (b->AllFacesHaveSurfaceFlags(0x800))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x80000000)
    {
        if (b->AllFacesHaveSurfaceFlags(0x1000000))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x200)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "bcs"))
                break;
        }
        if (i == b->faceCount)
            return true;
        if (KeyValueEquals(b->owner, "targetname", "trigger_location"))
            return true;
        if (KeyValueEquals(b->owner, "targetname", "trigger_landmark"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x800)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "escort"))
                break;
        }
        if (i == b->faceCount)
            return true;
        if (KeyValueEquals(b->owner, "targetname", "escortchain"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x1000)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "kill"))
                break;
        }
        if (i == b->faceCount)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x2000)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "spawner_trigger"))
                break;
        }
        if (i == b->faceCount)
            return true;
        if (KeyValueEquals(b->owner, "targetname", "flood_and_secure"))
            return true;
        if (KeyValueEquals(b->owner, "targetname", "flood_spawner"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x4000)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "stopspawn"))
                break;
        }
        if (i == b->faceCount)
            return true;
        if (KeyValueEquals(b->owner, "targetname", "friendly_spawn"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x8000)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "aitrig"))
                break;
        }
        if (i == b->faceCount)
            return true;
        if (KeyValueEquals(b->owner, "classname", "trigger_friendlychain"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x10000)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            if (!strstr(b->faces[i].texdef[0].radMat->name, "ambient"))
                break;
        }
        if (i == b->faceCount)
            return true;
        if (KeyValueEquals(b->owner, "targetname", "ambient"))
            return true;
        if (KeyValueEquals(b->owner, "targetname", "ambient_volume"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x1000)
    {
        if (strstr(name, "hint") || strstr(name, "skip"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x100)
    {
        if (strstr(name, "goal_volume"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 8)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            if (b->faces[i].texdef[0].radMat->localeBits & TexWnd_GetDecalLocaleBit())
                return true;
        }
        if (strstr(name, "decal"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x400)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            if (b->faces[i].texdef[0].radMat->localeBits & TexWnd_GetDecalLocaleBit())
                return false;
            if (strstr(b->faces[i].texdef[0].radMat->name, "decal"))
                return false;
        }
        return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x20)
    {
        if (strstr(name, "clip"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 8)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            if (b->faces[i].texdef[0].radMat->flags & 0x20)
                return true;
            if ((b->faces[i].texdef[0].radMat->contents & 0x1f00000) == 0x1400000)
                return true;
        }
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x40)
    {
        if ((b->faces[0].contents & 0x8002084) == 0x8000000)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x2000000)
    {
        if (b->faces[0].contents & 0x2080)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 0x10)
    {
        if ((b->faces[0].contents & 0x8000004) == 0x8000004)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x20000000)
    {
        if (b->owner == world_entity->def || !strncmp(b->owner->eclass->name, "func_group", 10))
        {
            if (!(b->faces[0].contents & 0x28000000))
                return true;
        }
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x80)
    {
        if (b->patch && b->patch->type != 0x40)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x8000)
    {
        if (b->patch && b->patch->type == 0x40)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x10000000)
    {
        if (b->faces[0].texdef[0].radMat->flags & 0x20000000)
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 2)
    {
        if (b->AnyFaceHasContents(0x80000000))
            return true;
    }
    if (b->owner == world_entity->def || !strcmp(b->owner->eclass->name, "func_group"))
    {
        if ((g_qeglobals.d_savedinfo.exclude & 0x10) && !(b->faces[0].contents & 0x8000000) && !b->patch && !strstr(name, "portal"))
            return true;
        return false;
    }
    if (g_qeglobals.d_savedinfo.exclude & 2)
    {
        if (strcmp(b->owner->eclass->name, "func_group") && strcmp(b->owner->eclass->name, "light"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x40000000)
    {
        if (strcmp(b->owner->eclass->name, "func_group") && strcmp(b->owner->eclass->name, "misc_model") && strcmp(b->owner->eclass->name, "misc_prefab"))
        {
            if (b->owner->modelClass || b->owner->eclass->defaultmdl || HasKey(b->owner, "model", 0))
                return true;
        }
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x10000)
    {
        if (!strncmp(b->owner->eclass->name, "ammo", 4) || !strncmp(b->owner->eclass->name, "item", 4))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x40000)
    {
        if (!strncmp(b->owner->eclass->name, "info", 4))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x80000)
    {
        if (!strcmp(b->owner->eclass->name, "misc_model"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x100000)
    {
        if (!strncmp(b->owner->eclass->name, "weapon", 6))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x200000)
    {
        if (!strncmp(b->owner->eclass->name, "func", 4))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x800000)
    {
        if (!strncmp(b->owner->eclass->name, "trigger", 7))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x20000)
    {
        if (!strncmp(b->owner->eclass->name, "ai", 2) || !strncmp(b->owner->eclass->name, "actor", 5))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude & 0x1000000)
    {
        if (!strncmp(b->owner->eclass->name, "misc", 4))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 4)
    {
        if ((b->owner->eclass->nShowFlags & 0x20) && strcmp(b->owner->eclass->name, "node_pathnode"))
            return true;
    }
    if (g_qeglobals.d_savedinfo.exclude2 & 1)
    {
        if (!strcmp(b->owner->eclass->name, "node_pathnode"))
            return true;
    }
    const char *src = g_strFilter;
    char *dst = buf;
    while ((*dst++ = *src++))
        ;
    if (g_strFilter.GetLength() > 0)
    {
        char *tok = strtok(buf, ",;");
        if (tok)
            while (*tok == ' ')
                tok++;
        while (tok)
        {
            if (strstr(tok, ":"))
            {
                I_strncpyz(token, tok, sizeof(token));
                char *colon = strstr(token, ":");
                if (colon)
                {
                    *colon++ = 0;
                    if (KeyValueEquals(b->owner, token, colon))
                        return true;
                }
            }
            else
            {
                if (strstr(b->owner->eclass->name, tok))
                    return true;
            }
            tok = strtok(NULL, ",;");
        }
    }
    if (g_qeglobals.d_savedinfo.exclude & 1)
    {
        if (!strncmp(b->owner->eclass->name, "light", 5))
            return b->owner->eclass->nShowFlags & 1;
    }
    if (g_qeglobals.d_savedinfo.exclude & 4)
        return (b->owner->eclass->nShowFlags & 4) ? true : false;
    return false;
}



















static void EntityColor(entityInst_t *e, brush_t *b, unsigned *out)
{
    float color[4];
    const float *c = e->def->eclass->color;
    color[0] = c[0];
    color[1] = c[1];
    color[2] = c[2];
    color[3] = 1.0f;
    Brush_GetEntityLineColor(b->def, color, color);
    re.ColorToBytes(color, out);
}

static inline void Vec3Mad_XY(const float *start, float scale, const float *dir, float *out)
{
    out[0] = start[0] + dir[0] * scale;
    out[1] = start[1] + dir[1] * scale;
    out[2] = start[2] + dir[2] * scale;
}

// 0x004501f0: draws arrows from every entity to the entities its "target" names
void ConnectEntitiesByTargetname(void)
{
    const char *names[0x8000];
    entityInst_t *named[0x8000];
    GfxPointVertex verts[0x552];

    if (*(unsigned char *)0x1129888 & 4)
        return;
    int n = 0;
    for (entityInst_t *e = (entityInst_t *)entityInsts.next; e != &entityInsts && n != 0x8000; e = (entityInst_t *)e->next)
    {
        const char *name = ValueForKey(e->def->epairs, "targetname");
        names[n] = name;
        if (*name && e->brushes.ownerNext != &e->brushes)
            named[n++] = e;
    }
    int numLines = 0;
    for (entityInst_t *e = (entityInst_t *)entityInsts.next; e != &entityInsts; e = (entityInst_t *)e->next)
    {
        const char *psz = ValueForKey(e->def->epairs, "target");
#line 3091
        assert(psz);
        if (!*psz)
            continue;
        brush_t *b = e->brushes.ownerNext;
        if (b == &e->brushes)
            continue;
        if (FilterBrush(b))
            continue;
        bool found = false;
        float a[3], c[3], col[4];
        for (int i = 0; i < n; i++)
        {
            if (strcmp(names[i], psz))
                continue;
            entityInst_t *te = named[i];
            brush_t *tb = te->brushes.ownerNext;
            found = true;
            if (FilterBrush(tb))
                continue;
            Vec3Avg(b->def->mins, b->def->maxs, c);
            Vec3Avg(tb->def->mins, tb->def->maxs, a);
            float d[3];
            VectorSubtract(c, a, d);
            float len = Vec3Normalize(d);
            float px = d[0] * 8.0f;
            float py = d[1] * 8.0f;
            float arrow0[3], arrow1[3];
            arrow0[0] = px - py;
            arrow0[1] = py + px;
            arrow0[2] = 0.0f;
            arrow1[0] = py + px;
            arrow1[1] = py - px;
            arrow1[2] = 0.0f;
#line 3124
            assert(tb->owner && tb->owner == te);
            unsigned color;
            const float *ec = te->def->eclass->color;
            col[0] = ec[0];
            col[1] = ec[1];
            col[2] = ec[2];
            col[3] = 1.0f;
            Brush_GetEntityLineColor(tb->def, col, col);
            re.ColorToBytes(col, &color);
            numLines = R_Add3DLine(verts, a, c, &color, 1, numLines, 0x552);
            int steps = 1 - (int)(len / -256.0f);
            for (int s = 0; s < steps; s++)
            {
                float t = (float)((s + 0.5) * len / steps);
                VectorMA(a, t, d, c);
                float tip[2][3];
                VectorAdd(c, arrow0, tip[0]);
                VectorAdd(c, arrow1, tip[1]);
                numLines = R_Add3DLine(verts, c, tip[0], &color, 1, numLines, 0x552);
                numLines = R_Add3DLine(verts, c, tip[1], &color, 1, numLines, 0x552);
            }
        }
        if (!found)
        {
            brushdef_t *def = b->def;
            Vec3Avg(def->mins, def->maxs, a);
            for (int i = 0; i < 3; i++)
                c[i] = (float)rand() / 32768.0f * 150.0f + a[i] - 75.0f;
            unsigned color;
            col[0] = (float)rand() / 32768.0f;
            col[1] = (float)rand() / 32768.0f;
            col[2] = (float)rand() / 32768.0f;
            col[3] = 1.0f;
            re.ColorToBytes(col, &color);
            numLines = R_Add3DLine(verts, a, c, &color, 1, numLines, 0x552);
        }
    }
    if (numLines)
        (*(void (**)(int, int, GfxPointVertex *))0x59c460)(numLines / 2, 1, verts);
}

// 0x004509a0: draws arrows from every entity to the entities its "script_linkTo" names
void ConnectEntitiesByScriptLinkName(void)
{
    int names[0x8000];
    entityInst_t *named[0x8000];
    GfxPointVertex verts[0x552];
    unsigned color;
    LinkList links;

    if (*(unsigned char *)0x1129888 & 4)
        return;
    int n = 0;
    for (entityInst_t *e = (entityInst_t *)entityInsts.next; e != &entityInsts && n != 0x8000; e = (entityInst_t *)e->next)
    {
        int id = atoi(ValueForKey(e->def->epairs, "script_linkName"));
        names[n] = id;
        if (id && e->brushes.ownerNext != &e->brushes)
            named[n++] = e;
    }
    int numLines = 0;
    for (entityInst_t *e = (entityInst_t *)entityInsts.next; e != &entityInsts; e = (entityInst_t *)e->next)
    {
        const char *linkTo = ValueForKey(e->def->epairs, "script_linkTo");
#line 3214
        assert(linkTo);
        if (!*linkTo)
            continue;
        brush_t *b = e->brushes.ownerNext;
        if (b == &e->brushes)
            continue;
        if (FilterBrush(b))
            continue;
        Map_ParseLinkList(&links, linkTo); int numLinks = links.size;
        for (int i = 0; i < n; i++)
        {
            for (int j = 0; j < numLinks; j++)
            {
                if (links.id[j] == names[i])
                {
                    entityInst_t *te = named[i];
                    brush_t *tb = te->brushes.ownerNext;
                    if (FilterBrush(tb))
                        break;
                    float from[3], to[3];
                    brushdef_t *def = b->def;
                    Vec3Avg(def->mins, def->maxs, from);
                    Vec3Avg(tb->def->mins, tb->def->maxs, to);
#line 3248
                    assert(tb->owner && tb->owner == te);
                    float col[4];
                    const float *ec = te->def->eclass->color;
                    col[0] = ec[0];
                    col[1] = ec[1];
                    col[2] = ec[2];
                    col[3] = 1.0f;
                    Brush_GetEntityLineColor(tb->def, col, col);
                    re.ColorToBytes(col, &color);
                    numLines = R_Add3DLine(verts, to, from, &color, 1, numLines, 0x552);
                    break;
                }
            }
        }
    }
    if (numLines)
        (*(void (**)(int, int, GfxPointVertex *))0x59c460)(numLines / 2, 1, verts);
}



// 0x00450d90: size lines and labels of the selection (Q3Radiant CXYWnd::PaintSizeInfo)
void CXYWnd::PaintSizeInfo(int nDim1, int nDim2, float vMinBounds[3], float vMaxBounds[3])
{
    GfxPointVertex verts[12];
    unsigned color;
    vec3_t pos, axis[2], pos2, vSize;

    int nDim3 = 3 - nDim1 - nDim2;
    VectorSubtract(vMaxBounds, vMinBounds, vSize);
    re.ColorToBytes(g_qeglobals.d_savedinfo.colors[20], &color);

    verts[0].xyz[nDim1] = vMinBounds[nDim1];
    float d6 = 6.0f / m_fScale;
    float y6 = vMinBounds[nDim2] - d6;
    verts[0].xyz[nDim2] = y6;
    verts[0].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[0].color = color;
    verts[1].xyz[nDim1] = vMinBounds[nDim1];
    float d10 = 10.0f / m_fScale;
    float y10 = vMinBounds[nDim2] - d10;
    verts[1].xyz[nDim2] = y10;
    verts[1].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[1].color = color;
    verts[2] = verts[1];
    verts[3].xyz[nDim1] = vMaxBounds[nDim1];
    verts[3].xyz[nDim2] = y10;
    verts[3].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[3].color = color;
    verts[4] = verts[3];
    verts[5].xyz[nDim1] = vMaxBounds[nDim1];
    verts[5].xyz[nDim2] = y6;
    verts[5].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[5].color = color;
    float x6 = vMaxBounds[nDim1] + d6;
    verts[6].xyz[nDim1] = x6;
    verts[6].xyz[nDim2] = vMinBounds[nDim2];
    verts[6].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[6].color = color;
    float x10 = vMaxBounds[nDim1] + d10;
    verts[7].xyz[nDim1] = x10;
    verts[7].xyz[nDim2] = vMinBounds[nDim2];
    verts[7].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[7].color = color;
    verts[8] = verts[7];
    verts[9].xyz[nDim1] = x10;
    verts[9].xyz[nDim2] = vMaxBounds[nDim2];
    verts[9].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[9].color = color;
    verts[10] = verts[9];
    verts[11].xyz[nDim1] = x6;
    verts[11].xyz[nDim2] = vMaxBounds[nDim2];
    verts[11].xyz[nDim3] = 131072.0f;
    *(unsigned *)verts[11].color = color;
    re.AddLines(6, 1, verts);

    axis[0][nDim1] = 1.0f / m_fScale;
    axis[0][nDim2] = 0;
    axis[0][nDim3] = 0;
    axis[1][nDim1] = 0;
    axis[1][nDim2] = -1.0f / m_fScale;
    axis[1][nDim3] = 0;

    pos[nDim1] = (vMinBounds[nDim1] + vMaxBounds[nDim1]) * 0.5f;
    pos[nDim2] = vMinBounds[nDim2] - 24.0f / m_fScale;
    pos[nDim3] = 131072.0f;
    g_strDim.Format(g_pDimStrings[nDim1], vSize[nDim1]);
    Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pos, pos2);
    re.DrawText(g_strDim, g_qeglobals.d_font_list, pos2, axis[0], axis[1], g_qeglobals.d_savedinfo.colors[20]);

    pos[nDim1] = vMaxBounds[nDim1] + 16.0f / m_fScale;
    pos[nDim2] = (vMinBounds[nDim2] + vMaxBounds[nDim2]) * 0.5f;
    pos[nDim3] = 131072.0f;
    g_strDim.Format(g_pDimStrings[nDim2], vSize[nDim2]);
    Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pos, pos2);
    re.DrawText(g_strDim, g_qeglobals.d_font_list, pos2, axis[0], axis[1], g_qeglobals.d_savedinfo.colors[20]);

    pos[nDim1] = vMinBounds[nDim1] + 4.0f / m_fScale;
    pos[nDim2] = vMaxBounds[nDim2] + 8.0f / m_fScale;
    pos[nDim3] = 131072.0f;
    g_strDim.Format(g_pOrgStrings[0], vMinBounds[nDim1], vMaxBounds[nDim2]);
    Draw_PixelCenter(m_fScale, m_nWidth, m_nHeight, nDim1, nDim2, nDim3, pos, pos2);
    re.DrawText(g_strDim, g_qeglobals.d_font_list, pos2, axis[0], axis[1], g_qeglobals.d_savedinfo.colors[20]);
}

// 0x00451230: circle of lines around a light, in the plane the view shows
void CXYWnd::DrawLightRadiusIcon(const float *center, int width, float radius, int segments, unsigned *color)
{
    GfxPointVertex verts[0x400];
    vec3_t pts[2], axis0, axis1;

    switch (m_nViewType)
    {
    case YZ:
        VectorSet(axis0, 0, radius, 0);
        VectorSet(axis1, 0, 0, radius);
        break;
    case XZ:
        VectorSet(axis0, radius, 0, 0);
        VectorSet(axis1, 0, 0, radius);
        break;
    case XY:
        VectorSet(axis0, radius, 0, 0);
        VectorSet(axis1, 0, radius, 0);
        break;
    }
    float step = 6.2831855f / (float)segments;
    float s, c;
    FastSinCos(step, &s, &c);
    float sn = 0.0f;
    float cs = 1.0f;
    int n = 0;
    VectorAdd(axis1, center, pts[1]);
    for (int i = 0; i < segments; i++)
    {
        float ns = cs * s + sn * c;
        cs = cs * c - sn * s;
        sn = ns;
        VectorCopy(pts[1], pts[0]);
        VectorMA(center, sn, axis0, pts[1]);
        VectorMA(pts[1], cs, axis1, pts[1]);
        n = R_Add3DLine(verts, pts[0], pts[1], color, width, n, 0x400);
    }
    if (n)
        re.AddLines(n / 2, width, verts);
}

// 0x00451470: light radius circle from the "radius" key
void CXYWnd::DrawLight_Radius(brush_t *brush, int width, unsigned *color)
{
    vec3_t center;
    Vec3Avg(brush->def->mins, brush->def->maxs, center);
#line 3412
    assert(brush->owner->def == brush->def->owner);
    atof(ValueForKey(brush->owner->def->epairs, "light"));
    float radius = (float)atof(ValueForKey(brush->owner->def->epairs, "radius"));
    DrawLightRadiusIcon(center, width, radius, 32, color);
}

// 0x00451550: light radius circle in the light's own "_color"
void CXYWnd::DrawLight_Color(brush_t *brush, int width)
{
    float rgb[4] = { 0.2f, 0.5f, 0.35f, 1.0f };
    float center[3];
    float c[3];
    unsigned color;
    const char *colorString = ValueForKey(brush->owner->def->epairs, "_color");
#line 3435
    assert(colorString);
    if (sscanf(colorString, "%f %f %f", &c[0], &c[1], &c[2]) == 3)
    {
        rgb[0] = c[0];
        rgb[1] = c[1];
        rgb[2] = c[2];
    }
    re.ColorToBytes(rgb, &color);
    Vec3Avg(brush->def->maxs, brush->def->mins, center);
#line 3443
    assert(brush->owner->def == brush->def->owner);
    float radius = (float)atof(ValueForKey(brush->owner->def->epairs, "radius"));
    if (radius != 0.0f)
        DrawLightRadiusIcon(center, width, radius, 32, &color);
}

// 0x004516e0: box showing the light's extent in the side views
void CXYWnd::DrawLight_Box(const float *center, unsigned *color, int width, float radius, float up, float down, int segments)
{
    GfxPointVertex verts[8];
    vec3_t p0, p1, p2, p3;
    int n = 0;
#line 3468
    assert(m_nViewType == XY || m_nViewType == XZ || m_nViewType == YZ);
    if (m_nViewType == XY)
    {
        DrawLightRadiusIcon(center, width, radius, segments, color);
        return;
    }
    VectorCopy(center, p0);
    VectorCopy(center, p2);
    VectorCopy(center, p1);
    VectorCopy(center, p3);
    int d = (m_nViewType != XZ);
    p0[d] -= radius;
    p2[d] += radius;
    p1[d] += radius;
    p3[d] -= radius;
    p0[2] += down;
    p2[2] += down;
    p1[2] += up;
    p3[2] += up;
    n = R_Add3DLine(verts, p0, p2, color, width, n, 8);
    n = R_Add3DLine(verts, p2, p1, color, width, n, 8);
    n = R_Add3DLine(verts, p1, p3, color, width, n, 8);
    n = R_Add3DLine(verts, p3, p0, color, width, n, 8);
    if (n)
        re.AddLines(n / 2, width, verts);
}

// 0x00451920: cone light drawn as a box of the "height" key
void CXYWnd::DrawLight_ConeHeight(brush_t *brush, int width, unsigned *color)
{
    vec3_t center;
#line 3513
    assert(brush->owner->def == brush->def->owner);
    float radius = (float)atof(ValueForKey(brush->owner->def->epairs, "radius"));
    if (radius <= 0.0f)
        return;
    float height;
    if (!(brush->owner->def->eclass->nShowFlags & 0x80))
    {
        height = (float)atof(ValueForKey(brush->owner->def->epairs, "height"));
        if (height <= 0.0f)
            height = 80.0f;
    }
    else
    {
        height = 32.0f;
    }
    VectorCopy(brush->owner->def->origin, center);
    center[2] += brush->owner->def->eclass->mins[2];
    DrawLight_Box(center, color, width, radius, 0.0f, height, 32);
}

// 0x00451a40: classname label next to a light in the side views
void DrawLight_Classname(brush_t *b, int nView, float scale, const float *color)
{
#line 3552
    assert(nView == XY || nView == XZ || nView == YZ);
    if ((*(unsigned char *)0x1129890 & 0x20) || !b->owner || b->owner == world_entity)
        return;
#line 3563
    assert(b->owner->def == b->def->owner);
    if (b->def != b->owner->def->brushes.onext)
        return;
#line 3567
    assert(b->owner->def == b->def->owner);
    const char *name = ValueForKey(b->owner->def->epairs, "classname");
    vec3_t pos2, pos, right, up;
    int d1 = nView == YZ;
    int d2 = (nView != XY) + 1;
    int d3 = 3 - d2 - d1;
    pos[d1] = b->def->mins[d1] + 4.0f;
    pos[d2] = b->def->mins[d2] + 4.0f;
    pos[d3] = 131072.0f;
    right[d1] = 1.0f / scale;
    right[d2] = 0;
    right[d3] = 0;
    up[d1] = 0;
    up[d2] = -1.0f / scale;
    up[d3] = 0;
    re.DrawText(name, g_qeglobals.d_font_list, pos2, right, up, color);
}

#define Vector4Copy(a, b) ((b)[0] = (a)[0], (b)[1] = (a)[1], (b)[2] = (a)[2], (b)[3] = (a)[3])

void Cam_BrushColor2d(brush_t *b, unsigned int *outColor)
{
    float color[4];
    eclass_t *eclass = b->owner->def->eclass;
    if (stricmp(eclass->name, "worldspawn"))
    {
        if (!stricmp(eclass->name, "func_group"))
            Vector4Copy(g_qeglobals.d_savedinfo.colors[17], color);
        else if (!stricmp(eclass->name, "func_cullgroup"))
            Vector4Copy(g_qeglobals.d_savedinfo.colors[18], color);
        else if (!stricmp(eclass->name, "misc_model"))
            Vector4Copy(g_qeglobals.d_savedinfo.colors[21], color);
        else
        {
            Vector4Copy(eclass->color, color);
            Brush_GetEntityLineColor(b->def, color, eclass->color);
        }
    }
    else
    {
        brushdef_t *def = (brushdef_t *)b->def;
        int contents = def->faces->contents;
        if ((contents & 0x2080) == 0x2080)
            Vector4Copy(g_qeglobals.d_savedinfo.colors[19], color);
        else if ((contents & 0x8000004) == 0x8000004)
            Vector4Copy(g_qeglobals.d_savedinfo.colors[22], color);
        else if (contents & 0x8000000)
            Vector4Copy(g_qeglobals.d_savedinfo.colors[14], color);
        else if (!def->hasSurfFlag2)
            Vector4Copy(g_qeglobals.d_savedinfo.colors[9], color);
        else
            Vector4Copy(g_qeglobals.d_savedinfo.colors[15], color);
    }
    re.ColorToBytes(color, outColor);
}

// 0x00451e00: view axes and the visible world rectangle of the 2D view
void CXYWnd::SetupViewRect()
{
    float scale = 0.5f / m_fScale;
    m_nAxisH = (m_nViewType == YZ);
    m_nAxisV = (m_nViewType != XY) + 1;
    m_nAxisDepth = 3 - m_nAxisV - m_nAxisH;
    float hw = (float)m_nWidth * scale;
    float hh = (float)m_nHeight * scale;
    m_vViewMins[0] = m_vOrigin[m_nAxisH] - hw;
    m_vViewMaxs[0] = hw + m_vOrigin[m_nAxisH];
    m_vViewMins[1] = m_vOrigin[m_nAxisV] - hh;
    m_vViewMaxs[1] = hh + m_vOrigin[m_nAxisV];
    SetupCullPlanes();
}



// 0x00451eb0: the two view-axis planes in editor space, for culling brushes
void CXYWnd::SetupCullPlanes()
{
    vec4_t planes[2];
    Vector4Clear(planes[0]);
    Vector4Clear(planes[1]);
    planes[0][m_nAxisH] = 1.0f;
    planes[1][m_nAxisV] = 1.0f;
    for (int i = 0; i < 2; i++)
    {
        float local[4];
        OrientationPlaneToLocal(&g_qeglobals.d_orient, planes[i], local);
        m_vCullNormal[i][0] = local[m_nAxisH];
        m_vCullNormal[i][1] = local[m_nAxisV];
        m_fCullMin[i] = local[3] + m_vViewMins[i];
        m_fCullMax[i] = local[3] + m_vViewMaxs[i];
    }
}

// 0x00451fe0: true when a brush box may touch the visible rectangle
bool CXYWnd::IsBrushInView(brush_t *b)
{
    for (int i = 0; i < 2; i++)
    {
        bool above = true;
        bool below = true;
        for (int k = 0; k < 4; k++)
        {
            vec2_t p;
            p[0] = (k & 1) ? b->def->mins[m_nAxisH] : b->def->maxs[m_nAxisH];
            p[1] = (k & 2) ? b->def->mins[m_nAxisV] : b->def->maxs[m_nAxisV];
            float d = Dot2Product(p, m_vCullNormal[i]);
            if (d > m_fCullMin[i])
            {
                if (!below)
                    goto next;
                above = false;
            }
            if (d < m_fCullMax[i])
            {
                if (!above)
                    goto next;
                below = false;
            }
        }
        if (above || below)
            return true;
    next:;
    }
    return false;
}






extern float g_vSelectionColor[4];

// 0x004520d0: paints the whole 2D view
void CXYWnd::XY_Draw()
{
    float axes[3][3];
    float mins[3], maxs[3];
    float col[4];
    unsigned color;
    float vMinBounds[3], vMaxBounds[3];
    bool bFixedSize;

    if (!active_brushes.next)
        return;

    int nDim1 = (m_nViewType == YZ);
    int nDim2 = (m_nViewType != XY) + 1;
    int nDim3 = 3 - nDim2 - nDim1;
    axes[0][nDim1] = 0;
    axes[0][nDim2] = 0;
    axes[0][nDim3] = 1.0f;
    axes[1][nDim1] = -1.0f;
    axes[1][nDim2] = 0;
    axes[1][nDim3] = 0;
    axes[2][nDim1] = 0;
    axes[2][nDim2] = 1.0f;
    axes[2][nDim3] = 0;
    re.SetupZ(m_vOrigin, axes[0], m_fScale);
    XY_DrawGrid();

    float scale = 0.5f / m_fScale;
    float w = (float)m_nWidth * scale;
    float h = (float)m_nHeight * scale;
    mins[0] = m_vOrigin[nDim1] - w;
    maxs[0] = w + m_vOrigin[nDim1];
    mins[1] = m_vOrigin[nDim2] - h;
    maxs[1] = h + m_vOrigin[nDim2];
    SetupViewRect();

    int material1;
    int mode1;
    int material2;
    int mode2;
    if (g_PrefsDlg.m_b2dTextured)
    {
        material1 = 0;
        mode1 = 3;
    }
    else
    {
        material1 = (int)g_qeglobals.d_white;
        mode1 = 30;
    }
    if (g_PrefsDlg.m_b2dMeshTextured)
    {
        material2 = 0;
        mode2 = 3;
    }
    else
    {
        material2 = (int)g_qeglobals.d_white;
        mode2 = 30;
    }

    brush_t *brush;
    re.BeginBrushes();
    for (brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
    {
        if (brush->def->mins[nDim1] > maxs[0] || brush->def->mins[nDim2] > maxs[1]
            || brush->def->maxs[nDim1] < mins[0] || brush->def->maxs[nDim2] < mins[1])
            continue;
        if (FilterBrush(brush))
            continue;
        Cam_BrushColor2d(brush, &color);
        DrawBrush(brush, m_nViewType, material1, mode1, material2, mode2, &color, 1, 0);
        DrawLight_Classname(brush, m_nViewType, m_fScale, col);
    }
    Patch_FindSelectedArrayPoint();
    re.EndBrushes();

    if (!(g_qeglobals.d_savedinfo.exclude2 & 0x40))
        XY_DrawBlockGrid();

    if (g_bRotateMode)
    {
        col[0] = 0.8f;
        col[1] = 0.1f;
        col[2] = 0.9f;
        col[3] = 1.0f;
    }
    else if (g_bScaleMode)
    {
        col[0] = 0.1f;
        col[1] = 0.8f;
        col[2] = 0.1f;
        col[3] = 1.0f;
    }
    else
    {
        col[0] = g_qeglobals.d_savedinfo.colors[10][0];
        col[1] = g_qeglobals.d_savedinfo.colors[10][1];
        col[2] = g_qeglobals.d_savedinfo.colors[10][2];
        col[3] = g_qeglobals.d_savedinfo.colors[10][3];
    }
    re.ColorToBytes(col, &color);

    vMinBounds[0] = vMinBounds[1] = vMinBounds[2] = 131072.0f;
    vMaxBounds[0] = vMaxBounds[1] = vMaxBounds[2] = -131072.0f;
    bFixedSize = false;
    re.ClearScreen(2, colorBlack, 1.0f, 0);
    re.BeginBrushes();
    for (brush = selected_brushes.next; brush != &selected_brushes; brush = brush->next)
    {
        DrawBrush(brush, m_nViewType, material1, mode1, material2, mode2, &color, (g_PrefsDlg.m_bThickLines != 0) + 1, 1);
        DrawLight_Classname(brush, m_nViewType, m_fScale, col);
#line 3855
        assert(brush->owner->def == brush->def->owner);
        eclass_t *eclass = brush->owner->def->eclass;
        if (eclass->nShowFlags & 1)
            DrawLight_Radius(brush, 1, &color);
        else if (eclass->nShowFlags & 0x20)
            DrawLight_ConeHeight(brush, 1, &color);
        else if (eclass->nShowFlags & 0xc0)
            DrawLight_ConeHeight(brush, (g_PrefsDlg.m_bThickLines != 0) + 1, &color);
        else
            DrawLight_Color(brush, (g_PrefsDlg.m_bThickLines != 0) + 1);
        if (!bFixedSize)
        {
            if (eclass->fixedsize)
                bFixedSize = true;
            if (g_PrefsDlg.m_bSizePaint)
                ExpandBounds(brush->def->mins, brush->def->maxs, vMinBounds, vMaxBounds);
        }
    }

    for (brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
    {
        if (brush->def->mins[nDim1] > maxs[0] || brush->def->mins[nDim2] > maxs[1]
            || brush->def->maxs[nDim1] < mins[0] || brush->def->maxs[nDim2] < mins[1])
            continue;
        if (brush->hiddenBrush || BrushDef_IsFiltered(brush->def))
            continue;
        entity_t *e = brush->owner->def;
        if (e->eclass->nShowFlags & 0xc0)
        {
            Cam_BrushColor2d(brush, &color);
            DrawLight_ConeHeight(brush, 1, &color);
        }
        else
        {
            const char *name = ValueForKey((epair_t *&)e->epairs, "targetname");
            if (!strcmp(name, "badplace"))
                DrawLight_Color(brush, (g_PrefsDlg.m_bThickLines != 0) + 1);
            if (!strcmp(name, "script_noteworthy"))
                ; // retail keeps this literal (0x54c174) here with no code
            if (!strcmp(name, "heading"))
                DrawLight_Color(brush, (g_PrefsDlg.m_bThickLines != 0) + 1);
        }
    }

    col[0] = g_qeglobals.d_savedinfo.colors[11][0];
    col[1] = g_qeglobals.d_savedinfo.colors[11][1];
    col[2] = g_qeglobals.d_savedinfo.colors[11][2];
    col[3] = 1.0f;
    re.R_AddCmdSetMaterialColor(col);
    re.EndBrushes();
    re.R_AddCmdSetMaterialColor(NULL);

    if (g_PrefsDlg.m_bTolerantWeld)
        Patch_DrawPointLinks();

    if (!bFixedSize && !RotateMode() && !ScaleMode() && selected_brushes.next != &selected_brushes
        && g_PrefsDlg.m_bSizePaint)
        PaintSizeInfo(nDim1, nDim2, vMinBounds, vMaxBounds);
    Draw_SelectedPoints();

    if (g_qeglobals.d_selectRectFunc == (void *)XY_DragSelectPlanes && (g_qeglobals.d_select_mode == 5 || g_qeglobals.d_select_mode == 14 || g_qeglobals.d_select_mode == 15
        || g_qeglobals.d_select_mode == 16 || g_qeglobals.d_select_mode == 17))
    {
        int x[2], y[2];
        if (g_qeglobals.d_selectRectX[0] < g_qeglobals.d_selectRectX[1])
        {
            x[0] = g_qeglobals.d_selectRectX[0];
            x[1] = g_qeglobals.d_selectRectX[1];
        }
        else
        {
            x[0] = g_qeglobals.d_selectRectX[1];
            x[1] = g_qeglobals.d_selectRectX[0];
        }
        if (g_qeglobals.d_selectRectY[0] < g_qeglobals.d_selectRectY[1])
        {
            y[0] = g_qeglobals.d_selectRectY[0];
            y[1] = g_qeglobals.d_selectRectY[1];
        }
        else
        {
            y[0] = g_qeglobals.d_selectRectY[1];
            y[1] = g_qeglobals.d_selectRectY[0];
        }
        float p1[3], p2[3];
        XY_ToPoint(x[0], y[0], p1);
        if (m_nViewType == XY)
            p1[2] = 131072.0f;
        else if (m_nViewType == YZ)
            p1[0] = 131072.0f;
        else
            p1[1] = 131072.0f;
        XY_ToPoint(x[1], y[1], p2);
        if (m_nViewType == XY)
            p2[2] = 131072.0f;
        else if (m_nViewType == YZ)
            p2[0] = 131072.0f;
        else
            p2[1] = 131072.0f;
        float quad[4][4];
        quad[0][nDim1] = p1[nDim1];
        quad[0][nDim2] = p1[nDim2];
        quad[0][nDim3] = 131072.0f;
        quad[0][3] = 1.0f;
        quad[1][nDim1] = p1[nDim1];
        quad[1][nDim2] = p2[nDim2];
        quad[1][nDim3] = 131072.0f;
        quad[1][3] = 1.0f;
        quad[2][nDim1] = p2[nDim1];
        quad[2][nDim2] = p2[nDim2];
        quad[2][nDim3] = 131072.0f;
        quad[2][3] = 1.0f;
        quad[3][nDim1] = p2[nDim1];
        quad[3][nDim2] = p1[nDim2];
        quad[3][nDim3] = 131072.0f;
        quad[3][3] = 1.0f;
        Draw_SelectionQuad(quad);
    }
    DrawCameraIcon();
    DrawZIcon();
    if (g_bRotateMode)
        DrawRotateIcon();
    SelectedFaces_SyncVersions();
}

float (&CXYWnd::GetOrigin())[3]
{
    return m_vOrigin;
}

void CXYWnd::SetOrigin(float org[3])
{
    m_vOrigin[0] = org[0];
    m_vOrigin[1] = org[1];
    m_vOrigin[2] = org[2];
}



// 0x00452930
void CXYWnd::OnSize(UINT nType, int cx, int cy)
{
    CWnd::OnSize(nType, cx, cy);
    CRect rect;
    GetClientRect(rect);
    m_nWidth = rect.Width();
    m_nHeight = rect.Height();
    if (re.ResizeWindow)
        re.ResizeWindow((HWND)g_qeglobals.d_hwndXY, m_nWidth, m_nHeight);
    Invalidate(FALSE);
}

// 0x00452990
void CXYWnd::Clip()
{
    if (g_bClipMode)
    {
        brush_t hold;
        hold.next = &hold;
        ProduceSplitLists();
        brush_t *pList;
        if (g_PrefsDlg.m_bSwitchClip)
            pList = ((m_nViewType == XZ) ? g_bSwitch : !g_bSwitch) ? &g_brFrontSplits : &g_brBackSplits;
        else
            pList = ((m_nViewType == XZ) ? !g_bSwitch : g_bSwitch) ? &g_brFrontSplits : &g_brBackSplits;
        if (pList->next != pList)
        {
            Brush_CopyList(&hold, pList);
            CleanList(&g_brFrontSplits);
            CleanList(&g_brBackSplits);
            Select_Delete();
            Brush_CopyList(&selected_brushes, &hold);
            if (RogueClipMode())
                RetainClipMode(false);
            else
                RetainClipMode(true);
            g_nUpdateBits = -1;
        }
    }
}

// 0x00452a60
void CXYWnd::SplitClip()
{
    ProduceSplitLists();
    if (g_brFrontSplits.next != &g_brFrontSplits && g_brBackSplits.next != &g_brBackSplits)
    {
        Select_Delete();
        Brush_CopyList(&selected_brushes, &g_brFrontSplits);
        Brush_CopyList(&selected_brushes, &g_brBackSplits);
        CleanList(&g_brFrontSplits);
        CleanList(&g_brBackSplits);
        if (RogueClipMode())
            RetainClipMode(false);
        else
            RetainClipMode(true);
    }
}

void FlipClip()
{
    g_bSwitch = !g_bSwitch;
    g_nUpdateBits |= 0x102;
}



// 0x00452b00: centres the view on the camera, the selection or the point list
void CXYWnd::PositionView()
{
    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    int mode = g_qeglobals.d_select_mode;
    if ((mode == 1 || mode == 4 || mode == 5 || mode == 6 || mode == 9) && g_qeglobals.d_num_move_points != 0)
    {
        m_vOrigin[nDim1] = 0;
        m_vOrigin[nDim2] = 0;
        for (int i = 0; i < g_qeglobals.d_num_move_points; i++)
        {
            m_vOrigin[nDim1] += g_qeglobals.d_move_points[i][nDim1];
            m_vOrigin[nDim2] += g_qeglobals.d_move_points[i][nDim2];
        }
        m_vOrigin[nDim1] /= (float)g_qeglobals.d_num_move_points;
        m_vOrigin[nDim2] /= (float)g_qeglobals.d_num_move_points;
    }
    else
    {
        m_vOrigin[nDim1] = g_pParentWnd->GetCamera()->Camera().origin[nDim1];
        m_vOrigin[nDim2] = g_pParentWnd->GetCamera()->Camera().origin[nDim2];
        for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            if (b->next == &selected_brushes)
            {
                m_vOrigin[nDim1] = (b->def->maxs[nDim1] + b->def->mins[nDim1]) * 0.5f;
                m_vOrigin[nDim2] = (b->def->maxs[nDim2] + b->def->mins[nDim2]) * 0.5f;
            }
        }
    }
}

void CXYWnd::ResetOrigin()
{
    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    m_vOrigin[nDim1] = 0;
    m_vOrigin[nDim2] = 0;
}

void CXYWnd::VectorCopyXY(float in[3], float out[3])
{
    if (m_nViewType == XY)
    {
        out[0] = in[0];
        out[1] = in[1];
    }
    else if (m_nViewType == XZ)
    {
        out[0] = in[0];
        out[2] = in[2];
    }
    else
    {
        out[1] = in[1];
        out[2] = in[2];
    }
}

// Q3Radiant CXYWnd::SetViewType








void CXYWnd::SetViewType(int n)
{
    m_nViewType = n;
    if (g_pParentWnd->CurrentStyle() == 1)
    {
        CString str = "YZ Side";
        if (m_nViewType == XY)
            str = "XY Top";
        else if (m_nViewType == XZ)
            str = "XZ Front";
        SetWindowText(str);
    }
}

// Q3Radiant CXYWnd::Redraw.
void CXYWnd::Redraw(unsigned int nBits)
{
    m_nUpdateBits = nBits;
    RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_UPDATENOW);
    m_nUpdateBits = W_XY;
}

bool CXYWnd::RotateMode()
{
    return g_bRotateMode;
}

bool CXYWnd::ScaleMode()
{
    return g_bScaleMode;
}


// 0x00452d90
bool CXYWnd::SetRotateMode(bool bMode)
{
    if (bMode && selected_brushes.next != &selected_brushes)
    {
        g_bRotateMode = true;
        Select_GetTrueMid(g_vRotateOrigin);
        g_vRotation[0] = g_vRotation[1] = g_vRotation[2] = 0;
    }
    else
    {
        if (bMode)
            Sys_Printf("Need a brush selected to turn on Mouse Rotation mode\n");
        g_bRotateMode = false;
    }
    RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
    return g_bRotateMode;
}

void CXYWnd::SetScaleMode(bool bMode)
{
    g_bScaleMode = bMode;
    RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW);
}

// Empty in retail.
void CXYWnd::OnSelectMouserotate() {}
















void CXYWnd::Copy()
{
    CWaitCursor WaitCursor;
    g_Clipboard.SetLength(0);
    Map_WriteEntitiesToFile(&g_Clipboard);
    bool bClipped = false;
    UINT nClipboard = ::RegisterClipboardFormat("RadiantClippings");
    if (nClipboard > 0)
    {
        if (OpenClipboard())
        {
            ::EmptyClipboard();
            long lSize = g_Clipboard.GetLength();
            HANDLE h = ::GlobalAlloc(GMEM_ZEROINIT | GMEM_MOVEABLE | GMEM_DDESHARE, lSize + sizeof(long));
            if (h != NULL)
            {
                unsigned char *cp = reinterpret_cast<unsigned char *>(::GlobalLock(h));
                memcpy(cp, &lSize, sizeof(long));
                cp += sizeof(long);
                g_Clipboard.SeekToBegin();
                g_Clipboard.Read(cp, lSize);
                ::GlobalUnlock(h);
                ::SetClipboardData(nClipboard, h);
                ::CloseClipboard();
                bClipped = true;
            }
        }
    }
    if (!bClipped)
        Sys_Printf("Unable to register Windows clipboard formats, copy/paste between editors will not be possible");
}

// 0x00452f50: pastes the clipboard copy into the map

void CXYWnd::Paste()
{
    CWaitCursor WaitCursor;
    UINT nClipboard = ::RegisterClipboardFormat("RadiantClippings");
    if (nClipboard > 0 && OpenClipboard())
    {
        if (::IsClipboardFormatAvailable(nClipboard))
        {
            HANDLE h = ::GetClipboardData(nClipboard);
            if (h)
            {
                g_Clipboard.SetLength(0);
                char *cp = reinterpret_cast<char *>(::GlobalLock(h));
                long n = *reinterpret_cast<long *>(cp);
                g_Clipboard.Write(cp + sizeof(long), n);
            }
            ::GlobalUnlock(h);
            ::CloseClipboard();
        }
    }
    if (g_Clipboard.GetLength() > 0)
    {
        g_Clipboard.SeekToBegin();
        long lSize = (long)g_Clipboard.GetLength();
        char *buf = new char[lSize + 1];
        const char *p;
        g_Clipboard.Read(buf, lSize);
        buf[lSize] = 0;
        Com_BeginParseSession("paste from clipboard");
        Com_SetSpaceDelimited(0);
        Com_SetParseNegativeNumbers(1);
        p = buf;
        Map_ImportBuffer(&p, 4);
        Com_EndParseSession();
        delete[] buf;
    }
}

float (&CXYWnd::Rotation())[3]
{
    return g_vRotation;
}

float (&CXYWnd::RotateOrigin())[3]
{
    return g_vRotateOrigin;
}

// 0x00453100: edge scrolling while a drag runs outside the view
void CXYWnd::OnTimer(UINT nIDEvent)
{
    int nDim1 = (m_nViewType == YZ) ? 1 : 0;
    int nDim2 = (m_nViewType == XY) ? 1 : 2;
    m_vOrigin[nDim1] -= m_ptDragAdj.x;
    m_vOrigin[nDim2] += m_ptDragAdj.y;
    g_nUpdateBits |= 3;
    m_ptDrag.x = (int)(m_ptDrag.x - m_ptDragAdj.x * m_fScale);
    m_ptDrag.y = (int)(m_ptDrag.y - m_ptDragAdj.y * m_fScale);
    m_ptDragTotal.x = (int)(m_ptDragTotal.x - m_ptDragAdj.x * m_fScale);
    m_ptDragTotal.y = (int)(m_ptDragTotal.y - m_ptDragAdj.y * m_fScale);
    XY_MouseMoved(m_ptDrag.x, m_nHeight - 1 - m_ptDrag.y, m_nScrollFlags);
}

void CXYWnd::OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    g_pParentWnd->HandleKey(nChar, nRepCnt, nFlags, false);
}

void CXYWnd::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS *lpncsp)
{
    Default();
}

void CXYWnd::OnKillFocus(CWnd *pNewWnd)
{
    CWnd::OnKillFocus(pNewWnd);
    SendMessage(WM_NCACTIVATE, FALSE, 0);
}

void CXYWnd::OnSetFocus(CWnd *pOldWnd)
{
    CWnd::OnSetFocus(pOldWnd);
    SendMessage(WM_NCACTIVATE, TRUE, 0);
}

void CXYWnd::OnClose()
{
    Default();
}

BOOL CXYWnd::AreaSelectOK()
{
    if (g_bRotateMode)
        return false;
    return !g_bScaleMode;
}

BOOL CXYWnd::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt)
{
    return g_pParentWnd->OnMouseWheel(nFlags, zDelta, pt);
}

void CXYWnd::OnSysKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    g_pParentWnd->OnKeyDown(nChar, nRepCnt, nFlags);
}















