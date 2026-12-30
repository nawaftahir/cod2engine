#include "stdafx.h"
#include "ssauto.h"
#include "../src/universal/assertive.h"

#include "generic_stuff.h"
#include "MainFrm.h"

static const IID IID_IVSSVersion = { 0x2a0de0e9, 0x2e9f, 0x11d0, { 0x92, 0x36, 0x00, 0xaa, 0x00, 0xa1, 0xeb, 0x95 } };
static const IID IID_IVSSCheckout = { 0x783cd4e6, 0x9d54, 0x11cf, { 0xb8, 0xee, 0x00, 0x60, 0x8c, 0xc9, 0xa7, 0x1f } };
static const IID IID_IVSSDatabase = { 0x783cd4e2, 0x9d54, 0x11cf, { 0xb8, 0xee, 0x00, 0x60, 0x8c, 0xc9, 0xa7, 0x1f } };
int sourcesafe_unreferenced = 0; // original name unknown
bool g_ssEnabled = false;
static IClassFactory *g_ssFactory = NULL;
static IVSSDatabase *g_ssDatabase = NULL;
static BSTR g_ssBstrIni = NULL;
static BSTR g_ssBstrUser = NULL;
static BSTR g_ssBstrPassword = NULL;
static BSTR g_ssBstrProject = NULL;
static bool g_ssStayOpen = false;
CString s_ssIni;
CString s_ssProject;

void SS_StatusReady() // original name unknown
{
	SetStatusText("Ready\n");
}

void SS_SetEnabled(bool enabled) // original name unknown
{
	g_ssEnabled = enabled;
}

BSTR StringToBSTR(const char *str)
{
	bool allocated = false;
	wchar_t *wide;
	int len = MultiByteToWideChar(CP_ACP, 0, str, -1, NULL, 0);

	if (len != 1)
	{
		wide = new wchar_t[len];
		allocated = true;
		if (!MultiByteToWideChar(CP_ACP, 0, str, -1, wide, len))
			ErrorBox(va("StringToBSTR: Error converting \"%s\" to BSTR", str));
	}
	else
	{
		wide = L"";
	}

	BSTR result = SysAllocString(wide);
	if (wide && allocated)
		delete wide;
	return result;
}

void SS_EmptyStub() // original name unknown
{
}

void SS_GetSettings(bool *enabled, CString *ini, CString *project) // original name unknown
{
	*enabled = g_ssEnabled;
	*ini = s_ssIni;
	*project = s_ssProject;
}

void SS_StripFilename(CString &path) // original name unknown
{
	path.Replace("\\", "/");
	int slash = path.ReverseFind('/');
	if (slash >= 0)
		path = path.Left(slash);
}

const char *BSTRToString(BSTR wide) // original name unknown
{
	static CString s;
	char c;

	s.Empty();
	const char *p = (const char *)wide;
	do
	{
		c = *p;
		p += 2;
		s += va("%c", c);
	} while (c);
	return s;
}

const char *FilenameToProjectName(const char *filename, bool quiet)
{
	static CString s;

	s = filename;
	s.Replace("\\", "/");
	int pos = s.Find("/effects/");
	if (pos >= 0)
	{
		s = s.Mid(pos + 1);
		s.Insert(0, va("%s", (const char *)s_ssProject));
		return s;
	}
	if (!quiet)
		ErrorBox(va("SourceSafe: FilenameToProjectName(): Failed to convert \"%s\" to SS path", filename));
	return NULL;
}

void SS_Status(const char *msg) // original name unknown
{
	CString s(msg);
	s.Insert(0, "SourceSafe: ");
	SetStatusText(va("%s\n", (const char *)s));
}

