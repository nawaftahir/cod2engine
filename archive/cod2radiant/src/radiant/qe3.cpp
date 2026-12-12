#include "stdafx.h"
#include "PrefsDlg.h"
#include <stdlib.h>
#include <string.h>
#include "../src/universal/assertive.h"
#include <stdio.h>
#include <sys/stat.h>
#include <direct.h>
#include <time.h>
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/com_files.h"
#include "../src/universal/dvar.h"
#include "../src/universal/q_shared.h"

// 0x0046cb10 (111 B)
char *AllocMaterialString(const char *str)
{
#line 23
	assert(str);
	size_t size = strlen(str) + 1;
	char *copy = new char[size];
	memcpy(copy, str, size);
	return copy;
}


// 0x0046cb80: game path of a file name, relative names are put under basepath
char *ExpandReletivePath(const char *name)
{
	static char temp[1024];
	if (name && *name)
	{
		if (*name == '/' || *name == '\\')
			return (char *)name;
		sprintf(temp, "%s/%s", ValueForKey(g_qeglobals.d_project_entity, "basepath"), name);
		return temp;
	}
	return 0;
}




typedef float vec3_t[3];



















// 0x0046cbd0 (139 B)
bool DoesFileExist(const char *pBuff, long &lSize)
{
	CFile file;
	if (file.Open(pBuff, CFile::modeRead | CFile::shareDenyNone))
	{
		lSize += (long)file.GetLength();
		file.Close();
		return true;
	}
	return false;
}



// 0x0046cc60 (694 B): Map_Snapshot
void Map_Snapshot(void)
{
	CString strMsg;
	CString strOrgPath, strOrgFile;
	ExtractPath_and_Filename(currentmap, strOrgPath, strOrgFile);
	if (strOrgPath.GetLength() > 0 && strOrgPath[strOrgPath.GetLength() - 1] != '\\')
		strOrgPath += '\\';
	strOrgPath += "snapshots";
	bool bGo = true;
	struct _stat Stat;
	if (_stat(strOrgPath, &Stat) == -1)
	{
		bGo = (_mkdir(strOrgPath) != -1);
	}
	if (strOrgPath.GetLength() > 0 && strOrgPath[strOrgPath.GetLength() - 1] != '\\')
		strOrgPath += '\\';
	if (bGo)
	{
		int nCount = 0;
		long lSize = 0;
		CString strNewPath = strOrgPath;
		strNewPath += strOrgFile;
		CString strFile;
		while (bGo)
		{
			strFile.Format("%s.%i", strNewPath, nCount);
			bGo = DoesFileExist(strFile, lSize);
			nCount++;
		}
		Map_SaveFile(strFile.GetBuffer(0), false);
		SetWindowText(g_qeglobals.d_hwndMain, currentmap);
		if (lSize > 12 * 1024 * 1024)
		{
			Sys_Printf("The snapshot files in the [%s] directory total more than 4 megabytes. You might consider cleaning the directory up.", strOrgPath);
		}
	}
	else
	{
		strMsg.Format("Snapshot save failed.. unabled to create directory\n%s", strOrgPath);
		g_pParentWnd->MessageBox(strMsg);
	}
}

// 0x0046cf20 (396 B): QE_CheckAutoSave
void QE_CheckAutoSave(void)
{
	static clock_t s_start;
	clock_t now;

	now = clock();

	if (modified != 1 || !s_start)
	{
		s_start = now;
		return;
	}

	if (now - s_start > (CLOCKS_PER_SEC * 60 * g_PrefsDlg.m_nAutoSave))
	{
		if (g_PrefsDlg.m_bAutoSave)
		{
			CString strMsg = g_PrefsDlg.m_bSnapShots ? "Autosaving snapshot..." : "Autosaving...";
			Sys_Printf(strMsg.GetBuffer(0));
			Sys_Printf("\n");
			SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)strMsg.GetBuffer(0));

			if (g_PrefsDlg.m_bSnapShots && stricmp(currentmap, "unnamed.map") != 0)
			{
				Map_Snapshot();
			}
			else
			{
				Map_SaveFile(ValueForKey(g_qeglobals.d_project_entity->epairs, "autosave"), false);
			}

			SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Autosaving...Saved.");
			modified = 2;
		}
		else
		{
			Sys_Printf("Autosave skipped...\n");
			SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Autosave skipped...");
		}
		s_start = now;
	}
}

