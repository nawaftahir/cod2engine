#include "stdafx.h"
#include <stddef.h>
#include <string.h>
#include "radiant_wnd.h"
#include "../src/universal/com_math.h"
#include <afxrich.h>
#include "../src/universal/assertive.h"
#include "PrefsDlg.h"
#include "../src/universal/com_memory.h"

// level-1 assert
#define assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }
#include "../src/universal/splines/util_list.h"
#include "refexport.h"

// Cam_Draw context (layouts from retail accesses)

#define qboolean int


#include "../src/xanim/xanim_public.h"
#include "AdvCurveDlg.h"

brush_t *g_pSplitList = NULL;
















class CXYWnd;




























class CCamWnd;




IMPLEMENT_DYNCREATE(CCamWnd, CWnd)

CCamWnd::CCamWnd()
{
    m_pXYFriend = NULL;
    memset(&m_Camera, 0, sizeof(m_Camera));
    m_bClipMode = false;
    m_nDragX = 0;
    m_nDragY = 0;
    m_bCursorShown = true;
    Cam_Init();
}

CCamWnd::~CCamWnd()
{
}

BEGIN_MESSAGE_MAP(CCamWnd, CWnd)
    ON_WM_KEYDOWN()
    ON_WM_PAINT()
    ON_WM_DESTROY()
    ON_WM_CLOSE()
    ON_WM_MOUSEMOVE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_MBUTTONDOWN()
    ON_WM_MBUTTONUP()
    ON_WM_RBUTTONDOWN()
    ON_WM_RBUTTONUP()
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_NCCALCSIZE()
    ON_WM_KILLFOCUS()
    ON_WM_SETFOCUS()
    ON_WM_KEYUP()
    ON_WM_MOUSEWHEEL()
    ON_WM_SYSKEYDOWN()
END_MESSAGE_MAP()

LRESULT CALLBACK CamWndProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    RECT rect;
    GetClientRect(window, &rect);
    switch (message)
    {
    case WM_KILLFOCUS:
    case WM_SETFOCUS:
        SendMessageA(window, WM_NCACTIVATE, message == WM_SETFOCUS, 0);
        return 0;
    case WM_NCCALCSIZE:
        DefWindowProcA(window, message, wparam, lparam);
        return WVR_REDRAW;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}


BOOL CCamWnd::PreCreateWindow(CREATESTRUCT &create)
{
    WNDCLASSA windowClass;
    HINSTANCE instance = AfxGetInstanceHandle();
    if (!::GetClassInfoA(instance, "QCamera", &windowClass))
    {
        memset(&windowClass, 0, sizeof(windowClass));
        windowClass.style = CS_NOCLOSE;
        windowClass.lpszClassName = "QCamera";
        windowClass.hCursor = LoadCursorA(NULL, IDC_ARROW);
        windowClass.lpfnWndProc = CamWndProc;
        if (!AfxRegisterClass(&windowClass))
            QE_Error("CCamWnd RegisterClass: failed");
    }
    create.lpszClass = "QCamera";
    create.lpszName = "CAM";
    if (create.style != 0x56c70000)
        create.style = 0x56000000;
    return CWnd::PreCreateWindow(create);
}

void CCamWnd::OnKeyDown(UINT key, UINT repeat, UINT flags)
{
    g_pParentWnd->HandleKey(key, repeat, flags);
}


void CCamWnd::OnPaint()
{
    PAINTSTRUCT ps;
    if (re.BeginWindow && re.BeginWindow(g_qeglobals.d_hwndCamera))
    {
        BeginPaint(&ps);
        g_pSplitList = NULL;
        if (g_bClipMode && g_Clip1.Set() && g_Clip2.Set())
        {
            int state;
            if (g_pParentWnd->m_pActiveXY->GetViewType() == 1)
                state = !g_bSwitch;
            else
                state = g_bSwitch;
            g_pSplitList = &g_brBackSplits;
            if (!state)
                g_pSplitList = &g_brFrontSplits;
        }
        re.BeginScene();
        re.ClearScreen(7, g_qeglobals.d_savedinfo.colors[4], 1.0f, 0);
        Cam_Draw();
        re.EndScene();
        re.EndWindow(g_qeglobals.d_hwndCamera);
        Hunk_ClearTempMemoryInternal();

        EndPaint(&ps);
    }
}

void CCamWnd::SetXYFriend(CXYWnd *window)
{
    m_pXYFriend = window;
}

void CCamWnd::OnClose()
{
    CWnd::OnClose();
}

// Retail 0x004032a0: camera mouse movement and last-cursor tracking.
void CCamWnd::OnMouseMove(UINT flags, CPoint point)
{
    CRect rect;
    GetClientRect(rect);
    Cam_MouseMoved(point.x, rect.bottom - 1 - point.y, flags);
    m_ptLastCursor = point;
}



void CCamWnd::OnLButtonDown(UINT flags, CPoint point)
{
    m_ptLastCursor = point;
    OriginalMouseDown(flags, point);
}



void CCamWnd::OnLButtonUp(UINT flags, CPoint point)
{
    OriginalMouseUp(flags, point);
}

void CCamWnd::OnMButtonDown(UINT flags, CPoint point)
{
    OriginalMouseDown(flags, point);
}



void CCamWnd::OnMButtonUp(UINT flags, CPoint point)
{
    OriginalMouseUp(flags, point);
}

void CCamWnd::OnRButtonDown(UINT flags, CPoint point)
{
    OriginalMouseDown(flags, point);
}

void CCamWnd::OnRButtonUp(UINT flags, CPoint point)
{
    OriginalMouseUp(flags, point);
}

int CCamWnd::OnCreate(LPCREATESTRUCT create)
{
    if (Default() == -1)
        return -1;
    g_qeglobals.d_hwndCamera = GetSafeHwnd();
    return 0;
}





// Retail 0x004034f0: shared release behavior behind three mouse-up handlers.
void CCamWnd::OriginalMouseUp(UINT flags, CPoint point)
{
    CRect rect;
    GetClientRect(rect);
    Cam_MouseUp(point.x, rect.bottom - 1 - point.y, flags);
    if (!(flags & (MK_LBUTTON | MK_RBUTTON | MK_MBUTTON)))
        ReleaseCapture();
}

void CCamWnd::OriginalMouseDown(UINT flags, CPoint point)
{
    CRect rect;
    GetClientRect(rect);
    SetFocus();
    SetCapture();
    Cam_MouseDown(point.x, rect.bottom - 1 - point.y, flags);
}

void CCamWnd::Cam_Init()
{
    m_Camera.timing = 0;
    m_Camera.origin[0] = 0;
    m_Camera.origin[1] = 20;
    m_Camera.origin[2] = 46;
    m_Camera.color[0] = 0.3f;
    m_Camera.color[1] = 0.3f;
    m_Camera.color[2] = 0.3f;
}

