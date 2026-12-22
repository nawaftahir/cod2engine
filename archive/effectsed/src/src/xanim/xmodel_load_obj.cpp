#include "../universal/assertive.h"
#include <math.h>
#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "../universal/com_files.h"
#include "xanim_public.h"
#include "../universal/com_memory.h"
#include "../script/script_public.h"

struct XSurface;

#include "../renderer/tr_public.h"

#line 18
int xmodelLoad_unreferenced = 0; // unreferenced; its name is not known
#include "../universal/com_math.h"


static void ConsumeQuat(const unsigned char **pos, short *out)
{
	int iQ[4];
	int temp;

	out[0] = XModelDataReadShort(pos);
	out[1] = XModelDataReadShort(pos);
	out[2] = XModelDataReadShort(pos);

	iQ[0] = out[0];
	iQ[1] = out[1];
	iQ[2] = out[2];
	temp = 1073676289 - iQ[2] * iQ[2] - iQ[1] * iQ[1] - iQ[0] * iQ[0];
	iQ[3] = temp > 0 ? (int)floor(I_sqrt((float)temp) + 0.5f) : 0;
	assert(iQ[3] == (short)iQ[3]);
	out[3] = iQ[3];
}

static void XModelCalcBasePose(XModelParts_s *modelParts)
{
	int numRootBones;
	short *quats;
	float *trans;
	XBoneHierarchy *hierarchy;
	int numBones;
	DObjAnimMat *quatTrans;
	unsigned char *parentList;
	vec4_t tempQuat;

	hierarchy = modelParts->hierarchy;
	parentList = hierarchy->parentList;
	numBones = modelParts->numBones;
	quats = modelParts->quats;
	trans = modelParts->trans;
	quatTrans = &modelParts->skel.Mat;
	numRootBones = modelParts->numRootBones;

	for ( ; numRootBones; --numRootBones, ++quatTrans )
	{
		VectorClear(quatTrans->quat);
		quatTrans->quat[3] = 1.0f;
		VectorClear(quatTrans->trans);
		quatTrans->transWeight = 2.0f;
	}

	numRootBones = numBones - modelParts->numRootBones;

	while ( numRootBones )
	{
		tempQuat[0] = (float)quats[0] * 0.000030518509f;
		tempQuat[1] = (float)quats[1] * 0.000030518509f;
		tempQuat[2] = (float)quats[2] * 0.000030518509f;
		tempQuat[3] = (float)quats[3] * 0.000030518509f;

		QuatMultiply(tempQuat, (quatTrans - *parentList)->quat, quatTrans->quat);
		DObjCalcTransWeight(quatTrans);
		MatrixTransformVectorQuatTrans(trans, quatTrans - *parentList, quatTrans->trans);

		--numRootBones;
		quats += 4;
		trans += 3;
		++quatTrans;
		++parentList;
	}

	memset(&modelParts->skel, 255, 0x10u);
	memset(modelParts->skel.partBits.skel, 255, sizeof(modelParts->skel.partBits.skel));
}

