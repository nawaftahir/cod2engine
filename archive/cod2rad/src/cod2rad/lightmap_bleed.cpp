#include "lightmap_bleed.h"
#include "geometry.h"
#include "poly2d.h"
#include <string.h>
#include <windows.h>

// assert flags are function statics; with the masks between them this is retail .bss order (0x566ea94...)





// as RAD_ASSERT with 1 for the fourth handler argument
#define RAD_ASSERT1(cond, flag, msg) \
	{ \
		if ( !(cond) ) { if ( (flag) ) {} else  \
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
		} } else {} \
	}
#define RAD_ASSERT_MSG1(cond, flag, expr, fmt, a1) RAD_ASSERT(cond, flag, va("%s\n\t" fmt, expr, a1))

#undef max
#undef min
#define max(a, b) (((a) > (b)) ? (a) : (b))
#define min(a, b) (((a) < (b)) ? (a) : (b))

extern void *operator new(size_t size);
extern void operator delete(void *p);

struct BleedCallbacks_t
{
	float (*getSampleAreaX2)(LmapDef_t *lmap, int s, int t);
	void (*copySample)(LmapDef_t *src, int s, int t, LmapDef_t *dst);
	void (*scaleSample)(float scale, LmapDef_t *lmap, int s, int t);
	void (*addSample)(LmapDef_t *src, int srcS, int srcT, float weight, LmapDef_t *dst, int dstS, int dstT);
};

// retail 0x40f410
bool Lighting_AverageSubValues(const LmapDef_t *def, float *out)
{
	float sum = 0.0f;
	float count = 0.0f;
	int i, j;

	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
		{
			float weight = def->subWeight[i * 2 + j];

			if (weight > 0.0f)
			{
				sum += ClampFloat(Lighting_LinearToGamma(def->vars->subValue[i * 2 + j]), 0.0f, 1.0f);
				count += 1.0f;
			}
		}
	}

	if (count == 0.0f)
		return false;

	*out = Lighting_GammaToLinear(sum / count);
	return true;
}

static void Bleed_SetMask(unsigned char *masks, int lmapIndex, int lmapWidth, int lmapHeight, float sCoord, float tCoord)
{ static char fa95 = 0; static char fa94 = 0;
	static const unsigned char quadrant[4] = {0xc1, 0x07, 0x70, 0x1c};
	int s = I_ffloor(sCoord);
	int t = I_ffloor(tCoord);
#line 108
	RAD_ASSERT_MSG1((s >= 0 && s < lmapWidth), fa95, "(s >= 0 && s < lmapWidth)", "(sCoord) = %i", sCoord);
#line 109
	RAD_ASSERT_MSG1((t >= 0 && t < lmapWidth), fa94, "(t >= 0 && t < lmapWidth)", "(sCoord) = %i", sCoord);

	int sh = sCoord - s >= 0.5f;
	int th = tCoord - t >= 0.5f;
	int index = (lmapIndex * lmapHeight + t) * lmapWidth + s;

	masks[index] |= quadrant[sh + th * 2];
}
static unsigned char *lmapTexelMasks, *lmapSubMasks;
static void Bleed_MarkSample(float area, const float *center, const float (*coords)[2], int vertCount, void *userData)
{
	int lmapIndex = *(int *)userData;

	Bleed_SetMask(lmapTexelMasks, lmapIndex, 512, 512, center[0], center[1]);
	Bleed_SetMask(lmapSubMasks, lmapIndex, 1024, 1024, center[0] * 2.0f, center[1] * 2.0f);
}

static float Bleed_TexelAreaX2(LmapDef_t *lmap, int s, int t)
{
	return lmap[t * 512 + s].areaX2;
}

static float Bleed_SubAreaX2(LmapDef_t *lmap, int s, int t)
{
	return lmap[(t / 2) * 512 + s / 2].subWeight[(t & 1) * 2 + (s & 1)];
}

static void Bleed_FillEmpty(LmapDef_t *def, float value)
{
	int s, t;

	for (t = 0; t < 2; t++)
	{
		for (s = 0; s < 2; s++)
		{
			if (def->subWeight[t * 2 + s] == 0.0f)
				def->vars->subValue[t * 2 + s] = value;
		}
	}
}

static void Bleed_AddEmpty(LmapDef_t *def, float value)
{
	int s, t;

	for (t = 0; t < 2; t++)
	{
		for (s = 0; s < 2; s++)
		{
			if (def->subWeight[t * 2 + s] == 0.0f)
				def->vars->subValue[t * 2 + s] += value;
		}
	}
}

static void Bleed_ScaleEmpty(LmapDef_t *def, float scale)
{
	int s, t;

	for (t = 0; t < 2; t++)
	{
		for (s = 0; s < 2; s++)
		{
			if (def->subWeight[t * 2 + s] == 0.0f)
				def->vars->subValue[t * 2 + s] *= scale;
		}
	}
}

