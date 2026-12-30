#include "stdafx.h"
#include <string>
#include <vector>
#include "SegmentPropertyPage.h"
#include "SegmentPropertySheet.h"
#include "NumEdit.h"
#include "Spin.h"
#include "../src/universal/assertive.h"
#include <stdio.h>
#include "GraphEditButton.h"
#include "MediaBrowser.h"
#include "MediaStore.h"
#include "../src/EffectsCore/FxScheduler.h"
#include "../src/EffectsCore/FxTemplate.h"
#include "../src/EffectsCore/FxCurve.h"
#include "../src/universal/q_shared.h"
#include "EffectsEdShared.h"
#include "MainFrm.h"

#include "EffectsEdDoc.h"


typedef char SegmentPropertyPage_sheet_offset[offsetof(SegmentPropertyPage, sheet) == 0x8c ? 1 : -1];

const char *g_axisNames[2][3] =
{
	{ "X", "Y", "Z" },
	{ "Forward", "Right", "Up" },
};

void AFXAPI DDV_MinMax(CDataExchange *pDX, int nIDC, float minValue, float maxValue, const char *minText, const char *maxText) // original name unknown
{
#line 32
	assert(pDX);
	assert(minText);
	assert(maxText);

	if (pDX->m_bSaveAndValidate && maxValue < minValue)
	{
		AfxMessageBox(va("%s (%f) must be smaller than %s (%f)", minText, minValue, maxText, maxValue), MB_ICONEXCLAMATION);
		pDX->Fail();
	}
}

void AFXAPI DDV_NonNegative(CDataExchange *pDX, int nIDC, float value) // original name unknown
{
	if (pDX->m_bSaveAndValidate && value < 0.0f)
	{
		AfxMessageBox("Please enter a non-negative value.", MB_ICONEXCLAMATION);
		pDX->Fail();
	}
}

void AFXAPI DDV_NonNegativeInt(CDataExchange *pDX, int nIDC, float value) // original name unknown
{
	if (pDX->m_bSaveAndValidate)
	{
		if (value < 0.0f || value != (int)value)
		{
			AfxMessageBox("Please enter a non-negative integer value.", MB_ICONEXCLAMATION);
			pDX->Fail();
		}
	}
}

void AFXAPI DDV_NoLessThan(CDataExchange *pDX, int nIDC, float value, float minValue) // original name unknown
{
	if (pDX->m_bSaveAndValidate && value < minValue)
	{
		char msg[64];
		sprintf(msg, "Please enter a value no less than %g.", minValue);
		AfxMessageBox(msg, MB_ICONEXCLAMATION);
		pDX->Fail();
	}
}

IMPLEMENT_DYNCREATE(SegmentPropertyPage, CPropertyPage)

BEGIN_MESSAGE_MAP(SegmentPropertyPage, CPropertyPage)
	ON_LBN_SELCHANGE(1009, OnMediaSelChange)
	ON_BN_CLICKED(1010, OnAddMedia)
	ON_BN_CLICKED(1012, OnRemoveMedia)
END_MESSAGE_MAP()

void SegmentPropertyPage::SetSegment(CEffectSegment *segment)
{
	m_segment = segment;
	m_prim = segment->GetPrim();
	ExchangePrimitive(false);
}

void SegmentPropertyPage::SetSheet(SegmentPropertySheet *sheet) // original name unknown
{
	this->sheet = sheet;
}



void SegmentPropertyPage::SetPageModified(bool modified) // original name unknown
{
#line 137
	assert(this->sheet != NULL);
	sheet->SetSheetModified(modified);
}

void SegmentPropertyPage::ExchangePrimitive(bool save) // original name unknown
{
	SetPageModified(false);

	if (save)
	{
#line 148
		assert(gpDocument != NULL);
		gpDocument->SetModifiedFlag(TRUE);

		gpDocument->UpdateAllViews(NULL);
	}
}

