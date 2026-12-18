#include "geometry.h"
#include "cmdline.h"
#include "lighting.h"
#include "pointlights.h"
#include "../common/threads.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

// unreferenced tables kept in retail .rdata 0x441280 (n! with 15!/16! short a zero, then (2n-1)!!); names unknown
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
#define radAssert1(cond, flag) RAD_ASSERT1(cond, flag, #cond)

// result of a ray cast: hit triangle and the hit fraction
struct GeoTraceHit_t
{
	GeoTriangle_t *tri;
	int pad04[2];
	float fraction;
};

extern void FUN_0040a1d0(int thread, const float *start, const float *end, GeoTraceHit_t *hit);
extern bool FUN_0040a260(int thread, const float *start, const float *end);
void qsort(void *base, size_t num, size_t width, int (*cmp)(const void *, const void *));

struct LightGridPoint_t
{
	unsigned short pos[3];
};

// vis cache log record (retail: 0x18 bytes, only the position is read)
struct LightGridVisCacheEntry_t
{
	int pos[3];
	int unused[3];
};

struct StaticModelOrigin_t
{
	float origin[3];
	StaticModelOrigin_t *next;
};

// retail 0x566ea28
struct
{
	int UNNAMED_00; // retail 0x566ea28, unreferenced; use unknown
	int pointCount;
	LightGridPoint_t *points;
	int staticModelCount;
	StaticModelOrigin_t *staticModels;
	float skyColor[3];
	float sampleScale;
	float (*skyDirs)[3];
} lightGridGlob;

// assert flags are function statics (retail .bss order, 0x566ea50...)

void LightGrid_AddStaticModelOrigin(const float *origin)
{
	StaticModelOrigin_t *entry = (StaticModelOrigin_t *)operator new(sizeof(StaticModelOrigin_t));

	if (!entry)
		Error("Out of memory on %i bytes for a static model origin\n", sizeof(StaticModelOrigin_t));
	entry->origin[0] = origin[0];
	entry->origin[1] = origin[1];
	entry->origin[2] = origin[2];
	entry->next = lightGridGlob.staticModels;
	lightGridGlob.staticModels = entry;
	lightGridGlob.staticModelCount++;
}

static void LightGrid_ReadGridFile()
{
	char path[1024];
	FILE *fp;
	int size;
	unsigned count;
	int models;

	static char f51 = 0;
	static char f50 = 0;

#line 98
	radAssertMsg((lightGridGlob.pointCount == 0), f51, "(lightGridGlob.pointCount) = %i", lightGridGlob.pointCount);
	radAssert(lightGridGlob.points == NULL, f50);

	Com_StripExtension(options.mapName, path);
	strcat(path, ".grid");
	fp = fopen(path, "rb");
	if (!fp)
	{
		Print("Light grid sample point file '%s' not found, trying legacy .vclog.\n", path);
		return;
	}
	fseek(fp, 0, SEEK_END);
	size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (size && (unsigned)size % 6 == 0)
	{
		count = (unsigned)size / 6;
		lightGridGlob.pointCount = count;
		Print("Using %i grid points from grid logfile '%s'.\n", count, path);
		models = lightGridGlob.staticModelCount;
		lightGridGlob.points = (LightGridPoint_t *)operator new((models * 8 + lightGridGlob.pointCount) * 6);
		if (!lightGridGlob.points)
		{
			fclose(fp);
			Error("couldn't allocate %.2f MB for the light grid", size * 9.5367431640625e-07f);
		}
		if (fread(lightGridGlob.points, 6, lightGridGlob.pointCount, fp) != (size_t)lightGridGlob.pointCount)
		{
			fclose(fp);
			Error("Error while reading %s", path);
		}
		fclose(fp);
	}
	else
	{
		Print("Ignoring grid logfile '%s': size %i is not a multiple of %i.\n", path, size, 6);
		fclose(fp);
	}
}

