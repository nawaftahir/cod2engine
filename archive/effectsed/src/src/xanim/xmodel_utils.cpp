#include "../qcommon/qcommon.h"
#include "../script/script_public.h"
#include "xanim_decls.h"

#define MAX_LODS 4

struct XModelLodOverride {
	bool enabled;
	float dist;
};

XModelLodOverride xmodelLodOverride[MAX_LODS];
int xmodelUtils_unreferenced = 0; // unreferenced; its name is not known

const char *XModelGetName(const XModel *model)
{
	return model->name;
}

char XModelGetFlags(const XModel *model)
{
	return model->flags;
}

const char *XModelGetSurfaceName(const XModel *model, int subMatIndex, int lod)
{
	unsigned short name;

#line 49
	assert( lod >= 0 );
#line 50
	assert( (unsigned)subMatIndex < model->lodInfo[lod].numsurfs );

	name = model->lodInfo[lod].surfNames[subMatIndex];

	if (name)
		return SL_ConvertToString(name);

	return "DEFAULT";
}

int XModelGetSurfaces(const XModel *model, XSurface **surfaces, int lod, int **partBits)
{
	const XModelLodInfo *lodInfo;

#line 66
	assert( model );
#line 67
	assert( surfaces );
#line 68
	assert( lod >= 0 );

	lodInfo = &model->lodInfo[lod];
#line 71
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

char *XModelGetBasePoseOffset(const XModel *model, int skelMatBoneOffset)
{
#line 117
	assert( model );
#line 118
	assert( model->parts );
#line 119
	assert2(skelMatBoneOffset >= 0 && skelMatBoneOffset < model->parts->numBones * sizeof( DObjSkelMat ), "%i, %i", skelMatBoneOffset, model->parts->numBones);

	return (char *)&model->parts->skel.Mat + ((unsigned int)skelMatBoneOffset >> 1);
}

float XModelGetLodOutDist(const XModel *model)
{
	int lodMax;

	lodMax = XModelGetNumLods(model) - 1;

	return !xmodelLodOverride[lodMax].enabled ? model->lodInfo[lodMax].dist : xmodelLodOverride[lodMax].dist;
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
		lodDist = !xmodelLodOverride[lodIndex].enabled ? lodInfo[lodIndex].dist : xmodelLodOverride[lodIndex].dist;

		if ( lodDist == 0.0f || dist < lodDist )
			return lodIndex;
	}

	return -1;
}

void XModelSetLodOverride(int lodLevel, float dist)
{
#line 177
	assert( (unsigned)lodLevel < MAX_LODS );

	xmodelLodOverride[lodLevel].dist = dist;
	xmodelLodOverride[lodLevel].enabled = dist >= 0.0f;
}
