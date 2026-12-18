#include "compile.h"
#include "mapio.h"

// ground light probe under a misc_model (retail 0x24 bytes, list at 0x566ea24)
struct GroundLight_t
{
	MapEntity_t *ent;
	float origin[3];
	float height;
	float dir[3];
	GroundLight_t *next;
};

int TraceTransport(int thread, const float *start, const float *dir, float dist, TransportHit_t *hit, float *normalOut);
void Lighting_SampleColor(LmapDef_t *sample, float *out);
float Lighting_LinearToGamma(float color);
unsigned char Lighting_ColorToByte(float color);
float ClampFloatA(float x, float minval, float maxval);
extern "C" char *SetKeyValue(MapEntity_t *entity, const char *key, const char *value);


static bool GroundLight_Compute(const float *origin, float height, const float *dir, float *color, float *alpha)
{
	float start[3];
	float traceDir[3];
	float normal[3];
	TransportHit_t hits[4];
	float sampleColor[3];
	int hitCount;
	int hitIndex;
	float sunScale;
	int t;
	short s;
	const float *sun;
	float *nrm;
	static char s_assertDisable_sample = 0;
	static char s_assertDisable_vars = 0;

	nrm = normal;
	VectorMA(origin, height * 0.5f, dir, start);
	traceDir[0] = -dir[0];
	traceDir[1] = -dir[1];
	traceDir[2] = -dir[2];
	hitCount = TraceTransport(0, start, traceDir, height + 4.0f, hits, nrm);
	if (!hitCount || hitCount == -1)
		return false;

	sun = options.sunDir;
	sunScale = ClampFloatA(DotProduct(normal, sun), 0.0f, 1.0f);
	color[0] = 0.0f;
	color[1] = 0.0f;
	color[2] = 0.0f;
	*alpha = 0.0f;
	for (hitIndex = 0; hitIndex < hitCount; hitIndex++)
	{
#line 58
		radAssert(hits[hitIndex].sample, s_assertDisable_sample);
		radAssert(hits[hitIndex].sample->vars, s_assertDisable_vars);
		Lighting_SampleColor(hits[hitIndex].sample, sampleColor);
		VectorMA(color, hits[hitIndex].weight, sampleColor, color);
		for (t = 0; t != 2; t++)
		{
			for (s = 0; s < 2; s++)
				*alpha += hits[hitIndex].sample->vars->subValue[t * 2 + s] * hits[hitIndex].weight;
		}
	}
	*alpha *= 0.25f;
	*alpha = ClampFloatA(Lighting_LinearToGamma(*alpha) * sunScale, 0.0f, 1.0f);
	color[0] = ClampFloatA(Lighting_LinearToGamma(color[0]), 0.0f, 1.0f);
	color[1] = ClampFloatA(Lighting_LinearToGamma(color[1]), 0.0f, 1.0f);
	color[2] = ClampFloatA(Lighting_LinearToGamma(color[2]), 0.0f, 1.0f);
	return true;
}

static GroundLight_t *groundLights;

// CoD4 groundlight.cpp GroundLight_Format; inlined, but its literal lands before "gndLt" as in retail
static void GroundLight_Format(const float *color, char *value, int size, float scale)
{
	int r;
	int g;
	int b;
	int a;

	r = Lighting_ColorToByte(color[0]);
	g = Lighting_ColorToByte(color[1]);
	b = Lighting_ColorToByte(color[2]);
	a = Lighting_ColorToByte(scale);
	Com_sprintf(value, size, "%02x%02x%02x%02x", r, g, b, a);
}

void GroundLight_LightModels()
{
	GroundLight_t *gl;
	float color[3];
	float alpha;
	char value[16];

	for (gl = groundLights; gl; gl = groundLights)
	{
		if (GroundLight_Compute(gl->origin, gl->height, gl->dir, color, &alpha))
		{
			GroundLight_Format(color, value, sizeof(value), alpha);
			SetKeyValue(gl->ent, "gndLt", value);
		}
		groundLights = gl->next;
		delete gl;
	}
}

void GroundLight_Add(MapEntity_t *ent, const float *origin, float height, const float *dir)
{
	GroundLight_t *gl;

	gl = new GroundLight_t;
	gl->ent = ent;
	gl->origin[0] = origin[0];
	gl->origin[1] = origin[1];
	gl->origin[2] = origin[2];
	gl->dir[0] = dir[0];
	gl->dir[1] = dir[1];
	gl->dir[2] = dir[2];
	gl->height = height;
	gl->next = groundLights;
	groundLights = gl;
}
