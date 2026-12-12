#pragma once

// Map types shared by the whole editor (Q3Radiant qertypes.h). Offsets are retail; names are Q3's or
// the assert strings' where one fits, field_<offset> where nothing proves a name.
#include <windows.h>
#include "../src/universal/com_math.h"

struct brush_t;
struct brushdef_t;
struct entity_t;
struct entityInst_t;

struct epair_t
{
	epair_t *next;
	char *key;
	char *value;
};

// a material as the texture window and the map use it (Q3Radiant qtexture_t)
struct radMat_t
{
	void *handle;
	const char *name;
	unsigned char inuse;
	unsigned char drawFlags;
	unsigned char usage;
	short materialFlags;
	int localeBits;
	int size[2]; // width, height
	int contents;
	int flags;
	radMat_t *next;
};

struct texdef_t
{
	radMat_t *radMat;
	float scale[2];
	float shift[2];
	float rotate;
	float crossterm;
};

struct winding_t
{
	int pointCount;
	vec3_t points[8]; // variable sized
};

struct plane_t
{
	vec3_t normal;
	double dist;
	int type;
};

struct face_t
{
	vec3_t planepts[3];
	texdef_t texdef[2];
	texdef_t lmTexdef;
	int contents;
	int toolFlags;
	plane_t plane;
	winding_t *w;
	unsigned char color[4];
};

struct faceRender_t
{
	void *matHandle;
	int vertCount;
	void *vertHandle;
};

struct PatchControl
{
	struct { float xyz[3]; } qv;
	float st[2][2]; // Retail active texture coordinate sets at +0x0c, +0x14
	float normal[3];
	unsigned char color_28[4];
	unsigned char savedSt[0x34-0x2c];
	unsigned int flags_34; // Retail 0x425840 tests bit 1 at control +0x34
};

struct patchMesh_t
{
	int width;
	int height;
	int contents;
	int toolFlags;
	int type;
	int subDivType;
	radMat_t *radMat[2]; // texture, lightmap
	radMat_t *savedRadMat; // radMat[activeMaterial] before a preview
	PatchControl ctrl[16][16];
	void *cache_3824;
	brushdef_t *symbiot;
	short version;
	unsigned char undoSaved;
	unsigned char flag_382f; // CoD2 0x425820 writes the byte on mode 1
	unsigned char saved_382f[4];
	float value_3834; // CoD2 0x425820 stores the value when enabled
};

// a patch as drawn: one per instance of the brush that holds it
struct patch_t
{
	patchMesh_t *def;
	short version;
	unsigned char selected;
	void *matHandle;
	void *vertHandle;
	int vertCount;
	int indexCount;
	unsigned short *indices[2];
};

// the brush itself, shared by every instance of it
struct brushdef_t
{
	brushdef_t *oprev; // links in entity_t
	brushdef_t *onext;
	entity_t *owner;
	int unused0c;
	int undoId;
	int redoId;
	int ownerId; // entityId of the owner entity for undo
	int refCount;
	vec3_t mins;
	vec3_t maxs;
	int faceCount;
	face_t *faces;
	bool modelFailed;
	bool hasSurfFlag2; // a face has a surface flag 2 material
	short version;
	patchMesh_t *patch;

	bool AllFacesHaveSurfaceFlags(int mask);
	bool AnyFaceHasContents(int mask);
};

// one placed brush: a node of the active or selected list
struct brush_t
{
	brush_t *prev; // links in active/selected
	brush_t *next;
	entityInst_t *owner;
	brush_t *ownerNext; // links in entityInst_t
	brush_t *ownerPrev;
	brushdef_t *def;
	int faceCount;
	faceRender_t *faces;
	patch_t *patch;
	short version;
	bool hiddenBrush;
};

struct entitymodel_t
{
	entitymodel_t *next;
	void *handle;
	struct
	{
		entity_t *prev;
		entity_t *next;
	} entities;
	unsigned char pad_10[0x74];
};

#define MAX_FLAGS 8

struct eclass_t
{
	eclass_t *next;
	char *name;
	int fixedsize;
	vec3_t mins, maxs;
	vec4_t color;
	texdef_t texdef;
	char *comments;
	char flagnames[MAX_FLAGS][32];
	entitymodel_t *model;
	char *defaultmdl;
	char *modelpath;
	unsigned int nShowFlags;
};

// the entity itself, shared by every instance of it
struct entity_t
{
	entity_t *prev;
	entity_t *next;
	brushdef_t brushes;
	eclass_t *eclass;
	eclass_t *modelClass;
	vec3_t origin;
	epair_t *epairs;
	short version;
	int undoId;
	int redoId;
	int entityId;
	int refCount;
};

// one placed entity, on its own in the map or inside a prefab
struct entityInst_t
{
	entityInst_t *prev;
	entityInst_t *next;
	entity_t *def;
	brush_t brushes;
	void *modelInst;
	entityInst_t *prefab;
	short version;
};

struct edTrace_t
{
	brush_t *brush;
	faceRender_t *face;
	float dist;
	bool selected;
	vec3_t normal;
};

// selected face record: brush, face, index
struct SelFace
{
	brush_t *brush;
	faceRender_t *face;
	int index;
};

typedef char radMatSize[(sizeof(radMat_t) == 0x28) ? 1 : -1];
typedef char faceSize[(sizeof(face_t) == 0xa8) ? 1 : -1];
typedef char patchSize[(sizeof(patch_t) == 0x20) ? 1 : -1];
typedef char brushdefSize[(sizeof(brushdef_t) == 0x48) ? 1 : -1];
typedef char brushSize[(sizeof(brush_t) == 0x28) ? 1 : -1];
typedef char entitymodelSize[(sizeof(entitymodel_t) == 0x84) ? 1 : -1];
typedef char eclassSize[(sizeof(eclass_t) == 0x164) ? 1 : -1];
typedef char entitySize[(sizeof(entity_t) == 0x7c) ? 1 : -1];
typedef char entityInstSize[(sizeof(entityInst_t) == 0x40) ? 1 : -1];
