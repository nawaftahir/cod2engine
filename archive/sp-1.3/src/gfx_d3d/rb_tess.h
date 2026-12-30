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
};
extern __declspec(align(128)) GfxTess tess;
