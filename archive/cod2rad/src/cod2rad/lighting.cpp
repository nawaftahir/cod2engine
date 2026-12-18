#include "lighting.h"
#include "../common/threads.h"
#include "cmdline.h"
#include <math.h>
#include <string.h>
#include <windows.h>


#undef IS_NAN
#define IS_NAN(x) (((*(int *)&(x)) & (255 << 23)) == (255 << 23))
#define radAssertVa2(cond, flag, fmt, a1, a2) RAD_ASSERT(cond, flag, va("%s\n\t%s", #cond, va(fmt, a1, a2)))
#define radAssertVa3(cond, flag, fmt, a1, a2, a3) RAD_ASSERT1(cond, flag, va("%s\n\t%s", #cond, va(fmt, a1, a2, a3)))
#define radAssertVa4(cond, flag, fmt, a1, a2, a3, a4) RAD_ASSERT(cond, flag, va("%s\n\t%s", #cond, va(fmt, a1, a2, a3, a4)))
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

LightingGlob_t lightingGlob;

// unreferenced luma weights at the start of retail lighting .rdata (0x441704); name unknown
extern const float UNNAMED_00441704[3] = { 0.299f, 0.587f, 0.114f };

// assert flags are function statics (retail .bss order, 0x566ea78...)

extern "C" int numLightBytes;
extern "C" unsigned char lightBytes[];
#include "pointlights.h"
extern void FUN_004100a0(int lmapCount, int threads);
extern void *operator new(size_t size);

void Lighting_UseLightmap(int lmapIndex)
{ static char f79 = 0; static char f78 = 0;
#line 44
	radAssert(lmapIndex != LIGHTMAP_NONE, f79);
#line 45
	radAssert(lightingGlob.lmapDefs == NULL, f78);

	if (lightingGlob.lmapCount < lmapIndex + 1)
		lightingGlob.lmapCount = lmapIndex + 1;
}

void Lighting_AllocLightmaps()
{ static char f7a = 0;
#line 54
	radAssertMsg((lightingGlob.lmapCount >= 0), f7a, "(lightingGlob.lmapCount) = %i", lightingGlob.lmapCount);

	lightingGlob.lmapDefs = (LmapDef_t *)operator new(lightingGlob.lmapCount * 0x600000);
	if (!lightingGlob.lmapDefs)
		Error("Couldn't allocate %g MB for lightmap data in %i lightmaps\n", lightingGlob.lmapCount * 6.0f, lightingGlob.lmapCount);
	memset(lightingGlob.lmapDefs, 0, lightingGlob.lmapCount * 0x600000);

	lightingGlob.lightSlots = PointLight_Count() + 2;
}

void Lighting_Sample(int lmapIndex, float sScaledByMin, float tScaledByMin, LmapDef_t **sample)
{ static char f7e = 0; static char f7d = 0; static char f7c = 0; static char f7b = 0;
	int s;
	int t;

#line 70
	radAssertMsg((lmapIndex >= 0 && lmapIndex < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1)))), f7e, "(lmapIndex) = %i", lmapIndex);
#line 71
	radAssert(sample, f7d);

	s = I_ffloor(sScaledByMin);
	t = I_ffloor(tScaledByMin);

#line 76
	radAssertMsg((s >= 0 && s < ((512 < 1024) ? 512 : 1024)), f7c, "(sScaledByMin) = %g", sScaledByMin);
#line 77
	radAssertMsg((t >= 0 && t < ((512 < 1024) ? 512 : 1024)), f7b, "(tScaledByMin) = %g", tScaledByMin);

	*sample = &lightingGlob.lmapDefs[((lmapIndex * 512 + t) * 512) + s];
}

void Lighting_SubSample(int lmapIndex, float sScaledByMax, float tScaledByMax, LmapSubSample_t *subSample)
{ static char f82 = 0; static char f81 = 0; static char f80 = 0; static char f7f = 0;
	int s;
	int t;

#line 88
	radAssertMsg((lmapIndex >= 0 && lmapIndex < ((124 * 1024 * 1024) / ((512 * 512 * 4 * 3) + (1024 * 1024 * 1 * 1)))), f82, "(lmapIndex) = %i", lmapIndex);
#line 89
	radAssert(subSample, f81);

	s = I_ffloor(sScaledByMax);
	t = I_ffloor(tScaledByMax);

#line 94
	radAssertMsg((s >= 0 && s < ((512 > 1024) ? 512 : 1024)), f80, "(sScaledByMax) = %g", sScaledByMax);
#line 95
	radAssertMsg((t >= 0 && t < ((512 > 1024) ? 512 : 1024)), f7f, "(tScaledByMax) = %g", tScaledByMax);

	subSample->fracS = s & 1;
	subSample->fracT = t & 1;
	subSample->sample = &lightingGlob.lmapDefs[((lmapIndex * 512 + t / 2) * 512) + s / 2];
}