#line 94
static XModelParts_s *XModelPartsLoadFile(XModel *model, const char *name, void *(*Alloc)(int))
{
	int size;
	int fileSize;
	short *quats;
	short version;
	unsigned int len;
	float *trans;
	int i;
	int num;
	short numChildBones;
	short numRootBones;
	short numBones;
	byte *parentList;
	unsigned short *boneNames;
	XBoneHierarchy *boneHiearchy;
	const unsigned char *pos;
	void *buf;
	char filename[64];
	XModelParts_s *modelParts;
	int index;

	if (Com_sprintf(filename, sizeof(filename), "xmodelparts/%s", name) < 0)
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return 0;
	}
	fileSize = FS_ReadFile(filename, &buf);

	if (fileSize < 0)
	{
		assert(!buf);
		Com_Printf("^1ERROR: xmodelparts '%s' not found\n", name);
		return 0;
	}

	if (fileSize == 0)
	{
		Com_Printf("^1ERROR: xmodelparts '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}

	assert(buf);
	pos = (const unsigned char *)buf;
	version = XModelDataReadShort(&pos);

	if (version != XMODEL_VERSION)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodelparts '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return 0;
	}

	numChildBones = XModelDataReadShort(&pos);
	numRootBones = XModelDataReadShort(&pos);
	numBones = numChildBones + numRootBones;
	size = sizeof(*boneNames) * numBones;
	boneNames = (unsigned short *)Alloc(size);
	model->memUsage += size;

	if (numBones >= 128)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodel '%s' has more than %d bones\n", name, 127);
		return 0;
	}

	size = numChildBones + sizeof(XBoneHierarchy) - 1;
	boneHiearchy = (XBoneHierarchy *)Alloc(size);
	model->memUsage += size;
	boneHiearchy->names = boneNames;
	parentList = boneHiearchy->parentList;

	size = sizeof(DObjAnimMat) * numBones + sizeof(XModelParts_s) - sizeof(DObjAnimMat);
	modelParts = (XModelParts_s *)Alloc(size);
	model->memUsage += size;
	modelParts->hierarchy = boneHiearchy;

	if (numChildBones)
	{
		size = 4 * sizeof(short) * numChildBones;
		modelParts->quats = (short *)Alloc(size);
		model->memUsage += size;

		size = 4 * sizeof(float) * numChildBones;
		modelParts->trans = (float *)Alloc(size);
		model->memUsage += size;
	}
	else
	{
		modelParts->quats = 0;
		modelParts->trans = 0;
	}

	size = numBones;
	modelParts->partClassification = (byte *)Alloc(size);
	model->memUsage += size;

	modelParts->numBones = numBones;
	modelParts->numRootBones = numRootBones;

	quats = modelParts->quats;
	trans = modelParts->trans;

#line 205
	for (i = numRootBones; i < numBones; )
	{
		index = *pos++;
		assert(index >= 0);
		assert(index < i);
		*parentList = i - index;
		assert(i - index == *parentList);
		trans[0] = XModelDataReadFloat(&pos);
		trans[1] = XModelDataReadFloat(&pos);
		trans[2] = XModelDataReadFloat(&pos);
		ConsumeQuat(&pos, quats);
		++i;
		quats += 4;
		trans += 3;
		++parentList;
	}

	for (num = 0; num < numBones; ++num)
	{
		len = strlen((const char *)pos) + 1;
		boneNames[num] = SL_GetStringOfLen((const char *)pos, 0, len, 10);
		pos += len;
	}
	memcpy(modelParts->partClassification, pos, numBones);
	pos += numBones;
	FS_FreeFile(buf);
	XModelCalcBasePose(modelParts);

	return modelParts;
}

