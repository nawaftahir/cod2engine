#pragma once
#include "r_xsurface_types.h"














inline IDirect3DIndexBuffer9 *XSurfaceGetIndexBuffer(const XSurface *surface)
{

#line 21
	assert( surface );
	return surface->indexBuffer;
}







// original name unknown

inline IDirect3DVertexBuffer9 *XSurfaceGetRigidVertexBuffer(const XRigidSurface *surfRigid) // original name unknown
{
	assert( surfRigid );
	return surfRigid->vb;
}