void Lighting_DispatchSample(int sampleIndex, int threadIndex)
{
	LmapDef_t *def = &lightingGlob.lmapDefs[sampleIndex];

	if (def->areaX2 != 0.0f)
		lightingGlob.sampleFunc(def, threadIndex);
}

void Lighting_DispatchMap(int lmapIndex, int threadIndex)
{
	LmapDef_t *lmap = (LmapDef_t *)((char *)lightingGlob.lmapDefs + lmapIndex * 0x600000);

	lightingGlob.mapFunc(lmap, lmapIndex, threadIndex);
}

void Lighting_ForEachSample(LmapSampleFunc_t func, int threads)
{
	lightingGlob.sampleFunc = func;
	RunThreadsOn(lightingGlob.lmapCount << 18, Lighting_DispatchSample, threads);
}

void Lighting_ForEachMap(LmapMapFunc_t func, int threads)
{
	lightingGlob.mapFunc = func;
	RunThreadsOn(lightingGlob.lmapCount, Lighting_DispatchMap, threads);
}

static void Lighting_CountUsefulSample(LmapDef_t *def, int threadIndex)
{
	lightingGlob.usefulSampleCount++;
}

static void Lighting_AssignSampleVars(LmapDef_t *sample, int threadIndex)
{ static char f83 = 0;
#line 147
	radAssert(sample->vars == NULL, f83);

	sample->vars = &lightingGlob.sampleVars[lightingGlob.usefulSampleCount];
	lightingGlob.usefulSampleCount++;
}

void Lighting_AllocSamples()
{ static char f86 = 0; static char f85 = 0; static char f84 = 0;
	int bytes;

#line 157
	radAssert(lightingGlob.totalSampleCount == 0, f86);

	lightingGlob.totalSampleCount = lightingGlob.lmapCount << 18;

#line 160
	radAssert(lightingGlob.usefulSampleCount == 0, f85);

	lightingGlob.sampleFunc = Lighting_CountUsefulSample;
	RunThreadsOn(lightingGlob.lmapCount << 18, Lighting_DispatchSample, 1);

#line 163
	radAssertVa2(lightingGlob.usefulSampleCount <= lightingGlob.totalSampleCount, f84, "%i %i", lightingGlob.usefulSampleCount, lightingGlob.totalSampleCount);

	lightingGlob.sampleVars = (SampleVars_t *)operator new(lightingGlob.usefulSampleCount * sizeof(SampleVars_t));
	bytes = lightingGlob.usefulSampleCount * sizeof(SampleVars_t);
	if (!lightingGlob.sampleVars)
		Error("Couldn't allocate %.2g MB for %i useful lighting samples", bytes * 9.5367431640625e-07f, lightingGlob.usefulSampleCount);
	memset(lightingGlob.sampleVars, 0, bytes);

	lightingGlob.usefulSampleCount = 0;
	lightingGlob.sampleFunc = Lighting_AssignSampleVars;
	RunThreadsOn(lightingGlob.lmapCount << 18, Lighting_DispatchSample, 1);
}

void Lighting_SampleColor(LmapDef_t *sample, float *out)
{ static char f89 = 0; static char f88 = 0; static char f87 = 0;
#line 178
	radAssert(sample, f89);
#line 179
	radAssert(sample->vars, f88);
#line 180
	radAssert(!IS_NAN((sample->vars->gathered)[0]) && !IS_NAN((sample->vars->gathered)[1]) && !IS_NAN((sample->vars->gathered)[2]), f87);

	const float *gathered = sample->vars->gathered;

	out[0] = gathered[0];
	out[1] = gathered[1];
	out[2] = gathered[2];
}

float Lighting_GammaToLinear(float color)
{ static char f8a = 0;
#line 189
	radAssertMsg((color >= 0), f8a, "(color) = %g", color);

	return pow(color, options.gamma);
}

