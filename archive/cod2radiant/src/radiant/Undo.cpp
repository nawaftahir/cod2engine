#include "stdafx.h"
#include "Undo.h"
#include "../src/universal/assertive.h"
#include <time.h>
#include "../src/universal/q_shared.h"















// Q3 Undo.cpp globals
undo_t *g_undolist;
undo_t *g_lastundo;
undo_t *g_redolist;
undo_t *g_lastredo;
int g_undoMaxSize = 64;
int g_undoSize = 0;
int g_undoMaxMemorySize = 2*1024*1024;
int g_undoMemorySize = 0;
int g_undoId = 1;
int g_redoId = 1;

// level-1 assert: retail passes 1 as the fourth argument
#define assert1(expr) \
	 { \
		static bool s_assertDisable = false; \
		if ( !(expr) && !s_assertDisable ) \
		{ \
			switch ( MyAssertHandler( #expr, __FILE__, __LINE__, 1, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} \
	}


// 0x004431f0 (166 B)
void Undo_LinkBrush(brushdef_t *brush, brushdef_t *list)
{
#line 85
	assertMsg((brush->refCount >= 0), "(brush->refCount) = %i", brush->refCount);
	assert(brush->owner == NULL);

	++brush->refCount;
	brush->onext = list->onext;
	list->onext->oprev = brush;
	list->onext = brush;
	brush->oprev = list;
}


// 0x004432a0 (242 B)
void Undo_UnlinkBrush(brushdef_t *brush) {
	assertMsg((brush->refCount >= 1), "(brush->refCount) = %i", brush->refCount);
	--brush->refCount;

	assert(brush->onext);
	assert(brush->oprev);

	brush->onext->oprev = brush->oprev;
	brush->oprev->onext = brush->onext;
	brush->onext = NULL;
	brush->oprev = NULL;
}

// 0x004433a0 (6 B)
int Undo_MemorySize(void)
{
	return g_undoMemorySize;
}

// 0x004433b0 (476 B)
void Undo_ClearRedo(void)
{
	undo_t *redo = g_redolist;
	while (redo)
	{
		undo_t *nextredo = redo->next;
		brushdef_t *brush = redo->brushlist.onext;
		while (brush != &redo->brushlist)
		{
#line 128
			assert(brush);
			brushdef_t *pNext = brush->onext;
			Undo_UnlinkBrush(brush);
			vassert((brush->refCount == 0), "(brush->refCount) = %i", brush->refCount);
			BrushDef_Free(brush);
			brush = pNext;
		}
		entity_t *entity = redo->entitylist.next;
		while (entity != &redo->entitylist)
		{
#line 136
			assert(entity);
			entity_t *pNext = entity->next;
			assert1(entity->refCount == 1);
			--entity->refCount;
			EntityDef_Free(entity);
			entity = pNext;
		}
		delete redo;
		redo = nextredo;
	}
	g_redolist = NULL;
	g_lastredo = NULL;
	g_redoId = 1;
}

// 0x00443590 (615 B)
void Undo_Clear(void)
{
	Undo_ClearRedo();
	undo_t *undo = g_undolist;
	while (undo)
	{
		undo_t *nextundo = undo->next;
		brushdef_t *brush = undo->brushlist.onext;
		while (brush != &undo->brushlist)
		{
#line 162
			assert(brush);
			brushdef_t *pNext = brush->onext;
			g_undoMemorySize -= BrushDef_MemorySize(brush);
			Undo_UnlinkBrush(brush);
			vassert((brush->refCount == 0), "(brush->refCount) = %i", brush->refCount);
			BrushDef_Free(brush);
			brush = pNext;
		}
		entity_t *entity = undo->entitylist.next;
		while (entity != &undo->entitylist)
		{
#line 171
			assert(entity);
			entity_t *pNext = entity->next;
			g_undoMemorySize -= Entity_MemorySize(entity);
			assert1(entity->refCount == 1);
			--entity->refCount;
			EntityDef_Free(entity);
			entity = pNext;
		}
		g_undoMemorySize -= sizeof(undo_t);
		delete undo;
		undo = nextundo;
	}
	g_undolist = NULL;
	g_lastundo = NULL;
	g_undoSize = 0;
	g_undoMemorySize = 0;
	g_undoId = 1;
}

// 0x00443800 (27 B)
void Undo_SetMaxSize(int size)
{
	Undo_Clear();
	if (size < 1)
		g_undoMaxSize = 1;
	else
		g_undoMaxSize = size;
}

// 0x00443820 (6 B)
int Undo_GetMaxSize(void)
{
	return g_undoMaxSize;
}

// 0x00443830 (30 B)
void Undo_SetMaxMemorySize(int size)
{
	Undo_Clear();
	if (size < 1024)
		g_undoMaxMemorySize = 1024;
	else
		g_undoMaxMemorySize = size;
}

// 0x00443850 (6 B)
int Undo_GetMaxMemorySize(void)
{
	return g_undoMaxMemorySize;
}

// 0x00443860 (553 B)
void Undo_FreeFirstUndo(void)
{
	undo_t *undo = g_undolist;
	g_undolist = g_undolist->next;
	g_undolist->prev = NULL;
	while (undo->brushlist.onext != &undo->brushlist)
	{
		brushdef_t *brush = undo->brushlist.onext;
#line 235
		assert(brush);
		g_undoMemorySize -= BrushDef_MemorySize(brush);
		assert1(brush->refCount == 1);
		Undo_UnlinkBrush(brush);
		vassert((brush->refCount == 0), "(brush->refCount) = %i", brush->refCount);
		BrushDef_Free(brush);
	}
	entity_t *entity = undo->entitylist.next;
	while (entity != &undo->entitylist)
	{
#line 244
		assert(entity);
		entity_t *pNext = entity->next;
		g_undoMemorySize -= Entity_MemorySize(entity);
		assert1(entity->refCount == 1);
		--entity->refCount;
		EntityDef_Free(entity);
		entity = pNext;
	}
	g_undoMemorySize -= sizeof(undo_t);
	delete undo;
	--g_undoSize;
}

// 0x00443a90 (411 B)
void Undo_GeneralStart(char *operation)
{
	Map_CheckConsistency(operation);
	if (g_lastundo)
	{
		if (!g_lastundo->done)
			Sys_Printf("Undo_Start: WARNING last undo not finished.\n");
	}
	undo_t *undo = new undo_t;
	if (!undo)
		return;
	memset(undo, 0, sizeof(undo_t));
	undo->brushlist.onext = &undo->brushlist;
	undo->brushlist.oprev = &undo->brushlist;
	undo->entitylist.next = &undo->entitylist;
	undo->entitylist.prev = &undo->entitylist;
	if (g_lastundo)
		g_lastundo->next = undo;
	else
		g_undolist = undo;
	undo->prev = g_lastundo;
	undo->next = NULL;
	g_lastundo = undo;
	undo->time = Sys_DoubleTime();
	if (g_undoId > g_undoMaxSize * 2 || g_undoId <= 0)
		g_undoId = 1;
	undo->id = g_undoId++;
	undo->done = 0;
	undo->operation = operation;
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
	{
		if (b->def->undoId == undo->id)
			b->def->undoId = 0;
	}
	for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
	{
		if (b->def->undoId == undo->id)
			b->def->undoId = 0;
	}
	for (entity_t *e = entities.next; e && e != &entities; e = e->next)
	{
		if (e->undoId == undo->id)
			e->undoId = 0;
	}
	g_undoMemorySize += sizeof(undo_t);
	g_undoSize++;
	if (g_undoSize > g_undoMaxSize)
		Undo_FreeFirstUndo();
}

// 0x00443c30 (159 B)
bool Undo_BrushInUndo(undo_t *undo, brushdef_t *brush)
{
#line 335
	assert(undo);
	assert(brush);
	if (brush->undoId == g_lastundo->id)
		return true;
	return false;
}

// 0x00443cd0 (150 B)
bool Undo_EntityInUndo(undo_t *undo, entity_t *ent)
{
#line 351
	assert(undo);
	assert(ent);
	if (ent->undoId == undo->id)
		return true;
	if (ent == world_entity->def)
		return true;
	return false;
}

// 0x00443d70 (17 B)
void Undo_Start(char *operation)
{
	Undo_ClearRedo();
	Undo_GeneralStart(operation);
}

// 0x00443d90 (157 B)
void Undo_CloneBrush(brushdef_t *brush)
{
#line 380
	assert(brush);
	assert(g_lastundo);

	if (!Undo_BrushInUndo(g_lastundo, brush))
	{
		brushdef_t *clone = Brush_FullClone(brush);
		clone->ownerId = brush->owner->entityId;
		clone->undoId = brush->undoId;
		clone->owner = NULL;
		Undo_LinkBrush(clone, &g_lastundo->brushlist);
		brush->undoId = g_lastundo->id;
		g_undoMemorySize += BrushDef_MemorySize(clone);
	}
}

// 0x00443e70 (75 B)
void Undo_AddBrush(brushdef_t *brush)
{
	if (!g_lastundo)
	{
		Sys_Printf("Undo_AddBrush: no last undo.\n");
		return;
	}
	if (g_lastundo->entitylist.next != &g_lastundo->entitylist)
		Sys_Printf("Undo_AddBrush: WARNING adding brushes after entity.\n");
	if (brush->owner->eclass->fixedsize)
		Undo_CloneEntity(brush->owner);
	Undo_CloneBrush(brush);
}

// 0x00443ec0 (92 B)
void Undo_AddBrushList(brush_t *list)
{
	if (!g_lastundo)
	{
		Sys_Printf("Undo_AddBrushList: no last undo.\n");
		return;
	}
	if (g_lastundo->entitylist.next != &g_lastundo->entitylist)
		Sys_Printf("Undo_AddBrushList: WARNING adding brushes after entity.\n");
	for (brush_t *b = list->prev; b != list; b = b->prev)
	{
		if (b->def->owner->eclass->fixedsize)
			Undo_CloneEntity(b->def->owner);
		Undo_CloneBrush(b->def);
	}
}

// 0x00443f20 (34 B)
void Undo_StampBrush(brushdef_t *brush)
{
	brush->undoId = g_lastundo->id;
	if (brush->owner->eclass->fixedsize)
		brush->owner->undoId = g_lastundo->id;
}

// 0x00443f50 (44 B)
void Undo_TouchBrush(brushdef_t *brush)
{
	if (!g_lastundo)
		return;
	if (g_lastundo->done)
		return;
	brush->undoId = g_lastundo->id;
	if (brush->owner->eclass->fixedsize)
		brush->owner->undoId = g_lastundo->id;
}

// 0x00443f80 (74 B)
void Undo_TouchBrushList(brush_t *list)
{
	if (!g_lastundo)
		return;
	if (g_lastundo->done)
		return;
	for (brush_t *b = list->next; b != NULL && b != list; b = b->next)
	{
		brushdef_t *def = b->def;
		def->undoId = g_lastundo->id;
		entity_t *owner = def->owner;
		if (owner->eclass->fixedsize)
			owner->undoId = g_lastundo->id;
	}
}

// 0x00443fd0 (229 B)
void Undo_CloneEntity(entity_t *entity)
{
#line 498
	assert(entity);

	if (!Undo_EntityInUndo(g_lastundo, entity))
	{
		entity_t *clone = Entity_Clone(entity);

		vassert((clone->refCount == 0), "(clone->refCount) = %i", clone->refCount);
		++clone->refCount;
		clone->undoId = entity->undoId;
		clone->entityId = entity->entityId;
		entity->undoId = g_lastundo->id;
		Entity_AddToList(clone, &g_lastundo->entitylist);
		g_undoMemorySize += Entity_MemorySize(clone);
	}
}

// 0x004440c0 (70 B)
void Undo_AddEntity(entity_t *ent)
{
	if (!g_lastundo)
	{
		Sys_Printf("Undo_AddEntity: no last undo.\n");
		return;
	}
	Undo_CloneEntity(ent);
	if (ent != world_entity->def)
	{
		for (brushdef_t *b = ent->brushes.onext; b != &ent->brushes; b = b->onext)
			Undo_CloneBrush(b);
	}
}

// 0x00444110 (63 B)
void Undo_TouchEntity(entity_t *ent)
{
	if (!g_lastundo)
		return;
	if (g_lastundo->done)
		return;
	if (ent == world_entity->def)
		return;
	ent->undoId = g_lastundo->id;
	for (brushdef_t *b = ent->brushes.onext; b != &ent->brushes; b = b->onext)
		b->undoId = g_lastundo->id;
}

// 0x00444150 (96 B)
void Undo_End(void)
{
	if (!g_lastundo)
		return;
	if (g_lastundo->done)
		return;
	g_lastundo->done = 1;
	while (g_undoMemorySize > g_undoMaxMemorySize)
	{
		if (g_undolist == g_lastundo)
			break;
		Undo_FreeFirstUndo();
	}
	Sys_MarkMapModified();
	Map_CheckConsistency(g_lastundo->operation);
}

// 0x004441b0 (2119 B)
void Undo_Undo(void)
{
	if (!g_lastundo)
	{
		Sys_Printf("Nothing left to undo.\n");
		return;
	}
	if (!g_lastundo->done)
		Sys_Printf("Undo_Undo: WARNING: last undo not yet finished!\n");
	Map_CheckConsistency(g_lastundo->operation);
	undo_t *undo = g_lastundo;
	if (g_lastundo->prev)
		g_lastundo->prev->next = NULL;
	else
		g_undolist = NULL;
	g_lastundo = g_lastundo->prev;
	undo_t *redo = new undo_t;
	if (!redo)
		return;
	memset(redo, 0, sizeof(undo_t));
	redo->brushlist.onext = &redo->brushlist;
	redo->brushlist.oprev = &redo->brushlist;
	redo->entitylist.next = &redo->entitylist;
	redo->entitylist.prev = &redo->entitylist;
	if (g_lastredo)
		g_lastredo->next = redo;
	else
		g_redolist = redo;
	redo->prev = g_lastredo;
	redo->next = NULL;
	g_lastredo = redo;
	redo->time = Sys_DoubleTime();
	redo->id = g_redoId++;
	redo->done = 1;
	redo->operation = undo->operation;
	Select_Deselect(1);
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
	{
		if (b->def->redoId == redo->id)
			b->def->redoId = 0;
	}
	for (entity_t *e = entities.next; e != &entities; e = e->next)
	{
		if (e->redoId == redo->id)
			e->redoId = 0;
	}
	brush_t *brushInst, *pNextBrush;
	for (brushInst = active_brushes.next; brushInst != &active_brushes; brushInst = pNextBrush)
	{
		pNextBrush = brushInst->next;
		if (brushInst->def->undoId == undo->id)
		{
			brushdef_t *brushDef = brushInst->def;
			brushDef->ownerId = brushDef->owner->entityId;
#line 700
			vassert((brushInst->def->refCount >= 2), "(brushInst->def->refCount) = %i", brushInst->def->refCount);
			Entity_UnlinkBrush(brushInst->def);
			Undo_LinkBrush(brushInst->def, &redo->brushlist);
			Brush_Free(brushInst);
#line 705
			assert1(brushDef->refCount == 1);
		}
	}
	entityInst_t *inst, *pNextInst;
	for (inst = entityInsts.next; inst != &entityInsts; inst = pNextInst)
	{
		pNextInst = inst->next;
		entity_t *entity = inst->def;
		if (entity->undoId == undo->id)
		{
			Entity_RemoveFromList(entity);
			Entity_AddToList(entity, &redo->entitylist);
#line 718
			assert1(entity->refCount == 1);
			++entity->refCount;
			Entity_Free(inst);
#line 721
			assert1(entity->refCount == 1);
		}
	}
	for (entity_t *entity = undo->entitylist.next; entity && entity != &undo->entitylist; entity = undo->entitylist.next)
	{
#line 726
		assert1(entity->refCount == 1);
		g_undoMemorySize -= Entity_MemorySize(entity);
		if (entity->entityId == world_entity->def->entityId)
		{
			entity_t *world = world_entity->def;
			Entity_FreeEpairs(world);
			world_entity->def->epairs = entity->epairs;
			entity->epairs = NULL;
			EntityDef_Free(entity);
		}
		else
		{
			Entity_RemoveFromList(entity);
			Entity_AddToList(entity, &entities);
			entity->redoId = redo->id;
#line 744
			assert1(entity->refCount == 1);
			Prefab_Init(entity, &entityInsts, &active_brushes);
			--entity->refCount;
#line 747
			assert1(entity->refCount == 1);
#line 748
			assert(entity->brushes.onext == &entity->brushes);
#line 749
			assert(entity->brushes.oprev == &entity->brushes);
		}
	}
	for (brushdef_t *brush = undo->brushlist.onext; brush != &undo->brushlist; brush = undo->brushlist.onext)
	{
		g_undoMemorySize -= BrushDef_MemorySize(brush);
		Undo_UnlinkBrush(brush);
		for (inst = entityInsts.next; inst != &entityInsts; inst = inst->next)
		{
			if (inst->def->entityId == brush->ownerId)
			{
				Entity_LinkBrush(inst->def, brush);
				break;
			}
		}
		if (inst == &entityInsts)
		{
			Entity_LinkBrush(world_entity->def, brush);
			inst = world_entity;
		}
		Brush_AddToList(Brush_AddInstance(brush, inst), &selected_brushes);
		brush->redoId = redo->id;
	}
	Sys_Printf("%s undone.\n", undo->operation);
	g_undoMemorySize -= sizeof(undo_t);
	delete undo;
	--g_undoSize;
	if (--g_undoId <= 0)
		g_undoId = g_undoMaxSize * 2;
	g_bScreenUpdates = true;
	for (brush_t *b = selected_brushes.next; b != &selected_brushes; b = b->next)
		Brush_UpdateSpecialMaterialFlag(b->def);
	for (brush_t *b = active_brushes.next; b != &active_brushes; b = b->next)
		Brush_UpdateSpecialMaterialFlag(b->def);
	Map_CheckConsistency("after undo");
	g_nUpdateBits = -1;
}

// 0x00444a00 (1561 B)
void Undo_Redo(void)
{
	if (!g_lastredo)
	{
		Sys_Printf("Nothing left to redo.\n");
		return;
	}
	if (g_lastundo)
	{
		if (!g_lastundo->done)
			Sys_Printf("WARNING: last undo not finished.\n");
	}
	Map_CheckConsistency(g_lastredo->operation);
	undo_t *redo = g_lastredo;
	if (g_lastredo->prev)
		g_lastredo->prev->next = NULL;
	else
		g_redolist = NULL;
	g_lastredo = g_lastredo->prev;
	Undo_GeneralStart(redo->operation);
	Select_Deselect(1);
	brush_t *b, *pNextBrush;
	for (b = active_brushes.next; b != &active_brushes; b = pNextBrush)
	{
		pNextBrush = b->next;
		brushdef_t *brushDef = b->def;
		if (brushDef->redoId == redo->id)
		{
#line 845
			vassert((brushDef->refCount >= 2), "(brushDef->refCount) = %i", brushDef->refCount);
			brushDef->ownerId = brushDef->owner->entityId;
			Entity_UnlinkBrush(brushDef);
			Undo_LinkBrush(brushDef, &g_lastundo->brushlist);
			g_undoMemorySize += BrushDef_MemorySize(brushDef);
			Brush_Free(b);
		}
	}
	entityInst_t *inst, *pNextInst;
	for (inst = entityInsts.next; inst != &entityInsts; inst = pNextInst)
	{
		pNextInst = inst->next;
		entity_t *entity = inst->def;
		if (entity->redoId == redo->id)
		{
			Entity_RemoveFromList(entity);
			Entity_AddToList(entity, &g_lastundo->entitylist);
#line 863
			assert1(entity->refCount == 1);
			++entity->refCount;
			Entity_Free(inst);
#line 866
			assert1(entity->refCount == 1);
			g_undoMemorySize += Entity_MemorySize(entity);
		}
	}
	for (entity_t *entity = redo->entitylist.next; entity && entity != &redo->entitylist; entity = redo->entitylist.next)
	{
		if (entity->entityId == world_entity->def->entityId)
		{
			entity_t *world = world_entity->def;
			Entity_FreeEpairs(world);
			world_entity->def->epairs = entity->epairs;
			EntityDef_Free(entity);
		}
		else
		{
			Entity_RemoveFromList(entity);
			Entity_AddToList(entity, &entities);
#line 887
			assert1(entity->refCount == 1);
			Prefab_Init(entity, &entityInsts, &active_brushes);
			--entity->refCount;
#line 890
			assert1(entity->refCount == 1);
#line 891
			assert(entity->brushes.onext == &entity->brushes);
#line 892
			assert(entity->brushes.oprev == &entity->brushes);
		}
	}
	for (brushdef_t *brush = redo->brushlist.onext; brush != &redo->brushlist; brush = redo->brushlist.onext)
	{
		Undo_UnlinkBrush(brush);
		for (inst = entityInsts.next; inst != &entityInsts; inst = inst->next)
		{
			if (inst->def->entityId == brush->ownerId)
			{
				Entity_LinkBrush(inst->def, brush);
				break;
			}
		}
		if (inst == &entityInsts)
			Entity_LinkBrush(world_entity->def, brush);
		Brush_AddToList(Brush_AddInstance(brush, inst), &selected_brushes);
	}
	Undo_End();
	Sys_Printf("%s redone.\n", redo->operation);
	--g_redoId;
	delete redo;
	g_bScreenUpdates = true;
	Map_CheckConsistency("after redo");
	g_nUpdateBits = -1;
}

// 0x00445020 (14 B)
bool Undo_HasRedo(void)
{
	return g_lastredo != NULL;
}

// 0x00445030 (25 B)
int Undo_UndoAvailable(void)
{
	if (g_lastundo)
	{
		if (g_lastundo->done)
			return true;
	}
	return false;
}
