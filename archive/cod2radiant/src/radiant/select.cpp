#include "stdafx.h"
#include "PatchDialog.h"
#include "KeyValueSelectDlg.h"
#include "PrefsDlg.h"
#include <afxtempl.h>
#include <math.h>
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/q_shared.h"











class CSelectObject;



void Select_ResetMode()
{
    int mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 0xb)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 0xa)
        SoftSelect_EndPaint();
    g_qeglobals.selectObject = 0;
}









CArray<SelFace, const SelFace &> g_SelectedFaces;









// set the drag mode, leaving the old patch modes (mode in esi in retail)
void Select_SetMode(int mode)
{
    int old = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = mode;
    if (mode == 11 || old == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    if (mode != 10 && old == 10)
        SoftSelect_EndPaint();
}


// brush->owner->def->modelClass->model hit test (retail frame 0x50080)

#include "refexport.h"
class CPrefsDlg;

bool Brush_ModelRay(const float *org, const float *dir, brush_t *brush, float *dist, float *normal)
{
    float verts[0x4000][3];
    unsigned short indices[0x10000];
    orientation_t orient;
    float angles[3];
    float lorg[3], ldir[3];
    float plane[4];
    float t;

#line 61
    assert(brush->owner->def->modelClass);
    assert(brush->owner->def->modelClass->model);
    assert(brush->owner->def->modelClass->model->handle);
    int count = re.Editor_GetModelTris((void *)brush->owner->def->modelClass->model->handle, verts, 0x4000, indices, 0x10000);
    if (count == 0)
        return true;
    entity_t *ent = brush->owner->def;
    if (HasKey(ent, "angles", 0))
        sscanf(ValueForKey(ent->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
    else
    {
        angles[0] = 0;
        angles[1] = 0;
        angles[2] = 0;
    }
    {
        float right[3];
        AngleVectors(angles, orient.axis[0], right, orient.axis[2]);
        orient.axis[1][0] = 0.0f - right[0];
        orient.axis[1][1] = 0.0f - right[1];
        orient.axis[1][2] = 0.0f - right[2];
    }
    VectorCopy((float *)brush->owner->def + 22, orient.origin);
    OrientationPosToLocal(&orient, org, lorg);
    char *scaleStr = ValueForKey(brush->owner->def->epairs, "modelscale");
    if (scaleStr)
    {
        float scale = (float)atof(scaleStr);
        if (scale > 0.0f)
        {
            scale = 1.0f / scale;
            VectorScale(lorg, scale, lorg);
        }
    }
    OrientationDirToLocal(&orient, dir, ldir);
    float best = 3.402823466e+38F;
    for (int i = 0; i < count; i += 3)
    {
        if (RayTriangle(lorg, ldir, verts[indices[i + 2]], verts[indices[i + 1]], verts[indices[i]], 0, &t, 0, 0) && best > t)
        {
            if (normal)
            {
                PlaneFromPoints(plane, verts[indices[i + 1]], verts[indices[i + 2]], verts[indices[i]]);
                VectorCopy(plane, normal);
            }
            best = t;
        }
    }
    if (best == 3.402823466e+38F)
        return false;
    *dist = best;
    return true;
}

// actor/model/patch aware brush hit test (dir in esi in retail)
void BrushList_Ray(const float *origin, const float *dir, int flags, edTrace_t *t, brush_t *list);
faceRender_t *Brush_RayAny(const float *dir, const float *origin, int flags, brush_t *brush, float *dist, float *normal)
{
    orientation_t orient;
    float ldir[3], lorg[3];
    edTrace_t tr;

    faceRender_t *hit = (faceRender_t *)Brush_Ray(origin, dir, brush, dist, normal);
    if (hit)
    {
        if (brush->patch)
        {
            if (!(flags & 0x100) && !Patch_Ray(origin, dir, brush->patch, dist, 0, 0, 0, normal))
                return NULL;
        }
        else if (brush->owner->prefab)
        {
            Entity_GetOrientation(brush->owner->def, &orient);
            OrientationDirToLocal(&orient, dir, ldir);
            OrientationPosToLocal(&orient, origin, lorg);
            tr.dist = 262144.0f;
            BrushList_Ray(lorg, ldir, flags, &tr, &brush->owner->prefab->brushes);
            if (tr.dist == 262144.0f)
                return NULL;
            *dist = tr.dist;
            if (normal)
                OrientationDirToWorld(&orient, tr.normal, normal);
        }
        else if (brush->owner->modelInst && (g_PrefsDlg.m_nEntityShowState & 0x10000))
        {
            if ((flags & 4) && !strnicmp(brush->owner->def->eclass->name, "actor", 5))
                return hit;
            return Brush_ModelRay(origin, dir, brush, dist, normal) ? hit : NULL;
        }
    }
    return hit;
}

// Q3 Test_Ray list walk (list head in edi in retail)
void BrushList_Ray(const float *origin, const float *dir, int flags, edTrace_t *t, brush_t *list)
{
    bool selected = list == &selected_brushes;

    for (brush_t *brush = list->next; brush != list; brush = brush->next)
    {
        if ((flags & 4) && (brush->owner == world_entity || (brush->owner->def->eclass->nShowFlags & 0x10)))
            continue;
#line 176 ".\\select.cpp"
        if (FilterBrush(brush))
            continue;
        assert(brush->def->owner == brush->owner->def);
        eclass_t *ec = brush->owner->def->eclass;
        if (!(ec->nShowFlags & 0x10) && ((flags & 0x200) && ec->fixedsize || (flags & 0x400) && Brush_LoadModel(brush)))
            continue;
        if (brush->patch && (!g_PrefsDlg.m_bSelectCurves || (flags & 0x10)))
            continue;
        if (g_PrefsDlg.m_bSkyBrushOff && strstr(brush->def->faces[0].texdef[g_qeglobals.activeMaterial].radMat->name, "sky"))
            continue;
        float dist;
        float normal[3];
        faceRender_t *hit = Brush_RayAny(dir, origin, flags, brush, &dist, normal);
        if (hit && dist > 0.0f && dist < t->dist)
        {
            VectorCopy(normal, t->normal);
            t->face = hit;
            t->dist = dist;
            t->brush = brush;
            t->selected = selected;
        }
    }
}

// Q3 Test_Ray; returns the closest hit (retail returns edTrace_t through a hidden pointer)
edTrace_t Test_Ray(const float *origin, const float *dir, int flags)
{
    edTrace_t t;
    float dist;

    memset(&t, 0, sizeof(t));
    t.dist = 262144.0f;
    if (flags & 0x40)
    {
        CPtrArray array;
        brush_t *pToSelect = (selected_brushes.next == &selected_brushes) ? NULL : selected_brushes.next;
        Select_Deselect(true);
        for (brush_t *brush = active_brushes.next; brush != &active_brushes; brush = brush->next)
        {
#line 450 ".\\select.cpp"
            if (!FilterBrush(brush) && (!brush->patch || (g_PrefsDlg.m_bSelectCurves && !(flags & 0x10))))
            {
                if (Brush_RayAny(dir, origin, flags, brush, &dist, NULL))
                    array.Add(brush);
            }
        }
        int nSize = array.GetSize();
        if (nSize > 0)
        {
            bool bFound = false;
            for (int i = 0; i < nSize; i++)
            {
                brush_t *b = (brush_t *)array.GetAt(i);
                if (b == pToSelect)
                {
                    int n = (i > 0) ? i - 1 : nSize - 1;
                    pToSelect = (brush_t *)array.GetAt(n);
                    bFound = true;
                    break;
                }
            }
            if (!bFound)
                pToSelect = (brush_t *)array.GetAt(0);
        }
        if (pToSelect)
        {
            t.normal[0] = 0;
            t.normal[1] = 0;
            t.normal[2] = 1.0f;
            faceRender_t *face = (faceRender_t *)Brush_Ray(origin, dir, pToSelect, &dist, t.normal);
            t.dist = dist;
            t.brush = pToSelect;
            t.face = face;
            t.selected = false;
            return t;
        }
    }
    if (!(flags & 1))
        BrushList_Ray(origin, dir, flags, &t, &active_brushes);
    if (!(flags & 2))
        BrushList_Ray(origin, dir, flags, &t, &selected_brushes);
    if ((flags & 4) && !t.brush)
        return Test_Ray(origin, dir, flags - 4);
    return t;
}

// Q3 Test_Ray retried at the four diagonal 1-unit offsets
edTrace_t Trace_AllDirectionsIfFailed(const float *origin, const float *dir, int flags)
{
    edTrace_t t;
    float o[3];

    t = Test_Ray(origin, dir, flags);
    if (t.brush)
        return t;
    VectorCopy(origin, o);
    o[0] += 1.0f;
    o[1] += 1.0f;
    t = Test_Ray(o, dir, flags);
    if (t.brush)
        return t;
    VectorCopy(origin, o);
    o[0] += 1.0f;
    o[1] -= 1.0f;
    t = Test_Ray(o, dir, flags);
    if (t.brush)
        return t;
    VectorCopy(origin, o);
    o[0] -= 1.0f;
    o[1] += 1.0f;
    t = Test_Ray(o, dir, flags);
    if (t.brush)
        return t;
    VectorCopy(origin, o);
    o[0] -= 1.0f;
    o[1] -= 1.0f;
    return Test_Ray(o, dir, flags);
}

// Q3 Select_Brush
void Select_Brush(brush_t *brush, bool bComplete, bool bStatus, bool bPositionView)
{
    float mins[3], maxs[3], size[3];
    entityInst_t *e;
    brush_t *b, *next;

#line 335
    assert((g_SelectedFaces.GetSize() == 0) || brush->patch);
    if (g_qeglobals.d_select_count < 2)
        g_qeglobals.d_select_order[g_qeglobals.d_select_count] = brush;
    g_qeglobals.d_select_count++;
    e = brush->owner;
#line 347
    assert(e);
    if (e != world_entity && bComplete == true)
    {
        for (b = active_brushes.next; b != &active_brushes; b = next)
        {
            next = b->next;
            if (b->owner == e)
            {
                Brush_RemoveFromList(b);
                Brush_AddToList(b, &selected_brushes);
            }
        }
    }
    else
    {
        Brush_RemoveFromList(brush);
        Brush_AddToList(brush, &selected_brushes);
    }
    if (bStatus)
    {
        vec3_t size;
        Select_GetBounds(mins, maxs);
        VectorSubtract(maxs, mins, size);
        CString strStatus;
        strStatus.Format("Selection X:: %.1f  Y:: %.1f  Z:: %.1f", size[0], size[1], size[2]);
        g_pParentWnd->SetStatusText(2, strStatus);
    }
    if (bPositionView)
        g_pParentWnd->m_pXYWnd->PositionView();
}

// select every face of a brush (a patch brush is moved whole)
void Select_BrushFaces(brush_t *brush)
{
    Brush_SyncVersion(brush);
    if (brush->patch)
    {
        Brush_RemoveFromList(brush);
        Brush_AddToList(brush, &selected_brushes);
        return;
    }
    for (int j = 0; j < brush->faceCount; j++)
    {
        faceRender_t *face = &brush->faces[j];
        int i;
        for (i = 0; i < g_SelectedFaces.GetSize(); i++)
        {
            if (face == g_SelectedFaces.GetAt(i).face)
                break;
        }
        if (i < g_SelectedFaces.GetSize())
        {
#line 412
            assert(brush == g_SelectedFaces.GetAt( i ).brush);
        }
        else
        {
            SelFace selFace;
            selFace.brush = brush;
            selFace.face = face;
            selFace.index = j;
#line 423
            assert(selFace.face == &selFace.brush->faces[selFace.index]);
            assert(selFace.brush->version == selFace.brush->def->version);
            g_SelectedFaces.Add(selFace);
        }
    }
}

// deselect every face of a brush
void Deselect_BrushFaces(brush_t *brush)
{
    if (brush->patch)
    {
        Brush_RemoveFromList(brush);
        Brush_AddToList(brush, &active_brushes);
        return;
    }
    for (int i = 0; i < brush->faceCount; i++)
    {
        faceRender_t *face = &brush->faces[i];
        for (int j = 0; j < g_SelectedFaces.GetSize(); j++)
        {
            if (face == g_SelectedFaces.GetAt(j).face)
            {
                g_SelectedFaces.RemoveAt(j);
                break;
            }
        }
    }
}

// rebuild the selected face list from the selected brushes
void Select_FacesFromBrushes()
{
    brush_t *b, *next;

    if (selected_brushes.next == &selected_brushes)
        return;
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->patch == NULL)
        {
            Deselect_BrushFaces(b);
            for (int i = 0; i < b->faceCount; i++)
            {
                SelFace selFace;
                selFace.brush = b;
                selFace.face = &b->faces[i];
                selFace.index = i;
                Brush_SyncVersion(b);
#line 488
                assert(selFace.face == &selFace.brush->faces[selFace.index]);
#line 489
                assert(selFace.brush->version == selFace.brush->def->version);
                g_SelectedFaces.Add(selFace);
            }
        }
    }
    for (b = selected_brushes.next; b != &selected_brushes; b = next)
    {
        next = b->next;
        if (b->patch == NULL)
        {
            Brush_RemoveFromList(b);
            Brush_AddToList(b, &active_brushes);
        }
    }
    g_qeglobals.d_select_count = 0;
    if (g_PatchDialog.GetSafeHwnd())
        g_PatchDialog.GetPatchInfo();
}

// Q3 Select_Ray: pick a brush or face under the ray and toggle its selection
#define AltDown() ((bool)((unsigned)GetAsyncKeyState(VK_MENU) >> 15 & 1))

void Select_Ray(const float *origin, const float *dir, int flags)
{
    edTrace_t t;
    SelFace selFace;
    entityInst_t *e;
    brush_t *b, *next;
    int mode, i;

    t = Test_Ray(origin, dir, flags);
    if (!t.brush)
        return;
    mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
    g_qeglobals.selectObject = NULL;

    if ((flags & 8) && t.brush->patch == NULL)
    {
#line 534
        assert(t.face);
        if (t.brush->owner->def->eclass->fixedsize)
            return;
        Select_FacesFromBrushes();
        for (i = 0; i < g_SelectedFaces.GetSize(); i++)
        {
            if (t.face == g_SelectedFaces.GetAt(i).face)
            {
                if (g_qeglobals.d_dragSelected)
                    return;
                g_SelectedFaces.RemoveAt(i);
                g_qeglobals.d_dragDeselected = true;
                g_nUpdateBits = -1;
                return;
            }
        }
        if (g_qeglobals.d_dragDeselected)
            return;
        selFace.brush = t.brush;
        selFace.face = t.face;
        selFace.index = t.face - t.brush->faces;
#line 567
        assert(selFace.index >= 0 && selFace.index < t.brush->faceCount);
#line 568
        assert(selFace.brush->version == selFace.brush->def->version);
        g_SelectedFaces.Add(selFace);
        g_qeglobals.d_dragSelected = true;
    }
    else if (g_SelectedFaces.GetSize() != 0 && t.brush->patch == NULL)
    {
        e = t.brush->owner;
        bool found = false;
        for (i = 0; i < g_SelectedFaces.GetSize(); i++)
        {
            if (t.face == g_SelectedFaces.GetAt(i).face)
            {
                found = true;
                break;
            }
        }
        if (found)
        {
            if (g_qeglobals.d_dragSelected)
                return;
            if (e && e != world_entity && AltDown())
            {
                for (b = active_brushes.next; b != &active_brushes; b = next)
                {
                    next = b->next;
                    if (b->owner == e)
                        Deselect_BrushFaces(b);
                }
            }
            else
                Deselect_BrushFaces(t.brush);
            g_qeglobals.d_dragDeselected = true;
            g_nUpdateBits = -1;
            return;
        }
        if (g_qeglobals.d_dragDeselected)
            return;
        if (e && e != world_entity && AltDown())
        {
            for (b = active_brushes.next; b != &active_brushes; b = next)
            {
                next = b->next;
                if (b->owner == e)
                    Select_BrushFaces(b);
            }
        }
        else
            Select_BrushFaces(t.brush);
        g_qeglobals.d_dragSelected = true;
    }
    else if (t.selected)
    {
        if (g_qeglobals.d_dragSelected)
            return;
        e = t.brush->owner;
        if (e && e != world_entity && AltDown())
        {
            for (b = selected_brushes.next; b != &selected_brushes; b = next)
            {
                next = b->next;
                if (b->owner == e)
                {
                    Brush_RemoveFromList(b);
                    Brush_AddToList(b, &active_brushes);
                }
            }
        }
        else
        {
            Brush_RemoveFromList(t.brush);
            Brush_AddToList(t.brush, &active_brushes);
        }
        if (g_PatchDialog.GetSafeHwnd())
            g_PatchDialog.GetPatchInfo();
        g_qeglobals.d_dragDeselected = true;
    }
    else
    {
        if (g_qeglobals.d_dragDeselected)
            return;
        Select_Brush(t.brush, (GetKeyState(VK_MENU) & 0x8000) != 0, true, false);
        g_qeglobals.d_dragSelected = true;
    }
    g_nUpdateBits = -1;
}


void Select_Delete()
{
    int mode;

    g_SelectedFaces.RemoveAll();
    mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
    g_qeglobals.selectObject = NULL;
    g_qeglobals.d_select_count = 0;
    g_qeglobals.d_num_move_points = 0;
    brush_t *b;
    while ((b = selected_brushes.next) != &selected_brushes)
    {
        entityInst_t *e = b->owner;
        Brush_Free(b);
        if (e->brushes.ownerNext == &e->brushes && e != world_entity)
            Entity_Free(e);
    }
    g_nUpdateBits = -1;
}

// Q3 Select_Deselect
void Select_Deselect(bool bDeselectFaces)
{
    Patch_Deselect();
    g_qeglobals.d_workcount++;
    g_qeglobals.d_select_count = 0;
    g_qeglobals.d_num_move_points = 0;
    brush_t *b = selected_brushes.next;
    if (bDeselectFaces)
        g_SelectedFaces.RemoveAll();
    if (b != &selected_brushes)
    {
        Select_ResetMode();






        for (int i = 0; i < 3; i++)
        {
            if (b->def->mins[i] < b->def->maxs[i])
            {
                g_qeglobals.d_new_brush_bottom[i] = b->def->mins[i];
                g_qeglobals.d_new_brush_top[i] = b->def->maxs[i];
            }
        }
        selected_brushes.next->prev = &active_brushes;
        selected_brushes.prev->next = active_brushes.next;
        active_brushes.next->prev = selected_brushes.prev;
        active_brushes.next = selected_brushes.next;
        selected_brushes.prev = selected_brushes.next = &selected_brushes;
        UpdateSelection(-1, NULL);
    }
    g_nUpdateBits = -1;
}


// Q3 Select_Move
void Select_Move(float *delta, bool bSnap)
{
    brush_t *b;
    float vMin[3], vMax[3];
    CString strStatus;

    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        Brush_Move(b->def, delta, bSnap);

    Select_GetBounds(vMin, vMax);
    strStatus.Format("Origin X:: %.1f  Y:: %.1f  Z:: %.1f", vMin[0], vMax[1], vMax[2]);
    g_pParentWnd->SetStatusText(2, strStatus);
}




// Q3 Select_Clone: copy, paste, nudge by one grid step
void Clone_Selection()
{
#line 793
    assert(g_pParentWnd->ActiveXY());
    g_bScreenUpdates = false;
    g_pParentWnd->ActiveXY()->Copy();
    g_pParentWnd->ActiveXY()->Paste();
    g_pParentWnd->NudgeSelection(2, g_qeglobals.d_gridsize);
    g_pParentWnd->NudgeSelection(3, g_qeglobals.d_gridsize);
    g_bScreenUpdates = true;
    g_nUpdateBits = -1;
}

// 0x0046ff10 (953 B): set the texture of the selected faces or brushes, with undo
void Brush_SetTexture(const texdef_t *td, bool flags)
{
    int selCount = g_SelectedFaces.GetSize();
    const char *name;
    if (selCount == 0 && selected_brushes.next == &selected_brushes)
        return;
    name = selCount ? "set face textures" : "set brush textures";
    Undo_Start((char *)name);

    for (int i = 0; i < selCount; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
        Undo_AddBrush(selFace.brush->def);
#line 828
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        assert(selFace.brush->faceCount == selFace.brush->def->faceCount);
        SetFaceTexdef(selFace.brush->def, &selFace.brush->def->faces[selFace.index], td);
        brushdef_t *d = selFace.brush->def;
        BrushDef_Build(d, false, true);




        Brush_UpdateSpecialMaterialFlag(selFace.brush->def);
        Undo_TouchBrush(selFace.brush->def);
        Brush_SyncVersion(selFace.brush);
#line 839
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
    }
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->owner->def->eclass->fixedsize)
        {
            Undo_AddBrush(b->def);
            BrushDef_SetTexture(b->def, td, flags, 0, true);
            if (0) BrushDef_SetTexture(b->def, td, flags, 0, true); // stand-in: never runs, only makes the compiler produce the retail code
            Undo_TouchBrush(b->def);
        }
    }
    Undo_End();
    g_nUpdateBits = -1;
}

