#pragma once

// entity classes read from the .def headers

extern eclass_t *eclass;

void CleanUpEntities();
void Model_FreeMapModels();
void Eclass_FreeModel(eclass_t *target);
eclass_t *Eclass_InitFromText(char *text);
bool Eclass_hasModel(eclass_t *e);
void Eclass_InsertAlphabetized(eclass_t **head, eclass_t *e);
void Init_ScanFiles(const char *filename, int fromPaks);
void Eclass_InitForSourceDirectory(char *path);
eclass_t *Eclass_ForName(const char *name, int hasBrushes);
eclass_t *Eclass_ForModel(const char *name, entity_t *ent);
