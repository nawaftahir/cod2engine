#ifndef REFEXPORT_H
#define REFEXPORT_H

#ifndef _WINDEF_
struct HWND__;
typedef struct HWND__ *HWND;
#endif

union GfxColor
{
    unsigned int packed;
    unsigned char array[4];
};

struct refexport_t
{
    void (*Shutdown)(int destroyWindow);
    void (*BeginRegistration)(int *config);
    struct XModel *(*RegisterModel)(const char *name);
    void *RegisterInlineModel;
    void *(*RegisterMaterial)(const char *name, int type, int flags);
    void *RegisterRawImage;
    char (*Material_IsDefault)(void *handle);
    void *pad01c[(0x94 - 0x1c) / 4];
    void (*SetMaterialColor)(const float *color);
    void (*DrawStretchPic)(float x, float y, float w, float h, float s0, float t0, float s1, float t1,
                     const float *color, void *material);
    void *pad09c[(0xac - 0x9c) / 4];
    void (*BeginFrame)();
    void (*EndFrame)();
    void *pad0b4[(0xc4 - 0xb4) / 4];
    void (*ClearScreen)(int mask, const float *color, float depth, int stencil);
    void *pad0c8[(0xdc - 0xc8) / 4];
    void *(*RegisterFont)(const char *name, int imageTrack);
    void *pad0e0[(0x114 - 0xe0) / 4];
    int (*TextHeight)(void *font);
    void (*DrawText)(const char *text, int maxChars, void *font, float x, float y,
                      float xScale, float yScale, const float *color, int style);
    void (*DrawTextInSpace)(const char *text, void *font, const float *origin, const float *right, const float *up, const float *color);
    void *pad120[(0x138 - 0x120) / 4];
    void (*Material_GetInfo)(void *handle, struct RadMtlInfo *info);
    void (*InitRendererForWindow)(HWND hwnd);
    bool (*SetupRendertarget_CheckDevice)(HWND hwnd);
    void (*CheckTargetWindow)(HWND hwnd);
    void (*ResizeWindow)(HWND hwnd, int width, int height);
    void (*EnableRendering)();
    void (*DisableRendering)();
    void (*Ed_SetupZ)(const float *origin, const float *axis, float scale);
    void (*Ed_SetupCamera)(const float *origin, float (*axis)[3], float fovX, float fovY);
    void (*DrawPoints)(int count, int size, const void *verts);
    void (*AddLines)(int count, int width, const void *verts);
    void (*DrawTriangles)(void *material, int a, unsigned short indexCount, const unsigned short *indices, unsigned short vertCount,
                     float (*xyzw)[4], float (*normal)[3], const unsigned int *colors, float (*st)[2]);
    void (*ColorToBytes)(const float *color, void *out);
    void *pad16c[(0x174 - 0x16c) / 4];
    void (*ReloadImages)();
    void (*EdBeginSurfs)();
    void (*EdEndSurfs)();
    void (*EdAddFace)(void *material, int a, int b, void *c);
    void (*EdAddBackFace)(void *material, int a, int b, void *c);
    void (*EdAddMesh)(void *material, int a, int vertCount, void *vertHandle, int indexCount, unsigned short *indices);
    void *(*EdAddModelInst)(void *model, const struct orientation_t *orient, float scale);
    void (*EdRemoveModelInst)(void *modelInst);
    void (*EdMoveModelInst)(void *modelInst, const struct orientation_t *orient, float scale);
    void (*EdGetModelInstBounds)(void *modelInst, float *mins, float *maxs);
    void (*EdAddModel)(void *material, int a, int b, int c);
    int (*EdGetModelTris)(void *model, float (*verts)[3], int maxVerts, unsigned short *indices, int maxIndices);
    void *EdReserveVertices;
    void *(*EdAllocVertices)(int material, int vertCount, float *xyz, float *tangent, float *binormal, float *normal, float *st, unsigned int *color);
    void (*EdFreeVertices)(void *material, int vertCount, void *vertHandle);
    void (*EdShutdownVertexBuffers)();
    void *(*AllocLoad_XSurface)(void);
    void (*Load_XSurfaceGlue)(void *, int);
    void *pad1bc[(0x1dc - 0x1bc) / 4];
    struct XSurface_s *(*XModelReadSurface)(struct XModel *, int *, const unsigned char **, void *(*)(int));
    struct Material *(*R_LoadXSkins)(struct XModel *);
    void *pad1e4[(0x1fc - 0x1e4) / 4];
};
typedef char RefExportSize[(sizeof(refexport_t) == 0x1fc / 4 * sizeof(void *)) ? 1 : -1];
extern refexport_t re;

#endif