// 0x004702d0 (957 B): set the texture mapping mode of the selection, with undo
void Brush_SetTextureMapping(const texdef_t *td)
{
    int selCount = g_SelectedFaces.GetSize();
    const char *name;
    if (selCount == 0 && selected_brushes.next == &selected_brushes)
        return;
    name = selCount ? "set face texture mapping" : "set brush texture mapping";
    Undo_Start((char *)name);

    for (int i = 0; i < selCount; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
        Undo_AddBrush(selFace.brush->def);
#line 875
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        assert(selFace.brush->faceCount == selFace.brush->def->faceCount);
        Face_SetTexMapping(selFace.brush->def, &selFace.brush->def->faces[selFace.index], td);
        brushdef_t *d = selFace.brush->def;
        BrushDef_Build(d, true, true);




        Brush_UpdateSpecialMaterialFlag(selFace.brush->def);
        Undo_TouchBrush(selFace.brush->def);
        Brush_SyncVersion(selFace.brush);
#line 886
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
    }
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->owner->def->eclass->fixedsize)
        {
            Undo_AddBrush(b->def);
            BrushDef_SetTexMapping(b->def, td);
            Undo_TouchBrush(b->def);
        }
    }
    Undo_End();
    g_nUpdateBits = -1;
}

// 0x00470690 (960 B): set the sample size of the selection, with undo
void Brush_SetSampleSize(int size)
{
    int selCount = g_SelectedFaces.GetSize();
    const char *name;
    if (selCount == 0 && selected_brushes.next == &selected_brushes)
        return;
    name = selCount ? "set face samplesize" : "set brush samplesize";
    Undo_Start((char *)name);

    for (int i = 0; i < selCount; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
        Undo_AddBrush(selFace.brush->def);
#line 922
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        assert(selFace.brush->faceCount == selFace.brush->def->faceCount);
        Face_SetSampleSize(selFace.brush->def, &selFace.brush->def->faces[selFace.index], size);
        brushdef_t *d = selFace.brush->def;
        BrushDef_Build(d, true, true);




        Brush_UpdateSpecialMaterialFlag(selFace.brush->def);
        Undo_TouchBrush(selFace.brush->def);
        Brush_SyncVersion(selFace.brush);
#line 933
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
    }
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (!b->owner->def->eclass->fixedsize)
        {
            Undo_AddBrush(b->def);
            BrushDef_SetSampleSize(b->def, size);
            Undo_TouchBrush(b->def);
        }
    }
    Undo_End();
    g_nUpdateBits = -1;
}

