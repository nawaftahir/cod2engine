// Image creation for loaded world assets.
#include "r_local.h"
#include <math.h>
#include "universal/com_math.h"
// Name unconfirmed; Retail 1000f160/20: four-byte store, out-of-line copy of the GenerateSolidColor fill.
inline void Byte4Set(unsigned char *to, unsigned char x, unsigned char y, unsigned char z, unsigned char w)
{
    to[0] = x;
    to[1] = y;
    to[2] = z;
    to[3] = w;
}

#include "r_image_wavelet_types.h"
#include "gfx.h"

GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);
void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_BuildSpecularityMap(float shift, unsigned char *pic);
void Image_GetLightGridWeightsForVector(const float *direction, int subMap, unsigned char *pixel);
void Image_GetSunHalfAngleForVector(const float *direction, int unused, unsigned char *pixel);

void Wavelet_DecompressLevel(byte *src, byte *dst, WaveletDecode *decode);

void R_LoadJpg(const char *filename, byte **file, byte **pixels,
    int *width, int *height, D3DFORMAT *format);

typedef void (*CubemapPixelCallback)(const float *direction, int userData, byte *pixel);
void Image_GenerateCubemapFunction(GfxImage *image, byte *pixels, int resolution,
    int userData, CubemapPixelCallback callback);
void Image_LoadLightGridWeights(GfxImage *image, int subMap);
void Image_GenerateSunHalfAngle(GfxImage *image);
static unsigned int Image_CountMipmapsForFile(const GfxImageFileHeader *fileHeader);
void Image_LoadWavelet(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel);
GfxImage *R_CreateWaterMap(char *name, unsigned short imageWidth, unsigned short imageHeight);
static void Image_ExpandBgr(const byte *src, unsigned int count, byte *dst);
void Image_LoadBitmap(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel);
void Image_LoadDxtc(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerBlock);
void Image_LoadFromData(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data);

void Com_Printf(const char *format, ...);
int Com_sprintf(char *dest, size_t size, const char *format, ...);

// Mac 1.3 name (likely); 32x32 blend-weight image, 0x1000fe90.
void Image_GenerateCube(GfxImage *image, int resolution, const byte *pixels,
    int faceBytes, D3DFORMAT format);
Bool Image_LoadRaw(GfxImage *image, const char *filename, int imageTrack);
void Image_GenerateSpecularity(GfxImage *image);
void Image_GenerateSolidColor(GfxImage *image, byte red, byte green, byte blue, byte alpha);
void Image_GenerateCubemapFunction(GfxImage *image, byte *pixels, int resolution,
    int userData, CubemapPixelCallback callback);
void Image_LoadLightGridWeights(GfxImage *image, int subMap);
void Image_GenerateSunHalfAngle(GfxImage *image);
static unsigned int Image_CountMipmapsForFile(const GfxImageFileHeader *fileHeader);
void Image_LoadWavelet(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel);
static void Image_ExpandBgr(const byte *src, unsigned int count, byte *dst);
void Image_LoadBitmap(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel);
void Image_LoadDxtc(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerBlock);
void Image_LoadFromData(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data);
GfxImage *R_CreateWaterMap(char *name, unsigned short imageWidth, unsigned short imageHeight);
Bool Image_ValidateHeader(const GfxImageFileHeader *fileHeader, const char *filepath);
Bool Image_LoadFromFile(GfxImage *image);
void R_GetLightmapWeightsForDir(const float *dir, float *weights);
void Image_Generate2D(GfxImage *image, byte *pixels, int width, int height, D3DFORMAT format);
void Image_Generate3D(GfxImage *image, byte *pixels, int width, int height, int depth, D3DFORMAT format);
void Image_SetupFromFile(GfxImage *image, const GfxImageFileHeader *fileHeader, D3DFORMAT format);
Bool Image_ValidateHeader(const GfxImageFileHeader *fileHeader, const char *filepath);
Bool Image_LoadFromFile(GfxImage *image);
static unsigned int Image_CountMipmapsForFile(const GfxImageFileHeader *fileHeader);
static void Image_ExpandBgr(const byte *src, unsigned int count, byte *dst);
void Image_LoadWavelet(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel);
void Image_LoadBitmap(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel);
void Image_LoadDxtc(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerBlock);
void Image_LoadFromData(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data);
void Image_GenerateCube(GfxImage *image, int resolution, const byte *pixels,
    int faceBytes, D3DFORMAT format);