static void Bleed_TexelCopy(LmapDef_t *src, int s, int t, LmapDef_t *dst)
{
	LmapDef_t *from = &src[t * 512 + s];
	LmapDef_t *to = &dst[t * 512 + s];
	float average;

	to->areaX2 = from->areaX2;
	memcpy(to->vars->incident, from->vars->incident, sizeof(to->vars->incident));
	if (Lighting_AverageSubValues(from, &average))
		Bleed_FillEmpty(to, average);
}

static void Bleed_SubCopy(LmapDef_t *src, int s, int t, LmapDef_t *dst)
{
	int index = (t / 2) * 512 + s / 2;
	LmapDef_t *from = &src[index];
	int ss = s & 1;
	int ts = t & 1;
	LmapDef_t *to = &dst[index];

	to->subWeight[ts * 2 + ss] = from->subWeight[ts * 2 + ss];
	to->vars->subValue[ts * 2 + ss] = from->vars->subValue[ts * 2 + ss];
}

static void Bleed_TexelScale(float scale, LmapDef_t *lmap, int s, int t)
{
	LmapDef_t *def = &lmap[t * 512 + s];
	int i, j;

	def->areaX2 *= scale;
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
			def->vars->incident[i][j] *= scale;
	}
	Bleed_ScaleEmpty(def, scale);
}

static void Bleed_SubScale(float scale, LmapDef_t *lmap, int s, int t)
{
	int ss = s & 1;
	int ts = t & 1;
	LmapDef_t *def = &lmap[(t / 2) * 512 + s / 2];

	def->subWeight[ts * 2 + ss] *= scale;
	def->vars->subValue[ts * 2 + ss] *= scale;
}

static void Bleed_TexelAdd(LmapDef_t *src, int srcS, int srcT, float weight, LmapDef_t *dst, int dstS, int dstT)
{
	LmapDef_t *from = &src[srcT * 512 + srcS];
	LmapDef_t *to = &dst[dstT * 512 + dstS];
	float average;
	int i, j;

	to->areaX2 += weight * from->areaX2;
	for (i = 0; i < 4; i++)
	{
		for (j = 0; j < 3; j++)
			to->vars->incident[i][j] += weight * from->vars->incident[i][j];
	}
	if (Lighting_AverageSubValues(from, &average))
		Bleed_AddEmpty(to, average * weight);
}

static void Bleed_SubAdd(LmapDef_t *src, int srcS, int srcT, float weight, LmapDef_t *dst, int dstS, int dstT)
{
	int sss = srcS & 1;
	int sts = srcT & 1;
	LmapDef_t *from = &src[(srcT / 2) * 512 + srcS / 2];
	int dss = dstS & 1;
	int dts = dstT & 1;
	LmapDef_t *to = &dst[(dstT / 2) * 512 + dstS / 2];

	to->subWeight[dts * 2 + dss] += weight * from->subWeight[sts * 2 + sss];
	to->vars->subValue[dts * 2 + dss] += weight * from->vars->subValue[sts * 2 + sss];
}

static const BleedCallbacks_t texelCallbacks = {Bleed_TexelAreaX2, Bleed_TexelCopy, Bleed_TexelScale, Bleed_TexelAdd};
static const BleedCallbacks_t subCallbacks = {Bleed_SubAreaX2, Bleed_SubCopy, Bleed_SubScale, Bleed_SubAdd};

static int Bleed_PingPong(const BleedCallbacks_t *callbacks, LmapDef_t **pingPongSamples, const unsigned char *masks, int width, int height, int src)
{ static char faa0 = 0;
	static const float bleedWeights[3][3] = {{1.0f / 64.0f, 6.0f / 64.0f, 1.0f / 64.0f}, {6.0f / 64.0f, 36.0f / 64.0f, 6.0f / 64.0f}, {1.0f / 64.0f, 6.0f / 64.0f, 1.0f / 64.0f}};
	static const unsigned char bleedDirBits[3][3] = {{0x08, 0x10, 0x20}, {0x04, 0x00, 0x40}, {0x02, 0x01, 0x80}};
	int dst = 1 - src;
	int s, t, s2, t2;
	int sMin, sMax, tMin, tMax;
	float weightSum;

	for (t = 0; t < height; t++)
	{
		tMin = (t - 1 < 0) ? 0 : t - 1;
		tMax = min(height - 1, t + 1);

		for (s = 0; s < width; s++)
		{
#line 364
			RAD_ASSERT1(callbacks->getSampleAreaX2(pingPongSamples[dst], s, t) == 0, faa0, "callbacks->GetSampleAreaX2( pingPongSamples[dst], s, t ) == 0");

			if (callbacks->getSampleAreaX2(pingPongSamples[src], s, t) > 0.0f)
			{
				callbacks->copySample(pingPongSamples[src], s, t, pingPongSamples[dst]);
				continue;
			}

			sMin = (s - 1 < 0) ? 0 : s - 1;
			sMax = min(width - 1, s + 1);
			weightSum = 0.0f;

			for (t2 = tMin; t2 <= tMax; t2++)
			{
				for (s2 = sMin; s2 <= sMax; s2++)
				{
					if (callbacks->getSampleAreaX2(pingPongSamples[src], s2, t2) != 0.0f)
					{
						int dy = t2 - t + 1, dx = s2 - s + 1;

						if (bleedDirBits[dy][dx] & masks[t2 * width + s2])
						{
							callbacks->addSample(pingPongSamples[src], s2, t2, bleedWeights[dy][dx], pingPongSamples[dst], s, t);
							weightSum += bleedWeights[dy][dx];
						}
					}
				}
			}

			if (weightSum != 0.0f && weightSum != 1.0f)
				callbacks->scaleSample(1.0f / weightSum, pingPongSamples[dst], s, t);
		}
	}

	return dst;
}