// 0x0046d0b0
// Q3 QE3.CPP BuildShortPathName
int BuildShortPathName(const char *pPath, char *pBuffer, int nBufferLen)
{
	char *pFile = NULL;
	int nResult = GetFullPathNameA(pPath, nBufferLen, pBuffer, &pFile);
	nResult = GetShortPathNameA(pPath, pBuffer, nBufferLen);
	if (nResult == 0)
		strcpy(pBuffer, pPath);
	return nResult;
}


extern "C" {
}

qeglobals_t g_qeglobals;
// Q3 g_pPathFixups
const char *projectPathKeys[3] = { "basepath", "autosave", "mapspath" };





// 0x0046d0f0 (159 B)
void Load_Defs(const char *folder, const char *ext)
{
	int numFiles;
	char path[1024];
	char **files = FS_ListFiles(folder, ext, FS_LIST_PURE_ONLY, &numFiles, 10);
	Sys_Printf("Scanning AI types folder: %s/*%s\n", folder, ext);
	for (int i = 0; i < numFiles; i++)
	{
		sprintf(path, "%s\\%s", folder, files[i]);
		Init_ScanFiles(path, 1);
	}
	if (files)
		FS_FreeFileList(files, 10);
}

// 0x0046d190 (503 B)
void Init_ScanWeapons(const char *folder)
{
	char displayName[1024];
	char name[1024];
	char def[1024];
	char path[1024];
	char model[64];
	int numFiles;
	char *buf;
	const char *tag = "WEAPONFILE";
	int len = strlen(tag);
	char **files = FS_ListFiles(folder, "", FS_LIST_PURE_ONLY, &numFiles, 10);
	for (int i = 0; i < numFiles; i++)
	{
		const char *file = files[i];
		sprintf(path, "%s\\%s", folder, file);
		Sys_Printf("ScanWeapon: %s\n", path);
		if (FS_ReadFile(path, (void **)&buf) > len && !strncmp(buf, tag, len))
		{
			const char *info = buf + len;
			if (!strchr(info, '"') && !strchr(info, ';'))
			{
				Com_sprintf(name, sizeof(name), "weapon_%s", file);
				strcpy(displayName, Info_ValueForKey(info, "displayName"));
				strcpy(model, Info_ValueForKey(info, "worldModel"));
				sprintf(def, "/*QUAKED %s (.3 .3 1) (-16 -16 -16) (16 16 16) SUSPENDED SPIN - RESPAWN\ndefaultmdl=\"%s\"\n%s\nInternal(script) name:%s\n\"count\" - Specifies a specific amount of ammo to include with the weapon. Amount is capped to ammo max.", name, model, displayName, path);
				eclass_t *e = Eclass_InitFromText(def);
				if (e)
					Eclass_InsertAlphabetized(&eclass, e);
			}
		}
		FS_FreeFile(buf);
	}
	if (files)
		FS_FreeFileList(files, 10);
}

// 0x0046d390
void ScanWeapAiFiles(void)
{
	Sys_Printf("Scanning single player weapons: %s/*\n", "weapons/sp");
	Init_ScanWeapons("weapons/sp");
	Sys_Printf("Scanning multiplayer weapons: %s/*\n", "weapons/mp");
	Init_ScanWeapons("weapons/mp");
}