void CCamWnd::Cam_BuildMatrix()
{
    vec3_t angles;
    VectorCopy(m_Camera.angles, angles);
    angles[0] = -angles[0];
    AngleVectors(angles, m_Camera.vpn, m_Camera.vright, m_Camera.vup);
    YawVectors(m_Camera.angles[1], m_Camera.forward, m_Camera.right);
}

class CPrefsDlg;
#include <math.h>
// Q3 g_nAngleSpeed / g_nMoveSpeed; values from retail .data 0x58fbe0
int g_nAngleSpeed = 125;
int g_nMoveSpeed = 200;

void CCamWnd::Cam_ChangeFloor(int up)
{
    float start[3], dir[3], d, current, bestd;
    brush_t *b;

    start[0] = m_Camera.origin[0];
    start[1] = m_Camera.origin[1];
    start[2] = 131072.0f;
    dir[1] = 0;
    dir[0] = 0;
    dir[2] = -1;
    current = 131072.0f - (m_Camera.origin[2] - 48.0f);
    bestd = 0;
    if (up == 0)
        bestd = 262144.0f;
    for (b = active_brushes.next; b != &active_brushes; b = b->next)
    {
        if (!Brush_Ray(start, dir, b, &d, 0))
            continue;
        if (up)
        {
            if (d < current && d > bestd)
                bestd = d;
        }
        else if (d > current && d < bestd)
            bestd = d;
    }
    if (bestd == 0 || bestd == 262144.0f)
        return;
    g_nUpdateBits |= 0x21;
    m_Camera.origin[2] += current - bestd;
}

// Cam_PositionDrag..Cam_PositionPan: mouse-drag camera modes, all follow the cursor delta then recentre it
#line 451
void CCamWnd::Cam_PositionDrag()
{
    int x, y;
    float step;

    Sys_GetCursorPos(&x, &y);
    if (x != m_ptCursor.x || y != m_ptCursor.y)
    {
        vec3_t forward;

        x -= m_ptCursor.x;
        step = x * (g_PrefsDlg.m_nMoveSpeed / 500.0f);
        m_Camera.angles[1] -= step;
        y -= m_ptCursor.y;
        step = y * (g_PrefsDlg.m_nMoveSpeed / -250.0f);
        forward[0] = m_Camera.vpn[0];
        forward[1] = m_Camera.vpn[1];
        forward[2] = 0;
        Vec3Normalize(forward);
        VectorMA(m_Camera.origin, step, forward, m_Camera.origin);
        SetCursorPos(m_ptCursor.x, m_ptCursor.y);
        m_bCursorShown = false;
        ShowCursor(FALSE);
        g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 5 : 1;
    }
}

void CCamWnd::Cam_Rotate()
{
    int x, y;
    float step;

    Sys_GetCursorPos(&x, &y);
    if (x != m_ptCursor.x || y != m_ptCursor.y)
    {
        x -= m_ptCursor.x;
        step = x * (g_PrefsDlg.m_nMoveSpeed / 500.0f);
        m_Camera.angles[1] -= step;
        y -= m_ptCursor.y;
        step = y * (g_PrefsDlg.m_nMoveSpeed / 500.0f);
        m_Camera.angles[0] -= step;
        SetCursorPos(m_ptCursor.x, m_ptCursor.y);
        m_bCursorShown = false;
        ShowCursor(FALSE);
        g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 5 : 1;
    }
}

void CCamWnd::Cam_Rotate2()
{
    int x, y;
    float step;

    Sys_GetCursorPos(&x, &y);
    if (x != m_ptCursor.x || y != m_ptCursor.y)
    {
        x -= m_ptCursor.x;
        step = x * 0.35f;
        m_Camera.angles[1] -= step;
        y -= m_ptCursor.y;
        step = y * 0.35f;
        m_Camera.angles[0] -= step;
        SetCursorPos(m_ptCursor.x, m_ptCursor.y);
        m_bCursorShown = false;
        ShowCursor(FALSE);
        g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 5 : 1;
    }
}

void CCamWnd::Cam_PositionPan()
{
    int x, y;
    float step;

    Sys_GetCursorPos(&x, &y);
    if (x != m_ptCursor.x || y != m_ptCursor.y)
    {
        x -= m_ptCursor.x;
        step = x * (g_PrefsDlg.m_nMoveSpeed / 300.0f);
        VectorMA(m_Camera.origin, step, m_Camera.vright, m_Camera.origin);
        y -= m_ptCursor.y;
        step = y * (g_PrefsDlg.m_nMoveSpeed / 300.0f);
        m_Camera.origin[2] -= step;
        SetCursorPos(m_ptCursor.x, m_ptCursor.y);
        m_bCursorShown = false;
        ShowCursor(FALSE);
        g_nUpdateBits |= g_PrefsDlg.m_bCamXYUpdate ? 5 : 1;
    }
}

void CCamWnd::Cam_MouseControl(float dtime)
{
    float xf, yf;

    if (g_PrefsDlg.m_nMouseButtons == 2)
    {
        if (m_nCambuttonstate != (MK_RBUTTON | MK_SHIFT))
            return;
    }
    else
    {
        if (m_nCambuttonstate != MK_RBUTTON)
            return;
        bool bAlt = ((unsigned)GetAsyncKeyState(VK_MENU) >> 15) & 1;
        if (bAlt)
            return;
    }

    int nUpdate = g_PrefsDlg.m_bCamXYUpdate ? 5 : 1;
    if (g_PrefsDlg.m_bCameraMode)
        return;

    xf = (float)(m_ptButton.x - m_Camera.width / 2) / (m_Camera.width / 2);
    yf = (float)(m_ptButton.y - m_Camera.height / 2) / (m_Camera.height / 2);

    xf *= 1.0 - fabs(yf);
    if (xf < 0)
    {
        xf += 0.1;
        if (xf > 0)
            xf = 0;
        else if (xf < -0.33f)
            xf = -0.33f;
    }
    else
    {
        xf -= 0.1;
        if (xf < 0)
            xf = 0;
        else if (xf > 0.33f)
            xf = 0.33f;
    }

    g_nUpdateBits |= nUpdate;
    float scale = (float)(g_PrefsDlg.m_nMoveSpeed * 6.0f) * yf * dtime;
    m_Camera.origin[0] += scale * m_Camera.forward[0];
    m_Camera.origin[1] += scale * m_Camera.forward[1];
    m_Camera.origin[2] += scale * m_Camera.forward[2];
    m_Camera.angles[1] -= (float)(g_nAngleSpeed * 10.0f) * xf * dtime;
    ((CWnd *)g_pParentWnd)->PostMessage(WM_TIMER, 0, 0);
}

