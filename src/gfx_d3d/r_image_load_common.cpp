#include "r_local.h"
#include <string.h>
#include "universal/com_math.h"
#include "r_image.h"

static int Image_SourceBytesPerSlice(D3DFORMAT format, int width, int height) // original name unknown
{
    switch (format)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_D32:
    case D3DFMT_D24S8:
    case D3DFMT_R32F:
        return width * height * 4;
    case D3DFMT_X8R8G8B8:
        return width * height * 3;
    case D3DFMT_R5G6B5:
    case D3DFMT_A8L8:
    case D3DFMT_D16:
        return width * height * 2;
    case D3DFMT_A8:
    case D3DFMT_L8:
        return width * height;
    case D3DFMT_DXT1:
        return ((width + 3) >> 2) * ((height + 3) >> 2) * 8;
    case D3DFMT_DXT3:
    case D3DFMT_DXT5:
        return ((width + 3) >> 2) * ((height + 3) >> 2) * 16;
    default:
#line 43
        sanityFail( va("unhandled case: %d", format) );
        return 0;
    }
}

static void Image_Upload2D_CopyDataBlock(int width, int height, const unsigned char *src, D3DFORMAT format, int dstPitch, unsigned char *dst) // original name unknown
{
    int srcStride;
    int dy;
    int y;

#line 57
    assert( src );
    assert( dst );
    switch (format)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
        srcStride = 4 * width;
        dy = 1;
        break;
    case D3DFMT_R5G6B5:
    case D3DFMT_A8L8:
        srcStride = 2 * width;
        dy = 1;
        break;
    case D3DFMT_A8:
    case D3DFMT_L8:
        srcStride = width;
        dy = 1;
        break;
    case D3DFMT_DXT1:
        srcStride = 8 * ((width + 3) >> 2);
        dy = 4;
        break;
    case D3DFMT_DXT3:
    case D3DFMT_DXT5:
        srcStride = 16 * ((width + 3) >> 2);
        dy = 4;
        break;
    default:

#line 92
        sanityFail( va("unhandled case: %d", format) );
        return;
    }

    assertMsg( dstPitch >= srcStride, va("%i x %i: %i < %i", width, height, dstPitch, srcStride) );
    if (dstPitch == srcStride)
    {
        memcpy(dst, src, srcStride * ((height - 1) / dy + 1));
        return;
    }
    for (y = 0; y < height; y += dy)
    {
        memcpy(dst, src, srcStride);
        dst += dstPitch;
        src += srcStride;
    }
}

// original name unknown
TOOLS_STATIC void Image_Upload2D(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face, unsigned int mipLevel, const unsigned char *src)
{
    D3DLOCKED_RECT lockedRect;
    D3DCUBEMAP_FACES cubemapFace;
    int width;
    int height;
    width = I_max(1, image->width >> (unsigned short)mipLevel);
    height = I_max(1, image->height >> (unsigned short)mipLevel);
    if (image->mapType == D3DRTYPE_TEXTURE)
    {
#line 130
        assert( image->texture.map );
        R_DX_CALL( image->texture.map->LockRect( mipLevel, &lockedRect, 0, 0 ) );
        Image_Upload2D_CopyDataBlock(width, height, src, format, lockedRect.Pitch, (unsigned char *)lockedRect.pBits);
        R_DX_CALL( image->texture.map->UnlockRect( mipLevel ) );
    }
    else
    {
        assert( image->mapType == D3DRTYPE_CUBETEXTURE );
        assert( face == D3DCUBEMAP_FACE_POSITIVE_X || face == D3DCUBEMAP_FACE_NEGATIVE_X || face == D3DCUBEMAP_FACE_POSITIVE_Y || face == D3DCUBEMAP_FACE_NEGATIVE_Y || face == D3DCUBEMAP_FACE_POSITIVE_Z || face == D3DCUBEMAP_FACE_NEGATIVE_Z );
        assert( image->texture.cubemap );
        cubemapFace = face;
        R_DX_CALL( image->texture.cubemap->LockRect( cubemapFace, mipLevel, &lockedRect, 0, 0 ) );
        Image_Upload2D_CopyDataBlock(width, height, src, format, lockedRect.Pitch, (unsigned char *)lockedRect.pBits);
        R_DX_CALL( image->texture.cubemap->UnlockRect( cubemapFace, mipLevel ) );
    }
}

// original name unknown
TOOLS_STATIC void Image_Upload3D(GfxImage *image, D3DFORMAT format, unsigned int mipLevel, const unsigned char *src)
{
    D3DLOCKED_BOX lockedBox;
    int width;
    int height;
    int depth;
    int srcSlicePitch;
    unsigned char *dst;
    int z;
#line 234
    assert( image );
    assertInt( image->mapType == D3DRTYPE_VOLUMETEXTURE, image->mapType );
    width = I_max(1, image->width >> (unsigned short)mipLevel);
    height = I_max(1, image->height >> (unsigned short)mipLevel);
    depth = I_max(1, image->depth >> (unsigned short)mipLevel);
    srcSlicePitch = Image_SourceBytesPerSlice(format, width, height);

#line 242
    assert( image->texture.volmap );
    R_DX_CALL( image->texture.volmap->LockBox( mipLevel, &lockedBox, 0, 0 ) );
    dst = (unsigned char *)lockedBox.pBits;
    for (z = 0; z < depth; ++z)
    {
        Image_Upload2D_CopyDataBlock(width, height, src, format, lockedBox.RowPitch, dst);
        src += srcSlicePitch;
        dst += lockedBox.SlicePitch;
    }

#line 253
    R_DX_CALL( image->texture.volmap->UnlockBox( mipLevel ) );
}


