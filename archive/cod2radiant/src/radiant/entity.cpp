#include "stdafx.h"
#include <malloc.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/universal/assertive.h"
#include "../src/universal/com_math.h"
#include "../src/universal/q_shared.h"

typedef float vec3_t[3];















#define ECLASS_PREFAB 0x10

void Radiant_Error(const char *fmt, ...);

int g_entityId = 1;
#define assert1(expr)  { static bool s_assertDisable = false; if (!(expr) && !s_assertDisable) { switch (MyAssertHandler(#expr, __FILE__, __LINE__, 1, 1)) { case 0: DebugBreak(); break; case 2: s_assertDisable = true; break; } } }
#include "refexport.h"

// 0x00464bb0 (88 B)
char *ValueForKey(epair_t *&e, const char *key)
{
	for (epair_t *ep = e; ep; ep = ep->next)
	{
		if (!strcmp(ep->key, key))
			return ep->value;
	}
	return "";
}

// 0x00464c10 (8 B)
char *ValueForKey(entity_t *ent, const char *key)
{
	return ValueForKey(ent->epairs, key);
}

// 0x00464c20 (60 B); retail calls it from 0x467acf and 0x4678c0
#pragma auto_inline(off) // retail calls both: 0x467a24, 0x467a2c
void Entity_FreePrefab(entityInst_t *inst)
{
	if (inst->prefab)
	{
		while (inst->prefab->next != inst->prefab)
			Entity_Free(inst->prefab->next);
		delete inst->prefab;
		inst->prefab = NULL;
	}
}


// 0x00464c60 (25 B)
void Entity_FreeModelInst(entityInst_t *inst)
{
	if (inst->modelInst)
	{
		re.Editor_RemoveModelInst(inst->modelInst);
		inst->modelInst = NULL;
	}
}
#pragma auto_inline(on)
// 0x00464c80 (1070 B)