static void Bleed_FinalizeSubValues(LmapDef_t *lmap)
{
	int s, t;

	for (t = 0; t < 512; t++)
	{
		for (s = 0; s < 512; s++)
		{
			LmapDef_t *def = &lmap[t * 512 + s];
			float average;

			if (Lighting_AverageSubValues(def, &average))
				Bleed_FillEmpty(def, average);
		}
	}
}

static void Bleed_FixLightmap(LmapDef_t *lmap, int lmapIndex, int threadIndex)
{ static char faa2 = 0; static char faa1 = 0;
	LmapDef_t *pingPongSamples[2];
	SampleVars_t *vars;
	LmapDef_t *sampleBuffer;
	int srcIndirect, srcSunVis, src;
	int s, t, i;
	unsigned char *texelMasks, *subMasks;

	vars = new SampleVars_t[512 * 512];
	if (!vars)
		Error("Couldn't allocate ping pong buffers to fix lightmap bleeding (%i bytes)\n", 512 * 512 * sizeof(SampleVars_t));
	memset(vars, 0, 512 * 512 * sizeof(SampleVars_t));

	sampleBuffer = new LmapDef_t[512 * 512];
	if (!sampleBuffer)
		Error("Couldn't allocate ping pong buffers to fix lightmap bleeding (%i bytes)\n", 512 * 512 * sizeof(LmapDef_t));
	memset(sampleBuffer, 0, 512 * 512 * sizeof(LmapDef_t));

	for (i = 0; i < 0x40000; i++)
		sampleBuffer[i].vars = &vars[i];

	pingPongSamples[1] = lmap;
	pingPongSamples[0] = sampleBuffer;

	texelMasks = lmapTexelMasks + (lmapIndex << 18);
	srcIndirect = Bleed_PingPong(&texelCallbacks, pingPongSamples, texelMasks, 512, 512, 1);
	subMasks = lmapSubMasks + (lmapIndex << 20);
	srcSunVis = Bleed_PingPong(&subCallbacks, pingPongSamples, subMasks, 1024, 1024, 1);

#line 468
	RAD_ASSERT1(srcIndirect == srcSunVis, faa2, "srcIndirect == srcSunVis");

	src = srcIndirect;
	if (pingPongSamples[src] != lmap)
	{
#line 472
		RAD_ASSERT1(pingPongSamples[src] == sampleBuffer, faa1, "pingPongSamples[src] == sampleBuffer");

		for (t = 0; t < 512; t++)
		{
			for (s = 0; s < 512; s++)
			{
				int dt, ds;

				Bleed_TexelCopy(sampleBuffer, s, t, lmap);
				for (dt = 0; dt < 2; dt++)
				{
					for (ds = 0; ds < 2; ds++)
						Bleed_SubCopy(sampleBuffer, s * 2 + ds, t * 2 + dt, lmap);
				}
			}
		}
	}

	Bleed_FinalizeSubValues(lmap);
	operator delete(sampleBuffer);
	operator delete(vars);
}

void FUN_004100a0(int lmapCount, int threads)
{
	int bytes = lmapCount * (512 * 512 + 1024 * 1024);

	lmapTexelMasks = (unsigned char *)operator new(bytes);
	if (!lmapTexelMasks)
		Error("Out of memory trying to allocate lightmap bleed info (%i bytes)\n", bytes);
	memset(lmapTexelMasks, 0, bytes);
	lmapSubMasks = lmapTexelMasks + lmapCount * (512 * 512);

	Geo_ForEachSample(Bleed_MarkSample, 2, threads);
	Lighting_ForEachMap(Bleed_FixLightmap, threads);
	operator delete(lmapTexelMasks);
}
