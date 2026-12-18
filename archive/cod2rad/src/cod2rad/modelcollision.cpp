#include "cod2rad.h"
#include "cmdline.h"
#include "../cod2map/aabbtree.h"
#include "../common/collvec.h"
#include "../src/xanim/xanim_public.h"
#include <stdlib.h>
#include <string.h>

#undef Assert
#undef AssertFatal

// retail layouts (sizes from the code at 0x411b80..0x412b00)
struct ModelAabbNode_t
{
	float mins[3];
	float maxs[3];
	int itemCount;
	void *items;
	int childCount;
	ModelAabbNode_t *children;
};

struct ModelCollTri_t
{
	float plane[4];
	float svec[4];
	float tvec[4];
	MskMaterial_t *mskMtl;
	float st[3][2];
};

struct RadModelDef_t
{
	XModel *xmodel;
	ModelAabbNode_t *tree;
	RadModelDef_t *next;
};

struct RadModel_t
{
	RadModelDef_t *def;
	char pad04[8];
	float origin[3];
	float axis[3][3];
	float mins[3];
	float maxs[3];
	RadModel_t *next;
};

struct ModelCellNode_t
{
	int axis;
	float dist;
	int itemCount;
	RadModel_t *models;
};

// fatal-flag form of radAssert (retail passes 1 for this one)
#define radAssertFatal(cond, flag) \
	{ \
		if ( !(cond) && !(flag) ) \
		{ \
			switch ( MyAssertHandler( #cond, __FILE__, __LINE__, 1, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				(flag) = 1; \
				break; \
			} \
		} \
	}

extern "C" int AabbBuildTree(AabbTreeBuilder_t *builder);
qboolean CM_TraceBox(TraceExtents *extents, const vec3_t mins, const vec3_t maxs, float fraction);
#define radAssertVa(cond, flag, fmt, a1) RAD_ASSERT(cond, flag, va("%s\n\t" fmt, #cond, a1))
void TransformBounds(const float bounds[2][3], const float origin[3], const float axis[3][3], float out[2][3]);
bool FUN_00409d10(const float *plane, const float *vecs, const float *start, const float *end, float *u, float *v);
bool FUN_004099c0(const MskMaterial_t *mskMtl, const float *st);
RadModelDef_t *ModelCollision_BuildModelDef(XModel *xmodel);
void *operator new(size_t size);
void operator delete(void *ptr);
int XSurfaceGetNumTris(const XSurface *surface);
void XSurfaceGetTris(const XSurface *surface, unsigned short *dstIndices, short offset);
void XSurfaceGetVerts(const XSurface *surf, DObjSkelMat *boneMatrix, float *pVert, float *pTexCoord, float *pNormal);

// file statics in retail address order (0x56eaae0..0x56eaaec); zero initializers keep definition order
RadModelDef_t *radModelDefs = NULL;
static float modelMaxZ = 0;
static struct { RadModel_t *radModels; ModelCellNode_t modelCells[0x3ff]; } // one object: modelCells sits 4 mod 8
	UNNAMED_056eaae8 = { 0 };


void ModelCollision_BuildCellTree_r(unsigned nodeIndex, const float *mins, const float *maxs)
{
	float bound[2];
	float dx, dy;
	int axis;
	float mid;

	if ( nodeIndex > 0x3ff )
		return;

	dx = maxs[0] - mins[0];
	dy = maxs[1] - mins[1];

	axis = ( dx < dy ) ? 1 : 0;

	mid = ( mins[axis] + maxs[axis] ) * 0.5f;

	UNNAMED_056eaae8.modelCells[nodeIndex].axis = axis;
	UNNAMED_056eaae8.modelCells[nodeIndex].dist = mid;

	bound[axis] = mid;

	bound[1 - axis] = maxs[1 - axis];
	ModelCollision_BuildCellTree_r( nodeIndex * 2 + 1, mins, bound );

	bound[1 - axis] = mins[1 - axis];
	ModelCollision_BuildCellTree_r( nodeIndex * 2 + 2, bound, maxs );
}

static void ModelCollision_InsertModel(RadModel_t *model)
{
	ModelCellNode_t *cell;
	unsigned nodeIndex;

	if ( modelMaxZ < model->maxs[2] )
		modelMaxZ = model->maxs[2];

	nodeIndex = 0;
	cell = &UNNAMED_056eaae8.modelCells[0];

	cell->itemCount++;

	for ( ;; )
	{
		int axis = cell->axis;

		if ( model->maxs[axis] < cell->dist - 0.001f )
			nodeIndex = nodeIndex * 2 + 1;
		else if ( model->mins[axis] > cell->dist + 0.001f )
			nodeIndex = nodeIndex * 2 + 2;
		else
			break;

		cell = &UNNAMED_056eaae8.modelCells[nodeIndex];
		cell->itemCount++;

		if ( nodeIndex * 2 + 2 >= 0x3ff )
			break;
	}

	model->next = cell->models;
	cell->models = model;
}

void ModelCollision_BuildCellTree(const float *mins, const float *maxs)
{
	RadModel_t *model;

	ModelCollision_BuildCellTree_r( 0, mins, maxs );

	modelMaxZ = -131072.0f;

	model = UNNAMED_056eaae8.radModels;

	while ( model )
	{
		RadModel_t *next = model->next;

		ModelCollision_InsertModel( model );

		model = next;
	}

	UNNAMED_056eaae8.radModels = NULL;
}

ModelAabbNode_t *ModelCollision_BuildAabbTree(int triCount, void *tris, float (*triMins)[3], float (*triMaxs)[3])
{ static char s_mc_a186 = 0; static char s_mc_a187 = 0;
	AabbTreeNode_t treeNodes[0x2000];
	AabbTreeBuilder_t builder;
	ModelAabbNode_t *nodes;
	int nodeCount;
	int nodeIndex;
	int item;

	builder.itemCount = triCount;
	builder.itemData = tris;
	builder.itemStride = 0x4c;
	builder.hasBoundsData = (void *)1;
	builder.itemMins = (float *)triMins;
	builder.itemMaxs = (float *)triMaxs;
	builder.nodes = treeNodes;
	builder.maxNodes = 0x2000;
	builder.minPartitionSize = 0x10;
	builder.minLeafItems = 0x20;

	nodeCount = AabbBuildTree( &builder );

	nodes = (ModelAabbNode_t *)operator new( nodeCount * sizeof( ModelAabbNode_t ) );

	if ( !nodes )
		Error( "Couldn't allocate %i bytes for model collision AABB tree", nodeCount * sizeof( ModelAabbNode_t ) );

	for ( nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++ )
	{
#line 186
		radAssert( treeNodes[nodeIndex].firstItem >= 0, s_mc_a186 );
#line 187
		radAssert( treeNodes[nodeIndex].firstItem + treeNodes[nodeIndex].itemCount <= triCount, s_mc_a187 );

		nodes[nodeIndex].itemCount = treeNodes[nodeIndex].itemCount;
		nodes[nodeIndex].items = (char *)tris + treeNodes[nodeIndex].firstItem * 0x4c;
		nodes[nodeIndex].childCount = treeNodes[nodeIndex].childCount;
		nodes[nodeIndex].children = &nodes[treeNodes[nodeIndex].firstChild];

		ClearBounds( nodes[nodeIndex].mins, nodes[nodeIndex].maxs );

		for ( item = treeNodes[nodeIndex].firstItem; item < treeNodes[nodeIndex].firstItem + treeNodes[nodeIndex].itemCount; item++ )
			ExpandBounds( triMins[item], triMaxs[item], nodes[nodeIndex].mins, nodes[nodeIndex].maxs );
	}

	return nodes;
}

static void ModelCollision_BuildTri(ModelCollTri_t *tri, const unsigned short *indices, MskMaterial_t *mskMtl,
	const float (*xyz)[3], const float (*st)[2], float *triMins, float *triMaxs)
{
	PlaneFromPoints( tri->plane, xyz[indices[0]], xyz[indices[1]], xyz[indices[2]] );
	MakeCollisionVecs( xyz[indices[0]], xyz[indices[1]], xyz[indices[2]], tri->plane, tri->svec, tri->tvec );

	tri->mskMtl = mskMtl;

	Vector2Copy( st[indices[0]], tri->st[0] );
	Vector2Copy( st[indices[1]], tri->st[1] );
	Vector2Copy( st[indices[2]], tri->st[2] );

	VectorCopy( xyz[indices[0]], triMins );
	VectorCopy( xyz[indices[0]], triMaxs );

	AddPointToBounds( xyz[indices[1]], triMins, triMaxs );
	AddPointToBounds( xyz[indices[2]], triMins, triMaxs );
}

// retail 0x412000 (aligned frame; DObjSkelMat array is 16-byte aligned)
struct ModelSurfRef_t
{
	int modelIndex : 16;
	int surfIndex : 16;
};

struct ModelMtlFlags_t
{
	char pad00[0x40];
	int contentFlags;
	int surfaceFlags;
};

struct ModelDSkel_t
{
	DSkelPartBits_s partBits;
	DObjAnimMat mats[128];
};

RadModelDef_t *ModelCollision_BuildModelDef(XModel *xmodel)
{
	__declspec(align(16)) DObjSkelMat skelMats[128];
	float xyz[5450][3];
	float texCoords[5450][2];
	MskMaterial_t *mtls[64];
	ModelSurfRef_t surfs[64];
	DObjModel_s dobjModels[1];
	int partBits[4];
	char skel[sizeof(ModelDSkel_t)];
	unsigned short indices[32704];
	__declspec(align(16)) DObj obj;
	char lods[8];
	RadModelDef_t *def;
	ModelCollTri_t *tris;
	float (*triMins)[3];
	float (*triMaxs)[3];
	int surfCount;
	int triCount;
	int triIndex;
	int surfTris;
	int i;
	int t;

	def = (RadModelDef_t *)operator new( sizeof( RadModelDef_t ) );

	if ( !def )
		Error( "Out of memory for model collision mesh (%i bytes)", sizeof( RadModelDef_t ) );

	def->xmodel = xmodel;
	def->tree = NULL;
	def->next = radModelDefs;
	radModelDefs = def;

	if ( XModelBad( xmodel ) )
		return def;

	triCount = 0;
	dobjModels[0].model = xmodel;
	dobjModels[0].boneName = NULL;
	dobjModels[0].ignoreCollision = 0;

	DObjCreate( dobjModels, 1, NULL, &obj, 0 );
	DObjCreateSkel( &obj, (DSkel_t *)&skel, 0 );

	memset( partBits, 0xff, sizeof( partBits ) );

	DObjCalcAnim( &obj, partBits );
	DObjCalcSkel( &obj, partBits );

	memset( lods, 0, sizeof( lods ) );

	surfCount = DObjGetSurfaceList( &obj, (DObjSurfRef *)surfs, (unsigned int *)partBits, lods );
	DObjGetMatrixArray( &obj, partBits, skelMats );

	for ( i = 0; i < surfCount; i++ )
	{
		const char *name = DObjGetModelSurfaceName( &obj, surfs[i].modelIndex, surfs[i].surfIndex, lods[surfs[i].modelIndex] );
		ModelMtlFlags_t *mtl = (ModelMtlFlags_t *)LoadMaterial( name );

		mtls[i] = (MskMaterial_t *)mtl;

		if ( ( mtl->surfaceFlags & 0x2003 ) && !( mtl->contentFlags & 0x40000 ) )
			triCount += XSurfaceGetNumTris( (XSurface *)DObjGetModelSurface( &obj, surfs[i].modelIndex, surfs[i].surfIndex, lods[surfs[i].modelIndex] ) );
		else
			mtls[i] = NULL;
	}

	if ( !triCount )
		return def;

	tris = (ModelCollTri_t *)operator new( triCount * sizeof( ModelCollTri_t ) );

	if ( !tris )
		Error( "Out of memory for model collision triangles (%i bytes for %i tris)", triCount * sizeof( ModelCollTri_t ), triCount );

	triMins = (float (*)[3])operator new( triCount * 2 * sizeof( float[3] ) );

	if ( !triMins )
		Error( "Out of memory for model collision triangle bounds (%i bytes for %i tris)", triCount * 2 * sizeof( float[3] ), triCount );
	triMaxs = triMins + triCount;
	triIndex = 0;

	for ( i = 0; i < surfCount; i++ )
	{
		XSurface *surf;
		MskMaterial_t *mtl = mtls[i];

		if ( !mtl )
			continue;

		surf = (XSurface *)DObjGetModelSurface( &obj, surfs[i].modelIndex, surfs[i].surfIndex, lods[surfs[i].modelIndex] );

		XSurfaceGetTris( surf, indices, 0 );
		XSurfaceGetVerts( surf, skelMats, xyz[0], texCoords[0], NULL );

		surfTris = XSurfaceGetNumTris( surf );

		if ( indices[surfTris * 3 - 3] == indices[surfTris * 3 - 2] )
			surfTris--;

		for ( t = 0; t < surfTris; t++ )
			ModelCollision_BuildTri( &tris[triIndex + t], &indices[t * 3], mtl, xyz, texCoords, triMins[triIndex + t], triMaxs[triIndex + t] );

		triIndex += surfTris;
	}

	def->tree = ModelCollision_BuildAabbTree( triIndex, tris, triMins, triMaxs );
	operator delete( triMins );

	return def;
}

static RadModelDef_t *ModelCollision_FindModelDef(XModel *xmodel)
{
	RadModelDef_t *def;

	for ( def = radModelDefs; def; def = def->next )
	{
		if ( def->xmodel == xmodel )
			return def->tree ? def : NULL;
	}

	def = ModelCollision_BuildModelDef( xmodel );
	return def->tree ? def : NULL;
}

void ModelCollision_AddStaticModel(XModel *xmodel, const float *scale, const orientation_t *orient, float *outCenter, float *outBoxHeight)
{ static char s_mc_a357 = 0; static char s_mc_a362 = 0; static char s_mc_a363 = 0; static char s_mc_a364 = 0;
	RadModelDef_t *def;
	RadModel_t *model;
	float localAxis[3][3];
	float absBounds[2][3];

	def = ModelCollision_FindModelDef( xmodel );

	if ( !def )
	{
		outCenter[0] = orient->origin[0];
		outCenter[1] = orient->origin[1];
		outCenter[2] = orient->origin[2];
		return;
	}

	VectorScale( orient->axis[0], scale[0], localAxis[0] );
	VectorScale( orient->axis[1], scale[1], localAxis[1] );
	VectorScale( orient->axis[2], scale[2], localAxis[2] );

	TransformBounds( &def->tree->mins, orient->origin, localAxis, absBounds );

	outCenter[0] = ( absBounds[1][0] + absBounds[0][0] ) * 0.5f;
	outCenter[1] = ( absBounds[1][1] + absBounds[0][1] ) * 0.5f;
	outCenter[2] = ( absBounds[1][2] + absBounds[0][2] ) * 0.5f;

	*outBoxHeight = Vec3Distance( absBounds[0], absBounds[1] );

#line 357
	radAssertVa( (*outBoxHeight >= 0), s_mc_a357, "(*outBoxHeight) = %g", *outBoxHeight );

	if ( !options.modelShadow )
		return;

#line 362
	radAssert( absBounds[1][0] - absBounds[0][0] >= 0, s_mc_a362 );
#line 363
	radAssert( absBounds[1][1] - absBounds[0][1] >= 0, s_mc_a363 );
#line 364
	radAssert( absBounds[1][2] - absBounds[0][2] >= 0, s_mc_a364 );

	model = (RadModel_t *)operator new( sizeof( RadModel_t ) );

	if ( !model )
		Error( "Out of memory on static model instance" );

	RadModel_t **head = &UNNAMED_056eaae8.radModels;
	model->next = *head;
	*head = model;

	model->def = def;

	model->origin[0] = orient->origin[0];
	model->origin[1] = orient->origin[1];
	model->origin[2] = orient->origin[2];

	MatrixInverse( localAxis, model->axis );

	model->mins[0] = absBounds[0][0];
	model->mins[1] = absBounds[0][1];
	model->mins[2] = absBounds[0][2];

	model->maxs[0] = absBounds[1][0];
	model->maxs[1] = absBounds[1][1];
	model->maxs[2] = absBounds[1][2];
}

static bool ModelCollision_TraceAabbNode(const ModelAabbNode_t *node, TraceExtents *trace)
{
	int i;
	float u, v;
	float st[2];

	if ( CM_TraceBox( trace, node->mins, node->maxs, 1.0f ) )
		return false;

	if ( node->childCount )
	{
		for ( i = 0; i < node->childCount; i++ )
		{
			if ( ModelCollision_TraceAabbNode( node->children + i, trace ) )
				return true;
		}
		return false;
	}

	for ( i = 0; i < node->itemCount; i++ )
	{
		const ModelCollTri_t *tri = (const ModelCollTri_t *)node->items + i;

		if ( FUN_00409d10( tri->plane, tri->svec, trace->start, trace->end, &u, &v ) )
		{
			float w;

			if ( !tri->mskMtl->mask )
				return true;

			w = 1.0f - u - v;
			st[0] = w * tri->st[0][0];
			st[1] = w * tri->st[0][1];
			st[0] += u * tri->st[1][0];
			st[1] += u * tri->st[1][1];
			st[0] += v * tri->st[2][0];
			st[1] += v * tri->st[2][1];

			if ( FUN_004099c0( tri->mskMtl, st ) )
				return true;
		}
	}

	return false;
}

static bool ModelCollision_TraceModels(RadModel_t *model, const TraceExtents *trace)
{
	TraceExtents local;
	float d[3];

	for ( ; model; model = model->next )
	{
		if ( CM_TraceBox( (TraceExtents *)trace, model->mins, model->maxs, 1.0f ) )
			continue;

		d[0] = trace->start[0] - model->origin[0];
		d[1] = trace->start[1] - model->origin[1];
		d[2] = trace->start[2] - model->origin[2];
		MatrixTransformVector( d, model->axis, local.start );

		d[0] = trace->end[0] - model->origin[0];
		d[1] = trace->end[1] - model->origin[1];
		d[2] = trace->end[2] - model->origin[2];
		MatrixTransformVector( d, model->axis, local.end );

		CM_CalcTraceEntents( &local );

		if ( ModelCollision_TraceAabbNode( model->def->tree, &local ) )
			return true;
	}

	return false;
}

static bool ModelCollision_TraceCellNode_r(unsigned nodeIndex, const float *start, const float *end)
{ static char s_mc_a485 = 0;
	TraceExtents line;
	ModelCellNode_t *node;
	float mid[3];
	float frac;

	if ( start[2] >= modelMaxZ && end[2] >= modelMaxZ )
		return false;

	line.start[0] = start[0];
	line.start[1] = start[1];
	line.start[2] = start[2];
	line.end[0] = end[0];
	line.end[1] = end[1];
	line.end[2] = end[2];

	CM_CalcTraceEntents( &line );

	node = &UNNAMED_056eaae8.modelCells[nodeIndex];

	for ( ;; )
	{
		if ( !node->itemCount )
			return false;

		if ( ModelCollision_TraceModels( node->models, &line ) )
			return true;

		if ( nodeIndex * 2 + 2 >= 0x3ff )
			return false;

		if ( start[node->axis] <= node->dist && end[node->axis] <= node->dist )
		{
			nodeIndex = nodeIndex * 2 + 1;
		}
		else if ( start[node->axis] >= node->dist && end[node->axis] >= node->dist )
		{
			nodeIndex = nodeIndex * 2 + 2;
		}
		else
		{
#line 485
			radAssertFatal( end[node->axis] - start[node->axis] != 0, s_mc_a485 );

			frac = ( node->dist - start[node->axis] ) / ( end[node->axis] - start[node->axis] );

			mid[0] = ( end[0] - start[0] ) * frac + start[0];
			mid[1] = ( end[1] - start[1] ) * frac + start[1];
			mid[2] = ( end[2] - start[2] ) * frac + start[2];

			mid[node->axis] = node->dist;

			if ( start[node->axis] < node->dist )
			{
				if ( ModelCollision_TraceCellNode_r( nodeIndex * 2 + 1, start, mid ) )
					return true;
				return ModelCollision_TraceCellNode_r( nodeIndex * 2 + 2, mid, end );
			}

			if ( ModelCollision_TraceCellNode_r( nodeIndex * 2 + 2, start, mid ) )
				return true;
			return ModelCollision_TraceCellNode_r( nodeIndex * 2 + 1, mid, end );
		}

		node = &UNNAMED_056eaae8.modelCells[nodeIndex];
	}

}

bool ModelCollision_TraceLine(const float *start, const float *end)
{
	return ModelCollision_TraceCellNode_r( 0, start, end );
}