void Lighting_Vec3GammaToLinear(float *color)
{
	color[0] = Lighting_GammaToLinear(color[0]);
	color[1] = Lighting_GammaToLinear(color[1]);
	color[2] = Lighting_GammaToLinear(color[2]);
}

float Lighting_LinearToGamma(float color)
{ static char f8b = 0;
#line 207
	radAssertMsg((color >= 0), f8b, "(color) = %g", color);

	return pow(color, 1.0f / options.gamma);
}

static void Lighting_SubValuesToGamma(float dst[2][2], const float src[2][2])
{
	int i, j;

	for (i = 0; i < 2; i++)
		for (j = 0; j < 2; j++)
			dst[i][j] = Lighting_LinearToGamma(src[i][j]);
}

unsigned char Lighting_ColorToByte(float color)
{
	if (color <= 0.0f)
		return 0;
	if (color >= 1.0f)
		return 255;
	return (unsigned char)I_fround(color * 255.0f);
}

static void Lighting_WriteTexel(int lmapIndex, int t, const unsigned char bytes[3][4], const float subValues[2][2], int s)
{
	unsigned char *dst = &lightBytes[(((lmapIndex << 11) + t) * 512 + s) * 4];
	unsigned char *sub;
	int i, j;

	dst[0x000000] = bytes[0][0];
	dst[0x000001] = bytes[0][1];
	dst[0x000002] = bytes[0][2];
	dst[0x000003] = bytes[0][3];
	dst[0x100000] = bytes[1][0];
	dst[0x100001] = bytes[1][1];
	dst[0x100002] = bytes[1][2];
	dst[0x100003] = bytes[1][3];
	dst[0x200000] = bytes[2][0];
	dst[0x200001] = bytes[2][1];
	dst[0x200002] = bytes[2][2];
	dst[0x200003] = bytes[2][3];

	sub = &lightBytes[0x300000 + (((lmapIndex << 11) + t) * 1024 + s) * 2];
	for (i = 0; i < 2; i++)
	{
		for (j = 0; j < 2; j++)
			*sub++ = Lighting_ColorToByte(subValues[i][j]);
		sub += 1024 - 2;
	}
}

void Lighting_ApplyContrast(int sampleCount, int baseIndex, const float (*srcSamples)[3], float (*dstColors)[3])
{ static char f90 = 0; static char f8f = 0; static char f8e = 0; static char f8d = 0; static char f8c = 0;
	float intensity[16];
	float minIntensity;
	float maxIntensity;
	float base;
	float contrast;
	float scale;
	int i;

#line 299
	radAssertMsg((sampleCount > 0 && sampleCount <= (sizeof(intensity) / (sizeof(intensity[0]) * (sizeof(intensity) != 4 || sizeof(intensity[0]) <= 4)))), f90, "(sampleCount) = %i", sampleCount);
#line 300
	radAssertMsg(((baseIndex >= 0 && baseIndex < sampleCount) || baseIndex == (-1)), f8f, "(baseIndex) = %i", baseIndex);
#line 301
	radAssert(srcSamples, f8e);
#line 302
	radAssert(dstColors, f8d);

	minIntensity = 3.402823466e+38f;
	maxIntensity = -3.402823466e+38f;
	for (i = 0; i < sampleCount; i++)
	{
		float *d = dstColors[i];
		const float *s = srcSamples[i];
		const float *c = dstColors[i];
		float g = c[1]; // stand-in: unused, these two reads only set the compiler's term order below
		float b = c[2];

		d[0] = options.pad4c[0] + srcSamples[i][0];
		d[1] = options.pad4c[1] + s[1];
		d[2] = options.pad4c[2] + s[2];
		intensity[i] = c[1] * 0.587f;
		intensity[i] += c[2] * 0.114f;
		intensity[i] += dstColors[i][0] * 0.299f;
		if (minIntensity > intensity[i])
			minIntensity = intensity[i];
		if (maxIntensity < intensity[i])
			maxIntensity = intensity[i];
	}

	if (baseIndex == -1)
		base = (minIntensity + maxIntensity) * 0.5f;
	else
		base = intensity[baseIndex];

	contrast = maxIntensity - minIntensity;
#line 321
	radAssertVa3(contrast >= 0.0f, f8c, "%g: %g <= %g", contrast, minIntensity, maxIntensity);

	if (contrast == 0.0f || contrast >= 0.5f)
		return;

	scale = pow(contrast + contrast, -options.contrastGain);
	for (i = 0; i < sampleCount; i++)
	{
		float adjusted = (intensity[i] - base) * scale + base;
		float *d = dstColors[i];

		if (adjusted <= 0.0f)
		{
			d[0] = 0.0f;
			d[1] = 0.0f;
			d[2] = 0.0f;
		}
		else
		{
			adjusted = adjusted / intensity[i];
			d[0] *= adjusted;
			d[1] *= adjusted;
			d[2] *= adjusted;
		}
	}
}


