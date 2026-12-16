// Surface access helpers shared by the tessellator (tools build). The asserts sit on their retail lines.
#pragma once
#include "r_xsurface_types.h"














inline IDirect3DIndexBuffer9 *XSurfaceGetIndexBuffer(const XSurface *surface)
{

	assert( surface );
	return surface->indexBuffer;
}







// name unconfirmed

inline IDirect3DVertexBuffer9 *XSurfaceGetRigidVertexBuffer(const XRigidSurface *surfRigid)
{
	assert( surfRigid );
	return surfRigid->vb;
}