// 0x0046d3d0 (674 B)
int QE_LoadProject(const char *projectfile)
{
	char path[1024];
	void *data;

	Sys_Printf("QE_LoadProject (%s)\n", projectfile);
	{
		void *file;
		if (LoadFileNoCrash(projectfile, &file) == -1)
			return 0;
		data = file;
	}
	g_strProject = projectfile;
	{
		const char *buf = (const char *)data;
		Com_BeginParseSession(projectfile);
		g_qeglobals.d_project_entity = ParseEntity(&buf, 4, true);
	}
	Com_EndParseSession();
	free(data);
	if (!g_qeglobals.d_project_entity)
		QE_Error("Couldn't parse %s", projectfile);
	g_PrefsDlg.m_strLastProject = projectfile;

	for (int i = 0; i < 3; i++)
	{
		const char *value = ValueForKey(g_qeglobals.d_project_entity->epairs, projectPathKeys[i]);
		if (value[0] != '\\' && value[0] != '/' && GetFullPathName(value, sizeof(path), path, 0))
			SetKeyValue(g_qeglobals.d_project_entity, projectPathKeys[i], path);
	}

	Texture_FreeAll();
	Renderer_Unload();
	Engine_Shutdown();

	Engine_Init(
		ValueForKey(g_qeglobals.d_project_entity->epairs, "basepath"),
		ValueForKey(g_qeglobals.d_project_entity->epairs, "game"),
		ValueForKey(g_qeglobals.d_project_entity->epairs, "basegame"));
	R_BeginRegistrationInternal();
	LoadMaterialNames();
	g_qeglobals.activeMaterial = 0;
	g_qeglobals.activeTexdef = 0;
	g_qeglobals.d_texelScale = 0.25f;
	g_qeglobals.d_texturewin.texdef.radMat = Texture_GetHandle("$default");
	Load_Materials();
	Eclass_InitForSourceDirectory(ValueForKey(g_qeglobals.d_project_entity->epairs, "entitypath"));
	Load_Defs("aitype", "gsc");
	Load_Defs("maps/mp/gametypes", "gsc");
	ScanWeapAiFiles();



	FillClassList();
	Map_New();
	FillTextureMenu();
	return 1;
}

// 0x0046d680: writes the project entity key/values
int QE_SaveProject(const char *file)
{
	FILE *f = fopen(file, "w+");
	if (!f)
		QE_Error("Could not open project file!");
	fprintf(f, "{\n");
	for (epair_t *ep = g_qeglobals.d_project_entity->epairs; ep; ep = ep->next)
	{
		const char *value = ep->value;
		Project_WriteQuotedString(ep->key, f);
		fputc(' ', f);
		Project_WriteQuotedString(value, f);
		fputc('\n', f);
	}
	fprintf(f, "}\n");
	fclose(f);
	return 1;
}

// 0x0046d710 (257 B): link target numbers of a "linkTo" string, at most 5 distinct, -1 terminated
void Map_ParseLinkList(LinkList *out, const char *linkTo)
{
	bool atStart = true;
	int count = 0;

	out->full = false;
	for (unsigned int i = 0; i < strlen(linkTo); i++)
	{
#line 411
		assert(linkTo[i]);
		if (linkTo[i] == ' ')
		{
			atStart = true;
			continue;
		}
		if (!atStart)
			continue;
		int id = atoi(linkTo + i);
		int j;
		for (j = 0; j < count; j++)
		{
			if (out->id[j] == id)
				goto next;
		}
		out->id[count++] = id;
		atStart = false;
		if (count >= 5)
		{
			out->full = true;
			break;
		}
next:;
	}
	out->id[count] = -1;
	out->size = count;
}


