#ifndef RB_BACKEND_TYPES
#define RB_BACKEND_TYPES
#include <stddef.h>
#include "r_scene_records.h"
#include "r_entity.h"

enum GfxPrimStatsTarget {
    GFX_PRIM_STATS_WORLD = 0,
    GFX_PRIM_STATS_SMODELCACHED = 1,
    GFX_PRIM_STATS_SMODELRIGID = 2,
    GFX_PRIM_STATS_XMODELCACHED = 3,
    GFX_PRIM_STATS_XMODELRIGID = 4,
    GFX_PRIM_STATS_XMODELSKINNED = 5,
    GFX_PRIM_STATS_BMODEL = 6,
    GFX_PRIM_STATS_FX = 7,
    GFX_PRIM_STATS_HUD = 8,
    GFX_PRIM_STATS_DEBUG = 9,
    GFX_PRIM_STATS_CODE = 10,
    GFX_PRIM_STATS_COUNT = 11
};

struct GfxEntityLighting
{
    int viewCount;
    float sunVisibility;
    float colorForDir[6][4];
};

struct GfxGammaRamp
{
	unsigned short entries[256];
};

struct GfxViewport
{
	int x;
	int y;
	int width;
	int height;
};

__declspec(align(16)) struct GfxCodeMatrix
{
	D3DMATRIX matrix[4];
	Bool valid[4];
};

struct GfxCodeMatrices
{
	float worldScale;
	GfxCodeMatrix world;
	GfxCodeMatrix normalizedWorld;
	GfxCodeMatrix view;
	GfxCodeMatrix projection;
	GfxCodeMatrix worldView;
	GfxCodeMatrix normalizedWorldView;
	GfxCodeMatrix viewProjection;
	GfxCodeMatrix worldViewProjection;
	GfxCodeMatrix normalizedWorldViewProjection;
	GfxCodeMatrix shadowLookupMatrix;
	GfxCodeMatrix lightGridLookupMatrix;
	GfxCodeMatrix worldOutdoorLookup;
};

struct GfxViewParms
{
	float origin[3];
	float axis[3][3];
	D3DVIEWPORT9 viewport;
	D3DMATRIX viewMatrix;
	D3DMATRIX projectionMatrix;
	D3DMATRIX viewProjectionMatrix;
	D3DMATRIX inverseViewProjectionMatrix;
	float depthHackNearClip;
};

struct GfxLightDef;
struct GfxBackEndLightSettings
{
	float position[4], ambient[4], color[4], specular[4];
	GfxLightDef *def;
};

struct r_backEndGlobals_t
{
	float codeConsts[59][4];
	int frameCount;
	int viewCount;
	GfxSceneDef sceneDef;
	const GfxViewParms *viewParms;
	GfxLodParms lodParms;
	GfxViewport sceneViewport;
	D3DMATRIX viewProjectionMatrix;
	int tileIndex;
	int tileCount;
	int width;
	int height;
	GfxEntity *currentEntity;
	GfxEntityLighting *currentEntityLighting;
	GfxEntity worldEntity;
	Bool viewportIsDirty;
	Bool projection2D;
	unsigned char defaultSamplerState;
	char pad1[1];
	unsigned int color_axis;
	unsigned int color_allies;
	unsigned int fogColor;
	int glowIndexFirst;
	int glowCount;
	GfxImage *glowImage[2];
	float texScrollAmountDx7;
	GfxCodeMatrices codeMatrixStack[3];
	int codeMatrixStackLevel;
	int resolvedPostSunTarget;
	GfxRenderTargetId resolvedSceneTarget;
	GfxImage *currentFeedbackImage;
	GfxBackEndLightSettings light[2];
	GfxEntityLighting entityLighting[2046];
	D3DMATRIX shadowLookupMatrix;
	void *debugFont;
};


extern __declspec(align(128)) r_backEndGlobals_t backEnd;


#define RB_SetCodeConstant(constant, x, y, z, w) do { \
	float cw = (w), cz = (z), cy = (y), cx = (x); \
	backEnd.codeConsts[constant][0] = cx; backEnd.codeConsts[constant][1] = cy; \
	backEnd.codeConsts[constant][2] = cz; backEnd.codeConsts[constant][3] = cw; \
} while (0)
void RB_UpdateViewportConstants();

enum
{
	CONST_SRC_FIRST_FROM_CODE = 0x80,
	CONST_SRC_FIRST_MATRIX = 0xbb
};