void Select_GetBounds(float mins[3], float maxs[3])
{
    ClearBounds(mins, maxs);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        ExpandBounds(b->def->mins, b->def->maxs, mins, maxs);
}


// bounds of the selection, folding in the selected face windings
void Select_GetFaceBounds(float mins[3], float maxs[3])
{
    int n = g_SelectedFaces.GetSize();

    if (n <= 0)
    {
        Select_GetBounds(mins, maxs);
        return;
    }
    for (int i = 0; i < n; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
        for (int j = 0; j < selFace.brush->def->faces[0].w->pointCount; j++)
            AddPointToBounds(selFace.brush->def->faces[selFace.index].w->points[j], mins, maxs);
    }
}

void Select_GetTrueMid(float mid[3])
{
    float bounds[2][3];
    Select_GetBounds(bounds[0], bounds[1]);
    mid[0] = (bounds[0][0] + bounds[1][0]) * 0.5f;
    mid[1] = (bounds[0][1] + bounds[1][1]) * 0.5f;
    mid[2] = (bounds[0][2] + bounds[1][2]) * 0.5f;
}

// middle of the selection snapped to the grid, or the true middle when no-clamp is set
void Select_GetMid(float *mid)
{
    float mins[3], maxs[3];

    if (g_PrefsDlg.m_bNoClamp)
    {
        Select_GetTrueMid(mid);
        return;
    }
    Select_GetBounds(mins, maxs);
    for (int i = 0; i < 3; i++)
        {
        float t = floor((mins[i] + maxs[i]) * 0.5f / g_qeglobals.d_gridsize);
        mid[i] = g_qeglobals.d_gridsize * t;
    }
}

// apply a transform to every selected brush
void Select_ApplyMatrix_SelectedBrushes(float *origin, float *matrix, bool bSnap, int nAxis, float fDeg, bool bFlip)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        Brush_ApplyMatrix(b, (vec3_t *)matrix, bSnap, nAxis, fDeg, bFlip, origin);
}

// mirror the selection about one axis through its middle
void Select_FlipAxis(int axis)
{
    float matrix[3][3], mid[3];

    Select_GetMid(mid);
    AxisClear(matrix);
    matrix[axis][axis] = -1.0f;
    Select_ApplyMatrix_SelectedBrushes(mid, matrix[0], 1, 0, 0.0f, true);
    g_nUpdateBits = -1;
}

