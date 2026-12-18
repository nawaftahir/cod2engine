#include "compile.h"
#include "geometry.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#undef IS_NAN
#define IS_NAN(x) (((*(int *)&(x)) & (255 << 23)) == (255 << 23))
#define radAssertNaN3(v, flag) radAssert(!IS_NAN((v)[0]) && !IS_NAN((v)[1]) && !IS_NAN((v)[2]), flag)
#define radAssertMsg(cond, flag, fmt, a1) RAD_ASSERT(cond, flag, va("%s\n\t" fmt, #cond, a1))
// as RAD_ASSERT with 1 for the fourth handler argument
#define radAssert1(cond, flag) \
	{ \
		if (!(cond) && !(flag)) \
		{ \
			switch (MyAssertHandler(#cond, __FILE__, __LINE__, 1, 1)) \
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

// print.cpp
extern void StartProgress(const char *title);
extern void EndProgress();

// lighting.cpp
extern void Lighting_Sample(int lmapIndex, float sScaledByMin, float tScaledByMin, LmapDef_t **sample);
extern void Lighting_ForEachSample(void (*func)(LmapDef_t *, int), int threads);
extern void Lighting_SampleColor(LmapDef_t *sample, float *out);
extern void Lighting_FindBleeding(int threads);
extern void Lighting_AllocSamples();

extern void FUN_0040bfa0(int threads);
extern void FUN_0040bfc0(int threads);
void Geo_BuildCollisionData();
extern void GroundLight_LightModels();
extern void LightGrid_Compute(int threads);
int PointLight_Count();
int PointLight_Sample(int thread, int lightIndex, const float *pos, const float *normal, float *outDir, float *outColor, float *outWeight);
bool ModelCollision_TraceLine(const float *start, const float *end);
void SpiralPointsOnHemisphere(int count, float *points, int stride);
float Vec2Normalize(float *v);

// ray cast: hit triangle, barycentric u v, hit fraction
struct GeoTraceHit_t
{
	GeoTriangle_t *tri;
	float u;
	float v;
	float fraction;
};

extern void FUN_0040a1d0(int thread, const float *start, const float *end, GeoTraceHit_t *hit);

// one ignore byte per assert, in retail address order (0x4629a0...); zero initializers keep MSVC .bss in definition order
static char f_a0 = 0;
static int compileLightSlots = 0;
static float threadMax[2] = { 0 };
static float radiositySampleScale = 0;
RadiositySample_t *radiositySamples = NULL;
static struct
{
	TransportChunk_t *chunks;
	int used;
} transportPool = { 0 };
static char f_c0 = 0, f_c1 = 0, f_c2 = 0, f_c3 = 0, f_c4 = 0, f_c5 = 0, f_c6 = 0, f_c7 = 0, f_c8 = 0, f_c9 = 0, f_ca = 0, f_cb = 0, f_cc = 0, f_cd = 0, f_ce = 0, f_cf = 0;
static char f_d0 = 0, f_d1 = 0, f_d2 = 0, f_d3 = 0, f_d4 = 0, f_d5 = 0, f_d6 = 0, f_d7 = 0, f_d8 = 0, f_d9 = 0, f_da = 0, f_db = 0, f_dc = 0, f_dd = 0, f_de = 0, f_df = 0, f_e0 = 0;

// com_math.h revision with an asserting ClampFloat
#line 395 "e:\\projects\\cod2src\\src\\universal\\com_math.h"
float ClampFloatA(float x, float min, float max)
{
	radAssert(min < max, f_a0);
	if (x < min)
		return min;
	if (x > max)
		return max;
	return x;
}
#line 70 ".\\compile.cpp"

// unused, stripped by the linker (cod4rad compile.cpp has it, there with double 3.0); its acos call and 2.0f fit retail
void Compile_BasisWeights(const float *dir, float *weights)
{
	float angle;
	float sector;
	float up;
	float tilt;

	angle = (float)atan2(dir[1], dir[0]);
	sector = (float)(angle * 0.47746482491493225 - 0.75);
	if (sector < 0.0f)
		sector = sector + 3.0f;
	else if (3.0f < sector)
		sector = sector - 3.0f;
	if (sector < 1.0f)
	{
		weights[1] = 1.0f - sector;
		weights[2] = sector;
		weights[3] = 0.0f;
	}
	else if (sector < 2.0f)
	{
		weights[1] = 0.0f;
		weights[2] = 2.0f - sector;
		weights[3] = sector - 1.0f;
	}
	else
	{
		weights[1] = sector - 2.0f;
		weights[2] = 0.0f;
		weights[3] = 3.0f - sector;
	}
	tilt = (float)acos(dir[2]);
	up = (float)(1.0 - tilt / 0.9553166031837463);
	if (up < 0.0f)
		up = 0.0f;
	else if (1.0f < up)
		up = 1.0f;
	weights[0] = up;
	weights[1] = (1.0f - up) * weights[1];
	weights[2] = (1.0f - up) * weights[2];
	weights[3] = (1.0f - up) * weights[3];
}

inline void VectorMAA(const float *v, float s, const float *b, float *o)
{
	o[0] = v[0] + s * b[0];
	o[1] = v[1] + s * b[1];
	o[2] = v[2] + s * b[2];
}

// adds color * dot(dir, basis direction) for the four basis directions
static const float radiosityBasis[4][3] =
{
	{ 0.0f, 0.0f, 1.0f },
	{ 0.0f, 0.81649655f, 0.57735026f },
	{ -0.70710677f, -0.40824828f, 0.57735026f },
	{ 0.70710677f, -0.40824828f, 0.57735026f }
};

static void AddToBasis(const float *color, const float *dir, float (*basis)[3])
{
	int i;
	float d;

	for (i = 0; i < 4; i++)
	{
		d = DotProduct(radiosityBasis[i], dir);
		if (d > 0.0f)
		{
			basis[i][0] += d * color[0];
			basis[i][1] += d * color[1];
			basis[i][2] += d * color[2];
		}
	}
}

static void AddAmbientToBasis(const float *color, float (*basis)[3])
{
	basis[0][0] = color[0] + basis[0][0];
	basis[0][1] += color[1];
	basis[0][2] += color[2];
	basis[1][0] += color[0];
	basis[1][1] += color[1];
	basis[1][2] += color[2];
	basis[2][0] += color[0];
	basis[2][1] += color[1];
	basis[2][2] += color[2];
	basis[3][0] += color[0];
	basis[3][1] += color[1];
	basis[3][2] += color[2];
}

TransportBlock_t *AllocTransportBlock()
{
	TransportBlock_t *block;

	Lock(&transportPool);
	if (!transportPool.used)
	{
		TransportChunk_t *chunk = (TransportChunk_t *)operator new(sizeof(TransportChunk_t));
		if (!chunk)
			Error("Out of memory allocating light transport block");
		memset(chunk, 0, sizeof(TransportChunk_t));
		chunk->next = transportPool.chunks;
		transportPool.chunks = chunk;
	}
	block = &transportPool.chunks->block[transportPool.used];
	if (++transportPool.used == 51)
		transportPool.used = 0;
	Unlock(&transportPool);
	return block;
}

void AddTransport(LmapDef_t *fromSample, LmapDef_t *sample, int traceIndex, float weight)
{
#line 250
	radAssert(fromSample, f_c3);
#line 251
	radAssert(fromSample->vars, f_c2);
#line 252
	radAssertMsg((weight >= -1.0e-5f), f_c1, "(weight) = %g", weight);

	if (!(weight <= 0.0f))
	{
		SampleVars_t *vars = fromSample->vars;
		TransportBlock_t *block;
		unsigned i;
		int idx = -1;

		Lock(fromSample);
		for (block = vars->blocks; block; block = block->next)
		{
			for (i = 0; i < 13; i++)
			{
				TransportEntry_t *e = &block->entry[i];
				if (!e->sample)
					break;
				if (e->sample == sample && e->traceIndex == traceIndex)
				{
					e->weight += weight;
					Unlock(fromSample);
					return;
				}
			}
		}

		block = vars->blocks;
		if (block && !block->entry[12].sample)
		{
			int lo = 0, hi = 12;
			while (lo < hi)
			{
				int mid = (lo + hi) >> 1;
				if (block->entry[mid].sample)
					lo = mid + 1;
				else
					hi = mid;
			}
			idx = lo;
		}
		if (idx < 0)
		{
			block = AllocTransportBlock();
#line 279
			radAssert1(block, f_c0);
			block->next = vars->blocks;
			vars->blocks = block;
			idx = 0;
		}
		TransportEntry_t *e = &vars->blocks->entry[idx];
		e->sample = sample;
		e->traceIndex = traceIndex;
		e->weight = weight;
		Unlock(fromSample);
	}
}

void ResetSample(LmapDef_t *sample, int threadIndex)
{
#line 295
	radAssert(sample, f_c5);
#line 296
	radAssert(sample->vars, f_c4);
	sample->vars->blocks = 0;
}

static float SampleBrightness(LmapDef_t *sample)
{
#line 303
	radAssert(sample, f_c7);
#line 304
	radAssert(sample->vars, f_c6);
	return (sample->vars->unscattered[2] + sample->vars->unscattered[1] + sample->vars->unscattered[0]) * 0.33333334f;
}

int TraceTransport(int thread, const float *start, const float *dir, float dist, TransportHit_t *hit, float *normalOut)
{
	vec3_t p0, p1;
	GeoTraceHit_t trace;
	float w;
	float st[2];
	const float *a, *b, *c;
	float s, t;

	p0[0] = dir[0] * 0.125f + start[0];
	p0[1] = dir[1] * 0.125f + start[1];
	p0[2] = dir[2] * 0.125f + start[2];
	p1[0] = dist * dir[0] + p0[0];
	p1[1] = dist * dir[1] + p0[1];
	p1[2] = dist * dir[2] + p0[2];
	FUN_0040a1d0(thread, p0, p1, &trace);
	if (!trace.tri)
		return 0;
	if (normalOut)
	{
		normalOut[0] = trace.tri->normal[0];
		normalOut[1] = trace.tri->normal[1];
		normalOut[2] = trace.tri->normal[2];
	}
	if (trace.tri->mskMtl->flags & 4)
		return ModelCollision_TraceLine(p0, p1) ? 0 : -1;
	if (trace.tri->lightmapIndex == GEO_LIGHTMAP_NONE)
		return 0;

	w = 1.0f - trace.u - trace.v;
	a = geoVertices[trace.tri->indices[0]].lmapSt;
	st[0] = w * a[0];
	st[1] = w * a[1];
	b = geoVertices[trace.tri->indices[1]].lmapSt;
	st[0] += trace.u * b[0];
	st[1] += trace.u * b[1];
	c = geoVertices[trace.tri->indices[2]].lmapSt;
	st[0] += trace.v * c[0];
	st[1] += trace.v * c[1];
	st[0] *= 512.0f;
	st[1] *= 512.0f;
	s = ClampFloatA((float)floor(st[0]), 0.0f, 511.0f);
	t = ClampFloatA((float)floor(st[1]), 0.0f, 511.0f);
	hit->weight = 1.0f;
	Lighting_Sample(trace.tri->lightmapIndex, s, t, &hit->sample);
	if (hit->sample->areaX2 > 0.0f)
		return 1;
	return 0;
}

static void TraceSun(const float (*axis)[3], LmapSubSample_t *subSample, const float *pos, int thread, float scale, float subAreaFactor)
{
	float cosine;
	vec3_t start, end, energy;
	GeoTraceHit_t trace;
	SampleVars_t *sampleVars;

#line 490
	radAssert(subSample, f_cd);
#line 491
	radAssert(subSample->sample, f_cc);
#line 492
	radAssert(subSample->sample->vars, f_cb);
#line 493
	radAssertMsg((subAreaFactor > 0), f_ca, "(subAreaFactor) = %g", subAreaFactor);

	cosine = options.sunDir[1] * axis[2][1] + options.sunDir[0] * axis[2][0] + options.sunDir[2] * axis[2][2];
	if (!(cosine <= 0.0f))
	{
		start[0] = axis[2][0] * 0.125f + pos[0];
		start[1] = axis[2][1] * 0.125f + pos[1];
		start[2] = axis[2][2] * 0.125f + pos[2];
		end[0] = options.sunDir[0] * 262144.0f + start[0];
		end[1] = options.sunDir[1] * 262144.0f + start[1];
		end[2] = options.sunDir[2] * 262144.0f + start[2];
		FUN_0040a1d0(thread, start, end, &trace);
		if (trace.tri && (trace.tri->mskMtl->flags & 4) && !ModelCollision_TraceLine(start, end))
		{
			sampleVars = subSample->sample->vars;
			sampleVars->subValue[subSample->fracS + subSample->fracT * 2] += subAreaFactor;
			energy[0] = options.sunColor[0] * scale;
			energy[1] = options.sunColor[1] * scale;
			energy[2] = options.sunColor[2] * scale;
#line 514
			radAssertNaN3(energy, f_c9);
			VectorMAA(sampleVars->unscattered, cosine, energy, sampleVars->unscattered);
#line 516
			radAssertNaN3(sampleVars->unscattered, f_c8);
		}
	}
}

static void TraceSky(LmapDef_t *sample, int thread, int index, const float *pos, const float (*axis)[3], float scale)
{
	SampleVars_t *sampleVars;
	int type;
	float weight;
	vec3_t dir, light, energy, local;

#line 531
	radAssert(sample, f_d1);
#line 532
	radAssert(sample->vars, f_d0);

	type = PointLight_Sample(thread, index - 2, pos, axis[2], dir, light, &weight);
	if (type)
	{
		sampleVars = sample->vars;
		energy[0] = light[0] * scale;
		energy[1] = light[1] * scale;
		energy[2] = light[2] * scale;
#line 541
		radAssertNaN3(energy, f_cf);
		if (type == 2)
			AddAmbientToBasis(energy, sampleVars->incident);
		else
		{
			local[0] = DotProduct(dir, axis[0]);
			local[1] = DotProduct(dir, axis[1]);
			local[2] = DotProduct(dir, axis[2]);
			AddToBasis(energy, local, sampleVars->incident);
		}
		{
			double w = weight;
			float *u = sampleVars->unscattered;
			u[0] += energy[0] * weight;
			u[1] += energy[1] * w;
			u[2] += energy[2] * w;
		}
#line 554
		radAssertNaN3(sampleVars->unscattered, f_ce);
	}
}

static float SampleRadius(int index)
{
	const float *dir = radiositySamples[index].dir;
	float r = sqrt(dir[0] * dir[0] + dir[1] * dir[1]);
	float limit = (0.999f - r) * (0.999f - r);
	int i;

	for (i = 0; i < options.traceCount; i++)
	{
		float d;

		if (i == index)
			continue;
		d = Vec2DistanceSq(radiositySamples[index].dir, radiositySamples[i].dir) * 0.25f;
		if (limit > d)
			limit = d;
	}
	return sqrt(limit);
}

void AllocRadiositySamples()
{
	int i;

	radiositySamples = (RadiositySample_t *)operator new(options.traceCount * sizeof(RadiositySample_t));
	SpiralPointsOnHemisphere(options.traceCount, radiositySamples[0].dir, sizeof(RadiositySample_t));
	if (options.traceCount == 1)
	{
		float *dir = radiositySamples[0].dir;
		dir[0] = 0;
		dir[1] = 0;
	}
	for (i = 0; i < options.traceCount; i++)
	{
		RadiositySample_t *sample = &radiositySamples[i];
		sample->radius = SampleRadius(i) * options.jitter;
	}
	radiositySampleScale = 1.0f / options.traceCount;
}

static void AddBounce(LmapDef_t *sample, const float *bouncedLight, float weight)
{
	SampleVars_t *sampleVars;
	vec3_t light;

#line 635
	radAssert(sample, f_d6);
#line 636
	radAssert(sample->vars, f_d5);
#line 637
	radAssert(!IS_NAN(weight), f_d4);
#line 638
	radAssertNaN3(bouncedLight, f_d3);

	sampleVars = sample->vars;
	light[0] = weight * bouncedLight[0];
	light[1] = weight * bouncedLight[1];
	light[2] = weight * bouncedLight[2];
	Lock(sample);
	VectorAdd(sampleVars->gathered, light, sampleVars->gathered);
	VectorAdd(sampleVars->unscattered, light, sampleVars->unscattered);
#line 647
	radAssertNaN3(sampleVars->unscattered, f_d2);
	Unlock(sample);
}

static void BounceSample(LmapDef_t *sourceSample, int threadIndex)
{
	SampleVars_t *sourceSampleVars;
	TransportBlock_t *block;
	unsigned i;
	float brightness;
	vec3_t bouncedLight;

#line 661
	radAssert(sourceSample, f_da);
#line 662
	radAssert(sourceSample->vars, f_d9);

	brightness = SampleBrightness(sourceSample);
	if (brightness == 0.0f)
		return;
	if (brightness > threadMax[threadIndex])
		threadMax[threadIndex] = brightness;
	sourceSampleVars = sourceSample->vars;
#line 672
	radAssertNaN3(sourceSampleVars->unscattered, f_d8);
	Lock(sourceSample);
	VectorScale(sourceSampleVars->unscattered, options.bounceFraction, bouncedLight);
	VectorClear(sourceSampleVars->unscattered);
	Unlock(sourceSample);
#line 679
	radAssertNaN3(bouncedLight, f_d7);
	for (block = sourceSampleVars->blocks; block; block = block->next)
	{
		for (i = 0; i < 13; i++)
		{
			if (!block->entry[i].sample)
				break;
			AddBounce(block->entry[i].sample, bouncedLight, block->entry[i].weight);
		}
	}
}

static float BounceAll(int threads)
{
	int i;

	memset(threadMax, 0, sizeof(threadMax));
	Lighting_ForEachSample(BounceSample, threads);
	for (i = 1; i < threads; i++)
	{
		if (threadMax[0] < threadMax[i])
			threadMax[0] = threadMax[i];
	}
	return threadMax[0];
}

static void BounceLoop(int threads, float minBrightness)
{
	float firstMax = 3.4028235e+38f;
	float maxBrightness;
	int bounce = 0;

	do
	{
		bounce++;
		StartProgress(va("Radiosity bounce %i...", bounce));
		maxBrightness = BounceAll(threads);
		EndProgress();
		if (bounce == 1)
			firstMax = maxBrightness;
		else if (firstMax + firstMax < maxBrightness)
		{
			Print("\n\nAborting radiosity due to a positive feedback loop.\n");
			Print("This can usually be fixed by changing '-traces' slightly (currently %i).\n", options.traceCount);
			Print("Reducing the bounce fraction can also help this (currently %g).\n", options.bounceFraction);
			return;
		}
	} while (maxBrightness > minBrightness);
}

void GatherSample(LmapDef_t *sample, int threadIndex)
{
	TransportBlock_t *block;
	unsigned i;
	vec3_t color;

	Lock(sample);
	Lighting_SampleColor(sample, color);
	Unlock(sample);
	for (block = sample->vars->blocks; block; block = block->next)
	{
		for (i = 0; i < 13; i++)
		{
			TransportEntry_t *e = &block->entry[i];
			float w;
			vec3_t c;

			if (!e->sample)
				break;
			w = options.bounceFraction * e->weight;
			c[0] = color[0] * w;
			c[1] = color[1] * w;
			c[2] = color[2] * w;
			Lock(e->sample);
			AddToBasis(c, radiositySamples[e->traceIndex].dir, e->sample->vars->incident);
			Unlock(e->sample);
		}
	}
}

static void FreeTransport()
{
	while (transportPool.chunks)
	{
		TransportChunk_t *chunk = transportPool.chunks;

		transportPool.chunks = chunk->next;
		operator delete(chunk);
	}
	Lighting_ForEachSample(ResetSample, 1);
}

void RunLightCompile(int threadCount)
{
	compileLightSlots = PointLight_Count() + 2;
	if (!options.flag06)
	{
		Geo_BuildCollisionData();
		StartProgress("Calculating sample areas...");
		FUN_0040bfa0(threadCount);
		EndProgress();
		Lighting_AllocSamples();
		AllocRadiositySamples();
		StartProgress("Building light transport...");
		FUN_0040bfc0(threadCount);
		EndProgress();
	}
	BounceLoop(threadCount, 0.001f);
	StartProgress("Building lightmaps...");
	Lighting_ForEachSample(GatherSample, threadCount);
	EndProgress();
	StartProgress("Calculating light grid...");
	LightGrid_Compute(threadCount);
	EndProgress();
	StartProgress("Calculating ground lighting for static models...");
	GroundLight_LightModels();
	EndProgress();
	FreeTransport();
	Lighting_FindBleeding(threadCount);
}

static void TraceBounceSample(const float (*axis)[3], int thread, LmapDef_t *sample, const float *pos, float areaFactor, int traceIndex)
{
	const RadiositySample_t *rs = &radiositySamples[traceIndex];
	float y;
	vec3_t jitter, energy;
	TransportHit_t hits[4];
	SampleVars_t *sampleVars;
	int count;
	int i;

	do
	{
		energy[1] = rand() * (2.0f / 32767.0f) - 1.0f;
		y = rand() * (2.0f / 32767.0f) - 1.0f;
	} while (y * y + energy[1] * energy[1] > 1.0f);
	float radius = rs->radius;
	jitter[0] = radius * energy[1] + rs->dir[0];
	jitter[1] = radius * y + rs->dir[1];
	if (jitter[1] * jitter[1] + jitter[0] * jitter[0] <= 1.0f)
		jitter[2] = sqrt(1.0f - (jitter[1] * jitter[1] + jitter[0] * jitter[0]));
	else
	{
		Vec2Normalize(jitter);
		jitter[2] = 0.001f;
	}

#line 450
	radAssertMsg((areaFactor > 0), f_e0, "(areaFactor) = %g", areaFactor);
#line 451
	radAssertMsg((sample->areaX2 > 0), f_df, "(sample->areaX2) = %g", sample->areaX2);
#line 452
	radAssert(sample->vars, f_de);
#line 453
	radAssert(sample->vars->incident, f_dd);

	sampleVars = sample->vars;
	VectorScale(axis[0], jitter[0], energy);
	VectorMAA(energy, jitter[1], axis[1], energy);
	VectorMAA(energy, jitter[2], axis[2], energy);
	count = TraceTransport(thread, pos, energy, 262144.0f, hits, 0);
	if (count)
	{
		areaFactor = radiositySampleScale * areaFactor;
		if (count == -1)
		{
			energy[0] = options.sunDiffuse[0] * areaFactor;
			energy[1] = options.sunDiffuse[1] * areaFactor;
			energy[2] = options.sunDiffuse[2] * areaFactor;
#line 468
			radAssertNaN3(energy, f_dc);
			AddToBasis(energy, jitter, sampleVars->incident);
			VectorAdd(sampleVars->gathered, energy, sampleVars->gathered);
			VectorAdd(sampleVars->unscattered, energy, sampleVars->unscattered);
#line 472
			radAssertNaN3(sampleVars->unscattered, f_db);
		}
		else
		{
			for (i = 0; i < count; i++)
				AddTransport(hits[i].sample, sample, traceIndex, areaFactor * hits[i].weight);
		}
	}
}

void TraceSubSample(int thread, const float *pos, const float (*axis)[3], float areaFactor, float subAreaFactor, LmapSubSample_t *subSample)
{
	int i;

	for (i = 0; i < options.traceCount; i++)
		TraceBounceSample(axis, thread, subSample->sample, pos, areaFactor, i);
	TraceSun(axis, subSample, pos, thread, areaFactor, subAreaFactor);
	for (i = 2; i < compileLightSlots; i++)
		TraceSky(subSample->sample, thread, i, pos, axis, areaFactor);
}
