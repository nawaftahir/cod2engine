#pragma once

#define MAX_VERTS_PER_POLY 8
#define POLY2D_CLIP_SLACK 4

// 4 polygon buffers are 0x60 bytes each in retail (12 points)
typedef float poly2dBuf_t[MAX_VERTS_PER_POLY + POLY2D_CLIP_SLACK][2];

typedef void (*Poly2dGridCallback_t)(float area, const float *center, const float (*coords)[2], int vertCount, void *userData);

float Poly2dAreaAndCentroid(const float (*coords)[2], int vertCount, float *centroidOut);
void Poly2dSplitByAxis(const float (*coords)[2], int vertCount, int axis, float dist, float (*coordsFront)[2], int *frontCountOut, float (*coordsBack)[2], int *backCountOut);
void Poly2dSubdivideGrid(poly2dBuf_t *scratch, int vertCount, int countX, int countY, float startX, float startY, float stepX, float stepY, Poly2dGridCallback_t callback, void *userData);
