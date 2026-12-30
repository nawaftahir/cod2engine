#include "stdafx.h"
#include "SegmentPropertySheet.h"
#include "SegmentPropertyPage.h"
#include "PropPageCameraShake.h"
#include "PropPageColor.h"
#include "PropPageEmitter.h"
#include "PropPageFxRunner.h"
#include "PropPageGeneration.h"
#include "PropPageLine.h"
#include "PropPageModel.h"
#include "PropPageMotion.h"
#include "PropPageMotion2.h"
#include "PropPagePhysics.h"
#include "PropPageShader.h"
#include "PropPageTail.h"
#include "EffectsEdDoc.h"
#include "../src/universal/assertive.h"


typedef char SegmentPropertySheet_modified_offset[offsetof(SegmentPropertySheet, m_modified) == 0xb8 ? 1 : -1];

IMPLEMENT_DYNAMIC(SegmentPropertySheet, CPropertySheet)

SegmentPropertySheet::SegmentPropertySheet(UINT nIDCaption, CWnd *pParentWnd, UINT iSelectPage)
	: CPropertySheet(nIDCaption, pParentWnd, iSelectPage)
{
	m_modified = false;
	m_dirty = false;
#line 38
	assert(gpDocument != NULL);
	gpDocument->SetEffectModified(FALSE);
}

SegmentPropertySheet::SegmentPropertySheet(LPCTSTR pszCaption, CWnd *pParentWnd, UINT iSelectPage)
	: CPropertySheet(pszCaption, pParentWnd, iSelectPage)
{
	m_modified = false;
	m_dirty = false;
	assert(gpDocument != NULL);
	gpDocument->SetEffectModified(FALSE);
}

SegmentPropertySheet::~SegmentPropertySheet()
{
#line 55
	assert(gpDocument != NULL);
	gpDocument->SetEffectModified(FALSE);
	std::vector<SegmentPropertyPage *>::iterator it;
	for (it = m_pages.begin(); it != m_pages.end(); ++it)
	{
		if (*it)
			delete *it;
	}
}

BEGIN_MESSAGE_MAP(SegmentPropertySheet, CPropertySheet)
END_MESSAGE_MAP()

void SegmentPropertySheet::AddSegmentPages(CEffectSegment *segment)
{
	const SegmentTypeInfo_t *info = SegmentType_GetInfo(segment->GetType());

	EnableStackedTabs(FALSE);
	for (int bit = 1; bit < 0x1001; bit <<= 1)
	{
		if (info->pageMask & bit)
		{
			SegmentPropertyPage *page = NULL;
			switch (bit)
			{
			case 1:
				page = new PropPageGeneration;
				break;
			case 8:
				page = new PropPageMotion;
				break;
			case 0x10:
				page = new PropPageMotion2;
				break;
			case 0x20:
				page = new PropPagePhysics;
				break;
			case 0x40:
				page = new PropPageColor;
				break;
			case 0x1000:
				page = new PropPageShader;
				break;
			case 0x80:
				page = new PropPageEmitter;
				break;
			case 0x100:
				page = new PropPageModel;
				break;
			case 0x400:
				page = new PropPageFxRunner;
				break;
			case 2:
				page = new PropPageLine;
				break;
			case 4:
				page = new PropPageTail;
				break;
			case 0x800:
				page = new PropPageCameraShake;
				break;
			}
#line 153
			assert(page != NULL);
			page->SetSheet(this);
			page->SetSegment(segment);
			AddPage(page);
			m_pages.push_back(page);
		}
	}
}

void SegmentPropertySheet::SetSheetModified(bool modified) // original name unknown
{
	m_dirty = modified;
	if (modified != m_modified)
	{
		m_modified = modified;
#line 171
		assert(gpDocument != NULL);
		gpDocument->SetEffectModified(modified);
		GetParent()->GetDlgItem(0x3f3)->EnableWindow(modified);
		GetParent()->GetDlgItem(0x420)->EnableWindow(modified);
	}
}

bool SegmentPropertySheet::IsSheetModified() // original name unknown
{
	return m_modified;
}

bool SegmentPropertySheet::PromptApplyBeforePlay() // original name unknown
{
	if (m_dirty)
	{
		m_dirty = false;
		if (AfxMessageBox(0x8061, MB_YESNO | MB_ICONQUESTION) == IDYES)
			return true;
	}
	return false;
}

int SegmentPropertySheet::PromptApplyBeforeSave() // original name unknown
{
	if (m_dirty)
	{
		m_dirty = false;
		return AfxMessageBox(0x8062, MB_YESNOCANCEL | MB_ICONQUESTION);
	}
	return IDNO;
}

SegmentPropertySheet *CreateSegmentPropertySheet(CEffectSegment *segment, CWnd *pParentWnd) // original name unknown
{
	SegmentPropertySheet *sheet = new SegmentPropertySheet("FooBar", pParentWnd, 0);
	sheet->AddSegmentPages(segment);
	return sheet;
}
