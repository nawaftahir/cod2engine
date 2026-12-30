#include "r_local.h"
#include "r_light.h"
#include "gfx.h"

GfxLightDef *R_LoadLightDef(const char *name);

struct LightGlobals
{
	int defCount;
	GfxLightDef *defs[64];
};
static LightGlobals lightGlob;


GfxLightDef *R_RegisterLightDef(const char *name)
{
	GfxLightDef *def;
	int defIndex;

	for (;;)
	{
#line 26
		assert( name );
		for (defIndex = 0; defIndex < lightGlob.defCount; ++defIndex)
		{

			assert( lightGlob.defs[defIndex] );
			assert( lightGlob.defs[defIndex]->name );
			if (!stricmp(name, lightGlob.defs[defIndex]->name))
				return lightGlob.defs[defIndex];
		}
		if (lightGlob.defCount == 64)
		{
			ri.Printf(0, "Loaded light defs:\n");
			for (defIndex = 0; defIndex < lightGlob.defCount; ++defIndex)
				ri.Printf(0, "  %s\n", lightGlob.defs[defIndex]->name);
			R_Error(ERR_DROP, "Can't load light def %s; %i unique light defs already loaded", lightGlob.defCount);
		}
		def = R_LoadLightDef(name);
		if (def)
			break;
		if (!stricmp(name, "light_dynamic"))
			R_Error(ERR_DROP, "Can't load the default light def '%s'", name);
		name = "light_dynamic";
	}
	lightGlob.defs[lightGlob.defCount] = def;
	++lightGlob.defCount;
	return def;
}










void R_InitLightDefs()
{
	assert( lightGlob.defCount == 0 );
	rgp.dlightDef = R_RegisterLightDef("light_dynamic");
}

void R_ShutdownLightDefs()
{
	lightGlob.defCount = 0;
}

extern const dvar_t *r_dlightLimit;
const vec_t *R_BoundsForDrawSurf(const GfxDrawSurf *surf);
extern "C" float PointToBoxDistSq(const vec3_t pt, const vec3_t mins, const vec3_t maxs);













static void R_AddPointLightSurfaces(const vec_t *origin, float radius, const GfxDrawSurf *drawSurfs, int drawSurfCount) // original name unknown
{
	const GfxDrawSurf *drawSurf;
	const vec_t *bounds;
	float radiusSq;
	int surfIndex;

	radiusSq = radius * radius;
	for (surfIndex = drawSurfCount - 1; surfIndex >= 0; --surfIndex)
	{
		drawSurf = &drawSurfs[surfIndex];
		bounds = R_BoundsForDrawSurf(drawSurf);
		if (!bounds)
			continue;
		if (PointToBoxDistSq(origin, bounds, bounds + 3) > radiusSq)
			continue;
		scene.drawSurfs[scene.drawSurfCount] = *drawSurf;
#line 112
		assert( frontEndDataOut->drawSurfCount < ARRAY_COUNT( frontEndDataOut->drawSurfs ) );
		assert( &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount] == &scene.drawSurfs[scene.drawSurfCount] );
		++scene.drawSurfCount;
		++frontEndDataOut->drawSurfCount;
	}
}

static bool R_LightImportanceGreaterEqual(const GfxLight *light0, const GfxLight *light1)
{
	float radiusSq[2];
	float distSq[2];
	float radius0;
	float radius1;

	radius0 = light0->position[3];
	radiusSq[0] = radius0 * radius0;
	radius1 = light1->position[3];
	radiusSq[1] = radius1 * radius1;
	distSq[0] = Vec3DistanceSq(light0->position, rg.viewOrg);
	distSq[1] = Vec3DistanceSq(light1->position, rg.viewOrg);
	return distSq[1] * radiusSq[0] >= distSq[0] * radiusSq[1];
}

static void R_MostImportantLights(const GfxLight **lights, int lightCount, int keepCount)
{
	const GfxLight *pivot;
	const GfxLight *swap;
	int top;
	int bot;

#line 143
	assert( lightCount > keepCount );
	assert( keepCount >= 1 );
	for (;;)
	{
		bot = 0;
		top = lightCount;
		pivot = lights[0];
		for (;;)
		{
			do
				++bot;
			while (bot < top && R_LightImportanceGreaterEqual(lights[bot], pivot));
			do
				--top;
			while (top >= bot && R_LightImportanceGreaterEqual(pivot, lights[top]));
			if (bot > top)
				break;
			swap = lights[bot];
			lights[bot] = lights[top];
			lights[top] = swap;
		}











		sanity( bot == top + 1 );
		if (bot == lightCount)
		{
			swap = lights[0];
			lights[0] = lights[top];
			lights[top] = swap;
			--bot;
		}
		if (bot == keepCount)
			return;
		if (bot < keepCount)
		{
			lights += bot;
			lightCount -= bot;
			keepCount -= bot;
		}
		else
		{
			lightCount = bot;
		}
	}
}







int R_GetPointLightPartitions(const GfxDrawSurf *drawSurfs, int drawSurfCount, PointLightPartition *partitions, int partitionLimit)
{
	const GfxLight *visibleLights[32];
	PointLightPartition *partition;
	int visibleCount;
	int lightIndex;
	int partitionCount;

#line 214
	sanityInt( scene.dlightCount <= ARRAY_COUNT(visibleLights), scene.dlightCount );
	visibleCount = 0;
	for (lightIndex = 0; lightIndex < scene.dlightCount; ++lightIndex)
	{
		if (scene.dlightCulled[lightIndex])
			continue;

		sanityInt( visibleCount <= ARRAY_COUNT(visibleLights), visibleCount );
		visibleLights[visibleCount] = &scene.dlights[lightIndex];
		++visibleCount;
	}
	if (r_dlightLimit->current.integer < partitionLimit)
		partitionLimit = r_dlightLimit->current.integer;
	if (visibleCount > partitionLimit)
	{
		R_MostImportantLights(visibleLights, visibleCount, partitionLimit);
		visibleCount = partitionLimit;
	}
	partitionCount = 0;
	for (lightIndex = 0; lightIndex < visibleCount; ++lightIndex)
	{
		partition = &partitions[partitionCount];
		partition->light = visibleLights[lightIndex];
		partition->firstDrawSurf = scene.drawSurfCount;
		R_AddPointLightSurfaces(partition->light->position, partition->light->position[3], drawSurfs, drawSurfCount);
		partition->drawSurfCount = scene.drawSurfCount - partition->firstDrawSurf;
		if (partition->drawSurfCount)
			++partitionCount;
	}
	return partitionCount;
}

int marker_r_light;