// Q3 Select_Scale

void Select_Scale(float x, float y, float z)
{
    float mid[3];

    Select_GetMid(mid);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->patch)
        {
            float scale[3];
            scale[0] = x;
            scale[1] = y;
            scale[2] = z;
#line 1066
            assert(b->patch->def == b->def->patch);
            Patch_Scale((patchMesh_t *)b->def->patch, mid, scale, true);
        }
        else
        {
            for (int i = 0; i < b->faceCount; i++)
            {
                face_t *f = &b->def->faces[i];
                int j = 0;
                do
                {
                    VectorSubtract(f->planepts[j], mid, f->planepts[j]);
                    f->planepts[j][0] = x * f->planepts[j][0];
                    f->planepts[j][1] = y * f->planepts[j][1];
                    f->planepts[j][2] = z * f->planepts[j][2];
                    VectorAdd(mid, f->planepts[j], f->planepts[j]);
                    j++;
                } while (j < 3);
            }
            BrushDef_Build(b->def, false, true);
        }
    }
}

// Q3 Select_RotateAxis
void Select_RotateAxis(int axis, float deg, bool bUpdate, bool bMouse)
{
    float matrix[3][3], origin[3], s, c;

    if (deg == 0.0f)
        return;
    if (bMouse)
    {
        origin[0] = g_vRotateOrigin[0];
        origin[1] = g_vRotateOrigin[1];
        origin[2] = g_vRotateOrigin[2];
    }
    else
    {
        Select_GetMid(origin);
    }
    deg = -deg;
    SinCosDegrees(deg, &s, &c);
    AxisClear(matrix);
    switch (axis)
    {
    case 0:
        matrix[1][1] = c;
        matrix[1][2] = -s;
        matrix[2][1] = s;
        matrix[2][2] = c;
        break;
    case 1:
        matrix[0][0] = c;
        matrix[0][2] = s;
        matrix[2][0] = -s;
        matrix[2][2] = c;
        break;
    case 2:
        matrix[0][0] = c;
        matrix[0][1] = -s;
        matrix[1][0] = s;
        matrix[1][1] = c;
        break;
    }
    Select_ApplyMatrix_SelectedBrushes(origin, matrix[0], !bMouse, axis, deg, false);
    if (bUpdate)
        g_nUpdateBits = -1;
}

// Q3 Select_CompleteTall: select every brush inside the volume of the single selected brush
void Select_CompleteTall()
{
    float mins[3], maxs[3];
    brush_t *b, *next;
    int d1, d2, mode;

    if (!QE_SingleBrush(false))
        return;








    mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
    b = selected_brushes.next;
    g_qeglobals.selectObject = NULL;
    mins[0] = b->def->mins[0];
    mins[1] = b->def->mins[1];
    mins[2] = b->def->mins[2];
    maxs[0] = b->def->maxs[0];
    maxs[1] = b->def->maxs[1];
    maxs[2] = b->def->maxs[2];
    Select_Delete();
    d1 = g_pParentWnd->ActiveXY()->m_nViewType == 0;
    d2 = (g_pParentWnd->ActiveXY()->m_nViewType != 2) + 1;
    for (b = active_brushes.next; b != &active_brushes; b = next)
    {
        next = b->next;
        if (b->def->maxs[d1] > maxs[d1] || b->def->mins[d1] < mins[d1])
            continue;
        if (b->def->maxs[d2] > maxs[d2] || b->def->mins[d2] < mins[d2])
            continue;
        if (FilterBrush(b))
            continue;
        Brush_RemoveFromList(b);
        Brush_AddToList(b, &selected_brushes);
    }
    g_nUpdateBits = -1;
}


// select (or deselect) the brushes inside a rectangle in the active view
void Select_FlipFilteredBrushes(float *mins, float *maxs, bool bSelect)
{
    brush_t *list, *b, *next;
    int d1, d2;

    d1 = g_pParentWnd->ActiveXY()->m_nViewType == 0;
    d2 = (g_pParentWnd->ActiveXY()->m_nViewType != 2) + 1;
    list = bSelect ? &active_brushes : &selected_brushes;
    for (b = list->next; b != list; b = next)
    {
        next = b->next;
        if (b->def->maxs[d1] > maxs[d1] || b->def->mins[d1] < mins[d1])
            continue;
        if (b->def->maxs[d2] > maxs[d2] || b->def->mins[d2] < mins[d2])
            continue;
        if (FilterBrush(b))
            continue;
        if (bSelect)
        {
            if (g_qeglobals.d_select_count < 2)
                g_qeglobals.d_select_order[g_qeglobals.d_select_count] = b;
            g_qeglobals.d_select_count++;
            Brush_RemoveFromList(b);
            Brush_AddToList(b, &selected_brushes);
        }
        else
        {
            Brush_RemoveFromList(b);
            Brush_AddToList(b, &active_brushes);
        }
    }
    g_nUpdateBits = -1;
}

// Q3 Select_PartialTall: touching the volume in the two view axes
void Select_PartialTall()
{
    float mins[3], maxs[3];
    brush_t *b, *next;
    int mode;
    int d1, d2;

    if (!QE_SingleBrush(false))
        return;








    mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
    b = selected_brushes.next;
    g_qeglobals.selectObject = NULL;
    mins[0] = b->def->mins[0];
    mins[1] = b->def->mins[1];
    mins[2] = b->def->mins[2];
    maxs[0] = b->def->maxs[0];
    maxs[1] = b->def->maxs[1];
    maxs[2] = b->def->maxs[2];
    Select_Delete();
    d1 = g_pParentWnd->ActiveXY()->m_nViewType == 0;
    d2 = (g_pParentWnd->ActiveXY()->m_nViewType != 2) + 1;
    for (b = active_brushes.next; b != &active_brushes; b = next)
    {
        next = b->next;
        if (b->def->mins[d1] > maxs[d1] || b->def->maxs[d1] < mins[d1])
            continue;
        if (b->def->mins[d2] > maxs[d2] || b->def->maxs[d2] < mins[d2])
            continue;
        if (FilterBrush(b))
            continue;
        Brush_RemoveFromList(b);
        Brush_AddToList(b, &selected_brushes);
    }
    g_nUpdateBits = -1;
}

// Q3 Select_Touching: touching the volume (one unit of slack) on all three axes
void Select_Touching()
{
    float mins[3], maxs[3];
    brush_t *b, *next;
    int mode;
    int i;

    if (!QE_SingleBrush(false))
        return;








    mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
    b = selected_brushes.next;
    g_qeglobals.selectObject = NULL;
    mins[0] = b->def->mins[0];
    mins[1] = b->def->mins[1];
    mins[2] = b->def->mins[2];
    maxs[0] = b->def->maxs[0];
    maxs[1] = b->def->maxs[1];
    maxs[2] = b->def->maxs[2];
    Select_Delete();
    for (b = active_brushes.next; b != &active_brushes; b = next)
    {
        next = b->next;
        for (i = 0; i < 3; i++)
        {
            if (maxs[i] + 1 < b->def->mins[i] || mins[i] - 1 > b->def->maxs[i])
                break;
        }
        if (i == 3 && !b->hiddenBrush && !BrushDef_IsFiltered(b->def))
        {
            Brush_RemoveFromList(b);
            Brush_AddToList(b, &selected_brushes);
        }
    }
    g_nUpdateBits = -1;
}

// Q3 Select_Inside: fully inside the volume
void Select_Inside()
{
    float mins[3], maxs[3];
    brush_t *b, *next;
    int mode;
    int i;

    if (!QE_SingleBrush(false))
        return;








    mode = g_qeglobals.d_select_mode;
    g_qeglobals.d_select_mode = 0;
    if (mode == 11)
        CMainFrame_UpdatePatchToolbarButtons(g_pParentWnd);
    else if (mode == 10)
        SoftSelect_EndPaint();
    b = selected_brushes.next;
    g_qeglobals.selectObject = NULL;
    mins[0] = b->def->mins[0];
    mins[1] = b->def->mins[1];
    mins[2] = b->def->mins[2];
    maxs[0] = b->def->maxs[0];
    maxs[1] = b->def->maxs[1];
    maxs[2] = b->def->maxs[2];
    Select_Delete();
    for (b = active_brushes.next; b != &active_brushes; b = next)
    {
        next = b->next;
        for (i = 0; i < 3; i++)
        {
            if (b->def->maxs[i] > maxs[i] || b->def->mins[i] < mins[i])
                break;
        }
        if (i == 3 && !b->hiddenBrush && !BrushDef_IsFiltered(b->def))
        {
            Brush_RemoveFromList(b);
            Brush_AddToList(b, &selected_brushes);
        }
    }
    g_nUpdateBits = -1;
}