Bool Image_LoadRaw(GfxImage *image, const char *filename, int imageTrack);
void Image_GenerateSpecularity(GfxImage *image);
void R_GetLightmapWeightsForDir(const float *dir, float *weights);
void Image_GenerateSolidColor(GfxImage *image, byte red, byte green, byte blue, byte alpha);
void Image_GenerateCubemapFunction(GfxImage *image, byte *pixels, int resolution,
    int userData, CubemapPixelCallback callback);
void Image_LoadLightGridWeights(GfxImage *image, int subMap);
void Image_GenerateSunHalfAngle(GfxImage *image);
GfxImage *R_CreateWaterMap(char *name, unsigned short imageWidth, unsigned short imageHeight);

float FresnelTerm(float n0, float n1, float cosIncidentAngle);

void R_GenerateOutdoorImage(GfxImage *image);
void Com_Printf(const char *format, ...);

// Light-grid cubemap weights.
void Image_GetWaterColorForVector(const float *direction, int color, byte *pixel);
void Image_GenerateWaterColor(GfxImage *image, byte red, byte green, byte blue);
GfxImage *Image_LoadBuiltin(const char *name, byte semantic, int imageTrack);
GfxImage *Image_Load(const char *name, int semantic, int imageTrack);
void Image_BuildWaterMap(GfxImage *image);
int Vec3MajorAxis(const float vector[3]);


// Retail 1000f2a0/67; compare individual tag bytes, then version5.
Bool Image_ValidateHeader(const GfxImageFileHeader *fileHeader, const char *filepath)
{
    if (fileHeader->tag[0] != 'I' || fileHeader->tag[1] != 'W' || fileHeader->tag[2] != 'i')
    {
        Com_Printf("^1ERROR: image '%s' is not an IW image\n", filepath);
        return 0;
    }
    if (fileHeader->version != 5)
    {
        Com_Printf("^1ERROR: image '%s' is version %i but should be version %i\n",
            filepath, fileHeader->version, 5);
        return 0;
    }
    return 1;
}


// Likely name: KisakCOD Image_SetupFromFile; Retail 1000f2f0/39, no callers in retail.
void Image_SetupFromFile(GfxImage *image, const GfxImageFileHeader *fileHeader, D3DFORMAT format)
{
    Image_Setup(image, fileHeader->dimensions[0], fileHeader->dimensions[1],
        fileHeader->dimensions[2], fileHeader->flags, 0, format);
}


static unsigned int Image_CountMipmapsForFile(const GfxImageFileHeader *fileHeader)
{
    if (fileHeader->flags & 2)
        return 1;
    unsigned int count = 1;
    int dimension = 1;
    while (dimension < fileHeader->dimensions[0] || dimension < fileHeader->dimensions[1]
        || dimension < fileHeader->dimensions[2])
    {
        dimension <<= 1;
        ++count;
    }
    return count;
}


// Retail 1000f5a0/527: expand BGR in-place channel order, never reverse it.
// Likely name/shape: KisakCOD r_image_load_obj.cpp; Retail 1000f350/37.
static void Image_ExpandBgr(const byte *src, unsigned int count, byte *dst)
{
    do
    {
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = 0xff;
        dst += 4;
        src += 3;
        --count;
    } while (count);
}


