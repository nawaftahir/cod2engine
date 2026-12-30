#include "stdafx.h"

#include <string>

#include "../src/universal/assertive.h"
#include "EffectsEdShared.h"
#include "../src/EffectsCore/CEffectSegment.h"
#include "EffectsEdFormView.h"
#include "EffectsEdListView.h"

EffectsEdListView *gpListView;

IMPLEMENT_DYNCREATE(EffectsEdListView, CListView)

BEGIN_MESSAGE_MAP(EffectsEdListView, CListView)
	ON_NOTIFY_REFLECT(LVN_ENDLABELEDIT, OnEndLabelEdit)
	ON_NOTIFY_REFLECT(LVN_COLUMNCLICK, OnColumnClick)
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGED, OnItemChanged)
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGING, OnItemChanging)
END_MESSAGE_MAP()

static int SegmentTypeDlg_Choose();

EffectsEdListView::EffectsEdListView()
{
	m_bInitialized = false;
	m_bInUpdate = false;
	m_bVetoChange = false;
	m_bEditing = false;
	m_sortColumn = 2;
	m_sortAscending = true;
	gpListView = this;
}

EffectsEdListView::~EffectsEdListView()
{
	gpListView = NULL;
}

void EffectsEdListView::OnDraw(CDC *pDC)
{
}

BOOL EffectsEdListView::PreCreateWindow(CREATESTRUCT &cs)
{
	if (!CListView::PreCreateWindow(cs))
		return FALSE;
	cs.style |= LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | LVS_EDITLABELS;
	return TRUE;
}

static int CALLBACK CompareItems(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort) // original name unknown
{
	CEffectSegment *a = ((ListItem_t *)lParam1)->segment;
	CEffectSegment *b = ((ListItem_t *)lParam2)->segment;
	EffectsEdListView *view = (EffectsEdListView *)lParamSort;
	int result;
	float fa, fb;

	if (!a)
		return b ? -1 : 0;
	if (!b)
		return 1;

	switch (view->m_sortColumn)
	{
	case 0:
		result = strcmp(a->GetName(), b->GetName());
		break;
	case 1:
	{
		int v1 = a->GetType();
		int v2 = b->GetType();
		result = v1 - v2;
		break;
	}
	case 2:
		result = a->GetId() - b->GetId();
		break;
	case 3:
		fa = a->GetAvgDelay();
		fb = b->GetAvgDelay();
		if (fa == fb)
			result = 0;
		else if (fa > fb)
			result = 1;
		else
			result = -1;
		break;
	case 4:
		fa = a->GetAvgLife();
		fb = b->GetAvgLife();
		if (fa == fb)
			result = 0;
		else if (fa > fb)
			result = 1;
		else
			result = -1;
		break;
	default:
#line 153
		assert(0);
		result = 0;
		break;
	}
	if (!result)
	{
		int v1 = a->GetId();
		int v2 = b->GetId();
		result = v1 - v2;
	}
	if (!view->m_sortAscending)
		result = -result;
	return result;
}

void EffectsEdListView::SortSegments() // original name unknown
{
	GetListCtrl().SortItems(CompareItems, (DWORD_PTR)this);
}

void EffectsEdListView::OnInitialUpdate()
{
	CListView::OnInitialUpdate();
	if (m_bInitialized)
		return;
	m_bInitialized = true;

	CListCtrl &list = GetListCtrl();
	list.SetExtendedStyle(list.GetExtendedStyle() | LVS_EX_FULLROWSELECT | LVS_EX_HEADERDRAGDROP | LVS_EX_CHECKBOXES);

	LVCOLUMN col;
	col.mask = LVCF_FMT | LVCF_WIDTH | LVCF_TEXT | LVCF_SUBITEM;
	col.iSubItem = 0;
	col.fmt = LVCFMT_LEFT;
	col.pszText = "Name";
	col.cx = 200;
	list.InsertColumn(0, &col);
	col.pszText = "Type";
	col.iSubItem = 1;
	col.fmt = LVCFMT_LEFT;
	col.cx = 150;
	list.InsertColumn(1, &col);
	col.pszText = "Segment";
	col.iSubItem = 2;
	col.fmt = LVCFMT_RIGHT;
	col.cx = 80;
	list.InsertColumn(2, &col);
	col.pszText = "Delay";
	col.iSubItem = 3;
	col.fmt = LVCFMT_RIGHT;
	col.cx = 80;
	list.InsertColumn(3, &col);
	col.pszText = "Count";
	col.iSubItem = 4;
	col.fmt = LVCFMT_RIGHT;
	col.cx = 80;
	list.InsertColumn(4, &col);
	SortSegments();
}

void EffectsEdListView::ToggleSegmentEnabled(CEffectSegment *seg) // original name unknown
{
	seg->SetEnabled(!seg->IsEnabled());
	GetDocument()->UpdateAllViews(NULL);
}

