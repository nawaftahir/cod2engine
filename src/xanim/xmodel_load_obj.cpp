#ifdef NDEBUG
#include "../qcommon/qcommon.h"
#include "../script/script_public.h"

#include "../universal/assertive.h"

#define XMODEL_VERSION 20
#ifndef DEDICATED
struct refexport_t
{
	void *unused0[97];
	XSurface *(*XModelReadSurface)(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int));
	trXSkin_t *(*R_LoadXSkins)(XModel *model);
};
extern refexport_t re;
#endif
#else
#if !defined(COD2RAD) && !defined(COD2RADIANT)
#include "../universal/assertive.h"
#include <math.h>
#endif
#include "../qcommon/qcommon.h"
#include "../universal/dvar.h"
#include "../universal/com_files.h"
#if defined(COD2RAD) || defined(COD2RADIANT)
#include "../universal/com_memory.h"
#include "../script/scr_stringlist.h"
#include "xanim_public.h"
#ifdef COD2RADIANT
#include "../../radiant/refexport.h"
#endif
#include "../universal/com_math.h"
#ifdef COD2RAD
#include "../universal/q_header_static.h"
#define I_sqrt sqrt
XSurface *XModelReadSurface(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int));
#endif
#else
#include "xanim_public.h"
#include "../universal/com_memory.h"
#include "../script/scr_stringlist.h"
#include "../renderer/tr_public.h"

int marker_xmodel_load_obj;
#include "../universal/com_math.h"
#endif
#include "../universal/surfaceflags.h"
#define I_strlen strlen
#endif

#ifndef COD2SP
static
#else
#define ConsumeQuat XModelConsumeQuat
#endif
void ConsumeQuat(const unsigned char **pos, short *out)
{
	int iQ[4];
	int temp;

	out[0] = XModelDataReadShort(pos);
	out[1] = XModelDataReadShort(pos);
	out[2] = XModelDataReadShort(pos);

	iQ[0] = out[0];
	iQ[1] = out[1];
	iQ[2] = out[2];

	temp = 1073676289 - (iQ[0] * iQ[0] + iQ[1] * iQ[1] + iQ[2] * iQ[2]);
	iQ[3] = temp > 0 ? (int)floor(I_sqrt((float)temp) + 0.5f) : 0;

#line 36
	assert(iQ[3] == (short)iQ[3]);
	out[3] = iQ[3];
}

#if !defined(COD2RAD) && !defined(NDEBUG)
static
#endif
void XModelCalcBasePose(XModelParts_s *modelParts)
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
	memset(modelParts->skel.skelPartBits, 255, sizeof(modelParts->skel.skelPartBits));
}

