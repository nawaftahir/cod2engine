#include "geometry.h"
#include "lighting.h"
#include "poly2d.h"
#include "../src/universal/linearmapping.h"
#include "cmdline.h"
#include <stdlib.h>
#include <string.h>


// retail .bss order; zero initializers keep MSVC .bss in definition order
GeoGlob_t geoGlob = { 0 };

// one ignore byte per assert, in retail address order (0x566e9f8...)
char s_dis0 = 0;
char s_dis1 = 0;
char s_dis2 = 0;
char s_dis3 = 0;
char s_mask0 = 0;
char s_mask1 = 0;
char s_axial0 = 0;
char s_axial1 = 0;
char s_axial2 = 0;
char s_axial3 = 0;
char s_axial4 = 0;
char s_axial5 = 0;
char s_axial6 = 0;
char s_axial7 = 0;
char s_leaf2 = 0;
char s_leaf0 = 0;
char s_leaf1 = 0;
char s_part0 = 0;
char s_conv0 = 0;
char s_conv1 = 0;
char s_copy0 = 0;
char s_walk0 = 0;
char s_walk1 = 0;
char s_walk2 = 0;
char s_walk3 = 0;
char s_walk4 = 0;
char s_walk5 = 0;
char s_tr0 = 0;
char s_tr1 = 0;
char s_tr2 = 0;
char s_tr3 = 0;
char s_tr4 = 0;
char s_tr5 = 0;
char s_tr6 = 0;
char s_tr7 = 0;
char s_tr8 = 0;
char s_tr9 = 0;
char s_tr10 = 0;
char s_coll0 = 0;

void MakeCollisionVecs(const float *v0, const float *v1, const float *v2, const float *normal, float *svec, float *tvec);

static float Geo_ComputeTriangleNormal(GeoTriangle_t *tri)
{
	vec3_t d2;
	vec3_t d1;
	float len;
	const float *v[3];

	v[0] = geoGlob.worldSpaceXyz[tri->indices[0]];
	v[1] = geoGlob.worldSpaceXyz[tri->indices[1]];
	v[2] = geoGlob.worldSpaceXyz[tri->indices[2]];

	VectorSubtract(v[1], v[0], d1);
	VectorSubtract(v[2], v[0], d2);
	Vec3Cross(d2, d1, tri->normal);

	len = Vec3Normalize(tri->normal);
	if (len == 0.0f)
		return len;

	tri->dist = DotProduct(tri->normal, v[0]);
	MakeCollisionVecs(v[0], v[1], v[2], tri->normal, tri->planeB, tri->planeC);

	return len * 0.5f;
}

static void Geo_TransformModelVertex(int vertIndex, const orientation_t *or)
{
#line 138
	radAssertMsg((vertIndex >= 0 && vertIndex < diskVertCount), s_dis1, "(vertIndex) = %i", vertIndex);
	radAssert(or, s_dis0);

	OrientationPosToWorldPos(or, geoVertices[vertIndex].xyz, geoGlob.worldSpaceXyz[vertIndex]);
}

void Lighting_UseLightmap(int lmapIndex);

static bool SurfaceCastsShadow(const MskMaterial_t *mskMtl)
{
	if (mskMtl->flags & 4)
		return true;
	if (mskMtl->flags & 0x40000)
		return false;
	if ((mskMtl->toolFlags & 0x70) == 0x10)
		return true;
	if (mskMtl->mask)
		return true;
	return false;
}

static bool FUN_004094d0(const GeoTriangle_t *tri)
{
	const float *b = geoVertices[tri->indices[1]].lmapSt;
	const float *a = geoVertices[tri->indices[0]].lmapSt;
	const float *c;

	if (a[0] == b[0] && a[1] == b[1])
		return true;
	c = geoVertices[tri->indices[2]].lmapSt;
	if (b[0] == c[0] && b[1] == c[1])
		return true;
	if (c[0] == a[0] && c[1] == a[1])
		return true;
	return false;
}

static void Geo_AddModelTriangle(const BspTriSoup_t *surf, int modelIndex, const orientation_t *orient, MskMaterial_t *mskMtl, int triIndex)
{
	GeoTriangle_t *tri = &geoGlob.tris[geoGlob.triCount];
	const unsigned short *indices;
	int i;

	tri->mskMtl = mskMtl;
	tri->modelIndex = (short)modelIndex;
	unsigned short lm = surf->lightmapIndex;
	tri->lightmapIndex = lm;
	if (lm != GEO_LIGHTMAP_NONE)
		Lighting_UseLightmap(lm);

	indices = &drawIndexes[surf->firstIndex];
	for (i = 0; i < 3; i++)
	{
		tri->indices[i] = indices[triIndex * 3 + i] + surf->firstVertex;
		Geo_TransformModelVertex(tri->indices[i], orient);
	}

	if (Geo_ComputeTriangleNormal(tri) != 0.0f)
		geoGlob.triCount++;
}

void Geo_AddModel(const BspTriSoup_t *surf, int modelIndex, const orientation_t *orient)
{
	MskMaterial_t *mskMtl;
	int triCount;
	int i;

#line 205
	radAssertMsg((modelIndex >= 0 && modelIndex < (sizeof(geoGlob.modelOrientation) / (sizeof(geoGlob.modelOrientation[0]) * (sizeof(geoGlob.modelOrientation) != 4 || sizeof(geoGlob.modelOrientation[0]) <= 4)))), s_dis2, "(modelIndex) = %i", modelIndex);

	geoGlob.modelOrientation[modelIndex] = *orient;
	mskMtl = LoadMaterial(dshaders[surf->materialIndex].name);
	triCount = surf->indexCount / 3;
	for (i = 0; i < triCount; i++)
		Geo_AddModelTriangle(surf, modelIndex, orient, mskMtl, i);
}

