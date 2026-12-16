// Outdoor lookup state and world-to-texture mapping.
#include "r_local.h"
#include "gfx.h"
#include "r_names.h"
void Image_Generate2D(GfxImage *image, const byte *pixels, int width, int height, D3DFORMAT format);
#include <stddef.h>
void MatrixIdentity44(float matrix[4][4]);
void ExpandBounds(const vec3_t addedMins, const vec3_t addedMaxs, vec3_t mins, vec3_t maxs);
void Image_Setup(GfxImage *image, int width, int height, int depth, int flags, DWORD usage, D3DFORMAT format);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face, unsigned int mip, const byte *pixels);

// Retail 101da980..101da9bf; names are descriptive, not PC debug provenance.
static OutdoorGlob outdoorGlob = { 0 };


static const int outdoorMapSize[3] = { 512, 512, 256 };
// Unreferenced 1.0f after outdoorMapSize in retail (101903a4); name unknown.
extern const float r_outdoorUnknownOne;

// Retail 10020560/20, uncalled copy; name from KisakCOD r_outdoor.cpp.
static void Outdoor_TempHunkAllocatePic()
{
	outdoorGlob.pic = (byte *)RI_Hunk_AllocateTempMemory(262144);
}























// Retail 10020580/14, uncalled copy; name from KisakCOD r_outdoor.cpp.
static void Outdoor_TempHunkFreePic()
{
	assert( outdoorGlob.pic );
	RI_Hunk_FreeTempMemory(outdoorGlob.pic);
}

// Retail 10020590/175: trace from above the world to below it.
static float Outdoor_TraceHeightInWorld(float x, float y)
{
	float startZ = outdoorGlob.bbox[1][2] + r_outdoorUnknownOne;
	float endZ = outdoorGlob.bbox[0][2] - r_outdoorUnknownOne;
	vec3_t start = { x, y, startZ };
	vec3_t end = { x, y, endZ };
	trace_t trace;
	memset(&trace, 0, sizeof(trace));
	trace.fraction = 1.0f;
	CM_BoxTrace(&trace, start, end, vec3_origin, vec3_origin, 0, 0x2001);
	return (endZ - startZ) * trace.fraction + startZ;
}

struct OutdoorSurfaceBounds
{
	surfaceType_t type;
	vec3_t mins;
	vec3_t maxs;
};




// Retail 10020640/329: material flag8 excludes a surface from outdoor bounds.
static void R_ComputeOutdoorBounds(const GfxWorld *world)
{
	const GfxSurface *surface;
	const OutdoorSurfaceBounds *bounds;
	int surfIter;
	int dimIter;

	ClearBounds(outdoorGlob.bbox[INFIMUM], outdoorGlob.bbox[SUPREMUM]);
	for (surfIter = 0; surfIter != world->surfaceCount; ++surfIter)
	{
		surface = &world->surfaces[surfIter];
		assertInt( *surface->data == SF_TRIANGLES, *surface->data );
		if (surface->material->info.gameFlags & 8)
			continue;
		bounds = (const OutdoorSurfaceBounds *)surface->data;
		ExpandBounds(bounds->mins, bounds->maxs, outdoorGlob.bbox[INFIMUM], outdoorGlob.bbox[SUPREMUM]);
	}
	for (dimIter = 0; dimIter != 3; ++dimIter)
	{
		if (outdoorGlob.bbox[INFIMUM][dimIter] == MAX_WORLD_COORD)
		{



			sanity( outdoorGlob.bbox[SUPREMUM][dimIter] == MIN_WORLD_COORD );
			outdoorGlob.bbox[INFIMUM][dimIter] = 0.0f;
			outdoorGlob.bbox[SUPREMUM][dimIter] = 0.0f;
		}
		sanity( outdoorGlob.bbox[SUPREMUM][dimIter] >= outdoorGlob.bbox[INFIMUM][dimIter] );
		if (outdoorGlob.bbox[SUPREMUM][dimIter] - outdoorGlob.bbox[INFIMUM][dimIter] < r_outdoorUnknownOne)
		{
			outdoorGlob.bbox[INFIMUM][dimIter] -= 0.5f;
			outdoorGlob.bbox[SUPREMUM][dimIter] += 0.5f;
		}
		sanity( outdoorGlob.bbox[SUPREMUM][dimIter] > outdoorGlob.bbox[INFIMUM][dimIter] );
	}
}

