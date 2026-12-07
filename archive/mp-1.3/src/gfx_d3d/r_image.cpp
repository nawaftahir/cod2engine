// Image registry and Direct3D texture creation.
#include "r_local.h"
#include "r_image_registry.h"
#include <string.h>
#include <dxerr9.h>
#include <algorithm>
#include "universal/com_math.h"
#include "gfx.h"

int R_HashAssetName(const char *name);
void Image_BuildWaterMap(GfxImage *image);

// Field names KisakCOD; Retail on PC 1.0: imageHashTable 0x101cea68, picmip 0x101d0a68, picmipBump 0x101d0a6c,
// picmipSpec 0x101d0a70, totalMemory 0x101d0a74 (Image_PicmipForSemantic, Image_TrackTexture). Later fields not reconstructed.
struct ImageGlobals
{
    GfxImage *imageHashTable[2048];
    int picmip;
    int picmipBump;
    int picmipSpec;
    int totalMemory[2];
    int unknown[4]; // Retail size: g_disableRendering follows at 0x101d0a8c
};

ImageGlobals imageGlobals;

// Retail: PC 0x101ce890 holds 13 programmable images, each 36 bytes.
// Unreferenced 16 bytes before g_imageProgs in retail; name unknown.
int r_imageUnknown[4];
GfxImage g_imageProgs[13];
const char *g_imageProgNames[13] = {
    "$dynamic_shadows", "$shadow_cookie", "$shadow_cookie_blur", "$floatz",
    "$blurred_screen", "$glow_0", "$glow_1", "$pingpong_0", "$pingpong_1",
    "$resolved_post_sun", "$resolved_scene", "$savedscreen", "$raw"
};
void Image_Iterate(void (*callback)(GfxImage *, void *), void *data);
static void R_AddImageToList(GfxImage *image, void *data);
void R_GetImageList(ImageList *list);
static Bool Image_IsCodeTrack(int track);
void R_ResetImageAllocations();
void R_FreeImageAllocations();
int R_GetMinSpecImageMemory();
void R_GetImageMemory(Image_MemUsage *usage);

// PINNED101a59fc/101a5a24: track labels and platform labels, respectively.
static const char *imageTypeName[10] = {
    "misc  ", "debug ", "$tex+?", "ui    ", "lmap  ",
    "light ", "f/x   ", "hud   ", "model ", "world "
};
static const char *g_platform_name[2] = {"current", " min_pc"};

int I_stricmp(const char *first, const char *second);

extern const dvar_t *r_picmip_manual;
extern const dvar_t *r_picmip;
extern const dvar_t *r_picmip_bump;
extern const dvar_t *r_picmip_spec;
unsigned int R_AvailableTextureMemory();

// Retail: retail 0x1000d680 uses unsigned memory thresholds.
void R_SetPicmip();

int Image_GetCardMemoryAmount(int imageFlags, D3DFORMAT format, int width, int height, int depth);
int Image_GetPlatformScreenWidth(int platform);
int Image_GetPlatformScreenHeight(int platform);
void Image_TrackFullscreenTexture(GfxImage *image, int picmip, D3DFORMAT format);
void Image_TrackTexture(GfxImage *image, int imageFlags, D3DFORMAT format, int width, int height, int depth);
inline bool Image_IsCodeImage(const GfxImage *image);
GfxImage *Image_FindExisting(const char *name);
int Image_GetAvailableHashLocation(const char *name);
GfxImage *Image_AllocProg(int imageProgType, unsigned char category);
void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_Create3DTexture(GfxImage *image, int width, int height, int depth, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_CreateCubeTexture(GfxImage *image, int edgeLen, int mipmapCount, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_SetupRenderTarget(GfxImage *image, int width, int height, D3DFORMAT format);
void Image_SetupSystem(GfxImage *image, int width, int height, D3DFORMAT format);
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_PicmipForSemantic(unsigned char semantic, Picmip *picmip);
void Image_Release(GfxImage *image);

void RB_SetSampler(int samplerIndex, unsigned char samplerState, GfxImage *image);

Bool Image_LoadFromFile(GfxImage *image);

GfxImage *Image_LoadBuiltin(const char *name, byte semantic, int imageTrack);

qboolean R_WatersEquivalent(const water_t *w0, const water_t *w1);
void R_CreateWaterSetup(const water_t *source, int waterMapSetupIndex, water_t *destination);

// Retail 1000d320/202: rebuild the existing lookup without changing its tracking.
void RB_UnbindImage(const GfxImage *image);
void Image_BuildSpecularityMap(float shift, unsigned char *pic);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubeFace,
    unsigned int mipLevel, const unsigned char *pixels);

typedef char specularityOwnerCheck[(offsetof(r_global_permanent_t, specularityImage) == 0x1014
    && offsetof(GfxImage, texture) == 4) ? 1 : -1];
__declspec(noinline) void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize,
    int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize);