bool _Open(bool quiet)
{
	static bool s_opened = false;
	CLSID clsid;

	if (g_ssStayOpen)
		return true;
	if (!s_opened)
		s_opened = true;
	SS_Status("Opening...");
	bool ok = false;
	g_ssBstrIni = StringToBSTR(s_ssIni);
	g_ssBstrUser = SysAllocString(L"");
	g_ssBstrPassword = SysAllocString(L"");
	g_ssBstrProject = StringToBSTR(s_ssProject);
	CoInitialize(NULL);
	if (CLSIDFromProgID(L"SourceSafe", &clsid) == S_OK)
	{
		if (CoGetClassObject(clsid, CLSCTX_ALL, NULL, IID_IClassFactory, (void **)&g_ssFactory) == S_OK)
		{
			if (g_ssFactory->CreateInstance(NULL, IID_IVSSDatabase, (void **)&g_ssDatabase) == S_OK)
			{
				if (g_ssDatabase->Open(g_ssBstrIni, g_ssBstrUser, g_ssBstrPassword) == S_OK)
				{
					if (g_ssDatabase->put_CurrentProject(g_ssBstrProject) == S_OK)
					{
						g_ssStayOpen = true;
						ok = true;
					}
					else if (!quiet)
						ErrorBox(va("SourceSafe: Failed to set current project to \"%s\"", (const char *)s_ssProject));
				}
				else if (!quiet)
					ErrorBox(va("SourceSafe: Failed during open of INI file \"%s\"", (const char *)s_ssIni));
			}
			else if (!quiet)
				ErrorBox("SourceSafe: Failed to create a database instance");
		}
		else if (!quiet)
			ErrorBox("SourceSafe: Failed to get ClassFactory interface");
	}
	else if (!quiet)
		ErrorBox("SourceSafe: Failed to get CLSID (GUID)");
	SetStatusText("Ready\n");
	return ok;
}

void _Close()
{
	if (g_ssStayOpen)
		return;
	SS_Status("Closeing...");
	if (g_ssDatabase)
	{
		g_ssDatabase->Release();
		g_ssDatabase = NULL;
	}
	if (g_ssFactory)
	{
		g_ssFactory->Release();
		g_ssFactory = NULL;
	}
	CoUninitialize();
	SysFreeString(g_ssBstrIni);
	g_ssBstrIni = NULL;
	SysFreeString(g_ssBstrUser);
	g_ssBstrUser = NULL;
	SysFreeString(g_ssBstrPassword);
	g_ssBstrPassword = NULL;
	SysFreeString(g_ssBstrProject);
	g_ssBstrProject = NULL;
	SetStatusText("Ready\n");
}

int _ListVersions(IVSSDatabase *db, const char *project, CString *out)
{
	IVSSItem *item;
	IVSSVersions *versions;
	IUnknown *unknown;
	IEnumVARIANT *enumerator;
	IVSSVersion *version;
	VARIANT var;
	ULONG fetched;
	BSTR bstr;
	long number;
	char action[200];
	char user[200];

	SS_Status("ListVersions...");
	int count = 0;
	*out = "";
	BSTR spec = StringToBSTR(project);
	if (db->get_VSSItem(spec, 0, &item) == S_OK)
	{
		if (item->get_Versions(0, &versions) == S_OK)
		{
			if (versions->_NewEnum(&unknown) == S_OK)
			{
				if (SUCCEEDED(unknown->QueryInterface(IID_IEnumVARIANT, (void **)&enumerator)))
				{
					item->get_Spec(&bstr);
					WideCharToMultiByte(CP_ACP, 0, bstr, -1, action, 200, NULL, NULL);
					do
					{
						enumerator->Next(1, &var, &fetched);
						if (!fetched)
							break;
						if (SUCCEEDED(var.pdispVal->QueryInterface(IID_IVSSVersion, (void **)&version)))
						{
							version->get_Action(&bstr);
							WideCharToMultiByte(CP_ACP, 0, bstr, -1, action, 200, NULL, NULL);
							version->get_Username(&bstr);
							WideCharToMultiByte(CP_ACP, 0, bstr, -1, user, 200, NULL, NULL);
							version->get_VersionNumber(&number);
							if (!strnicmp(action, "labeled", 7))
								*out += va("%s by user %s\n", action, user, number);
							else
								*out += va("%s by user %s  (Ver. %ld)\n", action, user, number);
							count++;
							version->Release();
						}
						else
						{
							ErrorBox(va("SourceSafe: _ListVersions(): Failed in QueryInterface(IID_IVSSVersion) for file \"$s\"", project));
						}
						var.pdispVal->Release();
					} while (fetched && count < 40);
					enumerator->Release();
				}
				else
				{
					ErrorBox(va("SourceSafe: _ListVersions(): Failed in QueryInterface(IID_IEnumVARIANT) for file \"$s\"", project));
				}
				unknown->Release();
			}
			else
			{
				ErrorBox(va("SourceSafe: _ListVersions(): Failed in _NewEnum() for file \"$s\"", project));
			}
			versions->Release();
		}
		else
		{
			ErrorBox(va("SourceSafe: _ListVersions(): Failed in get_Versions() for file \"$s\"", project));
		}
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _ListVersions(): Failed in get_VSSItem() for file \"$s\"", project));
	}
	SysFreeString(spec);
	if (count >= 40)
		*out += va("\n\n(History list capped to %d entries)", 40);
	SetStatusText("Ready\n");
	return count;
}

