#if defined(GFX_TOOLS) || defined(COD2RAD)
#ifdef COD2RAD
#include "r_rad_local.h"
#include "../universal/q_header_static.h"
#else
#include "r_local.h"
#include <string.h>
#include "com_math.h"
#include "r_image_wavelet_types.h"
#include "gfx.h"
#endif
// original names unknown
enum
{
    IMG_FORMAT_BITMAP_RGBA = 1,
    IMG_FORMAT_BITMAP_RGB,
    IMG_FORMAT_BITMAP_LUMINANCE_ALPHA,
    IMG_FORMAT_BITMAP_LUMINANCE,
    IMG_FORMAT_BITMAP_ALPHA,
    IMG_FORMAT_WAVELET_RGBA,
    IMG_FORMAT_WAVELET_RGB,
    IMG_FORMAT_WAVELET_LUMINANCE_ALPHA,
    IMG_FORMAT_WAVELET_LUMINANCE,
    IMG_FORMAT_WAVELET_ALPHA,
    IMG_FORMAT_DXT1,
    IMG_FORMAT_DXT3,
    IMG_FORMAT_DXT5
};

#ifndef COD2RAD
struct GfxRawPixel
{
    byte r;
    byte g;
    byte b;
    byte a;
};

struct GfxRawImage
{
    char name[64];
    int blendMode;
    bool hasAlpha;
    int width;
    int height;
    GfxRawPixel *pixels;
};
#endif

struct DdsBlock_Dxt1_t
{
    unsigned short color0;
    unsigned short color1;
    byte bits[4];
};

void Wavelet_DecompressLevel(byte *src, byte *dst, WaveletDecode *decode);
Bool Image_ValidateHeader(const GfxImageFileHeader *fileHeader, const char *filepath);
void R_Error(errorParm_t code, const char *fmt, ...);
void Com_AssembleFilepath(const char *folder, const char *name, const char *extension, char *path, int maxLen);
#ifdef COD2RAD
extern "C" void *Hunk_AllocateTempMemoryInternal(int size);
extern "C" void Hunk_FreeTempMemory(void *buf);
#define RI_Hunk_AllocateTempMemory Hunk_AllocateTempMemoryInternal
#define RI_Hunk_FreeTempMemory Hunk_FreeTempMemory
#else
void *RI_Hunk_AllocateTempMemory(int size);
void RI_Hunk_FreeTempMemory(void *buf);
#endif
extern "C" void *Z_MallocInternal(int size);
extern "C" int FS_ReadFile(const char *qpath, void **buffer);
extern "C" void FS_FreeFile(void *buffer);

static void Image_CopyBitmapData(GfxRawImage *image, const GfxImageFileHeader *imageFile, const byte *imageData)
{
    int pixelCount = imageFile->dimensions[0] * imageFile->dimensions[1];
    GfxRawPixel *pixel = image->pixels;
    switch (imageFile->format)
    {
    case IMG_FORMAT_BITMAP_RGBA:
    case IMG_FORMAT_WAVELET_RGBA:
        while (pixelCount)
        {
            pixel->r = imageData[2];
            pixel->g = imageData[1];
            pixel->b = imageData[0];
            pixel->a = imageData[3];
            imageData += 4;
            ++pixel;
            --pixelCount;
        }
        break;
    case IMG_FORMAT_BITMAP_RGB:
    case IMG_FORMAT_WAVELET_RGB:
        while (pixelCount)
        {
            pixel->r = imageData[2];
            pixel->g = imageData[1];
            pixel->b = imageData[0];
            pixel->a = 255;
            imageData += 3;
            ++pixel;
            --pixelCount;
        }
        break;
    case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
    case IMG_FORMAT_WAVELET_LUMINANCE_ALPHA:
        while (pixelCount)
        {
            pixel->r = imageData[0];
            pixel->g = imageData[0];
            pixel->b = imageData[0];
            pixel->a = imageData[1];
            imageData += 2;
            ++pixel;
            --pixelCount;
        }
        break;
    case IMG_FORMAT_BITMAP_LUMINANCE:
    case IMG_FORMAT_WAVELET_LUMINANCE:
        while (pixelCount)
        {
            pixel->r = imageData[0];
            pixel->g = imageData[0];
            pixel->b = imageData[0];
            pixel->a = 255;
            imageData += 1;
            ++pixel;
            --pixelCount;
        }
        break;
    case IMG_FORMAT_BITMAP_ALPHA:
    case IMG_FORMAT_WAVELET_ALPHA:
        while (pixelCount)
        {
            pixel->r = 0;
            pixel->g = 0;
            pixel->b = 0;
            pixel->a = imageData[0];
            imageData += 1;
            ++pixel;
            --pixelCount;
        }
        break;
    default:
#line 136
        sanityFail("unhandled case");
        break;
    }
}

