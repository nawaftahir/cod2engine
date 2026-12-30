#include "stdafx.h"
#include "../src/universal/assertive.h"
#include <string>
#include "EffectsEdShared.h"
#include "EffectsEdFormView.h"
#include "EffectsEdDoc.h"
#include "MainFrm.h"

#include "sourcesafe.h"

#include "generic_stuff.h"
#include "GfxInterface.h"
#include "MiscScene.h"

EffectsEdDoc *gpDocument;

IMPLEMENT_DYNCREATE(EffectsEdDoc, CDocument)

BEGIN_MESSAGE_MAP(EffectsEdDoc, CDocument)
END_MESSAGE_MAP()

EffectsEdDoc::EffectsEdDoc()
{
	m_bDocModified = m_bModified;
	m_bEffectModified = FALSE;
	gpDocument = this;
}

EffectsEdDoc::~EffectsEdDoc()
{
}

void EffectsEdDoc::DeleteContents()
{
	Scene_Shutdown();
	CDocument::DeleteContents();
}

BOOL EffectsEdDoc::DoSave(LPCTSTR lpszPathName, BOOL bReplace)
{
	if (gpFormView->ConfirmSave())
		return CDocument::DoSave(lpszPathName, bReplace);
	return FALSE;
}

void SourceSafe_Release(const char *path, bool modified) // original name unknown
{
	if (!*path || !SS_FunctionsAvailable())
		return;

	if (SS_IsUnderControl(path))
	{
		if (SS_IsCheckedOutByMe(path))
		{
			if (modified)
			{
				if (MessageBox(AppVars.hWnd, va("Since you've decided to lose changes on the file:\n\n\"%s\"\n\n...do you want to Undo Checkout as well?", path), "Query", MB_YESNO | MB_ICONEXCLAMATION | MB_TASKMODAL) == IDYES)
				{
					if (SS_UndoCheckOut(path))
					{
						SetStatusText("(Undo Checkout performed on map)\n");
						return;
					}
					ErrorBox("Undo Checkout failed!\n");
					return;
				}
			}
			else
			{
				if (MessageBox(AppVars.hWnd, va("Since you've finished with the file:\n\n\"%s\"\n\n...do you want to do a Check In?", path), "Query", MB_YESNO | MB_ICONEXCLAMATION | MB_TASKMODAL) == IDYES
					&& !SS_CheckIn(path))
				{
					ErrorBox("CheckIn failed!\n");
					return;
				}
			}
		}
	}
	else
	{
		if (MessageBox(AppVars.hWnd, va("File \"%s\" is not under SourceSafe control, add to database?", path), "Query", MB_YESNO | MB_ICONEXCLAMATION | MB_TASKMODAL) == IDYES)
		{
			if (SS_Add(path))
			{
				SetStatusText("(File was added to SourceSafe Ok)\n");
				return;
			}
			ErrorBox(va("Error adding file \"%s\" to SourceSafe", path));
		}
	}
}

BOOL EffectsEdDoc::UnusedReturnTrue(int unused) // original name unknown
{
	return TRUE;
}

BOOL EffectsEdDoc::OnNewDocument()
{
	SourceSafe_Release(m_strPathName, IsModified() != 0);
	if (CDocument::OnNewDocument())
	{
		Gfx_Init();
		return TRUE;
	}
	return FALSE;
}

void EffectsEdDoc::OnCloseDocument()
{
	SourceSafe_Release(m_strPathName, IsModified() != 0);
	CDocument::OnCloseDocument();
}

