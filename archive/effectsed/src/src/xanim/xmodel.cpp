#include "../universal/com_memory.h"
#include "../qcommon/qcommon.h"
#include "xanim_public.h"
#include "../script/script_public.h"

#define DOBJ_MAX_PARTS 128
#define MAX_LODS 4

struct XModelDefault
{
	unsigned short boneNames[1];
	XBoneHierarchy hierarchy;
	XModelParts modelParts;
	XModelSurfs modelSurf;
	XBoneInfo boneInfo;
	unsigned char partClassification[1];
	unsigned short surfNames[1];
};

static int g_xmodelOptimize = 0;
__declspec(align(16)) XModelDefault g_default;

XModel *XModelFindExisting(const char *name);
const char *XModelGetLodName(const XModel *model, int lod);
int XModelGetCollisionLod(const XModel *model);
struct Material *XModelGetSkins(const XModel *model);
int XModelGetMemUsage(const XModel *model);
bool Com_ValidXModelName(const char *name);

qboolean XModelBad(XModel *model)
{
#line 39
	assert(model);

	return model->bad;
}

void XModelSetOptimize(int optimize)
{
	g_xmodelOptimize = optimize;
}

void XModelPartsFree(XModelParts *model)
{
	int i, numBones;
	unsigned short *names;

#line 76
	assert(model);
	names = model->hierarchy->names;
	numBones = model->numBones;
	for (i = 0; i < numBones; ++i)
		SL_RemoveRefToString(names[i]);
}

void XModelFree(XModel *model)
{
	int i;
	int j;

	if (XModelBad(model))
		return;

	for (i = 0; i < MAX_LODS; ++i)
	{
		if (model->lodInfo[i].surfNames)
		{
			for (j = 0; j < model->lodInfo[i].numsurfs; ++j)
				SL_RemoveRefToString(model->lodInfo[i].surfNames[j]);
			model->lodInfo[i].surfNames = 0;
		}
	}
}

XModelParts *XModelPartsFindData(const char *name)
{
	return (XModelParts *)Hunk_FindDataForFile(FILEDATA_XMODELPARTS, name);
}

// no callers in this exe
const char *XModelPartsSetData(const char *name, XModelParts *modelParts, void *(*Alloc)(int))
{
	return Hunk_SetDataForFile(FILEDATA_XMODELPARTS, name, modelParts, Alloc);
}

XModelSurfs *XModelSurfsFindData(const char *name)
{
	return (XModelSurfs *)Hunk_FindDataForFile(FILEDATA_XMODELSURFS, name);
}

// no callers in this exe
const char *XModelSurfsSetData(const char *name, XModelSurfs *modelSurfs, void *(*Alloc)(int))
{
	return Hunk_SetDataForFile(FILEDATA_XMODELSURFS, name, modelSurfs, Alloc);
}

XModel *XModelFindExisting(const char *name)
{
	return (XModel *)Hunk_FindDataForFile(FILEDATA_XMODEL, name);
}

void XModelReplace(XModel *model, XModel *replacement)
{
	const char *name;
	int i;
	int j;
	XModelLodInfo *lodInfo;

	if (XModelBad(replacement))
		Com_Error(ERR_DROP, "Could not load replacement model.");

	name = model->name;
	XModelFree(model);
	*model = *replacement;
	model->name = name;

	for (i = 0; i < MAX_LODS; ++i)
	{
		lodInfo = &model->lodInfo[i];
		if (lodInfo->surfNames)
		{
			for (j = 0; j < lodInfo->numsurfs; ++j)
				SL_AddRefToString(lodInfo->surfNames[j]);
		}
	}
}


XModel *XModelPrecache(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int))
{
	XModel *model;

	model = (XModel *)Hunk_FindDataForFile(FILEDATA_XMODEL, name);
	if (model)
		return model;

	model = XModelLoad(name, Alloc, AllocColl);
	if (model)
	{
		model->name = Hunk_SetDataForFile(FILEDATA_XMODEL, name, model, Alloc);
		return model;
	}

	// retail tool build: no default model fallback
	return 0;
}

unsigned short *XModelBoneNames(XModel *model)
{
	return model->parts->hierarchy->names;
}

int XModelGetBoneIndex(const XModel *model, unsigned int name)
{
	XModelParts *modelParts;
	int numBones;
	unsigned short *boneNames;
	int localBoneIndex;

	modelParts = model->parts;
	numBones = modelParts->numBones;
	boneNames = modelParts->hierarchy->names;
#line 353
	assert(numBones < DOBJ_MAX_PARTS);

	for (localBoneIndex = numBones - 1; localBoneIndex >= 0; --localBoneIndex)
	{
		if (name == boneNames[localBoneIndex])
			return localBoneIndex;
	}

	return localBoneIndex;
}

void XModelGetBounds(const XModel *model, float *mins, float *maxs)
{
	VectorCopy(model->mins, mins);
	VectorCopy(model->maxs, maxs);
}

const char *XModelGetLodName(const XModel *model, int lod)
{
#line 384
	assert(lod >= 0);

	return model->lodInfo[lod].filename;
}

int XModelGetContents(const XModel *model)
{
#line 396
	assert(model);

	return model->contents;
}

int XModelGetCollisionLod(const XModel *model)
{
	return model->collLod;
}

struct Material *XModelGetSkins(const XModel *model)
{
	return model->xskins;
}

int XModelGetMemUsage(const XModel *model)
{
	return model->memUsage;
}

int XModelTraceLine(const XModel *model, trace_t *results, DObjAnimMat *boneMtxList, const float *localStart, const float *localEnd, int contentmask)
{
	return -1;
}

bool Com_ValidXModelName(const char *name)
{
	return !strnicmp(name, "xmodel", 6) && (name[6] == '/' || name[6] == '\\');
}

#include "../renderer/tr_public.h"

int xmodel_unk_e23438; // read only by XModel_LoadSurface; name from the client source

void *XModel_AllocSurface(void)
{
#line 613
	assert(re.AllocLoad_XSurface);
	return re.AllocLoad_XSurface();
}

void XModel_LoadSurface(void *arg0)
{
#line 626
	assert(re.Load_XSurfaceGlue);
	re.Load_XSurfaceGlue(arg0, xmodel_unk_e23438);
}

