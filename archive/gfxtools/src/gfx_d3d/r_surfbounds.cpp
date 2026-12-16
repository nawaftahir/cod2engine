// World bounds of a draw surface, by surface type.
#include "r_local.h"
#include "gfx.h"
#include "r_names.h"
#include <universal/com_math.h>

extern __declspec(align(128)) GfxScene scene;

static struct
{
	vec3_t staticBounds[2];
} surfBoundsGlob = { 0 };





static const vec_t *R_BoundsForSurf_Triangles(const GfxDrawSurf *drawSurf, int entIndex)
{
	assert( drawSurf );
	assert( drawSurf->surface );
	srfTriangles_t *tri = (srfTriangles_t *)drawSurf->surface;
	vec3_t *bounds = tri->bounds;
	if (entIndex >= GFXENT_WORLD)
		return (const vec_t *)bounds;


	assert( entIndex >= 0 );
	assert( entIndex < ARRAY_COUNT( scene.sceneEnts ) );
	GfxSceneEntity *sceneEnt = &scene.sceneEnts[entIndex];

	assert( sceneEnt );
	GfxEntity *refEnt = &scene.def.entities[entIndex];

	assert( refEnt );
	GetRotatedBounds(bounds, refEnt->origin, refEnt->axis, surfBoundsGlob.staticBounds);


	assert( !IS_NAN((surfBoundsGlob.staticBounds[0])[0]) && !IS_NAN((surfBoundsGlob.staticBounds[0])[1]) && !IS_NAN((surfBoundsGlob.staticBounds[0])[2]) );
	assert( !IS_NAN((surfBoundsGlob.staticBounds[0] + 3)[0]) && !IS_NAN((surfBoundsGlob.staticBounds[0] + 3)[1]) && !IS_NAN((surfBoundsGlob.staticBounds[0] + 3)[2]) );
	return (const vec_t *)surfBoundsGlob.staticBounds;
}




static const vec_t *R_BoundsForSurf_ModelInst(const GfxDrawSurf *drawSurf, int entIndex)
{
	assert( entIndex >= 0 );
	assert( entIndex < ARRAY_COUNT( scene.sceneEnts ) );
	assert( drawSurf );
	assert( drawSurf->surface );
	GfxSceneEntity *sceneEnt = &scene.sceneEnts[entIndex];


	assert( !IS_NAN((sceneEnt->curMins)[0]) && !IS_NAN((sceneEnt->curMins)[1]) && !IS_NAN((sceneEnt->curMins)[2]) );
	assert( !IS_NAN((sceneEnt->curMins + 3)[0]) && !IS_NAN((sceneEnt->curMins + 3)[1]) && !IS_NAN((sceneEnt->curMins + 3)[2]) );
	return sceneEnt->curMins;
}

static const vec_t *(*R_BoundsForDrawSurfTable[8])(const GfxDrawSurf *, int) = {
	NULL, NULL, NULL,
	R_BoundsForSurf_ModelInst,
	R_BoundsForSurf_ModelInst,
	NULL,
	R_BoundsForSurf_Triangles,
	NULL,
};











































const vec_t *R_BoundsForDrawSurf(const GfxDrawSurf *surf)
{
	const vec_t *(*boundsFunc)(const GfxDrawSurf *, int);
	const vec_t *returnBounds;
	int entIndex;

	assert( surf );
	assert( surf->surface );
	assertInt( *surf->surface >= 0 && *surf->surface < ARRAY_COUNT( R_BoundsForDrawSurfTable ), *surf->surface );
	if ((boundsFunc = R_BoundsForDrawSurfTable[*surf->surface]) == 0)
		return 0;
	entIndex = ((surf->sort & 0x80000000) ? surf->sort >> 17 : surf->sort) & 0xfff;
	if (entIndex >= 0x800)
		entIndex = GFXENT_WORLD;
	returnBounds = boundsFunc(surf, entIndex);
	assert( !IS_NAN((returnBounds)[0]) && !IS_NAN((returnBounds)[1]) && !IS_NAN((returnBounds)[2]) );
	assert( !IS_NAN((returnBounds + 3)[0]) && !IS_NAN((returnBounds + 3)[1]) && !IS_NAN((returnBounds + 3)[2]) );
	return returnBounds;
}
