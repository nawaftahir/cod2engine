#pragma once

#include "../universal/q_shared.h"

/* original file name unknown */


struct XModel;
typedef struct XSurface_s XSurface;
struct Material;
struct Font_s;
struct centity_s;
struct GfxWorldVertex;
struct GfxMarkFragment;
struct HWND__;

enum refEntityType_t
{
	RT_DOBJ = 0,
	RT_XMODEL = 1,
	RT_STATICMODEL = 2,
	RT_BRUSHMODEL = 3,
	RT_SPRITE = 4,
	RT_RAIL_CORE = 5,
	RT_PARTICLE_CLOUD = 6,
	RT_ORIENTED_QUAD = 7,
	RT_LINE = 8,
	RT_CYLINDER = 9,
	RT_MAX_REF_ENTITY_TYPE = 10
};
struct vidConfig_t
{
	int width;
	int height;
	int displayFrequency;
	int isFullscreen;
	float aspectRatioWindow;
	float aspectRatioPixel;
	int maxTextureSize;
	int maxTextureMaps;
	int maxTextureCoords;
	int maxActiveLights;
	byte deviceSupportsGamma;
};

struct GfxPointVertex
{
	float xyz[3];
	unsigned char color[4];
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

union GfxModel
{
	const struct DObj_s *obj;
	const XModel *model;
	const struct GfxBrushModel *bmodel;
	const void *data;
};

struct refexport_t
{
	void (*Shutdown)(int destroyWindow);
	void (*BeginRegistration)(vidConfig_t *config);
	XModel *(*RegisterModel)(const char *name);
	GfxBrushModel * (*RegisterInlineModel)(int modelIndex);
	Material *(*RegisterMaterial)(const char *name, int baseImageFlags, int imageTrack);
	Material * (*RegisterRawImage)(const char *name, int baseImageFlags, int imageTrack);
	byte (*Material_IsDefault)(Material *handle);
	void (*LoadWorld)(const char *name, int *checksum);
	void (*GetWorldBounds)(float *min, float *max);
	void (*FinishLoadingModels)();
	void (*SetIgnorePrecacheErrors)(int ignore);
	qboolean (*GetIgnorePrecacheErrors)();
#ifndef EFFECTSED
	int (*GetMinSpecImageMemory)();
#endif
	const char *(*GetMaterialName)(Material *handle);
	int (*GetMaterialSubimageCount)(Material *material);
	bool (*IsMaterialRefractive)(Material *material);
	float (*GetFarPlaneDist)();
	void (*EndRegistration)();
	void (*ClearScene)();
	void (*SkinGfxEntityDelayed)(GfxEntity *ent);
	GfxEntity *(*AddRefEntityToScene)(const GfxEntity *refEnt, GfxModel sceneModel, const centity_s *cent);
	void (*UpdateXModelBoundsDelayed)(GfxEntity *ent);
	void (*UpdateEffectsBolt)();
	void (*UpdateEffectsNonBolt)();
#ifndef EFFECTSED
	void (*InitThreads)();
#endif
	void (*DefaultVertexFrames)(int vertCount, GfxWorldVertex *verts);
	void (*AddPolyToScene)(Material *material, unsigned short lmapIndex, unsigned short vertCount, const GfxWorldVertex *verts);
	void (*AddLightToScene)(const float *org, float radius, float r, float g, float b);
	void (*InterpretSunLightParseParams)();
	void (*ResetSunLightParseParams)();
	void (*SetCullDist)(float dist);
	void (*SetFog)(int fogvar, float start, float end, int r, int g, int b, float density);
	void (*SwitchFog)(int fogvar, int startTime, int transitionTime);
	void (*ArchiveFogState)(void *memFile);
	void (*ClearFogs)();
	void (*SetSunLightOverride)(const float *sunColor);
	void (*ResetSunLightOverride)();
	void (*RenderScene)(const refdef_s *refdef);
#ifndef EFFECTSED
	int (*BeginDelayedDrawing)();
	void (*EndDelayedDrawing)(int marker);
	void (*IssueDelayedDrawing)(int marker);
#endif
	void (*ClearFlares)();
	void (*SetMaterialColor)(const float *color);
	void (*DrawStretchPic)(float x, float y, float w, float h, float s0, float t0, float s1, float t1, const float *color, Material *material);
	void (*DrawStretchPicRotate)(float x, float y, float w, float h, float s0, float t0, float s1, float t1, float angle, const float *color, Material *material);
	void (*DrawStretchRaw)();
	void (*DrawQuadPic)(void *verts, const float *color, Material *material);
	void (*DrawSprite)(Material *material, const unsigned char *rgbaColor, const float *pos, float radius, float minScreenRadius, int renderFxFlags);
	void (*BeginFrame)();
	void (*EndFrame)();
#ifndef EFFECTSED
	void (*BeginDebugFrame)();
	void (*EndDebugFrame)();
#endif
	void (*EndView)(int viewIndex);
	void (*DoneRenderingViews)();
	void (*SaveScreen)();
	void (*BlendSavedScreen)(int fadeMsec);
	void (*ClearScreen)(int whichToClear, const float *color, float depth, int stencil);
	void (*SetViewport)(int x, int y, int width, int height);
	int (*MarkFragments)(const vec3_t *points, const float *origin, const vec3_t *axis, float radius, int maxPoints, GfxWorldVertex *verts, int maxFragments, GfxMarkFragment *fragments, Material *markMaterial);
	void (*ModelBounds)(GfxBrushModel *bmodel, float *mins, float *maxs);
	void (*TrackStatistics)(void *stats);
	qboolean (*PickMaterial)(const float *org, const float *dir, char *name, char *surfaceFlags, char *contents, int charLimit);
	Font_s *(*RegisterFont)(const char *name, int imageTrack);
	void (*ResetImageAllocations)();
	void (*FreeImageAllocations)();
	void (*BeginCubemapShot)(int pixelWidthHeight, int pixelBorder);
	void (*EndCubemapShot)(int shotIndex);
	void (*SaveCubemapShot)(const char *filename, int shotIndex, float n0, float n1);
	void (*LightingFromCubemapShots)(const float *baseColor);
	void (*LocateDebugStrings)(void *strings, int stringCount, int maxStringCount);
	void (*LocateDebugLines)(void *lines, int lineCount, int maxLineCount);
	void (*AddPlume)(const float *origin, int score, const float *color, int duration);
	void (*ShutdownDebug)();
	void (*UpdateColor)(const float *color_allies, const float *color_axis);
	float (*NormalizedTextScale)(Font_s *font, float scale);
	int (*TextWidth)(const char *text, int maxChars, Font_s *font);
	int (*TextHeight)(Font_s *font);
	void (*DrawText)(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const float *color, int style);
	void (*DrawTextInSpace)(const char *text, Font_s *font, const float *org, const float *xPixelStep, const float *yPixelStep, const float *color);
	int (*ConsoleTextWidth)(const short *string, int maxChars, Font_s *font);
	void (*DrawConsoleText)(const short *string, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const float *color, int style);
	void (*DrawTextWithCursor)(const char *text, int maxChars, Font_s *font, float x, float y, float xScale, float yScale, const float *color, int style, int cursorPos, char cursor);
	void (*DObjGetSurfMaterials)(DObj_s *obj, int lod, Material **matHandleArray);
	void (*DObjReplaceMaterial)(DObj_s *obj, int lod, int surfaceIndex, Material *material);
	const char * (*ParseSunLight)(void *params, const char *text);
#ifdef EFFECTSED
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
#else
	Material *(*Material_Duplicate)(Material *mtlCopy, const char *name);
	void (*DuplicateFont)(Font_s *fontCopy, const char *name);
	void (*reserved[10])();
	XSurface *(*XModelReadSurface)(XModel *model, int *partBits, const unsigned char **pos, void *(*Alloc)(int));
	Material *(*LoadXSkins)(XModel *model);
	void *XSurfaceGetVerts;
	void *XSurfaceGetTris;
	void *XSurfaceGetNumTris;
	void *XSurfaceGetNumVerts;
	void (*SyncRenderThread)();
	void (*AbortRenderCommands)();
	int (*IsGpuFenceFinished)();
	int (*GpuSyncDelay)();
	void (*SetLodOrigin)(const refdef_s *refdef);
#endif
};

extern refexport_t re;

#ifdef W32_CLIENT
struct GfxBrushModel
{
	vec3_t bounds[2];
	int surfaceCount;
	int startSurfIndex;
};

struct Image_MemUsage
{
	int total;
	int lightmap;
	int minspec;
};

struct trStatistics_t
{
	int c_indexes;
	int c_fxIndexes;
	int c_viewIndexes;
	int c_shadowIndexes;
	int c_vertexes;
	int c_batches;
	int c_refents;
	float dc;
	struct Image_MemUsage c_imageUsage;
};

struct trXSkin_t
{
	Material **materialHandles;
};

enum e_status
{
	FMV_IDLE = 0,
	FMV_PLAY = 1,
	FMV_EOF = 2,
	FMV_ID_BLT = 3,
	FMV_ID_IDLE = 4,
	FMV_LOOPED = 5,
	FMV_ID_WAIT = 6
};

#ifdef COD2SP
struct refimport_t
{
	void (*Printf)(int print_level, const char *fmt, ...);
	void (*Error)(errorParm_t code, const char *fmt, ...);
	int (*Milliseconds)();
	void * (*Hunk_AllocInternal)(int size);
	void * (*Hunk_AllocateTempMemoryInternal)(int size);
	void * (*Z_MallocInternal)(int size);
	void (*Z_FreeInternal)(void *ptr);
	void * (*Hunk_AllocAlignInternal)(int size, int align);
	void * (*Z_VirtualReserveInternal)(int size);
	void (*Z_VirtualCommitInternal)(void *ptr, int size);
	void (*Z_VirtualDecommitInternal)(void *ptr, int size);
	void (*Z_VirtualFreeInternal)(void *ptr);
	void (*Hunk_FreeTempMemory)(void *buf);
	void (*Hunk_ClearTempMemory)();
	int (*Hunk_HideTempMemory)();
	void (*Hunk_ShowTempMemory)(void *mark);
	void * (*Hunk_AllocateTempMemoryHighInternal)(int size);
	void (*Hunk_ClearTempMemoryHigh)();
	void (*HiAlloc)();
	void (*HiSetOffset)();
	void (*HiOffToPtr)();
	void (*Sys_DirectXFatalError)();
	void (*Sys_ShowSplashWindow)();
	void (*Sys_HideSplashWindow)();
	void (*Sys_LoadingKeepAlive)();
	const dvar_t * (*Dvar_FindVar)(const char *dvarName);
	const dvar_t * (*Dvar_RegisterBool)(const char *dvarName, int value, int flags);
	const dvar_t * (*Dvar_RegisterInt)(const char *dvarName, int value, int min, int max, int flags);
	const dvar_t * (*Dvar_RegisterFloat)(const char *dvarName, float value, float min, float max, int flags);
	const dvar_t * (*Dvar_RegisterString)(const char *dvarName, const char *value, int flags);
	const dvar_t * (*Dvar_RegisterEnum)(const char *dvarName, const char **valueList, int defaultIndex, int flags);
	const dvar_t * (*Dvar_RegisterColor)(const char *dvarName, float r, float g, float b, float a, int flags);
	const dvar_t * (*Dvar_RegisterVec2)(const char *dvarName, float x, float y, float min, float max, int flags);
	const dvar_t * (*Dvar_RegisterVec3)(const char *dvarName, float x, float y, float z, float min, float max, int flags);
	const dvar_t * (*Dvar_RegisterVec4)(const char *dvarName, float x, float y, float z, float w, float min, float max, int flags);
	void (*Dvar_UnregisterSystem)(int sysFlag);
	void (*Dvar_ChangeResetValue)(const dvar_t *dvar, DvarValue value);
	int (*Dvar_IsAtDefaultValue)(const dvar_t *dvar);
	void (*Dvar_ClearModified)(const dvar_t *dvar);
	void (*Dvar_SetModified)(const dvar_t *dvar);
	void (*Dvar_UpdateEnumDomain)(const dvar_t *dvar, const char **stringTable);
	void (*Dvar_SetBool)(const dvar_t *dvar, int value);
	void (*Dvar_SetInt)(const dvar_t *dvar, int value);
	void (*Dvar_SetFloat)(const dvar_t *dvar, float value);
	void (*Dvar_SetString)(const dvar_t *dvar, const char *value);
	void (*Dvar_SetColor)(const dvar_t *dvar, float r, float g, float b, float a);
	void (*Dvar_SetVec2)(const dvar_t *dvar, float x, float y);
	void (*Dvar_SetVec3)(const dvar_t *dvar, float x, float y, float z);
	void (*Dvar_SetVec4)(const dvar_t *dvar, float x, float y, float z, float w);
	void (*Dvar_SetFromString)(const dvar_t *dvar, const char *string);
	void (*Dvar_SetBoolByName)(const char *name, int value);
	void (*Dvar_SetIntByName)(const char *name, int value);
	void (*Dvar_SetFloatByName)(const char *name, float value);
	void (*Dvar_SetStringByName)(const char *dvarName, const char *value);
	void (*Dvar_SetColorByName)(const char *dvarName, int r, int g, int b, int a);
	void (*Dvar_SetVec2ByName)(const char *dvarName, float x, float y);
	void (*Dvar_SetVec3ByName)(const char *dvarName, float x, float y, float z);
	void (*Dvar_SetVec4ByName)(const char *dvarName, float x, float y, float z, float w);
	void (*Dvar_SetFromStringByName)(const char *dvarName, const char *value);
	int (*Dvar_GetBool)(const char *dvarName);
	int (*Dvar_GetInt)(const char *dvarName);
	float (*Dvar_GetFloat)(const char *name);
	const char * (*Dvar_GetString)(const char *dvarName);
	const char * (*Dvar_GetVariantString)(const char *dvarName);
	const char * (*Dvar_EnumToString)(dvar_t *dvar);
	void (*Dvar_Reset)(void *dvar, int source);
	void (*Cmd_AddCommand)(const char *cmdName, xcommand_t function);
	void (*Cmd_RemoveCommand)(const char *cmdName);
	int (*Cmd_Argc)();
	char * (*Cmd_Argv)(int arg);
	void (*Cbuf_ExecuteText)(int exec_when, const char *text);
	int (*Com_SaveDvarsToBuffer)(const char **dvar_names, int count, char *buf, int bufsize);
	int (*Com_LoadDvarsFromBuffer)(const char **dvar_names, int count, const char *buf, const char *path);
	void * (*Com_GetBsp)(int *fileSize, unsigned int *checksum);
	unsigned int (*SEH_ReadCharFromString)(const char **ppsText, int *pbIsTrailingPunctuation);
	void (*CL_UpdateDebugData)();
	void (*CL_FlushDebugData)(int fromServer);
	void (*StatMon_Warning)(int type, int duration, const char *materialName);
	int (*FS_ReadFile)(const char *qpath, void **buffer);
	void (*FS_FreeFile)(void *buffer);
	int (*FS_FOpenFileRead)(const char *filename, fileHandle_t *file, int uniqueFILE);
	char ** (*FS_ListFiles)(const char *path, const char *extension, int behavior, int *numfiles, int allocTrackType);
	void (*FS_FreeFileList)(char **list, int allocTrackType);
	int (*FS_FileExists)(const char *path);
	int (*FS_WriteFile)(const char *path, const void *buffer, int size);
	int (*FS_FOpenFileByMode)(const char *qpath, fileHandle_t *f, fsMode_t mode);
	void (*FS_FCloseFile)(fileHandle_t h);
	int (*FS_Read)(void *buffer, int len, fileHandle_t h);
	int (*FS_Write)(const void *buf, int len, int fh);
	void (*CM_SaveLump)(int lumpnum, byte *newLump, int size, int *checksum);
	void (*CM_BoxTrace)(trace_t *results, const vec_t *start, const vec_t *end, const vec_t *mins, const vec_t *maxs, clipHandle_t model, int brushmask);
	int (*CM_BoxSightTrace)(int oldHitNum, const vec_t *start, const vec_t *end, const vec_t *mins, const vec_t *maxs, clipHandle_t model, int brushmask);
	int (*CM_RayTriangleIntersect)();
	struct XModel * (*XModelPrecache)(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int));
	int (*XModelGetSurfaces)(const XModel *model, struct XSurface_s ***surfaces, int lod, int **partBits);
	int (*XModelBad)(const XModel *model);
	void (*Hunk_OverrideDataForFile)(int type, const char *name, void *data);
	int (*XModelGetNumLods)(const XModel *model);
	void (*XModelSetTestLods)(int lodLevel, float dist);
	int (*XModelGetLodForDist)(const XModel *model, float dist);
	float (*XModelGetLodOutDist)(const XModel *model);
	const char * (*XModelGetSurfaceName)(const XModel *model, int subMatIndex, int lod);
	const char * (*XModelGetName)(const XModel *model);
	unsigned char (*XModelGetFlags)(const XModel *model);
	int (*XModelNumBones)(const XModel *model);
	const trXSkin_t * (*XModelGetSkins)(const XModel *model);
	int (*XModelGetMemUsage)(const XModel *model);
	const char * (*XModelGetLodName)(const XModel *model, int lod);
	void * (*XModelGetBasePose)(const XModel *model);
	void * (*XModelGetBasePoseBone)(const XModel *model, int skelMatBoneOffset);
	int (*DObjBad)(const DObj *obj);
	void (*DB_EnumXAssets)(int type, void (*func)(union XAssetHeader, void *), void *data, int overrides);
	void *(*Sys_GetValue)(int valueIndex);
	int (*Sys_IsMainThread)();
	int (*Sys_IsRenderThread)();
	void (*Sys_ResumeThread)(int index);
	int (*Sys_SpawnRenderThread)(void (*threadMain)(void));
	void (*Sys_FrontEndSleep)(void);
	void (*Sys_ReleaseThreadOwnership)(void);
	void (*Sys_WakeRenderer)(int value);
	void (*Sys_WaitRenderer)(void);
	void (*Sys_StopRenderer)(void);
	long (*Sys_RendererSleep)(void);
	int (*Sys_FinishRenderer)(void);
	void (*Sys_WaitBackendEvent)(void);
	void (*Sys_RenderCompleted)(void);
	void (*DObjGetBounds)(const DObj *obj, vec_t *mins, vec_t *maxs);
	void * (*DObjGetSurface)(const DObj *obj, int modelIndex, int subMatIndex, int lod);
	int (*DObjGetNumModels)(const DObj *obj);
	int (*DObjGetNumSurfaces)(const DObj *obj, char *lods);
	int (*DObjGetSurfaces)(const DObj *obj, void *surfaces, int *partBits, char *lods);
	int * (*DObjGetPartBits)();
	void * (*DObjGetRotTransArray)(const DObj *obj);
	int (*DObjSkelAreBonesUpToDate)(const DObj *obj, int *partBits);
	int (*DObjGetMatOffset)(const DObj *obj, int modelIndex);
	struct XModel * (*DObjGetModel)(const DObj *obj, int modelIndex);
	const char * (*DObjGetSurfaceName)(DObj *obj, int modelIndex, int subMatIndex, int lod);
	void (*DObjCreate)(DObjModel_s *dobjModels, unsigned int numModels, XAnimTree_s *tree, char *buf, unsigned int entnum);
	int (*DObjGetAllocSkelSize)(const DObj *obj);
	void (*DObjCreateSkel)(const DObj *obj, char *buf, int timeStamp);
	void (*DObjCalcAnim)();
	void (*DObjCalcSkel)();
	int (*DObjNumBones)(const DObj *obj);
	void (*DObjGetBoneInfo)(const DObj *obj, void *boneInfo);
	int (*DObjGetLodForDist)(const DObj *obj, int modelIndex, float dist);
	float (*DObjGetLodOutDist)(const DObj *obj);
	void (*DObjCompleteHierarchyBits)(const DObj *obj, int *partBits);
	void (*DObjSetModel)(DObj *obj, const XModel *model);
	void (*CIN_UploadCinematic)(int handle);
	int (*CIN_PlayCinematic)(const char *arg, int x, int y, int w, int h, int systemBits);
	e_status (*CIN_RunCinematic)(int handle);
	void (*CG_DObjCalcPose)();
	void (*CG_CullIn)();
	void (*CG_UsedDObjCalcPose)();
	void (*CG_AddMarks)();
	void (*GetRealWidthFromVirtualWidth)();
	void (*GetRealHeightFromVirtualHeight)();
	void (*GetVirtualWidthFromRealWidth)();
	void (*GetVirtualHeightFromRealHeight)();
	void * (*CM_GetPlaneNum)(int planeNum);
	void (*slot148)();
	void (*slot149)();
	void (*slot150)();
	void (*slot151)();
	void (*slot152)();
	void (*slot153)();
	void (*slot154)();
	void (*slot155)();
	void (*slot156)();
	void (*slot157)();
	void (*slot158)();
	void (*slot159)();
	void (*slot160)();
	void (*slot161)();
	void (*slot162)();
	void (*slot163)();
	void (*slot164)();
	void (*FX_UpdateNonBolt)();
	void (*FX_UpdateBolt)();
	void (*FX_UpdateAndDraw)();
};
#else
struct refimport_t
{
	void (*Printf)(int print_level, const char *fmt, ...);
	void (*Error)(errorParm_t code, const char *fmt, ...);
	int (*Milliseconds)();
	void * (*Hunk_AllocInternal)(int size);
	void * (*Hunk_AllocateTempMemoryInternal)(int size);
	void * (*Z_MallocInternal)(int size);
	void (*Z_FreeInternal)(void *ptr);
	void * (*Hunk_AllocAlignInternal)(int size, int align);
	void * (*Z_VirtualReserveInternal)(int size);
	void (*Z_VirtualCommitInternal)(void *ptr, int size);
	void (*Z_VirtualDecommitInternal)(void *ptr, int size);
	void (*Z_VirtualFreeInternal)(void *ptr);
	void (*Hunk_FreeTempMemory)(void *buf);
	void (*Hunk_ClearTempMemory)();
	int (*Hunk_HideTempMemory)();
	void (*Hunk_ShowTempMemory)(void *mark);
	void * (*Hunk_AllocateTempMemoryHighInternal)(int size);
	void (*Hunk_ClearTempMemoryHigh)();
	void (*HiAlloc)();
	void (*HiSetOffset)();
	void (*HiOffToPtr)();
	void (*Sys_DirectXFatalError)();
	void (*Sys_ShowSplashWindow)();
	void (*Sys_HideSplashWindow)();
	void (*Sys_LoadingKeepAlive)();
	const dvar_t * (*Dvar_FindVar)(const char *dvarName);
	const dvar_t * (*Dvar_RegisterBool)(const char *dvarName, int value, int flags);
	const dvar_t * (*Dvar_RegisterInt)(const char *dvarName, int value, int min, int max, int flags);
	const dvar_t * (*Dvar_RegisterFloat)(const char *dvarName, float value, float min, float max, int flags);
	const dvar_t * (*Dvar_RegisterString)(const char *dvarName, const char *value, int flags);
	const dvar_t * (*Dvar_RegisterEnum)(const char *dvarName, const char **valueList, int defaultIndex, int flags);
	const dvar_t * (*Dvar_RegisterColor)(const char *dvarName, float r, float g, float b, float a, int flags);
	const dvar_t * (*Dvar_RegisterVec2)(const char *dvarName, float x, float y, float min, float max, int flags);
	const dvar_t * (*Dvar_RegisterVec3)(const char *dvarName, float x, float y, float z, float min, float max, int flags);
	const dvar_t * (*Dvar_RegisterVec4)(const char *dvarName, float x, float y, float z, float w, float min, float max, int flags);
	void (*Dvar_UnregisterSystem)(int sysFlag);
	void (*Dvar_ChangeResetValue)(const dvar_t *dvar, DvarValue value);
	int (*Dvar_IsAtDefaultValue)(const dvar_t *dvar);
	void (*Dvar_ClearModified)(const dvar_t *dvar);
	void (*Dvar_SetModified)(const dvar_t *dvar);
	void (*Dvar_UpdateEnumDomain)(const dvar_t *dvar, const char **stringTable);
	void (*Dvar_SetBool)(const dvar_t *dvar, int value);
	void (*Dvar_SetInt)(const dvar_t *dvar, int value);
	void (*Dvar_SetFloat)(const dvar_t *dvar, float value);
	void (*Dvar_SetString)(const dvar_t *dvar, const char *value);
	void (*Dvar_SetColor)(const dvar_t *dvar, float r, float g, float b, float a);
	void (*Dvar_SetVec2)(const dvar_t *dvar, float x, float y);
	void (*Dvar_SetVec3)(const dvar_t *dvar, float x, float y, float z);
	void (*Dvar_SetVec4)(const dvar_t *dvar, float x, float y, float z, float w);
	void (*Dvar_SetFromString)(const dvar_t *dvar, const char *string);
	void (*Dvar_SetBoolByName)(const char *name, int value);
	void (*Dvar_SetIntByName)(const char *name, int value);
	void (*Dvar_SetFloatByName)(const char *name, float value);
	void (*Dvar_SetStringByName)(const char *dvarName, const char *value);
	void (*Dvar_SetColorByName)(const char *dvarName, int r, int g, int b, int a);
	void (*Dvar_SetVec2ByName)(const char *dvarName, float x, float y);
	void (*Dvar_SetVec3ByName)(const char *dvarName, float x, float y, float z);
	void (*Dvar_SetVec4ByName)(const char *dvarName, float x, float y, float z, float w);
	void (*Dvar_SetFromStringByName)(const char *dvarName, const char *value);
	int (*Dvar_GetBool)(const char *dvarName);
	int (*Dvar_GetInt)(const char *dvarName);
	float (*Dvar_GetFloat)(const char *name);
	const char * (*Dvar_GetString)(const char *dvarName);
	const char * (*Dvar_GetVariantString)(const char *dvarName);
	const char * (*Dvar_EnumToString)(dvar_t *dvar);
	void (*Dvar_Reset)(void *dvar, int source);
	void (*Cmd_AddCommand)(const char *cmdName, xcommand_t function);
	void (*Cmd_RemoveCommand)(const char *cmdName);
	int (*Cmd_Argc)();
	char * (*Cmd_Argv)(int arg);
	void (*Cbuf_ExecuteText)(int exec_when, const char *text);
	int (*Com_SaveDvarsToBuffer)(const char **dvar_names, int count, char *buf, int bufsize);
	int (*Com_LoadDvarsFromBuffer)(const char **dvar_names, int count, const char *buf, const char *path);
	void * (*Com_GetBsp)(int *fileSize, unsigned int *checksum);
	unsigned int (*SEH_ReadCharFromString)(const char **ppsText, int *pbIsTrailingPunctuation);
	void (*CL_UpdateDebugData)();
	void (*CL_FlushDebugData)(int fromServer);
	void (*StatMon_Warning)(int type, int duration, const char *materialName);
	int (*FS_ReadFile)(const char *qpath, void **buffer);
	void (*FS_FreeFile)(void *buffer);
	int (*FS_FOpenFileRead)(const char *filename, fileHandle_t *file, int uniqueFILE);
	char ** (*FS_ListFiles)(const char *path, const char *extension, int behavior, int *numfiles, int allocTrackType);
	void (*FS_FreeFileList)(char **list, int allocTrackType);
	int (*FS_FileExists)(const char *path);
	int (*FS_WriteFile)(const char *path, const void *buffer, int size);
	int (*FS_FOpenFileByMode)(const char *qpath, fileHandle_t *f, fsMode_t mode);
	void (*FS_FCloseFile)(fileHandle_t h);
	int (*FS_Read)(void *buffer, int len, fileHandle_t h);
	int (*FS_Write)(const void *buf, int len, int fh);
	void (*CM_SaveLump)(int lumpnum, byte *newLump, int size, int *checksum);
	void (*CM_BoxTrace)(trace_t *results, const vec_t *start, const vec_t *end, const vec_t *mins, const vec_t *maxs, clipHandle_t model, int brushmask);
	int (*CM_BoxSightTrace)(int oldHitNum, const vec_t *start, const vec_t *end, const vec_t *mins, const vec_t *maxs, clipHandle_t model, int brushmask);
	int (*CM_RayTriangleIntersect)();
	struct XModel * (*XModelPrecache)(const char *name, void *(*Alloc)(int), void *(*AllocColl)(int));
	int (*XModelGetSurfaces)(const XModel *model, struct XSurface_s ***surfaces, int lod, int **partBits);
	int (*XModelBad)(const XModel *model);
	void (*Hunk_OverrideDataForFile)(int type, const char *name, void *data);
	int (*XModelGetNumLods)(const XModel *model);
	void (*XModelSetTestLods)(int lodLevel, float dist);
	int (*XModelGetLodForDist)(const XModel *model, float dist);
	float (*XModelGetLodOutDist)(const XModel *model);
	const char * (*XModelGetSurfaceName)(const XModel *model, int subMatIndex, int lod);
	const char * (*XModelGetName)(const XModel *model);
	unsigned char (*XModelGetFlags)(const XModel *model);
	int (*XModelNumBones)(const XModel *model);
	const trXSkin_t * (*XModelGetSkins)(const XModel *model);
	int (*XModelGetMemUsage)(const XModel *model);
	const char * (*XModelGetLodName)(const XModel *model, int lod);
	void * (*XModelGetBasePose)(const XModel *model);
	void * (*XModelGetBasePoseBone)(const XModel *model, int skelMatBoneOffset);
	int (*DObjBad)(const DObj *obj);
	void (*DB_EnumXAssets)(int type, void (*func)(union XAssetHeader, void *), void *data, int overrides);
	void *(*Sys_GetValue)(int valueIndex);
	int (*Sys_IsMainThread)();
	int (*Sys_IsRenderThread)();
	void (*Sys_ResumeThread)(int index);
	int (*Sys_SpawnRenderThread)(void (*threadMain)(void));
	void (*Sys_FrontEndSleep)(void);
	void (*Sys_ReleaseThreadOwnership)(void);
	void (*Sys_WakeRenderer)(int value);
	void (*Sys_WaitRenderer)(void);
	void (*Sys_StopRenderer)(void);
	long (*Sys_RendererSleep)(void);
	int (*Sys_FinishRenderer)(void);
	void (*Sys_WaitBackendEvent)(void);
	void (*Sys_RenderCompleted)(void);
	void (*DObjGetBounds)(const DObj *obj, vec_t *mins, vec_t *maxs);
	void * (*DObjGetSurface)(const DObj *obj, int modelIndex, int subMatIndex, int lod);
	int (*DObjGetNumModels)(const DObj *obj);
	int (*DObjGetNumSurfaces)(const DObj *obj, char *lods);
	int (*DObjGetSurfaces)(const DObj *obj, void *surfaces, int *partBits, char *lods);
	int * (*DObjGetPartBits)();
	void * (*DObjGetRotTransArray)(const DObj *obj);
	int (*DObjSkelAreBonesUpToDate)(const DObj *obj, int *partBits);
	int (*DObjGetMatOffset)(const DObj *obj, int modelIndex);
	struct XModel * (*DObjGetModel)(const DObj *obj, int modelIndex);
	const char * (*DObjGetSurfaceName)(DObj *obj, int modelIndex, int subMatIndex, int lod);
	void (*DObjCreate)(DObjModel_s *dobjModels, unsigned int numModels, XAnimTree_s *tree, char *buf, unsigned int entnum);
	int (*DObjGetAllocSkelSize)(const DObj *obj);
	void (*DObjCreateSkel)(const DObj *obj, char *buf, int timeStamp);
	void (*DObjCalcAnim)();
	void (*DObjCalcSkel)();
	int (*DObjNumBones)(const DObj *obj);
	void (*DObjGetBoneInfo)(const DObj *obj, void *boneInfo);
	int (*DObjGetLodForDist)(const DObj *obj, int modelIndex, float dist);
	float (*DObjGetLodOutDist)(const DObj *obj);
	void (*DObjCompleteHierarchyBits)(const DObj *obj, int *partBits);
	void (*DObjSetModel)(DObj *obj, const XModel *model);
	void (*CIN_UploadCinematic)(int handle);
	int (*CIN_PlayCinematic)(const char *arg, int x, int y, int w, int h, int systemBits);
	e_status (*CIN_RunCinematic)(int handle);
	void (*CG_DObjCalcPose)();
	void (*CG_CullIn)();
	void (*CG_UsedDObjCalcPose)();
	void (*CG_AddMarks)();
	void (*GetRealWidthFromVirtualWidth)();
	void (*GetRealHeightFromVirtualHeight)();
	void (*GetVirtualWidthFromRealWidth)();
	void (*GetVirtualHeightFromRealHeight)();
	void * (*CM_GetPlaneNum)(int planeNum);
	void (*slot148)();
	void (*slot149)();
	void (*slot150)();
	void (*slot151)();
	void (*slot152)();
	void (*slot153)();
	void (*slot154)();
	void (*slot155)();
	void (*slot156)();
	void (*slot157)();
	void (*slot158)();
	void (*slot159)();
	void (*slot160)();
	void (*slot161)();
	void (*slot162)();
	void (*slot163)();
	void (*slot164)();
	void (*FX_UpdateNonBolt)();
	void (*FX_UpdateBolt)();
	void (*FX_UpdateAndDraw)();
	const char * (*CL_GetHudMsgIconMaterialName)(int index);
};
#endif

struct Glyph
{
	short unsigned int letter;
	signed char x0;
	signed char y0;
	byte dx;
	byte pixelWidth;
	byte pixelHeight;
	float s0;
	float t0;
	float s1;
	float t1;
};

typedef struct Font_s Font_t;
struct Font_s
{
	const char *name;
	int pixelHeight;
	int glyphCount;
	Material *material;
	Glyph *glyphs;
};

struct trDebugLine_t
{
	vec3_t start;
	vec3_t end;
	vec4_t color;
	qboolean depthTest;
};

struct trDebugString_t
{
	vec3_t xyz;
	vec4_t color;
	float scale;
	char text[96];
};
#endif