static int Image_CountMipmapsForFile(const GfxImageFileHeader *imageFile)
{
    if (imageFile->flags & 2)
        return 1;
    int mipCount = 1;
    int width = imageFile->dimensions[0];
    int height = imageFile->dimensions[1];
#line 154
    sanity( imageFile->dimensions[2] == 1 );
    while (width > 1 || height > 1)
    {
        width = I_max(1, width >> 1);
        height = I_max(1, height >> 1);
        ++mipCount;
    }
    return mipCount;
}

static void Image_DecodeWavelet(GfxRawImage *image, const GfxImageFileHeader *imageFile, const byte *imageData, int bytesPerPixel)
{
    byte *from[6];
    byte *pixels[6];
    byte *to[6];
    WaveletDecode decode;
    int face;

#line 178
    assert( image );
    assert( imageFile );
    decode.value = 0;
    decode.bit = 0;
    decode.width = imageFile->dimensions[0];
    decode.height = imageFile->dimensions[1];
    decode.mipLevel = Image_CountMipmapsForFile(imageFile) - 1;
    decode.channels = bytesPerPixel;
    decode.bpp = bytesPerPixel;
    decode.dataInitialized = 0;
    int faceCount = (imageFile->flags & 4) ? 6 : 1;
    int totalSize = imageFile->dimensions[0] * imageFile->dimensions[1] * bytesPerPixel;
    for (face = 0; face < faceCount; ++face)
    {
        pixels[face] = (byte *)RI_Hunk_AllocateTempMemory(totalSize);
        to[face] = 0;
    }
    decode.data = imageData;
    while (decode.mipLevel >= 0)
    {
        int width = I_max(1, decode.width >> decode.mipLevel);
        int height = I_max(1, decode.height >> decode.mipLevel);
        int sizeForLevel = width * height * bytesPerPixel;
        for (face = 0; face < faceCount; ++face)
        {
            from[face] = to[face];
            to[face] = pixels[face] + totalSize - sizeForLevel;
            Wavelet_DecompressLevel(from[face], to[face], &decode);
            if (face == 0 && decode.mipLevel == 0)
                Image_CopyBitmapData(image, imageFile, to[face]);
        }
        --decode.mipLevel;
    }
    for (face = faceCount - 1; face >= 0; --face)
        RI_Hunk_FreeTempMemory(pixels[face]);
}

static void Image_DecodeBitmap(GfxRawImage *image, const GfxImageFileHeader *imageFile, const byte *imageData, int bytesPerPixel)
{
#line 233
    assert( image );
    assert( imageFile );
    int faceCount = (imageFile->flags & 4) ? 6 : 1;
    for (int mipLevel = Image_CountMipmapsForFile(imageFile) - 1; mipLevel >= 0; --mipLevel)
    {
        int width = I_max(1, imageFile->dimensions[0] >> mipLevel);
        int height = I_max(1, imageFile->dimensions[1] >> mipLevel);
        for (int face = 0; face < faceCount; ++face)
        {
            if (face == 0 && mipLevel == 0)
                Image_CopyBitmapData(image, imageFile, imageData);
            imageData += width * height * bytesPerPixel;
        }
    }
}

