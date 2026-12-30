#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "../universal/com_files.h"
#include "../universal/com_memory.h"
#include "../script/script_public.h"
#include "xanim_public.h"
#include "../../radiant/refexport.h"
#include "../universal/com_math.h"
#define Vec3Length VectorLength // IW name, used by the retail assert text
#include "../universal/q_header_static.h"
#include "../universal/consumedata.h"
struct XSurface;
unsigned int SL_GetString_(const char *str, unsigned int user, int type);
XSurface *XModelReadSurface(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int));





static void ConsumeQuat(const byte **pos, short *out)
{
	int iQ[4];
	int temp;

	out[0] = ConsumeShort(pos);
	out[1] = ConsumeShort(pos);
	out[2] = ConsumeShort(pos);

	iQ[0] = out[0];
	iQ[1] = out[1];
	iQ[2] = out[2];

	temp = 1073676289 - iQ[2] * iQ[2] - iQ[1] * iQ[1] - iQ[0] * iQ[0];

	iQ[3] = temp > 0 ? (int)floor(sqrt((float)temp) + 0.5f) : 0;
	assert(iQ[3] == (short)iQ[3]);

	out[3] = iQ[3];
}




void XModelCalcBasePose(XModelParts_s *modelParts)
{
	vec4_t tempQuat;
	byte *parentList;
	int numBones;
	short *quats;
	float *trans;
	DObjAnimMat *quatTrans;
	int i;







	parentList = modelParts->hierarchy->parentList;
	numBones = modelParts->numBones;
	quats = modelParts->quats;
	trans = modelParts->trans;

	quatTrans = &modelParts->skel.Mat;


	for (i = modelParts->numRootBones; i; --i, ++quatTrans)
	{
		VectorClear(quatTrans->quat);
		quatTrans->quat[3] = 1.0f;

		VectorClear(quatTrans->trans);
		quatTrans->transWeight = 2.0f;
	}


	for (i = numBones - modelParts->numRootBones; i; --i, quats += 4, trans += 3, ++quatTrans, ++parentList)
	{
		tempQuat[0] = (float)quats[0] * 0.000030518509f;
		tempQuat[1] = (float)quats[1] * 0.000030518509f;
		tempQuat[2] = (float)quats[2] * 0.000030518509f;
		tempQuat[3] = (float)quats[3] * 0.000030518509f;
		QuatMultiply(tempQuat, (quatTrans - *parentList)->quat, quatTrans->quat);
		DObjCalcTransWeight(quatTrans);
		MatrixTransformVectorQuatTrans(trans, quatTrans - *parentList, quatTrans->trans);
	}

	memset(&modelParts->skel, 255, 0x10u);
	memset(modelParts->skel.partBits.skel, 255, sizeof(modelParts->skel.partBits.skel));
}