void Entity_UpdateModelInst(entityInst_t *ent, float *mins, float *maxs)
{
	vec3_t angles;
	vec3_t right;
	orientation_t or;
	orientation_t world;
	vec3_t lo;
	vec3_t hi;
	vec3_t local;
	float scale;

#line 66
	assert(ent);
	assert(ent->def);
	assert(ent->def->modelClass);
	assert(ent->def->modelClass->model);
	assert(ent->def->modelClass->model->handle);
	if (HasKey(ent->def, "angles", 0))
		sscanf(ValueForKey(ent->def, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
	else
	{
		angles[0] = 0;
		angles[1] = 0;
		angles[2] = 0;
	}
	char *value = ValueForKey(ent->def, "modelscale");
	if (!value || (scale = (float)atof(value)) <= 0)
		scale = 1.0f;
	AngleVectors(angles, or.axis[0], right, or.axis[2]);
	or.axis[1][0] = 0 - right[0];
	or.axis[1][1] = 0 - right[1];
	or.axis[1][2] = 0 - right[2];
	const float *org = ent->def->origin;
	or.origin[0] = org[0];
	or.origin[1] = org[1];
	or.origin[2] = org[2];
	OrientationConcatenate(&or, &g_qeglobals.d_orient, &world);
	if (ent->modelInst)
		re.Editor_UpdateModelInst(ent->modelInst, &world, scale);
	else
		ent->modelInst = re.Editor_AddModelInst(ent->def->modelClass->model->handle, &world, scale);
#line 95
	assert((mins == NULL && maxs == NULL) || (mins != NULL && maxs != NULL));
	if (ent->modelInst && mins && maxs)
	{
		re.Editor_GetModelInstBounds(ent->modelInst, hi, lo);
		mins[0] = 131072.0f;
		mins[1] = 131072.0f;
		mins[2] = 131072.0f;
		maxs[0] = -131072.0f;
		maxs[1] = -131072.0f;
		maxs[2] = -131072.0f;
		for (int i = 0; i < 8; i++)
		{
			right[0] = (i & 1) ? hi[0] : lo[0];
			right[1] = (i & 2) ? hi[1] : lo[1];
			right[2] = (i & 4) ? hi[2] : lo[2];
			OrientationPosToLocal(&g_qeglobals.d_orient, right, local);
			AddPointToBounds(local, mins, maxs);
		}
		for (int axis = 0; axis < 3; axis++)
		{
#line 111
			assert(maxs[axis] >= mins[axis]);
			if (maxs[axis] - mins[axis] <= 8.0f)
			{
				float mid = (mins[axis] + maxs[axis]) * 0.5f;
				maxs[axis] = mid + 4.0f;
				mins[axis] = mid - 4.0f;
			}
		}
	}
}

// 0x004650b0 (290 B)
void Entity_GetOrientation(entity_t *ent, orientation_t *or)
{
	vec3_t angles;
	vec3_t right;

#line 127
	assert(ent);
#line 128
	assert(or);
	if (HasKey(ent, "angles", 0))
		sscanf(ValueForKey(ent, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
	else
	{
		angles[0] = 0;
		angles[1] = 0;
		angles[2] = 0;
	}
	float (*axis)[3] = or->axis;
	AngleVectors(angles, axis[0], right, axis[2]);
	axis[1][0] = 0 - right[0];
	axis[1][1] = 0 - right[1];
	axis[1][2] = 0 - right[2];
	or->origin[0] = ent->origin[0];
	or->origin[1] = ent->origin[1];
	or->origin[2] = ent->origin[2];
}

// 0x004651e0 (876 B), ent in ebx
void Entity_InitPrefabInst(entityInst_t *ent, float *mins, float *maxs)
{
	orientation_t or;

#line 144
	assert(ent);
	assert(ent->def);
	assert(ent->def->modelClass);
	assert(ent->def->modelClass->model);
	assert(ent->def->modelClass->model->entities.next);
	assert(mins);
	assert(maxs);
	assert(ent->prefab == NULL);
	ent->prefab = new entityInst_t;
	memset(ent->prefab, 0, sizeof(entityInst_t));
	ent->prefab->next = ent->prefab;
	ent->prefab->prev = ent->prefab;
	ent->prefab->brushes.next = &ent->prefab->brushes;
	ent->prefab->brushes.prev = &ent->prefab->brushes;
	entity_t *head = (entity_t *)&ent->def->modelClass->model->entities;
	for (entity_t *def = head->next; def != head; def = def->next)
	{
		entityInst_t *inst = Prefab_Init(def, ent->prefab, &ent->prefab->brushes);
		if (inst->def->eclass->nShowFlags & ECLASS_PREFAB)
		{
			brush_t *b = inst->brushes.ownerNext;
#line 167
			assert(b);
			if (b != &inst->brushes)
				Brush_LoadModel(b);
		}
	}
	Entity_GetOrientation(ent->def, &or);
	mins[0] = 131072.0f;
	mins[1] = 131072.0f;
	mins[2] = 131072.0f;
	maxs[0] = -131072.0f;
	maxs[1] = -131072.0f;
	maxs[2] = -131072.0f;
	for (brush_t *b = ent->prefab->brushes.next; b != &ent->prefab->brushes; b = b->next)
		Brush_AccumulateWorldBounds(b->def, &or, mins, maxs);
}

// 0x00465550 (34 B)
void Entity_FreeVisuals(entityInst_t *inst)
{
	Entity_FreePrefab(inst);
	if (inst->modelInst)
	{
		re.Editor_RemoveModelInst(inst->modelInst);
		inst->modelInst = NULL;
	}
}

// 0x00465580 (102 B)
void Entity_InvalidateVis(entityInst_t *inst)
{
	if (inst->prefab)
	{
		brush_t *b = inst->prefab->brushes.next;
		brush_t *brushHead = &inst->prefab->brushes;
		for (; b != brushHead; b = b->next)
			Brush_InvalidateVis(b);
		entityInst_t *head = inst->prefab;
		for (entityInst_t *c = head->next; c != head; c = c->next)
			Entity_InvalidateVis(c);
	}
	if (inst->modelInst)
		inst->modelInst = NULL;
	inst->version = inst->def->version - 1;
}

// 0x004655f0 (175 B)
void Checkkey_Model(entity_t *e, const char *key)
{
#line 202
	assert(e);
	if (e->eclass && e->eclass->fixedsize)
	{
		if (!stricmp(key, "angles") || !stricmp(key, "modelscale") || !stricmp(key, "modelscale_vec"))
		{
			Entity_RebuildBounds(e);
			e->version++;
		}
	}
	if (!stricmp(key, "model"))
	{
		e->modelClass = NULL;
		e->brushes.onext->modelFailed = 0;
		e->version++;
	}
}

// 0x004656a0 (5 B)
void Entity_BumpVersion(entity_t *e)
{
	e->version++;
}

// 0x004656b0 (202 B)
void Checkkey_Classname(entity_t *e, const char *key, const char *value)
{
	if (!stricmp(key, "classname") && e->eclass && e->eclass->fixedsize)
	{
		eclass_t *ec = Eclass_ForName(value, 0);

		if (ec->fixedsize)
		{
			vec3_t mins;
			vec3_t maxs;

			e->eclass = ec;
			EntityAssignModel(e);
			mins[0] = ec->mins[0] + e->origin[0];
			mins[1] = ec->mins[1] + e->origin[1];
			mins[2] = ec->mins[2] + e->origin[2];
			maxs[0] = ec->maxs[0] + e->origin[0];
			maxs[1] = ec->maxs[1] + e->origin[1];
			maxs[2] = ec->maxs[2] + e->origin[2];
			brushdef_t *b = e->brushes.onext;
			Brush_InitSolid(b, mins, maxs, ec);
			BrushDef_Build(b, true, true);




		}
	}
}

// 0x00465780 (29 B)
void Checkkey_ModelName(entity_t *e, const char *key)
{
	if (!stricmp(key, "model"))
		EntityAssignModel(e);
}

// 0x004657a0 (373 B)
void Checkkey_Color(entity_t *ent, const char *key)
{
	const char *tn;
	if ((!stricmp(key, "_color") || !stricmp(key, "targetname")) && ent->eclass->fixedsize)
	{
#line 277
		assert(ent->brushes.onext);
#line 278
		assert(ent->brushes.onext != &ent->brushes);
#line 279
		assert(ent->brushes.onext->onext == &ent->brushes);
		if (!stricmp(key, "_color")
			|| ((ent->eclass->nShowFlags & 0x20) && strncmp(ent->eclass->name, "node_scr", 8)
				&& strncmp(tn = ValueForKey(ent->epairs, "targetname"), "auto", 4)))
			Brush_UpdateEntityColor(ent->brushes.onext);
	}
}

// 0x00465920 (328 B)
void Entity_UpdateCylinder(entity_t *e, const char *key)
{
	float mins[3];
	float maxs[3];

#line 307
	assert(!stricmp( key, "radius" ) || !stricmp( key, "height" ));
	float radius = atof(ValueForKey(e->epairs, "radius"));
	if (radius <= 0)
		return;

	float height;
	if (!(e->eclass->nShowFlags & 0x80))
	{
		height = atof(ValueForKey(e->epairs, "height"));
		if (height <= 0)
			return;
	}
	else
		height = 32;
	Brush_BuildWindings(e->brushes.onext, true);
	mins[0] = e->origin[0] - radius;
	mins[1] = e->origin[1] - radius;
	mins[2] = e->eclass->mins[2] + e->origin[2];
	maxs[0] = e->origin[0] + radius;
	maxs[1] = e->origin[1] + radius;
	maxs[2] = mins[2] + height;
	AddPointToBounds(mins, e->brushes.onext->mins, e->brushes.onext->maxs);
	AddPointToBounds(maxs, e->brushes.onext->mins, e->brushes.onext->maxs);
}

// 0x00465a70 (111 B)
void Entity_ClampRadius(entity_t *e, const char *key)
{
	if (!stricmp(key, "radius") && (e->eclass->nShowFlags & 0xc0))
	{
		float radius = atof(ValueForKey(e->epairs, "radius"));
		if (radius <= 0)
		{
			SetKeyValue(e, "radius", "256");
			return;
		}
		Entity_UpdateCylinder(e, key);
	}
}

// 0x00465ae0 (111 B)
void Entity_ClampHeight(entity_t *e, const char *key)
{
	if (!stricmp(key, "height") && (e->eclass->nShowFlags & 0x40))
	{
		float height = atof(ValueForKey(e->epairs, "height"));
		if (height <= 0)
		{
			SetKeyValue(e, "height", "128");
			return;
		}
		Entity_UpdateCylinder(e, key);
	}
}

// 0x00465b50 (145 B)
void SetKeyValue(epair_t *&list, const char *key, const char *value)
{
	for (epair_t *ep = list; ep; ep = ep->next)
	{
		if (!strcmp(ep->key, key))
		{
			delete[] ep->value;
			ep->value = AllocMaterialString(value);
			return;
		}
	}
	epair_t *ep = new epair_t;
	ep->next = list;
	list = ep;
	ep->key = AllocMaterialString(key);
	ep->value = AllocMaterialString(value);
}

// 0x00465bf0 (111 B)
void SetKeyValue(entity_t *e, const char *key, const char *value)
{
	if (e && key && *key)
	{
		SetKeyValue(e->epairs, key, value);
		Checkkey_Model(e, key);
		Checkkey_Classname(e, key, value);
		if (!stricmp(key, "model"))
			EntityAssignModel(e);
		Checkkey_Color(e, key);
		Entity_ClampRadius(e, key);
		Entity_ClampHeight(e, key);
	}
}

// 0x00465c60 (117 B)
void DeleteKey(epair_t *&e, const char *key)
{
	epair_t **ep = &e;

	while (*ep)
	{
		epair_t *next = *ep;
		if (!strcmp(next->key, key))
		{
			*ep = next->next;
			delete[] next->key;
			delete[] next->value;
			delete next;
			return;
		}
		ep = &next->next;
	}
}

// 0x00465ce0 (34 B)
void DeleteKey(entity_t *e, const char *key)
{
	DeleteKey(e->epairs, key);
	Checkkey_Model(e, key);
	Checkkey_Color(e, key);
}

// 0x00465d10 (31 B)
float FloatForKey(entity_t *ent, const char *key)
{
	return atof(ValueForKey(ent, key));
}

// 0x00465d30 (18 B)
int IntForKey(entity_t *ent, const char *key)
{
	return atoi(ValueForKey(ent, key));
}

// 0x00465d50 (42 B)
void GetVectorForKey(entity_t *ent, const char *key, float *vec)
{
	sscanf(ValueForKey(ent, key), "%f %f %f", &vec[0], &vec[1], &vec[2]);
}

// 0x00465d80 (84 B); the last argument is never read and the compiler drops it, original meaning unknown
bool HasKey(entity_t *ent, const char *key, int unused0)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (!strcmp(ep->key, key))
			return true;
	}
	return false;
}

// 0x00465de0 (39 B)
bool Entity_HasKeySubstr(entity_t *ent, const char *sub)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (strstr(ep->key, sub))
			return true;
	}
	return false;
}