void CCamWnd::Cam_PointToRay(int x, int y, float *dir)
{
    float scale;
    if (m_Camera.height > m_Camera.width)
        scale = 2.0f / m_Camera.height;
    else
        scale = 2.0f / m_Camera.width;
    int dy = y - m_Camera.height / 2;
    int dx = x - m_Camera.width / 2;
    float u = dy * scale;
    float r = dx * scale;
    dir[0] = r * m_Camera.vright[0] + u * m_Camera.vup[0] + m_Camera.vpn[0];
    dir[1] = r * m_Camera.vright[1] + u * m_Camera.vup[1] + m_Camera.vpn[1];
    dir[2] = r * m_Camera.vright[2] + u * m_Camera.vup[2] + m_Camera.vpn[2];
    Vec3Normalize(dir);
}


void Camera_GetRectSelection3D(int x1, int y1, int x2, int y2, plane_t *planes)
{
    int xmin = x1 < x2 ? x1 : x2;
    int xmax = x1 - xmin + x2;
    int ymin = y1 < y2 ? y1 : y2;
    int ymax = y1 - ymin + y2;

    CCamWnd *cam = g_pParentWnd->GetCamera();
    float origin[3];
    float pts[4][3];
    cam->Cam_PointToRay(xmin, ymin, pts[0]);
    cam->Cam_PointToRay(xmin, ymax, pts[1]);
    cam->Cam_PointToRay(xmax, ymax, pts[2]);
    cam->Cam_PointToRay(xmax, ymin, pts[3]);

    VectorCopy(cam->Camera().origin, origin);

    for (int i = 0; i < 4; i++)
    {
        Vec3Cross(pts[i], pts[(i + 3) % 4], planes[i].normal);
        planes[i].dist = DotProduct(planes[i].normal, origin);
        planes[i].type = -1;
    }
}





#define AltDown() ((bool)((unsigned)GetAsyncKeyState(VK_MENU) >> 15 & 1))


// Alt + middle click moves the selection to the clicked point, adding Shift copies it first
void CCamWnd::Cam_MouseDown(int x, int y, int buttons)
{
    brush_t *b;
    vec3_t dir;

    g_PrefsDlg.LoadPrefs();
    GetCursorPos(&m_ptCursor);
    m_nCambuttonstate = buttons;
    m_ptButton.x = x;
    m_ptButton.y = y;
    int nMouseButton = g_PrefsDlg.m_nMouseButtons == 2 ? MK_RBUTTON : MK_MBUTTON;

    if (buttons == (nMouseButton | MK_CONTROL) && AltDown() && g_qeglobals.d_select_mode != 4)
    {
        if (selected_brushes.next == &selected_brushes)
            return;
        Select_ResetMode();
        Cam_PointToRay(x, y, dir);
        edTrace_t trace = Trace_AllDirectionsIfFailed(m_Camera.origin, dir, 0x200);
        if (!trace.brush)
            return;

        CString str;
        vec3_t mid, mins, maxs;
        Select_GetMid(mid);
        Select_GetBounds(mins, maxs);
        mid[2] = mins[2];
        bool hasBrush = false;
        for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
#line 653
            assert(b->owner->def == b->def->owner);
            if (!b->owner->def->eclass->fixedsize)
            {
                if (g_PrefsDlg.m_bDropModel || g_PrefsDlg.m_bOrientModel)
                {
                    Sys_Printf("can only alt + shift + middle click if an entity is selected\n");
                    return;
                }
                hasBrush = true;
            }
        }
        if (g_PrefsDlg.m_bDropModel || g_PrefsDlg.m_bOrientModel)
        {
            if (selected_brushes.next->next != &selected_brushes)
            {
                Sys_Printf("can only ctrl + alt + left click with DROP MODEL if a single brush is selected\n");
                return;
            }
            for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
            {
                if (g_PrefsDlg.m_bDropModel)
                {
                    SetKeyValue(b->owner->def, "angles", "0 0 0");
                    Select_RotateAxis(0, randomf() * 5.0f - 2.5f, true, false);
                    Select_RotateAxis(1, randomf() * 5.0f - 2.5f, true, false);
                    Select_RotateAxis(2, randomf() * 360.0f, true, false);
                    g_PrefsDlg.LoadPrefs();
                    float base = g_PrefsDlg.m_nScaleBase / 100.0f;
                    float range = g_PrefsDlg.m_nScaleRange / 100.0f;
                    str.Format("%f", randomf() * (range + range) + base - range);
                    SetKeyValue(b->owner->def, "modelscale", str);
                }
                if (g_PrefsDlg.m_bOrientModel)
                    AlignEntityToFace_OrientToFloor(b->owner->def, trace.normal);
                VectorCopy(b->owner->def->origin, mid);
            }
        }
        vec3_t end, delta;
        VectorMA(m_Camera.origin, trace.dist, dir, end);
        if (!g_PrefsDlg.m_bForceZeroDropHeight)
            end[2] += g_PrefsDlg.m_nDropHeight;
        if (hasBrush && !g_PrefsDlg.m_bNoClamp)
        {
            for (int i = 0; i < 3; i++)
                end[i] = floor(end[i] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
        }
        if (g_pParentWnd->m_pActiveXY)
            g_pParentWnd->m_pActiveXY->SetRotateMode(false);
        VectorSubtract(end, mid, delta);
        Select_Move(delta, 0);
        g_nUpdateBits = -1;
        return;
    }

    if (AltDown() && (buttons == (MK_LBUTTON | MK_CONTROL) || buttons == (nMouseButton | MK_SHIFT)) && g_qeglobals.d_select_mode != 4)
    {
        if (selected_brushes.next == &selected_brushes)
            return;
        Select_ResetMode();
        Cam_PointToRay(x, y, dir);
        edTrace_t trace = Trace_AllDirectionsIfFailed(m_Camera.origin, dir, 0x200);
        if (!trace.brush)
            return;

        brush_t *original = NULL;
        if (buttons & MK_SHIFT)
        {
            if (selected_brushes.next->next != &selected_brushes)
            {
                Sys_Printf("can only alt + shift + middle click if a single brush is selected\n");
                return;
            }
            original = selected_brushes.next;
        }
        if (g_PrefsDlg.m_bDropModel || g_PrefsDlg.m_bOrientModel)
        {
            if (selected_brushes.next->next != &selected_brushes)
            {
                Sys_Printf("can only ctrl + alt + left click with DROP MODEL if a single brush is selected\n");
                return;
            }
            for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
            {
                if (!b->owner->def->eclass->fixedsize)
                {
                    Sys_Printf("can only alt + shift + middle click if an entity is selected\n");
                    return;
                }
            }
        }
        vec3_t mid, mins, maxs;
        Select_GetMid(mid);
        Select_GetBounds(mins, maxs);
        mid[2] = mins[2];
        int gridsize = g_qeglobals.d_gridsize;
        g_qeglobals.d_gridsize = 0;
        Clone_Selection();
        g_qeglobals.d_gridsize = gridsize;
        Undo_Start("duplicate");

        Undo_AddBrushList((brush_t *)&selected_brushes);
        if (g_PrefsDlg.m_bDropModel || g_PrefsDlg.m_bOrientModel)
        {
            for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
            {
                if (g_PrefsDlg.m_bDropModel)
                {
                    CString str;
                    str.Format("0 0 0");
                    SetKeyValue(b->owner->def, "angles", str.GetBuffer(0));
                    Select_RotateAxis(0, randomf() * 5.0f - 2.5f, true, false);
                    Select_RotateAxis(1, randomf() * 5.0f - 2.5f, true, false);
                    Select_RotateAxis(2, randomf() * 360.0f, true, false);
                    float base = g_PrefsDlg.m_nScaleBase / 100.0f;
                    float range = g_PrefsDlg.m_nScaleRange / 100.0f;
                    str.Format("%f", randomf() * (range + range) + base - range);
                    SetKeyValue(b->owner->def, "modelscale", str.GetBuffer(0));
                }
                if (g_PrefsDlg.m_bOrientModel)
                    AlignEntityToFace_OrientToFloor(b->owner->def, trace.normal);
                VectorCopy(b->owner->def->origin, mid);
            }
        }
        vec3_t end, delta;
        VectorMA(m_Camera.origin, trace.dist, dir, end);
        if (!g_PrefsDlg.m_bForceZeroDropHeight)
            end[2] += g_PrefsDlg.m_nDropHeight;
        if (g_pParentWnd->m_pActiveXY)
            g_pParentWnd->m_pActiveXY->SetRotateMode(false);
        VectorSubtract(end, mid, delta);
        Select_Move(delta, 0);
        if (original)
        {
            b = selected_brushes.next;
            Select_Deselect(true);
            Select_Brush(original, true, false, false);
            Select_Brush(b, true, false, false);
            ConnectEntities();
        }
        Undo_TouchBrushList((brush_t *)&selected_brushes);
        Undo_End();
        g_nUpdateBits = -1;
        return;
    }

    if (buttons == MK_LBUTTON
        || buttons == (MK_LBUTTON | MK_SHIFT)
        || buttons == (MK_LBUTTON | MK_CONTROL)
        || buttons == (MK_LBUTTON | MK_CONTROL | MK_SHIFT)
        || buttons == nMouseButton
        || buttons == (nMouseButton | MK_SHIFT)
        || buttons == (nMouseButton | MK_CONTROL)
        || buttons == (nMouseButton | MK_SHIFT | MK_CONTROL)
        || (buttons == MK_RBUTTON && AltDown()))
    {
        if (g_PrefsDlg.m_nMouseButtons == 2 && buttons == (MK_RBUTTON | MK_SHIFT))
        {
            Cam_MouseControl(g_qeglobals.d_frametime);
            return;
        }
        Patch_SetView(1);
        Cam_PointToRay(x, y, dir);
        Drag_Begin(x, y, buttons, m_Camera.vright, m_Camera.vup, m_Camera.origin, dir,
                   (void (*)(int, int, int, int, float *))Camera_GetRectSelection3D);
        return;
    }
    if (buttons == MK_RBUTTON && !AltDown())
        Cam_MouseControl(g_qeglobals.d_frametime);
}