static XModelParts_s *XModelPartsLoadFile(XModel *model, const char *name, void *(*Alloc)(int))
{
	XModelParts_s *modelParts;
	char filename[64];
	byte *buf;
	const byte *pos;
	XBoneHierarchy *hierarchy;
	unsigned short *boneNames;
	byte *parentList;
	short numBones;
	short numRootBones;
	short numChildBones;
	int i;
	float *trans;
	short *quats;
	int index;
	int len;
	short version;
	int size;
	int fileSize;

	if (Com_sprintf(filename, sizeof(filename), "xmodelparts/%s", name) < 0)
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return 0;
	}

	fileSize = FS_ReadFile(filename, (void **)&buf);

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

	pos = buf;
	version = ConsumeShort(&pos);
	if (version != XMODEL_VERSION)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodelparts '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return 0;
	}

	numChildBones = ConsumeShort(&pos);
	numRootBones = ConsumeShort(&pos);

	numBones = numChildBones + numRootBones;

	size = numBones * sizeof(*boneNames);
	boneNames = (unsigned short *)Alloc(size);
	model->memUsage += size;

	if (numBones >= 128)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodel '%s' has more than %d bones\n", name, 127);
		return 0;
	}

	size = numChildBones + (int)sizeof(XBoneHierarchy) - 1;
	hierarchy = (XBoneHierarchy *)Alloc(size);
	model->memUsage += size;

	hierarchy->names = boneNames;
	parentList = hierarchy->parentList;

	size = (int)sizeof(DObjAnimMat) * numBones + (int)(sizeof(XModelParts_s) - sizeof(DObjAnimMat));
	modelParts = (XModelParts_s *)Alloc(size);
	model->memUsage += size;

	modelParts->hierarchy = hierarchy;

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

	size = numBones * sizeof(*modelParts->partClassification);
	modelParts->partClassification = (byte *)Alloc(size);
	model->memUsage += size;

	modelParts->numBones = numBones;
	modelParts->numRootBones = numRootBones;

	quats = modelParts->quats;
	trans = modelParts->trans;

	for (i = numRootBones; i < numBones; i++, quats += 4, trans += 3, parentList++)
	{

		index = *pos++;

		assert(index >= 0);
		assert(index < i);
		*parentList = i - index;
		assert(i - index == *parentList);

		trans[0] = ConsumeFloat(&pos);
		trans[1] = ConsumeFloat(&pos);
		trans[2] = ConsumeFloat(&pos);
		ConsumeQuat(&pos, quats);

	}

	for (i = 0; i < numBones; i++)
	{
		len = I_strlen((const char *)pos) + 1;
		boneNames[i] = SL_GetStringOfLen((const char *)pos, 0, len, 10);
		pos += len;
	}

	memcpy(modelParts->partClassification, pos, numBones);
	pos += numBones;

	FS_FreeFile(buf);

	XModelCalcBasePose(modelParts);

	return modelParts;
}