// 0x00465e10 (156 B)
bool KeyValueEquals(entity_t *ent, const char *key, const char *value)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (!strcmp(ep->key, key))
			return !strcmp(ep->value, value);
	}
	return false;
}

// 0x00465eb0 (111 B)
bool KeySubstringValueEquals(entity_t *ent, const char *sub, const char *value)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (strstr(ep->key, sub) && !strcmp(ep->value, value))
			return true;
	}
	return false;
}

// 0x00465f20 (104 B)
bool KeyValueContains(entity_t *ent, const char *sub, const char *key)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (!strcmp(ep->key, key) && strstr(ep->value, sub))
			return true;
	}
	return false;
}

// 0x00465f90 (56 B)
bool Entity_HasKeySubstrValueSubstr(entity_t *ent, const char *keySub, const char *valueSub)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (strstr(ep->key, keySub) && strstr(ep->value, valueSub))
			return true;
	}
	return false;
}

// 0x00465fd0 (84 B)
bool AnyKeyValueEquals(entity_t *ent, const char *value)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (!strcmp(ep->value, value))
			return true;
	}
	return false;
}

// 0x00466030 (39 B)
bool Entity_HasValueSubstr(entity_t *ent, const char *sub)
{
	for (epair_t *ep = ent->epairs; ep; ep = ep->next)
	{
		if (strstr(ep->value, sub))
			return true;
	}
	return false;
}

