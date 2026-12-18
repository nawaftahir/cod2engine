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
    unsigned char pad00c[4];
    void *(*Material_RegisterHandle)(const char *name, int type, int flags);
    unsigned char pad014[4];
    char (*Material_IsDefault)(void *handle);
    unsigned char pad01c[0x94 - 0x1c];
    void (*R_AddCmdSetMaterialColor)(const float *color);
    void (*R_AddCmdDrawStretchPic)(float x, float y, float w, float h, float s0, float t0, float s1, float t1,
                     const float *color, void *material);
    unsigned char pad09c[0xac - 0x9c];
    void (*BeginScene)();
    void (*EndScene)();
    unsigned char pad0b4[0xc4 - 0xb4];
    void (*ClearScreen)(int mask, const float *color, float depth, int stencil);
    unsigned char pad0c8[0xdc - 0xc8];
    void *(*R_RegisterFont)(const char *name, int imageTrack);
    unsigned char pad0e0[0x114 - 0xe0];
    int (*R_TextHeight)(void *font);
    void (*R_DrawText)(const char *text, int maxChars, void *font, float x, float y,
                      float xScale, float yScale, const float *color, int style);
    void (*DrawText)(const char *text, void *font, const float *origin, const float *right, const float *up, const float *color);
    unsigned char pad120[0x138 - 0x120];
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
    unsigned char pad16c[0x174 - 0x16c];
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
    unsigned char pad1a4[4];
    void *(*Editor_AllocVertices)(int material, int vertCount, float *xyz, float *tangent, float *binormal, float *normal, float *st, unsigned int *color);
    void (*R_Ed_FreeVertices)(void *material, int vertCount, void *vertHandle);
    void (*Editor_FreeVertexBuffers)();
    void *(*AllocLoad_XSurface)(void);
    void (*Load_XSurfaceGlue)(void *, int);
    unsigned char pad1bc[0x1dc - 0x1bc];
    struct XSurface *(*XModelReadSurface)(struct XModel *, int *, const unsigned char **, void *(*)(int));
    struct Material *(*R_LoadXSkins)(struct XModel *);
    unsigned char pad1e4[0x1fc - 0x1e4];
};
typedef char RefExportSize[(sizeof(refexport_t) == 0x1fc) ? 1 : -1];
extern refexport_t re;

#endif