static Bool Image_IsCodeTrack(int track);
static void R_AddImageToList(GfxImage *image, void *data);
void R_GetImageList(ImageList *list);
void R_GetImageMemory(Image_MemUsage *usage);
int R_GetMinSpecImageMemory();
void R_ResetImageAllocations();
void R_FreeImageAllocations();
void Image_Iterate(void (*callback)(GfxImage *, void *), void *data);
static int imagecompare(GfxImage *first, GfxImage *second);
void R_ImageList_f();
void Image_Release(GfxImage *image);
int Image_GetPlatformScreenWidth(int platform);
int Image_GetPlatformScreenHeight(int platform);
void Image_TrackFullscreenTexture(GfxImage *image, int picmip, D3DFORMAT format);
void Image_TrackTexture(GfxImage *image, int imageFlags, D3DFORMAT format, int width, int height, int depth);
int Image_GetAvailableHashLocation(const char *name);
GfxImage *Image_AllocProg(int imageProgType, unsigned char category);
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
inline bool Image_IsCodeImage(const GfxImage *image);
void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_Create3DTexture(GfxImage *image, int width, int height, int depth, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_CreateCubeTexture(GfxImage *image, int edgeLen, int mipmapCount, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_SetupRenderTarget(GfxImage *image, int width, int height, D3DFORMAT format);
void Image_SetupSystem(GfxImage *image, int width, int height, D3DFORMAT format);
void Image_PicmipForSemantic(unsigned char semantic, Picmip *picmip);
GfxImage *Image_FindExisting(const char *name);
void R_ShutdownImages();
void R_ReleaseLostImages();
void R_ReloadLostImages();
void Image_Reload(GfxImage *image);
void Image_GetPicmip(const GfxImage *image, Picmip *picmip);
GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
IDirect3DSurface9 *Image_GetSurface(GfxImage *image);
void R_SetPicmip();
void R_RegisterBuiltinImages();
void R_InitRawImage();
void R_InitImages();
water_t *R_LoadWaterSetup(const water_t *water);
void Image_RebuildCosinePowerMap(float shift);

// Name unconfirmed; Retail 1000c7a0/17. Uncalled retail copy of one mip dimension.
int Image_MipDimension(int size, int mipLevel)
{
    return I_max(1, size >> mipLevel);
}

// PINNED1000c7c0: preserve the signed track test, including negative inputs.
static Bool Image_IsCodeTrack(int track)
{
    return track >= 0 && (track <= 1 || track == 4);
}

// PINNED1000c7e0: the callback keeps its ordinary two-stack-argument ABI.
static void R_AddImageToList(GfxImage *image, void *data)
{
    ImageList *list = (ImageList *)data;
    list->image[list->count] = image;
    ++list->count;
}

// PINNED1000c800; names and list shape agree with the Mac reference.
void R_GetImageList(ImageList *list)
{
    list->count = 0;
    Image_Iterate(R_AddImageToList, list);
}

// PINNED1000c820: minspec is the second platform's tracked memory counter.
void R_GetImageMemory(Image_MemUsage *usage)
{
    ImageList list;
    int memoryByTrack[10];
    int total = 0;
    R_GetImageList(&list);
    memset(memoryByTrack, 0, sizeof(memoryByTrack));
    for (int index = 0; index < list.count; ++index)
    {
        GfxImage *image = list.image[index];
        int memory = image->cardMemory.platform[0];
        int track = image->track;
        memoryByTrack[track] += memory;
        if (!Image_IsCodeTrack(track))
            total += memory;
    }
    usage->total = total;
    usage->lightmap = memoryByTrack[4];
    usage->minspec = R_GetMinSpecImageMemory();
}

int R_GetMinSpecImageMemory()
{
    return imageGlobals.totalMemory[1];
}

// Name unconfirmed; Retail 1000c8e0/48. Uncalled retail copy of the image-name hash bucket.
int Image_HashBucket(const char *name)
{
    return R_HashAssetName(name) & 0x7ff;
}

// Retail: retail 0x1000c910; the same release path is inlined in lost-image cleanup.
void Image_Release(GfxImage *image)
{
    int track = image->track;
    switch (track)
    {
    case 0:
    case 1:
    case 4:
        break;
    default:
        imageGlobals.totalMemory[0] -= image->cardMemory.platform[0];
        imageGlobals.totalMemory[1] -= image->cardMemory.platform[1];
        break;
    }
    if (image->texture.basemap)
    {
        image->texture.basemap->Release();
        image->texture.basemap = NULL;
        memset(&image->cardMemory, 0, sizeof(image->cardMemory));
    }
    image->mapType = 0;
}

// 1000c970: no direct callers in retail (inlined); name and shape from KisakCOD r_image_load_common.
void Image_GetMipmapResolution(int baseWidth, int baseHeight, int mipmap,
    unsigned short *mipWidth, unsigned short *mipHeight)
{
    *mipWidth = (unsigned short)I_max(1, baseWidth >> mipmap);
    *mipHeight = (unsigned short)I_max(1, baseHeight >> mipmap);
}

int Image_GetPlatformScreenWidth(int platform)
{
    switch (platform)
    {
    case 1:
        return 640;
    default:
        return vidConfig.width;
    }
}

int Image_GetPlatformScreenHeight(int platform)
{
    switch (platform)
    {
    case 1:
        return 480;
    default:
        return vidConfig.height;
    }
}

// Retail: PC 0x1000c9d0 accumulates, with dimensions truncated to 16 bits.
void Image_TrackFullscreenTexture(GfxImage *image, int picmip, D3DFORMAT format)
{
    int screenWidth;
    int screenHeight;
    int width;
    int height;
    int memory;
    int track;

    for (int platform = 0; platform < 2; ++platform)
    {
        screenWidth = Image_GetPlatformScreenWidth(platform);
        screenHeight = Image_GetPlatformScreenHeight(platform);
        width = I_max(1, screenWidth >> picmip);
        height = I_max(1, screenHeight >> picmip);
        memory = Image_GetCardMemoryAmount(3, format,
            (unsigned short)width, (unsigned short)height, 1);
        image->cardMemory.platform[platform] += memory;
        track = image->track;
        if (!Image_IsCodeTrack(track))
            imageGlobals.totalMemory[platform] += memory;
    }
}

void Image_TrackTexture(GfxImage *image, int imageFlags, D3DFORMAT format, int width, int height, int depth)
{
    int platform;
    int picmip;
    int mipWidth;
    int mipHeight;
    int mipDepth;
    int shiftedHeight;
    int memory;
    int track;

    for (platform = 0; platform < 2; platform++)
    {
        if (imageFlags & 1)
        {
            mipWidth = width;
            mipHeight = height;
            mipDepth = depth;
        }
        else
        {
            picmip = image->picmip.platform[platform];
            mipWidth = I_sel(1 - (width >> picmip), 1, width >> picmip);
            shiftedHeight = height >> picmip;
            mipHeight = I_sel(1 - shiftedHeight, 1, shiftedHeight);
            mipDepth = I_max(1, depth >> picmip);
        }
        memory = Image_GetCardMemoryAmount(imageFlags, format, mipWidth, mipHeight, mipDepth);
        image->cardMemory.platform[platform] = memory;
        track = image->track;
        switch (track)
        {
        case 0:
        case 1:
        case 4:
            break;
        default:
            imageGlobals.totalMemory[platform] += memory;
            break;
        }
    }
}

static int Image_GetAvailableHashLocation(const char *name)
{
    int hashIndex;

    for (hashIndex = R_HashAssetName(name) & 0x7ff; imageGlobals.imageHashTable[hashIndex]; hashIndex = (hashIndex + 1) & 0x7ff)
        ;
    return hashIndex;
}

// 1000cba0: no direct callers in retail (inlined into Image_Alloc); name and shape from KisakCOD.
void Image_Construct(const char *name, int nameLen, int category, int semantic, int imageTrack, GfxImage *image)
{
    memcpy((void *)image->name, name, nameLen);
    image->category = (unsigned char)category;
    image->semantic = (unsigned char)semantic;
    image->track = (unsigned char)imageTrack;
}

#pragma inline_depth(0)
GfxImage *Image_AllocProg(int imageProgType, unsigned char category)
{
    GfxImage *image = &g_imageProgs[imageProgType];
    const char *name = g_imageProgNames[imageProgType];
    image->name = name;
    image->category = (unsigned char)category;
    image->semantic = 0;
    image->track = 0;
    imageGlobals.imageHashTable[Image_GetAvailableHashLocation(name)] = image;
    return image;
}
#pragma inline_depth()

GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack)
{
    GfxImage *image;
    int nameLen;

    nameLen = strlen(name) + 1;
    image = (GfxImage *)ri.Hunk_AllocInternal(sizeof(GfxImage) + nameLen);
    image->name = (char *)(image + 1);
    memcpy((char *)(image + 1), name, nameLen);
    image->category = (unsigned char)category;
    image->semantic = (unsigned char)semantic;
    image->track = (unsigned char)imageTrack;
    imageGlobals.imageHashTable[Image_GetAvailableHashLocation(name)] = image;
    return image;
}

// Retail 1000cc80: native bool preserves the full-register true/false constants.
inline bool Image_IsCodeImage(const GfxImage *image)
{
    uintptr_t address = (uintptr_t)image;
    return address >= (uintptr_t)g_imageProgs && address < (uintptr_t)(g_imageProgs + 13);
}

// 1000cca0: Likely, KisakCOD r_image.cpp Image_Free(image) just calls Image_Release.
void Image_Free(GfxImage *image)
{
    Image_Release(image);
}

/* Name unconfirmed; Retail 1000ccb0/53, uncalled. Retail sizes the block from
   a field read through a null image and copies "$temp" into the unset name. */
GfxImage *Image_AllocTemp()
{
    GfxImage *image = 0;
    image = (GfxImage *)ri.Z_MallocInternal((int)image->name + 6);
    strcpy((char *)image->name, "$temp");
    image->category = 7;
    image->semantic = 0;
    image->track = 0;
    return image;
}

// Name unconfirmed; Retail 1000ccf0/20. Uncalled retail release of a Z_Malloc image.
void Image_FreeZ(GfxImage *image)
{
    Image_Release(image);
    ri.Z_FreeInternal(image);
}

// Retail 1000cd10: preserve programmable images and rebuild their hash entries.
void R_ShutdownImages()
{
    if (!dx.deviceLost)
        for (int sampler = 0; sampler < vidConfig.maxTextureMaps; ++sampler)
            RB_SetSampler(sampler, 0, 0);
    GfxImage *keep[2048];
    int keepCount = 0;
    for (unsigned int index = 0; index < 2048; ++index)
    {
        GfxImage *image = imageGlobals.imageHashTable[index];
        if (image)
        {
            if (Image_IsCodeImage(image))
                keep[keepCount++] = image;
            else
                Image_Release(image);
        }
    }
    memset(imageGlobals.imageHashTable, 0, sizeof(imageGlobals.imageHashTable));
    for (int index = 0; index < keepCount; ++index)
    {
        GfxImage *image = keep[index];
        int hash = 0;
        int mult = 119;
        char c;
        for (const char *name = image->name; (c = *name) != 0; ++name)
            hash += c * mult++;
        int hashIndex;
        for (hashIndex = hash & 0x7ff; imageGlobals.imageHashTable[hashIndex]; hashIndex = (hashIndex + 1) & 0x7ff)
            ;
        imageGlobals.imageHashTable[hashIndex] = image;
    }
}

// PINNED1000c8d0; this accessor is also present as a public retail body.
// Retail 1000ce60/1000ce70: these PC API callbacks contain only RET.
void R_ResetImageAllocations()
{
}

void R_FreeImageAllocations()
{
}

void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
    HRESULT hr;

    image->height = (unsigned short)height;
    image->width = (unsigned short)width;
    image->depth = 1;
    image->mapType = 3;
    hr = dx.device->CreateTexture((unsigned short)width, (unsigned short)height, mipmapCount, usage, imageFormat, memPool, &image->texture.map, NULL);
    if (FAILED(hr))
    {
        R_Error(ERR_DROP, "Create2DTexture( %s, %i, %i, %i, %i ) failed: %08x = %s",
            image->name, image->width, image->height, 0, imageFormat, hr, DXGetErrorDescription9(hr));
    }
}