static bool XModelLoadConfigFile(const char *name, const unsigned char **pos, XModelConfig *config)
{
	short version;
	int i;

	version = XModelDataReadShort(pos);

	if (version != XMODEL_VERSION)
	{
		Com_Printf("^1ERROR: xmodel '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return false;
	}

	config->flags = *(*pos)++;

	config->mins[0] = XModelDataReadFloat(pos);
	config->mins[1] = XModelDataReadFloat(pos);
	config->mins[2] = XModelDataReadFloat(pos);
	config->maxs[0] = XModelDataReadFloat(pos);
	config->maxs[1] = XModelDataReadFloat(pos);
	config->maxs[2] = XModelDataReadFloat(pos);

	for (i = 0; i < 4; i++)
	{
		config->entries[i].dist = XModelDataReadFloat(pos);
		strcpy(config->entries[i].filename, (const char *)*pos);
		*pos += strlen((const char *)*pos) + 1;
	}

	config->collLod = XModelDataReadInt(pos);
	return true;
}

#line 273
static void XModelLoadCollData(const unsigned char **pos, XModel *model, void *(*AllocColl)(int), const char *name)
{
	int j;
	int i;
	XModelCollSurf_s *surf;
	XModelCollTri_s *tri;

	assert(!model->contents);
	model->numCollSurfs = XModelDataReadInt(pos);
	if (!model->numCollSurfs)
	{
		assert(!model->collSurfs);
		return;
	}

#line 292
	model->collSurfs = (XModelCollSurf_s *)AllocColl(sizeof(XModelCollSurf_s) * model->numCollSurfs);

	for (i = 0; i < model->numCollSurfs; ++i)
	{
		surf = &model->collSurfs[i];
		surf->numCollTris = XModelDataReadInt(pos);
		assert(surf->numCollTris);
		surf->collTris = (XModelCollTri_s *)AllocColl(sizeof(XModelCollTri_s) * surf->numCollTris);

		for (j = 0; j < surf->numCollTris; ++j)
		{



			tri = &surf->collTris[j];
			tri->plane[0] = XModelDataReadFloat(pos);
			tri->plane[1] = XModelDataReadFloat(pos);
			tri->plane[2] = XModelDataReadFloat(pos);
			tri->plane[3] = XModelDataReadFloat(pos);
			assertMsg(I_fabs( Vec3Length( tri->plane ) - 1.0f ) < 0.01f, "%s", name);
			tri->svec[0] = XModelDataReadFloat(pos);
			tri->svec[1] = XModelDataReadFloat(pos);
			tri->svec[2] = XModelDataReadFloat(pos);
			tri->svec[3] = XModelDataReadFloat(pos);
			tri->tvec[0] = XModelDataReadFloat(pos);
			tri->tvec[1] = XModelDataReadFloat(pos);
			tri->tvec[2] = XModelDataReadFloat(pos);
			tri->tvec[3] = XModelDataReadFloat(pos);
		}

#line 326
		surf->mins[0] = XModelDataReadFloat(pos) - 0.001f;
		surf->mins[1] = XModelDataReadFloat(pos) - 0.001f;
		surf->mins[2] = XModelDataReadFloat(pos) - 0.001f;
		surf->maxs[0] = XModelDataReadFloat(pos) + 0.001f;
		surf->maxs[1] = XModelDataReadFloat(pos) + 0.001f;
		surf->maxs[2] = XModelDataReadFloat(pos) + 0.001f;
		surf->boneIdx = XModelDataReadInt(pos);
		surf->contents = XModelDataReadInt(pos) & 0xDFFFFFFB;

		assert(!surf->contents || (surf->boneIdx >= 0));
		surf->surfFlags = XModelDataReadInt(pos);
		model->contents |= surf->contents;
	}
}

static XModelParts_s *XModelPartsPrecache(XModel *model, const char *name, void *(*Alloc)(int))
{
	XModelParts_s *parts;

	parts = XModelPartsFindData(name);
	if (parts)
		return parts;
	parts = XModelPartsLoadFile(model, name, Alloc);
	if (!parts)
	{
		Com_Printf("^1ERROR: Cannot find xmodelparts '%s'.\n", name);
		return 0;
	}
	XModelPartsSetData(name, parts, Alloc);
	return parts;
}
// Original form unknown. Retail keeps no function for it, but its code needs the result checked in place.
#define XMODEL_ALLOC(out, type, size) \
	{ \
		void *mem = Alloc(size); \
		void *checked; \
		if (!mem) checked = 0; else checked = mem; \
		(out) = (type *)checked; \
	}
XModel *XModelLoadFile(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int))
{
	XModelConfig config;
	XModel *model;
	int nameLens[4];
	const unsigned char *pos;
	char *lodFilename;
	int totalNameLens;
	int i;
	int j;
	char filename[64];
	unsigned char *buf;
	const char *surfName;
	int numBones;
	float *mins;
	float *maxs;
	float *offset;
	vec3_t halfSize;
	XBoneInfo *boneInfo;
	int size;
	int fileSize;

	if (Com_sprintf(filename, sizeof(filename), "xmodel/%s", name) < 0)
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return 0;
	}

	fileSize = FS_ReadFile(filename, (void **)&buf);

	if (fileSize < 0)
	{
		assert(!buf);
		if (strstr(name, "shadow"))
			return 0;
		Com_Printf("^1ERROR: xmodel '%s' not found\n", name);
		return 0;
	}
	if (fileSize == 0)
	{
		Com_Printf("^1ERROR: xmodel '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}

	pos = buf;

	if (!XModelLoadConfigFile(name, &pos, &config))
	{
		FS_FreeFile(buf);
		return 0;
	}

	totalNameLens = 0;

	for (i = 0; i < 4; i++)
	{
		nameLens[i] = strlen(config.entries[i].filename) + 1;
		totalNameLens += nameLens[i];
	}

	model = (XModel *)Alloc(totalNameLens + sizeof(XModel));
	model->memUsage = totalNameLens + sizeof(XModel);

	XModelLoadCollData(&pos, model, AllocColl, name);

	lodFilename = (char *)&model[1];
	model->numLods = 0;

	for (i = 0; i < 4; i++)
	{
		strcpy(lodFilename, config.entries[i].filename);
		model->lodInfo[i].filename = lodFilename;

		if (lodFilename[0])
		{
			model->numLods++;
			model->lodInfo[i].numsurfs = XModelDataReadShort(&pos);
			size = model->lodInfo[i].numsurfs * sizeof(short);
			XMODEL_ALLOC(model->lodInfo[i].surfNames, unsigned short, size);
			model->memUsage += size;

			for (j = 0; j < model->lodInfo[i].numsurfs; j++)
			{
				surfName = (const char *)pos;
				pos = (const unsigned char *)surfName + strlen(surfName) + 1;
				model->lodInfo[i].surfNames[j] = SL_GetString_(surfName, 0, 8);
			}
		}
		else
		{
			model->lodInfo[i].surfNames = 0;
		}

		model->lodInfo[i].dist = config.entries[i].dist;
		lodFilename += nameLens[i];
	}



	assert(model->numLods);
	model->parts = XModelPartsPrecache(model, model->lodInfo[0].filename, Alloc);

	if (!model->parts)
	{
		FS_FreeFile(buf);
		XModelFree(model);
		return 0;
	}

	numBones = model->parts->numBones;
	size = sizeof(XBoneInfo) * numBones;
	XMODEL_ALLOC(boneInfo, XBoneInfo, size);
	model->memUsage += size;

	for (i = 0; i < numBones; i++)
	{
		mins = boneInfo[i].bounds[0];
		mins[0] = XModelDataReadFloat(&pos);
		mins[1] = XModelDataReadFloat(&pos);
		mins[2] = XModelDataReadFloat(&pos);
		maxs = boneInfo[i].bounds[1];
		maxs[0] = XModelDataReadFloat(&pos);
		maxs[1] = XModelDataReadFloat(&pos);
		maxs[2] = XModelDataReadFloat(&pos);
		offset = boneInfo[i].offset;
		Vec3Avg(mins, maxs, offset);
		VectorSubtract(maxs, offset, halfSize);
		boneInfo[i].radiusSquared = Vec3LengthSq(halfSize);
	}

	model->boneInfo = boneInfo;

	FS_FreeFile(buf);

	VectorCopy(config.mins, model->mins);
	VectorCopy(config.maxs, model->maxs);

#line 507
	model->collLod = config.collLod;
	assert(model->collLod < model->numLods);

	model->flags = config.flags;

	return model;
}

#line 518
void *XModelReadSurface(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int))
{
	assert(re.XModelReadSurface);
	return re.XModelReadSurface(model, partBits, pos, Alloc);
}


