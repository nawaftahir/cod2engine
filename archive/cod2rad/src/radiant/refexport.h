// Renderer export table `re` (0x59c300, 0x1fc bytes, filled by GetRefAPI). Only the slots used so far are typed.
#ifndef REFEXPORT_H
#define REFEXPORT_H

#ifndef _WINDEF_
struct HWND__;
typedef struct HWND__ *HWND;
#endif

// Packed RGBA colour as written by R_ConvertColorToBytes
union GfxColor
{
    unsigned int packed;
    unsigned char array[4];
};

struct refexport_t
{
    void (*shutdown)(int destroyWindow);
    void (*R_BeginRegistration)(int *config);
    struct XModel *(*R_RegisterModel)(const char *name);
    void *pad00c;
    void *(*Material_RegisterHandle)(const char *name, int type, int flags);
    void *pad014;
    char (*Material_IsDefault)(void *handle);
    void *pad01c[(0x94 - 0x1c) / 4];
    void (*R_AddCmdSetMaterialColor)(const float *color);
    void (*R_AddCmdDrawStretchPic)(float x, float y, float w, float h, float s0, float t0, float s1, float t1,
                     const float *color, void *material);
    void *pad09c[(0xac - 0x9c) / 4];
    void (*BeginScene)();
    void (*EndScene)();
    void *pad0b4[(0xc4 - 0xb4) / 4];
    void (*ClearScreen)(int mask, const float *color, float depth, int stencil);
    void *pad0c8[(0xdc - 0xc8) / 4];
    void *(*R_RegisterFont)(const char *name, int imageTrack);
    void *pad0e0[(0x114 - 0xe0) / 4];
    int (*R_TextHeight)(void *font);
    void (*R_DrawText)(const char *text, int maxChars, void *font, float x, float y,
                      float xScale, float yScale, const float *color, int style);
    void (*DrawText)(const char *text, void *font, const float *origin, const float *right, const float *up, const float *color);
    void *pad120[(0x138 - 0x120) / 4];
    void (*Material_GetInfo)(void *handle, struct RadMtlInfo *info);
    void (*R_InitRendererForWindow)(HWND hwnd);
    bool (*BeginWindow)(HWND hwnd);
    void (*EndWindow)(HWND hwnd);
    void (*ResizeWindow)(HWND hwnd, int width, int height);
    void (*R_EnableRendering)();
    void (*R_DisableRendering)();
    void (*SetupZ)(const float *origin, const float *axis, float scale);
    void (*SetupCamera)(const float *origin, float (*axis)[3], float fovX, float fovY);
    void (*DrawPoints)(int count, int size, const void *verts);
    void (*AddLines)(int count, int width, const void *verts);
    void (*DrawTris)(void *material, int a, unsigned short indexCount, const unsigned short *indices, unsigned short vertCount,
                     float (*xyzw)[4], float (*normal)[3], const unsigned int *colors, float (*st)[2]);
    void (*ColorToBytes)(const float *color, void *out);
    void *pad16c[(0x174 - 0x16c) / 4];
    void (*R_ReloadImages)();
    void (*BeginBrushes)();
    void (*EndBrushes)();
    void (*Editor_AddGeoFace)(void *material, int a, int b, void *c);
    void (*Editor_AddGeoBackFace)(void *material, int a, int b, void *c);
    void (*Editor_AddMesh)(void *material, int a, int vertCount, void *vertHandle, int indexCount, unsigned short *indices);
    void *(*Editor_AddModelInst)(void *model, const struct orientation_t *orient, float scale);
    void (*Editor_RemoveModelInst)(void *modelInst);
    void (*Editor_UpdateModelInst)(void *modelInst, const struct orientation_t *orient, float scale);
    void (*Editor_GetModelInstBounds)(void *modelInst, float *mins, float *maxs);
    void (*Editor_SkinModelInst)(void *material, int a, int b, int c);
    int (*Editor_GetModelTris)(void *model, float (*verts)[3], int maxVerts, unsigned short *indices, int maxIndices);
    void *pad1a4;
    void *(*Editor_AllocVertices)(int material, int vertCount, float *xyz, float *tangent, float *binormal, float *normal, float *st, unsigned int *color);
    void (*R_Ed_FreeVertices)(void *material, int vertCount, void *vertHandle);
    void (*Editor_FreeVertexBuffers)();
    void *(*AllocLoad_XSurface)(void);
    void (*Load_XSurfaceGlue)(void *, int);
    void *pad1bc[(0x1dc - 0x1bc) / 4];
    struct XSurface *(*XModelReadSurface)(struct XModel *, int *, const unsigned char **, void *(*)(int));
    struct Material *(*R_LoadXSkins)(struct XModel *);
    void *pad1e4[(0x1fc - 0x1e4) / 4];
};
typedef char RefExportSize[(sizeof(refexport_t) == 0x1fc / 4 * sizeof(void *)) ? 1 : -1];
extern refexport_t re;

#endif