static int Geo_AddVertex(const vec3_t xyz, const vec2_t st)
{
	GeoVertex_t *vert;
	int i;
	int lo;
	int index;

	lo = geoGlob.worldSpaceXyzCount - 2000 > diskVertCount ? geoGlob.worldSpaceXyzCount - 2000 : diskVertCount;

	for (i = geoGlob.worldSpaceXyzCount - 1; i >= lo; i--)
	{
		if (!VectorCompare(xyz, geoGlob.worldSpaceXyz[i]))
			continue;
		if (!Vector2Compare(st, geoVertices[i].st))
			continue;
		return i;
	}

	if (geoGlob.worldSpaceXyzCount == GEO_MAX_DRAW_VERTS)
		Error("MAX_MAP_DRAW_VERTS (%i) exceeded.  The BSP has %i verts for visible geometry, leaving only %i verts for invisible shadow casters.", geoGlob.worldSpaceXyzCount, diskVertCount, geoGlob.worldSpaceXyzCount - diskVertCount);

	if (geoGlob.triCount == GEO_MAX_TRIANGLES)
		Error("MAX_MAP_TRIANGLES (%i) exceeded.  The BSP has %i triangles for visible geometry, leaving only %i triangles for invisible shadow casters.", GEO_MAX_TRIANGLES, GEO_MAX_TRIANGLES, 0);

	index = geoGlob.worldSpaceXyzCount++;
	VectorCopy(xyz, geoGlob.worldSpaceXyz[index]);

	VectorCopy(xyz, geoVertices[index].xyz);
	geoVertices[index].st[0] = st[0];
	geoVertices[index].st[1] = st[1];
	geoVertices[index].lmapSt[0] = 0.0f;
	geoVertices[index].lmapSt[1] = 0.0f;
	VectorSet(geoVertices[index].normal, 0.0f, 0.0f, 1.0f);
	VectorSet(geoVertices[index].tangent, 1.0f, 0.0f, 0.0f);
	VectorSet(geoVertices[index].binormal, 0.0f, 1.0f, 0.0f);
	geoVertices[index].color[2] = 0xff;
	geoVertices[index].color[1] = 0xff;
	geoVertices[index].color[0] = 0xff;
	geoVertices[index].color[3] = 0xff;
	return index;
}

void Geo_AddTriangle(MskMaterial_t *si, const vec3_t xyz0, const vec3_t xyz1, const vec3_t xyz2, const vec2_t st0, const vec2_t st1, const vec2_t st2)
{
	GeoTriangle_t *tri;

#line 252
	radAssert(si, s_dis3);

	if (SurfaceCastsShadow(si))
	{
		tri = &geoGlob.tris[geoGlob.triCount];
		tri->indices[0] = Geo_AddVertex(xyz0, st0);
		tri->indices[1] = Geo_AddVertex(xyz1, st1);
		tri->indices[2] = Geo_AddVertex(xyz2, st2);
		tri->mskMtl = si;
		tri->modelIndex = 0;
		tri->lightmapIndex = GEO_LIGHTMAP_NONE;
		if (Geo_ComputeTriangleNormal(tri) > 0.0f)
			geoGlob.triCount++;
	}
}

struct GeoPlane_t
{
	float normal[3];
	float dist;
};

struct GeoBspNode_t
{
	GeoPlane_t plane;
	int children[2];
};

struct GeoBspLeaf_t
{
	int triCount;
	int firstTri;
};

// disk bsp node (36 bytes) and plane (16 bytes)
struct BspNode_t
{
	int planeNum;
	int children[2];
	int mins[3];
	int maxs[3];
};

struct BspPlane_t
{
	float normal[3];
	float dist;
};

extern "C" BspNode_t dnodes[];
extern "C" int numnodes;
extern "C" BspPlane_t dplanes[];


// sweep buffers

// ignore bytes, retail address order

#define GEO_SPLIT_EPSILON 0.001f
#define GEO_SWEEP_START -131073.0f
#define SIDE_FRONT 0
#define SIDE_BACK 1
#define SIDE_ON 2
#define SIDE_CROSS 3

// ray cast hit: triangle, barycentric u v, hit fraction (same layout as compile.cpp)
struct GeoTraceHit_t
{
	GeoTriangle_t *tri;
	float u;
	float v;
	float fraction;
};

// one ray: thread index, start, end, end - start, nearest hit (null for a yes/no test)
struct GeoRay_t
{
	int thread;
	vec3_t start;
	vec3_t end;
	vec3_t delta;
	GeoTraceHit_t *hit;
};

void VectorMAA(const float *v, float s, const float *b, float *o);

// ignore bytes, retail address order (0x566e9fc, 0x566e9fd)

bool FUN_004099c0(const MskMaterial_t *si, const float *st)
{
	int x, y, bit;
	unsigned char bm;

#line 277
	radAssertMsg(((((si->width) & ((si->width) - 1)) == 0)), s_mask1, "(si->width) = %i", si->width);
	radAssertMsg(((((si->height) & ((si->height) - 1)) == 0)), s_mask0, "(si->height) = %i", si->height);

	x = (si->width - 1) & I_fround(si->width * st[0]);
	y = (si->height - 1) & I_fround(si->height * st[1]);
	bit = y * si->width + x;
	bm = 1 << (bit & 7);
	if (si->mask[bit >> 3] & bm)
		return true;
	return false;
}

static float *Geo_InterpolateST(const GeoTriangle_t *tri, float *out, float u, float v)
{
	float w = 1.0f - u - v;
	const float *st;

	st = geoVertices[tri->indices[0]].st;
	out[0] = w * st[0];
	out[1] = w * st[1];
	st = geoVertices[tri->indices[1]].st;
	out[0] += u * st[0];
	out[1] += u * st[1];
	st = geoVertices[tri->indices[2]].st;
	out[0] += v * st[0];
	out[1] += v * st[1];
	return out;
}