Material *XModelLoadSkins(XModel *model)
{
	assert(re.R_LoadXSkins);
	return re.R_LoadXSkins(model);
}

bool XModelAllowLoadMesh()
{
	return re.XModelReadSurface != 0;
}

#line 550
static void XModelReadSurfaces(XModel *model, int *modelPartBits, const unsigned char **pos, void *(*Alloc)(int), XSurface **modelSurfs, int surfCount)
{
	int i;

	assert(modelSurfs);
	assert(modelPartBits);
	assert(surfCount > 0);
	assert(pos);
	assert(*pos);

	for (i = 0; i < surfCount; i++)
		modelSurfs[i] = (XSurface *)XModelReadSurface(model, modelPartBits, pos, Alloc);
}

#line 567
static XModelSurfs_s *XModelSurfsLoadFile(XModel *model, const char *name, void *(*Alloc)(int), short numsurfs, const char *modelName)
{
	char filename[64];
	void *buf;
	const unsigned char *pos;
	short version;
	int fileSize, allocSize;
	XModelSurfs_s *surfs;

	if (Com_sprintf(filename, sizeof(filename), "xmodelsurfs/%s", name) < 0)
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return 0;
	}

	fileSize = FS_ReadFile(filename, &buf);

	if (fileSize < 0)
	{
		assert(!buf);
		Com_Printf("^1ERROR: xmodelsurf '%s' not found\n", name);
		return 0;
	}

	if (fileSize == 0)
	{
		Com_Printf("^1ERROR: xmodelsurf '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return 0;
	}

	assert(buf);
	pos = (const unsigned char *)buf;
	version = XModelDataReadShort(&pos);

	if (version != XMODEL_VERSION)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodelsurfs '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return 0;
	}

	if (XModelDataReadShort(&pos) != numsurfs)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: File conflict (between non-iwd and iwd file) on xmodelsurfs '%s' for xmodel '%s'.\nRename the export file to fix.\n", name, modelName);
		return 0;
	}

	allocSize = sizeof(XModelSurfs_s) + sizeof(XSurface *) * numsurfs;
	surfs = (XModelSurfs_s *)Alloc(allocSize);
	model->memUsage += allocSize;
	surfs->surfs = (XSurface *)(surfs + 1);
	XModelReadSurfaces(model, surfs->partBits, &pos, Alloc, (XSurface **)(surfs + 1), numsurfs);
	FS_FreeFile(buf);
	return surfs;
}

