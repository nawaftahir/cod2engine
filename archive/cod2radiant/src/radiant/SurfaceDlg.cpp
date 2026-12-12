#include "stdafx.h"
#include "SurfaceDlg.h"
#include "PrefsDlg.h"
#include <afxtempl.h>
#include "../src/universal/assertive.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>




surfDlgGlob_t surfDlgGlob;
typedef char QeGlobalsTexdef[(sizeof(texdef_t) == 0x1c) ? 1 : -1];







CSurfaceDlg g_dlgSurface;

// Retail 0x0043c880
CSurfaceDlg::CSurfaceDlg(CWnd *pParent) : CDialog(0x74, pParent)
{
	m_f314 = 1.0f;
	m_f318 = 1.0f;
	m_f30c = 1.0f;
	m_f310 = 1.0f;
}
// Retail 0x0043c9d0
void CSurfaceDlg::DoDataExchange(CDataExchange *pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, 1251, m_spinVShift);
	DDX_Control(pDX, 1254, m_spinVScale);
	DDX_Control(pDX, 1259, m_spinRotate);
	DDX_Control(pDX, 1248, m_spinHShift);
	DDX_Control(pDX, 1257, m_spinHScale);
	DDX_Control(pDX, 1453, m_spinId1453);
	DDX_Control(pDX, 1455, m_spinId1455);
	DDX_Control(pDX, 1260, m_spinId1260);
	DDX_Text(pDX, 1089, m_f30c);
	DDX_Text(pDX, 1142, m_f310);
	DDV_MinMaxFloat(pDX, m_f318, 1.0f, 32.0f);
	DDV_MinMaxFloat(pDX, m_f314, 1.0f, 32.0f);
	DDV_MinMaxFloat(pDX, m_f30c, -1000.0f, 1000.0f);
	DDV_MinMaxFloat(pDX, m_f310, -1000.0f, 1000.0f);
}

// Message map entries are not reconstructed yet; the retail map is at 0x548690.
// Partial: handlers whose callees are unwritten are left out; retail order otherwise.
BEGIN_MESSAGE_MAP(CSurfaceDlg, CDialog)
	ON_WM_HSCROLL()
	ON_WM_KEYDOWN()
	ON_WM_VSCROLL()
	ON_WM_CLOSE()
	ON_WM_DESTROY()
	ON_BN_CLICKED(1198, OnBtnCancel)
	ON_BN_CLICKED(1237, OnButton4D5)
	ON_WM_CTLCOLOR()
	ON_WM_CREATE()
	ON_NOTIFY(UDN_DELTAPOS, 1248, OnDeltaPosSpin)
	ON_BN_CLICKED(1282, OnCap)
	ON_BN_CLICKED(1284, OnNaturalize)
	ON_BN_CLICKED(1283, OnSet)
	ON_BN_CLICKED(1286, OnFit)
	ON_BN_CLICKED(1287, OnLightmap)
	ON_NOTIFY(UDN_DELTAPOS, 1257, OnDeltaPosSpin)
	ON_NOTIFY(UDN_DELTAPOS, 1259, OnDeltaPosSpin)
	ON_NOTIFY(UDN_DELTAPOS, 1254, OnDeltaPosSpin)
	ON_NOTIFY(UDN_DELTAPOS, 1251, OnDeltaPosSpin)
	ON_NOTIFY(UDN_DELTAPOS, 1260, OnDeltaPosSpin)
	ON_EN_CHANGE(1211, OnTexdefEdited)
	ON_EN_CHANGE(1213, OnTexdefEdited)
	ON_EN_CHANGE(1195, OnTexdefEdited)
	ON_EN_CHANGE(1196, OnTexdefEdited)
	ON_EN_CHANGE(1217, OnTexdefEdited)
	ON_EN_CHANGE(1035, OnSampleEdited)
	ON_BN_CLICKED(1489, OnDone)
END_MESSAGE_MAP()

// Retail 0x0043cb00: set a control's text only when it changed.
void SetWindowTextIfChanged(HWND hwnd, const char *text)
{
    char buf[1024];
    GetWindowText(hwnd, buf, 1024);
    if (strcmp(text, buf))
        SetWindowText(hwnd, text);
}

