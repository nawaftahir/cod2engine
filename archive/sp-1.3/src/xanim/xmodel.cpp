#include "../qcommon/qcommon.h"
#include "../script/script_public.h"

int XModelTraceLine(const XModel *model, trace_t *results, DObjAnimMat *boneMtxList, const float *localStart, const float *localEnd, int contentmask);

// Backing storage for the placeholder model used when a load fails.
struct XModelDefaults
{
	unsigned short boneNames[1];
	XBoneHierarchy hierarchy;
	XModelParts modelPart;
	XModelSurfs surface;
	XBoneInfo boneInfo;
	byte partClassification;
	unsigned short surfName;
};
static XModelDefaults g_default;
static int xmodelUnusedValue = 0;

// the grouping sets the order of the float operations
qboolean XModelBad(XModel *model)
{
	return model->bad;
}

// unreferenced; the stored value is never read
void XModelSetUnusedValue(int value)
{
	xmodelUnusedValue = value;
}

void XModelPartsFree(XModelParts *model)
{
	XBoneHierarchy *hierarchy;
	unsigned short *name;
	int i;
	int numBones;

	hierarchy = model->hierarchy;
	name = hierarchy->names;
	numBones = model->numBones;

	for ( i = 0; i < numBones; ++i )
		SL_RemoveRefToString(name[i]);
}

void XModelFree(XModel *model)
{
	int i;
	int j;

	if ( XModelBad(model) )
		return;

	for ( i = 0; i <= 3; ++i )
	{
		if ( !model->lodInfo[i].surfNames )
			continue;

		for ( j = 0; j < model->lodInfo[i].numsurfs; ++j )
			SL_RemoveRefToString(model->lodInfo[i].surfNames[j]);

		model->lodInfo[i].surfNames = NULL;
	}
}

XModelParts *XModelCreateDefaultParts()
{
	XModelParts *parts;
	XBoneHierarchy *hierarchy;
	unsigned short *names;
	short numBones;
	short numRootBones;

	numRootBones = 1;
	numBones = 1;

	names = g_default.boneNames;
	hierarchy = &g_default.hierarchy;
	hierarchy->names = names;

	parts = &g_default.modelPart;
	parts->hierarchy = hierarchy;
	parts->quats = NULL;
	parts->trans = NULL;
	parts->numBones = numBones;
	parts->numRootBones = numRootBones;
	parts->partClassification = &g_default.partClassification;

	g_default.partClassification = 0;
	names[0] = 0;

	return parts;
}

XModelSurfs *SetDefaultSurface()
{
	XModelSurfs *surface;

	surface = &g_default.surface;
	surface->surf = NULL;

	return surface;
}

void XModelMakeDefault(XModel *model)
{
	int i;
	XBoneInfo *boneInfo;
	float *mins;
	float *maxs;

	model->bad = 1;
	model->parts = XModelCreateDefaultParts();

	for ( i = 0; i < 4; ++i )
	{
		model->lodInfo[i].surfs = NULL;
		model->lodInfo[i].filename = "";
		model->lodInfo[i].dist = 0;
		model->lodInfo[i].numsurfs = 1;
		model->lodInfo[i].surfNames = &g_default.surfName;
		g_default.surfName = 0;
	}

	model->lodInfo[0].surfs = SetDefaultSurface();
	model->numLods = 1;
	model->collLod = 0;
	model->name = "DEFAULT";

	boneInfo = &g_default.boneInfo;

	mins = boneInfo->bounds[0];
	mins[0] = -16;
	mins[1] = -16;
	mins[2] = -16;

	maxs = boneInfo->bounds[1];
	maxs[0] = 16;
	maxs[1] = 16;
	maxs[2] = 16;

	model->boneInfo = boneInfo;
}

XModel *XModelCreateDefault(void *(*Alloc)(int))
{
	XModel *model;

	model = (XModel *)Alloc(sizeof(XModel));
	XModelMakeDefault(model);

	return model;
}

XModelParts *XModelPartsFindData(const char *name)
{
	return (XModelParts *)Hunk_FindDataForFile(FILEDATA_XMODELPARTS, name);
}

const char *XModelPartsSetData(const char *name, XModelParts *modelParts, void *(*Alloc)(int))
{
	return Hunk_SetDataForFile(FILEDATA_XMODELPARTS, name, modelParts, Alloc);
}