BOOL SegmentPropertyPage::OnKillActive()
{
	assert(this->sheet != NULL);
	if (!CPropertyPage::OnKillActive())
		return FALSE;
	if (sheet->IsSheetModified())
	{
		int result = IDYES;
		if (g_editWarnings)
			result = AfxMessageBox(0x8060, MB_YESNOCANCEL | MB_ICONQUESTION);
		if (result == IDYES)
			ExchangePrimitive(true);
		else if (result == IDNO)
			ExchangePrimitive(false);
		else
			return FALSE;
	}
	return TRUE;
}

void SegmentPropertyPage::OnControlChanged() // original name unknown
{
	SetPageModified(true);
}

void SegmentPropertyPage::OnGraphChanged(NMHDR *pNMHDR, LRESULT *pResult) // original name unknown
{
	SetPageModified(true);
}

void SegmentPropertyPage::SetAxisLabels(int axisNames, int idX, int idY, int idZ) // original name unknown
{
	const char **names = g_axisNames[1];
	if (!axisNames)
		names = g_axisNames[0];
	GetDlgItem(idX)->SetWindowText(names[0]);
	GetDlgItem(idY)->SetWindowText(names[1]);
	GetDlgItem(idZ)->SetWindowText(names[2]);
}

void SegmentPropertyPage::SetMediaType(int value) // original name unknown
{
	m_hasMediaList = 1;
	m_mediaType = value;
}

SegmentPropertyPage::SegmentPropertyPage(UINT nIDTemplate)
	: CPropertyPage(nIDTemplate)
{
	m_segment = NULL;
	m_prim = NULL;
	sheet = NULL;
	m_hasMediaList = 0;
	m_mediaListEnabled = 1;
}

SegmentPropertyPage::SegmentPropertyPage()
{
	AfxMessageBox("SegmentPropertyPage should never be used", MB_ICONEXCLAMATION);
}

SegmentPropertyPage::~SegmentPropertyPage()
{
	for (std::map<int, SegmentSpinInfo>::iterator it = m_spins.begin(); it != m_spins.end(); ++it)
	{
		delete (*it).second.edit;
		delete (*it).second.spin;
	}
}

void SegmentPropertyPage::DoDataExchange(CDataExchange *pDX)
{
	if (!pDX->m_bSaveAndValidate)
		ExchangePrimitive(false);
	if (m_hasMediaList)
		ExchangeMediaList(pDX);
}

void SegmentPropertyPage::InitMediaButtons() // original name unknown
{
	m_button0.SubclassDlgItem(1010, this);
	m_button1.SubclassDlgItem(1012, this);
	m_button0.SetMaskedBitmap(185, 16, 15, RGB(192, 192, 192));
	m_button1.SetMaskedBitmap(186, 16, 15, RGB(192, 192, 192));
	m_button0.SetImagePos(CPoint(-1, -1));
	m_button1.SetImagePos(CPoint(-1, -1));
	EnableMediaList(m_mediaListEnabled);
}

void SegmentPropertyPage::AddSpinEdit(int id, int decimals, float scale, int min, int max, int accelCount, int accels) // original name unknown
{
	SegmentSpinInfo info;
	info.edit = new NumRangeEdit;
	info.spin = new Spin;
	info.decimals = decimals;
	info.scale = scale;
	info.min = min;
	info.max = max;
	info.accelCount = accelCount;
	info.accels = accels;
	m_spins.insert(std::make_pair(id, info));
}

void SegmentPropertyPage::ShowSpinEdit(int id, bool show, bool enable) // original name unknown
{
	CWnd *wnd = GetDlgItem(id);
#line 248
	assert(wnd);
	int nCmdShow = show ? SW_SHOWNA : SW_HIDE;
	wnd->ShowWindow(nCmdShow);
	wnd->EnableWindow(show && enable);
	std::map<int, SegmentSpinInfo>::iterator it = m_spins.find(id);
	if (it != m_spins.end() && (*it).second.spin && (*it).second.spin->m_hWnd)
		(*it).second.spin->ShowWindow(nCmdShow);
}