void CCamWnd::Cam_MouseUp(int x, int y, int buttons)
{
    m_nCambuttonstate = 0;
    Drag_MouseUp(buttons);
    m_nDragX = 0;
    m_nDragY = 0;
    m_bCursorShown = true;
    while (ShowCursor(TRUE) < 0)
        ;
}

void CCamWnd::Cam_MouseMoved(int x, int y, int buttons)
{
    m_nCambuttonstate = buttons;
    if (!buttons)
    {
        if (g_curveDialog.IsSoftSelectActive())
            g_nUpdateBits |= 1;
        return;
    }
    m_ptButton.x = x;
    m_ptButton.y = y;

    if (buttons == MK_RBUTTON && AltDown())
    {
        if (g_qeglobals.d_select_mode == 10)
        {
            float dir[3];
            Cam_PointToRay(x, y, dir);
            Drag_MouseMoved(x, y, MK_RBUTTON, m_Camera.origin, dir);
            g_nUpdateBits |= 1;
            return;
        }
        int cx, cy;
        Sys_GetCursorPos(&cx, &cy);
        if (cx == m_ptCursor.x && cy == m_ptCursor.y)
            return;
        cx -= m_ptCursor.x;
        cy -= m_ptCursor.y;
        m_nDragX += cx;
        m_nDragY += cy;
        if (m_nDragX != m_nDragX % g_qeglobals.d_gridsize || m_nDragY != m_nDragY % g_qeglobals.d_gridsize)
        {
            cx = m_nDragX - m_nDragX % g_qeglobals.d_gridsize;
            m_nDragX -= cx;
            cy = m_nDragY - m_nDragY % g_qeglobals.d_gridsize;
            m_nDragY -= cy;
            Brush_ShiftTexture((float)cx, (float)cy);
        }
        SetCursorPos(m_ptCursor.x, m_ptCursor.y);
        ShowCursor(FALSE);
        m_bCursorShown = false;
        return;
    }
    if (buttons == (MK_RBUTTON | MK_CONTROL) && AltDown())
    {
        int cx, cy;
        Sys_GetCursorPos(&cx, &cy);
        if (cx == m_ptCursor.x && cy == m_ptCursor.y)
            return;
        m_nDragX += cx - m_ptCursor.x;
        m_nDragY += cy - m_ptCursor.y;
        if (m_nDragX != m_nDragX % g_qeglobals.d_gridsize || m_nDragY != m_nDragY % g_qeglobals.d_gridsize)
        {
            cx = m_nDragX - m_nDragX % g_qeglobals.d_gridsize;
            m_nDragX -= cx;
            cy = m_nDragY - m_nDragY % g_qeglobals.d_gridsize;
            m_nDragY -= cy;
            Brush_RotateTexture(GridSizeToRotateStep() * (cx / g_qeglobals.d_gridsize + cy / g_qeglobals.d_gridsize));
        }
        SetCursorPos(m_ptCursor.x, m_ptCursor.y);
        ShowCursor(FALSE);
        m_bCursorShown = false;
        return;
    }

    if ((buttons & MK_RBUTTON) && !AltDown() && g_PrefsDlg.m_bCameraMode == 2)
    {
        if (buttons & MK_CONTROL)
            Cam_PositionPan();
        else
            Cam_Rotate2();
        g_nUpdateBits |= 1;
        return;
    }
    if (buttons == MK_RBUTTON)
    {
        if (!AltDown() && g_PrefsDlg.m_bCameraMode == 1)
        {
            Cam_PositionDrag();
            g_nUpdateBits |= 1;
            return;
        }
    }
    else if (buttons == 14)
    {
        if (!AltDown())
        {
            Cam_Rotate();
            g_nUpdateBits |= 1;
            return;
        }
    }
    else if (buttons == (MK_RBUTTON | MK_CONTROL))
    {
        if (!AltDown())
        {
            Cam_PositionPan();
            g_nUpdateBits |= 1;
            return;
        }
    }

    GetCursorPos(&m_ptCursor);
    if (buttons & (MK_LBUTTON | MK_MBUTTON))
    {
        if (!g_qeglobals.d_dragSelected && !g_qeglobals.d_dragDeselected)
        {
            float dir[3];
            Cam_PointToRay(x, y, dir);
            Drag_MouseMoved(x, y, buttons, m_Camera.origin, dir);
            g_nUpdateBits |= 0xb;
            return;
        }
        if (g_qeglobals.d_select_mode == 14 || g_qeglobals.d_select_mode == 15 || g_qeglobals.d_select_mode == 16 || g_qeglobals.d_select_mode == 17)
        {
            g_qeglobals.d_dragSelected = false;
            g_qeglobals.d_dragDeselected = false;
            return;
        }
        if (buttons == 5 || (buttons == 9 && AltDown()) || buttons == 13)
        {
            Cam_MouseDown(x, y, buttons);
            return;
        }
        g_qeglobals.d_dragSelected = false;
        g_qeglobals.d_dragDeselected = false;
    }
}

