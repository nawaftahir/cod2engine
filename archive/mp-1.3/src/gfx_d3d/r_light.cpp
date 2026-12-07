// Light definition loading and registry.
#include "r_local.h"
#include "r_light.h"
#include "gfx.h"

GfxLightDef *R_LoadLightDef(const char *name);

// Retail 101d7eb0: one count followed by64 definition pointers.
struct LightGlobals
{
    int count;
    GfxLightDef *defs[64];
};
static LightGlobals lightGlobals;
typedef char lightGlobalsLayoutCheck[(sizeof(LightGlobals) == 260 &&
    offsetof(LightGlobals, defs) == 4) ? 1 : -1];

// Retail 10014c60/243: fallback is the registered default, not a missing-name alias.
GfxLightDef *R_RegisterLightDef(const char *name)
{
    for (;;)
    {
        for (int index = 0; index < lightGlobals.count; ++index)
            if (!stricmp(name, lightGlobals.defs[index]->name))
                return lightGlobals.defs[index];
        if (lightGlobals.count == 64)
        {
            ri.Printf(0, "Loaded light defs:\n");
            for (int index = 0; index < lightGlobals.count; ++index)
                ri.Printf(0, "  %s\n", lightGlobals.defs[index]->name);
            // Retail original call omits the name argument required by its format.
            R_Error(ERR_DROP, "Can't load light def %s; %i unique light defs already loaded", lightGlobals.count);
        }
        GfxLightDef *definition = R_LoadLightDef(name);
        if (definition)
        {
            lightGlobals.defs[lightGlobals.count] = definition;
            ++lightGlobals.count;
            return definition;
        }
        if (!stricmp(name, "light_dynamic"))
            R_Error(ERR_DROP, "Can't load the default light def '%s'", name);
        name = "light_dynamic";
    }
}

// Retail 10014d60/18 (Mac name); retail inlines it into R_InitSystems and keeps an uncalled copy.
void R_InitLightDefs()
{
    rgp.dlightDef = R_RegisterLightDef("light_dynamic");
}

// Retail, in 10013080: the definition pointers are not cleared here.
void R_ShutdownLightDefs()
{
    lightGlobals.count = 0;
}

// Point-light scene gathering.
#pragma optimize("p", on)
extern const dvar_t *r_dlightLimit;
const vec_t *R_BoundsForDrawSurf(const GfxDrawSurf *surf);
float PointToBoxDistSq(const vec3_t point, const vec3_t mins, const vec3_t maxs);

// Retail 10014d90/184: walk the original surfaces backwards and append hits.
void R_AddPointLightSurfaces(const vec_t *origin, float radius,
    const GfxDrawSurf *drawSurfs, int drawSurfCount)
{
    float radiusSq = radius * radius;
    for (int i = drawSurfCount - 1; i >= 0; --i)
    {
        const GfxDrawSurf *surf = &drawSurfs[i];
        const vec_t *bounds = R_BoundsForDrawSurf(surf);
        if (bounds && !(PointToBoxDistSq(origin, bounds, bounds + 3) > radiusSq))
        {
            scene.drawSurfs[scene.drawSurfCount] = *surf;
            ++scene.drawSurfCount;
            ++frontEndDataOut->drawSurfCount;
        }
    }
}

// Retail 10014e50/212: ordered ties compare true, unordered values false.
static Bool R_LightImportanceGreaterEqual(const GfxLight *b, const GfxLight *a)
{
    float radiusSq[2];
    float distSq[2];
    float diff[3];
    // stand-in: the memcpy orders the second radius load after the first square
    float r = b->position[3];
    radiusSq[0] = r * r;
    memcpy(&r, &a->position[3], 4);
    radiusSq[1] = r * r;
    diff[0] = rg.viewOrg[0] - b->position[0];
    diff[1] = rg.viewOrg[1] - b->position[1];
    diff[2] = rg.viewOrg[2] - b->position[2];
    distSq[0] = diff[0] * diff[0] + diff[1] * diff[1] + diff[2] * diff[2];
    distSq[1] = Vec3DistanceSq(a->position, rg.viewOrg);
    return distSq[1] * radiusSq[0] >= distSq[0] * radiusSq[1] ? 1 : 0;
}

// Retail 10014f30/131: partition the chosen prefix without sorting all lights.
static void R_MostImportantLights(const GfxLight **lights, int count, int wanted)
{
    for (;;)
    {
        int hi = count;
        const GfxLight *pivot = lights[0];
        int lo = 0;
        for (;;)
        {
            do { ++lo; } while (lo < hi && R_LightImportanceGreaterEqual(lights[lo], pivot));
            do { --hi; } while (hi >= lo && R_LightImportanceGreaterEqual(pivot, lights[hi]));
            if (lo > hi)
                break;
            const GfxLight *swap = lights[lo];
            lights[lo] = lights[hi];
            lights[hi] = swap;
        }
        if (lo == count)
        {
            const GfxLight *swap = lights[0];
            lights[0] = lights[hi];
            lights[hi] = swap;
            --lo;
        }
        if (lo == wanted)
            return;
        if (lo < wanted)
        {
            lights += lo;
            count -= lo;
            wanted -= lo;
        }
        else
            count = lo;
    }
}

// Retail 10014fc0/193: only nonempty light partitions occupy output slots.
int R_GetPointLightPartitions(const GfxDrawSurf *drawSurfs, int drawSurfCount,
    PointLightPartition *partitions, int maxPartitions)
{
    const GfxLight *lights[32];
    int count = 0;
    for (int i = 0; i < scene.dlightCount; ++i)
        if (!scene.dlightCulled[i])
            lights[count++] = &scene.dlights[i];
    if (r_dlightLimit->current.integer < maxPartitions)
        maxPartitions = r_dlightLimit->current.integer;
    if (count > maxPartitions)
    {
        R_MostImportantLights(lights, count, maxPartitions);
        count = maxPartitions;
    }
    int partitionCount = 0;
    for (int i = 0; i < count; ++i)
    {
        PointLightPartition *partition = &partitions[partitionCount];
        partition->light = lights[i];
        partition->firstDrawSurf = scene.drawSurfCount;
        R_AddPointLightSurfaces(lights[i]->position, lights[i]->position[3], drawSurfs, drawSurfCount);
        partition->drawSurfCount = scene.drawSurfCount - partition->firstDrawSurf;
        if (partition->drawSurfCount)
            ++partitionCount;
    }
    return partitionCount;
}
