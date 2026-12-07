// Static model runtime helpers. TU name from the Mac 1.3 build path.
#include "gfx.h"

// Retail 100296a0/73.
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

// Mac name (r_staticmodel.c); Retail 100296f0/87, uncalled here (R_InitWorldDynamicData inlines it).
void R_InitStaticModelDynamicData(int smodelIndex)
{
    GfxStaticModelInstance *instance = &rgp.world->smodelInsts[smodelIndex];
    GfxStaticModelDynamic *dynamic = &rg.smodelDyncs[smodelIndex];
    int size = R_GetMaxModelSurfaceCount(instance->model) * sizeof(GfxStaticSurface);
    dynamic->staticSurfs = (GfxStaticSurface *)ri.Hunk_AllocAlignInternal(size, 4);
    memset(dynamic->staticSurfs, 0, size);
}
