#include "r_local.h"
#include "gfx.h"
#include "r_host.h"
#include "r_names.h"

void *R_AllocStaticIndexBuffer(IDirect3DIndexBuffer9 **ib, int sizeInBytes);
void R_FinishStaticIndexBuffer(IDirect3DIndexBuffer9 *ib);
void R_FreeStaticIndexBuffer(IDirect3DIndexBuffer9 *ib);
void R_FinishStaticVertexBuffer(IDirect3DVertexBuffer9 *vb);
void XSurfaceTransfer(const XVertexBuffer *src, GfxVertex *dst, int count);
void XSurfaceTransferDx7(const XVertexBuffer *src, GfxVertexDx7 *dst, int count);
int XSurfaceGetBoneOffset(const XSurface *surf);
extern "C" void Com_Memcpy(void *dst, const void *src, int count);

void XSurfaceOptimizeRigid(XModel *model, XSurface *surface, XVertexBuffer *surfVerts)
{
    void *vertexData;
    HRESULT hr;
    IDirect3DVertexBuffer9 **vb = &surface->surfRigid.vb;

    if (surface->surfRigid.vb)
        return;
    int stride;
    if (r_rendererInUse->current.integer == 2)
        stride = 36;
    else
        stride = 64;
    int size = surface->vertCount * stride;
    IDirect3DDevice9 *device = dx.device;
    hr = device->CreateVertexBuffer(size, 8, 0, D3DPOOL_DEFAULT, vb, 0);
    if (hr < 0)
        goto failed;
    hr = surface->surfRigid.vb->Lock(0, 0, &vertexData, 0);
    if (hr < 0)
    {
        surface->surfRigid.vb->Release();
        goto failed;
    }
    if (r_rendererInUse->current.integer == 2)
        XSurfaceTransferDx7(surfVerts, (GfxVertexDx7 *)vertexData, surface->vertCount);
    else
        XSurfaceTransfer(surfVerts, (GfxVertex *)vertexData, surface->vertCount);
    R_FinishStaticVertexBuffer(surface->surfRigid.vb);
    return;
failed:
    surface->surfRigid.vb = 0;
}

#ifdef GFX_TOOLS
static
#endif
void XSurfaceFreeVertexBuffer(XSurface *surf) // original name unknown
{
    if (surf->surfRigid.vb)
#line 88
        R_RELEASE(IDirect3DVertexBuffer9, surf->surfRigid.vb);
}

void XSurfaceOptimize(XModel *model, XSurface *surf)
{
    int dataSize;
    int indexBytes;
    void *indexData;

    if (!surf->indexBuffer)
    {
#line 101
        assert( surf->triIndices );
        dataSize = surf->triCount * 6;
        indexBytes = (dataSize + 31) & ~31;

        assert( indexBytes <= MATERIAL_MAX_INDEX_BUFFER_SIZE );
        indexData = R_AllocStaticIndexBuffer(&surf->indexBuffer, indexBytes);
        if (!indexData)
            return;
        Com_Memcpy(indexData, surf->triIndices, dataSize);
        memset((byte *)indexData + dataSize, 0, indexBytes - dataSize);
        R_FinishStaticIndexBuffer(surf->indexBuffer);
    }
    if (XSurfaceGetBoneOffset(surf) != -1)
        XSurfaceOptimizeRigid(model, surf, surf->verts);
}

#ifdef GFX_TOOLS
static
#endif
void XSurfaceFreeBuffers(XSurface *surf) // original name unknown
{
    if (surf->indexBuffer)
    {
        R_FreeStaticIndexBuffer(surf->indexBuffer);
        surf->indexBuffer = 0;
    }
    if (surf->surfRigid.vb)
        XSurfaceFreeVertexBuffer(surf);
}

void XModelOptimize(XModel *model)
{
    XSurface **surfaces;
    int *partBits;
    int lodCount;
    int surfCount;
    int lod;
    int surf;

#line 147
    assert( !ri.XModelBad( model ) );
    lodCount = ri.XModelGetNumLods(model);
    for (lod = 0; lod < lodCount; ++lod)
    {
        surfCount = ri.XModelGetSurfaces(model, &surfaces, lod, &partBits);
        for (surf = 0; surf < surfCount; ++surf)
            XSurfaceOptimize(model, surfaces[surf]);
    }
}

void XModelUnoptimize(XModel *model)
{
    int lodCount;
    int lodIndex;
    int surfCount;
    int surfIndex;
    XSurface **surfaces;
    int *partBits;
#line 168
    assert( !ri.XModelBad( model ) );
    lodCount = ri.XModelGetNumLods(model);
    for (lodIndex = 0; lodIndex < lodCount; lodIndex++)
    {
        surfCount = ri.XModelGetSurfaces(model, &surfaces, lodIndex, &partBits);
        for (surfIndex = 0; surfIndex < surfCount; surfIndex++)
            XSurfaceFreeBuffers(surfaces[surfIndex]);
    }
}
