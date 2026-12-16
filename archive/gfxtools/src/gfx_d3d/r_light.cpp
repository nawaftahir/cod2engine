// Light definition loading and registry.
#include "r_local.h"
#include "r_light.h"
#include "gfx.h"

GfxLightDef *R_LoadLightDef(const char *name);

// Retail 101d7eb0: one count followed by64 definition pointers.
struct LightGlobals
{
	int defCount;
	GfxLightDef *defs[64];
};
static LightGlobals lightGlob = { 0 };



// Retail 10014c60/243: fallback is the registered default, not a missing-name alias.
GfxLightDef *R_RegisterLightDef(const char *name)
{
	GfxLightDef *def;
	int defIndex;

	for (;;)
	{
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









// Retail 10014d60/18 (Mac name); retail inlines it into R_InitSystems and keeps an uncalled copy.
void R_InitLightDefs()
{
	assert( lightGlob.defCount == 0 );
	rgp.dlightDef = R_RegisterLightDef("light_dynamic");
}

void R_ShutdownLightDefs()
{
	lightGlob.defCount = 0;
}

// Retail, in 10013080: the definition pointers are not cleared here.

// Point-light scene gathering.
extern const dvar_t *r_dlightLimit;
const vec_t *R_BoundsForDrawSurf(const GfxDrawSurf *surf);
float PointToBoxDistSq(const vec3_t point, const vec3_t mins, const vec3_t maxs);














// Retail 10014d90/184: walk the original surfaces backwards and append hits.
static void R_AddPointLightSurfaces(const vec_t *origin, float radius, const GfxDrawSurf *drawSurfs, int drawSurfCount)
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
		assert( frontEndDataOut->drawSurfCount < ARRAY_COUNT( frontEndDataOut->drawSurfs ) );
		assert( &frontEndDataOut->drawSurfs[frontEndDataOut->drawSurfCount] == &scene.drawSurfs[scene.drawSurfCount] );
		++scene.drawSurfCount;
		++frontEndDataOut->drawSurfCount;
	}
}

// Retail 10014e50/212: ordered ties compare true, unordered values false.
static int R_LightImportanceGreaterEqual(const GfxLight *light0, const GfxLight *light1)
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
// Retail 10014f30/131: partition the chosen prefix without sorting all lights.
static void R_MostImportantLights(const GfxLight **lights, int lightCount, int keepCount)
{
	const GfxLight *pivot;
	const GfxLight *swap;
	int top;
	int bot;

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








// Retail 10014fc0/193: only nonempty light partitions occupy output slots.
int R_GetPointLightPartitions(const GfxDrawSurf *drawSurfs, int drawSurfCount, PointLightPartition *partitions, int maxPartitions)
{
	const GfxLight *visibleLights[32];
	PointLightPartition *partition;
	int visibleCount;
	int lightIndex;
	int partitionCount;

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
	if (r_dlightLimit->current.integer < maxPartitions)
		maxPartitions = r_dlightLimit->current.integer;
	if (visibleCount > maxPartitions)
	{
		R_MostImportantLights(visibleLights, visibleCount, maxPartitions);
		visibleCount = maxPartitions;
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
