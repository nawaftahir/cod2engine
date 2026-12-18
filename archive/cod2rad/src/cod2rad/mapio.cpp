#include "mapio.h"
#include "cmdline.h"
#include "geometry.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

void Geo_AddModel(const BspTriSoup_t *surf, int modelIndex, const orientation_t *orient);

struct XModel;
XModel *XModelPrecache(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int));
struct PlatformEntry_s { int platformId; const char *name; int bigEndian; };
extern const PlatformEntry_s *targetPlatform;
extern "C" int numShaders;
extern "C" int WriteBSPFile(const char *filename, int swapFlag);
extern "C" void LoadBSPFile(char *filename);
extern "C" void ParseEntities(void);
extern void FUN_0040a2e0();
void Lighting_AllocLightmaps();
void Lighting_WriteLightmaps();
extern "C" void UnparseEntities(void);
extern "C" char *GetPolyFileExtension();
void FUN_00413a80(const char *name);
void StripExtension(char *path);
void ModelCollision_AddStaticModel(XModel *xmodel, const float *scale, const orientation_t *orient, float *outCenter, float *outBoxHeight);
extern void LightGrid_AddStaticModelOrigin(const float *origin);
extern void GroundLight_Add(MapEntity_t *ent, const float *origin, float height, const float *dir);
#include "pointlights.h"
#include "lighting.h"

// assert flags are function statics (retail .bss order)


static float ScaleToMax(float *c)
{
	float max = c[0];

	if (max < c[1])
		max = c[1];
	if (max < c[2])
		max = c[2];
	if (max != 0.0f)
	{
		float scale = 1.0f / max;

		c[0] *= scale;
		c[1] *= scale;
		c[2] *= scale;
	}
	return max;
}

static const char *ValueForKey(const MapEntity_t *ent, const char *key)
{ static char s_mio_ent = 0; static char s_mio_key = 0;
	const MapEpair_t *ep;

#line 45
	radAssert(ent, s_mio_ent);
#line 46
	radAssert(key, s_mio_key);

	for (ep = ent->epairs; ep; ep = ep->next)
	{
		if (!stricmp(ep->key, key))
			return ep->value;
	}
	return 0;
}

static bool GetVectorForKey(const MapEntity_t *ent, const char *key, float *out)
{
	const char *value = ValueForKey(ent, key);

	if (!value)
		return false;
	if (sscanf(value, "%g %g %g", &out[0], &out[1], &out[2]) == 3)
		return true;
	if (sscanf(value, "%g, %g, %g", &out[0], &out[1], &out[2]) == 3)
		return true;
	if (sscanf(value, "( %g %g %g )", &out[0], &out[1], &out[2]) == 3)
		return true;
	if (sscanf(value, "( %g, %g, %g )", &out[0], &out[1], &out[2]) == 3)
		return true;
	Warning(2, "key '%s' has value '%s' which is not a vector\n", key, value);
	return false;
}

static float FloatForKey(const MapEntity_t *ent, const char *key)
{
	const char *value = ValueForKey(ent, key);

	if (!value)
		return 0.0f;
	return (float)atof(value);
}

static MapEntity_t *FindEntity(const char *value, const char *key)
{
	int i;

	for (i = 0; i < num_entities; i++)
	{
		MapEntity_t *ent = &entities[i];
		const char *found = ValueForKey(ent, key);

		if (found && !stricmp(value, found))
			return ent;
	}
	return 0;
}

static int IntForKey(const MapEntity_t *ent, const char *key)
{
	const char *value = ValueForKey(ent, key);

	if (!value)
		return 0;
	return atoi(value);
}

static void GetOrientation(orientation_t *orient, const MapEntity_t *ent)
{
	vec3_t angles;

	if (!GetVectorForKey(ent, "origin", orient->origin))
	{
		orient->origin[0] = 0.0f;
		orient->origin[1] = 0.0f;
		orient->origin[2] = 0.0f;
	}
	if (!GetVectorForKey(ent, "angles", angles))
	{
		angles[0] = 0.0f;
		angles[1] = 0.0f;
		angles[2] = 0.0f;
	}
	AnglesToAxis(angles, orient->axis);
}

static void AddModelSurfaces(int modelIndex, const MapEntity_t *ent)
{
	orientation_t orient;
	const MapBspModel_t *model;
	int i;

	if (modelIndex < 0)
		return;
	if (modelIndex >= nummodels)
	{
		Warning(1, "ignoring bad model index %i\n", modelIndex);
		return;
	}
	GetOrientation(&orient, ent);
	model = &dmodels[modelIndex];
	for (i = 0; i < model->numTriSoups; i++)
		Geo_AddModel(&diskTriangleSoups[model->firstTriSoup + i], modelIndex, &orient);
}

