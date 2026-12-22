#pragma once

#include "../universal/q_shared.h"

/*
The renderer DLL interface. Slot order and names follow gfx_d3d_tools.dll; the names
the asserts of this program spell out are used as they are. Slots typed void * are
never called here. The original file name is not known.
*/

struct XModel;
struct XSurface;
struct Material;
struct Font_s;
struct centity_s;
struct GfxWorldVertex;
struct GfxMarkFragment;
struct HWND__;

struct vidConfig_t
{
	int unknown[11]; // filled by the renderer, never read here
};

struct GfxPointVertex
{
	float xyz[3];
	unsigned char color[4];
};

struct orientation_t
{
	vec3_t origin;
	vec3_t axis[3];
};

struct refdef_s
{
	int x;
	int y;
	int width;
	int height;
	float fov_x;
	float fov_y;
	vec3_t vieworg;
	vec3_t viewaxis[3];
	int time;
	float zNear;
	float blurRadius;
	int viewIndex;
};
typedef refdef_s refdef_t;

struct GfxEntity
{
	int reType;
	int renderFxFlags;
	vec3_t lighting;
	vec3_t axis[3];
	float scale;
	vec3_t origin;
	vec3_t endpos;
	Material *customMaterial;
	unsigned char materialRGBA[4];
	float materialTime;
	int materialSubimageIndex;
	float radius[2];
	float rotation;
	float minScreenRadius;
};

struct refexport_t
{
	void (*Shutdown)(int destroyWindow);
	void (*BeginRegistration)(vidConfig_t *config);
	XModel *(*RegisterModel)(const char *name);
	void *RegisterInlineModel;
	Material *(*RegisterMaterial)(const char *name, int baseImageFlags, int imageTrack);
	void *RegisterRawImage;
	void *Material_IsDefault;
	void (*LoadWorld)(const char *name, int *checksum);
	void *GetWorldBounds;
	void *FinishLoadingModels;
	void *SetIgnorePrecacheErrors;
	void *GetIgnorePrecacheErrors;
	void *GetMaterialName;
	int (*GetMaterialSubimageCount)(Material *material);
	bool (*IsMaterialRefractive)(Material *material);
	void *GetFarPlaneDist;
	void (*EndRegistration)();
	void (*ClearScene)();
	void *SkinGfxEntityDelayed;
	GfxEntity *(*AddRefEntityToScene)(const GfxEntity *refEnt, XModel *model, const centity_s *cent);
	void *UpdateXModelBoundsDelayed;
	void *UpdateEffectsBolt;
	void *UpdateEffectsNonBolt;
	void *ResetEntries;
	void (*AddPolyToScene)(Material *material, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts);
	void (*AddLightToScene)(const float *org, float radius, float r, float g, float b);
	void *InterpretSunLightParseParams;
	void *ResetSunLightParseParams;
	void *SetCullDist;
	void *SetFog;
	void *SwitchFog;
	void *ArchiveFogState;
	void *ClearFogs;
	void *SetSunLightOverride;
	void *ResetSunLightOverride;
	void (*RenderScene)(const refdef_s *refdef);
	void *ClearFlares;
	void *SetMaterialColor;
	void (*DrawStretchPic)(float x, float y, float w, float h, float s0, float t0, float s1, float t1, const float *color, Material *material);
	void *DrawStretchPicRotate;
	void *DrawStretchRaw;
	void *DrawQuadPic;
	void *DrawSprite;
	void (*BeginFrame)();
	void (*EndFrame)();
	void (*EndView)(int viewIndex);
	void (*DoneRenderingViews)();
	void *SaveScreen;
	void *BlendSavedScreen;
	void (*ClearScreen)(int whichToClear, const float *color, float depth, int stencil);
	void *SetViewport;
	int (*MarkFragments)(const vec3_t *points, const float *origin, const vec3_t *axis, float radius, int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragments, Material *markMaterial);
	void *ModelBounds;
	void *TrackStatistics;
	void *PickMaterial;
	Font_s *(*RegisterFont)(const char *name, int imageTrack);
	void *ResetImageAllocations;
	void *FreeImageAllocations;
	void *BeginCubemapShot;
	void *EndCubemapShot;
	void *SaveCubemapShot;
	void *LightingFromCubemapShots;
	void *LocateDebugStrings;
	void *LocateDebugLines;
	void *AddPlume;
	void *ShutdownDebug;
	void *RB_UpdateColor;
	void *NormalizedTextScale;
	void *TextWidth;
	void *TextHeight;
	void *DrawText;
	void *DrawTextInSpace;
	void *ConsoleTextWidth;
	void *DrawConsoleText;
	void *DrawTextWithCursor;
	void *DObjGetSurfMaterials;
	void *DObjReplaceMaterial;
	void *ParseSunLight;
	void *Material_GetInfo;
	void (*InitRendererForWindow)(HWND__ *hwnd);
	bool (*SetupRendertarget_CheckDevice)(HWND__ *hwnd);
	void (*CheckTargetWindow)(HWND__ *hwnd);
	void (*ResizeWindow)(HWND__ *hwnd, int width, int height);
	void *EnableRendering;
	void *DisableRendering;
	void *Ed_SetupZ;
	void (*Ed_SetupCamera)(const float *org, const vec3_t *axis, float fovX, float fovY);
	void *DrawPoints;
	void (*DrawLines)(short lineCount, short width, const GfxPointVertex *verts);
	void *DrawTriangles;
	void *ConvertColorToBytes;
	void *UploadLightmap;
	void *GetImagePixels;
	void *ReloadImages;
	void *EdBeginSurfs;
	void *EdEndSurfs;
	void *EdAddFace;
	void *EdAddBackFace;
	void *EdAddMesh;
	void *EdAddModelInst;
	void *EdRemoveModelInst;
	void *EdMoveModelInst;
	void *EdGetModelInstBounds;
	void *EdAddModel;
	void *EdGetModelTris;
	void *EdReserveVertices;
	void *EdAllocVertices;
	void *EdFreeVertices;
	void *EdShutdownVertexBuffers;
	void *(*AllocLoad_XSurface)();
	void (*Load_XSurfaceGlue)(void *varXSurface, int atStreamStart);
	void *reserved111[8];
	XSurface *(*XModelReadSurface)(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int));
	Material *(*R_LoadXSkins)(XModel *model);
	void *XSurfaceGetVerts;
	void *XSurfaceGetTris;
	void *XSurfaceGetNumTris;
	void *XSurfaceGetNumVerts;
	void *R_SyncRenderThread;
	void *R_AbortRenderCommands;
};

extern refexport_t re;