// 0x00466060 (107 B)
bool PMESH_IsWeldContainer(const char *classname)
{
	const char *names[3] = { "worldspawn", "func_group", "func_cullgroup" };

	for (unsigned int i = 0; i < 3; i++)
	{
		if (!strcmp(classname, names[i]))
			return true;
	}
	return false;
}

// 0x004660d0 (61 B)
void Entity_FreeEpairs(entity_t *e)
{
	epair_t *next;

	for (epair_t *ep = e->epairs; ep; ep = next)
	{
		next = ep->next;
		delete[] ep->key;
		delete[] ep->value;
		delete ep;
	}
	e->epairs = NULL;
}

// 0x00466110 (101 B)
void Entity_AddToList(entity_t *e, entity_t *list)
{
#line 623
	assert(!e->next && !e->prev);
	e->next = list;
	e->prev = list->prev;
	list->prev->next = e;
	list->prev = e;
}

// 0x00466180 (102 B)
void Entity_RemoveFromList(entity_t *e)
{
#line 634
	assert(e->next && e->prev);
	e->next->prev = e->prev;
	e->prev->next = e->next;
	e->prev = NULL;
	e->next = NULL;
}

// 0x004661f0 (446 B)
void EntityDef_Free(entity_t *e)
{
#line 645
	assert(e);
	assertMsg((e->refCount == 0), "(e->refCount) = %i", e->refCount);
	if (e->next)
		Entity_RemoveFromList(e);
	for (brushdef_t *b = e->brushes.onext; b != &e->brushes; b = e->brushes.onext)
	{
#line 654
		assert1(b->owner == e);
		assert1(b->oprev == &e->brushes);
		Entity_UnlinkBrush(b);
#line 657
		vassert((b->refCount == 0), "(b->refCount) = %i", b->refCount);
		BrushDef_Free(b);
	}
	Entity_FreeEpairs(e);
	delete e;
}

// 0x004663b0 (66 B)
int Entity_MemorySize(entity_t *e)
{
	int size = _msize(e);

	for (epair_t *ep = e->epairs; ep; ep = ep->next)
	{
		size += _msize(ep->key);
		size += _msize(ep->value);
		size += _msize(ep);
	}
	return size;
}

// 0x00466400 (54 B)
epair_t *ParseEpair(const char **data, const char *key)
{
	epair_t *ep = new epair_t;

	ep->next = NULL;
	ep->key = AllocMaterialString(key);
	ep->value = AllocMaterialString(Com_ParseOnLine(data));
	return ep;
}

