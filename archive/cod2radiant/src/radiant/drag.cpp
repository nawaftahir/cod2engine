#include "stdafx.h"
#include "PatchDialog.h"
#include "PrefsDlg.h"
#include <math.h>
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/splines/util_list.h"


// Q3 drag.cpp globals
int drag_ok;
vec3_t drag_xvec;
vec3_t drag_yvec;
int pressx, pressy;
vec3_t pressdelta;
vec3_t vPressStart; int buttonx, buttony; // Q3 drag.cpp globals, unreferenced in retail
int drag_first;




#include "AdvCurveDlg.h"

#define MK_ALT 0x20

#define AltDown() ((bool)((unsigned)GetAsyncKeyState(VK_MENU) >> 15 & 1))
#define SCALE_X 0x01
#define SCALE_Y 0x02
#define SCALE_Z 0x04
#define MAX_BRUSH_SIZE 262144

void AxializeVector(float *v)
{
    float a[3];
    int i;

    if (!v[0] && !v[1])
        return;
    if (!v[1] && !v[2])
        return;
    if (!v[0] && !v[2])
        return;

    for (i = 0; i < 3; i++)
        a[i] = (float)fabs(v[i]);
    if (a[0] > a[1] && a[0] > a[2])
        i = 0;
    else if (a[1] > a[0] && a[1] > a[2])
        i = 1;
    else
        i = 2;

    float o = v[i];
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    if (o < 0)
        v[i] = -1;
    else
        v[i] = 1;
}