void EffectsEdListView::OnEndLabelEdit(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
	LV_DISPINFO *pDispInfo = (LV_DISPINFO *)pNMHDR;

	if (pDispInfo->item.pszText && strlen(pDispInfo->item.pszText))
	{
		CEffectSegment *seg = ((ListItem_t *)GetListCtrl().GetItemData(pDispInfo->item.iItem))->segment;
		if (seg && strcmp(pDispInfo->item.pszText, seg->GetName()))
		{
			seg->SetName(pDispInfo->item.pszText);
			GetDocument()->SetModifiedFlag(TRUE);
		}
	}
	GetDocument()->UpdateAllViews(NULL);
	*pResult = 0;
	m_bEditing = false;
}

void EffectsEdListView::OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
	NM_LISTVIEW *pNMListView = (NM_LISTVIEW *)pNMHDR;

	if (pNMListView->iSubItem == m_sortColumn)
	{
		m_sortAscending = !m_sortAscending;
	}
	else
	{
		m_sortColumn = pNMListView->iSubItem;
		m_sortAscending = true;
	}
	SortSegments();
	*pResult = 0;
}

void EffectsEdListView::OnItemChanging(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
	NM_LISTVIEW *pNMListView = (NM_LISTVIEW *)pNMHDR;
	UINT changed;

	*pResult = 0;
	m_bEditing = true;
	if (m_bInUpdate)
		return;
	if (m_bVetoChange)
	{
		*pResult = 1;
		m_bVetoChange = false;
		return;
	}
	changed = pNMListView->uNewState ^ pNMListView->uOldState;
	ListItem_t *item = (ListItem_t *)pNMListView->lParam;
	if (changed & LVIS_SELECTED)
	{
		if (!item->selected)
			return;
		if (pNMListView->uNewState & LVIS_SELECTED)
			return;
	}
	else
	{
		if (!(changed & LVIS_FOCUSED))
			return;
		if (!item->selected)
			return;
		if (pNMListView->uNewState & LVIS_FOCUSED)
			return;
	}
	if (!gpFormView->ShowSegment(NULL, false))
	{
		*pResult = 1;
		m_bVetoChange = true;
	}
}

void EffectsEdListView::OnItemChanged(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
	NM_LISTVIEW *pNMListView = (NM_LISTVIEW *)pNMHDR;

	*pResult = 0;
	if (m_bInUpdate)
		return;

	UINT state = pNMListView->uNewState;
	UINT changed = pNMListView->uOldState ^ state;
	ListItem_t *item = (ListItem_t *)pNMListView->lParam;
	if ((changed & LVIS_SELECTED) && item->selected != ((state >> 1) & 1))
	{
		if (item->selected)
		{
			gpFormView->ShowSegment(NULL, false);
			item->selected = false;
		}
		else if (item->segment)
		{
			gpFormView->ShowSegment(item->segment, false);
			item->selected = true;
		}
	}
	if (changed & LVIS_FOCUSED)
		item->checked = state & LVIS_FOCUSED;
	if (changed & LVIS_STATEIMAGEMASK)
		item->segment->SetEnabled((state & LVIS_STATEIMAGEMASK) == INDEXTOSTATEIMAGEMASK(2));
	m_bEditing = false;
}

void EffectsEdListView::SegmentRemoved(CEffectSegment *seg) // original name unknown
{
	std::list<ListItem_t>::iterator it;

	for (it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (it->segment == seg)
		{
			it->deleted = true;
			it->checked = true;
			it->segment = NULL;
			if (it->selected)
			{
				it->selected = false;
				gpFormView->ShowSegment(NULL, true);
			}
		}
	}
	GetDocument()->UpdateAllViews(NULL);
}

void EffectsEdListView::NewSegment(int index) // original name unknown
{
	for (std::list<ListItem_t>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (it->selected)
		{
			if (!gpFormView->ShowSegment(NULL, false))
				return;
			it->selected = false;
		}
		if (it->checked)
			it->checked = false;
	}
	if (index == -1)
	{
		index = SegmentTypeDlg_Choose();
		if (index == -1)
			return;
	}
	GetEffectPlay()->AddSegmentType(index);
	GetDocument()->SetModifiedFlag(TRUE);
}

void EffectsEdListView::DeleteSelectedSegment() // original name unknown
{
	if (m_bEditing)
		return;
	for (std::list<ListItem_t>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (it->selected && it->segment)
		{
			GetEffectPlay()->RemoveSegment(it->segment);
			GetDocument()->SetModifiedFlag(TRUE);
			return;
		}
	}
}

bool EffectsEdListView::GetSelectedSegment(CEffectSegment **seg) // original name unknown
{
	for (std::list<ListItem_t>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (it->selected && it->segment)
		{
			if (seg)
				*seg = it->segment;
			return true;
		}
	}
	if (seg)
		*seg = NULL;
	return false;
}