unsigned char Lighting_ColorToGammaByte(float color)
{
	if (color <= 0.0f)
		return 0;
	if (color >= 1.0f)
		return 255;
	return Lighting_ColorToByte(Lighting_LinearToGamma(color));
}

static void Lighting_WriteSample(int lmapIndex, int s, int t)
{ static char f91 = 0;
	float colors[4][3];
	float sub[2][2];
	unsigned char bytes[3][4];
	LmapDef_t *sample = &lightingGlob.lmapDefs[((lmapIndex * 512 + t) * 512) + s];
	int c, i;

	if (sample->areaX2 > 0.0f)
	{
#line 362
		radAssert(sample->vars, f91);

		Lighting_ApplyContrast(4, 0, sample->vars->subColor, colors);
		for (c = 0; c < 3; c++)
			for (i = 0; i < 4; i++)
				bytes[c][i] = Lighting_ColorToGammaByte(colors[i][c]);
		Lighting_SubValuesToGamma(sub, (const float (*)[2])sample->vars);
	}
	else
	{
		memset(sub, 0, sizeof(sub));
		memset(bytes, 0, sizeof(bytes));
	}
	Lighting_WriteTexel(lmapIndex, t, bytes, sub, s);
}

void Lighting_WriteLightmaps()
{
	int lmapIndex, s, t;

	Print("Saving lightmaps...\n");
	for (lmapIndex = 0; lmapIndex < lightingGlob.lmapCount; lmapIndex++)
		for (t = 0; t < 512; t++)
			for (s = 0; s < 512; s++)
				Lighting_WriteSample(lmapIndex, s, t);
	numLightBytes = lightingGlob.lmapCount << 22;
}

static void Lighting_AllocAntiBleed()
{ static char f93 = 0; static char f92 = 0;
	int antiBleedIndex;
	int bytes = (lightingGlob.totalSampleCount - lightingGlob.usefulSampleCount) * sizeof(SampleVars_t);
	SampleVars_t *antiBleed = (SampleVars_t *)operator new(bytes);
	int lmapIndex, s, t;

	if (!antiBleed)
		Error("Couldn't allocate %i bytes to fix lightmap bleeding", bytes);
	memset(antiBleed, 0, bytes);

	antiBleedIndex = 0;
	for (lmapIndex = 0; lmapIndex < lightingGlob.lmapCount; lmapIndex++)
	{
		for (t = 0; t < 512; t++)
		{
			for (s = 0; s < 512; s++)
			{
				LmapDef_t *def = &lightingGlob.lmapDefs[((lmapIndex * 512 + t) * 512) + s];

				if (!def->vars)
				{
#line 426
					radAssert(antiBleedIndex < lightingGlob.totalSampleCount - lightingGlob.usefulSampleCount, f93);
					def->vars = &antiBleed[antiBleedIndex++];
				}
			}
		}
	}
#line 433
	radAssertVa4(antiBleedIndex == lightingGlob.totalSampleCount - lightingGlob.usefulSampleCount, f92, "%i != %i - %i == %i", antiBleedIndex, lightingGlob.totalSampleCount - lightingGlob.usefulSampleCount, lightingGlob.totalSampleCount, lightingGlob.usefulSampleCount);
}

void Lighting_FindBleeding(int threads)
{
	Lighting_AllocAntiBleed();
	FUN_004100a0(lightingGlob.lmapCount, threads);
}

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
				float value = Lighting_LinearToGamma(def->vars->subValue[i * 2 + j]);

				if (value < 0.0f)
					value = 0.0f;
				else if (value > 1.0f)
					value = 1.0f;
				sum += value;
				count += 1.0f;
			}
		}
	}

	if (count == 0.0f)
		return false;

	*out = Lighting_GammaToLinear(sum / count);
	return true;
}