// Retail 0x0043cb80: uniform texture scale of one face, 0 when it is not square-scaled.
float Face_GetSampleScale(face_t *f)
{
#line 130
    assert( f );
    texdef_t *td = &f->texdef[1];
    if ((float)td->radMat->size[1] * td->scale[0] != (float)td->radMat->size[0] * td->scale[1])
        return 0.0f;
#line 136
    assert( td->radMat->size[0] );
    return td->scale[0] / (float)td->radMat->size[0];
}

// Retail 0x0043cc70: the scale shared by every face of a brush, 0 when they differ.
float SurfaceDlg_GetMaterialSize_Patch(brushdef_t *b)
{
#line 146
    assert( b );
    if (b->patch)
    {
        if (!b->patch->flag_382f)
            return 0.0f;
        return b->patch->value_3834;
    }
    float v = Face_GetSampleScale(&b->faces[0]);
    if (v == 0.0f)
        return 0.0f;
    for (int i = 1; i < b->faceCount; i++)
    {
        if (Face_GetSampleScale(&b->faces[i]) != v)
            return 0.0f;
    }
    return v;
}

// Retail 0x0043cd60: the scale shared by every selected brush.
float GetBrushSampleSize()
{
    if (selected_brushes.next == &selected_brushes)
        return 0.0f;
    float v = SurfaceDlg_GetMaterialSize_Patch(selected_brushes.next->def);
    if (v == 0.0f)
        return 0.0f;
    for (brush_t *b = selected_brushes.next->next; b != &selected_brushes; b = b->next)
    {
        if (SurfaceDlg_GetMaterialSize_Patch(b->def) != v)
            return 0.0f;
    }
    return v;
}

// Retail 0x0043cdf0: scale of one selected face.
float SelFace_GetSampleScale(SelFace *sf)
{
    brush_t *b = sf->brush;
    if (b->patch)
        return SurfaceDlg_GetMaterialSize_Patch(b->def);
    return Face_GetSampleScale(&b->def->faces[sf->index]);
}

// Retail 0x0043ce20: the scale shared by every selected face.
float GetBrushfaceSampleSize()
{
    int count = g_SelectedFaces.GetSize();
    SelFace first = g_SelectedFaces.GetAt(0);
    float v = SelFace_GetSampleScale(&first);
    if (v == 0.0f)
        return 0.0f;
    for (int i = 1; i < count; i++)
    {
        SelFace sf = g_SelectedFaces.GetAt(i);
        if (v != SelFace_GetSampleScale(&sf))
            return 0.0f;
    }
    return v;
}


// Retail 0x0043cf20 (89 B): out of line in retail; 11 call sites in 0x43cf80/0x43d400/0x43d630 (e.g. 0x43d1bc, 0x43d51a, 0x43d89f)
void CSurfaceDlg::SI_SetDlgFloat(char *buf, float f)
{
    if (fabs(f) < 0.0001f)
        sprintf(buf, "%.6f", f);
    else
        sprintf(buf, "%.6g", f);
}