#define sel_assert2(expr, txt)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(txt, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }
void Select_Ungroup()
{
    int num = 0;
    for (brush_t *sb = selected_brushes.next; sb != &selected_brushes; sb = sb->next)
    {
#line 1367
        assert(sb->owner);
        assert(sb->def);
        assert(sb->owner->def == sb->def->owner);
        entityInst_t *e = sb->owner;
        if (e == world_entity || e->def->eclass->fixedsize) continue;
        while (e->brushes.ownerNext != &e->brushes)
        {
            brush_t *b = e->brushes.ownerNext;
            Entity_UnlinkBrush(b->def);
            Entity_LinkBrush(world_entity->def, b->def);
            brushdef_t *bd = b->def; BrushDef_Build(bd, true, true);


            Brush_RemoveFromEntity(b, world_entity);
        }
        sel_assert2(e->brushes.ownerNext == &e->brushes, "e->brushes.ownerNext == &e->brushes");
        Entity_Free(e);
        num++;
    }
    if (num <= 0)
    {
        Sys_Printf("No grouped entities selected.\n");
        return;
    }
    Sys_Printf("Ungrouped %d entit%s.\n", num, (num == 1) ? "y" : "ies");
    g_nUpdateBits = -1;
}

// select every brush whose entity has the same value for a key as the selected one
void Select_ByKeyValue(const char *key)
{
    brush_t *brush, *next;
    const char *val;

    if (selected_brushes.next == &selected_brushes || selected_brushes.next->next != &selected_brushes)
        return;
    brush = selected_brushes.next;
    if (brush->owner == world_entity)
        return;
#line 1410
    assert(brush->owner->def == brush->def->owner);
    val = ValueForKey(brush->owner->def->epairs, key);
    Sys_Printf("Selecting %s %s\n", key, val);
    Select_Deselect(true);
    for (brush = active_brushes.next; brush != &active_brushes; brush = next)
    {
        next = brush->next;
        if (FilterBrush(brush))
            continue;
#line 1422
        assert(brush->owner);
        if (brush->owner != world_entity)
        {
#line 1425
            assert(brush->owner->def == brush->def->owner);
            if (KeyValueEquals(brush->owner->def, key, val))
            {
                Brush_RemoveFromList(brush);
                Brush_AddToList(brush, &selected_brushes);
            }
        }
    }
    g_nUpdateBits = -1;
}

// select the entities that share the selected entity's targetname
void Select_ByTargetname()
{
    Select_ByKeyValue("targetname");
}

// select the entities that share the selected entity's classname
void Select_ByClassname()
{
    Select_ByKeyValue("classname");
}









#line 1459
void Select_ByKeyValueDialog()
{
    CKeyValueSelectDlg dlg;
    if (dlg.DoModal() != IDOK) return;
    bool hasKey = (dlg.m_strKey.GetLength() != 0);
    bool hasVal = (dlg.m_strValue.GetLength() != 0);
    if (!hasKey && !hasVal) return;

    if (!hasKey)
    {
        if (dlg.m_bValSub)
            Sys_Printf("Selecting entities that have a key substring value of '%s'\n", (const char *)dlg.m_strValue);
        else
            Sys_Printf("Selecting entities that have a key value of '%s'\n", (const char *)dlg.m_strValue);
    }
    else if (!hasVal)
    {
        if (dlg.m_bKeySub)
            Sys_Printf("Selecting entities that have a substring key of '%s'\n", (const char *)dlg.m_strKey);
        else
            Sys_Printf("Selecting entities that have the key '%s'\n", (const char *)dlg.m_strKey);
    }
    else
    {
        if (dlg.m_bKeySub && dlg.m_bValSub)
            Sys_Printf("Selecting entities that have a substring key of '%s' with a substring value of '%s'\n", (const char *)dlg.m_strKey, (const char *)dlg.m_strValue);
        else if (dlg.m_bValSub)
            Sys_Printf("Selecting entities that have the key '%s' with a substring value of '%s'\n", (const char *)dlg.m_strKey, (const char *)dlg.m_strValue);
        else if (dlg.m_bKeySub)
            Sys_Printf("Selecting entities that have a substring key of '%s' with the value '%s'\n", (const char *)dlg.m_strKey, (const char *)dlg.m_strValue);
        else
            Sys_Printf("Selecting entities that have the key '%s' with the value '%s'\n", (const char *)dlg.m_strKey, (const char *)dlg.m_strValue);
    }






    Select_Deselect(true);
    brush_t *next;
    for (brush_t *brush = active_brushes.next; brush != &active_brushes; brush = next)
    {
        next = brush->next;
        if (FilterBrush(brush))
            continue;
        if (brush->owner == world_entity)
            continue;
        assert(brush->owner->def == brush->def->owner);
        entity_t *ent = brush->owner->def;
        bool match;
        if (!hasKey)
        {
            if (dlg.m_bValSub)
                match = Entity_HasValueSubstr(ent, dlg.m_strValue);
            else
                match = AnyKeyValueEquals(ent, dlg.m_strValue);
        }
        else if (!hasVal)
        {
            if (dlg.m_bKeySub)
                match = Entity_HasKeySubstr(ent, dlg.m_strKey);
            else
                match = HasKey(ent, dlg.m_strKey, 0);
        }
        else if (dlg.m_bValSub)
        {
            if (dlg.m_bKeySub)
                match = Entity_HasKeySubstrValueSubstr(ent, dlg.m_strKey, dlg.m_strValue);
            else
                match = KeyValueContains(ent, dlg.m_strValue, dlg.m_strKey);
        }
        else
        {
            if (dlg.m_bKeySub)
                match = KeySubstringValueEquals(ent, dlg.m_strKey, dlg.m_strValue);
            else
                match = KeyValueEquals(ent, dlg.m_strKey, dlg.m_strValue);
        }
        if (match)
        {
            Brush_RemoveFromList(brush);
            Brush_AddToList(brush, &selected_brushes);
        }
    }
    g_nUpdateBits = -1;
}





























// 0x00471dd0 (972 B)
void Select_Connected()
{
    if (selected_brushes.next == &selected_brushes)
        return;

    Select_ResetMode();

    bool found;
    brush_t *brush;
    brush_t *next;
    const char *val;
    do
    {
        found = false;
        for (brush = selected_brushes.next; brush != &selected_brushes; brush = brush->next)
        {
            if (brush->owner == world_entity)
                continue;
            assert(brush->def->owner == brush->owner->def);
            entity_t *ent = brush->owner->def;

            if (HasKey(ent, "targetname", 0))
            {
                val = ValueForKey(ent->epairs, "targetname");
                for (brush_t *b = active_brushes.next; b != &active_brushes; b = next)
                {
                    next = b->next;
                    if (b->owner == world_entity)
                        continue;
                    if (FilterBrush(b))
                        continue;
                    if (KeyValueEquals(b->owner->def, "target", val))
                    {
                        Brush_RemoveFromList(b);
                        Brush_AddToList(b, &selected_brushes);
                        found = true;
                    }
                }
            }

            if (HasKey(ent, "script_linkTo", 0))
            {
                LinkList links;
                Map_ParseLinkList(&links, ValueForKey(ent->epairs, "script_linkTo"));
                for (brush_t *b = active_brushes.next; b != &active_brushes; b = next)
                {
                    next = b->next;
                    if (b->owner == world_entity)
                        continue;
                    if (FilterBrush(b))
                        continue;
                    const char *ln = ValueForKey(b->owner->def->epairs, "script_linkName");
                    if (ln && ln[0])
                    {
                        int id = atoi(ln);
                        for (int i = 0; i < links.size; i++)
                        {
                            if (id == links.id[i])
                            {
                                Brush_RemoveFromList(b);
                                Brush_AddToList(b, &selected_brushes);
                                found = true;
                                break;
                            }
                        }
                    }
                }
            }

            if (HasKey(ent, "script_linkName", 0))
            {
                int myId = atoi(ValueForKey(ent->epairs, "script_linkName"));
                for (brush_t *b = active_brushes.next; b != &active_brushes; b = next)
                {
                    next = b->next;
                    if (b->owner == world_entity)
                        continue;
                    if (FilterBrush(b))
                        continue;
                    const char *lt = ValueForKey(b->owner->def->epairs, "script_linkTo");
                    if (lt && lt[0])
                    {
                        LinkList links2;
                        Map_ParseLinkList(&links2, lt);
                        for (int i = 0; i < links2.size; i++)
                        {
                            if (myId == links2.id[i])
                            {
                                Brush_RemoveFromList(b);
                                Brush_AddToList(b, &selected_brushes);
                                found = true;
                                break;
                            }
                        }
                    }
                }
            }

            if (HasKey(ent, "target", 0))
            {
                val = ValueForKey(ent->epairs, "target");
                for (brush_t *b = active_brushes.next; b != &active_brushes; b = next)
                {
                    next = b->next;
                    if (b->owner == world_entity)
                        continue;
                    if (FilterBrush(b))
                        continue;
                    if (KeyValueEquals(b->owner->def, "targetname", val))
                    {
                        Brush_RemoveFromList(b);
                        Brush_AddToList(b, &selected_brushes);
                    }
                }
            }
        }
    } while (found);

    g_nUpdateBits = -1;
}


