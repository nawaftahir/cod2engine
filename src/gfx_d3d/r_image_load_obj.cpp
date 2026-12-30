#include "r_local.h"

#include <math.h>
#include "universal/com_math.h"
#include "r_image_wavelet_types.h"
#include "gfx.h"
#include "r_image.h"

typedef void (*CubemapPixelCallback)(const float *direction, int userData, byte *pixel);
GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack);
void Image_Setup(GfxImage *image, int width, int height, int depth, int imageFlags, DWORD usage, D3DFORMAT imageFormat);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES cubemapFace, unsigned int mipLevel, const unsigned char *src);
void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool);
void Image_BuildSpecularityMap(float shift, unsigned char *pic);
void Wavelet_DecompressLevel(byte *src, byte *dst, WaveletDecode *decode);
void R_LoadJpg(const char *filename, byte **file, byte **pixels, int *width, int *height, D3DFORMAT *format);
void Com_Printf(const char *format, ...);
extern "C" int Com_sprintf(char *dest, int size, const char *fmt, ...);
float FresnelTerm(float n0, float n1, float cosIncidentAngle);
void R_GenerateOutdoorImage(GfxImage *image);
extern "C" int Vec3MajorAxis(const float vector[3]);
extern "C" void *Z_MallocInternal(int size);
extern "C" void Z_FreeInternal(void *ptr);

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

TOOLS_STATIC void Image_SetupFromFile(GfxImage *image, const GfxImageFileHeader *fileHeader, D3DFORMAT format)
{


#line 46
	assert( image );
	assert( fileHeader );
	Image_Setup(image, fileHeader->dimensions[0], fileHeader->dimensions[1], fileHeader->dimensions[2], fileHeader->flags, 0, format);


	assert( image->cardMemory.platform[PICMIP_PLATFORM_USED] > 0 );
}

#ifndef GFX_TOOLS
static unsigned int Image_CountMipmapsForFile(const GfxImageFileHeader *fileHeader)
#else
int Image_CountMipmapsForFile(const GfxImageFileHeader *fileHeader)
#endif
{
	int mipmapCount;
	int resolution;

	if (fileHeader->flags & 2)
		return 1;
	mipmapCount = 1;
	for (resolution = 1; resolution < fileHeader->dimensions[0] || resolution < fileHeader->dimensions[1] || resolution < fileHeader->dimensions[2]; ++mipmapCount)
		resolution <<= 1;
	return mipmapCount;
}