void Image_Create3DTexture(GfxImage *image, int width, int height, int depth, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
    HRESULT hr;

    image->width = (unsigned short)width;
    image->height = (unsigned short)height;
    image->depth = (unsigned short)depth;
    image->mapType = 4;
    hr = dx.device->CreateVolumeTexture((unsigned short)width, (unsigned short)height, (unsigned short)depth, mipmapCount, usage, imageFormat, memPool, &image->texture.volmap, NULL);
    if (FAILED(hr))
    {
        R_Error(ERR_DROP, "Create3DTexture( %s, %i, %i, %i, %i, %i ) failed: %08x = %s",
            image->name, image->width, image->height, image->depth, 0, imageFormat, hr, DXGetErrorDescription9(hr));
    }
}

void Image_CreateCubeTexture(GfxImage *image, int edgeLen, int mipmapCount, D3DFORMAT imageFormat, D3DPOOL memPool)
{
    HRESULT hr;

    image->width = (unsigned short)edgeLen;
    image->height = (unsigned short)edgeLen;
    image->depth = 1;
    image->mapType = 5;
    if (!dx.canMipCubemaps)
        mipmapCount = 1;
    hr = dx.device->CreateCubeTexture((unsigned short)edgeLen, mipmapCount, 0, imageFormat, memPool, &image->texture.cubemap, NULL);
    if (FAILED(hr))
    {
        R_Error(ERR_DROP, "CreateCubeTexture ( %s, %i, %i, %i ) failed: %08x = %s",
            image->name, image->width, mipmapCount, imageFormat, hr, DXGetErrorDescription9(hr));
    }
}