int _ListCheckOuts(IVSSDatabase *db, const char *project, CString *out, const char *username)
{
	IVSSItem *item;
	IVSSCheckouts *checkouts;
	IUnknown *unknown;
	IEnumVARIANT *enumerator;
	IVSSCheckout *checkout;
	VARIANT var;
	ULONG fetched;
	BSTR bstr;
	char spec[200];
	char user[200];

	SS_Status("ListCheckOuts...");
	int count = -1;
	*out = "";
	BSTR bstrSpec = StringToBSTR(project);
	if (db->get_VSSItem(bstrSpec, 0, &item) == S_OK)
	{
		if (item->get_Checkouts(&checkouts) == S_OK)
		{
			if (checkouts->_NewEnum(&unknown) == S_OK)
			{
				if (SUCCEEDED(unknown->QueryInterface(IID_IEnumVARIANT, (void **)&enumerator)))
				{
					item->get_Spec(&bstr);
					WideCharToMultiByte(CP_ACP, 0, bstr, -1, spec, 200, NULL, NULL);
					do
					{
						enumerator->Next(1, &var, &fetched);
						if (!fetched)
							break;
						if (SUCCEEDED(var.pdispVal->QueryInterface(IID_IVSSCheckout, (void **)&checkout)))
						{
							checkout->get_Username(&bstr);
							WideCharToMultiByte(CP_ACP, 0, bstr, -1, user, 200, NULL, NULL);
							*out += va("%s\n", user);
							if (username)
							{
								if (!stricmp(user, username))
									count = 1;
							}
							else if (count == -1)
								count = 1;
							else
								count++;
							checkout->Release();
						}
						else
						{
							ErrorBox(va("SourceSafe: _ListCheckOuts(): Failed in QueryInterface(IID_IVSSCheckout) for file \"$s\"", project));
						}
						var.pdispVal->Release();
					} while (fetched);
					enumerator->Release();
				}
				else
				{
					ErrorBox(va("SourceSafe: _ListCheckOuts(): Failed in QueryInterface(IID_IEnumVARIANT) for file \"$s\"", project));
				}
				unknown->Release();
			}
			else
			{
				ErrorBox(va("SourceSafe: _ListCheckOuts(): Failed in _NewEnum() for file \"$s\"", project));
			}
			checkouts->Release();
		}
		else
		{
			ErrorBox(va("SourceSafe: _ListCheckOuts(): Failed in get_Checkouts() for file \"$s\"", project));
		}
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _ListCheckOuts(): Failed in get_VSSItem() for file \"$s\"", project));
	}
	SysFreeString(bstrSpec);
	SetStatusText("Ready\n");
	return count;
}

bool _IsCheckedOut(IVSSDatabase *db, const char *project)
{
	IVSSItem *item;

	SS_Status("Is checked out?...");
	bool result = false;
	BSTR spec = StringToBSTR(project);
	if (db->get_VSSItem(spec, 0, &item) == S_OK)
	{
		long status;
		if (item->get_IsCheckedOut(&status) == S_OK)
			result = status != 0;
		else
			ErrorBox(va("SourceSafe: Error during _IsCheckedOut() for file \"%s\"", project));
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _IsCheckedOut(): Error during get_VSSItem() for file \"%s\"", project));
	}
	SysFreeString(spec);
	SetStatusText("Ready\n");
	return result;
}

bool _CheckOut(IVSSDatabase *db, const char *project, const char *filename)
{
	IVSSItem *item;

	SS_Status("Check Out...");
	bool ok = false;
	BSTR spec = StringToBSTR(project);
	BSTR comment = SysAllocString(L"");
	if (db->get_VSSItem(spec, 0, &item) == S_OK)
	{
		BSTR local = StringToBSTR(filename);
		if (item->Checkout(comment, local, 0) == S_OK)
			ok = true;
		else
			ErrorBox(va("SourceSafe: Error during _CheckOut() for file \"%s\"", project));
		SysFreeString(local);
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _CheckOut(): Error during get_VSSItem() for file \"%s\"", project));
	}
	SysFreeString(comment);
	SysFreeString(spec);
	SetStatusText("Ready\n");
	return ok;
}