void Select_ChangeBrushType(int clear, int set)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            b->def->faces[i].contents &= ~clear;
            b->def->faces[i].contents |= set;
        }
        if (b->patch)
        {
#line 1745
            assert(b->patch->def == b->def->patch);
            b->patch->def->contents &= ~clear;
            b->patch->def->contents |= set;
        }
    }
    g_nUpdateBits = -1;
}

void Select_ChangeBrushToolflags(int clear, int set)
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            b->def->faces[i].toolFlags &= ~clear;
            b->def->faces[i].toolFlags |= set;
        }
        if (b->patch)
        {
#line 1771
            assert(b->patch->def == b->def->patch);
            b->patch->def->toolFlags &= ~clear;
            b->patch->def->toolFlags |= set;
        }
    }
    g_nUpdateBits = -1;
}




// 0x00472360 (370 B): export a prefab brush tree to Maya MEL
void Prefab_ExportToMaya(brush_t *b, FILE *file, bool merge, bool writeUV, bool b3, float scale)
{
    entityInst_t *prefab = b->owner->prefab;
    fprintf(file, "\t{\r\n");
    fprintf(file, "\t\t$iCurGroup++;\r\n");
    fprintf(file, "\t\t$strGroups[$iCurGroup] = `group -em`;\r\n");
    for (brush_t *p = prefab->brushes.next; p != &prefab->brushes; p = p->next)
    {
        if (p->owner->prefab)
            Prefab_ExportToMaya(p, file, merge, writeUV, b3, scale);
        else if (p->patch)
            Patch_ExportToMaya(file, p->patch, merge, writeUV, b3);
        else
            ExportTo3D(p, file, merge, writeUV, b3, scale);
    }
    fprintf(file, "\t\tmove -x %f -y %f -z %f ($strGroups[$iCurGroup]);\r\n",
        b->owner->def->origin[0], b->owner->def->origin[1], b->owner->def->origin[2]);
    if (HasKey(b->owner->def, "angles", 0))
    {
        vec3_t angles;
        if (HasKey(b->owner->def, "angles", 0))
            sscanf(ValueForKey(b->owner->def->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
        else
        {
            angles[0] = 0.0f;
            angles[1] = 0.0f;
            angles[2] = 0.0f;
        }
        fprintf(file, "\t\trotate -os %f %f %f ($strGroups[$iCurGroup]);\r\n", angles[2], angles[0], angles[1]);
    }
    fprintf(file, "\t\tparent $strGroups[$iCurGroup] $strGroups[$iCurGroup - 1];\r\n");
    fprintf(file, "\t\t$iCurGroup--;\r\n");
    fprintf(file, "\t}\r\n");
}

// 0x004724e0 (698 B): export selected brushes/patches/prefabs to Maya MEL
void ExportToMaya(bool merge, bool writeUV, float scale, bool b3)
{
    CString filename;
    filename = g_strAppPath;
    filename += "\\Maya\\";
    filename += "dryRun.mel";
    FILE *file = fopen(filename, "wt");
    if (!file)
        return;
    g_qeglobals.d_mayaExportTotal = g_qeglobals.d_mayaExportCount;
    g_qeglobals.d_mayaExportCount = 0;
    fprintf(file, "{\r\n");
    fprintf(file, "\tstring $strGroups[];\r\n");
    fprintf(file, "\t$iCurGroup = 0;\r\n");
    fprintf(file, "\t$strGroups[$iCurGroup] = `group -em`;\r\n");
    fprintf(file, "\tprogressWindow -min 0 -max 1;\r\n");
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->owner->prefab)
            Prefab_ExportToMaya(b, file, merge, writeUV, b3, scale);
        else if (b->patch)
            Patch_ExportToMaya(file, b->patch, merge, writeUV, b3);
        else
            ExportTo3D(b, file, merge, writeUV, b3, scale);
    }
    fprintf(file, "\tprogressWindow -edit -ep;\r\n");
    fprintf(file, "}\r\n");
    fclose(file);

    filename = g_strAppPath;
    filename += "\\Maya\\";
    filename += g_PrefsDlg.m_strMayaExport;
    file = fopen(filename, "wt");
    if (!file)
        return;
    fprintf(file, "{\r\n");
    fprintf(file, "\tstring $strGroups[];\r\n");
    fprintf(file, "\t$iCurGroup = 0;\r\n");
    fprintf(file, "\t$strGroups[$iCurGroup] = `group -em`;\r\n");
    fprintf(file, "\tprogressWindow -min 0 -max %d;\r\n", g_qeglobals.d_mayaExportCount);
    g_qeglobals.d_mayaExportTotal = g_qeglobals.d_mayaExportCount;
    g_qeglobals.d_mayaExportCount = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->owner->prefab)
            Prefab_ExportToMaya(b, file, merge, writeUV, b3, scale);
        else if (b->patch)
            Patch_ExportToMaya(file, b->patch, merge, writeUV, b3);
        else
            ExportTo3D(b, file, merge, writeUV, b3, scale);
    }
    fprintf(file, "\tprogressWindow -edit -ep;\r\n");
    fprintf(file, "}\r\n");
    fclose(file);
}

void Select_ClearBrushType()
{
    Select_ChangeBrushType(0x8002084, 0);
}

void Select_SetDetail()
{
    Select_ChangeBrushType(0x2080, 0x8000000);
}

void Select_SetNonColliding()
{
    Select_ChangeBrushType(0, 0x8002080);
}

void Select_SetWeaponClip()
{
    Select_ChangeBrushType(0, 0x8000004);
}

void Select_SetToolFlag100()
{
    Select_ChangeBrushToolflags(0, 0x100);
}

void Select_ClearToolFlag100()
{
    Select_ChangeBrushToolflags(0x100, 0);
}

// callees of the texture and entity commands





// 0x00472860 (870 B): shift the texture of the selected brushes and faces; patches use thousandths
void Brush_ShiftTexture(float x, float y)
{
    int selCount = g_SelectedFaces.GetSize();
    if (selected_brushes.next == &selected_brushes && selCount == 0)
        return;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        float dx, dy;
        if (b->patch)
        {
            dx = x * 0.001f;
            dy = y * 0.001f;
        }
        else
        {
            dx = (float)(int)x;
            dy = (float)(int)y;
        }
        for (int i = 0; i < b->faceCount; i++)
        {
            face_t *f = &b->def->faces[i];
            f->texdef[g_qeglobals.activeTexdef].shift[0] += dx;
            f->texdef[g_qeglobals.activeTexdef].shift[1] += dy;
        }
        brushdef_t *d = b->def;
        BrushDef_Build(d, true, true);




        if (b->patch)
        {
#line 1959
            assert(b->patch->def == b->def->patch);
            Patch_ShiftTexture((patchMesh_t *)b->patch->def, dx, dy);
        }
    }
    if (selCount > 0)
    {
        for (int i = 0; i < selCount; i++)
        {
            SelFace selFace = g_SelectedFaces.GetAt(i);
#line 1969
            assert(selFace.face == &selFace.brush->faces[selFace.index]);
            assert(selFace.brush->version == selFace.brush->def->version);
            face_t *f = &selFace.brush->def->faces[selFace.index];
            f->texdef[g_qeglobals.activeTexdef].shift[0] += x;
            f->texdef[g_qeglobals.activeTexdef].shift[1] += y;
            brushdef_t *d = selFace.brush->def;
            BrushDef_Build(d, true, true);




            Brush_SyncVersion(selFace.brush);
#line 1978
            assert(selFace.face == &selFace.brush->faces[selFace.index]);
            assert(selFace.brush->version == selFace.brush->def->version);
        }
    }
    g_nUpdateBits |= 1;
}