static void LightGrid_ReadVisCacheLog()
{
	char path[1024];
	FILE *fp;
	int size;
	int count;
	int i;
	LightGridVisCacheEntry_t entry;

	static char f53 = 0;
	static char f52 = 0;

#line 144
	radAssertMsg((lightGridGlob.pointCount == 0), f53, "(lightGridGlob.pointCount) = %i", lightGridGlob.pointCount);
	radAssert(lightGridGlob.points == NULL, f52);

	Com_StripExtension(options.mapName, path);
	strcat(path, ".vclog");
	fp = fopen(path, "rb");
	if (!fp)
	{
		Print("Vis cache logfile '%s' not found; using static model origins only.\n", path);
		return;
	}
	fseek(fp, 0, SEEK_END);
	size = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	if (size && (unsigned)size % 0x18 == 0)
	{
		count = (unsigned)size / 0x18;
		lightGridGlob.points = (LightGridPoint_t *)operator new((lightGridGlob.staticModelCount * 8 + count) * 6);
		if (!lightGridGlob.points)
		{
			fclose(fp);
			Error("couldn't allocate %.2f MB for the light grid", size * 9.5367431640625e-07f);
		}
		Print("Using %i grid points from vis cache logfile '%s'.\n", count, path);
		for (i = 0; i < count; i++)
		{
			if (fread(&entry, 0x18, 1, fp) != 1)
			{
				fclose(fp);
				Error("Error while reading %s", path);
			}
			lightGridGlob.points[i].pos[0] = entry.pos[0];
			lightGridGlob.points[i].pos[1] = entry.pos[1];
			lightGridGlob.points[i].pos[2] = entry.pos[2];
		}
		fclose(fp);
		lightGridGlob.pointCount = count;
	}
	else
	{
		Print("Ignoring vis cache logfile '%s': size %i is not a multiple of %i.\n", path, size, 0x18);
		fclose(fp);
	}
}

static int LightGrid_ComparePoints(const void *a, const void *b)
{
	const LightGridPoint_t *pa = (const LightGridPoint_t *)a;
	const LightGridPoint_t *pb = (const LightGridPoint_t *)b;
	int diff = pa->pos[0] - pb->pos[0];

	if (diff)
		return diff;
	diff = pa->pos[1] - pb->pos[1];
	if (diff)
		return diff;
	return pa->pos[2] - pb->pos[2];
}

#define LG_ADD_POINT(x, y, z) \
	lightGridGlob.points[lightGridGlob.pointCount].pos[0] = (x); \
	lightGridGlob.points[lightGridGlob.pointCount].pos[1] = (y); \
	lightGridGlob.points[lightGridGlob.pointCount].pos[2] = (z); \
	lightGridGlob.pointCount++;

static void LightGrid_AddStaticModelPoints()
{
	StaticModelOrigin_t *entry;
	int ix;
	int iy;
	int iz;

	while (lightGridGlob.staticModels)
	{
		entry = lightGridGlob.staticModels;
		lightGridGlob.staticModels = entry->next;
		ix = I_ffloor((entry->origin[0] - -131072.0f) * 0.03125f);
		iy = I_ffloor((entry->origin[1] - -131072.0f) * 0.03125f);
		iz = I_ffloor((entry->origin[2] - -131072.0f) * 0.015625f);
		LG_ADD_POINT(ix, iy, iz)
		LG_ADD_POINT(ix + 1, iy, iz)
		LG_ADD_POINT(ix, iy + 1, iz)
		LG_ADD_POINT(ix + 1, iy + 1, iz)
		LG_ADD_POINT(ix, iy, iz + 1)
		LG_ADD_POINT(ix + 1, iy, iz + 1)
		LG_ADD_POINT(ix, iy + 1, iz + 1)
		LG_ADD_POINT(ix + 1, iy + 1, iz + 1)
		operator delete(entry);
	}
}

