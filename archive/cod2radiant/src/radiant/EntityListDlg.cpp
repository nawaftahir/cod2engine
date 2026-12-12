/* MFC dialog shell from the Quake III Radiant ancestral source, adapted to
 * retail CoD2 dialog ID 129 and the target's two control offsets.
 * The callbacks and metadata are NOT yet reconstructed here.
 */
#include "stdafx.h"

#include "EntityListDlg.h"







CEntityListDlg::CEntityListDlg(CWnd *pParent)
    : CDialog(CEntityListDlg::IDD, pParent)
{
}

void CEntityListDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, 1025, m_lstEntity);
    DDX_Control(pDX, 1022, m_treeEntity);
}

BEGIN_MESSAGE_MAP(CEntityListDlg, CDialog)
    ON_COMMAND(2, EL_SelectEntityBrushes)
    ON_NOTIFY(TVN_SELCHANGED, 1022, OnSelchangedTreeEntity)
    ON_NOTIFY(NM_DBLCLK, 1022, OnNotify)
END_MESSAGE_MAP()

// Retail 0x0040c8f0: select every brush of the entity chosen in the tree.
void CEntityListDlg::EL_SelectEntityBrushes()
{
    HTREEITEM hItem = m_treeEntity.GetSelectedItem();
    if (hItem)
    {
        entityInst_t *pEntity = reinterpret_cast<entityInst_t *>(m_treeEntity.GetItemData(hItem));
        if (pEntity)
        {
            Select_Deselect(true);
            for (brush_t *b = pEntity->brushes.ownerNext; b != &pEntity->brushes; b = b->ownerNext)
                Select_Brush(b, true, true, true);
        }
    }
    g_nUpdateBits = -1;
}

BOOL CEntityListDlg::OnInitDialog()
{
    CDialog::OnInitDialog();

    CMapStringToPtr mapEntity;
    HTREEITEM hParent;
    HTREEITEM hChild;

    for (entityInst_t *pEntity = entityInsts.next; pEntity != &entityInsts; pEntity = pEntity->next)
    {
        hParent = NULL;
        if (mapEntity.Lookup(pEntity->def->eclass->name, reinterpret_cast<void *&>(hParent)) == FALSE)
        {
            hParent = m_treeEntity.InsertItem(pEntity->def->eclass->name);
            mapEntity.SetAt(pEntity->def->eclass->name, reinterpret_cast<void *>(hParent));
        }
        hChild = m_treeEntity.InsertItem(pEntity->def->eclass->name, hParent);
        m_treeEntity.SetItemData(hChild, reinterpret_cast<DWORD>(pEntity));
    }

    CRect rct;
    m_lstEntity.GetClientRect(rct);
    m_lstEntity.InsertColumn(0, "Key", LVCFMT_LEFT, rct.Width() / 2);
    m_lstEntity.InsertColumn(1, "Value", LVCFMT_LEFT, rct.Width() / 2);
    m_lstEntity.DeleteColumn(2);
    UpdateData(FALSE);

    return TRUE;
}

void CEntityListDlg::OnSelchangedTreeEntity(NMHDR *pNMHDR, LRESULT *pResult)
{
    NM_TREEVIEW *pNMTreeView = (NM_TREEVIEW *)pNMHDR;
    HTREEITEM hItem = m_treeEntity.GetSelectedItem();
    m_lstEntity.DeleteAllItems();
    if (hItem)
    {
        CString strList;
        entityInst_t *pEntity = reinterpret_cast<entityInst_t *>(m_treeEntity.GetItemData(hItem));
        if (pEntity)
        {
            for (epair_t *pEpair = pEntity->def->epairs; pEpair; pEpair = pEpair->next)
            {
                if (strlen(pEpair->key) > 8)
                    strList.Format("%s\t%s", pEpair->key, pEpair->value);
                else
                    strList.Format("%s\t\t%s", pEpair->key, pEpair->value);
                int nParent = m_lstEntity.InsertItem(0, pEpair->key);
                m_lstEntity.SetItem(nParent, 1, LVIF_TEXT, pEpair->value, 0, 0, 0, reinterpret_cast<DWORD>(pEntity));
            }
        }
    }
    *pResult = 0;
}

// Empty in retail; the original name is unknown.
extern "C" void EntityListDlg_Stub() {}

// Retail 0x0040ccb0: notify handler that runs the selection above.
void CEntityListDlg::OnNotify(NMHDR *pNMHDR, LRESULT *pResult)
{
    EL_SelectEntityBrushes();
    *pResult = 0;
}