BOOL SegmentPropertyPage::OnInitDialog()
{
	CPropertyPage::OnInitDialog();
	std::map<int, SegmentSpinInfo>::iterator it;
	for (it = m_spins.begin(); it != m_spins.end(); ++it)
	{
		(*it).second.edit->SubclassDlgItem((*it).first, this);
		(*it).second.spin->Create(WS_CHILD | WS_VISIBLE | UDS_ALIGNRIGHT | UDS_ARROWKEYS | UDS_NOTHOUSANDS, CRect(0, 0, 0, 0), this, 0);
		(*it).second.spin->SetBuddy((*it).second.edit);
		(*it).second.edit->SetMinMax((float)(*it).second.min, (float)(*it).second.max);
		(*it).second.edit->SetDecimals((*it).second.decimals);
		(*it).second.edit->SetWrap(false);
		(*it).second.spin->SetRange32((*it).second.min, (*it).second.max);
		(*it).second.spin->SetScale((*it).second.scale);
		if ((*it).second.accelCount > 0)
			(*it).second.spin->SetAccel((*it).second.accelCount, (UDACCEL *)(*it).second.accels);
	}
	if (m_hasMediaList)
		InitMediaButtons();
	return TRUE;
}

void SegmentPropertyPage::ExchangeMediaList(CDataExchange *pDX) // original name unknown
{
	CListBox *pList = (CListBox *)GetDlgItem(1009);
#line 364
	assert(pList != NULL);
	if (pDX->m_bSaveAndValidate)
	{
		CString str;
		m_files.clear();
		for (int i = 0; i < pList->GetCount(); i++)
		{
			pList->GetText(i, str);
			m_files.push_back(std::string((const char *)str));
		}
	}
	else
	{
		pList->ResetContent();
		for (unsigned int i = 0; i < m_files.size(); i++)
			pList->AddString(m_files[i].c_str());
	}
}

static bool IsValidModelName(const char *name) // original name unknown
{
#line 412
	assert(name);
	if (*name == '/')
		name++;
	return Com_ValidXModelName(name);
}

void SegmentPropertyPage::SaveMediaHandles(MediaHandles *handles) // original name unknown
{
	handles->Shutdown();
	for (unsigned int i = 0; i < m_files.size(); i++)
	{
		const char *name = m_files[i].c_str();
		if (m_mediaType == 2)
		{
			EffectTemplate *fx = FX_RegisterEffect(name);
			if (fx)
				handles->AddEffect(fx);
		}
		else if (m_mediaType == 1 && !IsValidModelName(name))
		{
			FX_Print("^1Invalid X Model Name '%s'\n", name);
		}
		else
		{
			TMediaElement elem;
			elem.data = (void *)Media_Register(name, m_mediaType);
			if (!elem.data)
			{
				if (m_mediaType == 1)
					FX_Print("^1Could not load model '%s'\n", name);
			}
			else
				handles->AddHandle(elem);
		}
	}
}

void SegmentPropertyPage::LoadMediaHandles(MediaHandles *handles) // original name unknown
{
	m_files.clear();
	for (int i = 0; i < handles->mMediaList.size; i++)
	{
		if (m_mediaType == 2)
		{
			char buf[64];
			Com_sprintf(buf, sizeof(buf), "/fx/%s.efx", handles->mMediaList.elements[i].u.fx->mEffectName);
			m_files.push_back(std::string(buf));
		}
		else
		{
			m_files.push_back(std::string(Media_GetName((unsigned int)handles->mMediaList.elements[i].data)));
		}
	}
}

void SegmentPropertyPage::EnableMediaList(int enable) // original name unknown
{
	CListBox *pList = (CListBox *)GetDlgItem(1009);
	assert(pList != NULL);
	int nSel = pList->GetSelCount();
	if (nSel == LB_ERR)
		nSel = pList->GetCurSel() != LB_ERR;
	pList->EnableWindow(enable);
	GetDlgItem(1010)->EnableWindow(enable);
	GetDlgItem(1012)->EnableWindow(enable && nSel > 0);
	if (!enable)
	{
		pList->SetCurSel(-1);
		pList->SetSel(-1, FALSE);
	}
	m_mediaListEnabled = enable;
}