static XModelSurfs_s *XModelSurfsPrecache(XModel *model, const char *name, void *(*Alloc)(int), short numsurfs, const char *modelName)
{
	XModelSurfs_s *surfs;

	surfs = XModelSurfsFindData(name);
	if (surfs)
		return surfs;

	surfs = XModelSurfsLoadFile(model, name, Alloc, numsurfs, modelName);
	if (!surfs)
	{
		Com_Printf("^1ERROR: Cannot find 'xmodelsurfs '%s'.\n", name);
		return 0;
	}

	XModelSurfsSetData(name, surfs, Alloc);
	return surfs;
}

#line 654
static bool XModelLoadSurfaces(XModel *model, void *(*Alloc)(int))
{
	int i;

	assert(model);
	assert(model->lodInfo[0].filename[0]);

	for (i = 0; i < 4 && model->lodInfo[i].filename[0]; i++)
	{
		model->lodInfo[i].surfs = XModelSurfsPrecache(model, model->lodInfo[i].filename, Alloc, model->lodInfo[i].numsurfs, model->name);
		if (!model->lodInfo[i].surfs)
			return false;
	}

	return true;
}

XModel *XModelLoad(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int))
{
	XModel *model;

	model = XModelLoadFile(name, Alloc, AllocColl);
	if (!model)
		return 0;

	if (re.XModelReadSurface)
	{
		if (!XModelLoadSurfaces(model, Alloc))
		{
			XModelFree(model);
			return 0;
		}
		model->xskins = XModelLoadSkins(model);
	}

	return model;
}

#line 708
int XModelGetStaticBounds(const XModel *model, const float (*axis)[3], float *mins, float *maxs)
{
	int i, j, k;
	XModelCollSurf_s *surf;
	float in[3], out[3];

	if (!model->numCollSurfs)
	{
		assert(!model->contents);
		return 0;
	}

	mins[0] = 3.4028235e+38f;
	mins[1] = 3.4028235e+38f;
	mins[2] = 3.4028235e+38f;
	maxs[0] = -3.4028235e+38f;
	maxs[1] = -3.4028235e+38f;
	maxs[2] = -3.4028235e+38f;

	for (i = 0; i < model->numCollSurfs; i++)
	{
		surf = &model->collSurfs[i];
		for (k = 0; k < 8; k++)
		{
			in[0] = (k & 1) ? surf->mins[0] : surf->maxs[0];
			in[1] = (k & 2) ? surf->mins[1] : surf->maxs[1];
			in[2] = (k & 4) ? surf->mins[2] : surf->maxs[2];
			MatrixTransformVector(in, axis, out);
			for (j = 0; j < 3; j++)
			{
				if (mins[j] > out[j])
					mins[j] = out[j];
				if (maxs[j] < out[j])
					maxs[j] = out[j];
			}
		}
	}

	return 1;
}