// Retail 0x0043cf80: fill the controls from the selection's texdef (Q3 CSurfaceDlg::SetTexMods).
void CSurfaceDlg::SetTexMods()
{
    char buf[128];
    texdef_t *td;

    if (!surfDlgGlob.hwnd)
        return;
    if (OnlyPatchesSelected())
    {
        if (QE_SingleBrush(false))
            surfDlgGlob.patchTexdef.radMat = (radMat_t *)Texture_GetHandle((char *)Patch_GetTextureName());
        else
            surfDlgGlob.patchTexdef.radMat = g_qeglobals.d_texturewin.texdef.radMat;
        td = &surfDlgGlob.patchTexdef;
        m_bPatchTexdef = 1;
        surfDlgGlob.sampleSize = GetBrushSampleSize();
    }
    else
    {
        if (surfDlgGlob.bFace && g_SelectedFaces.GetSize() > 0)
        {
            SelFace selFace = g_SelectedFaces.GetAt(0);
#line 263
            assert( selFace.face == &selFace.brush->faces[selFace.index] );
            assert( selFace.brush->version == selFace.brush->def->version );
            td = &selFace.brush->def->faces[selFace.index].texdef[g_qeglobals.activeTexdef];
            surfDlgGlob.sampleSize = GetBrushfaceSampleSize();
        }
        else
        {
            td = &g_qeglobals.d_texturewin.texdef;
            surfDlgGlob.sampleSize = GetBrushSampleSize();
        }
        m_bPatchTexdef = 0;
    }
    ::SendMessage(m_hWnd, WM_SETREDRAW, FALSE, 0);
    SetWindowTextIfChanged(GetDlgItem(0x4dd)->GetSafeHwnd(), td->radMat->name);
    SI_SetDlgFloat(buf, td->shift[0]);
    SetWindowTextIfChanged(GetDlgItem(0x4ab)->GetSafeHwnd(), buf);
    SI_SetDlgFloat(buf, td->shift[1]);
    SetWindowTextIfChanged(GetDlgItem(0x4ac)->GetSafeHwnd(), buf);
    SI_SetDlgFloat(buf, m_bPatchTexdef ? td->scale[0] : td->scale[0] / (float)td->radMat->size[0]);
    SetWindowTextIfChanged(GetDlgItem(0x4bb)->GetSafeHwnd(), buf);
    SI_SetDlgFloat(buf, td->scale[0]);
    SetWindowTextIfChanged(GetDlgItem(0x618)->GetSafeHwnd(), buf);
    SI_SetDlgFloat(buf, m_bPatchTexdef ? td->scale[1] : td->scale[1] / (float)td->radMat->size[1]);
    SetWindowTextIfChanged(GetDlgItem(0x4bd)->GetSafeHwnd(), buf);
    SI_SetDlgFloat(buf, td->scale[1]);
    SetWindowTextIfChanged(GetDlgItem(0x61a)->GetSafeHwnd(), buf);
    SI_SetDlgFloat(buf, td->rotate);
    SetWindowTextIfChanged(GetDlgItem(0x4c1)->GetSafeHwnd(), buf);
    if (surfDlgGlob.sampleSize != 0.0f)
        sprintf(buf, "%.6g", surfDlgGlob.sampleSize);
    else
        buf[0] = 0;
    SetWindowTextIfChanged(GetDlgItem(0x40b)->GetSafeHwnd(), buf);
    ::SendMessage(m_hWnd, WM_SETREDRAW, TRUE, 0);
    InvalidateRect(NULL, TRUE);
}

