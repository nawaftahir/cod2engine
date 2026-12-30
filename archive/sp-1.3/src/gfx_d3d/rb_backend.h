// Backend globals shared by the rb_* translation units.
#ifndef RB_BACKEND_TYPES
#define RB_BACKEND_TYPES
#include <stddef.h>
#include "r_scene_records.h"
#include "r_entity.h"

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

#endif