XModelSurfs *XModelSurfsFindData(const char *name)
{
	return (XModelSurfs *)Hunk_FindDataForFile(FILEDATA_XMODELSURFS, name);
}

const char *XModelSurfsSetData(const char *name, XModelSurfs *modelSurfs, void *(*Alloc)(int))
{
	return Hunk_SetDataForFile(FILEDATA_XMODELSURFS, name, modelSurfs, Alloc);
}

#ifdef COD2SP
XModel *XModelFindExisting(const char *name)
#else // !COD2SP
XModel *XModelFindData(const char *name)
#endif // COD2SP
{
	return (XModel *)Hunk_FindDataForFile(FILEDATA_XMODEL, name);
}

XModel *XModelDefaultModel(const char *name, void *(*Alloc)(int))
{
	XModel *model;

	model = XModelCreateDefault(Alloc);
	Hunk_SetDataForFile(FILEDATA_XMODEL, name, model, Alloc);

	return model;
}

void ReplaceXModel(XModel *originalModel, XModel *replacementModel)
{
	int i;
	int j;
	const char *name;

	if ( XModelBad(replacementModel) )
		Com_Error(ERR_DROP, "Could not load replacement model.");

	name = originalModel->name;
	XModelFree(originalModel);
	*originalModel = *replacementModel;
	originalModel->name = name;

	for ( i = 0; i <= 3; ++i )
	{
		if ( !originalModel->lodInfo[i].surfNames )
			continue;

		for ( j = 0; j < originalModel->lodInfo[i].numsurfs; ++j )
			SL_AddRefToString(originalModel->lodInfo[i].surfNames[j]);
	}
}

XModel *XModelPrecache(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int))
{
	XModel *model;

	model = (XModel *)Hunk_FindDataForFile(FILEDATA_XMODEL, name);

	if ( model )
		return model;

	model = XModelLoad(name, Alloc, AllocColl);

	if ( model )
	{
		model->name = Hunk_SetDataForFile(FILEDATA_XMODEL, name, model, Alloc);
		return model;
	}

	Com_Printf("^1ERROR: Cannot find xmodel '%s'.\n", name);
	return XModelDefaultModel(name, Alloc);
}

unsigned short *XModelBoneNames(XModel *model)
{
	return model->parts->hierarchy->names;
}

int XModelGetBoneIndex(const XModel *model, unsigned int name)
{
	int i;
	int numBones;
	unsigned short *names;
	XBoneHierarchy *hierarchy;
	XModelParts *parts;

	parts = model->parts;
	hierarchy = parts->hierarchy;
	names = hierarchy->names;
	numBones = parts->numBones;

	for ( i = numBones - 1; i >= 0; --i )
	{
		if ( name == names[i] )
			break;
	}

	return i;
}

void XModelGetBounds(const XModel *model, float *mins, float *maxs)
{
	VectorCopy(model->mins, mins);
	VectorCopy(model->maxs, maxs);
}

const char *XModelGetLodName(const XModel *model, int lod)
{
	return model->lodInfo[lod].filename;
}

int XModelGetContents(const XModel *model)
{
	return model->contents;
}

inline void AxisTransformVector(const vec3_t in, const vec3_t mat[3], vec3_t out)
{
	out[0] = in[0] * mat[0][0] + in[1] * mat[1][0] + in[2] * mat[2][0];
	out[1] = in[0] * mat[0][1] + in[1] * mat[1][1] + in[2] * mat[2][1];
	out[2] = in[0] * mat[0][2] + in[1] * mat[1][2] + in[2] * mat[2][2];
}

inline void AxisTransposeTransformVector(const vec3_t in, const vec3_t mat[3], vec3_t out)
{
	out[0] = in[0] * mat[0][0] + in[1] * mat[0][1] + in[2] * mat[0][2];
	out[1] = in[0] * mat[1][0] + in[1] * mat[1][1] + in[2] * mat[1][2];
	out[2] = in[0] * mat[2][0] + in[1] * mat[2][1] + in[2] * mat[2][2];
}

int XModelGetCollLod(const XModel *model)
{
	return model->collLod;
}

const trXSkin_t *XModelGetSkins(const XModel *model)
{
	return model->xskins;
}