// 0x004609e0
void Drag_Setup(int x, int y, int buttons, const float *xaxis, const float *yaxis, const float *origin, const float *dir)
{
    edTrace_t t;
    brush_t *b;

    VectorClear(pressdelta);
    pressx = x;
    drag_first = true;
    pressy = y;
    VectorCopy(xaxis, drag_xvec);
    AxializeVector(drag_xvec);
    VectorCopy(yaxis, drag_yvec);
    AxializeVector(drag_yvec);

    if (g_qeglobals.d_select_mode == 8)
    {
        if (g_qeglobals.selectObject)
            g_qeglobals.selectObject->addPoint(origin[0], origin[1], origin[2]);
        else
            Select_ResetMode();
        return;
    }
    if (g_qeglobals.d_select_mode == 9)
    {
        if (g_qeglobals.selectObject)
        {
            if (g_qeglobals.selectObject->selectPointByRay(origin[0], origin[1], origin[2], dir[0], dir[1], dir[2], buttons != 4) < 0)
                return;
            drag_ok = true;
            return;
        }
        Select_ResetMode();
        g_nUpdateBits = -1;
        Undo_Start("drag object point");

        return;
    }
    if (g_qeglobals.d_select_mode == 4)
    {
        if (AltDown())
            drag_ok = g_qeglobals.d_num_move_points > 0;
        else
        {
            Patch_ClickControlPoint_C(origin, dir, buttons);
            if (g_qeglobals.d_num_move_points || g_qeglobals.d_select_mode == 5)
            {
                drag_ok = true;
                g_qeglobals.d_selectRectX[0] = x;
                g_qeglobals.d_selectRectY[0] = y;
                g_qeglobals.d_selectRectX[1] = x;
                g_qeglobals.d_selectRectY[1] = y;
            }
        }
        g_nUpdateBits = -1;
        Undo_Start("drag curve point");

        Undo_AddBrushList((brush_t *)&selected_brushes);
        return;
    }
    if (g_qeglobals.d_select_mode == 11)
    {
        Patch_TurnEdge(origin, dir);
        return;
    }

    g_qeglobals.d_num_move_points = 0;
    if (g_nPatchClickedView != 1 && (char)g_pParentWnd->ActiveXY()->AreaSelectOK() && buttons == 5 && AltDown() || buttons == 6 && AltDown())
    {
            if (buttons & MK_RBUTTON)
                g_qeglobals.d_select_mode = 0xf;
            else
                g_qeglobals.d_select_mode = 0xe;
            g_qeglobals.d_selectRectX[0] = x;
            g_qeglobals.d_selectRectY[0] = y;
            g_qeglobals.d_selectRectX[1] = x;
            g_qeglobals.d_selectRectY[1] = y;
            drag_ok = true;
            g_nUpdateBits = -1;
            return;
    }
    if (selected_brushes.next == &selected_brushes)
    {
        Undo_Start("create brush");

        SendMessage(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"No selection to drag\n");
        return;
    }
    if (g_qeglobals.d_select_mode == 1)
    {
        SelectVertexByRay((float *)origin, (float *)dir);
        if (g_qeglobals.d_num_move_points)
        {
            drag_ok = true;
            Undo_Start("drag vertex");

            Undo_AddBrushList((brush_t *)&selected_brushes);
            return;
        }
    }
    if (g_qeglobals.d_select_mode == 2)
    {
        SelectEdgeByRay((float *)origin, (float *)dir);
        if (g_qeglobals.d_num_move_points)
        {
            drag_ok = true;
            Undo_Start("drag edge");

            Undo_AddBrushList((brush_t *)&selected_brushes);
            return;
        }
    }

    t = Test_Ray(origin, dir, 0x101);
    if (t.selected || g_PrefsDlg.m_bALTEdge && AltDown())
    {
        drag_ok = true;
        Undo_Start("drag selection");

        Undo_AddBrushList((brush_t *)&selected_brushes);
        if (buttons == 9)
        {
            Sys_Printf("Shear dragging face\n");
#line 227
            assert(t.brush->version == t.brush->def->version);
#line 228
            assert(t.face - t.brush->faces >= 0 && t.face - t.brush->faces < t.brush->faceCount && t.face == &t.brush->faces[t.face - t.brush->faces]);
            Brush_SelectFaceForDragging(t.brush->def, (face_t *)((char *)t.brush->def->faces + (t.face - t.brush->faces) * 168), true);
        }
        else if (buttons == 13)
        {
            Sys_Printf("Sticky dragging brush\n");
            for (int i = 0; i < t.brush->faceCount; i++)
                Brush_SelectFaceForDragging(t.brush->def, (face_t *)((char *)t.brush->def->faces + i * 168), false);
        }
        else
            Sys_Printf("Dragging entire selection\n");
        return;
    }

    if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 2)
        return;
    if (selected_brushes.next->next != &selected_brushes)
    {
        for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            if (buttons & 8)
                Brush_SideSelect(b->def, origin, dir, true);
            else
                Brush_SideSelect(b->def, origin, dir, false);
        }
    }
    else if (buttons & 8)
        Brush_SideSelect(selected_brushes.next->def, origin, dir, true);
    else
        Brush_SideSelect(selected_brushes.next->def, origin, dir, false);
    Sys_Printf("Side stretch\n");
    drag_ok = true;
    Undo_Start("side stretch");

    Undo_AddBrushList((brush_t *)&selected_brushes);
}