// 0x00466440 (1135 B)
entity_t *ParseEntity(const char **data, int version, bool flag)
{
	char *token = Com_Parse(data);
	if (!token[0])
		return NULL;
	if (strcmp(token, "{"))
		QE_Error("ParseEntity: { not found");

	entity_t *ent = new entity_t;
	memset(ent, 0, sizeof(entity_t));
	ent->entityId = g_entityId++;
	ent->brushes.oprev = &ent->brushes;
	ent->brushes.onext = &ent->brushes;
	epair_t **epNextPtr = &ent->epairs;

	for (;;)
	{
		token = Com_Parse(data);
		if (!token[0])
		{
			Warning("ParseEntity: EOF without closing brace");
			return NULL;
		}
		if (!strcmp(token, "}"))
			break;
		if (!strcmp(token, "{"))
		{
			brushdef_t *b = Brush_Parse(data, version);
			if (!b)
				break;
			Entity_LinkBrush(ent, b);
		}
		else
		{
			epair_t *ep = new epair_t;
			ep->next = NULL;
			ep->key = AllocMaterialString(token);
			ep->value = AllocMaterialString(Com_ParseOnLine(data));























			assert1(epNextPtr);
			assert1(ep->next == NULL);
			*epNextPtr = ep;
			epNextPtr = &ep->next;
		}
	}

	if (!strcmp(ValueForKey(ent->epairs, "classname"), "group_info"))
		return ent;
	if (flag)
		return ent;

	bool hasBrushes = ent->brushes.onext != &ent->brushes;
	GetVectorForKey(ent, "origin", ent->origin);
	eclass_t *ec = Eclass_ForName(ValueForKey(ent->epairs, "classname"), hasBrushes);
	ent->eclass = ec;
	if (!ec->fixedsize)
	{
		if (ent->brushes.onext == &ent->brushes)
			printf("Warning: Brush entity with no brushes\n");
		return ent;
	}
	if (ent->brushes.onext != &ent->brushes)
	{
		printf("Warning: Fixed size entity with brushes\n");
		ent->brushes.oprev = &ent->brushes;
		ent->brushes.onext = &ent->brushes;
	}
	EntityAssignModel(ent);

	float mins[3], maxs[3], angles[3];
	VectorAdd(ec->mins, ent->origin, mins);
	VectorAdd(ec->maxs, ent->origin, maxs);
	angles[0] = 0;
	angles[1] = 0;
	angles[2] = 0;
	if (ec->nShowFlags & 8)
	{
		char *modelName = ValueForKey(ent->epairs, "model");













		assert(modelName);
		if (modelName[0])
		{
			GetAnglesForEntity(ent, angles);
			Eclass_ForModel(modelName, ent);
		}
	}
	brushdef_t *b = BrushDef_Create(mins, maxs, ec, &ec->texdef);
	if (angles[0] != 0 || angles[1] != 0 || angles[2] != 0)
	{
		float rot[3];
		rot[0] = angles[2];
		rot[1] = angles[0];
		rot[2] = angles[1];
		Brush_RotateFacePlanepts(b, rot, ent->origin);
	}
	Entity_LinkBrush(ent, b);
	return ent;
}

// 0x004668b0 (51 B)
void VectorMidpoint(const float *a, const float *b, float *out)
{
	out[0] = a[0] + (b[0] - a[0]) / 2;
	out[1] = a[1] + (b[1] - a[1]) / 2;
	out[2] = a[2] + (b[2] - a[2]) / 2;
}

// 0x004668f0 (73 B)
void Project_WriteQuotedString(const char *s, FILE *f)
{
	fputc('"', f);
	for (; *s; s++)
	{
		if (*s == '\\' || *s == '"')
			fputc('\\', f);
		fputc(*s, f);
	}
	fputc('"', f);
}

// 0x00466940 (41 B)
void WriteKeyValue(const char *key, FILE *f, const char *value)
{
	Project_WriteQuotedString(key, f);
	fputc(' ', f);
	Project_WriteQuotedString(value, f);
	fputc('\n', f);
}















class CMainFrame; 
struct brushdef_t;


// 0x00466970 (649 B)



void Entity_Write(entity_t *e, bool use_region, FILE *f)
{
	char buf[128];
	NormalFileWrapper wrapper(f);

	if (use_region)
	{
		if (!strcmp(ValueForKey(e->epairs, "classname"), "info_player_start"))
		{
			float origin[3];
			const float *camOrigin = g_pParentWnd->m_pCamWnd->m_Camera.origin;
			origin[0] = camOrigin[0];
			origin[1] = camOrigin[1];
			origin[2] = camOrigin[2];
			fprintf(f, "{\n");
			fprintf(f, "\"classname\" \"info_player_start\"\n");
			fprintf(f, "\"origin\" \"%.0f %.0f %.0f\"\n", origin[0], origin[1], origin[2]);
			fprintf(f, "\"angles\" \"0 %.0f 0\"\n", g_pParentWnd->m_pCamWnd->m_Camera.angles[1]);
			fprintf(f, "}\n");
			return;
		}
		brushdef_t *b;
		for (b = e->brushes.onext; b != &e->brushes; b = b->onext)
		{
			if (!Map_IsBrushFiltered((brushdef_t *)b))
				break;
		}
		if (b == &e->brushes)
			return;
	}
	if (e->eclass->fixedsize)
	{
		sprintf(buf, "%.0f %.0f %.0f", e->origin[0], e->origin[1], e->origin[2]);
		SetKeyValue(e, "origin", buf);
	}
	fprintf(f, "{\n");
	for (epair_t *ep = e->epairs; ep; ep = ep->next)
	{
		const char *value = ep->value;
		Project_WriteQuotedString(ep->key, f);
		fputc(' ', f);
		Project_WriteQuotedString(value, f);
		fputc('\n', f);
	}
	if (!e->eclass->fixedsize)
	{
		int count = 0;
		for (brushdef_t *b = e->brushes.onext; b != &e->brushes; b = b->onext)
		{
			if (use_region && Map_IsBrushFiltered((brushdef_t *)b))
				continue;
			fprintf(f, "// brush %i\n", count);
			count++;
			Brush_Write(b, &wrapper);
		}
	}
	fprintf(f, "}\n");
}