#ifndef COD2SP
static
#endif
XModelParts_s *XModelPartsLoadFile(XModel *model, const char *name, void *(*Alloc)(int))
{
	XModelParts *modelParts;
	char filename[64];
	byte *buf;
	const unsigned char *pos;
	XBoneHierarchy *boneHiearchy;
	unsigned short *boneNames;
	byte *parentList;
	short numBones;
	short numRootBones;
	short numChildBones;
	int i;
	float *trans;
	int len;
	int index;
	short version;
	short *quats;
	int size;
	int fileSize;

	if ( Com_sprintf(filename, sizeof(filename), "xmodelparts/%s", name) < 0 )
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return NULL;
	}

	fileSize = FS_ReadFile(filename, (void **)&buf);

	if ( fileSize < 0 )
	{
#line 125
		assert(!buf);
		Com_Printf("^1ERROR: xmodelparts '%s' not found\n", name);
		return NULL;
	}

	if ( fileSize == 0 )
	{
		Com_Printf("^1ERROR: xmodelparts '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return NULL;
	}

	assert(buf);
	pos = buf;
	version = XModelDataReadShort(&pos);

	if ( version != XMODEL_VERSION )
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodelparts '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return NULL;
	}

	numChildBones = XModelDataReadShort(&pos);
	numRootBones = XModelDataReadShort(&pos);
	numBones = numChildBones + numRootBones;

	size = numBones * sizeof(*boneNames);
	boneNames = (unsigned short *)Alloc(size);
	model->memUsage += size;

	if ( numBones >= 128 )
	{
		FS_FreeFile(buf);
		Com_Printf("^1ERROR: xmodel '%s' has more than %d bones\n", name, 127);
		return NULL;
	}

	size = numChildBones + (int)sizeof(XBoneHierarchy) - 1;
	boneHiearchy = (XBoneHierarchy *)Alloc(size);
	model->memUsage += size;
	boneHiearchy->names = boneNames;
	parentList = boneHiearchy->parentList;

	size = (int)sizeof(DObjAnimMat) * numBones + (int)(sizeof(XModelParts) - sizeof(DObjAnimMat));
	modelParts = (XModelParts *)Alloc(size);
	model->memUsage += size;
	modelParts->hierarchy = boneHiearchy;

	if ( numChildBones )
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
		modelParts->quats = NULL;
		modelParts->trans = NULL;
	}

	size = numBones * sizeof(*modelParts->partClassification);
	modelParts->partClassification = (byte *)Alloc(size);
	model->memUsage += size;

	modelParts->numBones = numBones;
	modelParts->numRootBones = numRootBones;

	quats = modelParts->quats;
	trans = modelParts->trans;

	for ( i = numRootBones; i < numBones; )
	{
		index = *pos++;
#line 208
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

	for ( i = 0; i < numBones; ++i )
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

#ifndef COD2SP
static
#endif
bool XModelLoadConfigFile(const char *name, const unsigned char **pos, XModelConfig *config)
{
	int i;
	short version;

	version = XModelDataReadShort(pos);

	if ( version != XMODEL_VERSION )
	{
		Com_Printf("^1ERROR: xmodel '%s' out of date (version %d, expecting %d).\n", name, version, XMODEL_VERSION);
		return false;
	}

	config->flags = **pos;
	++*pos;

	config->mins[0] = XModelDataReadFloat(pos);
	config->mins[1] = XModelDataReadFloat(pos);
	config->mins[2] = XModelDataReadFloat(pos);
	config->maxs[0] = XModelDataReadFloat(pos);
	config->maxs[1] = XModelDataReadFloat(pos);
	config->maxs[2] = XModelDataReadFloat(pos);

	for ( i = 0; i <= 3; ++i )
	{
		config->entries[i].dist = XModelDataReadFloat(pos);
		strcpy(config->entries[i].filename, (const char *)*pos);
		*pos += strlen((const char *)*pos) + 1;
	}

	config->collLod = XModelDataReadInt(pos);

	return true;
}

#ifndef COD2SP
static
#endif
void XModelLoadCollData(const unsigned char **pos, XModel *model, void *(*AllocColl)(int), const char *name)
{
	XModelCollSurf *surf;
	XModelCollTri_s *tri;
	int i;
	int j;

#line 280
	assert(!model->contents);
	model->numCollSurfs = XModelDataReadInt(pos);

	if ( !model->numCollSurfs )
	{
#line 284
		assert(!model->collSurfs);
		return;
	}

	model->collSurfs = (XModelCollSurf *)AllocColl(sizeof(XModelCollSurf) * model->numCollSurfs);

	for ( i = 0; i < model->numCollSurfs; i++ )
	{
		surf = &model->collSurfs[i];
		surf->numCollTris = XModelDataReadInt(pos);
#line 298
		assert(surf->numCollTris);
		surf->collTris = (XModelCollTri_s *)AllocColl(sizeof(XModelCollTri_s) * surf->numCollTris);

		for ( j = 0; j < surf->numCollTris; j++ )
		{
			tri = &surf->collTris[j];
			tri->plane[0] = XModelDataReadFloat(pos);
			tri->plane[1] = XModelDataReadFloat(pos);
			tri->plane[2] = XModelDataReadFloat(pos);
			tri->plane[3] = XModelDataReadFloat(pos);
#line 311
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

		surf->mins[0] = XModelDataReadFloat(pos) - 0.001f;
		surf->mins[1] = XModelDataReadFloat(pos) - 0.001f;
		surf->mins[2] = XModelDataReadFloat(pos) - 0.001f;
		surf->maxs[0] = XModelDataReadFloat(pos) + 0.001f;
		surf->maxs[1] = XModelDataReadFloat(pos) + 0.001f;
		surf->maxs[2] = XModelDataReadFloat(pos) + 0.001f;
		surf->boneIdx = XModelDataReadInt(pos);
		surf->contents = XModelDataReadInt(pos) & ~(CONTENTS_TRANSLUCENT | CONTENTS_NONCOLLIDING);
#line 335
		assert(!surf->contents || (surf->boneIdx >= 0));
		surf->surfFlags = XModelDataReadInt(pos);
		model->contents |= surf->contents;
	}
}

#ifndef COD2SP
static
#endif
XModelParts_s *XModelPartsPrecache(XModel *model, const char *name, void *(*Alloc)(int))
{
	XModelParts_s *parts;

	parts = XModelPartsFindData(name);

	if ( parts )
		return parts;

	parts = XModelPartsLoadFile(model, name, Alloc);

	if ( !parts )
	{
		Com_Printf("^1ERROR: Cannot find xmodelparts '%s'.\n", name);
		return NULL;
	}

	XModelPartsSetData(name, parts, Alloc);
	return parts;
}
#if defined(NDEBUG) || defined(COD2RADIANT)
#define XMODEL_ALLOC(out, type, size) (out) = (type *)Alloc(size)
#else
// original name unknown
#define XMODEL_ALLOC(out, type, size) \
	{ \
		void *mem = Alloc(size); \
		void *checked; \
		if (!mem) checked = 0; else checked = mem; \
		(out) = (type *)checked; \
	}
#endif
XModel *XModelLoadFile(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int))
{
	XModelConfig config;
	XModel *model;
	int lodStringLens[4];
	const unsigned char *pos;
	char *dest;
	int nameLenTotal;
	int i;
	int j;
	char filename[64];
	byte *buf;
	const char *surfName;
	int numBones;
	float *mins;
	float *maxs;
	float *offset;
	vec3_t radius;
	XBoneInfo *boneInfo;
	int size;
	int fileSize;

	if ( Com_sprintf(filename, sizeof(filename), "xmodel/%s", name) < 0 )
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filename);
		return NULL;
	}

	fileSize = FS_ReadFile(filename, (void **)&buf);

	if ( fileSize < 0 )
	{
#line 397
		assert(!buf);
#ifndef NDEBUG
		if (strstr(name, "shadow"))
			return NULL;
#endif
		Com_Printf("^1ERROR: xmodel '%s' not found\n", name);
		return NULL;
	}

	if ( !fileSize )
	{
		Com_Printf("^1ERROR: xmodel '%s' has 0 length\n", name);
		FS_FreeFile(buf);
		return NULL;
	}

	pos = buf;

	if ( !XModelLoadConfigFile(name, &pos, &config) )
	{
		FS_FreeFile(buf);
		return NULL;
	}

	nameLenTotal = 0;

	for ( i = 0; i < 4; ++i )
	{
		lodStringLens[i] = I_strlen(config.entries[i].filename) + 1;
		nameLenTotal += lodStringLens[i];
	}

	size = nameLenTotal + sizeof(XModel);
	model = (XModel *)Alloc(size);
	model->memUsage = size;
	XModelLoadCollData(&pos, model, AllocColl, name);
	dest = (char *)&model[1];
	model->numLods = 0;

	for ( i = 0; i < 4; ++i )
	{
		strcpy(dest, config.entries[i].filename);
		model->lodInfo[i].filename = dest;

		if ( *dest )
		{
			++model->numLods;
			model->lodInfo[i].numsurfs = XModelDataReadShort(&pos);
			size = sizeof(unsigned short) * model->lodInfo[i].numsurfs;
			XMODEL_ALLOC(model->lodInfo[i].surfNames, unsigned short, size);
			model->memUsage += size;

			for ( j = 0; j < model->lodInfo[i].numsurfs; ++j )
			{
				surfName = (const char *)pos;
				pos += strlen(surfName) + 1;
				model->lodInfo[i].surfNames[j] = SL_GetString_(surfName, 0, 8);
			}
		}
		else
		{
			model->lodInfo[i].surfNames = NULL;
		}

		model->lodInfo[i].dist = config.entries[i].dist;
		dest += lodStringLens[i];
	}

	assert(model->numLods);
	model->parts = XModelPartsPrecache(model, model->lodInfo[0].filename, Alloc);

	if ( !model->parts )
	{
		FS_FreeFile(buf);
		XModelFree(model);
		return NULL;
	}

	numBones = model->parts->numBones;
	size = sizeof(XBoneInfo) * numBones;
	XMODEL_ALLOC(boneInfo, XBoneInfo, size);
	model->memUsage += size;

	for ( i = 0; i < numBones; ++i )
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
		VectorSubtract(maxs, offset, radius);
		boneInfo[i].radiusSquared = Vec3LengthSq(radius);
	}

	model->boneInfo = boneInfo;
	FS_FreeFile(buf);
	VectorCopy(config.mins, model->mins);
	VectorCopy(config.maxs, model->maxs);
	model->collLod = config.collLod;