// Retail 1000d010/53 and1000d050/56: account the stored 16-bit dimensions.
void Image_SetupRenderTarget(GfxImage *image, int width, int height, D3DFORMAT format)
{
    Image_Create2DTexture(image, width, height, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT);
    Image_TrackTexture(image, 3, format, (unsigned short)width, (unsigned short)height, 1);
}

void Image_SetupSystem(GfxImage *image, int width, int height, D3DFORMAT format)
{
    Image_Create2DTexture(image, width, height, 1, D3DUSAGE_DYNAMIC, format, D3DPOOL_SYSTEMMEM);
    Image_TrackTexture(image, 3, format, (unsigned short)width, (unsigned short)height, 1);
}

void Image_PicmipForSemantic(unsigned char semantic, Picmip *picmip)
{
    int picmipUsed;

    switch (semantic)
    {
    case 2:
    case 5:
        picmipUsed = imageGlobals.picmip;
        break;
    case 3:
        picmipUsed = imageGlobals.picmipBump;
        break;
    case 4:
        picmipUsed = imageGlobals.picmipSpec;
        break;
    case 0:
    case 1:
        *(unsigned short *)picmip = 0;
        return;
    default:
        *(unsigned short *)picmip = 0;
        return;
    }
    picmip->platform[1] = 2;
    if (picmipUsed < 0)
        picmipUsed = 0;
    else if (picmipUsed > 3)
        picmipUsed = 3;
    picmip->platform[0] = (unsigned char)picmipUsed;
}

