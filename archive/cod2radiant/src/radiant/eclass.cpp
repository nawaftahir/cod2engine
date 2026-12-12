#include "stdafx.h"
#include <string.h>
#include <stdio.h>
#include "../src/universal/assertive.h"
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/com_files.h"
#include "../src/xanim/xanim_public.h"

#define eclass_assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }







eclass_t *eclass = NULL;
eclass_t *eclass_bad = NULL;
eclass_t *g_modelClasses = NULL;
char *debugname;
struct XModel;
#include "refexport.h"





// 0x00462ff0: frees the entities of a model entry, model in edi
void Eclass_FreeEntityList(entitymodel_t *model)
{
#line 35
	assert(model->entities.next);
	while (model->entities.next != (entity_t *)&model->entities)
	{
		entity_t *e = model->entities.next;
#line 39
		eclass_assert1(e->refCount == 1);
		for (brushdef_t *b = e->brushes.onext; b != &e->brushes; b = b->onext)
			b->refCount--;
		e->refCount--;
		EntityDef_Free(e);
	}
	model->entities.next = 0;
}

// 0x004630c0
void Eclass_CheckEntities(eclass_t *ec)
{
	entitymodel_t *model = ec->model;
	while (model)
	{
		entitymodel_t *next = model->next;
		if (model->entities.next)
		{
			Eclass_FreeEntityList(model);
#line 61
			eclass_assert1(model->entities.next == NULL);
		}
		delete model;
		model = next;
	}
	delete[] ec->modelpath;
	delete[] ec->defaultmdl;
	delete[] ec->name;
	delete[] ec->comments;
	delete ec;
}

// 0x00463170
void CleanEntityList(eclass_t *&pList)
{
	while (pList)
	{
		eclass_t *pTemp = pList->next;
		Eclass_CheckEntities(pList);
		pList = pTemp;
	}
	pList = 0;
}

// 0x004631a0
void CleanUpEntities()
{
	CleanEntityList(eclass);
	CleanEntityList(g_modelClasses);
	if (eclass_bad)
	{
		delete[] eclass_bad->name;
		delete[] eclass_bad->comments;
		delete eclass_bad;
		eclass_bad = 0;
	}
}

// 0x00463240: entity list of the model entry in *pm, loaded from path
bool Eclass_RealizeModel(entitymodel_t **pm, const char *path)
{
	entity_t *list = (entity_t *)&(*pm)->entities;
	list->prev = list->next = list;
	if (!Map_LoadEntities(path, list))
	{
		list->prev = list->next = 0;
		return false;
	}
	for (entity_t *e = list->next; e != list; e = e->next)
	{
		e->refCount++;
#line 126
		eclass_assert1(e->refCount == 1);
		for (brushdef_t *b = e->brushes.onext; b != &e->brushes; b = b->onext)
		{
			b->refCount++;
			BrushDef_Build(b, 1, false);



		}
	}
	return true;
}

// 0x00463310
void Model_load(const char *name, entitymodel_t **model)
{
	if (!strnicmp(name, "xmodel", 6) && (name[6] == '/' || name[6] == '\\'))
	{
		Sys_Printf("Loading model %s...", name);
		(*model)->handle = re.R_RegisterModel(name);
#line 145
		assert((*model)->handle);
		if (!XModelBad((XModel *)(*model)->handle))
		{
			Sys_Printf(" successful.\n");
			return;
		}
	}
	Sys_Printf(" failed.\n");
}

// 0x004633d0
void Prefab_Load(const char *file, entitymodel_t **model)
{
	CString path;
	Sys_Printf("Loading prefab %s...", file);
	path = ValueForKey(g_qeglobals.d_project_entity, "mapspath");
	if (path.GetLength() > 0 && path.GetAt(path.GetLength() - 1) != '\\')
		path += '\\';
	path += file;
	if (Eclass_RealizeModel(model, path))
	{
		Sys_Printf(" successful.\n");
		return;
	}
	Sys_Printf(" failed.\n");
}