// 0x00460fe0
void Drag_Begin(int x, int y, int buttons, const float *xaxis, const float *yaxis, const float *origin, const float *dir, void (*pfnDragRect)(int, int, int, int, float *))
{
    int flags = 0;
    edTrace_t t;
    int mode;

    g_qeglobals.d_selectRectFunc = pfnDragRect;
    VectorClear(pressdelta);
    VectorClear(vPressStart);
    drag_ok = false;
    drag_first = true;
    if (g_PrefsDlg.m_bEntitiesOff)
        flags = 0x200;
    if (g_PrefsDlg.m_bModelSelection)
        flags |= 0x400;
    if (g_PrefsDlg.m_bSkyBrushOff)
        flags |= 0x800;

#line 323
    assert((buttons & MK_ALT) == 0);

    if ((buttons == 5 && AltDown() || buttons == 6 && AltDown()) && g_qeglobals.d_select_mode != 4)
    {
        if (g_nPatchClickedView == 1)
        {
            if (dir[0] && dir[1] && dir[2])
                Select_Ray(origin, dir, flags);
            else
                Select_Ray(origin, dir, flags | 4);
        }
        else
            Drag_Setup(x, y, buttons, xaxis, yaxis, origin, dir);
        return;
    }
    if (buttons == 13 && AltDown() && g_qeglobals.d_select_mode != 4)
    {
        if (dir[0] && dir[1] && dir[2])
            Select_Ray(origin, dir, flags | 0x40);
        else
            Select_Ray(origin, dir, flags | 0x44);
        return;
    }
    if (buttons == 13 && !AltDown() && g_qeglobals.d_select_mode != 4)
    {
        Select_Ray(origin, dir, 0x208);
        return;
    }
    if (buttons == 5 && !AltDown() && g_qeglobals.d_select_mode != 4)
    {
        if (dir[0] && dir[1] && dir[2])
            Select_Ray(origin, dir, flags);
        else
            Select_Ray(origin, dir, flags | 4);
        return;
    }

    if (AltDown() && (buttons == 1 || buttons == 2))
    {
        mode = g_qeglobals.d_select_mode;
        if ((mode == 0 || mode == 10) && g_curveDialog.IsSoftSelectActive())
        {
            if ((OnlyPatchesSelected() || selected_brushes.next == &selected_brushes && g_curveDialog.CurvEditDlg_OnSomeSetting()) && Patch_Paint_Start())
            {
                mode = g_qeglobals.d_select_mode;
                g_qeglobals.d_select_mode = 10;
                if (mode == 11)
                    CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
                drag_ok = true;
            }
            return;
        }
    }

    if (buttons & 1)
    {
        Drag_Setup(x, y, buttons, xaxis, yaxis, origin, dir);
        return;
    }

    int texButtons = (g_PrefsDlg.m_nMouseButtons == 2) ? 0x2 : 0x10;
    if (buttons == texButtons && !AltDown())
    {
        t = Test_Ray(origin, dir, 0x200);
        if (t.face)
        {
        VectorCopy(t.brush->def->mins, g_qeglobals.d_new_brush_bottom);
        VectorCopy(t.brush->def->maxs, g_qeglobals.d_new_brush_top);
#line 424
        assert(t.face - t.brush->faces >= 0 && t.face - t.brush->faces < t.brush->faceCount && t.face == &t.brush->faces[t.face - t.brush->faces]);
#line 425
        assert(t.brush->version == t.brush->def->version);
        char *f = (char *)t.brush->def->faces + (t.face - t.brush->faces) * 168;
        if (t.brush->patch)
            Terrain_GetTexdef(t.brush->def->patch, (float *)(f + g_qeglobals.activeMaterial * 28 + 36));
#line 430
        assert((t.brush->patch == NULL && t.brush->def->patch == NULL) || (t.brush->patch->def == t.brush->def->patch));
        Texture_SetTexture(t.brush->patch ? t.brush->patch->def : NULL, (texdef_t *)(f + g_qeglobals.activeMaterial * 28 + 36));
        Surf_UpdateInspector();
        UpdatePatchInspector();
        }
        else
            Sys_Printf("Did not select a texture\n");
        return;
    }
    if (buttons == (texButtons | 8) && !AltDown())
    {
        t = Test_Ray(origin, dir, 0);
        if (!t.brush)
        {
            Sys_Printf("Didn't hit a brush\n");
            return;
        }
        if (t.brush->owner->def->eclass->fixedsize)
        {
            Sys_Printf("Can't change an entity texture\n");
            return;
        }
        BrushDef_SetTexture(t.brush->def, &g_qeglobals.d_texturewin.texdef, 1, 1, false);
        g_nUpdateBits = -1;
        return;
    }
    if (buttons == (texButtons | 0xc) && !AltDown())
    {
        t = Test_Ray(origin, dir, 0);
        if (!t.brush)
        {
            Sys_Printf("Didn't hit a brush\n");
            return;
        }
        if (t.brush->owner->def->eclass->fixedsize)
        {
            Sys_Printf("Can't change an entity texture\n");
            return;
        }
        if (t.brush->patch)
            BrushDef_SetTexture(t.brush->def, &g_qeglobals.d_texturewin.texdef, 1, 0, false);
        else
        {
#line 493
            assert(t.face - t.brush->faces >= 0 && t.face - t.brush->faces < t.brush->faceCount && t.face == &t.brush->faces[t.face - t.brush->faces]);
            assert(t.brush->version == t.brush->def->version);
            SetFaceTexdef(t.brush->def, (face_t *)((char *)t.brush->def->faces + (t.face - t.brush->faces) * 168), &g_qeglobals.d_texturewin.texdef);
            BrushDef_Build(t.brush->def, true, true);
        }
        g_nUpdateBits = -1;
        return;
    }
    if (buttons == (texButtons | 4) && !AltDown())
    {
        Sys_Printf("Set brush face texture but leave info\n");
        t = Test_Ray(origin, dir, 0);
        if (!t.brush)
        {
            Sys_Printf("Didn't hit a brush\n");
            return;
        }
        if (t.brush->owner->def->eclass->fixedsize)
        {
            Sys_Printf("Can't select an entity brush face\n");
            return;
        }
        if (t.brush->patch)
        {
            patchMesh_t *p = t.brush->patch->def;
            p->radMat[g_qeglobals.activeMaterial] = g_qeglobals.d_texturewin.texdef.radMat;
            p->version++;
            if (g_PatchDialog.GetSafeHwnd())
                g_PatchDialog.GetPatchInfo();
        }
        else
        {
#line 524
            assert(t.face - t.brush->faces >= 0 && t.face - t.brush->faces < t.brush->faceCount && t.face == &t.brush->faces[t.face - t.brush->faces]);
            assert(t.brush->version == t.brush->def->version);
            Face_SetMaterial(t.brush->def, (face_t *)((char *)t.brush->def->faces + (t.face - t.brush->faces) * 168), g_qeglobals.d_texturewin.texdef.radMat);
        }
        g_nUpdateBits = -1;
    }
}

