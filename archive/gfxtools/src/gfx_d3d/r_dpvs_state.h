// Mac debug info owner; PC field addresses agree at 101ce588..101ce5f3.
#pragma once
#include <stddef.h>

union GfxHullPointsPool;

struct ActiveOccluders
{
    int count;
    GfxOccluder **list;
};

struct ActiveOccluderPlanes
{
    int count;
    DpvsPlane *planes;
};

struct PortalProjectionState
{
    const D3DMATRIX *viewProjectionMatrix;
    const D3DMATRIX *inverseViewProjectionMatrix;
};

#ifndef GFX_OC_TYPES
struct DpvsDebug
{
    Bool drawWorld;
    Bool drawEntities;
    Bool drawSModels;
    Bool drawXModels;
    Bool drawBModels;
};
#endif

struct DpvsState
{
    DpvsPlane viewPlane;
    DpvsPlane fogPlane;
    const DpvsPlane *nearPlane;
    const DpvsPlane *farPlane;
    PortalProjectionState projection;
    ActiveOccluders occluders;
    ActiveOccluderPlanes occluderPlanes;
    vec4_t viewOrg;
    int queuedCount;
    PortalHeapNode *portalQueue;
    GfxHullPointsPool *freeHullPoints;
    DpvsDebug debug;
};

struct DpvsConfig
{
    float cullDist;
};