#ifdef GFX_TOOLS
#include "rb_tess.h"

bool RB_IsStateChangeSafe();
void RB_BeginSurface(const Material *material, int techType, int lmapIndex);
void RB_EndSurface();























































































































#endif
#endif
#if defined(GFX_TOOLS) && !defined(RB_BACKEND_HELPERS) && !defined(RB_BACKEND_HELPERS_LATER)
#define RB_BACKEND_HELPERS

inline void RB_EndTessSurface()
{
	if (tess.indexCount || tess.optimizedIndexCount)
		RB_EndSurface();
}

// some original names unknown

inline void RB_SetCodeConstantVec4(int constant, const float *value) // original name unknown
{
#line 269
	assert( RB_IsStateChangeSafe() );
	assertInt( constant > CONST_SRC_FIRST_FROM_CODE && constant < CONST_SRC_FIRST_MATRIX, constant );
	float *dest = backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE];
	dest[0] = value[0]; dest[1] = value[1]; dest[2] = value[2]; dest[3] = value[3];
}


inline void RB_SetCodeConstantVec3(int constant, const float *value)
{
	assert( RB_IsStateChangeSafe() );
	assertInt( constant > CONST_SRC_FIRST_FROM_CODE && constant < CONST_SRC_FIRST_MATRIX, constant );
	backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE][0] = value[0]; backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE][1] = value[1];
	backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE][2] = value[2]; backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE][3] = 0.0f;
}



inline float *RB_GetCodeConstant(int constant) // original name unknown
{
	assertInt( constant > CONST_SRC_FIRST_FROM_CODE && constant < CONST_SRC_FIRST_MATRIX, constant );
	return backEnd.codeConsts[constant - CONST_SRC_FIRST_FROM_CODE];
}


inline void RB_SetTessTechnique(const Material *material, int techType, int lmapIndex)
{
	assert( material );
	if (tess.material != material || tess.techType != techType)
	{
		RB_EndTessSurface();
		RB_BeginSurface(material, techType, lmapIndex);
	}
}









inline void RB_SetTessDeclType(int declType) // original name unknown
{
	if (tess.declType != declType)
	{
		RB_EndTessSurface();
		tess.declType = declType;
	}
}



inline void RB_TessOverflow()
{
	int declType = tess.declType;
	assert( tess.material );
	RB_EndSurface();
	assert( tess.material );
	RB_BeginSurface(tess.material, tess.techType, tess.lmapIndex);
	RB_SetTessDeclType(declType);
}






inline void RB_CheckOverflow(int vertexCount, int indexCount)
{
	assertInt( vertexCount <= 5450, vertexCount );
	assertInt( indexCount <= (0xFF80 / 2), indexCount );
	if (tess.vertexCount + vertexCount > 5450 || tess.indexCount + indexCount > 0xFF80 / 2)
		RB_TessOverflow();
}


inline void RB_CheckOptimizedOverflow(int indexCount)
{
	assertInt( indexCount <= ((0xFF80 / 2)), indexCount );
	if (tess.optimizedIndexCount + indexCount > 0xFF80 / 2)
		RB_TessOverflow();
}


inline void RB_SetFeedbackImage(GfxImage *image)
{
	assert( backEnd.currentFeedbackImage == image || RB_IsStateChangeSafe() );
	backEnd.currentFeedbackImage = image;
}
#endif

#ifdef GFX_TOOLS
#define RB_CHECK_OVERFLOW(vertexCount, indexCount) RB_CheckOverflow(vertexCount, indexCount)
#define RB_SET_CODE_CONSTANT_VEC4(constant, value) RB_SetCodeConstantVec4(constant, value)
#define RB_GET_CODE_CONSTANT(constant) RB_GetCodeConstant(constant)
#else
#define RB_CHECK_OVERFLOW(addVerts, addIndices) \
	if (tess.vertexCount + (addVerts) > 5450 || tess.indexCount + (addIndices) > 0x100000) \
		RB_TessOverflow()
#define RB_SET_CODE_CONSTANT_VEC4(constant, value) VectorCopy4(value, backEnd.codeConsts[(constant) - CONST_SRC_FIRST_FROM_CODE])
#define RB_GET_CODE_CONSTANT(constant) (backEnd.codeConsts[(constant) - CONST_SRC_FIRST_FROM_CODE])
#endif