void EffectsEdListView::OnUpdate(CView *pSender, LPARAM lHint, CObject *pHint)
{
#line 503
	assert(!m_bInUpdate);
	m_bInUpdate = true;

	CListCtrl &list = GetListCtrl();
	LVITEM item;
	item.iItem = 0;
	list.DeleteAllItems();

	std::list<ListItem_t>::iterator it = m_items.begin();
	while (it != m_items.end())
	{
		if (it->deleted)
		{
			it = m_items.erase(it);
			continue;
		}
		bool enabled = it->segment->IsEnabled();
		item.mask = LVIF_TEXT | LVIF_STATE | LVIF_PARAM;
		item.iSubItem = 0;
		item.state = (it->checked ? LVIS_FOCUSED : 0) | (it->selected ? LVIS_SELECTED : 0);
		item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
		item.pszText = va("%s", it->segment->GetName());
		item.lParam = (LPARAM)&*it;
		list.InsertItem(&item);
		list.SetItemState(item.iItem, INDEXTOSTATEIMAGEMASK((enabled != 0) + 1), LVIS_STATEIMAGEMASK);

		item.mask = LVIF_TEXT;
		item.iSubItem = 1;
		item.pszText = va("%s", SegmentType_GetInfo(it->segment->GetType())->name);
		list.SetItem(&item);

		item.mask = LVIF_TEXT;
		item.iSubItem = 2;
		item.pszText = va("%d", it->segment->GetId());
		list.SetItem(&item);

		item.mask = LVIF_TEXT;
		item.iSubItem = 3;
		item.pszText = va("%s", it->segment->GetDelayString());
		list.SetItem(&item);

		item.mask = LVIF_TEXT;
		item.iSubItem = 4;
		item.pszText = va("%s", it->segment->GetLifeString());
		list.SetItem(&item);

		item.iItem++;
		++it;
	}
	SortSegments();
	m_bInUpdate = false;
}

void EffectsEdListView::SegmentAdded(CEffectSegment *seg, bool select) // original name unknown
{
	if (select)
	{
		for (std::list<ListItem_t>::iterator it = m_items.begin(); it != m_items.end(); ++it)
		{
			if (it->selected)
			{
				if (!gpFormView->ShowSegment(NULL, false))
				{
					select = false;
					break;
				}
				it->selected = false;
			}
			if (it->checked)
				it->checked = false;
		}
	}

	ListItem_t item;
	item.deleted = false;
	item.selected = select;
	item.checked = select;
	item.segment = seg;
	m_items.push_back(item);
	if (select)
		gpFormView->ShowSegment(seg, true);
	GetDocument()->UpdateAllViews(NULL);
}

class SegmentTypeDlg : public CDialog
{
public:
	SegmentTypeDlg() : CDialog(157, NULL) { m_type = -1; } // original name unknown
	~SegmentTypeDlg() {}

	int m_type;

protected:
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnSelChange();
	DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(SegmentTypeDlg, CDialog)
	ON_LBN_DBLCLK(1017, OnOK)
	ON_LBN_SELCHANGE(1017, OnSelChange)
END_MESSAGE_MAP()

BOOL SegmentTypeDlg::OnInitDialog()
{
	CListBox *pListBox = (CListBox *)GetDlgItem(1017);
#line 725
	assert(pListBox);
	pListBox->ResetContent();
	for (int i = 0; i < 12; i++)
	{
		int index = pListBox->AddString(SegmentType_GetInfo(i)->name);
		if (index == LB_ERR)
		{
			EndDialog(-1);
			return FALSE;
		}
		pListBox->SetItemData(index, i);
	}

	int count = pListBox->GetCount();
	if (count == 0)
	{
		EndDialog(-1);
	}
	else if (count == 1)
	{
		m_type = pListBox->GetItemData(0);
		EndDialog(IDOK);
	}
	else
	{
		pListBox->SetCurSel(0);
		OnSelChange();
	}
	return CDialog::OnInitDialog();
}

void SegmentTypeDlg::OnOK()
{
	CListBox *pListBox = (CListBox *)GetDlgItem(1017);
#line 771
	assert(pListBox);
	int sel = pListBox->GetCurSel();
	if (sel == LB_ERR)
		m_type = -1;
	else
		m_type = pListBox->GetItemData(sel);
	CDialog::OnOK();
}

void SegmentTypeDlg::OnSelChange()
{
	CListBox *pListBox = (CListBox *)GetDlgItem(1017);
#line 790
	assert(pListBox);
	int sel = pListBox->GetCurSel();
	if (sel == LB_ERR)
		GetDlgItem(1154)->SetWindowText("");
	else
	{
		const char *text = SegmentType_GetInfo(pListBox->GetItemData(sel))->description;
		GetDlgItem(1154)->SetWindowText(text);
	}
}

static int SegmentTypeDlg_Choose() // original name unknown
{
	SegmentTypeDlg dlg;
	if (dlg.DoModal() == IDOK)
		return dlg.m_type;
	return -1;
}