#line 508
	assert(model->collLod < model->numLods);
	model->flags = config.flags;

	return model;
}

#ifdef DEDICATED
XSurface *XModelReadSurface(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int))
{
	return NULL;
}

trXSkin_t *XModelLoadSkins(XModel *model)
{
	return NULL;
}

bool XModelAllowLoadMesh()
{
	return false;
}

XModelSurfs_s *R_XModelSurfsLoadFile(XModel *model, const char *name, void *(*Alloc)(int), short numsurfs, const char *modelName)
{
	XModelSurfs_s *surfs;

	surfs = NULL;

	return surfs;
}
#else
#ifndef COD2RAD
#ifdef NDEBUG
XSurface *XModelReadSurface(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int))
#else
void *XModelReadSurface(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int))
#endif
{
#line 520
	assert(re.XModelReadSurface);
	return re.XModelReadSurface(model, partBits, pos, Alloc);
}


#ifdef NDEBUG
trXSkin_t *XModelLoadSkins(XModel *model)
#else
Material *XModelLoadSkins(XModel *model)
#endif
{
#line 527
	assert(re.R_LoadXSkins);
	return re.R_LoadXSkins(model);
}

bool XModelAllowLoadMesh()
{
	return re.XModelReadSurface != 0;
}
#endif

static void XModelReadSurfaces(XModel *model, const char *name, XSurface **modelSurfs, int *modelPartBits, int surfCount, const unsigned char **pos, void *(*Alloc)(int))
{
	int i;

#line 554
	assert(modelSurfs);
	assert(modelPartBits);
	assert(surfCount > 0);
	assert(pos);
	assert(*pos);

	for (i = 0; i < surfCount; i++)
		modelSurfs[i] = (XSurface *)XModelReadSurface(model, modelPartBits, pos, Alloc);
}