// 0x00472bd0 (1055 B): mirror the texture of the selection along one axis (0 = x, 1 = y), with undo
void Brush_FlipTexture(int axis)
{
    if (selected_brushes.next == &selected_brushes && g_SelectedFaces.GetSize() == 0)
        return;
#line 2000
    assert(axis == 0 || axis == 1);
    const char *name = (axis == 0) ? "flip texture x" : "flip texture y";
    Undo_Start((char *)name);

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            face_t *f = &b->def->faces[i];
            f->texdef[g_qeglobals.activeTexdef].scale[axis] = -f->texdef[g_qeglobals.activeTexdef].scale[axis];
            f->texdef[g_qeglobals.activeTexdef].shift[axis] = 1.0f - f->texdef[g_qeglobals.activeTexdef].shift[axis];
        }
        brushdef_t *d = b->def;
        BrushDef_Build(d, true, true);




        if (b->patch)
        {
#line 2014
            assert(b->patch->def == b->def->patch);
            Patch_FlipTexCoord((patchMesh_t *)b->patch->def, axis);
        }
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    int selCount = g_SelectedFaces.GetSize();
    for (int i = 0; i < selCount; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
#line 2024
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        Undo_AddBrush(selFace.brush->def);
        face_t *f = &selFace.brush->def->faces[selFace.index];
        f->texdef[g_qeglobals.activeTexdef].scale[axis] = -f->texdef[g_qeglobals.activeTexdef].scale[axis];
        brushdef_t *d = selFace.brush->def;
        BrushDef_Build(d, true, true);




        Undo_TouchBrush(selFace.brush->def);
        Brush_SyncVersion(selFace.brush);
#line 2034
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
    }
    Undo_End();
    g_nUpdateBits |= 1;
}

// 0x00472ff0 (1012 B): add to the texture scale of the selection, with undo
void Brush_ScaleTexture(int x, int y)
{
    if (selected_brushes.next == &selected_brushes && g_SelectedFaces.GetSize() == 0)
        return;
    Undo_Start("scale texture");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        for (int i = 0; i < b->faceCount; i++)
        {
            face_t *f = &b->def->faces[i];
            f->texdef[g_qeglobals.activeTexdef].scale[0] += (float)x;
            f->texdef[g_qeglobals.activeTexdef].scale[1] += (float)y;
        }
        brushdef_t *d = b->def;
        BrushDef_Build(d, true, true);




        if (b->patch)
        {
#line 2069
            assert(b->patch->def == b->def->patch);
            Patch_ScaleTexture((patchMesh_t *)b->patch->def, (float)x, (float)y);
        }
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    int selCount = g_SelectedFaces.GetSize();
    for (int i = 0; i < selCount; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
#line 2079
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        Undo_AddBrush(selFace.brush->def);
        face_t *f = &selFace.brush->def->faces[selFace.index];
        f->texdef[g_qeglobals.activeTexdef].scale[0] += (float)x;
        f->texdef[g_qeglobals.activeTexdef].scale[1] += (float)y;
        brushdef_t *d = selFace.brush->def;
        BrushDef_Build(d, true, true);




        Undo_TouchBrush(selFace.brush->def);
        Brush_SyncVersion(selFace.brush);
#line 2090
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
    }
    Undo_End();
    g_nUpdateBits |= 1;
}

// 0x004733f0 (1043 B): rotate the texture of the selection by an angle in degrees, with undo
void Brush_RotateTexture(int angle)
{
    int i;
    int selCount = g_SelectedFaces.GetSize();
    if (selected_brushes.next == &selected_brushes && selCount == 0)
        return;
    Undo_Start("rotate texture");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        for (i = 0; i < b->faceCount; i++)
        {
            face_t *f = &b->def->faces[i];
            f->texdef[g_qeglobals.activeTexdef].rotate = (float)(I_fround((float)angle + f->texdef[g_qeglobals.activeTexdef].rotate) % 360);
        }
        brushdef_t *d = b->def;
        BrushDef_Build(d, true, true);




        if (b->patch)
        {
#line 2124
            assert(b->patch->def == b->def->patch);
            Patch_RotateTexture((patchMesh_t *)b->patch->def, (float)angle);
        }
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    for (int i = 0; i < selCount; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
#line 2133
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        Undo_AddBrush(selFace.brush->def);
        face_t *f = &selFace.brush->def->faces[selFace.index];
        f->texdef[g_qeglobals.activeTexdef].rotate = (float)(I_fround((float)angle + f->texdef[g_qeglobals.activeTexdef].rotate) % 360);
        brushdef_t *d = selFace.brush->def;
        BrushDef_Build(d, true, true);




        Undo_TouchBrush(selFace.brush->def);
        Brush_SyncVersion(selFace.brush);
#line 2143
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
    }
    Undo_End();
    g_nUpdateBits |= 1;
}

// 0x00473810 (301 B): replace one brush's texture (b in ecx, usePrefab in eax in retail)
bool FindReplaceTexture_Brush(brush_t *b, bool usePrefab, const char *find, const char *replace, bool force)
{
    bool found;
    if (b->owner->prefab && usePrefab)
    {
        Prefab_NextLevel(b);
        found = FindReplaceTextures(find, replace, false, force, usePrefab);
        if (found)
            Map_SaveFile(currentmap, 0);
        Prefab_PrevLevel();
    }
    else
    {
        found = false;
        if (b->patch && Patch_FindReplaceTexture(b->def, find, (char *)replace, force))
            found = true;
        face_t *f = b->def->faces;
        for (int i = 0; i < b->faceCount; i++, f++)
        {
            if (force || stricmp(f->texdef[g_qeglobals.activeMaterial].radMat->name, find) == 0)
            {
                Face_SetMaterial(b->def, f, (radMat_t *)Texture_GetHandle((char *)replace));
                found = true;
            }
        }
    }
    brushdef_t *d = b->def;
    BrushDef_Build(d, true, true);




    g_nUpdateBits |= 1;
    return found;
}

// 0x00473940 (136 B): replace a texture in the selected or all active brushes
bool FindReplaceTextures(const char *find, const char *replace, bool selectedOnly, bool force, bool recurse)
{
    brush_t *list;
    if (selectedOnly)
        list = &selected_brushes;
    else
    {
        list = &active_brushes;
        Select_Deselect(true);
    }
    bool found = false;
    for (brush_t *b = list->next; b != list; b = b->next)
        if (FindReplaceTexture_Brush(b, recurse, find, replace, force))
            found = true;
    g_nUpdateBits |= 1;
    return found;
}

// 0x004739d0 (658 B): true when a prefab (or a prefab inside it) holds a brush using this material
int Prefab_UsesMaterial(brush_t *b, const char *name)
{
    CString unusedA, unusedB;
    for (brush_t *pfb = b->owner->prefab->brushes.next; pfb != &b->owner->prefab->brushes; pfb = pfb->next)
    {
        if (FilterBrush(pfb))
            continue;
        if (pfb->patch)
        {
#line 2231
            assert(pfb->patch->def == pfb->def->patch);
            if (stricmp(name, pfb->patch->def->radMat[g_qeglobals.activeMaterial]->name) == 0)
                return 1;
        }
        else if (pfb->owner->prefab)
        {
            if (Prefab_UsesMaterial(pfb, name))
                return 1;
        }
        else
        {
            for (int i = 0; i < pfb->def->faceCount; i++)
            {
                if (stricmp(name, pfb->def->faces[i].texdef[g_qeglobals.activeMaterial].radMat->name) == 0)
                    return 1;
            }
        }
    }
    return 0;
}

// 0x00473c70 (725 B): select every active brush that uses the material of the selected face (or the current texture)
void Select_ByTexture(int includePrefabs)
{
    CString unusedA, unusedB;
    const char *name;
    if (g_SelectedFaces.GetSize() == 0)
        name = g_qeglobals.d_texturewin.texdef.radMat->name;
    else
    {
        SelFace selFace = g_SelectedFaces.GetAt(0);
#line 2271
        assert(selFace.face == &selFace.brush->faces[selFace.index]);
        assert(selFace.brush->version == selFace.brush->def->version);
        name = selFace.brush->def->faces[selFace.index].texdef[g_qeglobals.activeMaterial].radMat->name;
    }
    Select_Deselect(true);
    brush_t *next;
    for (brush_t *b = active_brushes.next; b != &active_brushes; b = next)
    {
        next = b->next;
        if (b->hiddenBrush || BrushDef_IsFiltered(b->def))
            continue;
        if (b->patch)
        {
#line 2286
            assert(b->patch->def == b->def->patch);
            if (stricmp(name, b->patch->def->radMat[g_qeglobals.activeMaterial]->name) == 0)
            {
                Brush_RemoveFromList(b);
                Brush_AddToList(b, &selected_brushes);
            }
        }
        else if (b->owner->prefab && includePrefabs)
        {
            if (Prefab_UsesMaterial(b, name))
            {
                Brush_RemoveFromList(b);
                Brush_AddToList(b, &selected_brushes);
            }
        }
        else
        {
            for (int i = 0; i < b->def->faceCount; i++)
            {
                if (stricmp(name, b->def->faces[i].texdef[g_qeglobals.activeMaterial].radMat->name) == 0)
                {
                    Brush_RemoveFromList(b);
                    Brush_AddToList(b, &selected_brushes);
                    break;
                }
            }
        }
    }
}