// 0x004634f0
void Model_FreeMapModels(void)
{
	eclass_t **link = &eclass;
	eclass_t *e = eclass;
	while (e)
	{
		if (e->model)
		{
			*link = e->next;
			Eclass_CheckEntities(e);
		}
		else
			link = &e->next;
		e = *link;
	}
	CleanEntityList(g_modelClasses);
}

// 0x00463560
void Eclass_FreeModel(eclass_t *target)
{
	eclass_t *ec = g_modelClasses;
	eclass_t **link = &g_modelClasses;
	while (ec != target)
	{
#line 210
		assert(ec);
		link = &ec->next;
		ec = ec->next;
	}
	*link = ec->next;

	entitymodel_t *m = target->model;
	while (m)
	{
		entitymodel_t *next = m->next;
		if (m->entities.next)
		{
			entity_t *e = m->entities.next;
			entity_t *sentinel = (entity_t *)&m->entities;
			for (; e != sentinel; e = e->next)
			{
#line 223
				eclass_assert1(e->refCount >= 2);
				e->refCount--;
				for (brushdef_t *b = e->brushes.onext; b != &e->brushes; b = b->onext)
				{
#line 227
					eclass_assert1(b->refCount >= 2);
					b->refCount--;
				}
			}
			m->entities.next = 0;
		}
		delete m;
		m = next;
	}
	delete[] target->modelpath;
	delete[] target->defaultmdl;
	delete[] target->name;
	delete[] target->comments;
	delete target;
}


// 0x00463710
void setSpecialLoad(eclass_t *e, const char *pWhat, char *&p)
{
	CString str = e->comments;
	int n = str.Find(pWhat);
	if (n >= 0)
	{
		char *pText = e->comments + n + strlen(pWhat);
		if (*pText == '\"')
			pText++;

		str = "";
		while (*pText != '\"' && *pText != '\0')
		{
			str += *pText;
			pText++;
		}
		if (str.GetLength() > 0)
			p = AllocMaterialString(str);
	}
}

// 0x00463860
eclass_t *Eclass_InitFromText(char *text)
{
	char *t;
	int len;
	int r, i;
	char parms[256], *p;
	eclass_t *e;

	e = new eclass_t;
	memset(e, 0, sizeof(*e));

	text += strlen("/*QUAKED ");

	text = COM_Parse(text);
	e->name = new char[strlen(com_token) + 1];
	strcpy(e->name, com_token);
	debugname = e->name;
	e->color[0] = 1.0f; e->color[1] = 1.0f; e->color[2] = 1.0f;
	e->color[3] = 1.0f;
	r = sscanf(text, " (%g %g %g)", &e->color[0], &e->color[1], &e->color[2]);
	if (r != 3)
		return e;
	e->texdef.radMat = Texture_GetHandle("$opaque");
	e->texdef.scale[0] = (float)e->texdef.radMat->size[0] * 0.25f;
	e->texdef.scale[1] = (float)e->texdef.radMat->size[1] * 0.25f;

	while (*text != ')')
	{
		if (!*text)
			return e;
		text++;
	}
	text++;

	text = COM_Parse(text);
	if (com_token[0] == '(')
	{
		e->fixedsize = 1;
		r = sscanf(text, "%f %f %f) (%f %f %f)", &e->mins[0], &e->mins[1], &e->mins[2],
			&e->maxs[0], &e->maxs[1], &e->maxs[2]);
		if (r != 6)
			return e;

		for (i = 0; i < 2; i++)
		{
			while (*text != ')')
			{
				if (!*text)
					return e;
				text++;
			}
			text++;
		}
	}

	p = parms;
	while (*text && *text != '\n')
		*p++ = *text++;
	*p = 0;
	text++;

	p = parms;
	for (i = 0; i < 8; i++)
	{
		p = COM_Parse(p);
		if (!p)
			break;
		strcpy(e->flagnames[i], com_token);
	}

	for (t = text; t[0] && !(t[0] == '*' && t[1] == '/'); t++)
		;

	len = t - text;
	e->comments = new char[len + 1];
	memcpy(e->comments, text, len);
	e->comments[len] = 0;

	setSpecialLoad(e, "defaultmdl=", e->defaultmdl);
	setSpecialLoad(e, "model=", e->modelpath);

	e->nShowFlags = 0;
	if (stricmp(e->name, "worldspawn"))
		e->nShowFlags |= 2;
	if (!stricmp(e->name, "light"))
		e->nShowFlags |= 1;
	else if (!stricmp(e->name, "path"))
		e->nShowFlags |= 4;
	else if (!stricmp(e->name, "misc_model"))
		e->nShowFlags |= 8;
	else if (!stricmp(e->name, "script_model"))
		e->nShowFlags |= 8;
	else if (!stricmp(e->name, "script_vehicle"))
		e->nShowFlags |= 8;
	else if (!stricmp(e->name, "misc_prefab"))
		e->nShowFlags |= 0x10;
	else if (!stricmp(e->name, "trigger_radius"))
		e->nShowFlags |= 0x40;
	else if (!stricmp(e->name, "trigger_disk"))
		e->nShowFlags |= 0x80;
	else if (!strncmp(e->name, "node_", 5))
		e->nShowFlags |= 0x20;

	return e;
}

