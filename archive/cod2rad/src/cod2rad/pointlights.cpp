#include "pointlights.h"
#include "cmdline.h"
#include "geometry.h"
#include "lighting.h"
#include "modelcollision.h"
#include <windows.h>

extern "C" int stricmp(const char *a, const char *b);
extern "C" char *strdup(const char *s);

#define POINTLIGHT_MAX 0x800
#define POINTLIGHT_MAX_DEFS 64

// r_rad_local.h layout (gfx_d3d/r_light_load_obj.cpp fills it)
struct GfxRawImage
{
	char name[64];
	int blendMode;
	bool hasAlpha;
	int width;
	int height;
	unsigned char *pixels;
};

// retail: 0xb0 bytes
struct PointLightDef_t
{
	char *name;
	int type;
	GfxRawImage cookie;
	GfxRawImage attenuation;
};

// retail: 0x44 bytes
struct PointLight_t
{
	float origin[3];
	float radius;
	float falloffScale;
	float color[3];
	PointLightDef_t *def;
	char isSpot;
	float spotDir[3];
	float cosCutoff;
	float coneScale;
	float coneBias;
	int exponent;
};


struct PointLightGlob_t
{
	int defCount;
	PointLightDef_t defs[POINTLIGHT_MAX_DEFS];
	int lightCount;
	PointLight_t lights[POINTLIGHT_MAX];
};






// zero-initialized
PointLightGlob_t pointLightGlob = { 0 };

bool R_LoadLightDef(const char *name, int *type, GfxRawImage *attenuation, GfxRawImage *cookie);

static PointLightDef_t *PointLight_FindDef(const char *name)
{
	PointLightDef_t *def;
	int i;

	for (i = 0; i < pointLightGlob.defCount; i++)
	{
		def = &pointLightGlob.defs[i];
		if (!stricmp(def->name, name))
			return def;
	}

	if (pointLightGlob.defCount == POINTLIGHT_MAX_DEFS)
		Error("More than %i lightDefs used by all lights combined; can't load '%s'\n", POINTLIGHT_MAX_DEFS, name);

	def = &pointLightGlob.defs[pointLightGlob.defCount];

	if (!R_LoadLightDef(name, &def->type, &def->attenuation, &def->cookie))
		Error("Couldn't get light def images for '%s'\n", name);

	if (def->attenuation.height != 1)
		Error("Falloff image %s in light def %s has dimensions %ix%i; height should be 1\n", def->attenuation.name, name, def->attenuation.width, def->attenuation.height);

	def->name = strdup(name);
	pointLightGlob.defCount++;
	return def;
}

static PointLight_t *PointLight_Add(const float *origin, float radius, const float *color, const char *defName)
{
	PointLight_t *light;

	if (pointLightGlob.lightCount == POINTLIGHT_MAX)
		Error("More than %i lights in map", pointLightGlob.lightCount);

	light = &pointLightGlob.lights[pointLightGlob.lightCount];

	light->def = PointLight_FindDef(defName);
	if (!light->def)
		return NULL;

	light->origin[0] = origin[0];
	light->origin[1] = origin[1];
	light->origin[2] = origin[2];
	light->radius = radius;
	light->falloffScale = (float)light->def->attenuation.width / radius;
	float *c = light->color;
	c[0] = color[0];
	c[1] = color[1];
	c[2] = color[2];
	Lighting_Vec3GammaToLinear(c);
	light->isSpot = 0;
	pointLightGlob.lightCount++;
	return light;
}

void PointLight_AddOmni(float *origin, float radius, float *color, const char *defName)
{
	PointLight_Add(origin, radius, color, defName);
}

void PointLight_AddSpot(float *origin, float radius, float *color, const char *defName, float *dir, float cosOuter, float cosInner, int exponent)
{
	PointLight_t *light = PointLight_Add(origin, radius, color, defName);
	float coneScale;

	if (!light)
		return;

	light->isSpot = 1;
	VectorCopy(dir, light->spotDir);


	light->cosCutoff = cosOuter;
	coneScale = 1.0f / (cosInner - cosOuter);
	light->coneScale = coneScale;
	light->exponent = exponent;
	light->coneBias = -(cosOuter * coneScale);
}