// 0x00466c00 (383 B), stream in ecx
void Entity_WriteSelected(entity_t *e, AbstractFileWrapper *f)
{
	brush_t *b;
	char text[128];

#line 925
	assert(world_entity);
	if (world_entity->def != e)
	{
		for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
		{
			if (b->owner->def == e)
				break;
		}
		if (b == &selected_brushes)
			return;
	}
	if (e->eclass->fixedsize)
	{
		sprintf(text, "%.0f %.0f %.0f", e->origin[0], e->origin[1], e->origin[2]);
		SetKeyValue(e, "origin", text);
	}
	f->Printf("{\n");
	for (epair_t *ep = e->epairs; ep; ep = ep->next)
		f->Printf("\"%s\" \"%s\"\n", ep->key, ep->value);
	if (!e->eclass->fixedsize)
	{
		int count = 0;
		for (b = selected_brushes.next; b != &selected_brushes; b = b->next)
		{
			if (b->owner->def == e)
			{
				f->Printf("// brush %i\n", count++);
				Brush_Write(b->def, f);
			}
		}
	}
	f->Printf("}\n");
}

// 0x00466d80 (1059 B)
extern "C" __declspec(dllimport) int __stdcall MessageBeep(unsigned int uType);















entityInst_t *Entity_Create(eclass_t *ec)
{
	vec3_t mins;
	vec3_t maxs;
	entity_t *e = NULL;
	entityInst_t *inst = NULL;
	bool found = false;

	for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
	{
		if (b->owner == world_entity)
			continue;
		if (ec->fixedsize)
		{
			Sys_Printf("Entity NOT created, can't make a point entity out of brushes\n");
			MessageBeep(0x40);
			return NULL;
		}
		if (found && e != b->def->owner)
		{
			Sys_Printf("Can't merge entities\n");
			MessageBeep(0x40);
			return NULL;
		}
		e = b->def->owner;
		inst = b->owner;
		found = true;
		if (!KeyValueEquals(e, "classname", ec->name))
		{
			Sys_Printf("Can't change entity type from %s to %s; ungroup first\n", ValueForKey(e->epairs, "classname"), ec->name);
			MessageBeep(0x40);
			return NULL;
		}
	}
	if (!found)
	{
		e = new entity_t;
		memset(e, 0, sizeof(entity_t));
		e->entityId = g_entityId++;
		e->brushes.onext = e->brushes.oprev = &e->brushes;
		SetKeyValue(e, "classname", ec->name);
		e->eclass = ec;
		Entity_AddToList(e, &entities);
		inst = Prefab_Init(e, &entityInsts, &active_brushes);
		if (ec->fixedsize)
		{
			const float *origin = e->origin;
			VectorSubtract(selected_brushes.next->def->mins, ec->mins, e->origin);
			VectorAdd(ec->mins, origin, mins);
			VectorAdd(ec->maxs, e->origin, maxs);
			brushdef_t *def = Brush_CreateFromTexdef(ec, &ec->texdef);
			Brush_InitSolid(def, mins, maxs, ec);
			Entity_LinkBrush(e, def);
			BrushDef_Build(def, true, true);




			Select_Delete();
			Brush_AddToList(Brush_AddInstance(def, inst), &selected_brushes);
			g_nUpdateBits = -1;
			return inst;
		}
		for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
		{
			Entity_UnlinkBrush(b->def);
			Entity_LinkBrush(e, b->def);
			brushdef_t *bd = b->def;
			BrushDef_Build(bd, true, true);




			Brush_RemoveFromEntity(b, inst);
		}
		g_nUpdateBits = -1;
		return inst;
	}
#line 1069
	assert1(inst);
	for (brush_t *brushInst = selected_brushes.next; brushInst != &selected_brushes; brushInst = brushInst->next)
	{
		if (brushInst->owner != world_entity)
		{

			assert1(brushInst->owner == inst);
			assert1(brushInst->def->owner == e);
		}
		else
		{
			Entity_UnlinkBrush(brushInst->def);
			Entity_LinkBrush(e, brushInst->def);
			brushdef_t *bd = brushInst->def;
			BrushDef_Build(bd, true, true);




			Brush_RemoveFromEntity(brushInst, inst);
		}
	}
	g_nUpdateBits = -1;
	return inst;
}


