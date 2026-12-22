#pragma once
#include <afxcview.h>
#include <xstring>

#include <stdexcept>

#include <string>
#include <list>

class CEffectSegment;

// one row of the segment list
struct ListItem_t
{
	bool deleted;
	bool selected;
	bool checked;
	CEffectSegment *segment;
};

class EffectsEdListView : public CListView
{
	DECLARE_DYNCREATE(EffectsEdListView)

public:
	EffectsEdListView();
	virtual ~EffectsEdListView();
	virtual void OnDraw(CDC *pDC);
	virtual BOOL PreCreateWindow(CREATESTRUCT &cs);
	void SortSegments();
	virtual void OnInitialUpdate();
	void ToggleSegmentEnabled(CEffectSegment *seg);
	void SegmentRemoved(CEffectSegment *seg);
	void NewSegment(int index);
	void DeleteSelectedSegment();
	bool GetSelectedSegment(CEffectSegment **seg);
	virtual void OnUpdate(CView *pSender, LPARAM lHint, CObject *pHint);
	void SegmentAdded(CEffectSegment *seg, bool select);

	bool m_bInitialized;
	bool m_bInUpdate;
	bool m_bVetoChange;
	bool m_bEditing;
	int m_sortColumn;
	bool m_sortAscending;
	CImageList m_imageList;
	std::list<ListItem_t> m_items;

protected:
	afx_msg void OnEndLabelEdit(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnColumnClick(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnItemChanged(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnItemChanging(NMHDR *pNMHDR, LRESULT *pResult);
	DECLARE_MESSAGE_MAP()
};

extern EffectsEdListView *gpListView;