// Retail 0x0043d400 (557 B): read the patch texdef fields back from the controls.
void CSurfaceDlg::ReadPatchTexdef()
{
    char buf[128];
    ::GetWindowText(GetDlgItem(0x4ab)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.patchTexdef.shift[0] = (float)atof(buf);
    ::GetWindowText(GetDlgItem(0x4ac)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.patchTexdef.shift[1] = (float)atof(buf);
    ::GetWindowText(GetDlgItem(0x4bb)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.patchTexdef.scale[0] = (float)atof(buf);
    if (!m_bPatchTexdef)
        surfDlgGlob.patchTexdef.scale[0] = (float)surfDlgGlob.patchTexdef.radMat->size[0] * surfDlgGlob.patchTexdef.scale[0];
    SI_SetDlgFloat(buf, surfDlgGlob.patchTexdef.scale[0]);
    SetWindowTextIfChanged(GetDlgItem(0x618)->GetSafeHwnd(), buf);
    ::GetWindowText(GetDlgItem(0x4bd)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.patchTexdef.scale[1] = (float)atof(buf);
    if (!m_bPatchTexdef)
        surfDlgGlob.patchTexdef.scale[1] = (float)surfDlgGlob.patchTexdef.radMat->size[1] * surfDlgGlob.patchTexdef.scale[1];
    SI_SetDlgFloat(buf, surfDlgGlob.patchTexdef.scale[1]);
    SetWindowTextIfChanged(GetDlgItem(0x61a)->GetSafeHwnd(), buf);
    ::GetWindowText(GetDlgItem(0x4c1)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.patchTexdef.rotate = (float)atof(buf);
    ::GetWindowText(GetDlgItem(0x40b)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.sampleSize = (float)atof(buf);
}

// Retail 0x0043d630: apply the control values to the selected texdef (Q3 CSurfaceDlg::GetTexMods).
texdef_t *CSurfaceDlg::GetTexMods()
{
    char buf[128];
    texdef_t *td;

    if (OnlyPatchesSelected())
    {
        td = &surfDlgGlob.patchTexdef;
        m_bPatchTexdef = 1;
    }
    else
    {
        if (surfDlgGlob.bFace && g_SelectedFaces.GetSize() > 0)
        {
            SelFace selFace = g_SelectedFaces.GetAt(0);
#line 367
            assert( selFace.face == &selFace.brush->faces[selFace.index] );
            assert( selFace.brush->version == selFace.brush->def->version );
            td = &selFace.brush->def->faces[selFace.index].texdef[g_qeglobals.activeTexdef];
        }
        else
            td = &g_qeglobals.d_texturewin.texdef;
        m_bPatchTexdef = 0;
    }
    ::GetWindowText(GetDlgItem(0x4dd)->GetSafeHwnd(), buf, 127);
    if (buf[0] <= ' ')
    {
        td->radMat = (radMat_t *)Texture_GetHandle("$default");
        SetWindowTextIfChanged(GetDlgItem(0x4dd)->GetSafeHwnd(), td->radMat->name);
    }
    else
        td->radMat = (radMat_t *)Texture_GetHandle(buf);
    ::GetWindowText(GetDlgItem(0x4ab)->GetSafeHwnd(), buf, 127);
    td->shift[0] = (float)atof(buf);
    ::GetWindowText(GetDlgItem(0x4ac)->GetSafeHwnd(), buf, 127);
    td->shift[1] = (float)atof(buf);
    ::GetWindowText(GetDlgItem(0x4bb)->GetSafeHwnd(), buf, 127);
    td->scale[0] = (float)atof(buf);
    if (!m_bPatchTexdef)
        td->scale[0] = (float)td->radMat->size[0] * td->scale[0];
    SI_SetDlgFloat(buf, td->scale[0]);
    SetWindowTextIfChanged(GetDlgItem(0x618)->GetSafeHwnd(), buf);
    ::GetWindowText(GetDlgItem(0x4bd)->GetSafeHwnd(), buf, 127);
    td->scale[1] = (float)atof(buf);
    if (!m_bPatchTexdef)
        td->scale[1] = (float)td->radMat->size[1] * td->scale[1];
    SI_SetDlgFloat(buf, td->scale[1]);
    SetWindowTextIfChanged(GetDlgItem(0x61a)->GetSafeHwnd(), buf);
    ::GetWindowText(GetDlgItem(0x4c1)->GetSafeHwnd(), buf, 127);
    td->rotate = (float)atof(buf);
    ::GetWindowText(GetDlgItem(0x40b)->GetSafeHwnd(), buf, 127);
    surfDlgGlob.sampleSize = (float)atof(buf);
    surfDlgGlob.pending = true;
    return td;
}



// Retail 0x0043da00: spin control arrows (Q3Radiant UpdateSpinners(bUp, nID) shape).
void CSurfaceDlg::SI_UpdateSpinners(int nID, bool bUp)
{
	texdef_t *pdef;
	float f;
	if (m_bPatchTexdef)
	{
		texdef_t td;
		td.rotate = 0;
		td.scale[1] = 0;
		td.scale[0] = 0;
		td.shift[1] = 0;
		td.shift[0] = 0;
		ReadPatchTexdef();
		if (nID == 1259)
		{
			if (bUp)
			{
				td.rotate = surfDlgGlob.patchTexdef.rotate;
			}
			else
			{
				td.rotate = -surfDlgGlob.patchTexdef.rotate;
			}
		}
		else if (nID == 1257)
		{
			if (bUp)
			{
				td.scale[0] = 1.0f - surfDlgGlob.patchTexdef.scale[0];
			}
			else
			{
				td.scale[0] = surfDlgGlob.patchTexdef.scale[0] + 1.0f;
			}
		}
		else if (nID == 1254)
		{
			if (bUp)
			{
				td.scale[1] = 1.0f - surfDlgGlob.patchTexdef.scale[1];
			}
			else
			{
				td.scale[1] = surfDlgGlob.patchTexdef.scale[1] + 1.0f;
			}
		}
		else if (nID == 1248)
		{
			if (bUp)
			{
				td.shift[0] = surfDlgGlob.patchTexdef.shift[0];
			}
			else
			{
				td.shift[0] = -surfDlgGlob.patchTexdef.shift[0];
			}
		}
		else if (nID == 1251)
		{
			if (bUp)
			{
				td.shift[1] = surfDlgGlob.patchTexdef.shift[1];
			}
			else
			{
				td.shift[1] = -surfDlgGlob.patchTexdef.shift[1];
			}
		}
		else if (nID == 1260 && surfDlgGlob.sampleSize != 0.0f)
		{
			if (bUp)
			{
				f = surfDlgGlob.sampleSize + 4.0f;
				surfDlgGlob.sampleSize = 4.0f > f ? 4.0f : f;
			}
			else
			{
				f = surfDlgGlob.sampleSize - 4.0f;
				surfDlgGlob.sampleSize = 4.0f > f ? 4.0f : f;
			}
			Brush_SetSampleSize((int)surfDlgGlob.sampleSize);
			SetTexMods();
			m_bSampleEdited = false;
			return;
		}
		pdef = &g_qeglobals.d_texturewin.texdef;
		Patch_SetTextureInfo(&td);
	}
	else
	{
		pdef = GetTexMods();
		if (nID == 1259)
		{
			if (bUp)
				pdef->rotate += 45.0f;
			else
				pdef->rotate -= 45.0f;
			if (pdef->rotate < 0.0f)
				pdef->rotate += 360.0f;
			if (pdef->rotate >= 360.0f)
				pdef->rotate -= 360.0f;
		}
		else if (nID == 1257)
		{
			if (bUp)
				pdef->scale[0] += 8.0f;
			else
				pdef->scale[0] -= 8.0f;
		}
		else if (nID == 1254)
		{
			if (bUp)
				pdef->scale[1] += 8.0f;
			else
				pdef->scale[1] -= 8.0f;
		}
		else if (nID == 1248)
		{
			if (bUp)
				pdef->shift[0] += 1.0f;
			else
				pdef->shift[0] -= 1.0f;
		}
		else if (nID == 1251)
		{
			if (bUp)
				pdef->shift[1] += 1.0f;
			else
				pdef->shift[1] -= 1.0f;
		}
		else if (nID == 1260 && surfDlgGlob.sampleSize != 0.0f)
		{
			if (bUp)
			{
				f = surfDlgGlob.sampleSize + 4.0f;
				surfDlgGlob.sampleSize = 4.0f > f ? 4.0f : f;
			}
			else
			{
				f = surfDlgGlob.sampleSize - 4.0f;
				surfDlgGlob.sampleSize = 4.0f > f ? 4.0f : f;
			}
			Brush_SetSampleSize((int)surfDlgGlob.sampleSize);
			SetTexMods();
			m_bSampleEdited = false;
			surfDlgGlob.pending = true;
			return;
		}
	}
	SetTexMods();
	surfDlgGlob.pending = true;
	Brush_SetTexture(pdef, 0);
	m_bTexdefEdited = false;
}

// Retail 0x0043ddf0: spin arrows of the scroll-bar controls (Q3Radiant UpdateSpinners shape).
void CSurfaceDlg::UpdateSpinners(UINT nSBCode, CScrollBar *pScrollBar)
{
	texdef_t *td = GetTexMods();
	if (nSBCode != SB_LINEUP && nSBCode != SB_LINEDOWN)
		return;
	if (pScrollBar->GetSafeHwnd() == ::GetDlgItem(GetSafeHwnd(), 1221))
	{
		if (nSBCode == SB_LINEUP)
			td->rotate += 45.0f;
		else
			td->rotate -= 45.0f;
		if (td->rotate < 0.0f)
			td->rotate += 360.0f;
		if (td->rotate >= 360.0f)
			td->rotate -= 360.0f;
	}
	else if (pScrollBar->GetSafeHwnd() == ::GetDlgItem(GetSafeHwnd(), 1212))
	{
		if (nSBCode == SB_LINEDOWN)
			td->scale[0] -= 0.1;
		else
			td->scale[0] += 0.1;
	}
	else if (pScrollBar->GetSafeHwnd() == ::GetDlgItem(GetSafeHwnd(), 1215))
	{
		if (nSBCode == SB_LINEUP)
			td->scale[1] += 0.1;
		else
			td->scale[1] -= 0.1;
	}
	else if (pScrollBar->GetSafeHwnd() == ::GetDlgItem(GetSafeHwnd(), 1206))
	{
		if (nSBCode == SB_LINEDOWN)
			td->shift[0] -= 8.0f;
		else
			td->shift[0] += 8.0f;
	}
	else if (pScrollBar->GetSafeHwnd() == ::GetDlgItem(GetSafeHwnd(), 1210))
	{
		if (nSBCode == SB_LINEUP)
			td->shift[1] += 8.0f;
		else
			td->shift[1] -= 8.0f;
	}
	SetTexMods();
	surfDlgGlob.pending = true;
	Brush_SetTexture(td, 0);
	m_bTexdefEdited = false;
}

// 0x0043dff0 (509 B)
void SurfaceInspector_SetTexMods()
{
#line 620
    assert( surfDlgGlob.hwnd );
    surfDlgGlob.texdef = g_qeglobals.d_texturewin.texdef;
    surfDlgGlob.pending = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        BrushDef_SaveTexdefs(b->def);
    int count = g_SelectedFaces.GetCount();
    for (int i = 0; i < count; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
#line 632
        assert( selFace.face == &selFace.brush->faces[selFace.index] );
#line 633
        assert( selFace.brush->version == selFace.brush->def->version );
        Face_SaveTexdef(&selFace.brush->def->faces[selFace.index]);
    }
}


// Retail 0x0043e1f0: undo, restore the texdefs saved by 0x43dff0.
void SurfaceDlg_RestoreTexdefs()
{
#line 645
    assert( surfDlgGlob.hwnd );
    g_qeglobals.d_texturewin.texdef = surfDlgGlob.texdef;
    if (!surfDlgGlob.pending)
        return;
    surfDlgGlob.pending = false;
    for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
        Brush_RestoreTexdefs(b->def);
    int count = g_SelectedFaces.GetSize();
    for (int i = 0; i < count; i++)
    {
        SelFace selFace = g_SelectedFaces.GetAt(i);
#line 659
        assert( selFace.face == &selFace.brush->faces[selFace.index] );
#line 660
        assert( selFace.brush->version == selFace.brush->def->version );
        Face_RestoreTexdef(&selFace.brush->def->faces[selFace.index], selFace.brush->def);
    }
}


class CMainFrame;

// Retail 0x0043e400: refresh the inspector and the texture bar (Q3Radiant UpdateSurfaceDialog shape).
void Surf_UpdateInspector()
{
    if (surfDlgGlob.hwnd)
    {
        SurfaceInspector_SetTexMods();
        g_dlgSurface.SetTexMods();
    }
    CTextureBar *bar = &g_pParentWnd->m_wndTextureBar;
    if (bar->GetSafeHwnd())
        bar->GetSurfaceAttributes();
}

// Retail 0x0043e440 (247 B): open the surface inspector, creating it on first use.
extern "C" void Surf_OpenInspector()
{
    surfDlgGlob.bFace = g_PrefsDlg.m_bFace != 0;
    surfDlgGlob.bNewApply = g_PrefsDlg.m_bNewApplyHandling != 0;
    if (surfDlgGlob.hwnd == NULL && g_dlgSurface.GetSafeHwnd() == NULL)
    {
        surfDlgGlob.patchTexdef.scale[0] = 0.05f;
        surfDlgGlob.patchTexdef.scale[1] = 0.05f;
        surfDlgGlob.patchTexdef.shift[0] = 0.05f;
        surfDlgGlob.patchTexdef.shift[1] = 0.05f;
        surfDlgGlob.patchTexdef.rotate = (float)g_PrefsDlg.m_nRotation;
        g_dlgSurface.Create(0x74, NULL);
        CRect rct;
        long lSize = sizeof(rct);
        if (LoadRegistryInfo("Radiant::SurfaceWindow", &rct, &lSize))
            g_dlgSurface.SetWindowPos(NULL, rct.left, rct.top, 0, 0, SWP_NOSIZE | SWP_SHOWWINDOW);
        g_nUpdateBits = -1;
    }
    else
    {
        surfDlgGlob.hwnd = g_dlgSurface.GetSafeHwnd();
        g_dlgSurface.SetTexMods();
        g_dlgSurface.ShowWindow(SW_SHOW);
    }
    SurfaceInspector_SetTexMods();
}


// Retail 0x0043e540: close the inspector (Q3Radiant ByeByeSurfaceDialog shape).
bool ByeByeSurfaceDialog()
{
    if (surfDlgGlob.hwnd)
    {
        PostMessage(surfDlgGlob.hwnd, WM_COMMAND, IDCANCEL, 0);
        return true;
    }
    return false;
}

// Retail 0x0043e560 (473 B)
BOOL CSurfaceDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    surfDlgGlob.hwnd = GetSafeHwnd();
    SetTexMods();
    m_spinHScale.SetRange(0, 1000);
    m_spinVScale.SetRange(0, 1000);
    m_spinHShift.SetRange(0, 1000);
    m_spinVShift.SetRange(0, 1000);
    m_spinRotate.SetRange(0, 1000);
    m_spinId1453.SetRange(-1000, 1000);
    m_spinId1455.SetRange(-1000, 1000);
    m_spinId1260.SetRange(0, 1024);
    CheckDlgButton(0x5c5, 0);
    CheckDlgButton(0x5c6, 0);
    CheckDlgButton(0x5c7, 0);
    if (!g_qeglobals.d_surfFitWidth)
        g_qeglobals.d_surfFitWidth = 1;
    if (!g_qeglobals.d_surfFitHeight)
        g_qeglobals.d_surfFitHeight = 1;
    char sz[32];
    itoa(g_qeglobals.d_surfFitWidth, sz, 32);
    GetDlgItem(0x441)->SetWindowText(sz);
    itoa(g_qeglobals.d_surfFitHeight, sz, 32);
    GetDlgItem(0x476)->SetWindowText(sz);
    if (!g_qeglobals.d_surfFitMode)
        g_qeglobals.d_surfFitMode = 0x5c5;
    int selected = g_qeglobals.d_surfFitMode;
    if (selected == 0x5c5)
        CheckDlgButton(selected, TRUE);
    else if (selected == 0x5c6)
        CheckDlgButton(selected, TRUE);
    else if (selected == 0x5c7)
        CheckDlgButton(selected, TRUE);
    m_bTexdefEdited = false;
    m_bSampleEdited = false;
    return TRUE;
}

void CSurfaceDlg::OnHScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	CDialog::OnHScroll(nSBCode, nPos, pScrollBar);
	UpdateSpinners(nSBCode, pScrollBar);
	g_nUpdateBits |= 1;
}

void CSurfaceDlg::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
	CDialog::OnKeyDown(nChar, nRepCnt, nFlags);
}

void CSurfaceDlg::OnVScroll(UINT nSBCode, UINT nPos, CScrollBar *pScrollBar)
{
	CDialog::OnVScroll(nSBCode, nPos, pScrollBar);
	UpdateSpinners(nSBCode, pScrollBar);
	g_nUpdateBits |= 1;
}


// Retail 0x0043e7d0: apply pending edits.
void CSurfaceDlg::OnOK()
{
	if (m_bTexdefEdited || m_bSampleEdited)
	{
		texdef_t *tex = GetTexMods();
		if (m_bTexdefEdited)
		{
			Brush_SetTextureMapping(tex);
			m_bTexdefEdited = false;
		}
		if (m_bSampleEdited)
		{
			if (surfDlgGlob.sampleSize != 0.0f)
				Brush_SetSampleSize((int)surfDlgGlob.sampleSize);
			m_bSampleEdited = false;
		}
		SetTexMods();
	}
}

void CSurfaceDlg::OnDone()
{
	CSurfaceDlg::OnOK();
	CDialog::OnOK();
	surfDlgGlob.hwnd = NULL;
}

void CSurfaceDlg::OnClose()
{
	surfDlgGlob.hwnd = NULL;
	CDialog::OnClose();
}

void CSurfaceDlg::OnCancel()
{
	CSurfaceDlg::OnOK();
	CDialog::OnOK();
	surfDlgGlob.hwnd = NULL;
}




void CSurfaceDlg::OnDestroy()
{
	if (GetSafeHwnd())
	{
		CRect rct;
		GetWindowRect(rct);
		SaveRegistryInfo("Radiant::SurfaceWindow", &rct, sizeof(rct));
	}
	CDialog::OnDestroy();
	surfDlgGlob.hwnd = NULL;
	g_nUpdateBits = -1;
}


void CSurfaceDlg::OnBtnCancel()
{
	SurfaceDlg_RestoreTexdefs();
	surfDlgGlob.hwnd = NULL;
	DestroyWindow();
}

// Empty in retail.
void CSurfaceDlg::OnButton4D5() {}

HBRUSH CSurfaceDlg::OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor)
{
	return CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
}

int CSurfaceDlg::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDialog::OnCreate(lpCreateStruct) == -1)
		return -1;

	return 0;
}