static void OverrideOption(const MapEntity_t *ent, const char *name, float *option, char fromCmd, float min, float max)
{
	const char *value;

	if (fromCmd)
	{
		Print("\nusing command line %s %g\n\n", name, *option);
		return;
	}
	value = ValueForKey(ent, name);
	if (!value)
	{
		Print("\nusing default %s %g\n\n", name, *option);
		return;
	}
	*option = (float)atof(value);
	if (*option < min)
	{
		Print("map %s clamped from %g to %g\n\n", name, *option, min);
		*option = min;
		return;
	}
	if (*option > max)
	{
		Print("map %s clamped from %g to %g\n\n", name, *option, max);
		*option = max;
		return;
	}
	Print("\nusing map bounceFraction %g\n\n", options.bounceFraction);
}


static void AddWorldspawn(MapEntity_t *ent)
{
	vec3_t sunColor, diffuseColor, tint, sunDir;
	float sunlight, diffuseFraction, ambient, direct, diffuse;
	int i;

	OverrideOption(ent, "bounceFraction", &options.bounceFraction, options.bounceFractionSet, 0.0f, 0.9f);
	OverrideOption(ent, "contrastGain", &options.contrastGain, options.contrastGainSet, 0.0f, 1.0f);
	sunlight = FloatForKey(ent, "sunlight");
	if (GetVectorForKey(ent, "suncolor", sunColor))
		ScaleToMax(sunColor);
	else
	{
		sunColor[0] = 0.0f;
		sunColor[1] = 0.0f;
		sunColor[2] = 0.0f;
	}
	diffuseFraction = FloatForKey(ent, "diffusefraction");
	if (GetVectorForKey(ent, "sundiffusecolor", diffuseColor))
		ScaleToMax(diffuseColor);
	else
	{
		diffuseColor[0] = 0.0f;
		diffuseColor[1] = 0.0f;
		diffuseColor[2] = 0.0f;
	}
	ambient = FloatForKey(ent, "ambient");
	if (GetVectorForKey(ent, "_color", tint))
		ScaleToMax(tint);
	else
	{
		tint[0] = 0.0f;
		tint[1] = 0.0f;
		tint[2] = 0.0f;
	}
	diffuse = (sunlight - ambient) * (1.0f - diffuseFraction);
	direct = diffuseFraction * (sunlight - ambient);
	for (i = 0; i < 3; i++)
	{
		float amb = ambient * tint[i];
		float dir = direct * diffuseColor[i];
		float sun = diffuse * sunColor[i];

		options.pad4c[i] = Lighting_GammaToLinear(amb);
		if (dir + sun == 0.0f)
		{
			options.sunDiffuse[i] = 0.0f;
			options.sunColor[i] = 0.0f;
		}
		else
		{
			float lit = dir + sun + amb;

			options.sunDiffuse[i] = (Lighting_GammaToLinear(lit) - options.pad4c[i]) * dir / (dir + sun);
			options.sunColor[i] = (Lighting_GammaToLinear(lit) - options.pad4c[i]) * sun / (dir + sun);
		}
	}
	if (GetVectorForKey(ent, "sundirection", sunDir))
		AngleVectors(sunDir, options.sunDir, 0, 0);
	ent->origin[0] = 0.0f;
	ent->origin[1] = 0.0f;
	ent->origin[2] = 0.0f;
	AddModelSurfaces(0, ent);
}

static void AddBrushModel(const MapEntity_t *ent, const char *model)
{
	int modelIndex = atoi(model + 1);

	if (modelIndex <= 0)
	{
		Warning(1, "Entity %i has bad brush model %s\n", ent - entities, model);
		return;
	}
	AddModelSurfaces(modelIndex, ent);
}

static void *AllocModelMemory(int size)
{
	void *mem = operator new(size);

	memset(mem, 0, size);
	return mem;
}

static void AddStaticModel(const MapEntity_t *ent)
{
	char name[128];
	orientation_t orient;
	float scaleVec[3], v[3], out;
	const char *model;
	XModel *xmodel;
	float scale;

	if (IntForKey(ent, "spawnflags") & 2)
		return;
	model = ValueForKey(ent, "model");
	if (!model)
		return;
	if (!strnicmp(model, "xmodel", 6) && (model[6] == '/' || model[6] == '\\'))
	{
		const char *base = model + 7;

		strcpy(name, "shadow_");
		strcat(name, base);
		xmodel = XModelPrecache(name, AllocModelMemory, AllocModelMemory);
		if (!xmodel)
			xmodel = XModelPrecache(base, AllocModelMemory, AllocModelMemory);
		if (!xmodel)
		{
			Warning(1, "failed to load misc_model '%s'\n", model);
			return;
		}
		GetOrientation(&orient, ent);
		scale = FloatForKey(ent, "modelscale");
		if (scale == 0.0f)
			scale = 1.0f;
		scaleVec[0] = scale;
		scaleVec[1] = scale;
		scaleVec[2] = scale;
		out = 10.0f;
		ModelCollision_AddStaticModel(xmodel, scaleVec, &orient, v, &out);
		LightGrid_AddStaticModelOrigin(v);
		LightGrid_AddStaticModelOrigin(orient.origin);
		GroundLight_Add((MapEntity_t *)ent, v, out, orient.axis[2]);
	}
}