// a straight-down ray from origin hits nothing, or sky, or a flagged surface
static char LightGrid_RayDownHitsSky(const float *origin)
{
	float end[3];
	GeoTraceHit_t hit;
	const MskMaterial_t *mtl;

	end[0] = origin[0];
	end[1] = origin[1];
	end[2] = origin[2] - 262144.0f;
	FUN_0040a1d0(0, origin, end, &hit);
	if (!hit.tri)
		return true;
	mtl = hit.tri->mskMtl;
	if (mtl->flags & 4)
		return true;
	if (*(int *)mtl->pad44 == 1 && (mtl->flags & 0x80))
		return true;
	return false;
}

static char LightGrid_PointIsBuried(const LightGridPoint_t *point)
{
	float origin[3];
	float above[3];

	origin[0] = (float)((point->pos[0] - 0x1000) << 5);
	origin[1] = (float)((point->pos[1] - 0x1000) << 5);
	origin[2] = (float)((point->pos[2] - 0x800) << 6);
	above[0] = origin[0];
	above[1] = origin[1];
	above[2] = origin[2] + 64.0f;
	if (FUN_0040a260(0, above, origin))
		return false;
	return LightGrid_RayDownHitsSky(origin) != 0;
}

// sort, drop buried points from the tail and duplicates or buried points from the rest
static void LightGrid_SortPoints()
{
	int i;
	int diff;
	LightGridPoint_t *p;

	static char f54 = 0;

#line 299
	radAssertMsg((lightGridGlob.pointCount > 0), f54, "(lightGridGlob.pointCount) = %i", lightGridGlob.pointCount);

	qsort(lightGridGlob.points, lightGridGlob.pointCount, 6, LightGrid_ComparePoints);
	while (LightGrid_PointIsBuried(&lightGridGlob.points[lightGridGlob.pointCount - 1]))
	{
		if (--lightGridGlob.pointCount == 0)
			return;
	}
	for (i = lightGridGlob.pointCount - 1; i; i--)
	{
		p = &lightGridGlob.points[i + 1];
		diff = p[-1].pos[0] - p->pos[0];
		p = &lightGridGlob.points[i];
		if (!diff)
		{
			diff = p->pos[1] - p[1].pos[1];
			if (!diff)
				diff = p->pos[2] - p[1].pos[2];
		}
		if (!diff || LightGrid_PointIsBuried(p))
			lightGridGlob.points[i] = lightGridGlob.points[--lightGridGlob.pointCount];
	}
}

void LightGrid_LoadPoints()
{
	static char f55 = 0;

#line 322
	radAssert1(lightGridGlob.pointCount == 0, f55);

	LightGrid_ReadGridFile();
	if (!lightGridGlob.pointCount)
	{
		LightGrid_ReadVisCacheLog();
		if (!lightGridGlob.pointCount)
		{
			if (!lightGridGlob.staticModelCount)
				return;
			lightGridGlob.points = (LightGridPoint_t *)operator new(lightGridGlob.staticModelCount * 0x30);
		}
	}
	LightGrid_AddStaticModelPoints();
	LightGrid_SortPoints();
}

// packed grid point (retail 8 bytes): pos >> 2 in 11-bit fields, low pos bits, trace flags
struct LightGridEntry_t
{
	unsigned int packedPos;
	unsigned char lowBits;
	unsigned char cornerMask;
	unsigned short colorIndex;
};

void PointOnSphereFromUniformDeviates(float u, float v, float *point);
void SpiralPointsOnSphere(int count, float *points, int stride);

// retail fills the bspfile.c grid entry lump directly (same 8-byte entries)
extern "C" LightGridEntry_t lightGridPoints[];
extern "C" int lightGridPointCount;