static void Geo_TraceTriangle(GeoRay_t *ray, GeoTriangle_t *tri)
{
	float frac, d0, d1;

	if (tri->visit[ray->thread] == geoGlob.traceStamp[ray->thread])
		return;
	tri->visit[ray->thread] = geoGlob.traceStamp[ray->thread];

	d1 = DotProduct(ray->end, tri->normal) - tri->dist;
	d0 = DotProduct(ray->start, tri->normal) - tri->dist;
	if (d0 * d1 > 0.0f)
		return;
	if (d0 == d1)
		return;
	frac = d0 / (d0 - d1);
	if (frac >= ray->hit->fraction)
		return;

	{
		float u, v;

		{
			vec3_t p;

			VectorMAA(ray->start, d0 / (d0 - d1), ray->delta, p);
			u = DotProduct(p, tri->planeB) - tri->planeB[3];
			if (u < 0.0f || u > 1.0f)
				return;
			v = DotProduct(p, tri->planeC) - tri->planeC[3];
			if (v < 0.0f || u + v > 1.0f)
				return;
		}

		{
			MskMaterial_t *mtl = tri->mskMtl;
			vec2_t st;
			if (mtl->mask)
			{
				Geo_InterpolateST(tri, st, u, v);
				if (!FUN_004099c0(mtl, st))
					return;
			}
		}
		ray->hit->tri = tri;
		ray->hit->u = u;
		ray->hit->v = v;
		ray->hit->fraction = frac;
	}
}

bool FUN_00409d10(const float *plane, const float *vecs, const float *start, const float *end, float *u, float *v)
{
	float d0, d1, t, uu, vv;
	vec3_t p;

	d1 = DotProduct(plane, end) - plane[3];
	d0 = DotProduct(plane, start) - plane[3];
	if (d0 * d1 > 0.0f)
		return false;
	if (d0 == d1)
		return false;

	t = d0 / (d0 - d1);
	p[0] = (end[0] - start[0]) * t + start[0];
	p[1] = (end[1] - start[1]) * t + start[1];
	p[2] = (end[2] - start[2]) * t + start[2];

	uu = DotProduct(p, vecs) - vecs[3];
	if (uu < 0.0f || uu > 1.0f)
		return false;
	vv = DotProduct(p, vecs + 4) - vecs[7];
	if (vv < 0.0f || uu + vv > 1.0f)
		return false;
	*u = uu;
	*v = vv;
	return true;
}

static bool Geo_TrianglePasses(GeoRay_t *ray, GeoTriangle_t *tri)
{
	float u, v;
	vec2_t st;
	MskMaterial_t *mtl;

	if (tri->visit[ray->thread] == geoGlob.traceStamp[ray->thread])
		return true;
	tri->visit[ray->thread] = geoGlob.traceStamp[ray->thread];

	if (!FUN_00409d10(tri->normal, tri->planeB, ray->start, ray->end, &u, &v))
		return true;
	mtl = tri->mskMtl;
	if (!mtl->mask)
		return false;
	Geo_InterpolateST(tri, st, u, v);
	if (FUN_004099c0(mtl, st))
		return false;
	return true;
}

static bool Geo_AllTrianglesPass(GeoRay_t *ray, GeoTriangle_t **triList, int triCount)
{
	int i;

	for (i = 0; i < triCount; i++)
	{
		if (!Geo_TrianglePasses(ray, triList[i]))
			return false;
	}
	return true;
}

static void Geo_TraceNode(int node, const float *start, const float *end, GeoRay_t *ray)
{
	const GeoBspNode_t *n;
	float d0, d1, inv;
	vec3_t mid;
	int side, i, triCount;
	const GeoBspLeaf_t *leaf;
	GeoTriangle_t **triList;

	while (1)
	{
		if (node < 0)
			break;
		n = &geoGlob.bspNodes[node];
		d0 = DotProduct(n->plane.normal, start) - n->plane.dist;
		d1 = DotProduct(n->plane.normal, end) - n->plane.dist;
		if (d0 * d1 < 0.0f)
		{
			inv = 1.0f / (d0 - d1);
			mid[0] = (d0 * end[0] - d1 * start[0]) * inv;
			mid[1] = (d0 * end[1] - d1 * start[1]) * inv;
			mid[2] = (d0 * end[2] - d1 * start[2]) * inv;
			side = d0 > 0.0f ? 0 : 1;
			Geo_TraceNode(n->children[side], start, mid, ray);
			Geo_TraceNode(n->children[1 - side], mid, end, ray);
			return;
		}
		node = n->children[d0 + d1 > 0.0f ? 0 : 1];
	}
	if (node == -1)
		return;
	leaf = &geoGlob.bspLeaves[-2 - node];
	triCount = leaf->triCount;
	triList = &geoGlob.triRefs[leaf->firstTri];
	for (i = 0; i < triCount; i++)
		Geo_TraceTriangle(ray, triList[i]);
	return;
}

static bool Geo_AnyHitNode(int node, const float *start, const float *end, GeoRay_t *ray)
{
	const GeoBspNode_t *n;
	float d0, d1, inv;
	vec3_t mid;
	int side;
	const GeoBspLeaf_t *leaf;

	while (1)
	{
		if (node < 0)
		{
			if (node != -1)
			{
				leaf = &geoGlob.bspLeaves[-2 - node];
				return Geo_AllTrianglesPass(ray, &geoGlob.triRefs[leaf->firstTri], leaf->triCount);
			}
			return true;
		}
		n = &geoGlob.bspNodes[node];
		d0 = DotProduct(start, n->plane.normal) - n->plane.dist;
		d1 = DotProduct(end, n->plane.normal) - n->plane.dist;
		if (d0 * d1 < 0.0f)
		{
			inv = 1.0f / (d0 - d1);
			mid[0] = (d0 * end[0] - d1 * start[0]) * inv;
			mid[1] = (d0 * end[1] - d1 * start[1]) * inv;
			mid[2] = (d0 * end[2] - d1 * start[2]) * inv;
			side = d0 > 0.0f ? 0 : 1;
			if (!Geo_AnyHitNode(n->children[side], start, mid, ray))
				return false;
			return Geo_AnyHitNode(n->children[1 - side], mid, end, ray);
		}
		node = n->children[d0 + d1 > 0.0f ? 0 : 1];
	}
}

