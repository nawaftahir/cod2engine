#include <windows.h>
#include "qe3.h"
#include "../src/universal/assertive.h"
#line 4

#line 25
void CSG_MakeHollow()
{
    brush_t *b, *next;
    for (b = selected_brushes.next; b != &selected_brushes; b = next)
    {
        next = b->next;
        entityInst_t *owner = b->owner;
        brushdef_t *def = b->def;
        assert(b->owner->def == b->def->owner);
        if (def->owner->eclass->fixedsize || b->patch || b->hiddenBrush)
            continue;
        for (int i = 0; i < def->faceCount; i++)
        {
            face_t *f = &def->faces[i];
            float grid = (float)g_qeglobals.d_gridsize;
            face_t split = *f;
            float move[3];
            move[0] = grid * f->plane.normal[0];
            move[1] = grid * f->plane.normal[1];
            move[2] = grid * f->plane.normal[2];
            for (int j = 0; j < 3; j++)
            {
                split.planepts[j][0] -= move[0];
                split.planepts[j][1] -= move[1];
                split.planepts[j][2] -= move[2];
            }
            brushdef_t *front, *back;
            Brush_SplitBrushByFace(def, &split, &front, &back);
            if (back)
            {
                Entity_UnlinkBrush(back);
                BrushDef_Free(back);
            }
            if (front)
            {
                Brush_AddToList(Brush_AddInstance(front, owner), &selected_brushes);
            }
        }
        Brush_Free(b);
    }
    g_nUpdateBits = -1;
}







// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge
#include <string.h>

#define PLANE(f) ((const plane_t *)&(f)->plane)





// Q3 Brush_MergeList: one brush from the outer faces of every brush in the list
#line 101
brush_t *Brush_MergeList(brush_t *brushList, bool onlyshape)
{
    brush_t *brush1, *brush2, *brush3;
    face_t *face1, *face2, *face3;
    int i, j, k, n;

    if (!brushList)
        return NULL;
    for (brush1 = brushList; brush1; brush1 = brush1->next)
    {
        for (i = 0, face1 = brush1->def->faces; i < brush1->def->faceCount; i++, face1++)
        {
            for (brush2 = brushList; brush2; brush2 = brush2->next)
            {
                if (brush2 == brush1)
                    continue;
                for (j = 0; j < brush2->def->faceCount; j++)
                {
                    if (Plane_Equal(PLANE(face1), PLANE(&brush2->def->faces[j]), true))
                        break;
                }
                if (j < brush2->def->faceCount)
                    break;
            }
            if (brush2)
                continue;
            for (brush2 = brush1->next; brush2; brush2 = brush2->next)
            {
                for (j = 0, face2 = brush2->def->faces; j < brush2->def->faceCount; j++, face2++)
                {
                    for (brush3 = brushList; brush3; brush3 = brush3->next)
                    {
                        if (brush3 == brush2)
                            continue;
                        for (k = 0; k < brush3->def->faceCount; k++)
                        {
                            if (Plane_Equal(PLANE(face2), PLANE(&brush3->def->faces[k]), true))
                                break;
                        }
                        if (k < brush3->def->faceCount)
                            break;
                    }
                    if (brush3)
                        continue;
                    if (Plane_Equal(PLANE(face1), PLANE(face2), false))
                    {
                        if (!onlyshape && face1->texdef[g_qeglobals.activeMaterial].radMat != face2->texdef[g_qeglobals.activeMaterial].radMat)
                            return NULL;
                    }
                    else if (Winding_PlanesConcave(face1->w, face2->w, face1->plane.normal, face2->plane.normal, (float)face1->plane.dist, (float)face2->plane.dist))
                        return NULL;
                }
            }
        }
    }
    brushdef_t *newBrushDef = (brushdef_t *)operator new(sizeof(brushdef_t));
    memset(newBrushDef, 0, sizeof(brushdef_t));
    for (brush1 = brushList; brush1; brush1 = brush1->next)
    {
        for (i = 0; i < brush1->faceCount; i++)
        {
            face1 = &brush1->def->faces[i];
            for (brush2 = brushList; brush2; brush2 = brush2->next)
            {
                if (brush2 == brush1)
                    continue;
                for (j = 0; j < brush2->def->faceCount; j++)
                {
                    if (Plane_Equal(PLANE(face1), PLANE(&brush2->def->faces[j]), true))
                        break;
                }
                if (j < brush2->def->faceCount)
                    break;
            }
            if (brush2)
                continue;
            for (n = 0; n < newBrushDef->faceCount; n++)
            {
                face3 = &newBrushDef->faces[n];
                if (Plane_Equal(PLANE(face1), PLANE(face3), false) || Plane_Equal(PLANE(face1), PLANE(face3), true))
                    break;
            }
            if (n >= newBrushDef->faceCount)
                Face_Alloc(newBrushDef, face1);
        }
    }
    Entity_LinkBrush(brushList->owner->def, newBrushDef);
    assert(newBrushDef->owner == brushList->owner->def);
    brush_t *newbrush = Brush_AddInstance(newBrushDef, brushList->owner);
    Brush_BuildWindings(newBrushDef, false);
    return newbrush;
}

