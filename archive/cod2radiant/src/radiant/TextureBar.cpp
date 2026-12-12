// CTextureBar reconstruction grounded in CoD2Radiant 1.0 retail layout and DDX IDs.
// The implemented methods below are hosted-CI byte-identical; remaining handlers stay pending.
#include "stdafx.h"
#include <afxtempl.h>
#include "../src/universal/assertive.h"






#include "TextureBar.h"

CTextureBar::CTextureBar()
    : CDialogBar()
{
    m_nHShift = 0;
    m_nHScale = 0;
    m_nRotate = 0;
    m_nVShift = 0;
    m_nVScale = 0;
    m_nRotateAmt = 45;
}

void CTextureBar::DoDataExchange(CDataExchange *pDX)
{
    CDialogBar::DoDataExchange(pDX);
    DDX_Control(pDX, 0x4eb, m_spinRotate);
    DDX_Control(pDX, 0x4e6, m_spinVScale);
    DDX_Control(pDX, 0x4e3, m_spinVShift);
    DDX_Control(pDX, 0x4e9, m_spinHScale);
    DDX_Control(pDX, 0x4e0, m_spinHShift);
    DDX_Text(pDX, 0x4ab, m_nHShift);
    DDX_Text(pDX, 0x4bb, m_nHScale);
    DDX_Text(pDX, 0x4c1, m_nRotate);
    DDX_Text(pDX, 0x4ac, m_nVShift);
    DDX_Text(pDX, 0x4bd, m_nVScale);
    DDX_Text(pDX, 0x4ee, m_nRotateAmt);
}



BEGIN_MESSAGE_MAP(CTextureBar, CDialogBar)
    ON_NOTIFY(UDN_DELTAPOS, 1248, OnDeltaposSpinHshift)
    ON_NOTIFY(UDN_DELTAPOS, 1251, OnDeltaposSpinVshift)
    ON_NOTIFY(UDN_DELTAPOS, 1257, OnDeltaposSpinHScale)
    ON_NOTIFY(UDN_DELTAPOS, 1254, OnDeltaposSpinVScale)
    ON_NOTIFY(UDN_DELTAPOS, 1259, OnDeltaposSpinRotate)
    ON_COMMAND(33087, OnSelectionPrint)
    ON_WM_CREATE()
    ON_COMMAND(1070, OnBtnApplytexturestuff)
END_MESSAGE_MAP()

void CTextureBar::OnDeltaposSpinHshift(NMHDR *pNMHDR, LRESULT *pResult)
{
    NM_UPDOWN *pNMUpDown = (NM_UPDOWN *)pNMHDR;
    *pResult = 0;
    if (pNMUpDown->iDelta < 0)
        Brush_ShiftTexture((float)abs(g_qeglobals.d_savedinfo.m_nTextureTweak), 0);
    else
        Brush_ShiftTexture((float)-abs(g_qeglobals.d_savedinfo.m_nTextureTweak), 0);
    GetSurfaceAttributes();
}

void CTextureBar::OnDeltaposSpinVshift(NMHDR *pNMHDR, LRESULT *pResult)
{
    NM_UPDOWN *pNMUpDown = (NM_UPDOWN *)pNMHDR;
    *pResult = 0;
    if (pNMUpDown->iDelta < 0)
        Brush_ShiftTexture(0, (float)abs(g_qeglobals.d_savedinfo.m_nTextureTweak));
    else
        Brush_ShiftTexture(0, (float)-abs(g_qeglobals.d_savedinfo.m_nTextureTweak));
    GetSurfaceAttributes();
}

void CTextureBar::OnDeltaposSpinHScale(NMHDR *pNMHDR, LRESULT *pResult)
{
    NM_UPDOWN *pNMUpDown = (NM_UPDOWN *)pNMHDR;
    *pResult = 0;
    if (pNMUpDown->iDelta < 0)
        Brush_ScaleTexture(abs(g_qeglobals.d_savedinfo.m_nTextureTweak), 0);
    else
        Brush_ScaleTexture(-abs(g_qeglobals.d_savedinfo.m_nTextureTweak), 0);
    GetSurfaceAttributes();
}

void CTextureBar::OnDeltaposSpinVScale(NMHDR *pNMHDR, LRESULT *pResult)
{
    NM_UPDOWN *pNMUpDown = (NM_UPDOWN *)pNMHDR;
    *pResult = 0;
    if (pNMUpDown->iDelta < 0)
        Brush_ScaleTexture(0, abs(g_qeglobals.d_savedinfo.m_nTextureTweak));
    else
        Brush_ScaleTexture(0, -abs(g_qeglobals.d_savedinfo.m_nTextureTweak));
    GetSurfaceAttributes();
}

void CTextureBar::OnDeltaposSpinRotate(NMHDR *pNMHDR, LRESULT *pResult)
{
    NM_UPDOWN *pNMUpDown = (NM_UPDOWN *)pNMHDR;
    *pResult = 0;
    UpdateData(TRUE);
    if (pNMUpDown->iDelta < 0)
        Brush_RotateTexture(abs(m_nRotateAmt));
    else
        Brush_RotateTexture(-abs(m_nRotateAmt));
    GetSurfaceAttributes();
}

// One-byte retail handler
void CTextureBar::OnSelectionPrint() {}

int CTextureBar::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CDialogBar::OnCreate(lpCreateStruct) == -1)
        return -1;
    return 0;
}

void CTextureBar::OnBtnApplytexturestuff()
{
    SetSurfaceAttributes();
}

// 0x0043f460 (353 B), this in ebx
void CTextureBar::GetSurfaceAttributes()
{
    texdef_t *pt;
    if (g_SelectedFaces.GetSize() > 0)
    {
        SelFace selFace = g_SelectedFaces.GetAt(0);
#line 160
        assert( selFace.face == &selFace.brush->faces[selFace.index] );
#line 161
        assert( selFace.brush->version == selFace.brush->def->version );
        pt = &selFace.brush->def->faces[selFace.index].texdef[g_qeglobals.activeTexdef];
    }
    else
    {
        pt = &g_qeglobals.d_texturewin.texdef;
    }
#line 169
    assert( pt );
    m_nHShift = (int)pt->shift[0];
    m_nVShift = (int)pt->shift[1];
    m_nHScale = (int)pt->scale[0];
    m_nVScale = (int)pt->scale[1];
    m_nRotate = (int)pt->rotate;
    UpdateData(FALSE);
}

void CTextureBar::SetSurfaceAttributes()
{
    if (g_SelectedFaces.GetSize() != 0)
    {
        SelFace selFace = g_SelectedFaces.GetAt(0);
#line 187
        assert( selFace.face == &selFace.brush->faces[selFace.index] );
#line 188
        assert( selFace.brush->version == selFace.brush->def->version );
        texdef_t *pt = &selFace.brush->def->faces[selFace.index].texdef[g_qeglobals.activeTexdef];
        UpdateData(TRUE);
        g_nUpdateBits |= 1;
        pt->shift[0] = (float)m_nHShift;
        pt->shift[1] = (float)m_nVShift;
        pt->scale[0] = (float)m_nHScale;
        pt->scale[1] = (float)m_nVScale;
        pt->rotate = (float)m_nRotate;
    }
}