#ifndef COD2SP
static
#endif
XModelSurfs_s *R_XModelSurfsLoadFile(XModel *model, const char *name, void *(*Alloc)(int), short numsurfs, const char *modelName)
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

	allocSize = (int)sizeof(XModelSurfs_s) + (int)sizeof(XSurface *) * numsurfs;
	surfs = (XModelSurfs_s *)Alloc(allocSize);
	model->memUsage += allocSize;
	surfs->surfs = (XSurface **)(surfs + 1);
	XModelReadSurfaces(model, name, surfs->surfs, surfs->partBits, numsurfs, &pos, Alloc);
	FS_FreeFile(buf);
	return surfs;
}
#endif

#ifndef COD2SP
static
#endif
XModelSurfs_s *XModelSurfsPrecache(XModel *model, const char *name, void *(*Alloc)(int), short numsurfs, const char *modelName)
{
	XModelSurfs_s *surfs;
#ifdef COD2RADIANT
#line 630
	assert(Sys_IsMainThread());	// original text unknown
#endif

	surfs = XModelSurfsFindData(name);
	if (surfs)
		return surfs;

	surfs = R_XModelSurfsLoadFile(model, name, Alloc, numsurfs, modelName);
	if (!surfs)
	{
		Com_Printf("^1ERROR: Cannot find 'xmodelsurfs '%s'.\n", name);
		return 0;
	}

	XModelSurfsSetData(name, surfs, Alloc);
	return surfs;
}

