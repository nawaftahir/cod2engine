#include "gfx.h"
#include "r_host.h"

int R_GetMaxModelSurfaceCount(const XModel *model) // original name unknown
{
    XSurface **surfaces;
    int *partBits;
    int maxSurfaces = 0;
#ifdef COD2SP
    int lodCount = ri.XModelGetNumLods(model);
#else
    int lodCount = XModelGetNumLods(model);
#endif
    for (int lod = 0; lod < lodCount; ++lod)
    {
#ifdef COD2SP
        int surfaceCount = ri.XModelGetSurfaces(model, &surfaces, lod, &partBits);
#else
        int surfaceCount = XModelGetSurfaces(model, &surfaces, lod, &partBits);
#endif
        if (maxSurfaces < surfaceCount)
            maxSurfaces = surfaceCount;
    }
    return maxSurfaces;
}

void R_InitStaticModelDynamicData(int smodelIndex)
{
#ifndef GFX_TOOLS
    GfxStaticModelInstance *instance = &rgp.world->smodelInsts[smodelIndex];
    GfxStaticModelDynamic *dynamic = &rg.smodelDyncs[smodelIndex];
    int size = R_GetMaxModelSurfaceCount(instance->model) * sizeof(GfxStaticSurface);
    dynamic->staticSurfs = (GfxStaticSurface *)ri.Hunk_AllocAlignInternal(size, 4);
    memset(dynamic->staticSurfs, 0, size);
#endif
}

int marker_r_staticmodel;