void CCamWnd::InitCull()
{
    VectorSubtract(m_Camera.vpn, m_Camera.vright, m_vCull1);
    VectorAdd(m_Camera.vpn, m_Camera.vright, m_vCull2);

    for (int i = 0; i < 3; i++)
    {
        if (m_vCull1[i] > 0)
            m_nCullv1[i] = 3 + i;
        else
            m_nCullv1[i] = i;
        if (m_vCull2[i] > 0)
            m_nCullv2[i] = 3 + i;
        else
            m_nCullv2[i] = i;
    }

    Cam_SetupClipPlanes();
}

void CCamWnd::Cam_SetupClipPlanes()
{
    OrientationPosToLocal(&g_qeglobals.d_orient, m_Camera.origin, m_vLocalOrigin);
    OrientationDirToLocal(&g_qeglobals.d_orient, m_vCull1, cullNormals[0]);
    OrientationDirToLocal(&g_qeglobals.d_orient, m_vCull2, cullNormals[1]);
    for (int k = 0; k < 2; k++)
    {
        for (int i = 0; i < 3; i++)
        {
            if (cullNormals[k][i] > 0)
                cullIndices[k][i] = 3 + i;
            else
                cullIndices[k][i] = i;
        }
    }
}

bool CCamWnd::CullBrush(brush_t *brush)
{
    int i;
    float point[3];
    float d;

    if (g_PrefsDlg.m_bCubicClipping)
    {
        if (!g_PrefsDlg.m_bCullSkies && (brush->def->faces->texdef[g_qeglobals.activeMaterial].radMat->contents & 4))
            return false;
        float level = (float)(g_PrefsDlg.m_nCubicScale * 64);
        point[0] = m_vLocalOrigin[0] - level;
        point[1] = m_vLocalOrigin[1] - level;
        point[2] = m_vLocalOrigin[2] - level;
        for (i = 0; i < 3; i++)
            if (brush->def->mins[i] < point[i] && brush->def->maxs[i] < point[i])
                return true;
        point[0] = level + m_vLocalOrigin[0];
        point[1] = level + m_vLocalOrigin[1];
        point[2] = level + m_vLocalOrigin[2];
        for (i = 0; i < 3; i++)
            if (brush->def->mins[i] > point[i] && brush->def->maxs[i] > point[i])
                return true;
    }

    for (i = 0; i < 3; i++)
        point[i] = brush->def->mins[cullIndices[0][i]] - m_vLocalOrigin[i];
    d = DotProduct(point, cullNormals[0]);
    if (d < -1)
        return true;

    for (i = 0; i < 3; i++)
        point[i] = brush->def->mins[cullIndices[1][i]] - m_vLocalOrigin[i];
    d = DotProduct(point, cullNormals[1]);
    if (d < -1)
        return true;

    return false;
}