// 0x00473f50 (649 B): select every active brush whose entity has the same class (and key value) as the first selected brush
void Select_AllOfType()
{
    CString strKey, strVal;
    brush_t *b = selected_brushes.next;
    if (b->owner == world_entity)
        return;
#line 2333
    assert(b->owner->def == b->def->owner);
    const char *classname = b->owner->def->eclass->name;
    bool hasKey = GetSelectAllCriteria(strKey, strVal) != 0;
    Sys_Printf("Selecting all %s(s)\n", classname);
    Select_Deselect(true);
    brush_t *next;
    for (b = active_brushes.next; b != &active_brushes; b = next)
    {
        next = b->next;
        if (b->hiddenBrush || BrushDef_IsFiltered(b->def))
            continue;
#line 2346
        assert(b->owner);
        assert(b->owner->def == b->def->owner);
        entity_t *ent = b->owner->def;
        if (stricmp(ent->eclass->name, classname) == 0)
        {
            if (!hasKey || stricmp(strVal, ValueForKey(ent->epairs, strKey)) == 0)
            {
                Brush_RemoveFromList(b);
                Brush_AddToList(b, &selected_brushes);
            }
        }
    }
    g_nUpdateBits = -1;
}



// 0x004741e0: select-all-of-type command, one brush picks by type, several by class
void Select_AllOfTypeCommand(int arg)
{
    if (selected_brushes.next != &selected_brushes && selected_brushes.next->next == &selected_brushes)
        Select_AllOfType();
    else
        Select_ByTexture(arg);
    g_nUpdateBits = -1;
}

// 0x00474230 (782 B): fit the texture of the selection to a number of tiles, with undo
void Brush_FitTexture(float width, float height, bool flag)
{
    int selCount = g_SelectedFaces.GetSize();
    if (selected_brushes.next == &selected_brushes && selCount == 0)
        return;
    Undo_Start("Fit texture");

    Undo_AddBrushList((brush_t *)&selected_brushes);
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        BrushDef_FitTexture(b->def, height, width);
        brushdef_t *def = b->def;
        BrushDef_Build(def, true, true);




    }
    if (selCount > 0)
    {
        for (int i = 0; i < selCount; i++)
        {
            SelFace selFace = g_SelectedFaces.GetAt(i);
#line 2400
            assert(selFace.face == &selFace.brush->faces[selFace.index]);
            assert(selFace.brush->version == selFace.brush->def->version);
            Undo_AddBrush(selFace.brush->def);

            Texture_Fit(selFace.brush->def, &selFace.brush->def->faces[selFace.index], height, width, flag);
            brushdef_t *d = selFace.brush->def;
            BrushDef_Build(d, true, true);




            Undo_TouchBrush(selFace.brush->def);
            Brush_SyncVersion(selFace.brush);
#line 2409
            assert(selFace.face == &selFace.brush->faces[selFace.index]);
            assert(selFace.brush->version == selFace.brush->def->version);
        }
    }
    Undo_TouchBrushList((brush_t *)&selected_brushes);
    Undo_End();
    g_nUpdateBits |= 1;
}

// Empty in retail (Q3: Select_AxialTexture).
extern "C" void Select_AxialTexture() {}

void BrushList_SetHidden(brush_t *list, bool hidden)
{
    for (brush_t *b = list->next; b != list; b = b->next)
        b->hiddenBrush = hidden;
}

void Select_Hide()
{
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        b->hiddenBrush = true;
    g_nUpdateBits = -1;
}

void Select_HideUnselected()
{
    for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
        b->hiddenBrush = true;
    g_nUpdateBits = -1;
}

extern "C" void Select_ShowAllHidden()
{
    brush_t *b;
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
        b->hiddenBrush = false;
    for (b = active_brushes.next; b != &active_brushes; b = b->next)
        b->hiddenBrush = false;
    g_nUpdateBits = -1;
}


void Select_Invert()
{
    brush_t *next, *prev;

    Sys_Printf("inverting selection...\n");

    next = active_brushes.next;
    prev = active_brushes.prev;
    if (selected_brushes.next != &selected_brushes)
    {
        active_brushes.next = selected_brushes.next;
        active_brushes.prev = selected_brushes.prev;
        active_brushes.next->prev = &active_brushes;
        active_brushes.prev->next = &active_brushes;
    }
    else
    {
        active_brushes.next = &active_brushes;
        active_brushes.prev = &active_brushes;
    }
    if (next != &active_brushes)
    {
        selected_brushes.next = next;
        selected_brushes.prev = prev;
        selected_brushes.next->prev = &selected_brushes;
        selected_brushes.prev->next = &selected_brushes;
    }
    else
    {
        selected_brushes.next = &selected_brushes;
        selected_brushes.prev = &selected_brushes;
    }

    brush_t *b;
    for (b = active_brushes.next; b != &active_brushes; b = b->next)
    {
        if (b->patch)
            b->patch->selected = 0;
    }
    for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        if (b->patch)
            b->patch->selected = 1;
    }
    g_nUpdateBits = -1;
    Sys_Printf("done.\n");
}











// 0x00474710 (367 B): set one component of the angles key of the selected entities
#line 2512
void Entity_SetAngles(float value, int axis)
{
    Undo_Start("set entity angles");

    for (brush_t *brush = selected_brushes.next; brush != &selected_brushes; brush = brush->next)
    {
        assert(brush->owner->def == brush->def->owner);
        entity_t *ent = brush->owner->def;
        if (ent->eclass->fixedsize)
        {
            Undo_AddEntity(ent);
            float angles[3];
            if (HasKey(ent, "angles", 0))
                sscanf(ValueForKey(ent->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
            else { angles[0] = 0; angles[1] = 0; angles[2] = 0; }
            angles[axis] = value;
            SetKeyValue(ent, "angles", va("%g %g %g", angles[0], angles[1], angles[2]));
        }
    }
    Undo_End();
}
// 0x00474880 (286 B): set the angles key of the selected entities
void Entity_SetAngles_Old(const float *angles)
{
    Undo_Start("set entity angles");

    for (brush_t *brush = selected_brushes.next; brush != &selected_brushes; brush = brush->next)
    {
        assert(brush->owner->def == brush->def->owner);
        entity_t *ent = brush->owner->def;
        if (ent->eclass->fixedsize)
        {
            Undo_AddEntity(ent);
            SetKeyValue(ent, "angles", va("%g %g %g", angles[0], angles[1], angles[2]));
        }
    }
    Undo_End();
}

// 0x004749a0 (451 B): select the first active brush whose targetname matches the target of the selected entity
void SelectNext()
{
    if (g_qeglobals.d_select_count != 1)
    {
        SendMessageA(g_qeglobals.d_hwndStatus, SB_SETTEXT, 0, (LPARAM)"Must have 1 entity selected!");
        MessageBeep(MB_ICONASTERISK);
        return;
    }
#line 2564
    assert(g_qeglobals.d_select_order[0]);
    assert(g_qeglobals.d_select_order[0]->owner);
    assert(g_qeglobals.d_select_order[0]->owner->def);
    entity_t *ent = g_qeglobals.d_select_order[0]->owner->def;
    if (!HasKey(ent, "target", 0))
        return;
    const char *value = ValueForKey(ent->epairs, "target");
    for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    {
#line 2574
        assert(b->owner);
        if (KeyValueEquals(b->owner->def, "targetname", value))
        {
            Select_Deselect(true);
            Select_Brush(b, true, true, false);
            return;
        }
    }
}

// 0x00474b70 (451 B): select the first active brush whose target matches the targetname of the selected entity
void SelectPrev()
{
    if (g_qeglobals.d_select_count != 1)
    {
        SendMessageA(g_qeglobals.d_hwndStatus, SB_SETTEXT, 0, (LPARAM)"Must have 1 entity selected!");
        MessageBeep(MB_ICONASTERISK);
        return;
    }
#line 2599
    assert(g_qeglobals.d_select_order[0]);
    assert(g_qeglobals.d_select_order[0]->owner);
    assert(g_qeglobals.d_select_order[0]->owner->def);
    entity_t *ent = g_qeglobals.d_select_order[0]->owner->def;
    if (!HasKey(ent, "targetname", 0))
        return;
    const char *value = ValueForKey(ent->epairs, "targetname");
    for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
    {
#line 2609
        assert(b->owner);
        if (KeyValueEquals(b->owner->def, "target", value))
        {
            Select_Deselect(true);
            Select_Brush(b, true, true, false);
            return;
        }
    }
}