/* CoD4 name (role of KisakCOD R_RebuildLostImage); Retail 1000d0f0/74.
   Category 5 is the dynamic water texture; Image_BuildWaterMap is inlined here. */
void R_RebuildLostImage(GfxImage *image)
{
    if (image->category == 5)
        Image_BuildWaterMap(image);
}

// Retail 1000d140: byte-sized predicate, then a normalized mask selects the pointer.
GfxImage *Image_FindExisting(const char *name)
{
    unsigned int index = R_HashAssetName(name) & 0x7ff;
    GfxImage *image = imageGlobals.imageHashTable[index];
    while (image && strcmp(name, image->name))
    {
        index = (index + 1) & 0x7ff;
        image = imageGlobals.imageHashTable[index];
    }
    return Image_IsCodeImage(image) ? 0 : image;
}

// Retail 1000d200/94; also inlined in Material_FinishLoadingInstance at1001c4e0.
GfxImage *Image_Register(const char *name, byte semantic, int imageTrack)
{
    GfxImage *image = Image_FindExisting(name);
    if (image)
        return image;
    if (name[0] == '$')
        image = Image_LoadBuiltin(name, semantic, imageTrack);
    else
    {
        GfxImage *newImage = Image_Alloc(name, 3, semantic, imageTrack);
        if (Image_LoadFromFile(newImage))
            image = newImage;
        else
            image = 0;
    }
    if (!image)
        R_Error(ERR_DROP, "failed to load image '%s'", name);
    return image;
}

void R_ReleaseLostImages()
{
    unsigned int index;
    GfxImage *image;
    for (index = 0; index < 2048; index++)
    {
        image = imageGlobals.imageHashTable[index];
        if (image && image->category >= 5)
        {
            Image_Release(image);
        }
    }
}

// Retail 1000d2e0: retained program images and already-created textures are skipped.
void R_ReloadLostImages()
{
    for (unsigned int index = 0; index < 2048; ++index)
    {
        GfxImage *image = imageGlobals.imageHashTable[index];
        if (image && image->category >= 5 && !image->texture.basemap && !Image_IsCodeImage(image))
            R_RebuildLostImage(image);
    }
}

