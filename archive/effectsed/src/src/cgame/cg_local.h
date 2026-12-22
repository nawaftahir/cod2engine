#pragma once

#include "../universal/q_shared.h"
#include "../renderer/tr_public.h"

// the handler's 4th argument is 1 here

typedef struct Material *MaterialHandle;

union GfxColor
{
	unsigned int packed;
	unsigned char array[4];
};

// 0x44 bytes; only the colour offset is used here
struct GfxWorldVertex
{
	float xyz[3];
	float normal[3];
	GfxColor color;
	float texCoord[2];
	float lmapCoord[2];
	float tangent[3];
	float binormal[3];
};

struct GfxMarkFragment
{
	MaterialHandle markMaterial;
	unsigned short lmapIndex;
	unsigned char pointCount;
	int firstPoint;
};

#define MAX_MARK_VERTS 9

struct MarkPoly
{
	MarkPoly *prevMark;
	MarkPoly *nextMark;
	int lastFrameDrawn;
	vec3_t origin;
	float radius;
	MaterialHandle mtlHandle;
	unsigned short lmapIndex;
	unsigned char vertCount;
	GfxWorldVertex verts[MAX_MARK_VERTS];
};

// field names not proven by asserts or the Mac symbols: wind
struct cg_t
{
	int time;
	int frametime;
	int clientFrame;
	refdef_t refdef;
	vec3_t wind;
	MarkPoly activeMarkPolys;
};

extern cg_t *const cg;

int CL_MarkFragments(const vec3_t *points, const vec_t *origin, const vec3_t *axis, float radius, int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragmentBuffer, MaterialHandle markMaterial);
void CL_AddPolyToScene(MaterialHandle mtlHandle, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts);
extern "C" bool Sys_IsMainThread();
void PerpendicularVector(const vec3_t src, vec3_t dst);
void RotatePointAroundVector(vec3_t dst, const vec3_t dir, const vec3_t point, float degrees);

void CG_InitMarkPolys();
void CG_AddMarks();
void CG_ImpactMark( Material *markMaterial, const float *origin, const float *dir, float orientation, const float *color, float radius );