void FUN_0040a1d0(int thread, const float *start, const float *end, GeoTraceHit_t *hit)
{
	GeoRay_t ray;

	VectorCopy(start, ray.start);
	VectorCopy(end, ray.end);
	VectorSubtract(ray.end, ray.start, ray.delta);
	memset(hit, 0, sizeof(*hit));
	hit->fraction = 1.0f;
	ray.hit = hit;
	geoGlob.traceStamp[thread]++;
	ray.thread = thread;
	Geo_TraceNode(0, start, end, &ray);
}

bool FUN_0040a260(int thread, const float *start, const float *end)
{
	GeoRay_t ray;

	VectorCopy(start, ray.start);
	VectorCopy(end, ray.end);
	VectorSubtract(ray.end, ray.start, ray.delta);
	geoGlob.traceStamp[thread]++;
	ray.thread = thread;
	ray.hit = 0;
	return Geo_AnyHitNode(0, start, end, &ray);
}

void FUN_0040a2e0()
{
	geoGlob.triCount = 0;
	geoGlob.worldSpaceXyzCount = diskVertCount;
}

static int Geo_TriangleSide(const GeoTriangle_t *tri, const GeoPlane_t *plane)
{
	bool front = false;
	bool back = false;
	int i;

	for (i = 0; i < 3; i++)
	{
		const float *xyz = geoGlob.worldSpaceXyz[tri->indices[i]];
		float d = xyz[0] * plane->normal[0] + xyz[1] * plane->normal[1] + xyz[2] * plane->normal[2] - plane->dist;

		if (d > GEO_SPLIT_EPSILON)
			front = true;
		else if (d < -GEO_SPLIT_EPSILON)
			back = true;
	}

	if (front)
		return back ? SIDE_CROSS : SIDE_FRONT;
	return back ? SIDE_BACK : SIDE_ON;
}

static int Geo_SplitCost(int triCount, const int *sideCount)
{
	int split = sideCount[SIDE_ON] + sideCount[SIDE_CROSS];
	int sided = triCount - split;
	if (sideCount[SIDE_FRONT] == sided || sideCount[SIDE_BACK] == sided)
		return 0x7fffffff;
	return abs(sideCount[SIDE_FRONT] - sideCount[SIDE_BACK]) + split * 2;
}

static int Geo_PlaneCost(int triCount, const GeoPlane_t *plane, GeoTriangle_t **triList)
{
	int sideCount[4];
	int i;

	memset(sideCount, 0, sizeof(sideCount));

	for (i = 0; i < triCount; i++)
		sideCount[Geo_TriangleSide(triList[i], plane)]++;

	return Geo_SplitCost(triCount, sideCount);
}

int Geo_CompareFloat(const void *a, const void *b)
{
	float d = *(const float *)a - *(const float *)b;

	if (d < 0.0f)
		return -1;
	if (d > 0.0f)
		return 1;
	return 0;
}

static void Geo_TriangleAxisExtent(const GeoTriangle_t *tri, int axis, float *minMax)
{
	int i;

	minMax[0] = geoGlob.worldSpaceXyz[tri->indices[0]][axis];
	minMax[1] = minMax[0];
	for (i = 1; i < 3; i++)
	{
		float v = geoGlob.worldSpaceXyz[tri->indices[i]][axis];

		if (v < minMax[0])
			minMax[0] = v;
		else if (minMax[1] < v)
			minMax[1] = v;
	}
}

static int Geo_ChooseAxialSplitPlane(GeoTriangle_t **triList, int triCount, GeoBspNode_t *node)
{
	float minMax[2];
	int bestCost = 0x7fffffff;
	int bestAxis = -1;
	float bestDist = 0.0f;
	int axis;

	for (axis = 0; axis < 3; axis++)
	{
		int countCoplanar = 0;
		int countMinMax = 0;
		int iMin, iMax, iFlat;
		int startCount, onCount;
		int sideCount[4];
		float pos, prevPos, nextPos;
		int i;

		for (i = 0; i < triCount; i++)
		{
			Geo_TriangleAxisExtent(triList[i], axis, minMax);
			if (minMax[0] == minMax[1])
			{
				geoGlob.triFlat[countCoplanar++] = minMax[0];
			}
			else
			{
				geoGlob.triMin[countMinMax] = minMax[0];
				geoGlob.triMax[countMinMax] = minMax[1];
				countMinMax++;
			}
		}

#line 748
		radAssert(countMinMax <= triCount, s_axial7);
		radAssert(countCoplanar <= triCount, s_axial6);
		radAssert(countMinMax + countCoplanar == triCount, s_axial5);

		qsort(geoGlob.triMin, countMinMax, 4, Geo_CompareFloat);
		qsort(geoGlob.triMax, countMinMax, 4, Geo_CompareFloat);
		qsort(geoGlob.triFlat, countCoplanar, 4, Geo_CompareFloat);

		sideCount[SIDE_FRONT] = 0;
		sideCount[SIDE_BACK] = triCount;
		sideCount[SIDE_ON] = 0;
		sideCount[SIDE_CROSS] = 0;
		iMin = 0;
		iMax = 0;
		iFlat = 0;
		startCount = 0;
		onCount = 0;
		pos = GEO_SWEEP_START;
		nextPos = geoGlob.triMin[0] < geoGlob.triFlat[0] ? geoGlob.triMin[0] : geoGlob.triFlat[0];

		while (nextPos < 3.402823466e+38f)
		{
			sideCount[SIDE_CROSS] += startCount;
			sideCount[SIDE_BACK] -= startCount;
			prevPos = pos;
			pos = nextPos;
			nextPos = 3.402823466e+38f;
			startCount = 0;

			while (iMin < countMinMax && geoGlob.triMin[iMin] == pos)
			{
				startCount++;
				iMin++;
			}
			if (iMin < countMinMax && geoGlob.triMin[iMin] < nextPos)
				nextPos = geoGlob.triMin[iMin];

			while (iMax < countMinMax && geoGlob.triMax[iMax] == pos)
			{
				sideCount[SIDE_FRONT]++;
				sideCount[SIDE_CROSS]--;
				iMax++;
			}
			if (iMax < countMinMax && geoGlob.triMax[iMax] < nextPos)
				nextPos = geoGlob.triMax[iMax];

			sideCount[SIDE_ON] -= onCount;
			sideCount[SIDE_FRONT] += onCount;
			onCount = 0;
			while (iFlat < countCoplanar && geoGlob.triFlat[iFlat] == pos)
			{
				iFlat++;
				onCount++;
			}
			sideCount[SIDE_ON] += onCount;
			sideCount[SIDE_BACK] -= onCount;
			if (iFlat < countCoplanar && geoGlob.triFlat[iFlat] < nextPos)
				nextPos = geoGlob.triFlat[iFlat];

#line 822
			radAssert(sideCount[SIDE_FRONT] + sideCount[SIDE_BACK] + sideCount[SIDE_CROSS] + sideCount[SIDE_ON] == triCount, s_axial4);
			radAssert(sideCount[SIDE_FRONT] >= 0, s_axial3);
			radAssert(sideCount[SIDE_BACK] >= 0, s_axial2);
			radAssert(sideCount[SIDE_CROSS] >= 0, s_axial1);
			radAssert(sideCount[SIDE_ON] >= 0, s_axial0);

			if (nextPos - pos < GEO_SPLIT_EPSILON * 2.0f)
				continue;
			if (pos - prevPos < GEO_SPLIT_EPSILON * 2.0f)
				continue;
			if (abs(sideCount[SIDE_FRONT] - sideCount[SIDE_BACK]) > triCount / 2)
				continue;

			{
				int cost = Geo_SplitCost(triCount, sideCount);

				if (cost < bestCost)
				{
					bestCost = cost;
					bestAxis = axis;
					bestDist = pos;
				}
			}
		}
	}

	if (bestAxis >= 0)
	{
		node->plane.normal[0] = 0.0f;
		node->plane.normal[1] = 0.0f;
		node->plane.normal[2] = 0.0f;
		node->plane.normal[bestAxis] = 1.0f;
		node->plane.dist = bestDist;
	}
	return bestCost;
}

