#pragma once

// the open map

extern entityInst_t entityInsts;
extern char currentmap[];
extern int modified;
extern int region_active;
extern brush_t filtered_brushes;
extern entity_t entities;
extern float region_mins[3];
extern float region_maxs[3];
extern int prefabStackLevel;

void Map_Free();
extern "C" void Map_BuildBrushData();
void Map_NewMap();
int Map_LoadEntities(const char *filename, entity_t *entList);
void Map_LoadFile(const char *filename);
void Map_SaveFile(const char *filename, bool use_region);
void Map_New();
void AddRegionBrushes();
bool Map_IsBrushFiltered(brushdef_t *b);
void Map_RemoveRegion();
void Map_ApplyRegion();
extern "C" void Map_RegionSelectedBrushes();
extern "C" void Map_RegionXY();
void Map_RegionTallBrush();
void Map_RegionBrush();
bool Entity_IsExportable(entity_t *e);
void Map_DeleteExportables();
void Map_ImportBuffer(const char **data, int version);
void Map_ImportFile(const char *filename);
void Map_SaveSelected(const char *filename);
void Map_WriteEntitiesToFile(CFile *file);
void EntityList_ClearModelClass(entityInst_t *begin, entityInst_t *end, entityInst_t *skip, eclass_t *model);
void FreePrefabLevel(entityInst_t *begin, entityInst_t *end, entityInst_t *skip, eclass_t *model);
void Prefab_NextLevel(brush_t *brush);
bool Prefab_IsEntered();
void Prefab_PrevLevel();
void Prefab_LevelBack();
bool Map_IsAnyLevelModified();
void Map_InvalidateVisuals();
