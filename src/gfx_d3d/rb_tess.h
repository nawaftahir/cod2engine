#pragma once
#include <stddef.h>
struct Material;
struct GfxTess
{
    char verts[0x5a7b0];
    unsigned short *indices;
    unsigned short *optimizedIndices;
    int optimizedVertexSource;
    const Material *material;
    int techType;
    int lmapIndex;
    float materialTime;
    int declType;
    int indexCount;
    int vertexCount;
    int firstVertex;
    int lastVertex;
    int optimizedIndexCount;
    int optimizedVertexCount;
    int firstOptimizedVertex;
#ifdef GFX_TOOLS
    bool finishedFilling;
#endif
};
extern __declspec(align(128)) GfxTess tess;
