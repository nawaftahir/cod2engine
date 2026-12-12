#include "stdafx.h"
#include "PrefsDlg.h"
#include "MainFrm.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../libs/cmdlib/cmdlib.h"
#include "../src/universal/assertive.h"
#include "../src/universal/q_shared.h"
































// from entity.cpp
#define map_assert2(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }
#define ECLASS_PREFAB 0x10
#include "refexport.h"
#define map_assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 0, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }





















float region_mins[3] = { -131072.0f, -131072.0f, -131072.0f };
float region_maxs[3] = { 131072.0f, 131072.0f, 131072.0f };




// the prefab stack: one level per entered prefab, 0x450 B each (retail 0x109fed0)
struct prefabLevel_t
{
	int dirty;
	char name[0x400]; // 0x04
	brush_t *activeNext; // 0x404
	brush_t *activePrev; // 0x408
	brush_t *selNext; // 0x40c
	brush_t *selPrev; // 0x410
	entity_t *entNext; // 0x414
	entity_t *entPrev; // 0x418
	entityInst_t *instPrev; // 0x41c
	entityInst_t *instNext; // 0x420
	brush_t *prefabInst; // 0x424
	float camOrigin[3]; // 0x428
	float camAngles[3]; // 0x434
	float xyOrigin[2]; // 0x440
	float xyScale; // 0x448
	int xyViewType; // 0x44c
};
// Q3 map.cpp globals plus the CoD2 ones, retail order
int modified;
char currentmap[1024];
brush_t active_brushes;
brush_t selected_brushes;
brush_t filtered_brushes;
entity_t entities;
entityInst_t entityInsts;

entityInst_t *world_entity = NULL;
prefabLevel_t prefabStack[16];
int region_active;
brush_t *region_sides[4];
int prefabStackLevel = 0;
bool g_bRestoreBetween = false;

void PositionView(CXYWnd *xy);
void SetViewType(CXYWnd *xy, int type);

// 0x00467df0 (28 B)
inline void NormalFileWrapper::Printf(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vfprintf(fp, fmt, args);
	va_end(args);
}

inline NormalFileWrapper::NormalFileWrapper(FILE *file) : fp(file) {}
inline AbstractFileWrapper::AbstractFileWrapper() {}
// 0x00467e10 (29 B)
void Map_SaveBetween()
{
	if (g_pParentWnd->m_pActiveXY)
	{
		g_bRestoreBetween = true;
		g_pParentWnd->m_pActiveXY->Copy();
	}
}

// 0x00467e30 (39 B)
void Map_RestoreBetween()
{
	if (g_pParentWnd->m_pActiveXY && g_bRestoreBetween)
		g_pParentWnd->m_pActiveXY->Paste();
	g_bRestoreBetween = false;
}

// 0x00467e60 (82 B)
void Map_Free()
{
	g_bRestoreBetween = false;
	if (selected_brushes.next && selected_brushes.next != &selected_brushes)
	{
		if (MessageBox(g_qeglobals.d_hwndMain, "Copy selection?", "", MB_YESNO) == IDYES)
		{
			if (g_pParentWnd->m_pActiveXY)
			{
				g_bRestoreBetween = true;
				g_pParentWnd->m_pActiveXY->Copy();
			}
		}
	}
}

// 0x00467ec0 (57 B)
bool CheckForTinyBrush(brushdef_t *b, int n, float fSize)
{
	for (int i = 0; i < 3; i++)
	{
		if (b->maxs[i] - b->mins[i] < fSize)
		{
			Sys_Printf("Possible problem brush (too small) #%i ", n);
			return true;
		}
	}
	return false;
}

// 0x00467f00 (225 B)

extern "C" void Map_BuildBrushData()
{
	if (!active_brushes.next)
		return;
	waitcursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	int n = 0;
	brush_t *b = active_brushes.next;
	while (b)
	{
		if (b == &active_brushes)
			break;
		{
			brush_t *next = b->next;
			brushdef_t *def = b->def;
			BrushDef_Build((brushdef_t *)def, false, false);



			if (b->def->faces == 0)
			{
				Brush_Free(b);
				Sys_Printf("Removed degenerate brush\n");
			}
			else if (g_PrefsDlg.m_bCleanTiny)
			{
				bool tiny = CheckForTinyBrush(b->def, n, g_PrefsDlg.m_fTinySize);
				n++;
				if (tiny)
				{
					Brush_Free(b);
					Sys_Printf("Removed degenerate brush\n");
				}
			}
			b = next;
		}
	}
	if (waitcursor)
	{
		SetCursor(waitcursor);
		waitcursor = NULL;
	}
}

// 0x00467ff0 (55 B)
entity_t *Map_FindClass(const char *classname)
{
	for (entity_t *e = entities.next; e != &entities; e = e->next)
	{
		if (KeyValueEquals(e, "classname", classname))
			return e;
	}
	return NULL;
}

// 0x00468030 (203 B)
void Brush_FreeMapBrushes()
{
	while (active_brushes.next != &active_brushes)
		Brush_Free(active_brushes.next);
	while (selected_brushes.next != &selected_brushes)
		Brush_Free(selected_brushes.next);
	while (filtered_brushes.next != &filtered_brushes)
		Brush_Free(filtered_brushes.next);
	while (entityInsts.next != &entityInsts)
		Entity_Free(entityInsts.next);
#line 157
	map_assert2(entities.next == &entities);
}