static void Image_DecompressDxt1_Internal(const DdsBlock_Dxt1_t *dxt1, GfxRawImage *image, int x, int y, bool nonTransparent)
{
    float r[2];
    float g[2];
    float b[2];
    GfxRawPixel pixel[4];

    r[0] = (dxt1->color0 >> 11) * (1.0f / 32.0f);
    g[0] = ((dxt1->color0 >> 5) & 63) * (1.0f / 64.0f);
    b[0] = (dxt1->color0 & 31) * (1.0f / 32.0f);
    r[1] = (dxt1->color1 >> 11) * (1.0f / 32.0f);
    g[1] = ((dxt1->color1 >> 5) & 63) * (1.0f / 64.0f);
    b[1] = (dxt1->color1 & 31) * (1.0f / 32.0f);
    if (nonTransparent || dxt1->color0 > dxt1->color1)
    {
        pixel[0].r = (byte)I_fround(r[0] * 255.0f);
        pixel[0].g = (byte)I_fround(g[0] * 255.0f);
        pixel[0].b = (byte)I_fround(b[0] * 255.0f);
        pixel[0].a = 255;
        pixel[1].r = (byte)I_fround(r[1] * 255.0f);
        pixel[1].g = (byte)I_fround(g[1] * 255.0f);
        pixel[1].b = (byte)I_fround(b[1] * 255.0f);
        pixel[1].a = 255;
        pixel[2].r = (byte)I_fround(r[0] * 170.0f + r[1] * 85.0f);
        pixel[2].g = (byte)I_fround(g[0] * 170.0f + g[1] * 85.0f);
        pixel[2].b = (byte)I_fround(b[0] * 170.0f + b[1] * 85.0f);
        pixel[2].a = 255;
        pixel[3].r = (byte)I_fround(r[0] * 85.0f + r[1] * 170.0f);
        pixel[3].g = (byte)I_fround(g[0] * 85.0f + g[1] * 170.0f);
        pixel[3].b = (byte)I_fround(b[0] * 85.0f + b[1] * 170.0f);
        pixel[3].a = 255;
    }
    else
    {
        pixel[0].r = (byte)I_fround(r[0] * 255.0f);
        pixel[0].g = (byte)I_fround(g[0] * 255.0f);
        pixel[0].b = (byte)I_fround(b[0] * 255.0f);
        pixel[0].a = 255;
        pixel[1].r = (byte)I_fround(r[1] * 255.0f);
        pixel[1].g = (byte)I_fround(g[1] * 255.0f);
        pixel[1].b = (byte)I_fround(b[1] * 255.0f);
        pixel[1].a = 255;
        pixel[2].r = (byte)I_fround(r[0] * 127.5f + r[1] * 127.5f);
        pixel[2].g = (byte)I_fround(g[0] * 127.5f + g[1] * 127.5f);
        pixel[2].b = (byte)I_fround(b[0] * 127.5f + b[1] * 127.5f);
        pixel[2].a = 255;
        pixel[3].r = 0;
        pixel[3].g = 0;
        pixel[3].b = 0;
        pixel[3].a = 0;
    }
    for (int dy = 0; dy < 4; ++dy)
    {
        image->pixels[(y + dy) * image->width + x + 0] = pixel[(dxt1->bits[dy] >> 0) & 3];
        image->pixels[(y + dy) * image->width + x + 1] = pixel[(dxt1->bits[dy] >> 2) & 3];
        image->pixels[(y + dy) * image->width + x + 2] = pixel[(dxt1->bits[dy] >> 4) & 3];
        image->pixels[(y + dy) * image->width + x + 3] = pixel[(dxt1->bits[dy] >> 6) & 3];
    }
}

static void Image_DecompressDxt1(const byte *block, GfxRawImage *image, int x, int y)
{
    Image_DecompressDxt1_Internal((const DdsBlock_Dxt1_t *)block, image, x, y, false);
}

static void Image_DecompressDxt3(const byte *block, GfxRawImage *image, int x, int y)
{
    Image_DecompressDxt1_Internal((const DdsBlock_Dxt1_t *)(block + 8), image, x, y, true);
    for (int dy = 0; dy < 4; ++dy)
    {
        image->pixels[(y + dy) * image->width + x + 0].a = (block[2 * dy] & 15) * 17;
        image->pixels[(y + dy) * image->width + x + 1].a = (block[2 * dy] >> 4) * 17;
        image->pixels[(y + dy) * image->width + x + 2].a = (block[2 * dy + 1] & 15) * 17;
        image->pixels[(y + dy) * image->width + x + 3].a = (block[2 * dy + 1] >> 4) * 17;
    }
}

