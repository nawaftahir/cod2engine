#pragma once
#include "cod2rad.h"
#include "poly2d.h"
#include "../common/threads.h"

#define GEO_MAX_DRAW_VERTS 0x80000
#define GEO_MAX_TRIANGLES 0x100000
#define GEO_MAX_MODELS 0x3ff
#define GEO_LIGHTMAP_NONE 0x1f

struct GeoVertex_t
{
	vec3_t xyz;
	vec3_t normal;
	unsigned char color[4];
	vec2_t st;
	vec2_t lmapSt;
	vec3_t tangent;
	vec3_t binormal;
};

// 0x4c bytes
struct GeoTriangle_t
{
	int visit[MAX_THREADS];
	int indices[3];
	short modelIndex;
	unsigned short lightmapIndex;
	vec3_t normal;
	float dist;
	float planeB[4];
	float planeC[4];
	MskMaterial_t *mskMtl;
};

struct GeoBspNode_t;
struct GeoBspLeaf_t;

// retail: one 8-aligned object from 0x4629e8 (tri count + tris + the rest); separate arrays would be padded to 8
struct GeoGlob_t
{
	int triCount;
	GeoTriangle_t tris[GEO_MAX_TRIANGLES];
	int worldSpaceXyzCount;
	vec3_t worldSpaceXyz[GEO_MAX_DRAW_VERTS];
	orientation_t modelOrientation[GEO_MAX_MODELS];
	int traceStamp[MAX_THREADS];
	int triRefCount;
	int triRefMax;
	GeoTriangle_t **triRefs;
	int bspNodeCount;
	GeoBspNode_t *bspNodes;
	int bspLeafCount;
	GeoBspLeaf_t *bspLeaves;
	int sampleSubdivision;
	Poly2dGridCallback_t sampleFunc;
	float *triMin;
	float *triMax;
	float *triFlat;
};

// ray cast: hit triangle, barycentric u v, hit fraction
struct GeoTraceHit_t
{
	GeoTriangle_t *tri;
	float u;
	float v;
	float fraction;
};

extern GeoGlob_t geoGlob;
// retail builds its vertices in place in the bspfile.c draw vertex lump (same 68-byte layout), as CoD4 does
extern "C" char diskGfxVertices[];
#define geoVertices ((GeoVertex_t *)diskGfxVertices)

void Geo_AddModel(const BspTriSoup_t *surf, int modelIndex, const orientation_t *orient);
void Geo_AddTriangle(MskMaterial_t *si, const vec3_t xyz0, const vec3_t xyz1, const vec3_t xyz2, const vec2_t st0, const vec2_t st1, const vec2_t st2);
void Geo_BuildCollisionData();
void FUN_0040a1d0(int thread, const float *start, const float *end, GeoTraceHit_t *hit);
bool FUN_0040a260(int thread, const float *start, const float *end);
void Geo_Init();
void Geo_CalcSampleAreas(int threads);
void Geo_BuildTransport(int threads);
void Geo_ForEachSample(Poly2dGridCallback_t func, int arg, int threads);
