#pragma once

class EffectsEdDoc : public CDocument
{
	DECLARE_DYNCREATE(EffectsEdDoc)

public:
	EffectsEdDoc();
	virtual ~EffectsEdDoc();

	virtual void DeleteContents();
	virtual BOOL DoSave(LPCTSTR lpszPathName, BOOL bReplace = TRUE);
	virtual BOOL OnNewDocument();
	virtual void OnCloseDocument();
	virtual BOOL OnOpenDocument(LPCTSTR lpszPathName);
	virtual BOOL OnSaveDocument(LPCTSTR lpszPathName);
	virtual void Serialize(CArchive &ar);
	virtual void SetModifiedFlag(BOOL bModified = TRUE);
	BOOL OpenDocumentFile(LPCTSTR lpszPathName, bool checkout);
	void SetEffectModified(BOOL bModified);
	BOOL CheckWritable(const char *path);
	BOOL UnusedReturnTrue(int unused);

	BOOL m_bDocModified;
	BOOL m_bEffectModified;

	DECLARE_MESSAGE_MAP()
};

extern EffectsEdDoc *gpDocument;
