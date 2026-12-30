#include "../qcommon/qcommon.h"
#include "../universal/assertive.h"
#include "../script/scr_stringlist.h"
#include "xanim_public.h"

#define MAX_LODS 4

struct TestLod
{
	bool enabled;
	float dist;
};

static TestLod g_testLods[MAX_LODS];
#if !defined(NDEBUG) && !defined(COD2RADIANT)
int marker_xmodel_utils;
#endif

const char *XModelGetName(const XModel *model)
{
	return model->name;
}

unsigned char XModelGetFlags(const XModel *model)
{
	return model->flags;
}

const char *XModelGetSurfaceName(const XModel *model, int subMatIndex, int lod)
{
	unsigned short name;

#line 49
	assert( lod >= 0 );
	assert( (unsigned)subMatIndex < model->lodInfo[lod].numsurfs );

	name = model->lodInfo[lod].surfNames[subMatIndex];

	if (name)
		return SL_ConvertToString(name);

	return "DEFAULT";
}

int XModelGetSurfaces(const XModel *model, XSurface ***surfaces, int lod, int **partBits)
{
	const XModelLodInfo *lodInfo;

#line 66
	assert( model );
	assert( surfaces );
	assert( lod >= 0 );

	lodInfo = &model->lodInfo[lod];
	assert( lodInfo->surfs );

	*surfaces = lodInfo->surfs->surfs;
	*partBits = lodInfo->surfs->partBits;

	return lodInfo->numsurfs;
}

int XModelGetNumLods(const XModel *model)
{
	return model->numLods;
}

int XModelNumBones(const XModel *model)
{
	return model->parts->numBones;
}

DObjAnimMat *XModelGetBasePose(const XModel *model)
{
	return &model->parts->skel.Mat;
}

char *XModelGetBasePoseBone(const XModel *model, int skelMatBoneOffset)
{
	unsigned int animMatBoneOffset;

#line 117
	assert( model );
	assert( model->parts );
	assert2(skelMatBoneOffset >= 0 && skelMatBoneOffset < model->parts->numBones * sizeof( DObjSkelMat ), "%i, %i", skelMatBoneOffset, model->parts->numBones);

	animMatBoneOffset = (unsigned int)skelMatBoneOffset >> 1;

	return (char *)&model->parts->skel.Mat + animMatBoneOffset;
}

float XModelGetLodOutDist(const XModel *model)
{
	int lodMax;

	lodMax = XModelGetNumLods(model) - 1;

	return !g_testLods[lodMax].enabled ? model->lodInfo[lodMax].dist : g_testLods[lodMax].dist;
}

int XModelGetLodForDist(const XModel *model, float dist)
{
	const XModelLodInfo *lodInfo;
	int lodCount;
	int lodIndex;
	float lodDist;

	lodCount = XModelGetNumLods(model);
	lodInfo = model->lodInfo;

	for ( lodIndex = 0; lodIndex < lodCount; lodIndex++ )
	{
		lodDist = !g_testLods[lodIndex].enabled ? lodInfo[lodIndex].dist : g_testLods[lodIndex].dist;

		if ( lodDist == 0.0f || dist < lodDist )
			return lodIndex;
	}

	return -1;
}

void XModelSetTestLods(int lodLevel, float dist)
{
#line 177
	assert( (unsigned)lodLevel < MAX_LODS );

	g_testLods[lodLevel].dist = dist;
	g_testLods[lodLevel].enabled = dist >= 0.0f;
}
