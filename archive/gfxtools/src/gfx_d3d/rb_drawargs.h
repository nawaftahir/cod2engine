// Retail PC draw arguments shared by upload, pass and device callers.
#pragma once
#include <stddef.h>

struct GfxDrawPrimArgs
{
    int firstVertexFromBase, vertexCount, primCount;
    union
    {
        struct { int baseVertex, baseIndex; } buf;
        struct { int vertexStride; } tess;
    } u;
};
