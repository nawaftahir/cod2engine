#pragma once

// one undo step (Q3Radiant Undo.cpp)
typedef struct undo_s
{
	double time;
	int id;
	int done;
	char *operation;
	brushdef_t brushlist;
	entity_t entitylist;
	undo_s *prev;
	undo_s *next;
} undo_t;

extern undo_t *g_lastundo;
extern undo_t *g_lastredo;

void Undo_Clear();
void Undo_SetMaxSize(int size);
void Undo_FreeFirstUndo();
void Undo_GeneralStart(char *operation);
void Undo_Start(char *operation);
void Undo_CloneBrush(brushdef_t *brush);
void Undo_AddBrush(brushdef_t *brush);
void Undo_AddBrushList(brush_t *list);
void Undo_TouchBrush(brushdef_t *brush);
void Undo_TouchBrushList(brush_t *list);
void Undo_CloneEntity(entity_t *entity);
void Undo_AddEntity(entity_t *ent);
void Undo_TouchEntity(entity_t *ent);
void Undo_End();
void Undo_Undo();
void Undo_Redo();
int Undo_UndoAvailable();