// Solid cylinder: bottom cap, top cap and side quads
void CCamWnd::DrawSolidCylinder(const float *origin, float radius, const float *color, int sideCount)
{
    float xyzw[64 * 30 + 2][4];
    float normal[64 * 30 + 2][3];
    float st[64 * 30 + 2][2];
    float cosTable[64];
    float sinTable[64];
    unsigned char colors[64 * 30 + 2][4];
    unsigned short indices[64 * 30 * 6];
    GfxColor packed;
    int vertCount;
    int indexCount;
    int row, col;
    int i;

    if (sideCount > 64)
        sideCount = 64;
    sideCount &= ~1;
    float scale = 1.0f / sideCount;
    float angle = scale * 6.2831855f;
    for (i = 0; i < sideCount; i++)
        FastSinCos(i * angle, &sinTable[i], &cosTable[i]);
    re.ColorToBytes(color, &packed);

    vertCount = 0;
    for (row = 1; row < sideCount / 2; row++)
    {
        for (col = 0; col < sideCount; col++)
        {
#line 1227
            assert1(vertCount == (row - 1) * sideCount + col);
            VectorSet(normal[vertCount], cosTable[col] * sinTable[row], sinTable[col] * sinTable[row], cosTable[row]);
            VectorMA(origin, radius, normal[vertCount], xyzw[vertCount]);
            xyzw[vertCount][3] = 1.0f;
            Byte4Copy(packed.array, colors[vertCount]);
            st[vertCount][0] = row * scale;
            st[vertCount][1] = col * scale;
            vertCount++;
        }
    }
#line 1236
    assert1(vertCount == sideCount * (sideCount / 2 - 1));

    VectorSet(normal[vertCount], 0, 0, 1.0f);
    VectorMA(origin, radius, normal[vertCount], xyzw[vertCount]);
    xyzw[vertCount][3] = 1.0f;
    Byte4Copy(packed.array, colors[vertCount]);
    Vector2Set(st[vertCount], 0, 1.0f);

    vertCount++;

    VectorSet(normal[vertCount], 0, 0, -1.0f);
    VectorMA(origin, radius, normal[vertCount], xyzw[vertCount]);
    xyzw[vertCount][3] = 1.0f;
    Byte4Copy(packed.array, colors[vertCount]);
    st[vertCount][0] = 0;
    st[vertCount][1] = 0;
    vertCount++;

    indexCount = 0;
    for (row = 1; row < sideCount / 2 - 1; row++)
    {
        for (col = 0; col < sideCount; col++)
        {
            int quad[2][2];
            quad[0][0] = (row - 1) * sideCount + col;
            quad[0][1] = quad[0][0] + 1;
            quad[1][0] = quad[0][0] + sideCount;
            quad[1][1] = quad[0][0] + sideCount + 1;
            if (col == sideCount - 1)
            {
                quad[0][1] -= sideCount;
                quad[1][1] -= sideCount;
            }
            indices[indexCount + 0] = quad[0][0];
            indices[indexCount + 1] = quad[0][1];
            indices[indexCount + 2] = quad[1][0];
            indices[indexCount + 3] = quad[1][0];
            indices[indexCount + 4] = quad[0][1];
            indices[indexCount + 5] = quad[1][1];
            indexCount += 6;
        }
    }
    for (col = 0; col < sideCount; col++)
    {
        indices[indexCount + 0] = vertCount - 2;
        indices[indexCount + 1] = col + 1;
        indices[indexCount + 2] = col;
        indices[indexCount + 3] = vertCount - 1;
        indices[indexCount + 4] = (sideCount / 2 - 2) * sideCount + col;
        indices[indexCount + 5] = (sideCount / 2 - 2) * sideCount + col + 1;
        if (col == sideCount - 1)
        {
            indices[indexCount + 1] -= sideCount;
            indices[indexCount + 5] -= sideCount;
        }
        indexCount += 6;
    }
    re.DrawTris(g_qeglobals.d_additive, 3, indexCount, indices, vertCount, xyzw, normal, (unsigned int *)colors, st);
}

void CCamWnd::DrawOpenCylinder(const float *origin, float radius, float top, float bottom, const GfxColor *color, int sideCount)
{
    float xyzw[1024][4];
    float normal[1024][3];
    float st[1024][2];
    int ring[4];
    int indexCount;
    int i;
    unsigned short indices[3060];
    unsigned char colors[1024][4];

    if (sideCount > 256)
        sideCount = 256;
    else if (sideCount < 3)
        sideCount = 3;
    ring[0] = 0;
    ring[1] = sideCount;
    ring[2] = sideCount * 2;
    ring[3] = sideCount * 3;
    for (i = 0; i < sideCount; i++)
    {
        float dir[2];
        FastSinCos((float)i * (6.2831855f / (float)sideCount), &dir[1], &dir[0]);
        VectorMA2(origin, radius, dir, xyzw[i]);
        xyzw[i][2] = top + origin[2];
        xyzw[i][3] = 1.0f;
        xyzw[ring[2] + i][0] = xyzw[i][0];
        xyzw[ring[2] + i][1] = xyzw[i][1];
        xyzw[ring[2] + i][2] = xyzw[i][2];
        xyzw[ring[2] + i][3] = xyzw[i][3];
        xyzw[ring[1] + i][0] = xyzw[i][0];
        xyzw[ring[1] + i][1] = xyzw[i][1];
        xyzw[ring[1] + i][2] = xyzw[i][2];
        xyzw[ring[1] + i][3] = xyzw[i][3];
        xyzw[ring[1] + i][2] = bottom + origin[2];
        xyzw[ring[3] + i][0] = xyzw[ring[1] + i][0];
        xyzw[ring[3] + i][1] = xyzw[ring[1] + i][1];
        xyzw[ring[3] + i][2] = xyzw[ring[1] + i][2];
        xyzw[ring[3] + i][3] = xyzw[ring[1] + i][3];
        VectorSet(normal[i], 0, 0, -1.0f);
        VectorSet(normal[ring[1] + i], 0, 0, 1.0f);
        VectorSet(normal[ring[2] + i], dir[0], dir[1], 0);
        VectorSet(normal[ring[3] + i], dir[0], dir[1], 0);
        Byte4Copy(color->array, colors[i]);
        Byte4Copy(color->array, colors[ring[1] + i]);
        Byte4Copy(color->array, colors[ring[2] + i]);
        Byte4Copy(color->array, colors[ring[3] + i]);
        Vector2Set(st[i], 0, 0);
        Vector2Set(st[ring[1] + i], 0, 0);
        Vector2Set(st[ring[2] + i], 0, 0);
        Vector2Set(st[ring[3] + i], 0, 0);
    }
    indexCount = 0;
    for (i = 2; i < sideCount; i++)
    {
        indices[indexCount + 0] = ring[0];
        indices[indexCount + 1] = i - 1;
        indices[indexCount + 2] = i;
        indices[indexCount + 3] = ring[1];
        indices[indexCount + 4] = ring[1] + i;
        indices[indexCount + 5] = ring[1] + i - 1;
        indexCount += 6;
    }
    for (i = 0; i < sideCount; i++)
    {
        indices[indexCount + 0] = ring[2] + i;
        indices[indexCount + 1] = ring[3] + i;
        int next = (i + 1) % sideCount;
        indices[indexCount + 2] = ring[3] + next;
        indices[indexCount + 3] = ring[3] + next;
        indices[indexCount + 4] = ring[2] + next;
        indices[indexCount + 5] = ring[2] + i;
        indexCount += 6;
    }
#line 1371
    assert1(indexCount == (sideCount * 2 + (sideCount - 2) * 2) * 3);
    re.DrawTris(g_qeglobals.d_white, 3, indexCount, indices, sideCount * 4, xyzw, normal, (unsigned int *)colors, st);
}


void CCamWnd::DrawWireCylinder(const float *origin, float radius, float height, int segments)
{
    float ring[256][3];
    GfxPointVertex verts[512];
    if (segments > 256)
        segments = 256;
    else if (segments < 3)
        segments = 3;
    int i;
    for (i = 0; i < segments; i++)
    {
        float dir[2];
        FastSinCos((float)i * (6.2831855f / (float)segments), &dir[1], &dir[0]);
        VectorMA2(origin, radius, dir, ring[i]);
        ring[i][2] = height + origin[2];
    }
    unsigned int color;
    int count = 0;
    re.ColorToBytes(colorWhite, &color);
    for (i = 1; i < segments; i++)
        count = R_Add3DLine(verts, ring[i - 1], ring[i], &color, 1, count, 0x2000);
    count = R_Add3DLine(verts, ring[segments - 1], ring[0], &color, 1, count, 0x2000);
    if (count)
        re.AddLines(count / 2, 1, verts);
}

