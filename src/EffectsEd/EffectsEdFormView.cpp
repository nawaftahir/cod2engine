#include "stdafx.h"
#include "EffectsEdShared.h"
#include "../src/EffectsCore/FxTemplate.h"
#include "../src/EffectsCore/CEffectSegment.h"
#include "SegmentPropertyPage.h"
#include "SegmentPropertySheet.h"
#include "EffectsEdFormView.h"

#include "EkMFCUtils.h"

EffectsEdFormView *gpFormView;

IMPLEMENT_DYNCREATE(EffectsEdFormView, CFormView)

EffectsEdFormView::EffectsEdFormView()
	: CFormView(151)
{
	m_sheet = NULL;
	gpFormView = this;
	m_activePage = 0;
}

EffectsEdFormView::~EffectsEdFormView()
{
	gpFormView = NULL;
}

void EffectsEdFormView::DoDataExchange(CDataExchange *pDX)
{
	CFormView::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(EffectsEdFormView, CFormView)
	ON_BN_CLICKED(1011, OnApply)
	ON_BN_CLICKED(1056, OnRevert)
END_MESSAGE_MAP()

void EffectsEdFormView::RestoreActivePage()
{
	((CButton *)GetDlgItem(1056))->SetButtonStyle(BS_PUSHBUTTON);
	((CButton *)GetDlgItem(1011))->SetButtonStyle(BS_DEFPUSHBUTTON);
	if (!m_sheet)
		return;
	if (m_activePage >= 0 && m_activePage < m_sheet->GetPageCount())
		m_sheet->SetActivePage(m_activePage);
	else
		m_sheet->SetActivePage(m_sheet->GetActiveIndex());
	m_sheet->Invalidate();
}

bool EffectsEdFormView::ShowSegment(CEffectSegment *seg, bool force) // original name unknown
{
	if (m_sheet)
	{
		m_activePage = m_sheet->GetActiveIndex();
		if (!force && !m_sheet->GetActivePage()->OnKillActive())
			return false;
		m_sheet->SendMessage(WM_CLOSE);
		delete m_sheet;
		m_sheet = NULL;
	}
	if (seg)
	{
		m_sheet = CreateSegmentPropertySheet(seg, this);
		CreateChildPropertySheet(this, m_sheet, WS_CHILD | WS_VISIBLE, 0);
		PlaceChildPropertySheet(this, m_sheet, 1014);
		RestoreActivePage();
	}
	bool enable = m_sheet && m_sheet->IsSheetModified();
	GetDlgItem(1011)->EnableWindow(enable);
	GetDlgItem(1056)->EnableWindow(enable);
	return true;
}

void EffectsEdFormView::OnUpdate(CView *pSender, LPARAM lHint, CObject *pHint)
{
	UpdateData(FALSE);
}

void EffectsEdFormView::OnApply()
{
	ApplyChanges();
}

bool EffectsEdFormView::ApplyChanges() // original name unknown
{
	if (UpdateData(TRUE))
	{
		if (m_sheet)
		{
			SegmentPropertyPage *page = (SegmentPropertyPage *)m_sheet->GetActivePage();
			if (!page->UpdateData(TRUE))
				return false;
			page->ExchangePrimitive(true);
		}
		return true;
	}
	return false;
}

void EffectsEdFormView::OnRevert() // original name unknown
{
	UpdateData(FALSE);
	if (m_sheet && m_sheet->m_hWnd)
	{
		m_sheet->GetActivePage()->UpdateData(FALSE);
		RestoreActivePage();
	}
}

bool EffectsEdFormView::ConfirmPlay() // original name unknown
{
	if (m_sheet && m_sheet->PromptApplyBeforePlay() && !ApplyChanges())
	{
		m_sheet->SetSheetModified(true);
		return false;
	}
	return true;
}

bool EffectsEdFormView::ConfirmSave() // original name unknown
{
	if (m_sheet)
	{
		switch (m_sheet->PromptApplyBeforeSave())
		{
		case IDCANCEL:
			return false;
		case IDYES:
			if (!ApplyChanges())
			{
				m_sheet->SetSheetModified(true);
				return false;
			}
			break;
		}
	}
	return true;
}