// Retail 1000f380/537; no Mac byte swapping or extra temporary copy on PC.
void Image_LoadWavelet(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel)
{
    WaveletDecode decode;
    byte *hunkBufs[6];
    byte *hunkAddrs[6];
    byte *oldAddrs[6];
    Image_SetupFromFile(image, fileHeader, format);
    decode.value = 0;
    decode.bit = 0;
    decode.width = fileHeader->dimensions[0];
    decode.height = fileHeader->dimensions[1];
    decode.mipLevel = Image_CountMipmapsForFile(fileHeader) - 1;
    decode.channels = bytesPerPixel;
    decode.bpp = bytesPerPixel;
    decode.dataInitialized = 0;
    if (bytesPerPixel == 3)
        decode.bpp = 4;
    int faceCount = image->mapType == 5 ? 6 : 1;
    int totalSize = fileHeader->dimensions[0] * fileHeader->dimensions[1] * decode.bpp;
    for (int face = 0; face < faceCount; ++face)
    {
        hunkBufs[face] = (byte *)ri.Hunk_AllocateTempMemoryInternal(totalSize);
        hunkAddrs[face] = 0;
    }
    decode.data = data;
    for (; decode.mipLevel >= image->picmip.platform[0]; --decode.mipLevel)
    {
        int size = I_max(1, decode.width >> decode.mipLevel)
            * I_max(1, decode.height >> decode.mipLevel) * decode.bpp;
        for (int face = 0; face < faceCount; ++face)
        {
            oldAddrs[face] = hunkAddrs[face];
            hunkAddrs[face] = hunkBufs[face] + totalSize - size;
            Wavelet_DecompressLevel(oldAddrs[face], hunkAddrs[face], &decode);
            Image_UploadData(image, format, (D3DCUBEMAP_FACES)face,
                decode.mipLevel - image->picmip.platform[0], hunkAddrs[face]);
        }
    }
    for (int face = faceCount - 1; face >= 0; --face)
        ri.Hunk_FreeTempMemory(hunkBufs[face]);
}


void Image_LoadBitmap(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerPixel)
{
    Image_Setup(image, fileHeader->dimensions[0], fileHeader->dimensions[1],
        fileHeader->dimensions[2], fileHeader->flags, 0, format);
    int faceCount = image->mapType == 5 ? 6 : 1;
    byte *expandedData = 0;
    if (format == D3DFMT_X8R8G8B8)
    {
        int imageSize = image->height;
        imageSize *= image->width;
        imageSize *= 4;
        expandedData = (byte *)ri.Hunk_AllocateTempMemoryInternal(imageSize);
    }
    int mipCount = Image_CountMipmapsForFile(fileHeader);
    for (int mipLevel = mipCount - 1; mipLevel >= image->picmip.platform[0]; --mipLevel)
    {
        int width = I_max(1, fileHeader->dimensions[0] >> (short)mipLevel);
        int height = I_max(1, fileHeader->dimensions[1] >> (short)mipLevel);
        for (int face = 0; face < faceCount; ++face)
        {
            if (format == D3DFMT_X8R8G8B8)
            {
                Image_ExpandBgr(data, width * height, expandedData);
                Image_UploadData(image, D3DFMT_X8R8G8B8, (D3DCUBEMAP_FACES)face,
                    mipLevel - image->picmip.platform[0], expandedData);
            }
            else
                Image_UploadData(image, format, (D3DCUBEMAP_FACES)face,
                    mipLevel - image->picmip.platform[0], data);
            data += bytesPerPixel * height * width;
        }
    }
    if (expandedData)
        ri.Hunk_FreeTempMemory(expandedData);
}


// Retail 1000f7b0/331: each mip uses rounded-up 4x4 block dimensions.
void Image_LoadDxtc(GfxImage *image, const GfxImageFileHeader *fileHeader,
    const byte *data, D3DFORMAT format, int bytesPerBlock)
{
    Image_Setup(image, fileHeader->dimensions[0], fileHeader->dimensions[1],
        fileHeader->dimensions[2], fileHeader->flags, 0, format);
    int faceCount = image->mapType == 5 ? 6 : 1;
    int mipCount = Image_CountMipmapsForFile(fileHeader);
    for (int mipLevel = mipCount - 1; mipLevel >= image->picmip.platform[0]; --mipLevel)
    {
        int width = I_max(1, fileHeader->dimensions[0] >> (short)mipLevel);
        int height = I_max(1, fileHeader->dimensions[1] >> (short)mipLevel);
        for (int face = 0; face < faceCount; ++face)
        {
            Image_UploadData(image, format, (D3DCUBEMAP_FACES)face,
                mipLevel - image->picmip.platform[0], data);
            data += bytesPerBlock * ((height + 3) >> 2) * ((width + 3) >> 2);
        }
    }
}