// 0x00468100 (175 B)
void Map_NewMap()
{
	Pointfile_Clear();
	strcpy(currentmap, "unnamed.map");
	SetWindowText(g_qeglobals.d_hwndMain, currentmap);
	g_qeglobals.d_num_entities = 0;
	if (!active_brushes.next)
	{
		active_brushes.prev = active_brushes.next = &active_brushes;
		selected_brushes.prev = selected_brushes.next = &selected_brushes;
		filtered_brushes.prev = filtered_brushes.next = &filtered_brushes;
		entities.prev = entities.next = &entities;
		world_entity = NULL;
		entityInsts.prev = entityInsts.next = &entityInsts;
		return;
	}
	Brush_FreeMapBrushes();
	Model_FreeMapModels();
	world_entity = NULL;
}

// 0x004681b0 (27 B)
entity_t *Map_FindPlayerStart(void)
{
	entity_t *ent = Map_FindClass("info_player_start");

	if (!ent)
		ent = Map_FindClass("info_player_deathmatch");
	return ent;
}

// 0x004681d0 (134 B), data in ebx

int Map_ReadVersion(const char **data)
{
	char *token = Com_Parse(data);
	if (!token[0])
	{
		Sys_Printf("WARNING: empty map\n");
		return -1;
	}
	if (strcmp(token, "iwmap"))
	{
		Com_UngetToken();
		return 0;
	}
	return atoi(Com_ParseOnLine(data));
}

// 0x00468260 (373 B), entList in eax, filename in ecx
int Map_LoadEntities(const char *filename, entity_t *entList)
{
	void *buf;

#line 231
	map_assert1(entList->next == entList);
	map_assert1(entList->prev == entList);
	int count = 0;
	if (LoadFile(filename, &buf) != -1)
	{
		Com_BeginParseSession(filename);
		Com_SetSpaceDelimited(0);
		Com_SetParseNegativeNumbers(1);
		const char *data = (const char *)buf;
		int version = Map_ReadVersion(&data);
		if (version >= 0)
		{
			if (version < 4)
				Com_SetSpaceDelimited(1);
			while (entity_t *e = ParseEntity(&data, version, false))
			{
				count++;
				Entity_AddToList(e, entList);
			}
		}
		Com_EndParseSession();
	}
	free(buf);
	return count;
}

#define map_assert1_txt(expr, text)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(text, __FILE__, __LINE__, 0, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }















void Map_LoadFile(const char *filename)
{
	char temp[1024];
	float origin[3];
	Sys_BeginWait();
	Map_Free();
	Select_Deselect(true);
	ConvertDOSToUnixName(temp, filename);
	Sys_Printf("Map_LoadFile: %s\n", temp);
#line 278
	map_assert1_txt(!Prefab_IsEntered(), "!Map_EditingPrefab()");
	Map_NewMap();
	Texture_ClearInUse();
	g_qeglobals.d_parsed_brushes = 0;
	strcpy(currentmap, filename);
	g_qeglobals.d_num_entities = Map_LoadEntities(filename, &entities);
#line 287
	map_assert2(world_entity == NULL);
	entity_t *next;
	for (entity_t *e = entities.next; e != &entities; e = next)
	{
		next = e->next;
		entityInst_t *inst = Prefab_Init(e, &entityInsts, &active_brushes);
		if (!strcmp(ValueForKey(e->epairs, "classname"), "worldspawn"))
		{
			if (world_entity)
			{
				Sys_Printf("WARNING: multiple worldspawn\n");
				Entity_Free(inst);
			}
			else
			{
				world_entity = inst;
			}
		}
		else if (e->eclass->nShowFlags & ECLASS_PREFAB)
		{
			brush_t *first = inst->brushes.ownerNext;
			if (first != &inst->brushes)
				Brush_LoadModel(first);
		}
	}
	if (!world_entity)
	{
		Sys_Printf("No worldspawn in map.\n");
		Map_New();
		return;
	}
#line 319
	map_assert2(entityInsts.next == world_entity);
	Sys_Printf("--- LoadMapFile ---\n");
	Sys_Printf("%s\n", temp);
	Sys_Printf("%5i brushes\n", g_qeglobals.d_parsed_brushes);
	Sys_Printf("%5i entities\n", g_qeglobals.d_num_entities);
	Sys_Printf("Map_BuildAllDisplayLists\n");
	Map_BuildBrushData();
	entity_t *ent = Map_FindPlayerStart();
	g_pParentWnd->m_pCamWnd->m_Camera.angles[0] = 0;
	if (ent)
	{
		sscanf(ValueForKey(ent->epairs, "origin"), "%f %f %f", &origin[0], &origin[1], &origin[2]);
		origin[2] += 60.0f;
		VectorCopy(origin, g_pParentWnd->m_pCamWnd->m_Camera.origin);
		VectorCopy(origin, g_pParentWnd->GetXYWnd()->GetOrigin());
		float *angles = g_pParentWnd->m_pCamWnd->m_Camera.angles;
		sscanf(ValueForKey(ent->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
	}
	else
	{
		g_pParentWnd->m_pCamWnd->m_Camera.angles[1] = 0;
		VectorClear(g_pParentWnd->m_pCamWnd->m_Camera.origin);
		VectorClear(g_pParentWnd->GetXYWnd()->GetOrigin());
	}
	Map_RemoveRegion();
	Texture_ShowInuse();
	modified = 0;
	Sys_SetTitle(temp);
	Map_RestoreBetween();
	Sys_EndWait();
	brush_t *b;
	for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
		Brush_UpdateSpecialMaterialFlag((brushdef_t *)b->def);
	for (b = active_brushes.next; b != &active_brushes; b = b->next)
		Brush_UpdateSpecialMaterialFlag((brushdef_t *)b->def);
	Map_CheckConsistency("loaded map");
	g_nUpdateBits = -1;
}

// 0x00468910 (1022 B)



void Map_SaveFile(const char *filename, bool use_region)
{
	char temp[1024];
	char ro[1024];
	FILE *f;

	if (!filename || !strlen(filename))
	{
		CFileDialog dlg(FALSE, "map", NULL, OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY, "Map Files (*.map)|*.map||", AfxGetMainWnd());
		if (dlg.DoModal() != IDOK)
			return;
		filename = strdup(dlg.m_ofn.lpstrFile);
	}
	Pointfile_Clear();
	ConvertDOSToUnixName(temp, filename);
	Sys_Printf("Map_SaveFile: %s\n", filename);
	f = fopen(filename, "w");
	if (!f)
	{
		FILE *rf = fopen(filename, "r");
		if (!rf)
		{
couldNotOpen:
			Sys_Printf("ERROR!!!! Couldn't open %s!\n", filename);
			return;
		}
		fclose(rf);
		strcpy(ro, filename);
		if (MessageBox(g_qeglobals.d_hwndMain, "File is Read-Only! Please make the file writable and retry the save.", "File is Read-Only!", MB_OK) == IDOK)
		{
			Sys_Printf("Save of %s canceled.\n", filename);
			return;
		}
		f = fopen(filename, "w");
		if (!f)
			goto couldNotOpen;
	}
	fprintf(f, "iwmap %i\n", 4);
	if (use_region)
		AddRegionBrushes();
#line 438
	map_assert2(entities.next != &entities);
	map_assert2(!strcmp( entities.next->eclass->name, "worldspawn" ));
	int count = 0;
	for (entity_t *e = entities.next; e != &entities;)
	{
		entity_t *next = e->next;
		if (e->brushes.onext != &e->brushes || !strcmp(e->eclass->name, "worldspawn"))
		{
			fprintf(f, "// entity %i\n", count++);
			Entity_Write(e, use_region, f);
		}
		e = next;
	}
	fclose(f);
	if (use_region && region_active)
	{
		for (int i = 0; i < 4; i++)
			Brush_Free(region_sides[i]);
	}
	Sys_Printf("Saved.\n");
	modified = 0;
	if (!strstr(temp, "autosave"))
		SetWindowText(g_qeglobals.d_hwndMain, temp);
	if (!use_region)
	{
		time_t ltime;
		time(&ltime);
		MessageBeep(MB_ICONEXCLAMATION);
		FILE *log = fopen("c:/tstamps.log", "a");
		if (log)
		{
			fprintf(log, "%s", filename);
			fclose(log);
			g_qeglobals.d_workcount = 0;
		}
		fclose(log);
		SendMessage(g_qeglobals.d_hwndStatus, 0x401, 0, (LPARAM)"Saved.\n");
	}
}

// 0x00468d10 (238 B)









void Map_New(void)
{
	Sys_Printf("Map_New\n");
	Map_Free();
	Map_NewMap();
	entity_t *world = new entity_t;
	memset(world, 0, sizeof(*world));
	world->brushes.onext = &world->brushes;
	world->brushes.oprev = &world->brushes;
	SetKeyValue(world, "classname", "worldspawn");
	world->eclass = Eclass_ForName("worldspawn", 1);
	Entity_AddToList(world, &entities);
	world_entity = Prefab_Init(world, &entityInsts, &active_brushes);
	g_pParentWnd->m_pCamWnd->m_Camera.angles[1] = 0;
	g_pParentWnd->m_pCamWnd->m_Camera.angles[0] = 0;
	VectorClear(g_pParentWnd->m_pCamWnd->m_Camera.origin);
	g_pParentWnd->m_pCamWnd->m_Camera.origin[2] = 48.0f;
	VectorClear(g_pParentWnd->GetXYWnd()->GetOrigin());
	Map_RestoreBetween();
	modified = 0;
	g_nUpdateBits = -1;
}

// 0x00468e00 (705 B)
struct regionBrush_t
{
	texdef_t td;
	float mins[3];
	float maxs[3];
};

void AddRegionBrushes()
{
	regionBrush_t r;

	if (!region_active)
		return;
	memset(&r, 0, sizeof(r.td));
	r.td.radMat = Texture_GetHandle("region");
	r.mins[0] = region_mins[0] - 16.0f;
	r.mins[2] = -131072.0f;
	r.maxs[2] = 131072.0f;
	r.maxs[0] = region_mins[0] + 1.0f;
	r.mins[1] = region_mins[1] - 16.0f;
	r.maxs[1] = region_maxs[1] + 16.0f;
	brushdef_t *def = Brush_CreateFromTexdef(NULL, &r.td);
	Brush_InitSolid(def, r.mins, r.maxs, 0);
	region_sides[0] = Brush_AddInstance(def, world_entity);
	r.mins[0] = region_maxs[0] - 1.0f;
	r.maxs[0] = region_maxs[0] + 16.0f;
	def = Brush_CreateFromTexdef(NULL, &r.td);
	Brush_InitSolid(def, r.mins, r.maxs, 0);
	region_sides[1] = Brush_AddInstance(def, world_entity);
	r.mins[0] = region_mins[0] - 16.0f;
	r.maxs[0] = region_maxs[0] + 16.0f;
	r.mins[1] = region_mins[1] - 16.0f;
	r.maxs[1] = region_mins[1] + 1.0f;
	def = Brush_CreateFromTexdef(NULL, &r.td);
	Brush_InitSolid(def, r.mins, r.maxs, 0);
	region_sides[2] = Brush_AddInstance(def, world_entity);
	r.mins[1] = region_maxs[1] - 1.0f;
	r.maxs[1] = region_maxs[1] + 16.0f;
	def = Brush_CreateFromTexdef(NULL, &r.td);
	Brush_InitSolid(def, r.mins, r.maxs, 0);
	region_sides[3] = Brush_AddInstance(def, world_entity);
	for (int i = 0; i < 4; i++)
	{
		Brush_AddToList(region_sides[i], &selected_brushes);
		Entity_LinkBrush(world_entity->def, (brushdef_t *)region_sides[i]->def);
		brushdef_t *rdef = (brushdef_t *)region_sides[i]->def;
		Brush_BuildWindings(rdef, true);
		if (g_qeglobals.d_select_mode == 1 || g_qeglobals.d_select_mode == 2)
			SetupVertexSelection();
		Sys_MarkMapModified();
		rdef->version++;
#line 574
		map_assert1(region_sides[i]->def->owner == world_entity->def);
		map_assert1(region_sides[i]->owner != world_entity);
		region_sides[i]->owner = world_entity;
	}
}

// 0x004690d0 (37 B)
void RemoveRegionBrushes()
{
	if (region_active)
	{
		for (int i = 0; i < 4; i++)
			Brush_Free(region_sides[i]);
	}
}

// 0x00469100 (53 B)
bool Map_IsBrushFiltered(brushdef_t *b)
{
	for (int i = 0; i < 3; i++)
	{
		if (b->mins[i] > region_maxs[i])
			return true;
		if (b->maxs[i] < region_mins[i])
			return true;
	}
	return false;
}

// 0x00469140 (206 B)
void Map_RemoveRegion()
{
	region_active = 0;
	for (int i = 0; i < 3; i++)
	{
		region_maxs[i] = 131072.0f;
		region_mins[i] = -131072.0f;
	}
	brush_t *next;
	for (brush_t *b = filtered_brushes.next; b != &filtered_brushes; b = next)
	{
		next = b->next;
		if (Map_IsBrushFiltered(b->def))
			continue;
		Brush_RemoveFromList(b);
		if (!active_brushes.next || !active_brushes.prev)
		{
			active_brushes.next = &active_brushes;
			active_brushes.prev = &active_brushes;
		}
		Brush_AddToList(b, &active_brushes);
	}
	g_nUpdateBits = -1;
}


// 0x00469210 (135 B)
void Map_ApplyRegion()
{
	brush_t *next;

	region_active = 1;
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = next)
	{
		next = b->next;
		if (Map_IsBrushFiltered(b->def))
		{
			Brush_RemoveFromList(b);
			Brush_AddToList(b, &filtered_brushes);
		}
	}
	g_nUpdateBits = -1;
}

// 0x004692a0 (172 B)
extern "C" void Map_RegionSelectedBrushes()
{
	Map_RemoveRegion();
	if (selected_brushes.next == &selected_brushes)
	{
		Sys_Printf("Tried to region with no selection...\n");
		return;
	}
	region_active = 1;
	Select_GetBounds(region_mins, region_maxs);
	filtered_brushes.next = active_brushes.next;
	filtered_brushes.prev = active_brushes.prev;
	filtered_brushes.next->prev = &filtered_brushes;
	filtered_brushes.prev->next = &filtered_brushes;
	active_brushes.next = selected_brushes.next;
	active_brushes.prev = selected_brushes.prev;
	active_brushes.next->prev = &active_brushes;
	active_brushes.prev->next = &active_brushes;
	selected_brushes.next = selected_brushes.prev = &selected_brushes;
	g_nUpdateBits = -1;
}


// 0x00469350 (200 B)
extern "C" void Map_RegionXY()
{
	Map_RemoveRegion();
	region_mins[0] = g_pParentWnd->GetXYWnd()->GetOrigin()[0] - 0.5 * g_pParentWnd->GetXYWnd()->Width() / g_pParentWnd->GetXYWnd()->Scale();
	region_maxs[0] = 0.5 * g_pParentWnd->GetXYWnd()->Width() / g_pParentWnd->GetXYWnd()->Scale() + g_pParentWnd->GetXYWnd()->GetOrigin()[0];
	region_mins[1] = g_pParentWnd->GetXYWnd()->GetOrigin()[1] - 0.5 * g_pParentWnd->GetXYWnd()->Height() / g_pParentWnd->GetXYWnd()->Scale();
	region_maxs[1] = 0.5 * g_pParentWnd->GetXYWnd()->Height() / g_pParentWnd->GetXYWnd()->Scale() + g_pParentWnd->GetXYWnd()->GetOrigin()[1];
	region_mins[2] = 131072.0f;
	region_maxs[2] = 131072.0f;
	Map_ApplyRegion();
}

// 0x00469420 (162 B)
void Map_RegionTallBrush()
{
	brush_t *b;

	if (!QE_SingleBrush())
		return;
	b = selected_brushes.next;
	Map_RemoveRegion();
	VectorCopy(b->def->mins, region_mins);
	VectorCopy(b->def->maxs, region_maxs);
	region_mins[2] = -131072.0f;
	region_maxs[2] = 131072.0f;
	Select_Delete();
	Map_ApplyRegion();
}

// 0x004694d0 (150 B)
void Map_RegionBrush()
{
	brush_t *b;

	if (!QE_SingleBrush())
		return;
	b = selected_brushes.next;
	Map_RemoveRegion();
	VectorCopy(b->def->mins, region_mins);
	VectorCopy(b->def->maxs, region_maxs);
	Select_Delete();
	Map_ApplyRegion();
}

// 0x00469570 (284 B)
void UniqueTargetName(CString &name)
{
	int maxtarg = 0;

	for (entity_t *e = entities.next; e != &entities; e = e->next)
	{
		char *tn = ValueForKey(e->epairs, "targetname");
#line 763
		map_assert1(tn);
		if (tn[0])
		{
			int targetnum = atoi(tn + 4);
			if (targetnum > maxtarg)
				maxtarg = targetnum;
		}
		tn = ValueForKey(e->epairs, "target");
#line 772
		map_assert1(tn);
		if (tn[0])
		{
			int targetnum = atoi(tn + 4);
			if (targetnum > maxtarg)
				maxtarg = targetnum;
		}
	}
	name.Format("auto%i", maxtarg + 1);
}

// 0x00469690 (165 B)
void Map_GetNextExportId(CString &name)
{
	int maxtarg = 0;

	for (entity_t *e = entities.next; e != &entities; e = e->next)
	{
		char *tn = ValueForKey(e->epairs, "export");
#line 794
		map_assert1(tn);
		if (tn[0])
		{
			int targetnum = atoi(tn);
			if (targetnum > maxtarg)
				maxtarg = targetnum;
		}
	}
	name.Format("%i", maxtarg + 1);
}



// 0x00469740 (519 B), e in esi
bool Entity_IsExportable(entity_t *e)
{
	if (!e)
		return false;
	if (!e->eclass->fixedsize)
		return false;

	CString cn;
	cn = ValueForKey(e->epairs, "classname");
	if (cn && cn[0])
	{
		if (cn[0] == 'a' && cn[1] == 'c' && cn[2] == 't' && cn[3] == 'o' && cn[4] == 'r')
			return true;
		if (cn[0] == 'm' && cn[1] == 'i' && cn[2] == 's' && cn[3] == 'c' && cn[4] == '_' && cn[5] == 'm' && cn[6] == 'g' && cn[7] == '4' && cn[8] == '2')
			return true;
	}
	return false;
}

// 0x00469950 (87 B)
void Map_DeleteExportables()
{
	Select_Deselect(true);
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
	{
		if (b && Entity_IsExportable(b->owner->def))
		{
			brush_t *sel = b;
			b = b->prev;
			Select_Brush(sel, true, true, false);
		}
	}
	Select_Delete();
}

// 0x004699b0 (4448 B): import a map buffer; renumbers script links, makes target names unique
#define MAX_LINKS 4096


void Map_ImportBuffer(const char **data, int version)
{
	CString str;
	CString strUnique;
	CString strTarget;
	CString strTargetName;
	LinkList links;
	int linkIds[MAX_LINKS];
	int newIds[MAX_LINKS];
	char buf[32];
	int linkTotal;
	int i;
	int j;

	Select_Deselect(true);
	Undo_Start("import buffer");

	g_qeglobals.d_parsed_brushes = 0;
	linkTotal = 0;
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
	{
		str = ValueForKey(b->owner->def->epairs, "script_linkName");
		if (str.GetLength() > 0)
		{
			int id = atoi(str);
			bool found = false;
			for (j = 0; j < linkTotal; j++)
			{
				if (id == linkIds[j])
				{
					found = true;
					break;
				}
			}
			if (!found)
			{
				linkIds[linkTotal] = id;
				linkTotal++;
#line 910
				map_assert1(linkTotal < MAX_LINKS);
			}
		}
		str = ValueForKey(b->owner->def->epairs, "script_linkTo");
		if (str.GetLength() > 0)
		{
			Map_ParseLinkList(&links, str);
#line 919
			map_assert1(links.size <= MAX_LINKS);
			for (i = 0; i < links.size; i++)
			{
				int id = links.id[i];

				bool found = false;
				for (j = 0; j < linkTotal; j++)
				{
					if (id == linkIds[j])
					{
						found = true;
						break;
					}
				}
				if (!found)
				{
					linkIds[linkTotal] = id;
					linkTotal++;
#line 940
					map_assert1(linkTotal < MAX_LINKS);
				}
			}
		}
	}
	for (i = 0; i < linkTotal; i++)
	{
		int newNum = 0;

		for (;;)
		{
			newNum++;
			bool found = false;
			for (j = 0; j < linkTotal; j++)
			{
				if (newNum == linkIds[j])
				{
					found = true;
					break;
				}
			}
			for (j = 0; j < i; j++)
			{
				if (newNum == newIds[j])
				{
					found = true;
					break;
				}
			}
			if (!found)
				break;
		}
#line 971
		map_assert1(newNum != 0);
		newIds[i] = newNum;
	}
	CMapStringToString map(10);
	g_qeglobals.d_num_entities = 0;
	for (;;)
	{
		entity_t *ent = ParseEntity(data, version, 0);
		if (!ent)
			break;
		Undo_TouchEntity(ent);
		for (brushdef_t *b = ent->brushes.onext; b && b != &ent->brushes; b = b->onext)
			Undo_TouchBrush((brushdef_t *)b);
		if (KeyValueEquals(ent, "classname", "worldspawn"))
		{
			brushdef_t *next;

			for (brushdef_t *b = ent->brushes.onext; b != &ent->brushes; b = next)
			{
				next = b->onext;
				Entity_UnlinkBrush((brushdef_t *)b);
				Entity_LinkBrush(world_entity->def, (brushdef_t *)b);
				g_bScreenUpdates = false;
				BrushDef_Build((brushdef_t *)b, true, false);
				Brush_AddToList(Brush_AddInstance((brushdef_t *)b, world_entity), &selected_brushes);
				g_bScreenUpdates = true;
			}
			EntityDef_Free(ent);
		}
		else
		{
			entityInst_t *inst = Prefab_Init(ent, &entityInsts, &active_brushes);

			if (!g_bRestoreBetween)
			{
				str = ValueForKey(ent->epairs, "target");
				if (str.GetLength() > 0)
				{
					if (FindEntity("target", str))
					{
						if (!map.Lookup(str, strUnique))
						{
							UniqueTargetName(strUnique);
							map.SetAt(str, strUnique);
						}
						strTarget = strUnique;
						if (!strncmp(str, "auto", 4))
							SetKeyValue(ent, "target", strUnique);
					}
				}
				if (Entity_IsExportable(ent))
				{
					CString strExport;

					Map_GetNextExportId(strExport);
					SetKeyValue(ent, "export", strExport);
				}
				str = ValueForKey(ent->epairs, "targetname");
				if (str.GetLength() > 0)
				{
					if (FindEntity("targetname", str))
					{
						if (!map.Lookup(str, strUnique))
						{
							UniqueTargetName(strUnique);
							map.SetAt(str, strUnique);
						}
						if (!strncmp(str, "auto", 4))
						{
							SetKeyValue(ent, "targetname", strUnique);
							strTargetName = strUnique;
						}
						else
						{
							SetKeyValue(ent, "targetname", str);
							strTargetName = str;
						}
					}
				}
				str = ValueForKey(ent->epairs, "script_linkName");
				if (str.GetLength() > 0)
				{
					int id = atoi(str);
					int linkListEntree = -1;

					for (j = 0; j < linkTotal; j++)
					{
						if (id == linkIds[j])
						{
							linkListEntree = j;
							break;
						}
					}
#line 1079
					map_assert1(linkListEntree != -1);
					str.Format("%i", newIds[linkListEntree]);
					SetKeyValue(ent, "script_linkName", str);
				}
				str = ValueForKey(ent->epairs, "script_linkTo");
				if (str.GetLength() > 0)
				{
					Map_ParseLinkList(&links, str);
#line 1090
					map_assert1(links.size <= MAX_LINKS);
					sprintf(buf, "");
					for (i = 0; i < links.size; i++)
					{
						int id = links.id[i];
						int linkListEntree = -1;

						for (j = 0; j < linkTotal; j++)
						{
							if (id == linkIds[j])
							{
								linkListEntree = j;
								break;
							}
						}
#line 1110
						map_assert1(linkListEntree != -1);
						strcat(buf, va("%i ", newIds[linkListEntree]));
					}
					SetKeyValue(ent, "script_linkTo", buf);
				}
			}
			ent->next = &entities;
			ent->prev = entities.prev;
			entities.prev->next = ent;
			entities.prev = ent;
			g_qeglobals.d_num_entities++;
			brush_t *head = &inst->brushes;
			for (brush_t *sb = inst->brushes.ownerNext; sb != head; sb = sb->ownerNext)
				Select_Brush(sb, true, false, false);
		}
	}
	for (entityInst_t *entInst = entityInsts.next; entInst != &entityInsts; entInst = entInst->next)
	{
#line 1132
		map_assert1(entInst);
#line 1133
		map_assert1(entInst->def);
#line 1134
		map_assert1(entInst->def->eclass);
		if (entInst->def->eclass->nShowFlags & ECLASS_PREFAB)
		{
			if (entInst->brushes.ownerNext != &entInst->brushes)
				Brush_LoadModel((brush_t *)entInst->brushes.ownerNext);
		}
	}
	for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
	{
		BrushDef_Build((brushdef_t *)b->def, true, true);
		if (!KeyValueEquals(b->owner->def, "classname", "worldspawn"))
		{
			const char *target = ValueForKey(b->owner->def->epairs, "target");
			const char *targetname = ValueForKey(b->owner->def->epairs, "targetname");
			if (!strcmp(target, targetname))
			{
				DeleteKey(b->owner->def, "targetname");
				DeleteKey(b->owner->def, "target");
			}
		}
	}
	g_nUpdateBits = -1;
	modified = 1;
	Undo_End();
}

// 0x0046ab20 (385 B), filename in ecx
void Map_ImportFile(const char *filename)
{
	char temp[1024];
	void *buf;

	waitcursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	ConvertDOSToUnixName(temp, filename);
	if (LoadFile(filename, &buf) != -1)
	{
		Com_BeginParseSession(filename);
		Com_SetSpaceDelimited(0);
		Com_SetParseNegativeNumbers(1);
		const char *data = (const char *)buf;
		int version = Map_ReadVersion(&data);
		if (version < 0)
		{
			Com_EndParseSession();
			free(buf);
			if (waitcursor)
			{
				SetCursor(waitcursor);
				waitcursor = NULL;
			}
			return;
		}
		if (version < 4)
			Com_SetSpaceDelimited(1);
		Map_ImportBuffer(&data, version);
		Com_EndParseSession();
		free(buf);
		Map_BuildBrushData();
	}
	g_nUpdateBits = -1;
	modified = 1;
	if (waitcursor)
	{
		SetCursor(waitcursor);
		waitcursor = NULL;
	}
}

// 0x0046acb0 (216 B), stream in ebx
void Map_WriteEntities(AbstractFileWrapper *f)
{
#line 1213
	map_assert2(entities.next != &entities);
	map_assert2(!strcmp( entities.next->eclass->name, "worldspawn" ));
	int count = 0;
	for (entity_t *e = entities.next; e != &entities; e = e->next)
	{
		f->Printf("// entity %i\n", count++);
		Entity_WriteSelected(e, f);
	}
}

// 0x0046ad90 (93 B), filename in edi
void Map_SaveSelected(const char *filename)
{
	FILE *f = fopen(filename, "w");
	if (!f)
	{
		Sys_Printf("ERROR!!!! Couldn't open %s\n", filename);
		return;
	}
	fprintf(f, "iwmap %i\n", 4);
	NormalFileWrapper writer(f);
	Map_WriteEntities(&writer);
	fclose(f);
}

// 0x0046adf0 (30 B), file in eax
void Map_WriteEntitiesToFile(CFile *file)
{
	MemoryFileWrapper f(file);
	Map_WriteEntities(&f);
}

// 0x0046ae10 (89 B), file in esi
void MemFile_fprintf(CFile *file, const char *fmt, ...)
{
	char buf[0x1000];
	va_list args;

	va_start(args, fmt);
	vsprintf(buf, fmt, args);
	file->Write(buf, strlen(buf));
}

// 0x0046ae70 (106 B)
void EntityList_ClearModelClass(entityInst_t *begin, entityInst_t *end, entityInst_t *skip, eclass_t *model)
{
	for (entityInst_t *e = begin; e != end; e = e->next)
	{
		entity_t *def = e->def;
		if ((def->eclass->nShowFlags & 0x10) && def->modelClass && e != skip)
		{
			if (def->modelClass == model)
				def->modelClass = NULL;
			else if (e->prefab)
				EntityList_ClearModelClass(e->prefab->next, e->prefab, skip, model);
		}
	}
}

// 0x0046aee0 (212 B)
void FreePrefabLevel(entityInst_t *begin, entityInst_t *end, entityInst_t *skip, eclass_t *model)
{
	for (entityInst_t *e = begin; e != end; e = e->next)
	{
		if (e->prefab)
		{
#line 1306
			map_assert2(e->def->eclass->nShowFlags & ECLASS_PREFAB);
			if (e != skip)
			{
				if (e->def->modelClass != model)
					FreePrefabLevel(e->prefab->next, e->prefab, skip, model);
				else
				{
					Entity_FreePrefab(e);
					if (e->modelInst)
					{
						re.Editor_RemoveModelInst(e->modelInst);
						e->modelInst = NULL;
					}
					e->def->version++;
					e->brushes.ownerNext->def->modelFailed = 0;
				}
			}
		}
	}
}

// 0x0046afc0 (172 B), model in edi, skip in ebx
void Map_FreeModelClass(entityInst_t *skip, eclass_t *model)
{
	for (int i = 0; i < prefabStackLevel; i++)
		FreePrefabLevel(prefabStack[i].instNext, &entityInsts, skip, model);
	FreePrefabLevel(entityInsts.next, &entityInsts, skip, model);
	for (int i = 0; i < prefabStackLevel; i++)
		EntityList_ClearModelClass(prefabStack[i].instNext, &entityInsts, skip, model);
	EntityList_ClearModelClass(entityInsts.next, &entityInsts, skip, model);
}




void Prefab_NextLevel(brush_t *brush)
{
	orientation_t orient;
	float axis[3][3];
	float local[3][3];

	if (!brush)
	{
		if (selected_brushes.next == &selected_brushes || selected_brushes.next->next != &selected_brushes || !(selected_brushes.next->owner->def->eclass->nShowFlags & ECLASS_PREFAB))
		{
			Sys_Printf("Must have a single prefab selected.\n");
			return;
		}
	}
	if (prefabStackLevel == 16)
	{
		Sys_Printf("Max prefab nesting exceeded.\n");
		return;
	}
	Map_CheckConsistency("before entering prefab");
	brush_t *prefabBrush = brush ? brush : selected_brushes.next;
	entityInst_t *children = prefabBrush->owner->prefab;
	if (!children)
	{
		Sys_Printf("Prefab not loaded.\n");
		return;
	}
	eclass_t *model = prefabBrush->owner->def->modelClass;
	entity_t *entNext = model->model->entities.next;
	entity_t *entPrev = model->model->entities.prev;
	Map_FreeModelClass(prefabBrush->owner, model);
	if (!brush)
		Select_Deselect(true);
	Eclass_FreeModel(model);
	prefabLevel_t *lv = &prefabStack[prefabStackLevel++];
	strcpy(lv->name, currentmap);
	lv->dirty = modified;
	lv->activeNext = active_brushes.next;
	lv->activePrev = active_brushes.prev;
	lv->entNext = entities.next;
	lv->entPrev = entities.prev;
	lv->instNext = entityInsts.next;
	lv->instPrev = entityInsts.prev;
	lv->prefabInst = prefabBrush;
	if (brush)
	{
		lv->selNext = selected_brushes.next;
		lv->selPrev = selected_brushes.prev;
	}
	else
	{
		lv->selNext = NULL;
		lv->selPrev = NULL;
	}
	float *camAngles = g_pParentWnd->m_pCamWnd->m_Camera.angles;
	float *camOrigin = g_pParentWnd->m_pCamWnd->m_Camera.origin;
	float xyOrigin[3];
	g_pParentWnd->m_pXYWnd->CopyOrigin(xyOrigin);
	lv->xyOrigin[0] = xyOrigin[0];
	lv->xyOrigin[1] = xyOrigin[1];

	lv->xyScale = g_pParentWnd->m_pXYWnd->m_fScale;
	lv->xyViewType = g_pParentWnd->m_pXYWnd->m_nViewType;
	VectorCopy(camAngles, lv->camAngles);
	VectorCopy(camOrigin, lv->camOrigin);
	Entity_GetOrientation(prefabBrush->owner->def, &orient);
	OrientationPosToLocal(&orient, lv->camOrigin, camOrigin);
	AnglesToAxis(lv->camAngles, axis);
	OrientationDirToLocal(&orient, axis[0], local[0]);
	OrientationDirToLocal(&orient, axis[1], local[1]);
	OrientationDirToLocal(&orient, axis[2], local[2]);
	AxisToAngles(local, camAngles);
	camAngles[0] = AngleNormalize180Accurate(camAngles[0]);
	camAngles[2] = 0;
	CXYWnd *xy = g_pParentWnd->m_pXYWnd;
	int nDim1 = (xy->m_nViewType == 0) ? 1 : 0;
	int nDim2 = (xy->m_nViewType == 2) ? 1 : 2;
	xy->m_vOrigin[nDim1] = 0;
	xy->m_vOrigin[nDim2] = 0;
	entities.next = entNext;
	entities.prev = entPrev;
	entities.next->prev = &entities;
	entities.prev->next = &entities;
	entityInsts.next = children->next;
	entityInsts.prev = children->prev;
	entityInsts.next->prev = &entityInsts;
	entityInsts.prev->next = &entityInsts;
	world_entity = entityInsts.next;
	active_brushes.next = children->brushes.next;
	active_brushes.prev = children->brushes.prev;
	active_brushes.next->prev = &active_brushes;
	active_brushes.prev->next = &active_brushes;
	if (brush)
		selected_brushes.prev = selected_brushes.next = &selected_brushes;
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
	{
		b->version = b->def->version - 1;
		if (b->patch)
			b->patch->version = b->patch->def->version - 1;
	}
	for (entityInst_t *e = entityInsts.next; e != &entityInsts; e = e->next)
		e->version = e->def->version - 1;
	modified = 0;
	strcpy(currentmap, ValueForKey(g_qeglobals.d_project_entity->epairs, "mapspath"));
	int len = strlen(currentmap);
	if (len && currentmap[len - 1] != '\\')
		currentmap[len++] = '\\';
	strcpy(currentmap + len, ValueForKey(prefabBrush->owner->def->epairs, "model"));
	ConvertDOSToUnixName(currentmap, currentmap);
	delete prefabBrush->owner->prefab;
	prefabBrush->owner->prefab = NULL;
	prefabBrush->owner->def->modelClass = NULL;
	prefabBrush->owner->def->version++;
	prefabBrush->def->modelFailed = 0;
	Undo_Clear();
	g_nUpdateBits = -1;
	SetWindowText(g_qeglobals.d_hwndMain, currentmap);
	Map_CheckBrushList(&active_brushes, va("%s - active_brushes", "after entering prefab"));
	Map_CheckBrushList(&selected_brushes, va("%s - active_brushes", "after entering prefab"));
	Map_CheckEntityList(&entityInsts, "after entering prefab");
}

// 0x0046b550 (96 B); retail 0x0046845e calls Prefab_IsEntered


bool Prefab_IsEntered(void)
{
#line 1491
	map_assert1(prefabStackLevel >= 0);
	return prefabStackLevel > 0;
}



// 0x0046b5b0 (1017 B)
void Prefab_PrevLevel()
{
	map_assert1(prefabStackLevel > 0);
	Map_CheckBrushList(&active_brushes, va("%s - active_brushes", "before leaving prefab"));
	Map_CheckBrushList(&selected_brushes, va("%s - active_brushes", "before leaving prefab"));
	Map_CheckEntityList(&entityInsts, "before leaving prefab");
	Select_Deselect(true);
	Brush_FreeMapBrushes();
	prefabLevel_t *lv = &prefabStack[--prefabStackLevel];
	entities.next = lv->entNext;
	entities.prev = lv->entPrev;



	map_assert1(entities.next->prev == &entities);
	map_assert1(entities.prev->next == &entities);
	entityInsts.next = lv->instNext;
	entityInsts.prev = lv->instPrev;

	map_assert1(entityInsts.next->prev == &entityInsts);
	map_assert1(entityInsts.prev->next == &entityInsts);
	world_entity = entityInsts.next;
	active_brushes.next = lv->activeNext;
	active_brushes.prev = lv->activePrev;

	map_assert1(active_brushes.next->prev == &active_brushes);
	map_assert1(active_brushes.prev->next == &active_brushes);
	if (lv->selNext && lv->selPrev)
	{
		selected_brushes.next = lv->selNext;
		selected_brushes.prev = lv->selPrev;
	}
	strcpy(currentmap, lv->name);
	modified = lv->dirty;
	Brush_LoadModel(lv->prefabInst);
	VectorCopy(lv->camAngles, g_pParentWnd->m_pCamWnd->m_Camera.angles);
	VectorCopy(lv->camOrigin, g_pParentWnd->m_pCamWnd->m_Camera.origin);
	g_pParentWnd->m_pXYWnd->PositionView();
	g_pParentWnd->m_pXYWnd->RestoreOrigin(lv->xyOrigin);
	float scale = lv->xyScale;
	g_pParentWnd->m_pXYWnd->m_fScale = scale;
	g_pParentWnd->m_pXYWnd->SetViewType(lv->xyViewType);
	Undo_Clear();
	g_nUpdateBits = -1;
	SetWindowText(g_qeglobals.d_hwndMain, currentmap);
	Map_CheckBrushList(&active_brushes, va("%s - active_brushes", "after leaving prefab"));
	Map_CheckBrushList(&selected_brushes, va("%s - active_brushes", "after leaving prefab"));
	Map_CheckEntityList(&entityInsts, "after leaving prefab");
}

// 0x0046b9b0 (91 B)
void Prefab_LevelBack()
{
	while (Prefab_IsEntered())
		Prefab_PrevLevel();
}

// any unsaved change in the map or an entered prefab; retail calls it out of line (0x47a890)

bool Map_IsAnyLevelModified(void)
{
	if (modified)
		return true;
	for (int i = 0; i < prefabStackLevel; i++)
	{
		if (prefabStack[i].dirty)
			return true;
	}
	return false;
}



// 0x0046ba50 (282 B)
void Map_InvalidateVisuals()
{
	Map_CheckBrushList(&active_brushes, va("%s - active_brushes", "before lost visuals"));
	Map_CheckBrushList(&selected_brushes, va("%s - active_brushes", "before lost visuals"));
	Map_CheckEntityList(&entityInsts, "before lost visuals");
	for (int i = 0; i < prefabStackLevel; i++)
	{
		prefabLevel_t *lv = &prefabStack[i];
		for (brush_t *b = lv->activeNext; b != &active_brushes; b = b->next)
			Brush_InvalidateVis(b);
		for (entityInst_t *e = lv->instNext; e != &entityInsts; e = e->next)
			Entity_InvalidateVis(e);
	}
	Map_CheckBrushList(&active_brushes, va("%s - active_brushes", "after lost visuals"));
	Map_CheckBrushList(&selected_brushes, va("%s - active_brushes", "after lost visuals"));
	Map_CheckEntityList(&entityInsts, "after lost visuals");
}