// padding for deferred CSG_MakeHollow, Brush_MergeList, CSG_Merge





// Q3 CSG_Merge
#line 204
void CSG_Merge()
{
    brush_t *b, *next, *newlist, *newbrush;
    entity_t *owner;

    Sys_Printf("Merging...\n");
    if (selected_brushes.next == &selected_brushes)
    {
        Sys_Printf("No brushes selected.\n");
        return;
    }
    if (selected_brushes.next->next == &selected_brushes)
    {
        Sys_Printf("At least two brushes have to be selected.\n");
        return;
    }
    assert(selected_brushes.next->owner->def == selected_brushes.next->def->owner);
    owner = selected_brushes.next->owner->def;
    for (b = selected_brushes.next; b != &selected_brushes; b = next)
    {
        next = b->next;


        assert(b->owner->def == b->def->owner);
        if (b->owner->def->eclass->fixedsize)
        {
            Sys_Printf("Cannot add fixed size entities.\n");
            return;
        }
        if (b->patch)
        {
            Sys_Printf("Cannot add patches.\n");
            return;
        }
        if (b->owner->def != owner)
        {
            Sys_Printf("Cannot add brushes from different entities.\n");
            return;
        }
    }
    newlist = NULL;
    for (b = selected_brushes.next; b != &selected_brushes; b = next)
    {
        next = b->next;
        Brush_RemoveFromList(b);
        b->next = newlist;
        b->prev = NULL;
        newlist = b;
    }
    newbrush = Brush_MergeList(newlist, true);
    if (!newbrush)
    {
        for (b = newlist; b; b = next)
        {
            next = b->next;
            b->next = NULL;
            b->prev = NULL;
            Brush_AddToList(b, &selected_brushes);
        }
        Sys_Printf("Cannot add a set of brushes with a concave hull.\n");
        return;
    }
    for (b = newlist; b; b = next)
    {
        next = b->next;
        b->next = NULL;
        b->prev = NULL;
        Brush_Free(b);
    }
    Brush_AddToList(newbrush, &selected_brushes);
    Sys_Printf("done.\n");
    g_nUpdateBits = -1;
}





















void Brush_GetFaceFlags(brushdef_t *def, int *outAnySurface, int *outAllSurface, int *outAnyCompile, int *outAllCompile)
{
    assert(def);
    assert(!def->patch);
    int anySurface = 0;
    int allSurface = -1;
    int anyCompile = 0;
    int allCompile = -1;

    for (int faceIndex = 0; faceIndex < def->faceCount; faceIndex++)
    {
        assert(def->faces[faceIndex].texdef[g_qeglobals.activeMaterial].radMat);
        radMat_t *radMat = def->faces[faceIndex].texdef[g_qeglobals.activeMaterial].radMat;
        anySurface |= radMat->flags;
        allSurface &= radMat->flags;
        anyCompile |= radMat->contents;
        allCompile &= radMat->contents;
    }
    if (outAnySurface)
        *outAnySurface = anySurface;
    if (outAllSurface)
        *outAllSurface = allSurface;
    if (outAnyCompile)
        *outAnyCompile = anyCompile;
    if (outAllCompile)
        *outAllCompile = allCompile;
}
// padding for spacing
// padding for spacing
// padding for spacing
// padding for spacing
// padding for spacing
// padding for spacing
bool Brush_IsFixedOrPatch(brushdef_t *def)
{
    assert(def);
    assert(def->owner);
    assert(def->owner->eclass);
    if (def->owner->eclass->fixedsize)
        return true;
    return def->patch ? true : false;
}