void CSurfaceDlg::OnDeltaPosSpin(NMHDR *pNMHDR, LRESULT *pResult)
{
	NM_UPDOWN *pUD = (NM_UPDOWN *)pNMHDR;
	SI_UpdateSpinners(pUD->hdr.idFrom, pUD->iDelta > 0);
	*pResult = 0;
}



void CSurfaceDlg::OnCap()
{
	char text[128];
	::GetWindowText(GetDlgItem(1089)->GetSafeHwnd(), text, 127);
	float w = (float)atof(text);
	if (w != 0.0f)
	{
		w *= g_qeglobals.d_texelScale;
		::GetWindowText(GetDlgItem(1142)->GetSafeHwnd(), text, 127);
		float h = (float)atof(text);
		if (h != 0.0f)
		{
			h *= g_qeglobals.d_texelScale;
			Patch_NaturalizeSelected(1, 0, w, h);
			g_nUpdateBits = -1;
		}
	}
}

void CSurfaceDlg::OnNaturalize()
{
	Patch_NaturalizeSelected(0, 0, g_qeglobals.d_texelScale, g_qeglobals.d_texelScale);
	g_nUpdateBits = -1;
}

void CSurfaceDlg::OnLightmap()
{
	Patch_Lightmap_Texturing();
	g_nUpdateBits = -1;
}