BOOL EffectsEdDoc::CheckWritable(const char *path) // original name unknown
{
	if (SS_FunctionsAvailable())
	{
		if (SS_IsUnderControl(path))
		{
			if (SS_IsCheckedOut(path))
			{
				if (!SS_IsCheckedOutByMe(path))
				{
					int count;
					CString user;
					if (SS_ListCheckOuts(path, &user, &count))
					{
						ErrorBox(va("File \"%s\" is checked out by:\n\n%s\n... so you can't save over it...\n\n... so you can't compile...\n\nTough luck matey!....(bwahahahaha!!!!!)", path, (const char *)user));
						return FALSE;
					}
				}
				else
				{
					SetStatusText("(You own this file under SourceSafe)\n");
				}
			}
			else
			{
				if (MessageBox(AppVars.hWnd, va("The file \"%s\"\n\n...needs to be checked out so I can save over it\n\nProceed? ('No' will abort the save)", path), "Query", MB_YESNO | MB_ICONEXCLAMATION | MB_TASKMODAL) == IDYES)
				{
					if (SS_CheckOut(path))
					{
						SetStatusText("(File checked out ok)\n");
					}
					else
					{
#line 296
						assert(0);
						SetStatusText("(Error during file checkout, aborting save\n");
						return FALSE;
					}
				}
				else
				{
					SetStatusText("(Checkout cancelled, aborting save\n");
					return FALSE;
				}
			}
		}
		else
		{
			SetStatusText("(This file is not under SourceSafe control)\n");
		}
	}

checkAttributes:
	DWORD attributes = GetFileAttributes(path);
	if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY))
	{
		if (SS_TestConnection())
		{
			if (MessageBox(AppVars.hWnd, va("The file \"%s\" is write-protected, but probably not because of SourceSafe, just as a safety thing.\n\n(Tell me if you believe this is wrong -Ste)\n\nDo you want me to un-writeprotect it so you can save over it? ('No' will abort the save)", path), "Query", MB_YESNO | MB_ICONEXCLAMATION | MB_TASKMODAL) == IDYES)
			{
				if (!SetFileAttributes(path, attributes & ~FILE_ATTRIBUTE_READONLY))
				{
					ErrorBox("Failed to remove write protect, aborting...");
					return FALSE;
				}
			}
			else
			{
				SetStatusText("(File was not write-enabled, aborting save)");
				return FALSE;
			}
		}
		else
		{
			ErrorBox(va("The file \"%s\" is write-protected, but you don't appear to have SourceSafe set up properly on this machine, so I can't tell if the file is protected or just not checked out to you.\n\nIf you really want to edit this you'll have to write-enable it yourself (which I'm deliberately not offering to do for you here <g>)", path));
		}
	}
	return TRUE;
}

BOOL EffectsEdDoc::OpenDocumentFile(LPCTSTR lpszPathName, bool checkout) // original name unknown
{
	SourceSafe_Release(m_strPathName, IsModified() != 0);
	if (checkout && SS_FunctionsAvailable() && SS_IsUnderControl(lpszPathName))
	{
		if (SS_IsCheckedOut(lpszPathName))
		{
			if (!SS_IsCheckedOutByMe(lpszPathName))
			{
				CString user;
				int count;
				if (SS_ListCheckOuts(lpszPathName, &user, &count))
					WarningBox(va("Warning: File \"%s\" is checked out by:\n\n%s\n... so you will be unable to save", lpszPathName, (const char *)user));
			}
		}
		else if (MessageBox(AppVars.hWnd, va("The file \"%s\"\n\n...is under SourceSafe control, check it out now?", lpszPathName), "Query", MB_YESNO | MB_ICONEXCLAMATION | MB_TASKMODAL) == IDYES
			&& !SS_CheckOut(lpszPathName))
			WarningBox(va("( Problem encountered during check out of file \"%s\" )", lpszPathName));
	}
	return CDocument::OnOpenDocument(lpszPathName) != 0;
}

BOOL EffectsEdDoc::OnOpenDocument(LPCTSTR lpszPathName)
{
	return OpenDocumentFile(lpszPathName, true);
}

BOOL EffectsEdDoc::OnSaveDocument(LPCTSTR lpszPathName)
{
	if (CheckWritable(lpszPathName))
		return CDocument::OnSaveDocument(lpszPathName);
	return FALSE;
}

void EffectsEdDoc::Serialize(CArchive &ar)
{
	if (ar.IsStoring())
	{
		std::string text;
		GetEffectPlay()->Unparse(&text);
		ar.Write(text.data(), text.length());
	}
	else
	{
		char relPath[1024];
		CString path = ar.GetFile()->GetFilePath();

		if (!MakeGameRelativePath(path.LockBuffer(), relPath))
		{
			WarningBox("Cannot load effect from outside default game path");
			AfxThrowUserException();
		}
		path.UnlockBuffer();
		Gfx_Init();
		AppVars.loadingEffect = true;
		if (!GetEffectPlay()->LoadEffect(relPath))
		{
			AppVars.loadingEffect = false;
			WarningBox(va("Couldn't load effect '%s'.", (const char *)path));
			AfxThrowUserException();
		}
		AppVars.loadingEffect = false;
	}
}

void EffectsEdDoc::SetModifiedFlag(BOOL bModified)
{
	m_bDocModified = bModified;
	CDocument::SetModifiedFlag(bModified || m_bEffectModified);

	CString title = GetTitle();
	int len = title.GetLength();
	BOOL starred = len > 2 && title[len - 2] == ' ' && title[len - 1] == '*';
	if (starred != IsModified())
	{
		if (starred)
			title.Delete(len - 2, 2);
		else
			title += " *";
		SetTitle(title);
	}
}

void EffectsEdDoc::SetEffectModified(BOOL bModified) // original name unknown
{
	m_bEffectModified = bModified;
	CDocument::SetModifiedFlag(m_bDocModified || bModified);

	CString title = GetTitle();
	int len = title.GetLength();
	BOOL starred = title[len - 2] == ' ' && title[len - 1] == '*';
	if (starred != IsModified())
	{
		if (starred)
			title.Delete(len - 2, 2);
		else
			title += " *";
		SetTitle(title);
	}
}
