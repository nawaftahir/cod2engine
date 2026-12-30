// Static model runtime helpers.
#include "gfx.h"

int R_GetMaxModelSurfaceCount(const XModel *model)
{
    XSurface **surfaces;
    int *partBits;
    int maxSurfaces = 0;
    int lodCount = ri.XModelGetNumLods(model);
    for (int lod = 0; lod < lodCount; ++lod)
    {
        int surfaceCount = ri.XModelGetSurfaces(model, &surfaces, lod, &partBits);
        if (maxSurfaces < surfaceCount)
            maxSurfaces = surfaceCount;
    }
    return maxSurfaces;
}

void R_InitStaticModelDynamicData(int smodelIndex)
{
    GfxStaticModelInstance *instance = &rgp.world->smodelInsts[smodelIndex];
    GfxStaticModelDynamic *dynamic = &rg.smodelDyncs[smodelIndex];
    int size = R_GetMaxModelSurfaceCount(instance->model) * sizeof(GfxStaticSurface);
    dynamic->staticSurfs = (GfxStaticSurface *)ri.Hunk_AllocAlignInternal(size, 4);
    memset(dynamic->staticSurfs, 0, size);
}

int marker_r_staticmodel;