static void LightGrid_ComputeCornerMask(int threadIndex, const float *origin, LightGridEntry_t *entry)
{
	int corner;
	float dx;
	float dy;
	float dz;
	GeoTraceHit_t hit;
	float hitPos[3];
	float end[3];
	float start[3];

	entry->cornerMask = 0;
	for (corner = 0; corner < 8; corner++)
	{
		dx = (corner & 1) ? -0.40824828f : 0.40824828f;
		dy = (corner & 2) ? -0.40824828f : 0.40824828f;
		dz = (corner & 4) ? -0.81649655f : 0.81649655f;
		end[0] = dx * 0.125f + origin[0];
		end[1] = dy * 0.125f + origin[1];
		end[2] = 0.125f * dz + origin[2];
		start[0] = dx * 78.133667f + origin[0];
		start[1] = dy * 78.133667f + origin[1];
		start[2] = dz * 78.133667f + origin[2];
		FUN_0040a1d0(threadIndex, start, end, &hit);
		if (hit.tri && !(hit.tri->mskMtl->flags & 4))
		{
			hitPos[0] = (end[0] - start[0]) * hit.fraction + start[0];
			hitPos[1] = (end[1] - start[1]) * hit.fraction + start[1];
			hitPos[2] = (end[2] - start[2]) * hit.fraction + start[2] - 0.1f;
			if (!LightGrid_RayDownHitsSky(hitPos))
				entry->cornerMask |= 1 << corner;
		}
	}

	start[0] = options.sunDir[0] * 0.125f + origin[0];
	start[1] = options.sunDir[1] * 0.125f + origin[1];
	start[2] = options.sunDir[2] * 0.125f + origin[2];
	end[0] = options.sunDir[0] * 262144.0f + origin[0];
	end[1] = options.sunDir[1] * 262144.0f + origin[1];
	end[2] = options.sunDir[2] * 262144.0f + origin[2];
	FUN_0040a1d0(threadIndex, start, end, &hit);
	if (!hit.tri || (hit.tri->mskMtl->flags & 4))
		entry->lowBits |= 1;
}

static LightGridEntry_t *LightGrid_AddEntry(int threadIndex, const LightGridPoint_t *point)
{
	float origin[3];
	int index;
	unsigned short x;
	unsigned short y;
	unsigned short z;

	origin[0] = (float)((point->pos[0] - 4096) * 32);
	origin[1] = (float)((point->pos[1] - 4096) * 32);
	origin[2] = (float)((point->pos[2] - 2048) * 64);
	Lock(lightGridPoints);
	index = lightGridPointCount++;
	Unlock(lightGridPoints);
	z = point->pos[2];
	y = point->pos[1];
	x = point->pos[0];
	lightGridPoints[index].packedPos = (x >> 2 << 21) | (y >> 2 << 10) | (z >> 2);
	lightGridPoints[index].lowBits = (((x & 3) << 2 | (y & 3)) << 2 | (z & 3)) << 2;
	LightGrid_ComputeCornerMask(threadIndex, origin, &lightGridPoints[index]);
	return &lightGridPoints[index];
}

struct LightGridColors_t
{
	float color[8][3];
};

static const float lightGridBasis[8][3] =
{
	{ 0.0f, 0.0f, -1.0f },
	{ 0.94280905f, 0.0f, 0.33333334f },
	{ -0.47140452f, 0.81649655f, 0.33333334f },
	{ 0.47140452f, 0.81649655f, 0.33333334f },
	{ -0.47140452f, -0.81649655f, -0.33333334f },
	{ 0.47140452f, -0.81649655f, -0.33333334f },
	{ -0.94280905f, 0.0f, -0.33333334f },
	{ 0.0f, 0.0f, 1.0f }
};

static void LightGrid_AddDirectionalColor(const float *color, const float *dir, LightGridColors_t *colors)
{
	int i;
	float dot;

	for (i = 0; i < 8; i++)
	{
		dot = DotProduct(lightGridBasis[i], dir);
		if (dot > 0.0f)
		{
			colors->color[i][0] += dot * color[0];
			colors->color[i][1] += dot * color[1];
			colors->color[i][2] += dot * color[2];
		}
	}
}