static bool XModelLoadConfigFile(const char *name, const byte **pos, XModelConfig *config)
{
	short version;
	int i;


	version = ConsumeShort(pos);

	if (version != XMODEL_VERSION)
	{
		Com_Printf("^1ERROR: xmodel '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return false;
	}

	config->flags = *(*pos)++;


	config->mins[0] = ConsumeFloat(pos);
	config->mins[1] = ConsumeFloat(pos);
	config->mins[2] = ConsumeFloat(pos);

	config->maxs[0] = ConsumeFloat(pos);
	config->maxs[1] = ConsumeFloat(pos);
	config->maxs[2] = ConsumeFloat(pos);

	for (i = 0; i < 4; i++)
	{
		config->entries[i].dist = ConsumeFloat(pos);
		strcpy(config->entries[i].filename, (const char *)*pos);
		*pos += strlen((const char *)*pos) + 1;
	}

	config->collLod = ConsumeInt(pos);
	return true;
}

static void XModelLoadCollData(const byte **pos, XModel *model, void *(*AllocColl)(int), const char *name)
{
	XModelCollSurf_s *surf;
	XModelCollTri_s *tri;
	int i, j;


	assert(!model->contents);
	model->numCollSurfs = ConsumeInt(pos);
	if (!model->numCollSurfs)
	{
		assert(!model->collSurfs);
		return;
	}

	model->collSurfs = (XModelCollSurf_s *)AllocColl(sizeof(XModelCollSurf_s) * model->numCollSurfs);

	for (i = 0; i < model->numCollSurfs; i++)
	{
		surf = &model->collSurfs[i];

		surf->numCollTris = ConsumeInt(pos);



		assert(surf->numCollTris);

		surf->collTris = (XModelCollTri_s *)AllocColl(sizeof(XModelCollTri_s) * surf->numCollTris);

		for (j = 0; j < surf->numCollTris; j++)
		{
			tri = &surf->collTris[j];

			tri->plane[0] = ConsumeFloat(pos);
			tri->plane[1] = ConsumeFloat(pos);
			tri->plane[2] = ConsumeFloat(pos);
			tri->plane[3] = ConsumeFloat(pos);

			assertMsg(I_fabs( Vec3Length( tri->plane ) - 1.0f ) < 0.01f, "%s", name);

			tri->svec[0] = ConsumeFloat(pos);
			tri->svec[1] = ConsumeFloat(pos);
			tri->svec[2] = ConsumeFloat(pos);
			tri->svec[3] = ConsumeFloat(pos);

			tri->tvec[0] = ConsumeFloat(pos);
			tri->tvec[1] = ConsumeFloat(pos);
			tri->tvec[2] = ConsumeFloat(pos);
			tri->tvec[3] = ConsumeFloat(pos);
		}

		surf->mins[0] = ConsumeFloat(pos) - 0.001f;
		surf->mins[1] = ConsumeFloat(pos) - 0.001f;
		surf->mins[2] = ConsumeFloat(pos) - 0.001f;

		surf->maxs[0] = ConsumeFloat(pos) + 0.001f;
		surf->maxs[1] = ConsumeFloat(pos) + 0.001f;
		surf->maxs[2] = ConsumeFloat(pos) + 0.001f;

		surf->boneIdx = ConsumeInt(pos);

		surf->contents = ConsumeInt(pos) & 0xDFFFFFFB;
		assert(!surf->contents || (surf->boneIdx >= 0));

		surf->surfFlags = ConsumeInt(pos);


		model->contents |= surf->contents;
	}
}

static XModelParts_s *XModelPartsPrecache(XModel *model, const char *name, void *(*Alloc)(int))
{
	XModelParts_s *modelParts;


	modelParts = XModelPartsFindData(name);
	if (modelParts)
		return modelParts;


	modelParts = XModelPartsLoadFile(model, name, Alloc);
	if (!modelParts) {
		Com_Printf("^1ERROR: Cannot find xmodelparts '%s'.\n", name);
		return 0;
	}

	XModelPartsSetData(name, modelParts, Alloc);
	return modelParts;
}


XModel *XModelLoadFile(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int))
{
	XModelConfig config;
	XModel *model;
	int nameLens[4];
	const byte *pos;
	char *lodFilename;
	int totalNameLens;


	char filename[64];
	byte *buf;
	const char *surfName;
	int numBones;
	float *mins;
	float *maxs;
	float *offset;
	vec3_t diff;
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


	if (!XModelLoadConfigFile(name, &pos, &config)) {
		FS_FreeFile(buf);
		return 0;
	}
	totalNameLens = 0;
	for (int i = 0; i < 4; i++)
	{
		nameLens[i] = I_strlen(config.entries[i].filename) + 1;
		totalNameLens += nameLens[i];
	}

	size = totalNameLens + sizeof(XModel);
	model = (XModel *)Alloc(size);
	model->memUsage = size;

	XModelLoadCollData(&pos, model, AllocColl, name);

	lodFilename = (char *)&model[1];
	model->numLods = 0;
	for (int i = 0; i < 4; i++)
	{
		strcpy(lodFilename, config.entries[i].filename);
		model->lodInfo[i].filename = lodFilename;
		if (*lodFilename)
		{
			model->numLods++;

			model->lodInfo[i].numsurfs = ConsumeShort(&pos);

			size = sizeof(short) * model->lodInfo[i].numsurfs;
			model->lodInfo[i].surfNames = (unsigned short *)Alloc(size);
			model->memUsage += size;

			for (int j = 0; j < model->lodInfo[i].numsurfs; j++)
			{
				surfName = (const char *)pos;
				pos += strlen(surfName) + 1;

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

	size = numBones * sizeof(XBoneInfo);
	boneInfo = (XBoneInfo *)Alloc(size);
	model->memUsage += size;

	for (int i = 0; i < numBones; i++)
	{
		mins = boneInfo[i].bounds[0];
		mins[0] = ConsumeFloat(&pos);
		mins[1] = ConsumeFloat(&pos);
		mins[2] = ConsumeFloat(&pos);

		maxs = boneInfo[i].bounds[1];
		maxs[0] = ConsumeFloat(&pos);
		maxs[1] = ConsumeFloat(&pos);
		maxs[2] = ConsumeFloat(&pos);

		offset = boneInfo[i].offset;
		Vec3Avg(mins, maxs, offset);

		VectorSubtract(maxs, offset, diff);
		boneInfo[i].radiusSquared = VectorLengthSquared(diff);
	}

	model->boneInfo = boneInfo;

	FS_FreeFile(buf);

	VectorCopy(config.mins, model->mins);
	VectorCopy(config.maxs, model->maxs);

	model->collLod = config.collLod;
	assert(model->collLod < model->numLods);

	model->flags = config.flags;

	return model;
}



































static void XModelReadSurfaces(XModel *model, const char *name, XSurface **modelSurfs, int *modelPartBits, int surfCount, const byte **pos, void *(*Alloc)(int))
{

	int surfIndex;

	assert(modelSurfs);
	assert(modelPartBits);
	assert(surfCount > 0);
	assert(pos);
	assert(*pos);

	for (surfIndex = 0; surfIndex < surfCount; surfIndex++)
		modelSurfs[surfIndex] = XModelReadSurface(model, modelPartBits, pos, Alloc);
}

static XModelSurfs_s *XModelSurfsLoadFile(XModel *model, const char *name, void *(*Alloc)(int), short modelNumsurfs, const char *modelName)
{
	byte *buf;
	const byte *pos;
	short version;
	char filename[64];
	short numsurfs;
	XModelSurfs_s *modelSurfs;
	int size;
	int fileSize;


	if (Com_sprintf(filename, sizeof(filename), "xmodelsurfs/%s", name) < 0)
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return 0;
	}

	fileSize = FS_ReadFile(filename, (void **)&buf);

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

	pos = buf;
	version = ConsumeShort(&pos);
	if (version != XMODEL_VERSION)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodelsurfs '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return 0;
	}


	numsurfs = ConsumeShort(&pos);
	if (numsurfs != modelNumsurfs)
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: File conflict (between non-iwd and iwd file) on xmodelsurfs '%s' for xmodel '%s'.\nRename the export file to fix.\n", name, modelName);
		return 0;
	}

	size = (int)sizeof(XModelSurfs_s) + (int)sizeof(XSurface *) * modelNumsurfs;
	modelSurfs = (XModelSurfs_s *)Alloc(size);
	model->memUsage += size;

	modelSurfs->surf = (XSurface *)(modelSurfs + 1);
	XModelReadSurfaces(model, name, (XSurface **)(modelSurfs + 1), modelSurfs->partBits, modelNumsurfs, &pos, Alloc);

	FS_FreeFile(buf);

	return modelSurfs;
}