#ifndef GFX_TOOLS
static void Image_ExpandBgr(const byte *src, unsigned int count, byte *dst)
#else
static void Image_ExpandBgr(const byte *src, int count, byte *dst)
#endif
{
	assert( src );
	assert( dst );
	assertInt( count > 0, count );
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

TOOLS_STATIC void Image_LoadWavelet(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data, D3DFORMAT format, int bytesPerPixel)
{
	WaveletDecode decode;
	byte *hunkBufs[6];
	byte *hunkAddrs[6];
	byte *oldAddrs[6];
	int faceCount;
	int face;
	int totalSize;
	int width;
	int height;
	int size;

#line 107
	assert( image );
	assert( fileHeader );
	assert( data );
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
	faceCount = image->mapType == 5 ? 6 : 1;
	totalSize = fileHeader->dimensions[0] * fileHeader->dimensions[1] * decode.bpp;
	for (face = 0; face < faceCount; ++face)
	{
#ifndef GFX_TOOLS
        hunkBufs[face] = (byte *)ri.Hunk_AllocateTempMemoryInternal(totalSize);
#else
		hunkBufs[face] = (byte *)Z_MallocInternal(totalSize);
#endif
		hunkAddrs[face] = 0;
	}
	decode.data = data;
	for (; decode.mipLevel >= image->picmip.platform[PICMIP_PLATFORM_USED]; --decode.mipLevel)
	{
		width = I_max(1, decode.width >> decode.mipLevel);
		height = I_max(1, decode.height >> decode.mipLevel);
		size = width * height * decode.bpp;
		for (face = 0; face < faceCount; ++face)
		{
			oldAddrs[face] = hunkAddrs[face];
			hunkAddrs[face] = hunkBufs[face] + totalSize - size;
			Wavelet_DecompressLevel(oldAddrs[face], hunkAddrs[face], &decode);
#ifndef GFX_TOOLS
            Image_UploadData(image, format, (D3DCUBEMAP_FACES)face,
                decode.mipLevel - image->picmip.platform[0], hunkAddrs[face]);
#else
			Image_UploadData(image, format, Image_CubemapFace(face), decode.mipLevel - image->picmip.platform[PICMIP_PLATFORM_USED], hunkAddrs[face]);
#endif
		}
	}
#ifndef GFX_TOOLS
    for (int face = faceCount - 1; face >= 0; --face)
        ri.Hunk_FreeTempMemory(hunkBufs[face]);
#else
	for (face = faceCount - 1; face >= 0; --face)
		Z_FreeInternal(hunkBufs[face]);
#endif
}

TOOLS_STATIC void Image_LoadBitmap(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data, D3DFORMAT format, int bytesPerPixel)
{
#ifndef GFX_TOOLS
    Image_Setup(image, fileHeader->dimensions[0], fileHeader->dimensions[1],
        fileHeader->dimensions[2], fileHeader->flags, 0, format);
    int faceCount = image->mapType == 5 ? 6 : 1;
    byte *expandedData = 0;
#else
	int faceCount;
	byte *expandedData;
	int mipLevel;
	int mipCount;
	int width;
	int height;
	int face;

#line 177
	assert( image );
	assert( fileHeader );
	assert( data );
	Image_SetupFromFile(image, fileHeader, format);
	faceCount = image->mapType == 5 ? 6 : 1;
	expandedData = NULL;
#endif
	if (format == D3DFMT_X8R8G8B8)
#ifndef GFX_TOOLS
    {
        int imageSize = image->height;
        imageSize *= image->width;
        imageSize *= 4;
        expandedData = (byte *)ri.Hunk_AllocateTempMemoryInternal(imageSize);
    }
    int mipCount = Image_CountMipmapsForFile(fileHeader);
    for (int mipLevel = mipCount - 1; mipLevel >= image->picmip.platform[0]; --mipLevel)
#else
		expandedData = (byte *)RI_Hunk_AllocateTempMemory(image->height * image->width * 4);
	mipCount = Image_CountMipmapsForFile(fileHeader);
	for (mipLevel = mipCount - 1; mipLevel >= image->picmip.platform[PICMIP_PLATFORM_USED]; --mipLevel)
#endif
	{
#ifndef GFX_TOOLS
        int width = I_max(1, fileHeader->dimensions[0] >> (short)mipLevel);
        int height = I_max(1, fileHeader->dimensions[1] >> (short)mipLevel);
        for (int face = 0; face < faceCount; ++face)
#else
		width = I_max(1, fileHeader->dimensions[0] >> (short)mipLevel);
		height = I_max(1, fileHeader->dimensions[1] >> (short)mipLevel);
		for (face = 0; face < faceCount; ++face)
#endif
		{
			if (format == D3DFMT_X8R8G8B8)
			{
				Image_ExpandBgr(data, width * height, expandedData);
#ifndef GFX_TOOLS
                Image_UploadData(image, D3DFMT_X8R8G8B8, (D3DCUBEMAP_FACES)face,
                    mipLevel - image->picmip.platform[0], expandedData);
#else
				Image_UploadData(image, D3DFMT_X8R8G8B8, Image_CubemapFace(face), mipLevel - image->picmip.platform[PICMIP_PLATFORM_USED], expandedData);
#endif
			}
			else
#ifndef GFX_TOOLS
                Image_UploadData(image, format, (D3DCUBEMAP_FACES)face,
                    mipLevel - image->picmip.platform[0], data);
            data += bytesPerPixel * height * width;
#else
			{
				Image_UploadData(image, format, Image_CubemapFace(face), mipLevel - image->picmip.platform[PICMIP_PLATFORM_USED], data);
			}
			data += width * height * bytesPerPixel;
#endif
		}
	}
	if (expandedData)
#ifndef GFX_TOOLS
        ri.Hunk_FreeTempMemory(expandedData);
#else
		RI_Hunk_FreeTempMemory(expandedData);
#endif
}

TOOLS_STATIC void Image_LoadDxtc(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *data, D3DFORMAT format, int bytesPerBlock)
{
	int faceCount;
	int mipLevel;
	int mipCount;
	int width;
	int height;
	int face;

#line 226
	assert( image );
	assert( fileHeader );
	assert( data );



	assert( format == D3DFMT_DXT1 || format == D3DFMT_DXT3 || format == D3DFMT_DXT5 );

	assert( bytesPerBlock == (format == D3DFMT_DXT1 ? 8 : 16) );
	Image_SetupFromFile(image, fileHeader, format);
	faceCount = image->mapType == 5 ? 6 : 1;
	mipCount = Image_CountMipmapsForFile(fileHeader);
	for (mipLevel = mipCount - 1; mipLevel >= image->picmip.platform[PICMIP_PLATFORM_USED]; --mipLevel)
	{
		width = I_max(1, fileHeader->dimensions[0] >> (short)mipLevel);
		height = I_max(1, fileHeader->dimensions[1] >> (short)mipLevel);
		for (face = 0; face < faceCount; ++face)
		{
#ifndef GFX_TOOLS
            Image_UploadData(image, format, (D3DCUBEMAP_FACES)face,
                mipLevel - image->picmip.platform[0], data);
            data += bytesPerBlock * ((height + 3) >> 2) * ((width + 3) >> 2);
#else
			Image_UploadData(image, format, Image_CubemapFace(face), mipLevel - image->picmip.platform[PICMIP_PLATFORM_USED], data);
			data += ((width + 3) >> 2) * ((height + 3) >> 2) * bytesPerBlock;
#endif
		}
	}
}

void Image_LoadFromData(GfxImage *image, const GfxImageFileHeader *fileHeader, const byte *srcData)
{
	image->texture.basemap = 0;
	switch (fileHeader->format)
	{
	case 1: Image_LoadBitmap(image, fileHeader, srcData, D3DFMT_A8R8G8B8, 4); break;
	case 2: Image_LoadBitmap(image, fileHeader, srcData, D3DFMT_X8R8G8B8, 3); break;
	case 3: Image_LoadBitmap(image, fileHeader, srcData, D3DFMT_A8L8, 2); break;
	case 4: Image_LoadBitmap(image, fileHeader, srcData, D3DFMT_L8, 1); break;
	case 5: Image_LoadBitmap(image, fileHeader, srcData, D3DFMT_A8, 1); break;
	case 6: Image_LoadWavelet(image, fileHeader, srcData, D3DFMT_A8R8G8B8, 4); break;
	case 7: Image_LoadWavelet(image, fileHeader, srcData, D3DFMT_X8R8G8B8, 3); break;
	case 8: Image_LoadWavelet(image, fileHeader, srcData, D3DFMT_A8L8, 2); break;
	case 9: Image_LoadWavelet(image, fileHeader, srcData, D3DFMT_L8, 1); break;
	case 10: Image_LoadWavelet(image, fileHeader, srcData, D3DFMT_A8, 1); break;
	case 11: Image_LoadDxtc(image, fileHeader, srcData, D3DFMT_DXT1, 8); break;
	case 12: Image_LoadDxtc(image, fileHeader, srcData, D3DFMT_DXT3, 16); break;
	case 13: Image_LoadDxtc(image, fileHeader, srcData, D3DFMT_DXT5, 16); break;
	default:
#line 345
		sanityFail( va( "unhandled case: %d", fileHeader->format ) );
		break;
	}
}

Bool Image_LoadFromFile(GfxImage *image)
{
	char filepath[64];
	GfxImageFileHeader *imageFile;
#ifdef GFX_TOOLS
	const byte *data;
	int fileSize;
#endif

#line 433
	assert( image );

	assert( image->category == IMG_CATEGORY_LOAD_FROM_FILE );
	assert( !image->texture.basemap );
	if (Com_sprintf(filepath, sizeof(filepath), "%s%s%s", "images/", image->name, ".iwi") < 0)
	{
		Com_Printf("^1ERROR: filename '%s' too long\n", filepath);
		return 0;
	}
#ifndef GFX_TOOLS
    int fileSize = ri.FS_ReadFile(filepath, (void **)&imageFile);
#else
	fileSize = FS_ReadFile(filepath, (void **)&imageFile);
#endif
	if (fileSize < 0)
	{
		Com_Printf("^1ERROR: image '%s' is missing\n", filepath);
		return 0;
	}
	if (!fileSize)
	{
		Com_Printf("^1ERROR: image '%s' has 0 length\n", filepath);
#ifndef GFX_TOOLS
        ri.FS_FreeFile(imageFile);
#else
		FS_FreeFile(imageFile);
#endif
		return 0;
	}

#line 458
	assertMsg( fileSize >= sizeof( *imageFile ), va( "filename: '%s'", filepath ) );
#ifndef GFX_TOOLS
    const byte *data = (const byte *)imageFile + sizeof(GfxImageFileHeader);
#else
	data = (const byte *)imageFile + sizeof(*imageFile);
#endif
	if (imageFile->flags & 3)
		image->noPicmip = 1;
	if (!Image_ValidateHeader(imageFile, filepath))
	{
#ifndef GFX_TOOLS
        ri.FS_FreeFile(imageFile);
#else
		FS_FreeFile(imageFile);
#endif
		return 0;
	}
	Image_LoadFromData(image, imageFile, data);
#ifndef GFX_TOOLS
    ri.FS_FreeFile(imageFile);
#else
	FS_FreeFile(imageFile);
#endif
	return 1;
}

void Image_Generate2D(GfxImage *image, const byte *pixels, int width, int height, D3DFORMAT imageFormat)
{
#line 523
	assert( pixels );
	assertInt( width > 0 && IsPowerOf2( width ), width );
	assertInt( height > 0 && IsPowerOf2( height ), height );
	Image_Setup(image, width, height, 1, 3, 0, imageFormat);

#line 531
	assert( image->cardMemory.platform[PICMIP_PLATFORM_USED] > 0 );
#ifndef GFX_TOOLS
    Image_UploadData(image, imageFormat, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
#else
	Image_UploadData(image, imageFormat, Image_CubemapFace(0), 0, pixels);
#endif
}

void Image_Generate3D(GfxImage *image, const byte *pixels, int width, int height, int depth, D3DFORMAT imageFormat)
{
#line 561
	assert( pixels );
	assertInt( width > 0 && IsPowerOf2( width ), width );
	assertInt( height > 0 && IsPowerOf2( height ), height );
	assertInt( depth > 0 && IsPowerOf2( depth ), depth );
	Image_Setup(image, width, height, depth, 11, 0, imageFormat);

#line 570
	assert( image->cardMemory.platform[PICMIP_PLATFORM_USED] > 0 );
#ifndef GFX_TOOLS
    Image_UploadData(image, imageFormat, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
#else
	Image_UploadData(image, imageFormat, Image_CubemapFace(0), 0, pixels);
#endif
}

#ifndef GFX_TOOLS
void Image_GenerateCube(GfxImage *image, int edgeLen, const byte *pixels,
    int faceBytes, D3DFORMAT format)
#else
void Image_GenerateCube(GfxImage *image, const byte *pixels, int faceBytes, int edgeLen, D3DFORMAT format)
#endif
{
#ifdef GFX_TOOLS
	const byte *facePixels;
	int face;
#endif
#line 600
	assert( pixels );
	assert( edgeLen > 0 );
	assert( IsPowerOf2( edgeLen ) );
	Image_Setup(image, edgeLen, edgeLen, 1, 7, 0, format);


	assert( image->cardMemory.platform[PICMIP_PLATFORM_USED] > 0 );
#ifndef GFX_TOOLS
    const byte *facePixels = pixels;
    for (int face = 0; face < 6; ++face, facePixels += faceBytes)
        Image_UploadData(image, format, (D3DCUBEMAP_FACES)face, 0, facePixels);
#else
	facePixels = pixels;
	for (face = 0; face < 6; ++face, facePixels += faceBytes)
		Image_UploadData(image, format, Image_CubemapFace(face), 0, facePixels);
#endif
}

Bool Image_LoadRaw(GfxImage *image, const char *filepath, int imageTrack)
{
	byte *pixels;
	byte *file;
	int width;
	int height;
	D3DFORMAT format;

	pixels = NULL;
	R_LoadJpg(filepath, &file, &pixels, &width, &height, &format);
	if (!pixels)
		return 0;
#ifndef GFX_TOOLS
    Image_Setup(image, width, height, 1, 3, 0, format);
    Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
    ri.Hunk_FreeTempMemory(pixels);
    ri.FS_FreeFile(file);
#else
	Image_Generate2D(image, pixels, width, height, format);
	RI_Hunk_FreeTempMemory(pixels);
	FS_FreeFile(file);
#endif
	return 1;
}

TOOLS_STATIC void Image_GenerateSpecularity(GfxImage *image) // original name unknown
{
	byte pixels[32 * 256];

	Image_BuildSpecularityMap(0.0f, pixels);
#ifndef GFX_TOOLS
    Image_Setup(image, 32, 256, 1, 3, 0, D3DFMT_L8);
    Image_UploadData(image, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
#else
	Image_Generate2D(image, pixels, 32, 256, D3DFMT_L8);
#endif
}

float Image_IdentityFloat(float value) // original name unknown
{
	return value;
}

TOOLS_STATIC void R_GetLightmapWeightsForDir(const float *dir, float *weights) // original name unknown
{
	// original name unknown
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
		weights[0] = weights[0];
	weights[1] *= 1.0f - weights[0];
	weights[2] *= 1.0f - weights[0];
	weights[3] *= 1.0f - weights[0];
}

TOOLS_STATIC void Image_LoadLightmapWeights(GfxImage *image)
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
#ifndef GFX_TOOLS
        dir[1] = ((float)y + 0.5f) / 32.0f * 2.0f - 1.0f;
#else
		dir[1] = (((float)y + 0.5f) / 32.0f) * 2.0f - 1.0f;
#endif
		for (x = 0; x < 32; x++)
		{
#ifndef GFX_TOOLS
            dir[0] = ((float)x + 0.5f) / 32.0f * 2.0f - 1.0f;
#else
			dir[0] = (((float)x + 0.5f) / 32.0f) * 2.0f - 1.0f;
#endif
			zSq = 1.0f - Vec2Multiply(dir);
			if (zSq < 0.0f)
			{
				Vec2Normalize(dir);
				zSq = 0.0f;
			}
			dir[2] = I_sqrt(zSq);
			R_GetLightmapWeightsForDir(dir, weights);
			ROUND_TO_BYTE(pixel[0], weights[0] * 255.0f);
			ROUND_TO_BYTE(pixel[1], weights[1] * 255.0f);
			ROUND_TO_BYTE(pixel[2], weights[2] * 255.0f);
			ROUND_TO_BYTE(pixel[3], weights[3] * 255.0f);
			pixel += 4;
		}
	}
	Image_Generate2D(image, &pic[0][0][0], 32, 32, D3DFMT_A8R8G8B8);
}

TOOLS_STATIC void Image_GenerateSolidColor(GfxImage *image, byte red, byte green, byte blue, byte alpha) // original name unknown
{
	byte color[4];

#ifndef GFX_TOOLS
    Byte4Set(color, blue, green, red, alpha);
    Image_Setup(image, 1, 1, 1, 3, 0, D3DFMT_A8R8G8B8);
    Image_UploadData(image, D3DFMT_A8R8G8B8, D3DCUBEMAP_FACE_POSITIVE_X, 0, color);
#else
	Byte4SetBgra(color, red, green, blue, alpha);
	Image_Generate2D(image, color, 1, 1, D3DFMT_A8R8G8B8);
#endif
}

TOOLS_STATIC void Image_GenerateCubemapFunction(GfxImage *image, byte *pixels, int resolution,
	int userData, CubemapPixelCallback callback)
{
	float scale = 0.0f;
	int faceAxis[6][3] = {
		{ 0, 5, 3 }, { 1, 4, 3 }, { 2, 0, 4 },
		{ 3, 0, 5 }, { 4, 0, 3 }, { 5, 1, 3 }
	};
	vec3_t facePos;
	vec3_t faceVecs[3];
	scale = facePos[0];
	scale = facePos[1];
	scale = facePos[2];
	float pixelWidth = 1.0f / resolution;
	int pixelIndex = 0;
	for (int face = 0; face < 6; ++face)
	{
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
#ifndef GFX_TOOLS
    Image_GenerateCube(image, resolution, pixels, resolution * resolution * 4,
        D3DFMT_A8R8G8B8);
#else
	Image_GenerateCube(image, pixels, resolution * resolution * 4, resolution, D3DFMT_A8R8G8B8);
#endif
}

float SmoothStep(float t) // original name unknown
{
	return (3.0f - (t + t)) * t * t;
}
#define Image_TransformLightGridVector(x, y, z, out) AxisTransformVector(imageLightGridBasis, x, y, z, out)

TOOLS_STATIC void Image_GetLightGridWeightsForVector(const float *facePos, int subMap, byte *pixel)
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

TOOLS_STATIC void Image_LoadLightGridWeights(GfxImage *image, int subMap)
{
	byte pixels[6 * 32 * 32 * 4];
	Image_GenerateCubemapFunction(image, pixels, 32, subMap, Image_GetLightGridWeightsForVector);
}

TOOLS_STATIC void Image_GetSunHalfAngleForVector(const float *facePos, int ignored, unsigned char *pixel)
{
	float dirFromEye[3];
	float halfAngle[3];
	const float *sunPos;
#ifndef GFX_TOOLS
    float s0;
    float s1;
    float s2;
#endif

#line 906
	assert( rgp.world );
	Vec3NormalizeTo(facePos, dirFromEye);
	sunPos = rgp.world->sunLight.position;
	halfAngle[0] = sunPos[0] - dirFromEye[0];
	halfAngle[1] = sunPos[1] - dirFromEye[1];
	halfAngle[2] = sunPos[2] - dirFromEye[2];
	Vec3Normalize(halfAngle);
#ifndef GFX_TOOLS
    s0 = (halfAngle[0] + 1.0f) * 0.5f;
    s1 = (halfAngle[1] + 1.0f) * 0.5f;
    s2 = (halfAngle[2] + 1.0f) * 0.5f;
    pixel[2] = (unsigned char)I_fround(s0 * 255.0f);
    pixel[1] = (unsigned char)I_fround(s1 * 255.0f);
    pixel[0] = (unsigned char)I_fround(s2 * 255.0f);
#else
	pixel[2] = I_fround(((halfAngle[0] + 1.0f) * 0.5f) * 255.0f);
	pixel[1] = I_fround(((halfAngle[1] + 1.0f) * 0.5f) * 255.0f);
	pixel[0] = I_fround(((halfAngle[2] + 1.0f) * 0.5f) * 255.0f);
#endif
	pixel[3] = 0x80;
}

TOOLS_STATIC void Image_GenerateSunHalfAngle(GfxImage *image) // original name unknown
{
#ifndef GFX_TOOLS
    byte *pixels = (byte *)ri.Hunk_AllocateTempMemoryInternal(6 * 64 * 64 * 4);
#else
	byte *pixels = (byte *)RI_Hunk_AllocateTempMemory(6 * 64 * 64 * 4);
#endif
	Image_GenerateCubemapFunction(image, pixels, 64, 0, Image_GetSunHalfAngleForVector);
#ifndef GFX_TOOLS
    ri.Hunk_FreeTempMemory(pixels);
#else
	RI_Hunk_FreeTempMemory(pixels);
#endif
}

TOOLS_STATIC void Image_GetWaterColorForVector(const float *facePos, int packedColor, byte *pixel)
{
	float normal[3];
	Vec3NormalizeTo(facePos, normal);
#ifndef GFX_TOOLS
    memcpy(pixel, &packedColor, 4);
    float alpha = FresnelTerm(1.0f, 1.333f, normal[2]) * 255.0f;
    pixel[3] = (byte)I_fround(alpha);
#else
	float alpha = FresnelTerm(1.0f, 1.333f, normal[2]);
	*(int *)pixel = packedColor;
	pixel[3] = I_fround(alpha * 255.0f);
#endif
}

TOOLS_STATIC void Image_GenerateWaterColor(GfxImage *image, byte red, byte green, byte blue) // original name unknown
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

TOOLS_STATIC GfxImage *Image_LoadBuiltin(const char *name, byte semantic, int imageTrack)
{
	GfxImage *image;

	if (!strcmp(name, "$white"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);
#line 962
		sanity( image );
		Image_GenerateSolidColor(image, 255, 255, 255, 255);
		return image;
	}
	if (!strcmp(name, "$black"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_GenerateSolidColor(image, 0, 0, 0, 255);
		return image;
	}
	if (!strcmp(name, "$identitynormalmap"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_GenerateSolidColor(image, 128, 128, 255, 128);
		return image;
	}
	if (!strcmp(name, "$specularity"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_GenerateSpecularity(image);
		return image;
	}
	if (!strcmp(name, "$outdoor"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		R_GenerateOutdoorImage(image);
		return image;
	}
	if (!strcmp(name, "$lightmapweights"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_LoadLightmapWeights(image);
		return image;
	}
	if (!strcmp(name, "$lightgridweights0"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_LoadLightGridWeights(image, 0);
		return image;
	}
	if (!strcmp(name, "$lightgridweights1"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_LoadLightGridWeights(image, 1);
		return image;
	}
	if (!strcmp(name, "$watercolor"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);


		sanity( image );
		Image_GenerateWaterColor(image, 51, 64, 77);
		return image;
	}
	if (!strcmp(name, "$sunhalfangle"))
	{
		image = Image_Alloc(name, 1, semantic, imageTrack);

		sanity( image );
		Image_GenerateSunHalfAngle(image);
		return image;
	}
	Com_Printf("ERROR: Unknown built-in image '%s'", name);
#ifndef GFX_TOOLS
    return 0;
#else
	return NULL;
#endif
}

#ifndef GFX_TOOLS
GfxImage *Image_Load(const char *name, int semantic, int imageTrack)
#else
GfxImage *Image_Load(const char *name, byte semantic, int imageTrack)
#endif
{
	GfxImage *image;

	if (name[0] == '$')
		return Image_LoadBuiltin(name, semantic, imageTrack);
	image = Image_Alloc(name, IMG_CATEGORY_LOAD_FROM_FILE, semantic, imageTrack);
#line 1054
	sanity( image );
	return Image_LoadFromFile(image) ? image : NULL;
}

void Image_BuildWaterMap(GfxImage *image)
{
#line 1063
	assert( image );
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
#line 1091
	sanity( image );
#ifndef GFX_TOOLS
    image->width = (unsigned short)imageWidth;
    image->height = (unsigned short)imageHeight;
    if (r_rendererInUse->current.integer == 2)
        Image_Create2DTexture(image, imageWidth, imageHeight, 1, D3DUSAGE_DYNAMIC, D3DFMT_X8R8G8B8, D3DPOOL_DEFAULT);
    else
        Image_Create2DTexture(image, imageWidth, imageHeight, 0, D3DUSAGE_DYNAMIC, D3DFMT_L8, D3DPOOL_DEFAULT);
#else
	image->width = imageWidth;
	image->height = imageHeight;
	Image_BuildWaterMap(image);
#endif
	return image;
}

int marker_r_image_load_obj;