bool _Add(IVSSDatabase *db, const char *project, const char *filename)
{
	IVSSItem *item;
	IVSSItem *added;

	SS_Status("Add...");
	bool ok = false;
	BSTR spec = StringToBSTR(project);
	BSTR comment = SysAllocString(L"");
	CString dir(project);
	dir.Replace("/", "\\");
	SS_StripFilename(dir);
	dir.Replace("\\", "/");
	BSTR bstrDir = StringToBSTR(dir);
	CString path;
	CString rest = dir;
	while (rest.GetLength())
	{
		CString parent = path;
		CString name;
		int slash = rest.Find("/");
		if (slash >= 0)
		{
			name = rest.Left(slash);
		}
		else
		{
			name = rest;
			rest = "";
		}
		path += path.IsEmpty() ? "" : "/";
		path += name;
		rest = rest.Mid(slash + 1);
		if (path != "$")
		{
			BSTR bstrPath = StringToBSTR(path);
			if (db->get_VSSItem(bstrPath, 0, &item) != S_OK)
			{
				BSTR bstrParent = StringToBSTR(parent);
				if (db->get_VSSItem(bstrParent, 0, &item) == S_OK)
				{
					BSTR bstrName = StringToBSTR(name);
					if (item->NewSubproject(bstrName, comment, &added) != S_OK)
					{
						ErrorBox(va("SS_Add(): Error creating subproject \"%s\" in \"%s\"!", (const char *)name, (const char *)parent));
						break;
					}
					SysFreeString(bstrName);
				}
				SysFreeString(bstrParent);
			}
			SysFreeString(bstrPath);
		}
	}
	if (db->get_VSSItem(bstrDir, 0, &item) == S_OK)
	{
		BSTR local = StringToBSTR(filename);
		if (item->Add(local, comment, 0, &added) == S_OK)
		{
			added->Release();
			ok = true;
		}
		else
		{
			ErrorBox(va("SourceSafe: Error during _Add() for file \"%s\"", project));
		}
		SysFreeString(local);
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _CheckIn(): Error during get_VSSItem() for file \"%s\"", project));
	}
	SysFreeString(comment);
	SysFreeString(spec);
	SetStatusText("Ready\n");
	return ok;
}

bool _CheckIn(IVSSDatabase *db, const char *project, const char *filename)
{
	IVSSItem *item;

	SS_Status("Check In...");
	bool ok = false;
	BSTR spec = StringToBSTR(project);
	BSTR comment = SysAllocString(L"");
	if (db->get_VSSItem(spec, 0, &item) == S_OK)
	{
		BSTR local = StringToBSTR(filename);
		if (item->Checkin(comment, local, 0) == S_OK)
			ok = true;
		else
			ErrorBox(va("SourceSafe: Error during _CheckIn() for file \"%s\"", project));
		SysFreeString(local);
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _CheckIn(): Error during get_VSSItem() for file \"%s\"", project));
	}
	SysFreeString(comment);
	SysFreeString(spec);
	SetStatusText("Ready\n");
	return ok;
}

bool _UndoCheckOut(IVSSDatabase *db, const char *project)
{
	IVSSItem *item;

	SS_Status("Undo Check out...");
	bool ok = false;
	BSTR spec = StringToBSTR(project);
	BSTR comment = SysAllocString(L"");
	if (db->get_VSSItem(spec, 0, &item) == S_OK)
	{
		BSTR local = SysAllocString(L"");
		if (item->UndoCheckout(local, 0) == S_OK)
			ok = true;
		else
			ErrorBox(va("SourceSafe: Error during _UndoCheckOut() for file \"%s\"", project));
		SysFreeString(local);
		item->Release();
	}
	else
	{
		ErrorBox(va("SourceSafe: _UndoCheckOut(): Error during get_VSSItem() for file \"%s\"", project));
	}
	SysFreeString(comment);
	SysFreeString(spec);
	SetStatusText("Ready\n");
	return ok;
}

bool SS_FunctionsAvailable()
{
	bool result = false;
	if (g_ssEnabled)
	{
		if (_Open(true))
			result = true;
		_Close();
	}
	return result;
}