// 0x00463bf0: model entries from the ';' separated modelpath
void Eclass_LoadModel(eclass_t *e)
{
	CStringList list(10);
	if (!e->model)
	{
		e->model = new entitymodel_t;
		memset(e->model, 0, sizeof(entitymodel_t));
	}
	char *copy = AllocMaterialString(e->modelpath);
	for (char *tok = strtok(copy, ";\0"); tok; tok = strtok(0, ";\0"))
		list.AddTail(tok);
	entitymodel_t *model = e->model;
	for (int i = 0; i < list.GetCount(); i++)
	{
		if (e->nShowFlags & 0x10)
			Prefab_Load((const char *)list.GetAt(list.FindIndex(i)), &model);
		else
			Model_load((const char *)list.GetAt(list.FindIndex(i)), &model);
		model->next = new entitymodel_t;
		model = model->next;
		memset(model, 0, sizeof(entitymodel_t));
	}
	delete[] copy;
	delete[] e->modelpath;
	e->modelpath = 0;
}































// 0x00463d60 (221 B)
#line 433
bool Eclass_hasModel(eclass_t *e)
{
	assert(e);
	if (e->modelpath)
	{
		Eclass_LoadModel(e);
		eclass_assert1(e->modelpath == NULL);
	}
	if (!e->model)
		return false;
	if (e->model->handle && !XModelBad((XModel *)e->model->handle))
		return true;
	return e->model->entities.next != NULL ? true : false;
}


// 0x00463e40
void Eclass_InsertAlphabetized(eclass_t **head, eclass_t *e)
{
	eclass_t *s = *head;
	if (!s)
	{
		*head = e;
		return;
	}
	if (stricmp(e->name, s->name) < 0)
	{
		e->next = s;
		*head = e;
		return;
	}
	for (;;)
	{
		if (!s->next || stricmp(e->name, s->next->name) < 0)
		{
			e->next = s->next;
			s->next = e;
			return;
		}
		s = s->next;
	}
}

// 0x00463e90
void Eclass_Insert(eclass_t *e)
{
	Eclass_InsertAlphabetized(&eclass, e);
}

#include <io.h>
CString strDefFile;
// Q3 eclass.cpp order
int parsing_single = false;
int eclass_found;
eclass_t *eclass_e;

