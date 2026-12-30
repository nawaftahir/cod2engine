#include "stdafx.h"
#include "MediaBrowser.h"
#include "../src/EffectsCore/EffectPlay.h"
#include "../src/universal/assertive.h"

#include "shader.h"
#include "MediaStore.h"
#include "generic_stuff.h"

extern char gamedir[];

static const char s_gfxPrefix[] = "/gfx_";

struct MediaTypeInfo
{
	bool stripSubdir;
	const char *subdir;
	const char *title;
	const char *filter;
};

static MediaTypeInfo s_mediaTypeInfo[3] =
{
	{ false, "materials/", "Choose Materials", "Material Files (*.)|*.|All Files (*.*)|*.*||" },
	{ false, "xmodels/", "Choose Models", "All Files (*.*)|*.*||" },
	{ true, "effects/", "Choose Effects", "Effects Files (*.efx)|*.efx|All Files (*.*)|*.*||" },
};

void Media_Browse(int type, std::vector<std::string> *pList, CWnd *pParent)
{
	pList->clear();
	if (type == 0)
	{
		CMediaBrowserDlg dlg(pParent);
		dlg.m_pList = pList;
		dlg.DoModal();
	}
	else
	{
		char fileBuf[2048];
		char relPath[2048];
		CFileDialog dlg(TRUE, NULL, NULL, OFN_ALLOWMULTISELECT | OFN_NOCHANGEDIR | OFN_HIDEREADONLY, s_mediaTypeInfo[type].filter, pParent);
#line 79
		assert(g_bGamedirValid);
		CString initDir;
		if (g_bGamedirValid)
		{
			initDir = gamedir;
			initDir += s_mediaTypeInfo[type].subdir;
			initDir.Replace("/", "\\");
			dlg.m_ofn.lpstrInitialDir = initDir;
		}
		dlg.m_ofn.lpstrTitle = s_mediaTypeInfo[type].title;
		fileBuf[0] = '\0';
		dlg.m_ofn.lpstrFile = fileBuf;
		dlg.m_ofn.nMaxFile = sizeof(fileBuf);
		if (dlg.DoModal() == IDOK)
		{
			POSITION pos = dlg.GetStartPosition();
			while (pos != NULL)
			{
				CString path = dlg.GetNextPathName(pos);
				if (s_mediaTypeInfo[type].stripSubdir)
					path.Replace(s_mediaTypeInfo[type].subdir, "");
				MakeGameRelativePath(path.LockBuffer(), relPath);
				path.UnlockBuffer();
				pList->push_back(std::string(relPath));
			}
		}
	}
}

CMediaBrowserDlg::CMediaBrowserDlg(CWnd *pParent) // original name unknown
	: CDialog(0xb8, pParent)
{
	m_showAll = FALSE;
}

void CMediaBrowserDlg::DoDataExchange(CDataExchange *pDX)
{
	DDX_Control(pDX, 0x49c, m_list);
	DDX_Check(pDX, 0x4d8, m_showAll);
}

BEGIN_MESSAGE_MAP(CMediaBrowserDlg, CDialog)
	ON_BN_CLICKED(0x49d, OnNoMedia)
	ON_BN_CLICKED(0x49e, OnPreview)
	ON_LBN_DBLCLK(0x49c, OnOK)
	ON_BN_CLICKED(0x4d8, OnShowAll)
END_MESSAGE_MAP()

void CMediaBrowserDlg::OnNoMedia()
{
	EndDialog(0x49d);
}

void CMediaBrowserDlg::FillList() // original name unknown
{
	m_list.ResetContent();
	Material_RewindNames();
	for (const char *name = Material_GetNextName(); name != NULL; name = Material_GetNextName())
	{
		if (m_showAll || !strncmp(name, s_gfxPrefix, 5))
			m_list.AddString(name);
	}
}

BOOL CMediaBrowserDlg::OnInitDialog()
{
	CDialog::OnInitDialog();
	FillList();
	return TRUE;
}

void CMediaBrowserDlg::OnCancel()
{
	int h;
	memset(&h, 0, sizeof(h));
	GetEffectPlay()->SetPreviewMaterial(h);
	GetEffectPlay()->SetPreviewing(0);
	CDialog::OnCancel();
}

void CMediaBrowserDlg::OnShowAll() // original name unknown
{
	UpdateData(TRUE);
	FillList();
}

void CMediaBrowserDlg::OnPreview() // original name unknown
{
	int count = m_list.GetSelCount();
	CString text;
	int handle = 0;

	if (count == LB_ERR)
	{
		int sel = m_list.GetCurSel();
		if (sel != LB_ERR)
		{
			m_list.GetText(sel, text);
			handle = Media_Register(text, 0);
		}
	}
	else if (count > 0)
	{
		int *sels = new int[count];
		m_list.GetSelItems(count, sels);
		m_list.GetText(sels[0], text);
		handle = Media_Register(text, 0);
		delete[] sels;
	}
	if (handle)
	{
		GetEffectPlay()->SetPreviewMaterial(handle);
		GetEffectPlay()->SetPreviewing(1);
	}
}

void CMediaBrowserDlg::OnOK()
{
	int count = m_list.GetSelCount();
	CString text;

	if (count == LB_ERR)
	{
		int sel = m_list.GetCurSel();
		if (sel != LB_ERR)
		{
			m_list.GetText(sel, text);
			m_pList->push_back(std::string(text));
		}
	}
	else if (count > 0)
	{
		int *sels = new int[count];
		m_list.GetSelItems(count, sels);
		for (int i = 0; i < count; i++)
		{
			m_list.GetText(sels[i], text);
			m_pList->push_back(std::string(text));
		}
		delete[] sels;
	}

	GetEffectPlay()->SetPreviewMaterial(0);
	GetEffectPlay()->SetPreviewing(0);
	CDialog::OnOK();
}