struct DdsBlock_Dxt5_t
{
    byte a0, a1;
    byte sel[6];
    DdsBlock_Dxt1_t color;
};

static void Image_DecompressDxt5(const byte *block, GfxRawImage *image, int x, int y)
{
    byte a[8];
    const DdsBlock_Dxt5_t *dxt5 = (const DdsBlock_Dxt5_t *)block;

    Image_DecompressDxt1_Internal(&dxt5->color, image, x, y, true);
    a[0] = dxt5->a0;
    a[1] = dxt5->a1;
    if (dxt5->a0 > dxt5->a1)
    {
        a[2] = (byte)I_fround((6 * dxt5->a0 + dxt5->a1) * (1.0f / 7.0f));
        a[3] = (byte)I_fround((5 * dxt5->a0 + 2 * dxt5->a1) * (1.0f / 7.0f));
        a[4] = (byte)I_fround((4 * dxt5->a0 + 3 * dxt5->a1) * (1.0f / 7.0f));
        a[5] = (byte)I_fround((3 * dxt5->a0 + 4 * dxt5->a1) * (1.0f / 7.0f));
        a[6] = (byte)I_fround((2 * dxt5->a0 + 5 * dxt5->a1) * (1.0f / 7.0f));
        a[7] = (byte)I_fround((dxt5->a0 + 6 * dxt5->a1) * (1.0f / 7.0f));
    }
    else
    {
        a[2] = (byte)I_fround((4 * dxt5->a0 + dxt5->a1) * (1.0f / 5.0f));
        a[3] = (byte)I_fround((3 * dxt5->a0 + 2 * dxt5->a1) * (1.0f / 5.0f));
        a[4] = (byte)I_fround((2 * dxt5->a0 + 3 * dxt5->a1) * (1.0f / 5.0f));
        a[5] = (byte)I_fround((dxt5->a0 + 4 * dxt5->a1) * (1.0f / 5.0f));
        a[6] = 0;
        a[7] = 255;
    }
    int sample = dxt5->sel[0] | (dxt5->sel[1] << 8);
    int bit = 0;
    unsigned int used = 2;
    for (int dy = 0; dy < 4; ++dy)
    {
        for (int dx = 0; dx < 4; ++dx)
        {
            image->pixels[(y + dy) * image->width + x + dx].a = a[(sample >> bit) & 7];
            bit += 3;
            if (bit >= 8)
            {
                bit -= 8;
                sample >>= 8;
                if (used < 6)
                {
                    sample |= dxt5->sel[used] << 8;
                    ++used;
                }
            }
        }
    }
}

static void Image_CopyDxtcData(GfxRawImage *image, const GfxImageFileHeader *imageFile, const byte *imageData)
{
    void (*DecompressDxtcBlock)(const byte *block, GfxRawImage *image, int x, int y);
    int blockSize;
    switch (imageFile->format)
    {
    case IMG_FORMAT_DXT1:
        blockSize = 8;
        DecompressDxtcBlock = Image_DecompressDxt1;
        break;
    case IMG_FORMAT_DXT3:
        blockSize = 16;
        DecompressDxtcBlock = Image_DecompressDxt3;
        break;
    case IMG_FORMAT_DXT5:
        blockSize = 16;
        DecompressDxtcBlock = Image_DecompressDxt5;
        break;
    default:
#line 434
        sanityFail("unhandled case");
        return;
    }
    for (int y = 0; y < image->height; y += 4)
    {
        for (int x = 0; x < image->width; x += 4)
        {
            DecompressDxtcBlock(imageData, image, x, y);
            imageData += blockSize;
        }
    }
}