// 0x004619c0
void MoveSelection(vec3_t move)
{
    int i, success;
    brush_t *b;
    CString strStatus;
    vec3_t vTemp, vTemp2, end;

    if (!move[0] && !move[1] && !move[2])
        return;

    move[0] = (g_nScaleHow & SCALE_X) ? 0 : move[0];
    move[1] = (g_nScaleHow & SCALE_Y) ? 0 : move[1];
    move[2] = (g_nScaleHow & SCALE_Z) ? 0 : move[2];

    if (g_bRotateMode || g_bPatchBendMode)
    {
        for (i = 0; i < 3; i++)
        {
            if (move[i] != 0)
            {
                move[i] /= g_qeglobals.d_gridsize;
                move[i] = GridSizeToRotateStep() * move[i];
            }
        }
        if (g_qeglobals.d_gridsize == 1)
        {
            for (i = 0; i < 3; i++)
            {
                if (move[i] != 0)
                    move[i] *= 0.1f;
            }
        }

        float fDeg = -move[2];
        float fAdj = move[2];
        int nAxis = 0;
        if (g_pParentWnd->ActiveXY()->m_nViewType == 2)
        {
            fDeg = -move[1];
            fAdj = move[1];
            nAxis = 2;
        }
        else if (g_pParentWnd->ActiveXY()->m_nViewType == 1)
        {
            fDeg = move[2];
            fAdj = move[2];
            nAxis = 1;
        }
        else
            nAxis = 0;

        g_vRotation[nAxis] += fAdj;
        strStatus.Format("%s x:: %.1f  y:: %.1f  z:: %.1f", g_bPatchBendMode ? "Bend angle" : "Rotation", g_vRotation[0], g_vRotation[1], g_vRotation[2]);
        g_pParentWnd->SetStatusText(2, strStatus);

        if (g_bPatchBendMode)
        {
            Patch_SelectBendNormal();
            Select_RotateAxis(nAxis, fDeg * 2, false, true);
            Patch_SelectBendAxis();
            Select_RotateAxis(nAxis, fDeg, false, true);
        }
        else
        {
            Select_RotateAxis(nAxis, fDeg, false, true);
        }
        return;
    }

    if (g_bScaleMode)
    {
        vec3_t v;
        v[0] = v[1] = v[2] = 1.0;
        if (move[1] > 0)
        {
            v[0] = 1.1f;
            v[1] = 1.1f;
            v[2] = 1.1f;
        }
        else if (move[1] < 0)
        {
            v[0] = 0.9f;
            v[1] = 0.9f;
            v[2] = 0.9f;
        }
        Select_Scale((g_nScaleHow & SCALE_X) ? 1.0 : v[0],
                     (g_nScaleHow & SCALE_Y) ? 1.0 : v[1],
                     (g_nScaleHow & SCALE_Z) ? 1.0 : v[2]);
        g_nUpdateBits |= 0xffffffff;
        return;
    }

    vec3_t vDistance;
    VectorSubtract(pressdelta, vPressStart, vDistance);
    strStatus.Format("Distance x: %.1f  y: %.1f  z: %.1f", vDistance[0], vDistance[1], vDistance[2]);
    g_pParentWnd->SetStatusText(3, strStatus);

    if (g_qeglobals.d_select_mode == 9)
    {
        if (g_qeglobals.selectObject)
            g_qeglobals.selectObject->updateSelection(move[0], move[1], move[2]);
        return;
    }

    if (g_qeglobals.d_num_move_points || g_qeglobals.d_select_mode == 5)
    {
        if (g_qeglobals.d_select_mode == 5)
        {
            Sys_Printf("MoveSelection for sel_area: should never happen, tell a coder\n");
            return;
        }
        if (g_qeglobals.d_select_mode == 4)
        {
            Patch_MoveSelectedPoints(move);
            return;
        }
        if (g_qeglobals.d_select_mode == 1)
        {
            success = true;
            for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
                success &= Brush_MoveVertex(b->def, g_qeglobals.d_move_points[0], move, end, true);
            if (success)
                VectorCopy(end, g_qeglobals.d_move_points[0]);
            return;
        }
        for (i = 0; i < g_qeglobals.d_num_move_points; i++)
            VectorAdd(move, g_qeglobals.d_move_points[i], g_qeglobals.d_move_points[i]);
        for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        {
            VectorCopy(b->def->maxs, vTemp);
            VectorSubtract(vTemp, b->def->mins, vTemp);
            BrushDef_Build(b->def, true, true);
            for (i = 0; i < 3; i++)
            {
                if (b->def->mins[i] >= b->def->maxs[i])
                    break;
                const brushdef_t *def = b->def;
                if (def->maxs[i] - def->mins[i] > MAX_BRUSH_SIZE)
                    break;
            }
            if (i != 3)
                break;
            if (b->patch)
            {
                VectorCopy(b->def->maxs, vTemp2);
                VectorSubtract(vTemp2, b->def->mins, vTemp2);
                VectorSubtract(vTemp2, vTemp, vTemp2);
#line 710
                assert(b->def->patch == b->patch->def);
                if (!Patch_DragScale(vTemp2, b->patch->def, move))
                {
                    b = NULL;
                    break;
                }
            }
        }
        if (b != &selected_brushes)
        {
            Sys_Printf("Brush dragged backwards, move canceled\n");
            for (i = 0; i < g_qeglobals.d_num_move_points; i++)
                VectorSubtract(g_qeglobals.d_move_points[i], move, g_qeglobals.d_move_points[i]);
            for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
                BrushDef_Build(b->def, true, true);
        }
    }
    else
    {
        Select_Move(move, 0);
    }
}