bool SS_TestConnection() // original name unknown
{
	CWaitCursor wait;
	bool enabled = g_ssEnabled;
	g_ssEnabled = true;
	bool ok = false;
	if (_Open(true))
		ok = true;
	_Close();
	g_ssEnabled = enabled;
	return ok;
}

void SS_Shutdown() // original name unknown
{
	g_ssStayOpen = false;
	_Close();
}

void SS_SetIni(const char *ini) // original name unknown
{
	if (g_ssEnabled && s_ssIni.CompareNoCase(ini))
	{
		g_ssStayOpen = false;
		_Close();
	}
	s_ssIni = ini;
	g_ssEnabled = s_ssIni.GetLength() && s_ssProject.GetLength();
}

void SS_SetProject(const char *project) // original name unknown
{
	if (g_ssEnabled && s_ssProject.CompareNoCase(project))
	{
		g_ssStayOpen = false;
		_Close();
	}
	s_ssProject = project;
	g_ssEnabled = s_ssIni.GetLength() && s_ssProject.GetLength();
}

bool SS_IsUnderControl(const char *filename) // original name unknown
{
	CWaitCursor wait;
	IVSSItem *item;
	bool result = false;
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, true);
		if (project)
		{
			if (_Open(false))
			{
				SS_Status("Checking if item is under control");
				BSTR spec = StringToBSTR(project);
				if (g_ssDatabase->get_VSSItem(spec, 0, &item) == S_OK)
				{
					item->Release();
					result = true;
				}
				SysFreeString(spec);
				SetStatusText("Ready\n");
			}
			_Close();
		}
	}
	return result;
}

bool SS_Add(const char *filename)
{
	CWaitCursor wait;
	bool ok = false;
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false) && _Add(g_ssDatabase, project, filename))
				ok = true;
			_Close();
		}
	}
	return ok;
}

bool SS_CheckIn(const char *filename) // original name unknown
{
	CWaitCursor wait;
	bool ok = false;
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false) && _CheckIn(g_ssDatabase, project, filename))
				ok = true;
			_Close();
		}
	}
	return ok;
}

bool SS_CheckOut(const char *filename) // original name unknown
{
	CWaitCursor wait;
	bool ok = false;
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false) && _CheckOut(g_ssDatabase, project, filename))
				ok = true;
			_Close();
		}
	}
	return ok;
}

bool SS_UndoCheckOut(const char *filename) // original name unknown
{
	CWaitCursor wait;
	bool ok = false;
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false) && _UndoCheckOut(g_ssDatabase, project))
				ok = true;
			_Close();
		}
	}
	return ok;
}

bool SS_IsCheckedOut(const char *filename) // original name unknown
{
	CWaitCursor wait;
	bool result = false;
#line 1009
	assert(SS_FunctionsAvailable());
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false) && _IsCheckedOut(g_ssDatabase, project))
				result = true;
			_Close();
		}
	}
	return result;
}

bool SS_IsCheckedOutByMe(const char *filename)
{
	CWaitCursor wait;
	BSTR user;
	bool result = false;
#line 1040
	assert(SS_FunctionsAvailable());
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false))
			{
				SS_Status("Is checked out by me?");
				CString checkouts;
				if (g_ssDatabase->get_UserName(&user) == S_OK)
				{
					if (_ListCheckOuts(g_ssDatabase, project, &checkouts, BSTRToString(user)) == 1)
						result = true;
				}
				else
				{
					ErrorBox("SourceSafe: SS_IsCheckedOutByMe(): Failed in get_UserName()");
				}
				SetStatusText("Ready\n");
			}
			_Close();
		}
	}
	return result;
}

bool SS_ListVersions(const char *filename, CString *out) // original name unknown
{
	CWaitCursor wait;
	bool result = false;
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false) && _ListVersions(g_ssDatabase, project, out))
				result = true;
			_Close();
		}
	}
	return result;
}

bool SS_ListCheckOuts(const char *filename, CString *out, int *count) // original name unknown
{
	CWaitCursor wait;
	bool result = false;
#line 1110
	assert(SS_FunctionsAvailable());
	if (SS_FunctionsAvailable())
	{
		const char *project = FilenameToProjectName(filename, false);
		if (project)
		{
			if (_Open(false))
			{
				*count = _ListCheckOuts(g_ssDatabase, project, out, NULL);
				if (*count != -1)
					result = true;
			}
			_Close();
		}
	}
	return result;
}
