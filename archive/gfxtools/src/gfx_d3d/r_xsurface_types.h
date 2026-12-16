// Model surface record, shared with the type headers.
#pragma once
#define GFX_XSURFACE_TYPES
struct XVertexBuffer;
struct XRigidSurface {
    IDirect3DVertexBuffer9 *vb;
};
struct XSurface_s {
    byte tileMode;
    short int vertCount;
    short int triCount;
    short int boneOffset;
    int (*triIndices)[4];
    XVertexBuffer *verts;
    struct XRigidSurface surfRigid;
    IDirect3DIndexBuffer9 *indexBuffer;
};