void CCamWnd::DrawLightRadius(brush_t *brush)
{
    if (FilterBrush(brush))
        return;
    float origin[3], color[4];
    Vec3Avg(brush->def->mins, brush->def->maxs, origin);
#line 1424
    assert(brush->owner->def == brush->def->owner);
    atof(ValueForKey(brush->owner->def->epairs, "light"));
    color[0] = 1.0f;
    color[1] = 1.0f;
    color[2] = 1.0f;
    CString colorString(ValueForKey(brush->owner->def->epairs, "_color"));
    if (colorString.GetLength() > 0)
    {
        float r, g, b;
        if (sscanf(colorString, "%f %f %f", &r, &g, &b) == 3)
        {
            color[0] = r;
            color[1] = g;
            color[2] = b;
        }
    }
    color[3] = 1.0f;
    VectorScale(color, 0.125f, color);
    const char *value = ValueForKey(brush->owner->def->epairs, "radius");
    float radius = (float)atof(value);
    DrawSolidCylinder(origin, radius, color, 32);
}

#line 1461
void CCamWnd::DrawTriggerRadius(brush_t *brush)
{
    assert(brush->owner->def == brush->def->owner);
    const char *value = ValueForKey(brush->owner->def->epairs, "radius");
    float radius = (float)atof(value);
    if (!(radius <= 0))
    {
        float height;
        entity_t *e = brush->owner->def;
        if (!(e->eclass->nShowFlags & 0x80))
        {
            height = (float)atof(ValueForKey(e->epairs, "height"));
            if (height <= 0)
                height = 80.0f;
        }
        else
            height = 32.0f;
        GfxColor color;
        Cam_BrushColor2d(brush, &color.packed);
        color.array[3] = 0x40;
        e = brush->owner->def;
        vec3_t origin;
        origin[0] = e->origin[0];
        origin[1] = e->origin[1];
        origin[2] = e->origin[2];
        origin[2] += e->eclass->mins[2];
        DrawOpenCylinder(origin, radius, height, 0, &color, 32);
        DrawOpenCylinder(origin, radius, 0, height, &color, 32);
    }
}

#line 1501
void CCamWnd::DrawTriggerWire(brush_t *brush)
{
    assert(brush->owner->def == brush->def->owner);
    float radius = (float)atof(ValueForKey(brush->owner->def->epairs, "radius"));
    if (!(radius <= 0))
    {
        float height;
        entity_t *e = brush->owner->def;
        if (!(e->eclass->nShowFlags & 0x80))
        {
            height = (float)atof(ValueForKey(e->epairs, "height"));
            if (height <= 0)
                height = 80.0f;
        }
        else
            height = 32.0f;
        e = brush->owner->def;
        vec3_t origin;
        origin[0] = e->origin[0];
        origin[1] = e->origin[1];
        origin[2] = e->origin[2];
        origin[2] += e->eclass->mins[2];
        DrawWireCylinder(origin, radius, height, 32);
        DrawWireCylinder(origin, radius, 0, 32);
    }
}