#ifndef COD2SP
static
#endif
bool XModelLoadSurfaces(XModel *model, void *(*Alloc)(int))
{
	int i;
	XModelLodInfo *lodInfo;

#line 658
	assert(model);
	assert(model->lodInfo[0].filename[0]);

	for ( i = 0; i < 4; ++i )
	{
		lodInfo = &model->lodInfo[i];

		if ( !*lodInfo->filename )
			break;

		lodInfo->surfs = XModelSurfsPrecache(model, lodInfo->filename, Alloc, lodInfo->numsurfs, model->name);

		if ( !lodInfo->surfs )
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

#ifdef NDEBUG
	if (XModelAllowLoadMesh())
#elif !defined(COD2RAD)
	if (re.XModelReadSurface)
#endif
	{
		if (!XModelLoadSurfaces(model, Alloc))
		{
			XModelFree(model);
			return 0;
		}
#if !defined(COD2RAD) && !defined(DEDICATED)
		model->xskins = XModelLoadSkins(model);
#endif
	}

	return model;
}

#if !defined(COD2RAD) || defined(_WIN64)
qboolean XModelGetStaticBounds(const XModel *model, float (*axis)[3], float *mins, float *maxs)
{
	XModelCollSurf *surf;
	int i;
	int k;
	int j;
	vec3_t in;
	vec3_t out;
	qboolean result;

	if ( !model->numCollSurfs )
	{
#line 716
		assert(!model->contents);
		result = qfalse;
	}
	else
	{
#ifdef NDEBUG
		VectorSet(mins, 3.4028235e38, 3.4028235e38, 3.4028235e38);
		VectorSet(maxs, -3.4028235e38, -3.4028235e38, -3.4028235e38);
#else
		mins[0] = 3.4028234663852886e+38f;
		mins[1] = 3.4028234663852886e+38f;
		mins[2] = 3.4028234663852886e+38f;
		maxs[0] = -3.4028234663852886e+38f;
		maxs[1] = -3.4028234663852886e+38f;
		maxs[2] = -3.4028234663852886e+38f;
#endif

		for ( i = 0; i < model->numCollSurfs; ++i )
		{
			surf = &model->collSurfs[i];

			for ( j = 0; j < 8; ++j )
			{
				in[0] = (j & 1) != 0 ? surf->mins[0] : surf->maxs[0];
				in[1] = (j & 2) != 0 ? surf->mins[1] : surf->maxs[1];
				in[2] = (j & 4) != 0 ? surf->mins[2] : surf->maxs[2];

				MatrixTransformVector(in, axis, out);

				for ( k = 0; k < 3; ++k )
				{
					if ( mins[k] > out[k] )
						mins[k] = out[k];

					if ( maxs[k] < out[k] )
						maxs[k] = out[k];
				}
			}
		}

		result = qtrue;
	}

	return result;
}
#endif