static void LightGrid_AddAmbientColor(const float *color, LightGridColors_t *colors)
{
	int i;

	for (i = 0; i < 8; i++)
		VectorAdd(colors->color[i], color, colors->color[i]);
}

// compile.cpp's sky hit (compile.h clashes with lighting.h here)
struct TransportHit_t
{
	LmapDef_t *sample;
	float weight;
};

int TraceTransport(int thread, const float *start, const float *dir, float dist, TransportHit_t *hit, float *normalOut);

static void LightGrid_ComputeColors(int pointIndex, int threadIndex, LightGridColors_t *colors)
{
	TransportHit_t hits[4];
	float dir[3];
	float origin[3];
	float color[3];
	int skyIndex;
	int hitCount;
	int hitIndex;
	int lightCount;
	int lightIndex;
	int result;
	float scale;
	const LightGridPoint_t *point;

	point = &lightGridGlob.points[pointIndex];
	origin[0] = (float)((point->pos[0] - 4096) * 32);
	origin[1] = (float)((point->pos[1] - 4096) * 32);
	origin[2] = (float)((point->pos[2] - 2048) * 64);
	memset(colors, 0, sizeof(*colors));
	for (skyIndex = 0; skyIndex < options.skyTraceCount; skyIndex++)
	{
		const float *skyDir = lightGridGlob.skyDirs[skyIndex];
		hitCount = TraceTransport(threadIndex, origin, skyDir, 262144.0f, hits, NULL);
		if (!hitCount)
			continue;
		if (hitCount == -1)
		{
			LightGrid_AddDirectionalColor(lightGridGlob.skyColor, lightGridGlob.skyDirs[skyIndex], colors);
			continue;
		}
		for (hitIndex = 0; hitIndex < hitCount; hitIndex++)
		{
			Lighting_SampleColor(hits[hitIndex].sample, color);
			scale = lightGridGlob.sampleScale * hits[hitIndex].weight;
			color[0] *= scale;
			color[1] *= scale;
			color[2] *= scale;
			LightGrid_AddDirectionalColor(color, lightGridGlob.skyDirs[skyIndex], colors);
		}
	}

	lightCount = PointLight_Count();
	for (lightIndex = 0; lightIndex < lightCount; lightIndex++)
	{
		result = PointLight_Sample(threadIndex, lightIndex, origin, NULL, dir, color, NULL);
		if (result == 1)
			LightGrid_AddDirectionalColor(color, dir, colors);
		else if (result == 2)
			LightGrid_AddAmbientColor(color, colors);
	}
}

// one grid color: 8 basis samples, stored per channel (retail 24 bytes)
struct BspLightGridColor_t
{
	unsigned char rgb[3][8];
};

// retail packs straight into the bspfile.c lump arrays
extern "C" BspLightGridColor_t lightGridColors[];
extern "C" int lightGridColorCount;

static void LightGrid_TransposeColor(const unsigned char (*bytes)[3], BspLightGridColor_t *color)
{
	int c;
	int i;

	for (c = 0; c < 3; c++)
	{
		for (i = 0; i < 8; i++)
			color->rgb[c][i] = bytes[i][c];
	}
}

static bool LightGrid_ColorsAreClose(const BspLightGridColor_t *b, const BspLightGridColor_t *a, int *outTotal, int maxDiff, int maxTotal, int *outMax)
{
	int c;
	int i;
	int diff;

	*outMax = 0;
	*outTotal = 0;
	for (c = 0; c < 3; c++)
	{
		for (i = 0; i < 8; i++)
		{
			diff = abs(b->rgb[c][i] - a->rgb[c][i]);
			*outTotal += diff;
			if (*outTotal > maxTotal)
				return false;
			if (*outMax < diff)
			{
				*outMax = diff;
				if (diff > maxDiff)
					return false;
			}
		}
	}
	return true;
}