void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src)
{
    if (image->mapType == 4)
        Image_Upload3D(image, format, mipLevel, src);
    else if (image->mapType != 5 || !mipLevel || dx.canMipCubemaps)
        Image_Upload2D(image, format, cubemapFace, mipLevel, src);
}

// original name unknown
TOOLS_STATIC int Image_FormatMinSize(D3DFORMAT format)
{
    if (format == D3DFMT_DXT1 || format == D3DFMT_DXT3 || format == D3DFMT_DXT5)
        return 4;
    return 1;
}

// original name unknown
static void Image_ClampPicmip(D3DFORMAT format, int width, int height, Picmip *picmip)
{
    int minSize;
    int actualSize;
    unsigned char picmipLimit;
    int platform;

#line 382
    assert( width > 0 );
    assert( height > 0 );
    assert( picmip );
    minSize = Image_FormatMinSize(format);
    actualSize = I_min(width, height);

    assert( minSize <= actualSize );
    for (picmipLimit = 3; picmipLimit; --picmipLimit)
    {
        if ((actualSize >> picmipLimit) >= minSize)
            break;
    }
    for (platform = 0; platform < 2; ++platform)
    {
        if (picmip->platform[platform] > picmipLimit)
            picmip->platform[platform] = picmipLimit;
    }
}

void Image_GetPicmip(const GfxImage *image, Picmip *picmip)
{
#line 405
    assert( image );
    assert( picmip );
    if (!image->noPicmip)
        Image_PicmipForSemantic(image->semantic, picmip);
    else
        *(unsigned short *)picmip = 0;
}

void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat)
{
    int mipmapCount;
#line 425
    assert( image );
    image->noPicmip = (imageFlags & 3) != 0;
    Image_GetPicmip(image, &image->picmip);
    Image_ClampPicmip(imageFormat, width, height, &image->picmip);
    image->width = (unsigned short)I_max(1, width >> image->picmip.platform[0]);
    image->height = (unsigned short)I_max(1, height >> image->picmip.platform[0]);
    image->depth = (unsigned short)I_max(1, depth >> image->picmip.platform[0]);

#line 436
    assert( !image->cardMemory.platform[PICMIP_PLATFORM_USED] );
    mipmapCount = (imageFlags & 2) != 0;
    if (imageFlags & 4)
        Image_CreateCubeTexture(image, image->width, mipmapCount, usage, imageFormat, D3DPOOL_MANAGED);
    else if (imageFlags & 8)
        Image_Create3DTexture(image, image->width, image->height, image->depth, mipmapCount, usage, imageFormat, D3DPOOL_MANAGED);
    else
        Image_Create2DTexture(image, image->width, image->height, mipmapCount, usage, imageFormat, D3DPOOL_MANAGED);
    Image_TrackTexture(image, imageFlags, imageFormat, width, height, depth);
}

// Never called.
D3DCUBEMAP_FACES Image_CubemapFace(int face)
{
#line 514
    assert( face >= 0 && face < 6 );
    return (D3DCUBEMAP_FACES)face;
}


static int Image_GetCardMemoryAmountForMipLevel(D3DFORMAT format, int width, int height, int depth)
{
    switch (format)
    {
    case D3DFMT_A8R8G8B8:
    case D3DFMT_X8R8G8B8:
    case D3DFMT_D32:
    case D3DFMT_D24S8:
    case D3DFMT_R32F:
        return width * height * depth * 4;
    case D3DFMT_R5G6B5:
    case D3DFMT_A8L8:
    case D3DFMT_D16:
        return width * height * depth * 2;
    case D3DFMT_A8:
    case D3DFMT_L8:
        return width * height * depth;
    case D3DFMT_DXT1:
        return ((width + 3) >> 2) * ((height + 3) >> 2) * depth * 8;
    case D3DFMT_DXT3:
    case D3DFMT_DXT5:
        return ((width + 3) >> 2) * ((height + 3) >> 2) * depth * 16;
    default:
#line 551
        sanityFail( va("unhandled case: %d", format) );
        return 0;
    }
}

int Image_GetCardMemoryAmount(int imageFlags, D3DFORMAT format, int width, int height, int depth)
{
    int memory;

    memory = Image_GetCardMemoryAmountForMipLevel(format, width, height, depth);
    if (!(imageFlags & 2))
    {
        while (width > 1 || height > 1 || depth > 1)
        {
            width = I_max(1, width >> 1);
            height = I_max(1, height >> 1);
            depth = I_max(1, depth >> 1);
            memory += Image_GetCardMemoryAmountForMipLevel(format, width, height, depth);
        }
    }
    if (imageFlags & 4)
        memory *= 6;
    return memory;
}

int marker_r_image_load_common;