// 0x004671b0 (142 B)
void Entity_LinkBrush(entity_t *owner, brushdef_t *b)
{
	if (b->oprev || b->onext)
		QE_Error("Entity_LinkBrush: Allready linked");
	b->owner = owner;
#line 1097
	assertMsg((b->refCount >= 0), "(b->refCount) = %i", b->refCount);
	b->refCount++;
	b->onext = &owner->brushes;
	b->oprev = owner->brushes.oprev;
	owner->brushes.oprev->onext = b;
	owner->brushes.oprev = b;
	Brush_UpdateEntityColor(b);
}

// 0x00467240 (152 B)
void Entity_UnlinkBrush(brushdef_t *b)
{
	if (!b->onext || !b->oprev)
		QE_Error("Entity_UnlinkBrush: Not currently linked");
#line 1115
	assertMsg((b->refCount > 0), "(b->refCount) = %i", b->refCount);
	b->refCount--;
	b->onext->oprev = b->oprev;
	b->oprev->onext = b->onext;
	b->oprev = NULL;
	b->onext = NULL;
	b->owner = NULL;
}

// 0x004672e0 (135 B)
entity_t *Entity_Clone(entity_t *e)
{
	entity_t *n = new entity_t;
	memset(n, 0, sizeof(entity_t));
	n->entityId = g_entityId++;
	n->brushes.onext = n->brushes.oprev = &n->brushes;
	n->eclass = e->eclass;
	n->origin[0] = e->origin[0];
	n->origin[1] = e->origin[1];
	n->origin[2] = e->origin[2];
	for (epair_t *ep = e->epairs; ep; ep = ep->next)
	{
		epair_t *np = new epair_t;
		np->key = AllocMaterialString(ep->key);
		np->value = AllocMaterialString(ep->value);
		np->next = n->epairs;
		n->epairs = np;
	}
	return n;
}

// 0x00467370 (114 B)
int GetUniqueTargetId(int iHint)
{
	int iMin = 0;
	int iMax = 0;
	bool fFound = false;

	for (entity_t *pe = entities.next; pe != NULL && pe != &entities; pe = pe->next)
	{
		int i = IntForKey(pe, "target");
		if (i)
		{
			if (i < iMin)
				iMin = i;
			if (i > iMax)
				iMax = i;
			if (i == iHint)
				fFound = true;
		}
	}
	if (fFound)
		return iMax + 1;
	return iHint;
}

// 0x004673f0 (52 B)
entity_t *FindEntity(const char *key, const char *value)
{
	for (entity_t *e = entities.next; e != &entities; e = e->next)
	{
		if (KeyValueEquals(e, key, value))
			return e;
	}
	return NULL;
}

// 0x00467430 (58 B)
entity_t *FindEntityInt(const char *pszKey, int iValue)
{
	for (entity_t *pe = entities.next; pe != &entities; pe = pe->next)
	{
		if (atoi(ValueForKey(pe, pszKey)) == iValue)
			return pe;
	}
	return NULL;
}

// 0x00467470 (153 B)
void Entity_RebuildBounds(entity_t *e)
{
	vec3_t mins;
	vec3_t maxs;

#line 1220
	assert(e);
	mins[0] = e->eclass->mins[0] + e->origin[0];
	mins[1] = e->eclass->mins[1] + e->origin[1];
	mins[2] = e->eclass->mins[2] + e->origin[2];
	maxs[0] = e->eclass->maxs[0] + e->origin[0];
	maxs[1] = e->eclass->maxs[1] + e->origin[1];
	maxs[2] = e->eclass->maxs[2] + e->origin[2];
	Brush_Build(e->brushes.onext, mins, maxs);
}

// 0x00467510 (200 B)
void EntityAssignModel(entity_t *e)
{
	if (e->eclass && e->eclass->fixedsize && e->eclass->defaultmdl && *e->eclass->defaultmdl)
	{
		const char *modelName = ValueForKey(e->epairs, "model");
#line 1245
		assert(modelName);
		if (stricmp(modelName, e->eclass->defaultmdl))
		{
			SetKeyValue(e, "model", e->eclass->defaultmdl);
			e->version++;
			e->modelClass = NULL;
			e->brushes.onext->modelFailed = 0;
		}
	}
}

// 0x004675e0 (88 B)
void Entity_SetDefaultModelKey(eclass_t *ec, brushdef_t *def)
{
	if (def->owner->eclass && def->owner->eclass->fixedsize && def->owner->eclass->defaultmdl && *def->owner->eclass->defaultmdl)
	{
		SetKeyValue(def->owner, "model", ec->defaultmdl);
		def->owner->version++;
		def->owner->modelClass = NULL;
		def->owner->brushes.onext->modelFailed = 0;
	}
}

// 0x00467640 (59 B)
void GetAnglesForEntity(entity_t *ent, float *vec)
{
	if (HasKey(ent, "angles", 0))
	{
		GetVectorForKey(ent, "angles", vec);
	}
	else
	{
		vec[0] = 0;
		vec[1] = 0;
		vec[2] = 0;
	}
}