static bool Geo_ChooseSplitPlane(int triCount, GeoTriangle_t **triList, GeoBspNode_t *node)
{
	int bestCost;
	int i;
	if (triCount <= 16)
		return false;

	bestCost = Geo_ChooseAxialSplitPlane(triList, triCount, node);
	if (triCount <= 128)
	{
		for (i = 0; i < triCount; i++)
		{
			const GeoPlane_t *plane = (const GeoPlane_t *)&triList[i]->normal;
			int cost = Geo_PlaneCost(triCount, plane, triList);
			if (bestCost > cost)
			{
				bestCost = cost;
				VectorCopy4(triList[i]->normal, (float *)node);
			}
		}
	}
	return bestCost < 0x7fffffff;
}

static int Geo_AllocBspLeaf(GeoTriangle_t *const *triRefs, int triCount)
{
	GeoBspLeaf_t *leaf;
	int leafIndex;

#line 886
	radAssert(triRefs, s_leaf1);
	radAssert(triCount, s_leaf0);

	if (geoGlob.triRefCount + triCount > geoGlob.triRefMax)
		Error("Ran out of triangle refs");

#line 891
	radAssertMsg((geoGlob.bspLeafCount < (((32 * 1024) * 8) + 1)), s_leaf2, "(geoGlob.bspLeafCount) = %i", geoGlob.bspLeafCount);

	leafIndex = geoGlob.bspLeafCount++;
	leaf = &geoGlob.bspLeaves[leafIndex];
	leaf->triCount = triCount;
	leaf->firstTri = geoGlob.triRefCount;
	geoGlob.triRefCount += triCount;
	memcpy(&geoGlob.triRefs[leaf->firstTri], triRefs, triCount * 4);
	return -2 - leafIndex;
}

static int Geo_PartitionBySide(int side, int triCount, const GeoPlane_t *plane, GeoTriangle_t **triList)
{
	int other;
	int i;

#line 912
	radAssert(side == SIDE_FRONT || side == SIDE_BACK, s_part0);

	other = 1 - side;
	i = 0;
	while (i < triCount)
	{
		GeoTriangle_t *tri = triList[i];

		if (Geo_TriangleSide(tri, plane) != other)
		{
			i++;
		}
		else
		{
			GeoTriangle_t *last = triList[triCount - 1];

			triCount--;
			triList[triCount] = tri;
			triList[i] = last;
		}
	}
	return triCount;
}

// retail calls 0x40ad00 from BuildBspTree (0x40ae9c), never inlines it
#pragma auto_inline(off)
static int Geo_BuildBspTree_r(int child, GeoTriangle_t **triList, int triCount)
{
	GeoBspNode_t *node;
	int side;

	if (!triCount)
		return -1;

	if (child < 0)
	{
		child = geoGlob.bspNodeCount;
		node = &geoGlob.bspNodes[child];
		if (child == 0x40000 || !Geo_ChooseSplitPlane(triCount, triList, node))
			return Geo_AllocBspLeaf(triList, triCount);
		node->children[0] = -1;
		node->children[1] = -1;
		geoGlob.bspNodeCount++;
	}
	else
	{
		node = &geoGlob.bspNodes[child];
	}

	for (side = 0; side < 2; side++)
	{
		int kept = Geo_PartitionBySide(side, triCount, &node->plane, triList);

		node->children[side] = Geo_BuildBspTree_r(node->children[side], triList, kept);
	}
	return child;
}

#pragma auto_inline(on)

void Geo_BuildBspTree()
{
	GeoTriangle_t **triList;
	int count;
	int i;

	triList = new GeoTriangle_t *[geoGlob.triCount];
	if (!triList)
		Error("Couldn't allocate %i bytes for triangle refs\n", geoGlob.triCount * 4);

	count = 0;
	for (i = 0; i < geoGlob.triCount; i++)
	{
		GeoTriangle_t *tri = &geoGlob.tris[i];

		if (tri->modelIndex)
			continue;
		if (!SurfaceCastsShadow(tri->mskMtl))
			continue;
		triList[count++] = tri;
	}

	geoGlob.triMin = new float[count];
	geoGlob.triMax = new float[count];
	geoGlob.triFlat = new float[count];
	if (!geoGlob.triMin || !geoGlob.triMax || !geoGlob.triFlat)
		Error("Couldn't allocate %i bytes for triangle bounds\n", count * 12);

	Geo_BuildBspTree_r(0, triList, count);

	delete[] geoGlob.triFlat;
	delete[] geoGlob.triMax;
	delete[] geoGlob.triMin;
	delete[] triList;
}