// patch select modes 0xc..0x11 skip the axis lock and the move
#define IsPatchSelectMode(mode) ((mode) == 0xf || (mode) == 0x11 || (mode) == 0xd || (mode) == 0xe || (mode) == 0x10 || (mode) == 0xc)
#define IsPatchSelectMode2(mode) ((mode) == 0xe || (mode) == 0xf || (mode) == 0x10 || (mode) == 0x11 || (mode) == 0xc || (mode) == 0xd)

// 0x004623e0
void Drag_MouseMoved(int x, int y, int buttons, float *origin, float *dir)
{
    vec3_t move, delta;
    int i;

    if (!buttons)
    {
        drag_ok = false;
        g_qeglobals.d_dragSelected = false;
        g_qeglobals.d_dragDeselected = false;
        return;
    }

    if (buttons == MK_SHIFT && !IsPatchSelectMode(g_qeglobals.d_select_mode))
    {
        drag_first = false;
        if (abs(x - pressx) > abs(y - pressy))
            y = pressy;
        else
            x = pressx;
    }

    if (g_qeglobals.d_dragSelected || g_qeglobals.d_dragDeselected)
    {
        if (g_qeglobals.d_select_mode != 4 && !IsPatchSelectMode2(g_qeglobals.d_select_mode))
        {
            if (buttons == 5)
                return;
            if (buttons == 9)
            {
                bool altDown = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
                if (altDown)
                    return;
            }
            else if (buttons == 0xd)
                return;
        }
        g_qeglobals.d_dragSelected = false;
        g_qeglobals.d_dragDeselected = false;
        return;
    }

    if (!drag_ok)
        return;

    if ((buttons & MK_SHIFT) && !IsPatchSelectMode(g_qeglobals.d_select_mode))
    {
        drag_first = false;
        if (abs(x - pressx) > abs(y - pressy))
            y = pressy;
        else
            x = pressx;
    }

    if (g_qeglobals.d_select_mode == 10)
    {
        bool altDown = (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
        if (!altDown)
        {
            int mode = g_qeglobals.d_select_mode;
            g_qeglobals.d_select_mode = 0;
            if (mode == 11)
                CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
            else if (mode == 10)
                SoftSelect_EndPaint();
            drag_ok = false;
            return;
        }
        AdvPatchEdit_ShowHeight(buttons, origin, dir);
        return;
    }

    for (i = 0; i < 3; i++)
    {
        move[i] = drag_yvec[i] * (y - pressy) + drag_xvec[i] * (x - pressx);
        if (g_bRotateMode || g_bPatchBendMode)
        {
            float scale = g_pParentWnd->ActiveXY()->m_fScale;
            move[i] *= scale;
            if (GridSizeToRotateStep() == 1)
                move[i] *= 0.5;
            else if (GridSizeToRotateStep() == 2)
                move[i] *= 0.75;
        }
        if (selected_brushes.next != &selected_brushes && selected_brushes.next->patch && g_bRotateMode
            && GridSizeToRotateStep() == 1)
            move[i] *= 0.5f;
        else if (!g_PrefsDlg.m_bNoClamp)
            move[i] = floor(move[i] / g_qeglobals.d_gridsize + 0.5) * g_qeglobals.d_gridsize;
    }

    VectorSubtract(move, pressdelta, delta);
    VectorCopy(move, pressdelta);

    // the two identical store blocks are merged by the compiler into one
    if (g_qeglobals.d_select_mode == 5)
    {
        g_qeglobals.d_selectRectX[1] = x;
        g_qeglobals.d_selectRectY[1] = y;
        return;
    }
    if (IsPatchSelectMode2(g_qeglobals.d_select_mode))
    {
        g_qeglobals.d_selectRectX[1] = x;
        g_qeglobals.d_selectRectY[1] = y;
        return;
    }
    MoveSelection(delta);
}

// 0x00462760
void Drag_MouseUp(int buttons)
{
    plane_t planes[4];
    int mode;

    g_qeglobals.d_dragSelected = false;
    g_qeglobals.d_dragDeselected = false;
    drag_ok = false;
    SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"drag completed.");

    if (g_qeglobals.d_select_mode == 5 && g_qeglobals.d_selectRectFunc)
    {
        g_qeglobals.d_selectRectFunc(g_qeglobals.d_selectRectX[0], g_qeglobals.d_selectRectY[0], g_qeglobals.d_selectRectX[1], g_qeglobals.d_selectRectY[1], (float *)planes);
        bool bAdd = ((unsigned)buttons >> 3) & 1;
        Terrain_SelectAreaPoints((float *)planes, bAdd);
        Patch_SelectAreaPoints(planes, bAdd);
        mode = g_qeglobals.d_select_mode;
        g_qeglobals.d_select_mode = 4;
        if (mode == 11)
            CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
        else if (mode == 10)
            SoftSelect_EndPaint();
        g_nUpdateBits = -1;
    }

    if (g_nPatchClickedView != 1)
    {
        vec3_t dir, maxs;
        if (g_qeglobals.d_select_mode == 0xf && VectorLength(pressdelta) < 1.0f)
        {
            vec3_t ray;
            VectorClear(ray);
            g_pParentWnd->ActiveXY()->GetPickRay(g_qeglobals.d_selectRectX[0], g_qeglobals.d_selectRectY[0], maxs, ray);
            if (buttons == 4 && AltDown() && g_qeglobals.d_select_mode != 4
                && g_qeglobals.d_select_mode != 6 && g_qeglobals.d_select_mode != 7)
                Select_Ray(maxs, ray, 4);
            else
                Select_Ray(maxs, ray, 0x40);
            g_qeglobals.d_select_mode = 0;
            g_nUpdateBits = -1;
            return;
        }
        else
        {
            bool rectSelect = g_qeglobals.d_select_mode == 0xe || g_qeglobals.d_select_mode == 0xf;
            if (rectSelect)
            {
                vec3_t p1, p2;
                g_pParentWnd->ActiveXY()->GetPickRay(g_qeglobals.d_selectRectX[0], g_qeglobals.d_selectRectY[0], p1, dir);
                if (0) Select_Ray(p1, p2, 0); // stand-in: dead call, makes the second call reload the active view as retail does
                g_pParentWnd->ActiveXY()->GetPickRay(g_qeglobals.d_selectRectX[1], g_qeglobals.d_selectRectY[1], p2, dir);
                dir[0] = p1[0] < p2[0] ? p1[0] : p2[0];
                maxs[0] = p1[0] > p2[0] ? p1[0] : p2[0];
                dir[1] = p1[1] < p2[1] ? p1[1] : p2[1];
                maxs[1] = p1[1] > p2[1] ? p1[1] : p2[1];
                dir[2] = p1[2] < p2[2] ? p1[2] : p2[2];
                maxs[2] = p1[2] > p2[2] ? p1[2] : p2[2];
                if (g_qeglobals.d_select_mode == 0xf)
                    Select_FlipFilteredBrushes(dir, maxs, false);
                else
                    Select_FlipFilteredBrushes(dir, maxs, true);
                g_qeglobals.d_select_mode = 0;
                g_nUpdateBits = -1;
            }
            else if (g_qeglobals.d_select_mode == 0x10 || g_qeglobals.d_select_mode == 0x11)
            {
                g_qeglobals.d_select_mode = 1;
                g_nUpdateBits = -1;
            }
        }
    }

    if (g_qeglobals.d_select_translate[0] != 0 || g_qeglobals.d_select_translate[1] != 0 || g_qeglobals.d_select_translate[2] != 0)
    {
        Select_Move(g_qeglobals.d_select_translate, true);
        VectorClear(g_qeglobals.d_select_translate);
        g_nUpdateBits |= 1;
    }

    g_pParentWnd->SetStatusText(3, "");
    if (g_qeglobals.d_select_mode == 10)
    {
        g_qeglobals.d_select_mode = 0;
        SoftSelect_EndPaint();
        return;
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
}
