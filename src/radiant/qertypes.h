#pragma once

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

struct radMat_t
{
	void *handle;
	const char *name;
	unsigned char inuse;
	unsigned char gameFlags;
	unsigned char usage;
	short toolFlags;
	int locale;
	int size[2]; // width, height
	int surfaceFlags;
	int contents;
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
	float st[2][2];
	float normal[3];
	unsigned char color[4];
	unsigned char savedSt[0x34-0x2c];
	unsigned int flags;
};

struct patchMesh_t
{
	int width;
	int height;
	int contents;
	int toolFlags;
	int type;
	int subDivType;
	radMat_t *radMat[2];
	radMat_t *savedRadMat;
	PatchControl ctrl[16][16];
	void *cache_3824;
	brushdef_t *symbiot;
	short version;
	unsigned char undoSaved;
	unsigned char flag_382f;
	unsigned char saved_382f[4];
	float sampleSize;
};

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

struct brushdef_t
{
	brushdef_t *oprev;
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
	bool hasToolFlag2;
	short version;
	patchMesh_t *patch;

	bool AllFacesHaveContents(int mask);
	bool AnyFaceHasSurfaceFlags(int mask);
};

struct brush_t
{
	brush_t *prev; // links in active/selected
	brush_t *next;
	entityInst_t *owner;
	brush_t *ownerNext;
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