int XModelGetMemUsage(const XModel *model)
{
	return model->memUsage;
}

int XModelTraceLine(const XModel *model, trace_t *results, DObjAnimMat *boneMtxList, const float *localStart, const float *localEnd, int contentmask)
{
	int boneIdx;
	int numBones;
	DObjAnimMat *Mat;
	vec3_t startDelta;
	vec3_t endDelta;
	TraceExtents boneExtents;
	int boneIndex;
	XModelCollSurf_s *surf;
	XModelCollTri_s *tri;
	vec3_t boneVec;
	vec3_t hit;
	float startDist;
	float endDist;
	float fraction;
	float dist;
	float s;
	float t;
	int i;
	int j;
	vec3_t normal;
	float axis[3][3];

	boneIndex = -1;
	numBones = XModelNumBones(model);

	for ( i = 0; i < model->numCollSurfs; ++i )
	{
		surf = &model->collSurfs[i];

		if ( !(surf->contents & contentmask) )
		{
			continue;
		}

		boneIdx = surf->boneIdx;
		Mat = &boneMtxList[boneIdx];
		VectorSubtract(localStart, Mat->trans, startDelta);
		VectorSubtract(localEnd, Mat->trans, endDelta);
		ConvertQuatToMat(Mat, axis);
		AxisTransposeTransformVector(startDelta, axis, boneExtents.start);
		AxisTransposeTransformVector(endDelta, axis, boneExtents.end);
		CM_CalcTraceEntents(&boneExtents);

		if ( CM_TraceBox(&boneExtents, surf->mins, surf->maxs, results->fraction) )
		{
			continue;
		}

		VectorSubtract(boneExtents.end, boneExtents.start, boneVec);

		for ( j = 0; j < surf->numCollTris; ++j )
		{
			tri = &surf->collTris[j];

			startDist = DotProduct(boneExtents.end, tri->plane) - tri->plane[3];

			if ( startDist >= 0.0f )
			{
				continue;
			}

			endDist = DotProduct(boneExtents.start, tri->plane) - tri->plane[3];

			if ( endDist <= 0.0f )
			{
				continue;
			}

			fraction = (endDist - 0.125f) / (endDist - startDist);
			fraction = I_fmax(fraction, 0.0f);

			if ( fraction >= results->fraction )
			{
				continue;
			}

			dist = endDist / (endDist - startDist);
			VectorMA(boneExtents.start, dist, boneVec, hit);
			s = DotProduct(hit, tri->svec) - tri->svec[3];

			if ( s < -0.001f )
			{
				continue;
			}

			if ( s > 1.001f )
			{
				continue;
			}

			t = DotProduct(hit, tri->tvec) - tri->tvec[3];

			if ( t < -0.001f )
			{
				continue;
			}

			if ( s + t > 1.001f )
			{
				continue;
			}

			boneIndex = boneIdx;
			results->startsolid = 0;
			results->allsolid = 0;
			results->fraction = fraction;
			results->surfaceFlags = surf->surfFlags;
			results->contents = surf->contents;
			results->normal[0] = tri->plane[0];
			results->normal[1] = tri->plane[1];
			results->normal[2] = tri->plane[2];
		}
	}

	if ( boneIndex < 0 )
	{
		return -1;
	}

	Mat = &boneMtxList[boneIndex];
	ConvertQuatToMat(Mat, axis);
	AxisTransformVector(results->normal, axis, normal);
	VectorCopy(normal, results->normal);

	return boneIndex;
}

bool Com_ValidXModelName(const char *name)
{
	return !strncasecmp(name, "xmodel", 6) && (name[6] == '/' || name[6] == PATH_SEP);
}

// Renderer export slots 86 and 87 (unnamed); only the two wrappers below use them
struct refexport_t
{
	void *unused0[87];
	void (*unknown86)();
	void (*unknown87)(const void *arg, int value);
};
extern refexport_t re;

// Read only by the function below; original name unknown.
int xmodel_rendererArg;

// Unused; original name unknown.
void XModel_RendererSlot86()
{
	re.unknown86();
}

// Unused; original name unknown.
void XModel_RendererSlot87(const void *arg)
{
	re.unknown87(arg, xmodel_rendererArg);
}


// Unused; original name unknown.
int xmodelPad1;