static void AddLight(const MapEntity_t *ent)
{
	vec3_t origin, color, target, dir;
	const char *def;
	float radius, intensity, cosOuter, cosInner, len, fov;
	const char *targetName;
	MapEntity_t *t;
	const char *s;

	if (!GetVectorForKey(ent, "origin", origin))
		return;
	def = ValueForKey(ent, "def");
	if (!def || !*def)
		def = "light_point_linear";
	s = ValueForKey(ent, "radius");
	if (s)
		radius = (float)atof(s);
	else
		radius = 0.0f;
	if (radius == 0.0f)
	{
		Warning(1, "WARNING: ignoring light at (%.0f %.0f %.0f): no 'radius' key\n", origin[0], origin[1], origin[2]);
		return;
	}
	if (!GetVectorForKey(ent, "_color", color))
	{
		Warning(1, "WARNING: ignoring light at (%.0f %.0f %.0f): no '_color' key\n", origin[0], origin[1], origin[2]);
		return;
	}
	s = ValueForKey(ent, "intensity");
	if (!s || (intensity = (float)atof(s)) <= 0.0f)
		intensity = 1.0f;
	ScaleToMax(color);
	color[0] *= intensity;
	color[1] *= intensity;
	color[2] *= intensity;
	targetName = ValueForKey(ent, "target");
	if (!targetName)
	{
		PointLight_AddOmni(origin, radius, color, def);
		return;
	}
	t = FindEntity(targetName, "targetname");
	if (!t)
	{
		Warning(1, "WARNING: ignoring spotlight at (%.0f %.0f %.0f): target entity '%s' not found\n", origin[0], origin[1], origin[2], targetName);
		return;
	}
	if (GetVectorForKey(t, "origin", target))
	{
		dir[0] = origin[0] - target[0];
		dir[1] = origin[1] - target[1];
		dir[2] = origin[2] - target[2];
		len = Vec3Normalize(dir);
		fov = FloatForKey(ent, "fov_outer");
		if (fov == 0.0f)
			cosOuter = len / sqrtf(len * len + 4096.0f);
		else
			cosOuter = cosf((float)(fov * 0.017453292f) * 0.5f);
		cosInner = cosf((float)(FloatForKey(ent, "fov_inner") * 0.017453292f) * 0.5f);
		if (cosInner < cosOuter)
		{
			Warning(1, "WARNING: ignoring spotlight at (%.0f %.0f %.0f): fov_inner > fov_outer\n", origin[0], origin[1], origin[2]);
			return;
		}
		PointLight_AddSpot(origin, radius, color, def, dir, cosOuter, cosInner, IntForKey(ent, "exponent"));
	}
}

static void AddEntity(const MapEntity_t *ent)
{ static char s_mio_classname = 0;
	const char *classname = ValueForKey(ent, "classname");
	const char *model;

#line 423
	radAssert(classname, s_mio_classname);

	if (!stricmp(classname, "worldspawn"))
	{
		AddWorldspawn((MapEntity_t *)ent);
		return;
	}
	if (!stricmp(classname, "misc_model"))
	{
		AddStaticModel(ent);
		return;
	}
	if (!stricmp(classname, "light"))
	{
		AddLight(ent);
		return;
	}
	model = ValueForKey(ent, "model");
	if (model && model[0] == '*')
		AddBrushModel(ent, model);
}

static void WarnMissingMaterials()
{
	int i;

	for (i = 0; i < numShaders; i++)
	{
		if (strcmp(dshaders[i].name, "noshader") && !LoadMaterial(dshaders[i].name))
			Warning(1, "couldn't load material '%s'\n", dshaders[i].name);
	}
}

bool LoadMapFile(char *mapName)
{
	int i;

	LoadBSPFile(mapName);
	ParseEntities();
	FUN_0040a2e0();
	WarnMissingMaterials();
	for (i = 0; i < num_entities; i++)
		AddEntity(&entities[i]);
	Lighting_AllocLightmaps();
	FUN_00413a80(mapName);
	return true;
}

int WriteMapFile(const char *mapName)
{
	Lighting_WriteLightmaps();
	UnparseEntities();
	return WriteBSPFile(mapName, targetPlatform->bigEndian);
}