static void Image_DecodeDxtc(GfxRawImage *image, const GfxImageFileHeader *imageFile, const byte *imageData, int bytesPerBlock)
{
#line 458
    assert( image );
    assert( imageFile );
    assert( bytesPerBlock == (imageFile->format == IMG_FORMAT_DXT1 ? 8 : 16) );
    int faceCount = (imageFile->flags & 4) ? 6 : 1;
    for (int mipLevel = Image_CountMipmapsForFile(imageFile) - 1; mipLevel >= 0; --mipLevel)
    {
        int width = I_max(1, imageFile->dimensions[0] >> mipLevel);
        int height = I_max(1, imageFile->dimensions[1] >> mipLevel);
        for (int face = 0; face < faceCount; ++face)
        {
            if (face == 0 && mipLevel == 0)
                Image_CopyDxtcData(image, imageFile, imageData);
            imageData += ((width + 3) >> 2) * ((height + 3) >> 2) * bytesPerBlock;
        }
    }
}

void Image_GetRawPixels(const char *imageName, GfxRawImage *image)
{
    char filepath[64];
    GfxImageFileHeader *imageFile;

#line 489
    assert( imageName );
    Com_AssembleFilepath("images/", imageName, ".iwi", filepath, sizeof(filepath));
    if (FS_ReadFile(filepath, (void **)&imageFile) < 0)
        R_Error(ERR_DROP, "image '%s' is missing", filepath);
    if (!Image_ValidateHeader(imageFile, filepath))
        R_Error(ERR_DROP, "image '%s' is not valid", filepath);
    strcpy(image->name, imageName);
    image->width = imageFile->dimensions[0];
    image->height = imageFile->dimensions[1];
    image->pixels = (GfxRawPixel *)Z_MallocInternal(image->width * image->height * sizeof(GfxRawPixel));
    const byte *imageData = (const byte *)(imageFile + 1);
    switch (imageFile->format)
    {
    case IMG_FORMAT_BITMAP_RGBA:
        image->hasAlpha = true;
        Image_DecodeBitmap(image, imageFile, imageData, 4);
        break;
    case IMG_FORMAT_BITMAP_RGB:
        image->hasAlpha = false;
        Image_DecodeBitmap(image, imageFile, imageData, 3);
        break;
    case IMG_FORMAT_BITMAP_LUMINANCE_ALPHA:
        image->hasAlpha = true;
        Image_DecodeBitmap(image, imageFile, imageData, 2);
        break;
    case IMG_FORMAT_BITMAP_LUMINANCE:
        image->hasAlpha = false;
        Image_DecodeBitmap(image, imageFile, imageData, 1);
        break;
    case IMG_FORMAT_BITMAP_ALPHA:
        image->hasAlpha = true;
        Image_DecodeBitmap(image, imageFile, imageData, 1);
        break;
    case IMG_FORMAT_WAVELET_RGBA:
        image->hasAlpha = true;
        Image_DecodeWavelet(image, imageFile, imageData, 4);
        break;
    case IMG_FORMAT_WAVELET_RGB:
        image->hasAlpha = false;
        Image_DecodeWavelet(image, imageFile, imageData, 3);
        break;
    case IMG_FORMAT_WAVELET_LUMINANCE_ALPHA:
        image->hasAlpha = true;
        Image_DecodeWavelet(image, imageFile, imageData, 2);
        break;
    case IMG_FORMAT_WAVELET_LUMINANCE:
        image->hasAlpha = false;
        Image_DecodeWavelet(image, imageFile, imageData, 1);
        break;
    case IMG_FORMAT_WAVELET_ALPHA:
        image->hasAlpha = true;
        Image_DecodeWavelet(image, imageFile, imageData, 1);
        break;
    case IMG_FORMAT_DXT1:
        image->hasAlpha = false;
        Image_DecodeDxtc(image, imageFile, imageData, 8);
        break;
    case IMG_FORMAT_DXT3:
    case IMG_FORMAT_DXT5:
        image->hasAlpha = true;
        Image_DecodeDxtc(image, imageFile, imageData, 16);
        break;
    default:

#line 562
        sanityFail("unhandled case");
        break;
    }
    FS_FreeFile(imageFile);
}
#endif

#ifndef COD2RAD
int marker_r_imagedecode;
#endif