void Image_RebuildCosinePowerMap(float shift)
{
    byte pixels[32 * 256];
    if (r_rendererInUse->current.integer == 2)
        return;
    RB_UnbindImage(rgp.specularityImage);
    do
    {
        rgp.specularityImage->texture.basemap->Release();
        rgp.specularityImage->texture.basemap = 0;
    } while (alwaysfails);
    Image_Create2DTexture(rgp.specularityImage, 32, 256, 1, 0, D3DFMT_L8, D3DPOOL_MANAGED);
    Image_BuildSpecularityMap(shift, pixels);
    Image_UploadData(rgp.specularityImage, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
}

// Likely name: Mac r_image.c; Retail 1000d3f0/82, called from the material picmip reload.
void Image_UpdatePicmip(GfxImage *image)
{
    Picmip picmip;

    Image_GetPicmip(image, &picmip);
    if (image->picmip.platform[0] == picmip.platform[0])
        return;
    Image_Release(image);
    image->picmip = picmip;
    if (!Image_LoadFromFile(image))
        R_Error(ERR_DROP, "failed to load image '%s'", image->name);
}


// Retail 1000d450/42: release first, then reload or raise ERR_DROP.
void Image_Reload(GfxImage *image)
{
    Image_Release(image);
    if (!Image_LoadFromFile(image))
        R_Error(ERR_DROP, "failed to load image '%s'", image->name);
}


// PINNED1000d480: programmable images are excluded by their whole address range.
void Image_Iterate(void (*callback)(GfxImage *, void *), void *data)
{
    for (unsigned int index = 0; index < 2048; ++index)
    {
        GfxImage *image = imageGlobals.imageHashTable[index];
        if (image && (image < g_imageProgs || image >= g_imageProgs + 13))
            callback(image, data);
    }
}

IDirect3DSurface9 *Image_GetSurface(GfxImage *image)
{
    IDirect3DSurface9 *surface;

    R_DX_CALL(image->texture.map->GetSurfaceLevel( 0, &surface ));
    return surface;
}

// Retail 1000d510/80: uncalled retail copy, inlined in R_InitImages.
void R_InitRawImage()
{
    rgp.rawImage = Image_AllocProg(12, 4);
    rgp.rawTexdef.samplerState = 0x32;
    rgp.rawTexdef.semantic = 0;
    rgp.rawTexdef.u.image = rgp.rawImage;
}

// Retail 1000d560/276: DX7 creates water color instead of the DX9 lookup family.
void R_RegisterBuiltinImages()
{
    rgp.whiteImage = Image_Register("$white", 1, 0);
    rgp.blackImage = Image_Register("$black", 1, 0);
    if (r_rendererInUse->current.integer == 2)
        rgp.waterColorImage = Image_Register("$watercolor", 1, 0);
    else
    {
        rgp.identityNormalMapImage = Image_Register("$identitynormalmap", 1, 0);
        rgp.specularityImage = Image_Register("$specularity", 1, 0);
        rgp.lightGridWeightsImage[0] = Image_Register("$lightgridweights0", 1, 0);
        rgp.lightGridWeightsImage[1] = Image_Register("$lightgridweights1", 1, 0);
        rgp.lightmapWeightsImage = Image_Register("$lightmapweights", 1, 0);
    }
}

void R_SetPicmip()
{
    unsigned int texMemInMegs;
    unsigned int sysMemInMegs;
    int minPicmip;
    bool changed;

    texMemInMegs = R_AvailableTextureMemory();
    sysMemInMegs = ri.Dvar_GetInt("sys_sysMB");
    if (r_picmip_manual->current.enabled)
    {
        ri.Printf(0, "Picmip is set manually.\n");
        imageGlobals.picmip = r_picmip->current.integer;
        imageGlobals.picmipBump = r_picmip_bump->current.integer;
        imageGlobals.picmipSpec = r_picmip_spec->current.integer;
    }
    else
    {
        minPicmip = 2;
        if (r_rendererInUse->current.integer == 2)
        {
            ri.Printf(0, "Texture detail is set automatically for DirectX 7.\n");
            if (texMemInMegs >= 100)
            {
                imageGlobals.picmip = 0;
                imageGlobals.picmipBump = 0;
                imageGlobals.picmipSpec = 0;
            }
            else if (texMemInMegs >= 28)
            {
                imageGlobals.picmip = 1;
                imageGlobals.picmipBump = 1;
                imageGlobals.picmipSpec = 1;
            }
            else
            {
                imageGlobals.picmip = 2;
                imageGlobals.picmipBump = 2;
                imageGlobals.picmipSpec = 2;
            }
            if (sysMemInMegs >= 384)
                minPicmip = 0;
            else
                minPicmip = 1;
        }
        else
        {
            ri.Printf(0, "Texture detail is set automatically.\n");
            if (texMemInMegs >= 300)
            {
                imageGlobals.picmip = 0;
                imageGlobals.picmipBump = 0;
                imageGlobals.picmipSpec = 0;
            }
            else if (texMemInMegs >= 240)
            {
                imageGlobals.picmip = 0;
                imageGlobals.picmipBump = 0;
                imageGlobals.picmipSpec = 1;
            }
            else if (texMemInMegs >= 190)
            {
                imageGlobals.picmip = 0;
                imageGlobals.picmipBump = 1;
                imageGlobals.picmipSpec = 1;
            }
            else if (texMemInMegs >= 150)
            {
                imageGlobals.picmip = 1;
                imageGlobals.picmipBump = 1;
                imageGlobals.picmipSpec = 1;
            }
            else if (texMemInMegs >= 130)
            {
                imageGlobals.picmip = 1;
                imageGlobals.picmipBump = 1;
                imageGlobals.picmipSpec = 2;
            }
            else if (texMemInMegs >= 120)
            {
                imageGlobals.picmip = 1;
                imageGlobals.picmipBump = 2;
                imageGlobals.picmipSpec = 2;
            }
            else
            {
                imageGlobals.picmip = 2;
                imageGlobals.picmipBump = 2;
                imageGlobals.picmipSpec = 2;
            }
            if (sysMemInMegs >= 384)
            {
                if (sysMemInMegs >= 480)
                    minPicmip = 0;
                else
                    minPicmip = 1;
            }
        }
        if (minPicmip)
        {
            changed = false;
            if (imageGlobals.picmip < minPicmip)
            {
                imageGlobals.picmip = minPicmip;
                changed = true;
            }
            if (imageGlobals.picmipBump < minPicmip)
            {
                imageGlobals.picmipBump = minPicmip;
                changed = true;
            }
            if (imageGlobals.picmipSpec < minPicmip)
            {
                imageGlobals.picmipSpec = minPicmip;
                changed = true;
            }
            if (changed)
                ri.Printf(0, "Reducing texture detail based on total system memory of %i MB to improve load times.\n", sysMemInMegs);
        }
    }
    ri.Dvar_SetInt(r_picmip, imageGlobals.picmip);
    ri.Dvar_SetInt(r_picmip_bump, imageGlobals.picmipBump);
    ri.Dvar_SetInt(r_picmip_spec, imageGlobals.picmipSpec);
    ri.Printf(0, "Using picmip %i on most textures, %i on normal maps, and %i on specular maps\n", imageGlobals.picmip, imageGlobals.picmipBump, imageGlobals.picmipSpec);
}

// Retail 1000d880/124: preserve raw texture-definition name and padding fields.
void R_InitImages()
{
    R_SetPicmip();
    R_RegisterBuiltinImages();
    for (int sampler = 0; sampler < 16; ++sampler)
        RB_SetSampler(sampler, dxState.samplerState[sampler], rgp.whiteImage);
    R_InitRawImage();
}

// PINNED1000d900: ascending track, then ascending current-platform memory.
static int imagecompare(GfxImage *first, GfxImage *second)
{
    if (first->track > second->track)
        return 0;
    if (first->track < second->track)
        return 1;
    return first->cardMemory.platform[0] < second->cardMemory.platform[0];
}

// PINNED1000d940: PC has13 programmable images and the real SDK texture descs.
void R_ImageList_f()
{
    ImageList list;
    int imageTrack[10][2];
    int total[2];
    Bool listAllImages = 0;
    int index;
    int platform;
    // stand-in: dead call only sets where this function falls in the compile order.
    if (0) R_GetImageMemory(0);
    if (ri.Cmd_Argc() == 2 && !I_stricmp(ri.Cmd_Argv(1), "all"))
        listAllImages = 1;
    memset(total, 0, sizeof(total));
    memset(imageTrack, 0, sizeof(imageTrack));
    R_GetImageList(&list);
    if (listAllImages)
    {
        for (index = 0; index < 13; ++index)
        {
            if ((unsigned int)list.count >= 2048)
                break;
            if (g_imageProgs[index].mapType)
                list.image[list.count++] = &g_imageProgs[index];
        }
    }
    std::sort(list.image, list.image + list.count, imagecompare);
    ri.Printf(0, "\n-if-- ");
    for (platform = 0; platform < 2; ++platform)
        ri.Printf(0, "%s", g_platform_name[platform]);
    ri.Printf(0, "  --name-------\n");
    for (index = 0; index < list.count; ++index)
    {
        GfxImage *image = list.image[index];
        D3DVOLUME_DESC volumeDesc;
        D3DSURFACE_DESC surfaceDesc;
        D3DFORMAT format;
        switch (image->mapType)
        {
        case 3:
            image->texture.map->GetLevelDesc(0, &surfaceDesc);
            format = surfaceDesc.Format;
            break;
        case 4:
            image->texture.volmap->GetLevelDesc(0, &volumeDesc);
            format = volumeDesc.Format;
            break;
        case 5:
            image->texture.cubemap->GetLevelDesc(0, &surfaceDesc);
            format = surfaceDesc.Format;
            break;
        default:
            return;
        }
        switch (format)
        {
        case D3DFMT_X8R8G8B8: ri.Printf(0, "RGB32 "); break;
        case D3DFMT_A8R8G8B8: ri.Printf(0, "RGBA32"); break;
        case D3DFMT_A8L8: ri.Printf(0, "AL16  "); break;
        case D3DFMT_A8: ri.Printf(0, "A8    "); break;
        case D3DFMT_L8: ri.Printf(0, "L8    "); break;
        case D3DFMT_DXT1: ri.Printf(0, "DXT1  "); break;
        case D3DFMT_DXT3: ri.Printf(0, "DXT3  "); break;
        case D3DFMT_DXT5: ri.Printf(0, "DXT5  "); break;
        case D3DFMT_R5G6B5: ri.Printf(0, "RGB16 "); break;
        case D3DFMT_R32F: ri.Printf(0, "R32F  "); break;
        }
        ri.Printf(0, "  %s", imageTypeName[image->track]);
        for (platform = 0; platform < 2; ++platform)
        {
            float sizeKB = image->cardMemory.platform[platform] * 0.0009765625f;
            ri.Printf(0, sizeKB < 10.0f ? "%7.1f" : "%7.0f", (double)sizeKB);
            int memory = image->cardMemory.platform[platform];
            imageTrack[image->track][platform] += memory;
            if (listAllImages || !Image_IsCodeTrack(image->track))
                total[platform] += memory;
        }
        ri.Printf(0, "  %s\n", image->name);
    }
    ri.Printf(0, " ---------\n");
    ri.Printf(0, " %i total images\n", list.count);
    for (platform = 0; platform < 2; ++platform)
        ri.Printf(0, " %5.1f MB %s total image size\n",
            (double)(total[platform] * 9.5367431640625e-7f), g_platform_name[platform]);
    ri.Printf(0, "\n");
    ri.Printf(0, "       ");
    for (platform = 0; platform < 2; ++platform)
        ri.Printf(0, "%s", g_platform_name[platform]);
    ri.Printf(0, "\n");
    for (index = 0; index < 10; ++index)
    {
        ri.Printf(0, "%s:", imageTypeName[index]);
        for (platform = 0; platform < 2; ++platform)
            ri.Printf(0, "  %5.1f", (double)(imageTrack[index][platform] * 9.5367431640625e-7f));
        ri.Printf(0, "  MB\n");
    }
    ri.Printf(0, "Related commands: meminfo, imagelist, gfx_world, gfx_model, cg_drawfps, com_statmon, tempmeminfo\n");
}

water_t *R_LoadWaterSetup(const water_t *water)
{
	int waterCount;
	int waterMapSetupIndex;

	waterCount = rg.sceneWaterMapSetupsCount;
	for (waterMapSetupIndex = 0; waterMapSetupIndex < waterCount; ++waterMapSetupIndex)
	{
		if (R_WatersEquivalent(&rg.sceneWaterMapSetups[waterMapSetupIndex], water))
			return &rg.sceneWaterMapSetups[waterMapSetupIndex];
	}
	if (waterMapSetupIndex == 16)
	{
		Com_Printf("^1ERROR: map uses more than %i waterMap textures\n", 16);
		return 0;
	}
	R_CreateWaterSetup(water, waterMapSetupIndex, &rg.sceneWaterMapSetups[waterMapSetupIndex]);
	++rg.sceneWaterMapSetupsCount;
	return &rg.sceneWaterMapSetups[waterMapSetupIndex];
}

// 1000ddf0/1000de00: Likely, Mac r_image_load_obj.c externs; uncalled copies kept in this object.
void *Hunk_AllocateTempMemoryInternal(int size)
{
    return ri.Hunk_AllocateTempMemoryInternal(size);
}

void Hunk_FreeTempMemory(void *buf)
{
    ri.Hunk_FreeTempMemory(buf);
}

// Retail 1000de10: source and destination may be the same mip buffer.
__declspec(noinline) void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize,
    int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize)
{
    const byte *srcPos;
    byte *dstPos;
    int dstWidth, dstHeight, srcRowPitch, dstRowPitch;
    int rowIndex, colIndex, channelIndex;
    if (srcWidth == 1 && srcHeight == 1)
        return;
    srcPos = src;
    dstPos = dst;
    dstWidth = srcWidth >> 1;
    srcRowPitch = texelPitch * srcWidth;
    dstHeight = srcHeight >> 1;
    dstRowPitch = texelPitch * dstWidth;
    if (dstWidth == 0 || dstHeight == 0)
    {
        dstWidth += dstHeight;
        for (colIndex = 0; colIndex < dstWidth; ++colIndex)
        {
            for (channelIndex = 0; channelIndex < texelPitch; ++channelIndex)
                dstPos[channelIndex] = (byte)((srcPos[texelPitch + channelIndex] + srcPos[channelIndex]) >> 1);
            dstPos += texelPitch;
            srcPos += 2 * texelPitch;
        }
    }
    else
    {
        for (rowIndex = 0; rowIndex < dstHeight; ++rowIndex)
        {
            srcPos = &src[2 * rowIndex * srcRowPitch];
            dstPos = &dst[rowIndex * dstRowPitch];
            for (colIndex = 0; colIndex < dstWidth; ++colIndex)
            {
                for (channelIndex = 0; channelIndex < texelPitch; ++channelIndex)
                    dstPos[channelIndex] = (byte)((srcPos[texelPitch + channelIndex + srcRowPitch]
                        + srcPos[channelIndex + srcRowPitch]
                        + srcPos[texelPitch + channelIndex]
                        + srcPos[channelIndex]) >> 2);
                dstPos += texelPitch;
                srcPos += 2 * texelPitch;
            }
        }
    }
}