// 0x00463ea0: scan one file for /*QUAKED blocks, from disk or from the paks
void Init_ScanFiles(const char *filename, int fromPaks)
{
	int size;
	char *data;
	eclass_t *e;
	int i;
	char temp[1024];

	QE_ConvertDOSToUnixName(temp, filename);
	if (strstr(temp, "/.#"))
	{
		Sys_Printf("IngoringFile: %s\n", temp);
		return;
	}
	Sys_Printf("ScanFile: %s\n", temp);
	if (fromPaks)
		size = FS_ReadFile(filename, (void **)&data);
	else
		size = LoadFile(filename, (void **)&data);
	eclass_found = 0;
	for (i = 0; i < size; i++)
	{
		if (!strncmp(data + i, "/*QUAKED", 8))
		{
			if (g_bBuildList)
			{
				CString strDef = "";
				int j = i;
				while (1)
				{
					strDef += *(data + j);
					if (*(data + j) == '/' && *(data + j - 1) == '*')
						break;
					j++;
				}
				strDef += "\r\n\r\n\r\n";
				strDefFile += strDef;
			}
			e = Eclass_InitFromText(data + i);
			if (e)
				Eclass_InsertAlphabetized(&eclass, e);
			else
				printf("Error parsing: %s in %s\n", debugname, filename);
			eclass_e = e;
			eclass_found = 1;
			if (parsing_single)
				break;
		}
	}
	if (fromPaks)
		FS_FreeFile(data);
	else
		free(data);
}