// 0x00467680 (237 B)
void Entity_AddRefs(entity_t *entity, int delta)
{
#line 1290
	assert(entity);
	entity->refCount += delta;
#line 1292
	assert(entity->refCount > 0);

	for (brushdef_t *b = entity->brushes.onext; b != &entity->brushes; b = b->onext)
	{
		b->refCount += delta;
#line 1296
		assert(b->refCount > 0);
	}
}

// 0x00467770 (333 B)
entityInst_t *Prefab_Init(entity_t *entDef, entityInst_t *list, brush_t *brushList)
{
#line 1307
	assert(entDef);
	entityInst_t *entInst = new entityInst_t;
	memset(entInst, 0, sizeof(entityInst_t));
	entInst->def = entDef;
#line 1311
	assert1(entInst->modelInst == NULL);
	assert1(entInst->prefab == NULL);
	entInst->version = entDef->version - 1;
	entInst->next = list;
	entInst->prev = list->prev;
	list->prev->next = entInst;
	list->prev = entInst;
	entInst->brushes.ownerNext = &entInst->brushes;
	entInst->brushes.ownerPrev = &entInst->brushes;
	for (brushdef_t *b = entDef->brushes.onext; b != &entDef->brushes; b = b->onext)
		Brush_AddToList(Brush_AddInstance(b, entInst), brushList);
	entDef->refCount++;
	return entInst;
}

// 0x004678c0 (432 B)
void Entity_Free(entityInst_t *e)
{
#line 1336
	assert(e);
	assert(e->def);
	assertMsg((e->def->refCount > 0), "(e->def->refCount) = %i", e->def->refCount);
	assert(e->next);
	assert(e->prev);
	e->next->prev = e->prev;
	e->prev->next = e->next;
	Entity_FreePrefab(e);
	Entity_FreeModelInst(e);
	brush_t *b;
	while ((b = e->brushes.ownerNext) != &e->brushes)
		Brush_Free(b);
	e->def->refCount--;
	if (e->def->refCount == 0)
		EntityDef_Free(e->def);
	delete e;
}

// 0x00467a70 (361 B)
void SetupModelInst(entityInst_t *e)
{
	vec3_t mins;
	vec3_t maxs;

#line 1363
	assert(e);
	if (e->version == e->def->version)
		return;
	Entity_FreePrefab(e);
	if (e->modelInst)
	{
		re.Editor_RemoveModelInst(e->modelInst);
		e->modelInst = NULL;
	}
	if (e->def->eclass->nShowFlags & ECLASS_PREFAB)
		Entity_InitPrefabInst(e, mins, maxs);
	else
		Entity_UpdateModelInst(e, mins, maxs);
#line 1374
	assert(e->brushes.ownerNext != &e->brushes && e->brushes.ownerNext == e->brushes.ownerPrev);
	assert(e->brushes.ownerNext->def && e->brushes.ownerNext->def->refCount >= 2);
	Brush_Build(e->brushes.ownerNext->def, mins, maxs);
	e->version = e->def->version;
}

// 0x00467be0 (286 B): turn the angles so the forward axis lies in the plane of the given normal
void AlignAnglesToNormal(const float *normal, float *angles)
{
	float axis[3][3];

	AngleVectors(angles, axis[0], NULL, NULL);
	float d = DotProduct(axis[0], normal);
	VectorMA(axis[0], -d, normal, axis[0]);
	Vec3Normalize(axis[0]);
	Vec3Cross(normal, axis[0], axis[1]);
	Vec3Normalize(axis[1]);
	VectorCopy(normal, axis[2]);
	AxisToAngles(axis, angles);
}
// 0x00467d00 (204 B): store the "angles" key of a fixed-size entity turned to the normal
void AlignEntityToFace_OrientToFloor(entity_t *ent, const float *normal)
{
	float angles[3];

#line 1402
	assert(ent->eclass->fixedsize);
	if (HasKey(ent, "angles", 0))
		sscanf(ValueForKey(ent->epairs, "angles"), "%f %f %f", &angles[0], &angles[1], &angles[2]);
	else
	{
		angles[0] = 0;
		angles[1] = 0;
		angles[2] = 0;
	}
	AlignAnglesToNormal(normal, angles);
	SetKeyValue(ent, "angles", va("%g %g %g", angles[0], angles[1], angles[2]));
}

// retail end of file: Normal ctor 0x467dd0, Abstract ctor 0x467de0, Printf 0x467df0
inline NormalFileWrapper::NormalFileWrapper(FILE *file) : fp(file) {}
inline AbstractFileWrapper::AbstractFileWrapper() {}

// 0x00467df0 (28 B)
inline void NormalFileWrapper::Printf(const char *fmt, ...)
{
	va_list args;

	va_start(args, fmt);
	vfprintf(fp, fmt, args);
	va_end(args);
}
