#pragma once

class CEffectSegment;
class SegmentPropertySheet;

// right-hand pane that hosts the property sheet of the selected segment
class EffectsEdFormView : public CFormView
{
	DECLARE_DYNCREATE(EffectsEdFormView)

public:
	EffectsEdFormView();
	virtual ~EffectsEdFormView();

	void RestoreActivePage();
	bool ShowSegment(CEffectSegment *seg, bool force);
	bool ApplyChanges();
	bool ConfirmPlay();
	bool ConfirmSave();

	int m_activePage;
	SegmentPropertySheet *m_sheet;

protected:
	virtual void DoDataExchange(CDataExchange *pDX);
	virtual void OnUpdate(CView *pSender, LPARAM lHint, CObject *pHint);
	afx_msg void OnApply();
	afx_msg void OnRevert();
	DECLARE_MESSAGE_MAP()
};

extern EffectsEdFormView *gpFormView;