// 0x00464170
void Eclass_InitForSourceDirectory(char *path)
{
	struct _finddata_t fileinfo;
	char buf[1024];
	char filebase[1024];
	char temp[1024];
	char filename[1024];
	char tail[1024];
	int handle;
	char *s;

	QE_ConvertDOSToUnixName(temp, path);
	Sys_Printf("Eclass_InitForSourceDirectory: %s\n", temp);
	strcpy(filebase, path);
	s = filebase + strlen(filebase) - 1;
	while (*s != '\\' && *s != '/' && s != filebase)
		s--;
	*s = 0;
	CleanUpEntities();
	eclass = NULL;
	if (g_bBuildList)
		strDefFile = "// THIS FILE IS AUTOGENERATED, DO NOT MODIFY \n\n";
	handle = _findfirst(path, &fileinfo);
	if (handle != -1)
	{
		do
		{
			sprintf(filename, "%s\\%s", filebase, fileinfo.name);
			Init_ScanFiles(filename, 0);
		} while (_findnext(handle, &fileinfo) != -1);
		_findclose(handle);
	}
	if (!strstr(path, ".def"))
	{
		strcpy(buf, path);
		int i = (int)strlen(buf) - 1;
		while (i > 0 && buf[i] != '/' && buf[i] != '\\')
			i--;
		if (i > 0)
		{
			strcpy(tail, buf + i);
			buf[i] = 0;
			strcat(buf, "_mp");
			strcat(buf, tail);
			QE_ConvertDOSToUnixName(temp, buf);
			Sys_Printf("AdditionalSourceDirectory: %s\n", temp);
			strcpy(filebase, buf);
			s = filebase + strlen(filebase) - 1;
			while (*s != '\\' && *s != '/' && s != filebase)
				s--;
			*s = 0;
			handle = _findfirst(buf, &fileinfo);
			if (handle != -1)
			{
				do
				{
					sprintf(filename, "%s\\%s", filebase, fileinfo.name);
					Init_ScanFiles(filename, 0);
				} while (_findnext(handle, &fileinfo) != -1);
				_findclose(handle);
			}
			strcpy(buf, path);
			i = (int)strlen(buf);
			int seen = 0;
			i--;
			for (; i > 0; i--)
			{
				if (buf[i] == '/' || buf[i] == '\\')
				{
					if (seen)
						break;
					seen = 1;
				}
			}
			if (i > 0)
			{
				strcpy(tail, buf + i);
				buf[i] = 0;
				strcat(buf, "/b");
				strcat(buf, tail + 1);
				{
					const char *src = buf;
					char *dst = temp;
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
				Sys_Printf("AdditionalSourceDirectory: %s\n", temp);
				strcpy(filebase, buf);
				s = filebase + strlen(filebase) - 1;
				while (*s != '\\' && *s != '/' && s != filebase)
					s--;
				*s = 0;
				handle = _findfirst(buf, &fileinfo);
				if (handle != -1)
				{
					do
					{
						sprintf(filename, "%s\\%s", filebase, fileinfo.name);
						Init_ScanFiles(filename, 0);
					} while (_findnext(handle, &fileinfo) != -1);
					_findclose(handle);
				}
			}
		}
	}
	if (g_bBuildList)
	{
		CFile file;
		if (file.Open("newdefs.def", CFile::modeCreate | CFile::modeWrite))
		{
			file.Write(strDefFile.GetBuffer(0), strDefFile.GetLength());
			file.Close();
		}
	}
	eclass_bad = Eclass_InitFromText("/*QUAKED UNKNOWN_CLASS (0 0.5 0) ?");
}

// 0x00464770
eclass_t *Eclass_ForName(const char *name, int hasBrushes)
{
	eclass_t *e;
	char init[1024];

	if (!name)
		return eclass_bad;
	for (e = eclass; e; e = e->next)
		if (!stricmp(name, e->name))
			return e;
	if (hasBrushes)
	{
		sprintf(init, "/*QUAKED %s (0 0.5 0) ?\nNot found in source.\n", name);
		e = Eclass_InitFromText(init);
	}
	else
	{
		sprintf(init, "/*QUAKED %s (0 0.5 0) (-8 -8 -8) (8 8 8)\nNot found in source.\n", name);
		e = Eclass_InitFromText(init);
	}
	Eclass_InsertAlphabetized(&eclass, e);
	return e;
}

// 0x00464830
bool Eclass_ModelLoaded(const char *modelName)
{
#line 750
	assert(modelName);
#line 751
	assert(modelName[0]);
	for (eclass_t *e = g_modelClasses; e; e = e->next)
	{
		if (!stricmp(modelName, e->name))
		{
#line 757
			assert(Eclass_hasModel( e ));
			return true;
		}
	}
	return false;
}

// 0x00464930
eclass_t *Eclass_ForModel(const char *name, entity_t *ent)
{
	if (!name || !strlen(name))
		return 0;
	eclass_t *e;
	for (e = g_modelClasses; e; e = e->next)
		if (!stricmp(name, e->name))
			break;
	if (e)
	{
		if ((ent->eclass->nShowFlags ^ e->nShowFlags) & 0x10)
			return 0;
#line 779
		assert(Eclass_hasModel( e ));
		ent->modelClass = e;
		return e;
	}
	re.R_DisableRendering();
	e = new eclass_t;
	memset(e, 0, sizeof(eclass_t));
	e->name = AllocMaterialString(name);
	e->modelpath = AllocMaterialString(name);
	e->nShowFlags |= ent->eclass->nShowFlags & 0x10;
	e->color[0] = e->color[2] = 0.85f;
	eclass_t *base = Eclass_ForName(name, 0);
	e->mins[0] = base->mins[0];
	e->mins[1] = base->mins[1];
	e->mins[2] = base->mins[2];
	e->maxs[0] = base->maxs[0];
	e->maxs[1] = base->maxs[1];
	e->maxs[2] = base->maxs[2];
	if (base->defaultmdl)
		e->defaultmdl = AllocMaterialString(base->defaultmdl);
	if (Eclass_hasModel(e))
	{
		Eclass_InsertAlphabetized(&g_modelClasses, e);
		ent->modelClass = e;
		re.R_EnableRendering();
		return e;
	}
	Eclass_CheckEntities(e);
	re.R_EnableRendering();
	return 0;
}
