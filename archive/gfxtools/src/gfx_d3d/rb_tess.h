// Retail PC 1.0 tess: base106d3200, material1072d9bc, counts1072d9d0/d4.
#pragma once
#include <stddef.h>
struct Material;
struct GfxTess
{
    char vertexData[0x5a7b0];
    unsigned short *indices;
    unsigned short *secondaryIndices;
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
    bool finishedFilling; // CoD4 name: the surface is complete, state may change
#endif
};
extern __declspec(align(128)) GfxTess tess;
