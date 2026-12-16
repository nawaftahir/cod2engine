// Static model runtime helpers. TU name from the Mac 1.3 build path.
#include "gfx.h"
#include "r_host.h"

// Retail 100296a0/73.
int R_GetMaxModelSurfaceCount(const XModel *model)
{
    XSurface **surfaces;
    int *partBits;
    int maxSurfaces = 0;
    int lodCount = XModelGetNumLods(model);
    for (int lod = 0; lod < lodCount; ++lod)
    {
        int surfaceCount = XModelGetSurfaces(model, &surfaces, lod, &partBits);
        if (maxSurfaces < surfaceCount)
            maxSurfaces = surfaceCount;
    }
    return maxSurfaces;
}

// Name from the Mac 1.3 debug info; nothing to set up per model in this build.
void R_InitStaticModelDynamicData(int smodelIndex)
{
}