// 0x0046d820 (648 B): link entity e0 to entity e1 through script_linkTo/script_linkName
#line 451
void Script_Link(entity_t *e0, entity_t *e1)
{
	LinkList links;
	char buf[32];
	int linkName;
	int i;

	if (Entity_RemoveScriptLink(e0, e1))
		return;
	if (Entity_RemoveScriptLink(e1, e0))
		return;
	const char *name = ValueForKey(e1, "script_linkName");
	if (name && *name)
		linkName = atoi(ValueForKey(e1, "script_linkName"));
	else
	{
		int highest = 0;
		for (entity_t *e = entities.next; e != &entities; e = e->next)
		{
			const char *n = ValueForKey(e, "script_linkName");
			if (n && *n)
			{
				int id = atoi(n);
				if (id > highest)
					highest = id;
			}
		}
		linkName = highest + 1;
	}
	sprintf(buf, "%i", linkName);
	SetKeyValue(e1, "script_linkName", buf);
	const char *newName = ValueForKey(e1, "script_linkName");
	const char *linkTo = ValueForKey(e0, "script_linkTo");
	if (!linkTo || !*linkTo)
	{
		SetKeyValue(e0, "script_linkTo", newName);
		return;
	}
	Map_ParseLinkList(&links, linkTo);
	if (links.full)
		Sys_Printf("Exceeded maximum links\n");
	for (i = 0; i < links.size; i++)
	{
		if (links.id[i] == linkName)
			goto linked;
	}
	links.id[links.size] = linkName;
	links.size++;
linked:
































	assert(links.size > 0);
	sprintf(buf, "%i", links.id[0]);
	for (i = 1; i < links.size; i++)
		strcat(buf, va(" %i", links.id[i]));
	SetKeyValue(e0, "script_linkTo", buf);
}

// 0x0046dab0 (389 B): drop the link from src to dst, true when it existed
bool Entity_RemoveScriptLink(entity_t *src, entity_t *dst)
{
	LinkList links;
	int kept[32];
	int keptCount;
	char buf[32];
	int i;

	const char *linkTo = ValueForKey(src, "script_linkTo");
	if (!linkTo || !*linkTo)
		return false;
	const char *name = ValueForKey(dst, "script_linkName");
	if (!name || !*name)
		return false;
	int id = atoi(name);
	Map_ParseLinkList(&links, linkTo);
	for (i = 0; i < links.size; i++)
	{
		if (links.id[i] != id)
			continue;
		keptCount = 0;
		for (i = 0; i < links.size; i++)
		{
			if (links.id[i] != id)
				kept[keptCount++] = links.id[i];
		}
		if (keptCount == 0)
		{
			SetKeyValue(src, "script_linkTo", "");
			return true;
		}
		sprintf(buf, "%i", kept[0]);
		for (i = 1; i < keptCount; i++)
			strcat(buf, va(" %i", kept[i]));
		SetKeyValue(src, "script_linkTo", buf);
		return true;
	}
	return false;
}