void CCamWnd::Cam_Draw()
{
    float axis[3][3];
    float fovX, fovY;
    float width, height;
    GfxColor color;
    int mode;
    brush_t *brush;
    brush_t *list;
    int i;
    int count;
    GfxPointVertex lineVerts[1362];
    unsigned short indices[2043];
    unsigned char vertColors[1362][4];
    float vertSt[1362][2];
    float vertXyzw[1362][4];
    float vertNormal[1362][3];
    float dirs[4][3];
    float quad[4][4];

    if (active_brushes.next == NULL)
        return;

    Cam_BuildMatrix();

    axis[0][0] = m_Camera.vpn[0];
    axis[0][1] = m_Camera.vpn[1];
    axis[0][2] = m_Camera.vpn[2];
    axis[1][0] = -m_Camera.vright[0];
    axis[1][1] = -m_Camera.vright[1];
    axis[1][2] = -m_Camera.vright[2];
    axis[2][0] = m_Camera.vup[0];
    axis[2][1] = m_Camera.vup[1];
    axis[2][2] = m_Camera.vup[2];

    width = (float)m_Camera.width;
    height = (float)m_Camera.height;
    if (width > height)
    {
        fovX = 90.0f;
        fovY = atan2(height, width) * 360.0f / 3.1415927f;
    }
    else
    {
        fovX = atan2(width, height) * 360.0f / 3.1415927f;
        fovY = 90.0f;
    }
    re.SetupCamera(m_Camera.origin, axis, fovX, fovY);

    InitCull();

    mode = 3;
    switch (m_Camera.drawMode)
    {
    case 0:
        mode = 30;
        break;
    case 1:
        mode = 3;
        break;
    case 2:
        mode = 27;
        break;
    case 3:
        mode = 28;
        break;
    }

    re.BeginBrushes();
    for (brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
    {
        if (CullBrush(brush))
            continue;
        if (FilterBrush(brush))
            continue;
#line 1615
        assert(brush->owner->def == brush->def->owner);
        assert(brush->owner->def && brush->owner->def->eclass);
        re.ColorToBytes(brush->owner->def->eclass->color, &color.packed);
        DrawBrush(brush, -1, 0, mode, 0, mode, &color.packed, 1, 0);
    }
    Patch_FindSelectedArrayPoint();
    re.EndBrushes();

    re.BeginBrushes();
    for (brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
    {
        if (CullBrush(brush))
            continue;
        if (FilterBrush(brush))
            continue;
        if (!(brush->owner->def->eclass->nShowFlags & 0x20))
            continue;
        if (!strncmp(brush->owner->def->eclass->name, "node_scr", 8))
            continue;
        entity_t *e = brush->owner->def;
        if (!HasKey(e, "targetname", 0))
            continue;
        const char *targetname = ValueForKey(e->epairs, "targetname");
        if (!strncmp(targetname, "auto", 4))
            continue;
        re.ColorToBytes(colorGreen, &color.packed);
        DrawBrush(brush, -1, 0, 30, 0, 30, &color.packed, 2, 1);
    }
    re.EndBrushes();

    if (!g_qeglobals.dontDrawSelectedTint)
        re.R_AddCmdSetMaterialColor(g_qeglobals.d_savedinfo.colors[11]);

    re.BeginBrushes();
    if (g_bClipMode && g_pSplitList)
        list = g_pSplitList;
    else
        list = &selected_brushes;
    for (brush = list->next; brush != list; brush = brush->next)
    {
        if (CullBrush(brush))
            continue;
#line 1661
        assert(brush->owner->def == brush->def->owner);
        re.ColorToBytes(brush->owner->def->eclass->color, &color.packed);
        DrawBrush(brush, -1, 0, mode, 0, mode, &color.packed, (g_PrefsDlg.m_bThickLines != 0) + 1, 1);
        if (brush->owner->def->eclass->nShowFlags & 0xc0)
            DrawTriggerWire(brush);
    }
    re.EndBrushes();

    if (!g_qeglobals.dontDrawSelectedTint)
    {
        re.R_AddCmdSetMaterialColor(0);
        count = g_SelectedFaces.GetSize();
        if (count > 0)
        {
            re.R_AddCmdSetMaterialColor(0);
            re.ColorToBytes(g_qeglobals.d_savedinfo.colors[16], &color.packed);
            int indexCount = 0;
            int vertCount = 0;
            for (i = 0; i < count; i++)
            {
                SelFace selFace = g_SelectedFaces.GetAt(i);
#line 1685
                assert(selFace.face == &selFace.brush->faces[selFace.index]);
                Face_AddTriangles(&vertCount, &selFace.brush->def->faces[selFace.index], &color.packed, &indexCount, 2043, indices, 1362,
                             vertXyzw, vertNormal, (unsigned int *)vertColors, vertSt);
            }
            if (indexCount && vertCount)
                re.DrawTris(g_qeglobals.d_white, 3, indexCount, indices, vertCount, vertXyzw, vertNormal, (unsigned int *)vertColors, vertSt);
        }
    }

    for (brush = list->next; brush != list; brush = brush->next)
    {
#line 1696
        assert(brush->owner->def == brush->def->owner);
        if (brush->owner->def->eclass->nShowFlags & 1)
            DrawLightRadius(brush);
        else
            DrawTriggerRadius(brush);
    }

    for (brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
    {
        if (CullBrush(brush))
            continue;
        if (FilterBrush(brush))
            continue;
#line 1711
        assert(brush->owner->def == brush->def->owner);
        assert(brush->owner->def && brush->owner->def->eclass);
        if (brush->owner->def->eclass->nShowFlags & 0xc0)
            DrawTriggerRadius(brush);
    }

    if (!g_qeglobals.dontDrawSelectedOutlines)
    {
        re.ClearScreen(6, colorBlack, 1.0f, 0);
        re.ColorToBytes(colorWhite, &color.packed);
        re.BeginBrushes();
        for (brush = list->next; brush != list; brush = brush->next)
            DrawBrush(brush, -1, 0, 30, 0, 30, &color.packed, 1, 1);
        re.EndBrushes();
        count = g_SelectedFaces.GetSize();
        if (count)
        {
            int lines = 0;
            for (i = 0; i < count; i++)
            {
                SelFace selFace = g_SelectedFaces.GetAt(i);
#line 1734
                assert(selFace.face == &selFace.brush->faces[selFace.index]);
                face_t *face = &selFace.brush->def->faces[selFace.index];
                if (face->w)
                    lines = Face_AddOutline(face, -1, &color.packed, 1, lines, 1362, lineVerts);
            }
            if (lines)
                re.AddLines(lines / 2, 1, lineVerts);
        }
    }

    Draw_SelectedPoints();

    if (g_qeglobals.selectObject && (g_qeglobals.d_select_mode == 8 || g_qeglobals.d_select_mode == 9))
        g_qeglobals.selectObject->drawSelection();

    if (g_qeglobals.d_selectRectFunc == (void *)Camera_GetRectSelection3D && (g_qeglobals.d_select_mode == 5 || g_qeglobals.d_select_mode == 14 || g_qeglobals.d_select_mode == 15
        || g_qeglobals.d_select_mode == 16 || g_qeglobals.d_select_mode == 17 || g_qeglobals.d_select_mode == 12 || g_qeglobals.d_select_mode == 13))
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
        Cam_PointToRay(x[0], y[0], dirs[0]);
        Cam_PointToRay(x[0], y[1], dirs[1]);
        Cam_PointToRay(x[1], y[1], dirs[2]);
        Cam_PointToRay(x[1], y[0], dirs[3]);
        for (i = 0; i < 4; i++)
        {
            float scale = 4.001f / DotProduct(dirs[i], m_Camera.vpn);
            VectorMA(m_Camera.origin, scale, dirs[i], quad[i]);
            quad[i][3] = 1.0f;
        }
        Draw_SelectionQuad(quad);
    }

    if (m_bCursorShown)
    {
        if (!::SendMessageA(g_curveDialog.control_0597.m_hWnd, BM_GETCHECK, 0, 0) || ::IsWindowVisible(g_curveDialog.m_hWnd))
        {
            if (g_curveDialog.GetPaintMode() != 6)
            {
                if (!(CurveEdit_GetInnerRadius() >= CurveEdit_GetOuterRadius()))
                {
                    RECT rect;
                    POINT pt;
                    float dir[3];
                    float hit[3];
                    GetCursorPos(&pt);
                    ScreenToClient(&pt);
                    ::GetClientRect(m_hWnd, &rect);
                    if (pt.x >= rect.left && pt.x < rect.right && pt.y >= rect.top && pt.y < rect.bottom)
                    {
                        Cam_PointToRay(pt.x, rect.bottom - pt.y, dir);
                        if (SelectedPatches_Ray(m_Camera.origin, dir, NULL, hit))
                            Patch_DrawSoftSelect(hit);
                    }
                }
            }
        }
    }

    SelectedFaces_SyncVersions();
}

void CCamWnd::OnSize(UINT type, int cx, int cy)
{
    CWnd::OnSize(type, cx, cy);
    CRect rect;
    GetClientRect(rect);
    int width = rect.right;
    int height = rect.bottom;
    m_Camera.width = width;
    m_Camera.height = height;
    if (re.ResizeWindow)
        re.ResizeWindow(g_qeglobals.d_hwndCamera, width, height);
    Invalidate(FALSE);
}

// Retail 0x00407550: the vec4 destructor (its 4 atexit thunks need it out of line); naming the 4/255 const here places its copy as retail
idVec4_t::~idVec4_t() { (void)fourOver255; }

void CCamWnd::OnKeyUp(UINT key, UINT repeat, UINT flags)
{
    g_pParentWnd->HandleKey(key, repeat, flags, false);
}

BOOL CCamWnd::OnMouseWheel(UINT flags, short delta, CPoint point)
{
    return g_pParentWnd->OnMouseWheel(flags, delta, point);
}

void CCamWnd::OnSysKeyDown(UINT key, UINT repeat, UINT flags)
{
    g_pParentWnd->OnKeyDown(key, repeat, flags);
}

// 0x00407d70

// 0x00407e90



