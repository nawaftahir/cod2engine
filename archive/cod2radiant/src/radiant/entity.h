#pragma once

// entities and their key/value pairs

char *ValueForKey(epair_t *&e, const char *key);
char *ValueForKey(entity_t *ent, const char *key);
void Entity_FreePrefab(entityInst_t *inst);
void Entity_UpdateModelInst(entityInst_t *ent, float *mins, float *maxs);
void Entity_GetOrientation(entity_t *ent, orientation_t *or);
void Entity_InvalidateVis(entityInst_t *inst);
void Checkkey_Model(entity_t *e, const char *key);
void Checkkey_Color(entity_t *ent, const char *key);
void SetKeyValue(entity_t *e, const char *key, const char *value);
void DeleteKey(epair_t *&e, const char *key);
void DeleteKey(entity_t *e, const char *key);
void GetVectorForKey(entity_t *ent, const char *key, float *vec);
bool HasKey(entity_t *ent, const char *key, int unused0);
bool Entity_HasKeySubstr(entity_t *ent, const char *sub);
bool KeyValueEquals(entity_t *ent, const char *key, const char *value);
bool KeySubstringValueEquals(entity_t *ent, const char *sub, const char *value);
bool KeyValueContains(entity_t *ent, const char *sub, const char *key);
bool Entity_HasKeySubstrValueSubstr(entity_t *ent, const char *keySub, const char *valueSub);
bool AnyKeyValueEquals(entity_t *ent, const char *value);
bool Entity_HasValueSubstr(entity_t *ent, const char *sub);
bool PMESH_IsWeldContainer(const char *classname);
void Entity_FreeEpairs(entity_t *e);
void Entity_AddToList(entity_t *e, entity_t *list);
void Entity_RemoveFromList(entity_t *e);
void EntityDef_Free(entity_t *e);
int Entity_MemorySize(entity_t *e);
entity_t *ParseEntity(const char **data, int version, bool flag);
void Project_WriteQuotedString(const char *s, FILE *f);
void Entity_Write(entity_t *e, bool use_region, FILE *f);
void Entity_WriteSelected(entity_t *e, AbstractFileWrapper *f);
entityInst_t *Entity_Create(eclass_t *ec);
void Entity_LinkBrush(entity_t *owner, brushdef_t *b);
void Entity_UnlinkBrush(brushdef_t *b);
entity_t *Entity_Clone(entity_t *e);
entity_t *FindEntity(const char *key, const char *value);
void Entity_RebuildBounds(entity_t *e);
void EntityAssignModel(entity_t *e);
void Entity_SetDefaultModelKey(eclass_t *ec, brushdef_t *def);
void GetAnglesForEntity(entity_t *ent, float *vec);
entityInst_t *Prefab_Init(entity_t *entDef, entityInst_t *list, brush_t *brushList);
void Entity_Free(entityInst_t *e);
void SetupModelInst(entityInst_t *e);
void AlignEntityToFace_OrientToFloor(entity_t *ent, const float *normal);