// Retail 1000f900/261 plus a separate 52-byte switch table at1000fa08.
void Image_LoadFromData(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data)
{
    image->texture.basemap = 0;
    switch (fileHeader->format)
    {
    case 1: Image_LoadBitmap(image, fileHeader, data, D3DFMT_A8R8G8B8, 4); break;
    case 2: Image_LoadBitmap(image, fileHeader, data, D3DFMT_X8R8G8B8, 3); break;
    case 3: Image_LoadBitmap(image, fileHeader, data, D3DFMT_A8L8, 2); break;
    case 4: Image_LoadBitmap(image, fileHeader, data, D3DFMT_L8, 1); break;
    case 5: Image_LoadBitmap(image, fileHeader, data, D3DFMT_A8, 1); break;
    case 6: Image_LoadWavelet(image, fileHeader, data, D3DFMT_A8R8G8B8, 4); break;
    case 7: Image_LoadWavelet(image, fileHeader, data, D3DFMT_X8R8G8B8, 3); break;
    case 8: Image_LoadWavelet(image, fileHeader, data, D3DFMT_A8L8, 2); break;
    case 9: Image_LoadWavelet(image, fileHeader, data, D3DFMT_L8, 1); break;
    case 10: Image_LoadWavelet(image, fileHeader, data, D3DFMT_A8, 1); break;
    case 11: Image_LoadDxtc(image, fileHeader, data, D3DFMT_DXT1, 8); break;
    case 12: Image_LoadDxtc(image, fileHeader, data, D3DFMT_DXT3, 16); break;
    case 13: Image_LoadDxtc(image, fileHeader, data, D3DFMT_DXT5, 16); break;
    }
}


// Retail 1000fa40/240. Preserve PC ordering, including noPicmip before validation.
Bool Image_LoadFromFile(GfxImage *image)
{
    char filepath[64];
    GfxImageFileHeader *fileHeader;
    if (Com_sprintf(filepath, sizeof(filepath), "%s%s%s", "images/", image->name, ".iwi") < 0)
    {
        Com_Printf("^1ERROR: filename '%s' too long\n", filepath);
        return 0;
    }
    int length = ri.FS_ReadFile(filepath, (void **)&fileHeader);
    if (length < 0)
    {
        Com_Printf("^1ERROR: image '%s' is missing\n", filepath);
        return 0;
    }
    if (!length)
    {
        Com_Printf("^1ERROR: image '%s' has 0 length\n", filepath);
        ri.FS_FreeFile(fileHeader);
        return 0;
    }
    const byte *data = (const byte *)fileHeader + sizeof(GfxImageFileHeader);
    if (fileHeader->flags & 3)
        image->noPicmip = 1;
    if (!Image_ValidateHeader(fileHeader, filepath))
    {
        ri.FS_FreeFile(fileHeader);
        return 0;
    }
    Image_LoadFromData(image, fileHeader, data);
    ri.FS_FreeFile(fileHeader);
    return 1;
}


// Retail 1000fb30/74 and 1000fb80/75: no callers in retail (inlined everywhere).
void Image_Generate2D(GfxImage *image, byte *pixels, int width, int height, D3DFORMAT format)
{
    Image_Setup(image, width, height, 1, 3, 0, format);
    Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
}


void Image_Generate3D(GfxImage *image, byte *pixels, int width, int height, int depth, D3DFORMAT format)
{
    Image_Setup(image, width, height, depth, 11, 0, format);
    Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
}


// Retail 1000fbd0/86: every face is uploaded from its own source slice.
void Image_GenerateCube(GfxImage *image, int resolution, const byte *pixels,
    int faceBytes, D3DFORMAT format)
{
    Image_Setup(image, resolution, resolution, 1, 7, 0, format);
    const byte *facePixels = pixels;
    for (int face = 0; face < 6; ++face, facePixels += faceBytes)
        Image_UploadData(image, format, (D3DCUBEMAP_FACES)face, 0, facePixels);
}