char Brush_FaceFlags_Check80(brushdef_t *def)
{
    int allCompile;
    Brush_GetFaceFlags(def, NULL, NULL, NULL, &allCompile);
    char c = allCompile & 0x80;
    return !c;
}

bool Brush_IsFiltered(brushdef_t *def)
{
    int anySurface, allSurface, allCompile;
    Brush_GetFaceFlags(def, &anySurface, &allSurface, NULL, &allCompile);
    if (!(anySurface & 0x20000000))
    {
        if (allSurface & 1)
            return true;
    }
    return false;
}

#include <stdlib.h>
#include <string.h>

bool CSG_SkipBrush(brushdef_t *skip, brushdef_t *b)
{
    if (b == skip)
        return true;
    if (Brush_IsFixedOrPatch(b))
        return true;
    if (Brush_IsFiltered(b))
        return false;
    return true;
}

bool CSG_FaceVisible(winding_t *w, const plane_t *plane, brushdef_t *skip, brush_t *b, int faceIndex)
{
    if (!w)
        return false;
    for (; b != &selected_brushes; b = b->next)
    {
        brushdef_t *def = b->def;
        if (def == skip || Brush_IsFixedOrPatch(def))
            continue;
        int anySurface, allSurface, allCompile;
        Brush_GetFaceFlags(def, &anySurface, &allSurface, NULL, &allCompile);
        if (!(anySurface & 0x20000000) && (allSurface & 1))
            break;
    }
    if (b == &selected_brushes)
    {
        delete w;
        return true;
    }
    for (;;)
    {
#line 407
        assert(faceIndex >= 0 && faceIndex < b->faceCount);
        const face_t *f = &b->def->faces[faceIndex];
        winding_t *front, *back;
        const float *normal = f->plane.normal;
        int side = Winding_Clip(w, normal, f->plane.dist, 0.01f, &front, &back);
        delete w;
        w = back;
        if (CSG_FaceVisible(front, plane, skip, b->next, 0))
        {
            if (w)
                delete w;
            return true;
        }
        if (side == 2 && plane->normal[0] * normal[0] + normal[1] * plane->normal[1] + normal[2] * plane->normal[2] > 0.0f)
            return CSG_FaceVisible(w, plane, skip, b->next, 0);
        faceIndex++;
        if (!w)
            return false;
        if (faceIndex == b->faceCount)
        {
            delete w;
            return false;
        }
    }
}

bool CSG_IsFaceHidden(brushdef_t *b, face_t *face)
{
    if (!face->w)
        return true;
    winding_t *w = Winding_Clone(face->w);
    return !CSG_FaceVisible(w, &face->plane, b, selected_brushes.next, 0);
}

bool Brush_AutoCaulkFace(brushdef_t *b, face_t *face)
{
    if (!CSG_IsFaceHidden(b, face))
        return false;
    Face_SetMaterial(b, face, (radMat_t *)Texture_GetHandle("caulk"));
    return true;
}



void Select_AutoCaulk()
{
    int count = 0;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
    {
        brushdef_t *def = b->def;
        if (Brush_IsFixedOrPatch(def))
            continue;
        if (!Brush_FaceFlags_Check80(def))
            continue;
        for (int faceIndex = 0; faceIndex < def->faceCount; faceIndex++)
        {
            face_t *face = &def->faces[faceIndex];
#line 475
            assert(face->texdef[g_qeglobals.activeMaterial].radMat);
            radMat_t *radMat = face->texdef[g_qeglobals.activeMaterial].radMat;
            if (radMat->contents & 0x80)
                continue;
            if (!stricmp(radMat->name, "caulk"))
                continue;
            if (Brush_AutoCaulkFace(def, face))
                count++;
        }
    }
    if (!count)
        Sys_Printf("no faces caulked\n");
    else if (count == 1)
        Sys_Printf("1 face caulked\n");
    else
        Sys_Printf("%i faces caulked\n", count);
    g_nUpdateBits |= 1;
}
