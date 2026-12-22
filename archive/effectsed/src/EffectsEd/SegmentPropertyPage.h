#pragma once
#include <map>
#include <string>
#include <vector>
#include "SXButton.h"
#include "../src/EffectsCore/FxTemplate.h"
#include "../src/EffectsCore/CEffectSegment.h"

class SegmentPropertySheet;
class NumRangeEdit;
class Spin;

// one spin edit registered by a page, keyed by its control id
struct SegmentSpinInfo
{
	SegmentSpinInfo() {}
	NumRangeEdit *edit;
	Spin *spin;
	int decimals;
	float scale;
	int min;
	int max;
	int accelCount;
	int accels;
};

// base of every effect segment property page
class SegmentPropertyPage : public CPropertyPage
{
	DECLARE_DYNCREATE(SegmentPropertyPage)

public:
	SegmentPropertyPage(UINT nIDTemplate);
	SegmentPropertyPage();
	virtual ~SegmentPropertyPage();

	virtual BOOL OnInitDialog();
	virtual BOOL OnKillActive();
	virtual void SetPageModified(bool modified);
	virtual void SetSegment(CEffectSegment *segment);
	virtual void SetSheet(SegmentPropertySheet *sheet);
	virtual void ExchangePrimitive(bool save);

	void SetAxisLabels(int axisNames, int idX, int idY, int idZ);
	void SetMediaType(int value);
	void EnableMediaList(int enable);
	void SaveMediaHandles(MediaHandles *handles);
	void LoadMediaHandles(MediaHandles *handles);
	void ExchangeChannel(BOOL save, int dimensions, int subGraph, FxChannel *channel, class GraphEditButton *button, float *scaleMid, float *scaleHalfRange, float domainOffset, float rangeOffset);
	void AddSpinEdit(int id, int decimals, float scale, int min, int max, int accelCount, int accels);
	void ExchangeMediaList(CDataExchange *pDX);
	void InitMediaButtons();
	void ShowSpinEdit(int id, bool show, bool enable);

	CEffectSegment *m_segment;
	PrimitiveTemplate *m_prim;
	SegmentPropertySheet *sheet;
	std::map<int, SegmentSpinInfo> m_spins;
	int m_hasMediaList;
	int m_mediaType;
	CSXButton m_button0;
	CSXButton m_button1;
	CSXButton m_button2;
	std::vector<std::string> m_files;
	int m_mediaListEnabled;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);

	afx_msg void OnControlChanged();
	afx_msg void OnGraphChanged(NMHDR *pNMHDR, LRESULT *pResult);
	afx_msg void OnMediaSelChange();
	afx_msg void OnRemoveMedia();
	afx_msg void OnAddMedia();
	DECLARE_MESSAGE_MAP()
};

void AFXAPI DDV_MinMax(CDataExchange *pDX, int nIDC, float minValue, float maxValue, const char *minText, const char *maxText);
void AFXAPI DDV_NonNegative(CDataExchange *pDX, int nIDC, float value);
void AFXAPI DDV_NonNegativeInt(CDataExchange *pDX, int nIDC, float value);
void AFXAPI DDV_NoLessThan(CDataExchange *pDX, int nIDC, float value, float minValue);
extern const char *g_axisNames[2][3];
