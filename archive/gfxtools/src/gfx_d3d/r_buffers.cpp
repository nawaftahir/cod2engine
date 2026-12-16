// Static vertex and index buffers.
#include "r_local.h"
#include "gfx.h"

void R_FatalInitError(const char *msg);































































































void *R_AllocStaticVertexBuffer(IDirect3DVertexBuffer9 **vb, int sizeInBytes)
{
    void *vertexBufferData;
    HRESULT hr;

    assert( vb );
    assertInt( sizeInBytes > 0, sizeInBytes );
    hr = dx.device->CreateVertexBuffer(sizeInBytes, D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, vb, NULL);
    if (hr < 0)
        R_FatalInitError(va("DirectX didn't create a %i-byte vertex buffer: %s\n", sizeInBytes, R_ErrorDescription(hr)));
    hr = (*vb)->Lock(0, 0, &vertexBufferData, 0);
    if (hr < 0)
        R_FatalInitError(va("DirectX didn't lock a vertex buffer: %s\n", R_ErrorDescription(hr)));
    return vertexBufferData;
}






void R_FinishStaticVertexBuffer(IDirect3DVertexBuffer9 *vb)
{
    R_DX_CALL(vb->Unlock());
}


void R_FreeStaticVertexBuffer(IDirect3DVertexBuffer9 *vb)
{
    R_RELEASE(IDirect3DVertexBuffer9, vb);
}


// Either COM failure returns null; a failed lock releases.
void *R_AllocStaticIndexBuffer(IDirect3DIndexBuffer9 **ib, int sizeInBytes)
{
    void *data;

    assert( ib );
    assertInt( sizeInBytes > 0, sizeInBytes );
    if (dx.device->CreateIndexBuffer(sizeInBytes, D3DUSAGE_WRITEONLY,
        D3DFMT_INDEX16, D3DPOOL_DEFAULT, ib, 0) < 0)
        return 0;
    if ((*ib)->Lock(0, 0, &data, 0) < 0)
    {
        (*ib)->Release();
        return 0;
    }
    return data;
}







void R_FinishStaticIndexBuffer(IDirect3DIndexBuffer9 *ib)
{
    R_DX_CALL(ib->Unlock());
}


void R_FreeStaticIndexBuffer(IDirect3DIndexBuffer9 *ib)
{
    R_RELEASE(IDirect3DIndexBuffer9, ib);
}