// Retail 1000fc30/169: imageTrack is unused by the PC raw loader.
Bool Image_LoadRaw(GfxImage *image, const char *filename, int imageTrack)
{
    byte *pixels = 0;
    byte *file;
    int width, height;
    D3DFORMAT format;
    R_LoadJpg(filename, &file, &pixels, &width, &height, &format);
    if (!pixels)
        return 0;
    Image_Setup(image, width, height, 1, 3, 0, format);
    Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
    ri.Hunk_FreeTempMemory(pixels);
    ri.FS_FreeFile(file);
    return 1;
}


// Retail 1000fce0/119: original lookup is32 by256, one luminance byte per texel.
void Image_GenerateSpecularity(GfxImage *image)
{
    byte pixels[32 * 256];
    Image_BuildSpecularityMap(0.0f, pixels);
    Image_Setup(image, 32, 256, 1, 3, 0, D3DFMT_L8);
    Image_UploadData(image, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
}

// Name UNCONFIRMED; Retail 1000fd60/5, no callers in retail: returns its float argument.
float Image_IdentityFloat(float value)
{
    return value;
}


// Blend weights for the 32x32 lightmap-weights image (0x1000fd70); name unconfirmed (no reference names it).
void R_GetLightmapWeightsForDir(const float *dir, float *weights)
{
    // Name unconfirmed. Unused basis directions, kept by retail at 101938c4.
    static const vec3_t lightmapBasisDirs[4] = {
        {0.0f, 0.0f, 1.0f},
        {0.0f, 0.81649655f, 0.57735026f},
        {-0.70710677f, -0.40824828f, 0.57735026f},
        {0.70710677f, -0.40824828f, 0.57735026f}
    };
    float angle;

    angle = atan2(dir[1], dir[0]) * 0.47746482f - 0.75f;
    if (angle < 0.0f)
        angle += 3.0f;
    else if (angle > 3.0f)
        angle -= 3.0f;
    if (angle < 1.0f)
    {
        weights[1] = 1.0f - angle;
        weights[2] = angle;
        weights[3] = 0.0f;
    }
    else if (angle < 2.0f)
    {
        angle -= 1.0f;
        weights[1] = 0.0f;
        weights[2] = 1.0f - angle;
        weights[3] = angle;
    }
    else
    {
        angle -= 2.0f;
        weights[1] = angle;
        weights[2] = 0.0f;
        weights[3] = 1.0f - angle;
    }
    weights[0] = 1.0f - acos(dir[2]) * 1.0467734f;
    if (weights[0] < 0.0f)
        weights[0] = 0.0f;
    else if (weights[0] > 1.0f)
        weights[0] = 1.0f;
    else
        weights[0] = weights[0]; // retail re-stores the unclamped value
    weights[1] *= 1.0f - weights[0];
    weights[2] *= 1.0f - weights[0];
    weights[3] *= 1.0f - weights[0];
}

void Image_LoadLightmapWeights(GfxImage *image)
{
    unsigned char pic[32][32][4];
    float dir[3];
    float weights[4];
    float zSq;
    int y;
    int x;

    unsigned char *pixel = &pic[0][0][0];
    for (y = 0; y < 32; y++)
    {
        dir[1] = ((float)y + 0.5f) / 32.0f * 2.0f - 1.0f;
        for (x = 0; x < 32; x++)
        {
            dir[0] = ((float)x + 0.5f) / 32.0f * 2.0f - 1.0f;
            zSq = 1.0f - Vec2Multiply(dir);
            if (zSq < 0.0f)
            {
                Vec2Normalize(dir);
                zSq = 0.0f;
            }
            dir[2] = I_sqrt(zSq);
            R_GetLightmapWeightsForDir(dir, weights);
            // rounds in place, no I_fround call edge (keeps the the compiler alignment level low)
            {
                const double bias0 = 1.0 / (1 << 30);
                int rounded0;
                float value0 = weights[0] * 255.0f;
                __asm fld value0
                __asm fadd bias0
                __asm fistp rounded0
                pixel[0] = (unsigned char)rounded0;
            }
            {
                const double bias1 = 1.0 / (1 << 30);
                int rounded1;
                float value1 = weights[1] * 255.0f;
                __asm fld value1
                __asm fadd bias1
                __asm fistp rounded1
                pixel[1] = (unsigned char)rounded1;
            }
            {
                const double bias2 = 1.0 / (1 << 30);
                int rounded2;
                float value2 = weights[2] * 255.0f;
                __asm fld value2
                __asm fadd bias2
                __asm fistp rounded2
                pixel[2] = (unsigned char)rounded2;
            }
            {
                const double bias3 = 1.0 / (1 << 30);
                int rounded3;
                float value3 = weights[3] * 255.0f;
                __asm fld value3
                __asm fadd bias3
                __asm fistp rounded3
                pixel[3] = (unsigned char)rounded3;
            }
            pixel += 4;
        }
    }
    Image_Setup(image, 32, 32, 1, 3, 0, D3DFMT_A8R8G8B8);
    Image_UploadData(image, D3DFMT_A8R8G8B8, D3DCUBEMAP_FACE_POSITIVE_X, 0, &pic[0][0][0]);
}


// Retail 100100f0/102: the four bytes reach the texture in BGRA order.
void Image_GenerateSolidColor(GfxImage *image, byte red, byte green, byte blue, byte alpha)
{
    byte pixel[4];
    Byte4Set(pixel, blue, green, red, alpha);
    Image_Setup(image, 1, 1, 1, 3, 0, D3DFMT_A8R8G8B8);
    Image_UploadData(image, D3DFMT_A8R8G8B8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixel);
}


// Retail 10010160/786: the axis descriptors are local to the original function.
void Image_GenerateCubemapFunction(GfxImage *image, byte *pixels, int resolution,
    int userData, CubemapPixelCallback callback)
{
    // stand-in: an early scale reference makes it the memory operand of the up multiplies
    float scale = 0.0f;
    int faceAxis[6][3] = {
        { 0, 5, 3 }, { 1, 4, 3 }, { 2, 0, 4 },
        { 3, 0, 5 }, { 4, 0, 3 }, { 5, 1, 3 }
    };
    vec3_t facePos;
    vec3_t faceVecs[3];
    // stand-in: dead reads number facePos before faceVecs[1]
    scale = facePos[0];
    scale = facePos[1];
    scale = facePos[2];
    float pixelWidth = 1.0f / resolution;
    int pixelIndex = 0;
    for (int face = 0; face < 6; ++face)
    {
        // stand-in: the three memcpy reads set the loop-end reload order
        int axis;
        memcpy(&axis, &faceAxis[face][0], 4);
        int component = axis >> 1;
        faceVecs[0][0] = 0.0f;
        faceVecs[0][1] = 0.0f;
        faceVecs[0][2] = 0.0f;
        faceVecs[0][component] = axis & 1 ? -1.0f : 1.0f;
        memcpy(&axis, &faceAxis[face][1], 4);
        component = axis >> 1;
        faceVecs[1][0] = 0.0f;
        faceVecs[1][1] = 0.0f;
        faceVecs[1][2] = 0.0f;
        faceVecs[0][component] = axis & 1 ? 1.0f : -1.0f;
        faceVecs[1][component] = faceVecs[0][component] * -2.0f;
        memcpy(&axis, &faceAxis[face][2], 4);
        component = axis >> 1;
        faceVecs[2][0] = 0.0f;
        faceVecs[2][1] = 0.0f;
        faceVecs[2][2] = 0.0f;
        faceVecs[0][component] = axis & 1 ? 1.0f : -1.0f;
        faceVecs[2][component] = faceVecs[0][component] * -2.0f;
        VectorScale(faceVecs[1], pixelWidth, faceVecs[1]);
        VectorScale(faceVecs[2], pixelWidth, faceVecs[2]);
        for (int t = 0; t < resolution; ++t)
        {
            VectorMA(faceVecs[0], 0.5f, faceVecs[1], facePos);
            scale = t + 0.5f;
            VectorMA(facePos, scale, faceVecs[2], facePos);
            for (int s = 0; s < resolution; ++s)
            {
                callback(facePos, userData, pixels + pixelIndex * 4);
                ++pixelIndex;
                VectorAdd(facePos, faceVecs[1], facePos);
            }
        }
    }
    Image_GenerateCube(image, resolution, pixels, resolution * resolution * 4,
        D3DFMT_A8R8G8B8);
}

// Mac r_image_load_obj SmoothStep (likely); Retail 10010480/21, out-of-line copy with no callers.
float SmoothStep(float t)
{
    return (3.0f - (t + t)) * t * t;
}

#define Image_TransformLightGridVector(x, y, z, out) AxisTransformVector(imageLightGridBasis, x, y, z, out)


void Image_GetLightGridWeightsForVector(const float *facePos, int subMap, byte *pixel)
{
    float transformed[3];
    float weights[4];
    float smooth[3];
    float value;
    const vec3_t imageLightGridBasis[3] = {
        {0.81649655f, -0.40824828f, -0.40824828f},
        {0.0f, 0.70710677f, -0.70710677f},
        {0.57735026f, 0.57735026f, 0.57735026f}
    };
    Image_TransformLightGridVector(facePos[0], facePos[1], facePos[2], transformed);
    int majorAxis = Vec3MajorAxis(transformed);
    float scale = 1.0f / I_fabs(transformed[majorAxis]);
    VectorScale(transformed, scale, transformed);
    value = (transformed[0] + 1.0f) * 0.5f;
    smooth[0] = (3.0f - (value + value)) * value * value;
    value = (transformed[1] + 1.0f) * 0.5f;
    smooth[1] = (3.0f - (value + value)) * value * value;
    if (subMap == 0)
        value = 0.5f - transformed[2] * 0.5f;
    else
        value = (transformed[2] + 1.0f) * 0.5f;
    smooth[2] = (3.0f - (value + value)) * value * value;
    float bottom = 1.0f - smooth[1];
    float left = 1.0f - smooth[0];
    weights[0] = left * bottom * smooth[2];
    weights[1] = bottom * smooth[2] * smooth[0];
    weights[2] = left * smooth[2] * smooth[1];
    weights[3] = smooth[2] * smooth[1] * smooth[0];
    R_QuantizeCachedColor(weights, pixel);
}


// Retail 10010680/43: submap is passed unchanged to every pixel callback.
void Image_LoadLightGridWeights(GfxImage *image, int subMap)
{
    byte pixels[6 * 32 * 32 * 4];
    Image_GenerateCubemapFunction(image, pixels, 32, subMap, Image_GetLightGridWeightsForVector);
}


// Cubemap pixel callback: half-angle between the sun and the face direction, packed as a byte color.
void Image_GetSunHalfAngleForVector(const float *facePos, int unused, unsigned char *pixel)
{
    float dirFromEye[3];
    float halfAngle[3];
    const float *sunPos;
    float s0;
    float s1;
    float s2;

    Vec3NormalizeTo(facePos, dirFromEye);
    sunPos = rgp.world->sunLight.position;
    halfAngle[0] = sunPos[0] - dirFromEye[0];
    halfAngle[1] = sunPos[1] - dirFromEye[1];
    halfAngle[2] = sunPos[2] - dirFromEye[2];
    Vec3Normalize(halfAngle);
    s0 = (halfAngle[0] + 1.0f) * 0.5f;
    s1 = (halfAngle[1] + 1.0f) * 0.5f;
    s2 = (halfAngle[2] + 1.0f) * 0.5f;
    pixel[2] = (unsigned char)I_fround(s0 * 255.0f);
    pixel[1] = (unsigned char)I_fround(s1 * 255.0f);
    pixel[0] = (unsigned char)I_fround(s2 * 255.0f);
    pixel[3] = 0x80;
}


// Retail 100107b0/46: this larger cubemap uses temporary hunk memory, not the stack.
void Image_GenerateSunHalfAngle(GfxImage *image)
{
    byte *pixels = (byte *)ri.Hunk_AllocateTempMemoryInternal(6 * 64 * 64 * 4);
    Image_GenerateCubemapFunction(image, pixels, 64, 0, Image_GetSunHalfAngleForVector);
    ri.Hunk_FreeTempMemory(pixels);
}


// Retail 100107e0/98: copy the BGRA color, then replace only alpha with Fresnel reflectance.
void Image_GetWaterColorForVector(const float *direction, int color, byte *pixel)
{
    float normal[3];
    Vec3NormalizeTo(direction, normal);
    memcpy(pixel, &color, 4);
    float alpha = FresnelTerm(1.0f, 1.333f, normal[2]) * 255.0f;
    pixel[3] = (byte)I_fround(alpha);
}


// Retail 10010850/70: the callback receives packed color by value, not a stack pointer.
void Image_GenerateWaterColor(GfxImage *image, byte red, byte green, byte blue)
{
    byte pixels[6 * 16 * 16 * 4];
    byte color[4];
    color[2] = red;
    color[1] = green;
    color[0] = blue;
    color[3] = 0xff;
    int packed;
    memcpy(&packed, color, 4);
    Image_GenerateCubemapFunction(image, pixels, 16, packed, Image_GetWaterColorForVector);
}


// Retail 100108a0/519: unknown builtins return null before allocating an image.
GfxImage *Image_LoadBuiltin(const char *name, byte semantic, int imageTrack)
{
    GfxImage *image;
    if (!strcmp(name, "$white"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_GenerateSolidColor(image, 255, 255, 255, 255);
        return image;
    }
    if (!strcmp(name, "$black"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_GenerateSolidColor(image, 0, 0, 0, 255);
        return image;
    }
    if (!strcmp(name, "$identitynormalmap"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_GenerateSolidColor(image, 128, 128, 255, 128);
        return image;
    }
    if (!strcmp(name, "$specularity"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_GenerateSpecularity(image);
        return image;
    }
    if (!strcmp(name, "$outdoor"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        R_GenerateOutdoorImage(image);
        return image;
    }
    if (!strcmp(name, "$lightmapweights"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_LoadLightmapWeights(image);
        return image;
    }
    if (!strcmp(name, "$lightgridweights0"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_LoadLightGridWeights(image, 0);
        return image;
    }
    if (!strcmp(name, "$lightgridweights1"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_LoadLightGridWeights(image, 1);
        return image;
    }
    if (!strcmp(name, "$watercolor"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_GenerateWaterColor(image, 51, 64, 77);
        return image;
    }
    if (!strcmp(name, "$sunhalfangle"))
    {
        image = Image_Alloc(name, 1, semantic, imageTrack);
        Image_GenerateSunHalfAngle(image);
        return image;
    }
    Com_Printf("ERROR: Unknown built-in image '%s'", name);
    return 0;
}



// Likely name: Mac r_image_load_obj.c; Retail 10010ab0/43.
GfxImage *Image_Load(const char *name, int semantic, int imageTrack)
{
    if (name[0] == '$')
        return Image_LoadBuiltin(name, semantic, imageTrack);
    GfxImage *image = Image_Alloc(name, 3, semantic, imageTrack);
    return Image_LoadFromFile(image) ? image : 0;
}


// Mac r_image_load_obj.cpp (likely); Retail 10010ae0/68, no category check, no callers.
void Image_BuildWaterMap(GfxImage *image)
{
    if (r_rendererInUse->current.integer == 2)
        Image_Create2DTexture(image, image->width, image->height, 1,
            D3DUSAGE_DYNAMIC, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT);
    else
        Image_Create2DTexture(image, image->width, image->height, 0,
            D3DUSAGE_DYNAMIC, D3DFMT_L8, D3DPOOL_DEFAULT);
}


GfxImage *R_CreateWaterMap(char *name, unsigned short imageWidth, unsigned short imageHeight)
{
    GfxImage *image;

    image = Image_Alloc(name, 5, 5, 9);
    image->width = (unsigned short)imageWidth;
    image->height = (unsigned short)imageHeight;
    if (r_rendererInUse->current.integer == 2)
        Image_Create2DTexture(image, imageWidth, imageHeight, 1, D3DUSAGE_DYNAMIC, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT);
    else
        Image_Create2DTexture(image, imageWidth, imageHeight, 0, D3DUSAGE_DYNAMIC, D3DFMT_L8, D3DPOOL_DEFAULT);
    return image;
}