static void Geo_ConvertBspNode(const BspNode_t *dnode, GeoBspNode_t *bspNode)
{
#line 1010
	radAssert(dnode, s_conv1);
	radAssert(bspNode, s_conv0);

	VectorCopy(dplanes[dnode->planeNum].normal, bspNode->plane.normal);
	bspNode->plane.dist = dplanes[dnode->planeNum].dist;
	bspNode->children[0] = dnode->children[0];
	bspNode->children[1] = dnode->children[1];
}

void Geo_CopyBspNodes()
{
	int i;

#line 1024
	radAssert(geoGlob.bspNodes, s_copy0);

	geoGlob.bspNodeCount = numnodes;
	for (i = 0; i < geoGlob.bspNodeCount; i++)
		Geo_ConvertBspNode(&dnodes[i], &geoGlob.bspNodes[i]);
}

// retail asserts of the sample walker, address order (0x566ea0d..0x566ea12)

// float to int the way retail does it: add the same near-half bias, fistp rounds
void Lighting_SubSample(int lmapIndex, float sScaledByMax, float tScaledByMax, LmapSubSample_t *subSample);
void Lock(const void *key);
void Unlock(const void *key);
void ClearBounds2D(vec2_t mins, vec2_t maxs);

static void Geo_ForEachTriangleSample(const GeoTriangle_t *tri, int subdivisionCount, Poly2dGridCallback_t func, void *userData)
{
	poly2dBuf_t scratch[4];
	vec3_t xyz[48];
	vec2_t mins, maxs;
	float step, invStep;
	int sBase, tBase, tCount, sCount;
	int i;

	ClearBounds2D(mins, maxs);

	for (i = 0; i < 3; i++)
	{
		const float *lmapSt = geoVertices[tri->indices[i]].lmapSt;

		scratch[0][i][0] = lmapSt[0] * 512.0f;
		scratch[0][i][1] = lmapSt[1] * 512.0f;
		AddPointToBounds2D(scratch[0][i], mins, maxs);
		VectorCopy(geoGlob.worldSpaceXyz[tri->indices[i]], xyz[i]);
	}

#line 0x41e
	RAD_ASSERT(mins[0] >= 0 && maxs[0] <= 512.0f && mins[0] <= maxs[0], s_walk5, va("%s\n\t%s", "mins[0] >= 0 && maxs[0] <= LMAP_WIDTH_MIN && mins[0] <= maxs[0]", va("%g %g", mins[0], maxs[0])));
	RAD_ASSERT(mins[1] >= 0 && maxs[1] <= 512.0f && mins[1] <= maxs[1], s_walk4, va("%s\n\t%s", "mins[1] >= 0 && maxs[1] <= LMAP_HEIGHT_MIN && mins[1] <= maxs[1]", va("%g %g", mins[1], maxs[1])));

	subdivisionCount = subdivisionCount * 2;
	step = (float)subdivisionCount;

	sBase = I_ffloor(step * mins[0]);
	tBase = I_ffloor(step * mins[1]);
	sCount = I_fceil(step * maxs[0]) - sBase + 1;
	tCount = I_fceil(step * maxs[1]) - tBase + 1;

#line 0x427
	radAssertMsg((sBase >= 0 && sBase < ((512 > 1024) ? 512 : 1024) * subdivisionCount), s_walk3, "(sBase) = %i", sBase);
	radAssertMsg((tBase >= 0 && tBase < ((512 > 1024) ? 512 : 1024) * subdivisionCount), s_walk2, "(tBase) = %i", tBase);
	RAD_ASSERT(sBase + sCount >= 0 && sBase + sCount <= 1024 * subdivisionCount, s_walk1, va("%s\n\t%s", "sBase + sCount >= 0 && sBase + sCount <= LMAP_WIDTH_MAX * subdivisionCount", va("%i %i", sBase, sCount)));
	RAD_ASSERT(tBase + sCount >= 0 && tBase + sCount <= 1024 * subdivisionCount, s_walk0, va("%s\n\t%s", "tBase + sCount >= 0 && tBase + sCount <= LMAP_HEIGHT_MAX * subdivisionCount", va("%i %i", tBase, tCount)));

	invStep = 1.0f / step;
	Poly2dSubdivideGrid(scratch, 3, sCount, tCount, sBase * invStep, tBase * invStep, invStep, invStep, func, userData);
}

static void Geo_AddSampleArea(float area, const float *center, const float (*coords)[2], int vertCount, void *userData)
{
	const GeoTriangle_t *tri = (const GeoTriangle_t *)userData;
	LmapSubSample_t subSample;

	Lighting_SubSample(tri->lightmapIndex, center[0] * 2.0f, center[1] * 2.0f, &subSample);
	Lock(subSample.sample);
	subSample.sample->areaX2 += area;
	subSample.sample->subWeight[subSample.fracT * 2 + subSample.fracS] += area;
	Unlock(subSample.sample);
}

// retail: thread, lightmap, then four planes (xyz, tangent, binormal, normal) of base/ds/dt
struct TransportPlane_t
{
	float base[3];
	float ds[3];
	float dt[3];
};

struct TransportTri_t
{
	int thread;
	int lmapIndex;
	TransportPlane_t xyz, tangent, binormal, normal;
};

// retail asserts of the transport callback, address order (0x566ea13..0x566ea1d)