// Retail 10020790/82: the depth map has256 levels, not512.
static void Outdoor_UpdateTransforms()
{
	for (int axis = 0; axis != 3; ++axis)
	{
		outdoorGlob.scale[axis] = (float)(outdoorMapSize[axis] - 1)
			/ (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis]);
		outdoorGlob.invScale[axis] = r_outdoorUnknownOne / outdoorGlob.scale[axis];
		outdoorGlob.add[axis] = -(outdoorGlob.scale[axis] * outdoorGlob.bbox[0][axis]);
	}
}

// Retail 100207f0/150: renderer matrix storage is row-major.
static void Outdoor_SetRendererOutdoorLookupMatrix(GfxWorld *world)
{
	vec3_t scale;
	vec3_t translate;
	for (int axis = 0; axis != 3; ++axis)
	{
		float inverseRange = r_outdoorUnknownOne / (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis]);
		scale[axis] = inverseRange;
		translate[axis] = -(inverseRange * outdoorGlob.bbox[0][axis]);
	}
	MatrixIdentity44(world->outdoorLookupMatrix);
	world->outdoorLookupMatrix[0][0] = scale[0];
	world->outdoorLookupMatrix[1][1] = scale[1];
	world->outdoorLookupMatrix[2][2] = scale[2];
	world->outdoorLookupMatrix[3][0] = translate[0];
	world->outdoorLookupMatrix[3][1] = translate[1];
	world->outdoorLookupMatrix[3][2] = translate[2];
}

// Retail 10020890/25: coordinates refer to texel centers.
static float R_OutdoorTexelToWorld(int axis, int texel)
{
	return ((float)texel + 0.5f - outdoorGlob.add[axis]) * outdoorGlob.invScale[axis];
}

// CoD4 name; Retail 100208b0/77, no retail callers.
static int Outdoor_TransformToTextureClamped(int axis, float world)
{
	return I_clamp(I_ffloor(world * outdoorGlob.scale[axis] + outdoorGlob.add[axis]), 0, outdoorMapSize[axis] - 1);
}









// Name unconfirmed; Retail 10020900/78.
void R_OutdoorEncodeHeight(float height, byte *outByte)
{
	int zTexture;

	zTexture = Outdoor_TransformToTextureClamped(2, height);
	*outByte = (byte)zTexture;
	assert( zTexture == *outByte );
}
static void Outdoor_ComputeTexels()
{
	byte *pixel;
	float x;
	float y;
	float height;
	int row;
	int column;
	assert( outdoorGlob.pic );
	pixel = outdoorGlob.pic;
	for (row = 0; row != 512; ++row)
	{
		y = R_OutdoorTexelToWorld(1, row);
		for (column = 0; column != 512; ++column)
		{
			x = R_OutdoorTexelToWorld(0, column);
			height = Outdoor_TraceHeightInWorld(x, y);
			R_OutdoorEncodeHeight(height, pixel);
			++pixel;
		}
	}
}

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
// Retail 10020a20: DX7 has no outdoor image.
void R_RegisterOutdoorImage(GfxWorld *world)
{
	assert( world );
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		world->outdoorImage = NULL;
		return;
	}
	R_ComputeOutdoorBounds(world);
	Outdoor_UpdateTransforms();
	Outdoor_SetRendererOutdoorLookupMatrix(world);
	world->outdoorImage = Image_Register("$outdoor", 1, 0);





	assert( world->outdoorImage );
}




// Retail 10020a70/136: the saved upload pointer and the pointer freed later differ in ownership.
void R_GenerateOutdoorImage(GfxImage *image)
{
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		sanityFail( "unreachable" );
	Outdoor_TempHunkAllocatePic();
	Outdoor_ComputeTexels();
	Image_Generate2D(image, outdoorGlob.pic, 512, 512, D3DFMT_L8);
	Outdoor_TempHunkFreePic();
}

// Name unconfirmed; Retail 10020b00/14, no retail callers or pointers.
// Name unconfirmed; Retail 10020b10/14, no retail callers.

extern const float r_outdoorUnknownOne = 1.0f;