// 0x0046dc40 (382 B)
extern "C" void SetViewToEntity(void)
{
	if (g_qeglobals.d_select_count != 1)
		return;
	entityInst_t *inst = g_qeglobals.d_select_order[0]->owner;
	if (inst == world_entity)
	{
		SendMessage(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Can't connect to the world.");
		Sys_Printf("Can't connect to the world.\n");
		MessageBeep(MB_ICONASTERISK);
		return;
	}
	entity_t *e = inst->def;
	char *target = ValueForKey(e->epairs, "target");
	if (!target || !*target)
		return;
	entity_t *t;
	for (t = entities.next; t != &entities; t = t->next)
	{
		if (!strcmp(target, ValueForKey(t->epairs, "targetname")))
			goto found;
	}
	return;
found:
	if (!t)
		return;
	float *org = g_pParentWnd->m_pCamWnd->m_Camera.origin;
	org[0] = e->origin[0];
	org[1] = e->origin[1];
	org[2] = e->origin[2];
	vec3_t dir;
	dir[0] = t->origin[0] - e->origin[0];
	dir[1] = t->origin[1] - e->origin[1];
	dir[2] = t->origin[2] - e->origin[2];
	vec3_t angles;
	vectoangles(dir, angles);
	g_pParentWnd->m_pCamWnd->m_Camera.angles[0] = angles[0];
	g_pParentWnd->m_pCamWnd->m_Camera.angles[1] = angles[1];
	g_pParentWnd->m_pCamWnd->m_Camera.angles[2] = angles[2];
	g_pParentWnd->m_pCamWnd->m_Camera.angles[0] *= -1;
	g_nUpdateBits |= 3;
}



// 0x0046ddc0 (511 B): ConnectEntities
void ConnectEntities(void)
{
	entity_t *e1, *e2, *e;
	const char *target;
	char newtarget[32];

	if (g_qeglobals.d_select_count != 2)
	{
		SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Must have two brushes selected.");
		Sys_Printf("Must have two brushes selected.\n");
		MessageBeep(0x40);
		return;
	}

	if (g_qeglobals.d_select_order[0]->owner == world_entity || g_qeglobals.d_select_order[1]->owner == world_entity)
	{
		SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Can't connect to the world.");
		Sys_Printf("Can't connect to the world.\n");
		MessageBeep(0x40);
		return;
	}

	e1 = g_qeglobals.d_select_order[0]->owner->def;
	e2 = g_qeglobals.d_select_order[1]->owner->def;

	if (e1 == e2)
	{
		SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Brushes are from same entity.");
		MessageBeep(0x40);
		return;
	}

	target = ValueForKey(e1->epairs, "target");
	if (target && target[0])
	{
		strcpy(newtarget, target);
	}
	else
	{
		target = ValueForKey(e2->epairs, "targetname");
		if (target && target[0])
		{
			strcpy(newtarget, target);
		}
		else
		{
			int maxtarget = 0;
			for (e = entities.next; e != &entities; e = e->next)
			{
				const char *tn = ValueForKey(e->epairs, "targetname");
				if (tn && tn[0])
				{
					int i = atoi(tn + 4);
					if (i > maxtarget)
						maxtarget = i;
				}
			}
			sprintf(newtarget, "auto%i", maxtarget + 1);
		}
	}

	SetKeyValue(e1, "target", newtarget);
	SetKeyValue(e2, "targetname", newtarget);
	Sys_UpdateWindows(3);
	if (!g_PrefsDlg.m_bLinkSelect)
		Select_Deselect(true);
	Select_Brush(g_qeglobals.d_select_order[1], true, true, false);
}

// 0x0046dfc0 (253 B): ConnectLinkEntities
void LinkSelectedEntities(void)
{
	entity_t *e1, *e2;

	if (g_qeglobals.d_select_count != 2)
	{
		SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Must have two entities selected.");
		Sys_Printf("Must have two entities selected.\n");
		MessageBeep(0x40);
		return;
	}

	if (g_qeglobals.d_select_order[0]->owner == world_entity || g_qeglobals.d_select_order[1]->owner == world_entity)
	{
		SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Can't connect to the world.");
		Sys_Printf("Can't connect to the world.\n");
		MessageBeep(0x40);
		return;
	}

	e1 = g_qeglobals.d_select_order[0]->owner->def;
	e2 = g_qeglobals.d_select_order[1]->owner->def;

	if (e1 == e2)
	{
		SendMessage(g_qeglobals.d_hwndStatus, WM_USER + 1, 0, (LPARAM)"Brushes are from same entity.");
		MessageBeep(0x40);
		return;
	}

	Script_Link(e1, e2);
	Sys_UpdateWindows(3);
	if (!g_PrefsDlg.m_bLinkSelect)
		Select_Deselect(true);
	Select_Brush(g_qeglobals.d_select_order[1], true, true, false);
}

// 0x0046e0c0
int QE_SingleBrush(bool bQuiet)
{
	if (selected_brushes.next == &selected_brushes || selected_brushes.next->next != &selected_brushes)
	{
		if (!bQuiet)
			Sys_Printf("Error: you must have a single brush selected\n");
		return 0;
	}
	if (selected_brushes.next->owner->def->eclass->fixedsize)
	{
		if (!bQuiet)
			Sys_Printf("Error: you cannot manipulate fixed size entities\n");
		return 0;
	}
	return 1;
}

// 0x0046e120 (61 B)
void QE_Init(void)
{
	g_qeglobals.d_gridsize = 8;
	g_qeglobals.d_showgrid = 1;
	Z_Init();
}

// 0x0046e160: backslashes to slashes
void QE_ConvertDOSToUnixName(char *dst, const char *src)
{
	while (*src)
	{
		if (*src == '\\')
			*dst = '/';
		else
			*dst = *src;
		dst++;
		src++;
	}
	*dst = 0;
}

int g_numbrushes;
int g_numentities;
char com_token[1024];
int com_eof;



// 0x0046e180 (250 B)
void QE_CountBrushesAndUpdateStatusBar(void)
{
	static int s_didonce;
	static int s_lastentitycount;
	static int s_lastbrushcount;

	g_numbrushes = 0;
	g_numentities = 0;
	if (active_brushes.next)
	{
		brush_t *next;
		for (brush_t *b = active_brushes.next; b && b != &active_brushes; b = next)
		{
			next = b->next;
			if (b->faces)
			{
#line 859
				assert(b->owner->def == b->def->owner);
				if (!b->owner->def->eclass->fixedsize)
					g_numbrushes++;
				else
					g_numentities++;
			}
		}
	}
	if (g_numbrushes != s_lastbrushcount || g_numentities != s_lastentitycount || !s_didonce)
	{
		Sys_UpdateStatusBar();
		s_lastbrushcount = g_numbrushes;
		s_lastentitycount = g_numentities;
		s_didonce = 1;
	}
}

// 0x0046e280 (229 B)
char *COM_Parse(char *data)
{
	int c;
	int len = 0;
	com_token[0] = 0;

	if (!data)
		return 0;

skipwhite:
	while ((c = *data) <= ' ')
	{
		if (c == 0)
		{
			com_eof = 1;
			return 0;
		}
		data++;
	}

	if (c == '/' && data[1] == '/')
	{
		while (*data && *data != '\n')
			data++;
		goto skipwhite;
	}

	if (c == '\"')
	{
		data++;
		do
		{
			c = *data++;
			if (c == '\"')
			{
				com_token[len] = 0;
				return data;
			}
			com_token[len] = c;
			len++;
		} while (1);
	}

	if (c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || c == ':')
	{
		com_token[len] = c;
		len++;
		com_token[len] = 0;
		return data + 1;
	}

	do
	{
		com_token[len] = c;
		data++;
		len++;
		c = *data;
		if (c == '{' || c == '}' || c == ')' || c == '(' || c == '\'' || c == ':')
			break;
	} while (c > 32);

	com_token[len] = 0;
	return data;
}

// 0x0046e370 (124 B)
int ParseCommandLine(char *cmdLine, char **argv, int maxArgs)
{
	int argc = 1;
	argv[0] = "CoD2Radiant";
	if (!cmdLine)
		return argc;
	while (argc < maxArgs)
	{
		while (*cmdLine <= ' ' || *cmdLine > '~')
		{
			if (!*cmdLine)
				return argc;
			cmdLine++;
		}
		if (*cmdLine == '"')
		{
			cmdLine++;
			argv[argc++] = cmdLine;
			while (*cmdLine != '"')
			{
				if (!*cmdLine)
					return argc;
				cmdLine++;
			}
		}
		else
		{
			argv[argc++] = cmdLine;
			while (*cmdLine > ' ' && *cmdLine <= '~')
				cmdLine++;
			if (!*cmdLine)
				return argc;
		}
		*cmdLine++ = 0;
	}
	return argc;
}

// 0x0046e3f0
int ParseHex(const char *s)
{
	int n = 0;
	for (const char *p = s; *p; p++)
	{
		n <<= 4;
		if (*p >= '0' && *p <= '9')
			n += *p - '0';
		else if (*p >= 'a' && *p <= 'f')
			n += *p - 'a' + 10;
		else if (*p >= 'A' && *p <= 'F')
			n += *p - 'A' + 10;
		else
			QE_Error("Bad hex number: %s", s);
	}
	return n;
}

// 0x0046e460: decimal, $hex or 0xhex
int ParseNum(const char *s)
{
	if (*s == '$')
		return ParseHex(s + 1);
	if (s[0] == '0' && s[1] == 'x')
		return ParseHex(s + 2);
	return atol(s);
}