#undef IS_NAN
#define IS_NAN(x) (((*(int *)&(x)) & (255 << 23)) == (255 << 23))
// as RAD_ASSERT with 1 for the fourth handler argument
#define RAD_ASSERT1(cond, flag, msg) \
	{ \
		if (!(cond) && !(flag)) \
		{ \
			switch (MyAssertHandler(msg, __FILE__, __LINE__, 1, 1)) \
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
#define radAssertNaN3(v, flag) radAssert(!IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]), flag)

static void Geo_OrthonormalizeBasis(vec3_t *basis)
{
	float project;

	Vec3Normalize(basis[0]);

	project = DotProduct(basis[1], basis[0]);
	VectorMA(basis[1], -project, basis[0], basis[1]);
	Vec3Normalize(basis[1]);

	project = DotProduct(basis[2], basis[0]);
	VectorMA(basis[2], -project, basis[0], basis[2]);

	project = DotProduct(basis[2], basis[1]);
	VectorMA(basis[2], -project, basis[1], basis[2]);
	Vec3Normalize(basis[2]);
}

static void Geo_EvalPlane(const TransportPlane_t *plane, const float *coord, float *out)
{
	VectorMA(plane->base, coord[0], plane->ds, out);
	VectorMA(out, coord[1], plane->dt, out);
}

void TraceSubSample(int thread, const float *pos, const float (*axis)[3], float areaFactor, float subAreaFactor, LmapSubSample_t *subSample);

static float Geo_AreaScale(float area, float limit)
{
	if (limit > area)
		return area / limit;
	if (limit == 0.0f)
		return 0.0f;
	return 1.0f;
}

static void Geo_AddTransport(float areaX2, const float *centroid, const float (*coords)[2], int vertCount, void *userData)
{
	const TransportTri_t *transport = (const TransportTri_t *)userData;
	vec3_t pos;
	LmapSubSample_t subSample;
	vec3_t basis[3];
	float areaScale, subAreaScale;

#line 0x46d
	radAssertMsg((areaX2 > 0), s_tr10, "(areaX2) = %g", areaX2);
#line 0x46e
	radAssert(userData, s_tr9);
#line 0x470
	radAssert(!IS_NAN(centroid[0]), s_tr8);
#line 0x471
	radAssert(!IS_NAN(centroid[1]), s_tr7);

	Lighting_SubSample(transport->lmapIndex, centroid[0] * 2.0f, centroid[1] * 2.0f, &subSample);

	subAreaScale = Geo_AreaScale(areaX2, subSample.sample->subWeight[subSample.fracS + subSample.fracT * 2]);
	if (subAreaScale == 0.0f)
		return;
	areaScale = Geo_AreaScale(areaX2, subSample.sample->areaX2);

#line 0x47a
	RAD_ASSERT1(areaScale >= 0 && areaScale <= subAreaScale, s_tr6, va("%s\n\t%s", "areaScale >= 0 && areaScale <= subAreaScale", va("%g %g", areaScale, subAreaScale)));

	Geo_EvalPlane(&transport->xyz, centroid, pos);
	Geo_EvalPlane(&transport->tangent, centroid, basis[0]);
	Geo_EvalPlane(&transport->binormal, centroid, basis[1]);
	Geo_EvalPlane(&transport->normal, centroid, basis[2]);

#line 0x481
	radAssertNaN3(basis[0], s_tr5);
#line 0x482
	radAssertNaN3(basis[1], s_tr4);
#line 0x483
	radAssertNaN3(basis[2], s_tr3);

	Geo_OrthonormalizeBasis(basis);

#line 0x487
	radAssertNaN3(basis[0], s_tr2);
#line 0x488
	radAssertNaN3(basis[1], s_tr1);
#line 0x489
	radAssertNaN3(basis[2], s_tr0);

	TraceSubSample(transport->thread, pos, basis, areaScale, subAreaScale, &subSample);
}

static void Geo_CalcTriangleSampleAreas(int triIndex, int threadIndex)
{
	GeoTriangle_t *tri = &geoGlob.tris[triIndex];

	if (tri->lightmapIndex != GEO_LIGHTMAP_NONE)
		Geo_ForEachTriangleSample(tri, 1, Geo_AddSampleArea, tri);
}

static bool Geo_BuildTriangleTransport(GeoTriangle_t *tri, TransportTri_t *transport)
{
	linmap_t mapping;
	const float *xyz[3];
	vec3_t lmap[3];
	vec3_t tangent[3];
	vec3_t binormal[3];
	vec3_t normal[3];
	vec3_t base;
	vec4_t solved;
	int i;

	base[0] = 0.0f;
	base[1] = 0.0f;
	base[2] = 1.0f;

	for (i = 0; i < 3; i++)
	{
		lmap[i][0] = geoVertices[tri->indices[i]].lmapSt[0] * 512.0f;
		xyz[i] = geoGlob.worldSpaceXyz[tri->indices[i]];
		lmap[i][1] = geoVertices[tri->indices[i]].lmapSt[1] * 512.0f;
		lmap[i][2] = 0.0f;
		OrientationDirToWorldDir(&geoGlob.modelOrientation[(unsigned short)tri->modelIndex], geoVertices[tri->indices[i]].tangent, tangent[i]);
		OrientationDirToWorldDir(&geoGlob.modelOrientation[(unsigned short)tri->modelIndex], geoVertices[tri->indices[i]].binormal, binormal[i]);
		OrientationDirToWorldDir(&geoGlob.modelOrientation[(unsigned short)tri->modelIndex], geoVertices[tri->indices[i]].normal, normal[i]);
	}

	if (!LinearMapping_Setup(base, lmap[0], lmap[1], lmap[2], &mapping))
		return false;

	for (i = 0; i < 3; i++)
	{
		LinearMapping_Solve(&mapping, xyz[0][i], xyz[1][i], xyz[2][i], solved);
		transport->xyz.base[i] = solved[3];
		transport->xyz.ds[i] = solved[0];
		transport->xyz.dt[i] = solved[1];
		LinearMapping_Solve(&mapping, tangent[0][i], tangent[1][i], tangent[2][i], solved);
		transport->tangent.base[i] = solved[3];
		transport->tangent.ds[i] = solved[0];
		transport->tangent.dt[i] = solved[1];
		LinearMapping_Solve(&mapping, binormal[0][i], binormal[1][i], binormal[2][i], solved);
		transport->binormal.base[i] = solved[3];
		transport->binormal.ds[i] = solved[0];
		transport->binormal.dt[i] = solved[1];
		LinearMapping_Solve(&mapping, normal[0][i], normal[1][i], normal[2][i], solved);
		transport->normal.base[i] = solved[3];
		transport->normal.ds[i] = solved[0];
		transport->normal.dt[i] = solved[1];
	}

	return true;
}

static void Geo_ForEachTransportSample(int triIndex, int threadIndex, int subdivisionCount, Poly2dGridCallback_t func)
{
	GeoTriangle_t *tri = &geoGlob.tris[triIndex];
	TransportTri_t transport;

	if (tri->lightmapIndex != GEO_LIGHTMAP_NONE && !FUN_004094d0(tri) && Geo_BuildTriangleTransport(tri, &transport))
	{
		transport.thread = threadIndex;
		transport.lmapIndex = tri->lightmapIndex;
		Geo_ForEachTriangleSample(tri, subdivisionCount, func, &transport);
	}
}

void FUN_0040bf80(int triIndex, int threadIndex)
{
	Geo_ForEachTransportSample(triIndex, threadIndex, options.supersampleCount, (Poly2dGridCallback_t)Geo_AddTransport);
}

void RunThreadsOn(int workCount, void (*func)(int, int), int threads);

void FUN_0040bfa0(int threads)
{
	RunThreadsOn(geoGlob.triCount, Geo_CalcTriangleSampleAreas, threads);
}

void FUN_0040bfc0(int threads)
{
	RunThreadsOn(geoGlob.triCount, FUN_0040bf80, threads);
}


static void Geo_SampleTriangle(int triIndex, int threadIndex)
{
	GeoTriangle_t *tri = &geoGlob.tris[triIndex];

	if (tri->lightmapIndex != GEO_LIGHTMAP_NONE)
		Geo_ForEachTriangleSample(tri, geoGlob.sampleSubdivision, geoGlob.sampleFunc, &tri->lightmapIndex);
}

void FUN_0040c020(Poly2dGridCallback_t func, int subdivisionCount, int threads)
{
	geoGlob.sampleFunc = func;
	geoGlob.sampleSubdivision = subdivisionCount;
	RunThreadsOn(geoGlob.triCount, Geo_SampleTriangle, threads);
}

// retail assert byte after the transport flags (0x566ea1e)

extern "C" __declspec(dllimport) unsigned long __stdcall timeGetTime(void);
void Print(const char *fmt, ...);
void ModelCollision_BuildCellTree(const float *mins, const float *maxs);

void Geo_BuildCollisionData()
{
	int startTime;
	vec3_t mins;
	vec3_t maxs;

	Print("building collision data...\n");
	startTime = timeGetTime();

	geoGlob.triRefMax = geoGlob.triCount * 32;
	geoGlob.triRefs = (GeoTriangle_t **)operator new(geoGlob.triRefMax * 4);
	if (!geoGlob.triRefs)
		Error("Couldn't allocate %i bytes for triangle refs\n", geoGlob.triRefMax * 4);

	// fatal form (type 1), unlike radAssertMsg
	if (!((((32 * 1024) * 8) >= numnodes)) && !s_coll0)
	{
#line 1310
		switch (MyAssertHandler(va("%s\n\t(numnodes) = %i", "(((32 * 1024) * 8) >= numnodes)", numnodes), __FILE__, __LINE__, 1, 1))
		{
		case 0:
			DebugBreak();
			break;
		case 2:
			s_coll0 = 1;
			break;
		}
	}

	geoGlob.bspNodes = (GeoBspNode_t *)malloc(0x600000);
	if (!geoGlob.bspNodes)
		Error("Couldn't allocate %i bytes for internal bsp nodes\n", 0x600000);

	geoGlob.bspLeaves = (GeoBspLeaf_t *)malloc(0x200008);
	if (!geoGlob.bspLeaves)
		Error("Couldn't allocate %i bytes for internal bsp leafs\n", 0x200008);

	Geo_CopyBspNodes();
	Geo_BuildBspTree();

	Print("building collision took %.1f seconds\n", ((int)timeGetTime() - startTime) * 0.001f);

	geoGlob.bspNodes = (GeoBspNode_t *)realloc(geoGlob.bspNodes, geoGlob.bspNodeCount * sizeof(GeoBspNode_t));
	geoGlob.bspLeaves = (GeoBspLeaf_t *)realloc(geoGlob.bspLeaves, geoGlob.bspLeafCount * sizeof(GeoBspLeaf_t));

	mins[0] = (float)dnodes[0].mins[0];
	mins[1] = (float)dnodes[0].mins[1];
	mins[2] = (float)dnodes[0].mins[2];
	maxs[0] = (float)dnodes[0].maxs[0];
	maxs[1] = (float)dnodes[0].maxs[1];
	maxs[2] = (float)dnodes[0].maxs[2];

	ModelCollision_BuildCellTree(mins, maxs);
}

extern "C" void Com_Error(errorParm_t code, const char *fmt, ...);
extern "C" void Com_Printf(const char *fmt, ...);

// renderer hooks for the gfx_d3d image loader (gfx_d3d/r_rad_local.h)
struct GfxImageFileHeader
{
	char tag[3];
	unsigned char version;
};

unsigned char Image_ValidateHeader(const GfxImageFileHeader *fileHeader, const char *filepath)
{
	if (fileHeader->tag[0] != 'I' || fileHeader->tag[1] != 'W' || fileHeader->tag[2] != 'i')
	{
		Com_Printf("^1ERROR: image '%s' is not a PC IW image\n", filepath);
		return 0;
	}
	if (fileHeader->version != 5)
	{
		Com_Printf("^1ERROR: image '%s' is version %i but should be version %i\n", filepath, fileHeader->version, 5);
		return 0;
	}
	return 1;
}

void R_Error(errorParm_t code, const char *fmt, ...)
{
	char buf[1024];
	va_list argptr;

	va_start(argptr, fmt);
	_vsnprintf(buf, sizeof(buf) - 1, fmt, argptr);
	va_end(argptr);
	buf[sizeof(buf) - 1] = 0;
	Com_Error(code, "%s", buf);
}
