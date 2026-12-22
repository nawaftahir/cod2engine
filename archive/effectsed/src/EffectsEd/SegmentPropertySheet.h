#pragma once
#include <vector>

class SegmentPropertyPage;
class CEffectSegment;

// property sheet holding the segment pages
class SegmentPropertySheet : public CPropertySheet
{
	DECLARE_DYNAMIC(SegmentPropertySheet)

public:
	SegmentPropertySheet(UINT nIDCaption, CWnd *pParentWnd = NULL, UINT iSelectPage = 0);
	SegmentPropertySheet(LPCTSTR pszCaption, CWnd *pParentWnd = NULL, UINT iSelectPage = 0);
	virtual ~SegmentPropertySheet();

	void AddSegmentPages(CEffectSegment *segment);
	void SetSheetModified(bool modified);
	bool IsSheetModified();
	bool PromptApplyBeforePlay();
	int PromptApplyBeforeSave();

	std::vector<SegmentPropertyPage *> m_pages;
	bool m_modified;
	bool m_dirty;

protected:
	DECLARE_MESSAGE_MAP()
};

SegmentPropertySheet *CreateSegmentPropertySheet(CEffectSegment *segment, CWnd *pParentWnd);