static unsigned short LightGrid_FindOrAddColor(const BspLightGridColor_t *color)
{
	int best;
	int bestMax;
	int bestTotal;
	unsigned short index;
	int total;
	int max;

	Lock(lightGridColors);
	best = -1;
	bestMax = 8;
	bestTotal = 0x60;
	for (index = 0; index < lightGridColorCount; index++)
	{
		if (LightGrid_ColorsAreClose(color, &lightGridColors[index], &total, bestMax, bestTotal, &max))
		{
			if (!total)
			{
				Unlock(lightGridColors);
				return index;
			}
			best = index;
			bestMax = max;
			bestTotal = total;
		}
	}
	if (best < 0)
	{
		if (lightGridColorCount == 0xffff)
			Error("MAX_MAP_LIGHTGRID_COLORS (%i) exceeded", 0xffff);
		best = lightGridColorCount++;
		lightGridColors[best] = *color;
	}
	Unlock(lightGridColors);
	return best;
}

static unsigned short LightGrid_PackColors(const LightGridColors_t *colors)
{
	float contrast[8][3];
	BspLightGridColor_t packed;
	unsigned char bytes[8][3];
	int i;
	int c;

	Lighting_ApplyContrast(8, -1, colors->color, contrast);
	for (i = 0; i < 8; i++)
	{
		for (c = 0; c < 3; c++)
			bytes[i][c] = Lighting_ColorToGammaByte(contrast[i][c]);
	}
	LightGrid_TransposeColor(bytes, &packed);
	return LightGrid_FindOrAddColor(&packed);
}

static void LightGrid_ProcessPoint(int pointIndex, int threadIndex)
{
	LightGridEntry_t *entry;
	LightGridColors_t colors;

	entry = LightGrid_AddEntry(threadIndex, &lightGridGlob.points[pointIndex]);
	if (!entry)
		return;
	memset(&colors, 0, sizeof(colors));
	LightGrid_ComputeColors(pointIndex, threadIndex, &colors);
	entry->colorIndex = LightGrid_PackColors(&colors);
}

static int LightGrid_CompareEntries(const void *a, const void *b)
{
	int diff;

	diff = ((const LightGridEntry_t *)a)->packedPos - ((const LightGridEntry_t *)b)->packedPos;
	if (!diff)
		diff = ((const LightGridEntry_t *)a)->lowBits - ((const LightGridEntry_t *)b)->lowBits;
	return diff;
}

static void LightGrid_ChooseTraceDirections()
{
	int i;
	float u;
	float v;

	lightGridGlob.skyDirs = (float (*)[3])operator new(options.skyTraceCount * sizeof(float[3]));
	if (!lightGridGlob.skyDirs)
		Error("Couldn't allocate %i bytes for grid trace directions", options.skyTraceCount * sizeof(float[3]));
	for (i = 0; i < options.skyTraceCount; i++)
	{
		u = rand() * (1.0f / 32768.0f);
		v = rand() * (1.0f / 32768.0f);
		PointOnSphereFromUniformDeviates(u, v, lightGridGlob.skyDirs[i]);
	}
	SpiralPointsOnSphere(options.skyTraceCount, lightGridGlob.skyDirs[0], sizeof(float[3]));
}

void LightGrid_Compute(int threads)
{
	float count;

	lightGridColorCount = 0;
	lightGridPointCount = 0;
	LightGrid_LoadPoints();
	if (!lightGridGlob.pointCount)
		return;
	LightGrid_ChooseTraceDirections();
	count = (float)options.skyTraceCount;
	VectorScale(options.sunDiffuse, 2.0f / count, lightGridGlob.skyColor);
	lightGridGlob.sampleScale = options.bounceFraction * 2.0f / options.skyTraceCount;
	RunThreadsOn(lightGridGlob.pointCount, LightGrid_ProcessPoint, threads);
	qsort(lightGridPoints, lightGridPointCount, sizeof(LightGridEntry_t), LightGrid_CompareEntries);
}