void SegmentPropertyPage::OnAddMedia() // original name unknown
{
	CListBox *pList = (CListBox *)GetDlgItem(1009);
#line 507
	assert(pList != NULL);
	std::vector<std::string> files;
	Media_Browse(m_mediaType, &files, this);
	bool modified = false;
	CDC *pDC = pList->GetDC();
	int maxExtent = pList->GetHorizontalExtent();
	for (unsigned int i = 0; i < files.size(); i++)
	{
		pList->AddString(files[i].c_str());
		modified = true;
		CSize size;
		{ CString str(files[i].c_str()); size = pDC->GetTextExtent(str); }
		if (size.cx > maxExtent)
			maxExtent = size.cx;
	}
	pList->ReleaseDC(pDC);
	pList->SetHorizontalExtent(maxExtent);
	if (modified)
	{
		SetPageModified(true);
		pList->SetFocus();
	}
}

void SegmentPropertyPage::OnMediaSelChange() // original name unknown
{
	EnableMediaList(m_mediaListEnabled);
}

void SegmentPropertyPage::OnRemoveMedia() // original name unknown
{
	CListBox *pList = (CListBox *)GetDlgItem(1009);
#line 545
	assert(pList != NULL);
	bool modified = false;
	int nSel = pList->GetSelCount();
	if (nSel == LB_ERR)
	{
		int curSel = pList->GetCurSel();
		pList->SetCurSel(-1);
		if (curSel != LB_ERR)
		{
			pList->DeleteString(curSel);
			modified = true;
		}
	}
	else if (nSel > 0)
	{
		int *aiSel = new int[nSel];
		pList->GetSelItems(nSel, aiSel);
		pList->SetSel(-1, FALSE);
		while (nSel > 0)
		{
			nSel--;
			if (nSel > 0)
#line 578
				assert(aiSel[nSel] > aiSel[nSel - 1]);
			pList->DeleteString(aiSel[nSel]);
		}
		delete[] aiSel;
		modified = true;
	}
	EnableMediaList(m_mediaListEnabled);
	if (modified)
	{
		SetPageModified(true);
		pList->SetFocus();
	}
}

void SegmentPropertyPage::ExchangeChannel(BOOL save, int dimensions, int subGraph, FxChannel *channel, GraphEditButton *button, float *scaleMid, float *scaleHalfRange, float domainOffset, float rangeOffset) // original name unknown
{
#line 610
	assert(dimensions == 1 || dimensions == 3);
	int prevSubGraph = button->GetCurrentSubGraphIndex();
	button->SetCurrentSubGraph(subGraph);
	int keySize = dimensions + 1;
	int knotCount;
	float *keys;
	if (save)
	{
		knotCount = button->GetKnotCount();
		keys = new float[knotCount * keySize];
		for (int i = 0; i != knotCount; i++)
		{
			float *key = &keys[i * keySize];
			button->GetKnot(key, key + 1, i, dimensions);
			key[0] -= domainOffset;
			key[1] -= rangeOffset;
		}
		FxCurve_Release((FxCurve *)channel->curve);
		channel->curve = FxCurve_AllocAndCreateWithKeys(keys, dimensions, knotCount);
		delete[] keys;
		float mid = scaleMid ? *scaleMid : 1.0f;
		float halfRange = scaleHalfRange ? *scaleHalfRange : 0.0f;
		channel->scaleRange.SetRange(mid - halfRange, mid + halfRange);
	}
	else
	{
		button->ResetSubGraph();
		knotCount = FxCurve_GetKeyCount(channel->curve);
		keys = new float[knotCount * keySize];
		int returnedKeys = FxCurve_GetKeys(channel->curve, keys, dimensions, knotCount);
#line 647
		assert(returnedKeys == knotCount);
		for (int i = 0; i != knotCount; i++)
		{
			float *key = &keys[i * keySize];
			key[0] += domainOffset;
			key[1] += rangeOffset;
			button->SetKnot(key[0], key + 1, dimensions);
		}
		delete[] keys;
		if (scaleMid)
			*scaleMid = channel->scaleRange.GetValPct(0.5f);
		if (scaleHalfRange)
			*scaleHalfRange = (channel->scaleRange.mMax - channel->scaleRange.mMin) * 0.5f;
	}
	button->SetCurrentSubGraph(prevSubGraph);
}