int PointLight_Count()
{
	return pointLightGlob.lightCount;
}

int PointLight_Sample(int thread, int lightIndex, const float *pos, const float *normal, float *outDir, float *outColor, float *outWeight)
{
	static char fIndex = 0, fDef = 0, fType = 0;
	PointLight_t *light;
	float delta[3], start[3];
	float color[3], s, distSq, radiusSq, dist, invDist, facing, cone, falloff, coneAttn, t;
	int index, result, i;
	const unsigned char *cur;
	const unsigned char *next;

#line 149
	radAssertMsg((lightIndex >= 0 && lightIndex < pointLightGlob.lightCount), fIndex, "(lightIndex) = %i", lightIndex);

	light = &pointLightGlob.lights[lightIndex];

#line 152
	radAssert(light->def, fDef);
#line 153
	radAssertMsg((light->def->type == GFX_LIGHT_TYPE_POINT), fType, "(light->def->type) = %i", light->def->type);

	VectorSubtract(light->origin, pos, delta);


	distSq = DotProduct(delta, delta);
	radiusSq = light->radius * light->radius;
	if (distSq > radiusSq)
		return 0;

	dist = (float)sqrt(distSq);
	falloff = light->falloffScale * dist - 0.5f;
	index = I_ffloor(falloff);
	if (index == light->def->attenuation.width - 1)
		return 0;

	if (dist < 0.001f)
	{
		outDir[0] = 0.0f;
		outDir[1] = 0.0f;
		outDir[2] = 0.0f;
		if (outWeight)
			*outWeight = 1.0f;
		coneAttn = 1.0f;
		result = 2;
	}
	else
	{
		invDist = 1.0f / dist;
		VectorScale(delta, invDist, outDir);

		if (normal)
		{
			facing = normal[0] * outDir[0] + normal[1] * outDir[1] + normal[2] * outDir[2];
			if (facing < 0.0f)
				return 0;
			if (outWeight)
				*outWeight = facing;
		}

		coneAttn = 1.0f;
		if (light->isSpot)
		{
			cone = DotProduct(light->spotDir, outDir);
			if (cone <= light->cosCutoff)
				return 0;
			cone = cone * light->coneScale + light->coneBias;
			if (cone < 1.0f)
			{
				for (i = 0; i < light->exponent; i++)
					coneAttn = coneAttn * cone;
			}
		}

		start[0] = outDir[0] * 0.125f + pos[0];
		start[1] = outDir[1] * 0.125f + pos[1];
		start[2] = outDir[2] * 0.125f + pos[2];

		if (!FUN_0040a260(thread, start, light->origin))
			return 0;
		if (normal && ModelCollision_TraceLine(start, light->origin))
			return 0;
		result = 1;
	}

	if (index < 0)
	{
		cur = light->def->attenuation.pixels;
		color[0] = cur[0] * (1.0f / 255.0f);
		color[1] = cur[1] * (1.0f / 255.0f);
		color[2] = cur[2] * (1.0f / 255.0f);
	}
	else
	{
		t = falloff - index;
		color[0] = (light->def->attenuation.pixels[index * 4 + 4] * t + light->def->attenuation.pixels[index * 4 + 0] * (1.0f - t)) * (1.0f / 255.0f);
		color[1] = (light->def->attenuation.pixels[index * 4 + 5] * t + light->def->attenuation.pixels[index * 4 + 1] * (1.0f - t)) * (1.0f / 255.0f);
		color[2] = (light->def->attenuation.pixels[index * 4 + 6] * t + light->def->attenuation.pixels[index * 4 + 2] * (1.0f - t)) * (1.0f / 255.0f);
	}

	Vec3Mul(color, light->color, outColor);
	outColor[0] = coneAttn * outColor[0];
	outColor[1] = coneAttn * outColor[1];
	outColor[2] = coneAttn * outColor[2];
	return result;
}