static XModelSurfs_s *XModelSurfsPrecache(XModel *model, const char *name, void *(*Alloc)(int), short modelNumsurfs, const char *modelName)
{
	XModelSurfs_s *modelSurfs;




	modelSurfs = XModelSurfsFindData(name);
	if (modelSurfs)
		return modelSurfs;
	modelSurfs = XModelSurfsLoadFile(model, name, Alloc, modelNumsurfs, modelName);
	if (!modelSurfs)
	{
		Com_Printf("^1ERROR: Cannot find 'xmodelsurfs '%s'.\n", name);
		return 0;
	}

	XModelSurfsSetData(name, modelSurfs, Alloc);
	return modelSurfs;
}



static bool XModelLoadSurfaces(XModel *model, void *(*Alloc)(int))
{
	int lodIndex;


	assert(model);
	assert(model->lodInfo[0].filename[0]);

	for (lodIndex = 0; lodIndex < 4; lodIndex++)
	{

		if (!model->lodInfo[lodIndex].filename[0])
			break;

		model->lodInfo[lodIndex].surfs = XModelSurfsPrecache(model, model->lodInfo[lodIndex].filename, Alloc, model->lodInfo[lodIndex].numsurfs, model->name);
		if (!model->lodInfo[lodIndex].surfs)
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

	if (!XModelLoadSurfaces(model, Alloc))
	{
		XModelFree(model);
		return 0;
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

	mins[0] = 3.4028234663852886e+38f;
	mins[1] = 3.4028234663852886e+38f;
	mins[2] = 3.4028234663852886e+38f;
	maxs[0] = -3.4028234663852886e+38f;
	maxs[1] = -3.4028234663852886e+38f;
	maxs[2] = -3.4028234663852886e+38f;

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
