#pragma once

int R_HashAssetName(const char *name);
extern "C" int I_stricmp(const char *first, const char *second);
int Image_GetCardMemoryAmount(int imageFlags, D3DFORMAT format, int width, int height, int depth);
void Image_TrackFullscreenTexture(GfxImage *image, int picmip, D3DFORMAT format);
void Image_TrackTexture(GfxImage *image, int imageFlags, D3DFORMAT format, int width, int height, int depth);
void Image_UploadBaseLevel(GfxImage *image, const byte *pixels, D3DFORMAT format);
D3DCUBEMAP_FACES Image_CubemapFace(int face);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face, unsigned int mipLevel, const unsigned char *src);
GfxImage *Image_AllocProg(int imageProgType, unsigned char category);
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
GfxImage *Image_AllocTemp();
void Image_FreeTemp(GfxImage *image);
void Image_Release(GfxImage *image);
void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_Create3DTexture(GfxImage *image, unsigned short width, unsigned short height, unsigned short depth, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_CreateCubeTexture(GfxImage *image, unsigned short edgeLen, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
#ifdef GFX_TOOLS
typedef unsigned short RenderTargetSize;
#else
typedef int RenderTargetSize;
#endif
void Image_SetupRenderTarget(GfxImage *image, RenderTargetSize width, RenderTargetSize height, D3DFORMAT format);
void Image_SetupSystem(GfxImage *image, RenderTargetSize width, RenderTargetSize height, D3DFORMAT format);
void Image_PicmipForSemantic(unsigned char semantic, Picmip *picmip);
void Image_GetPicmip(const GfxImage *image, Picmip *picmip);
GfxImage *Image_FindExisting(const char *name);
GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
GfxImage *Image_Load(const char *name, byte semantic, int imageTrack);
Bool Image_LoadFromFile(GfxImage *image);
void Image_Reload(GfxImage *image);
void Image_BuildWaterMap(GfxImage *image);
void Image_BuildSpecularityMap(float shift, unsigned char *pic);
void Image_Iterate(void (*callback)(GfxImage *, void *), void *data);
struct water_t;
int R_WatersEquivalent(const water_t *w0, const water_t *w1);
void R_CreateWaterSetup(const water_t *source, int waterMapSetupIndex, water_t *destination);
void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize, int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize);
void RB_UnbindAllImages();
void RB_InitImages();
void RB_UnbindImage(const GfxImage *image);

extern const dvar_t *r_picmip_manual;
extern const dvar_t *r_picmip;
extern const dvar_t *r_picmip_bump;
extern const dvar_t *r_picmip_spec;