void CSurfaceDlg::OnSet()
{
	char text[128];
	::GetWindowText(GetDlgItem(1089)->GetSafeHwnd(), text, 127);
	float s = (float)atof(text);
	::GetWindowText(GetDlgItem(1142)->GetSafeHwnd(), text, 127);
	float t = (float)atof(text);
	int mode = GetCheckedRadioButton(1477, 1479);
	if (mode)
		g_qeglobals.d_surfFitMode = mode;
	g_qeglobals.d_surfFitWidth = (int)s;
	g_qeglobals.d_surfFitHeight = (int)t;
	if (mode == 1477)
		Patch_ResetTexturing(s, t, 0);
	else if (mode == 1478)
		Patch_ResetTexturing(s, t, 1);
	else if (mode == 1479)
		Patch_ResetTexturing(s, t, 2);
	else
		Sys_Printf("Select a texturing mode for SET\n");
	g_nUpdateBits = -1;
}

void CSurfaceDlg::OnFit()
{
	Brush_FitTexture(1.0f, 1.0f, 0);
	g_nUpdateBits = -1;
}

void CSurfaceDlg::OnTexdefEdited()
{
	m_bTexdefEdited = true;
}

void CSurfaceDlg::OnSampleEdited()
{
	m_bSampleEdited = true;
}
