// Screenshots, console captures and cubemap shots.
#include "r_local.h"
#include <math.h>
#include <stdio.h>
#include <dxerr9.h>
#include "gfx.h"

// r_screenshot.cpp - cubemap shots and screenshots.
extern "C" void Com_Memcpy(void *dest, const void *src, int count);

float Vec3Normalize(float *v);

struct CubemapShotGlob
{
	unsigned char *pixels[6];
};

// Retail 0x10696bb4
CubemapShotGlob cubeShotGlob;



void RB_SetRenderTarget(GfxRenderTargetId newTargetId);
void R_GammaCorrect(int bufferSize, byte *buffer);
extern const dvar_t *r_overbrightBits;

// Retail 0x101903a8; index 0 is CUBEMAPSHOT_NONE.
const float cubemapShotAxis[7][3][3] =
{
	{ { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } },
	{ { 0.0f, 0.0f, 1.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
	{ { 0.0f, 0.0f, -1.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f } },
	{ { 0.0f, 1.0f, 0.0f }, { -1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
	{ { 0.0f, -1.0f, 0.0f }, { 1.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
	{ { 1.0f, 0.0f, 0.0f }, { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
	{ { -1.0f, 0.0f, 0.0f }, { 0.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } },
};

float FresnelTerm(float n0, float n1, float cosIncidentAngle);

static void R_CaptureCubemapShot(int shotIndex);
static void R_ClearForCubemapShot();
void R_BeginCubemapShot(int pixelWidthHeight, int pixelBorder);
void R_EndCubemapShot(int shotIndex);
static byte R_CubemapShotCalcReflectionFactor(int shotIndex, int colIndex, int rowIndex, float n0, float n1);
static void R_CopyCubemapShot(const byte *srcBuffer, byte *targa);
static void R_CubemapShotApplyFresnelToTarga(int shotIndex, float n0, float n1, byte *targa);
static void R_CubemapShotWriteTargaFile(const char *filename, int shotIndex, float n0, float n1);
void R_SaveCubemapShot(const char *filename, int shotIndex, float n0, float n1);
static __forceinline void R_GetDirForCubemapPixel(int faceIndex, float x, float y, float *dir);
static void R_CubemapLightingForDir(float (**linearColors)[3], int width, int height, const float *dir, const float *baseColor, unsigned char *pixel);
static void R_CubemapLighting(float (**linearColors)[3], int width, int height, const float *baseColor, unsigned char **pixels);
static void R_CubemapShotExtractLinearLight(unsigned char **pixels, int width, int height, float (**linearColors)[3]);
void R_LightingFromCubemapShots(const float *baseColor);

// Two empty functions without callers, names unknown.
void R_ScreenshotUnknown0()
{
}
void R_ScreenshotUnknown1()
{
}
// The tools renderer takes no screenshots.
void R_ScreenshotCommand(int type)
{
}









































































































































































































































































































































































































































































static byte R_CubemapShotCalcReflectionFactor(int shotIndex, int colIndex, int rowIndex, float n0, float n1)
{
	float dir[3];

	assertInt( shotIndex > CUBEMAPSHOT_NONE, shotIndex );
	assertInt( shotIndex < CUBEMAPSHOT_COUNT, shotIndex );
	assertInt( colIndex >= 0, colIndex );
	assertInt( colIndex < dx.cubemapShotRes, colIndex );
	assertInt( rowIndex >= 0, rowIndex );
	assertInt( rowIndex < dx.cubemapShotRes, rowIndex );
	assertFloat( n0 != 0, n0 );
	assertFloat( n1 != 0, n1 );
	VectorScale(cubemapShotAxis[shotIndex][0], dx.cubemapShotRes * 0.5f, dir);
	VectorMA(dir, colIndex - dx.cubemapShotRes * 0.5f + 0.5f, cubemapShotAxis[shotIndex][1], dir);
	VectorMA(dir, rowIndex - dx.cubemapShotRes * 0.5f + 0.5f, cubemapShotAxis[shotIndex][2], dir);



	Vec3Normalize(dir);
	return (byte)I_fround(FresnelTerm(n0, n1, dir[2]) * 255.0f);
}

// Empty function without callers, name unknown.
void R_ScreenshotUnknown2()
{
}








































// Retail 100266f0: flip complete BGRA words, leaving the odd middle row alone.
// Name unconfirmed; Retail 10026760/65: retail keeps a standalone copy of the capture tail.
// CoD4 name; Retail 100267b0/46: retail keeps a standalone copy of the TGA header init.
static void R_CubemapShotWriteTargaHeader(byte *fileBuffer, int res)
{
	assert( fileBuffer );
	assertInt( res > 0, res );
	memset(fileBuffer, 0, 18);
	fileBuffer[2] = 2;
	fileBuffer[12] = (byte)res;
	fileBuffer[13] = (byte)(res >> 8);
	fileBuffer[14] = (byte)res;
	fileBuffer[15] = (byte)(res >> 8);
	fileBuffer[16] = 32;
}






// Retail 100267e0: preserve BGRA channel order after the18-byte TGA header.
static void R_CopyCubemapShot(const byte *srcBuffer, byte *targa)
{
	int row;
	int column;
	int offset;

	assert( srcBuffer );
	assert( targa );
	for (row = 0; row < dx.cubemapShotRes; ++row)
	{
		for (column = 0; column < dx.cubemapShotRes; ++column)
		{
			offset = (row * dx.cubemapShotRes + column) * 4;
			int dst = offset + 18;
			targa[dst + 2] = srcBuffer[offset + 2];
			targa[dst + 1] = srcBuffer[offset + 1];
			targa[dst] = srcBuffer[offset];
			targa[dst + 3] = srcBuffer[offset + 3];
		}
	}
}




// Retail 10026840: only the alpha byte is replaced, including for failed writes.
static void R_CubemapShotApplyFresnelToTarga(int shotIndex, float n0, float n1, byte *targa)
{
	int row;
	int column;
	int offset;

	assert( targa );
	assertInt( shotIndex > CUBEMAPSHOT_NONE && shotIndex < CUBEMAPSHOT_COUNT, shotIndex );
	for (row = 0; row < dx.cubemapShotRes; ++row)
	{
		for (column = 0; column < dx.cubemapShotRes; ++column)
		{
			offset = (row * dx.cubemapShotRes + column) * 4 + 18;
			targa[offset + 3] = R_CubemapShotCalcReflectionFactor(shotIndex, column, row, n0, n1);
		}
	}
}




// Retail 100268b0: failed capture still follows the flip/gamma path.
static void R_CaptureCubemapShot(int shotIndex)
{
	int imgIndex;

	assertInt( shotIndex > CUBEMAPSHOT_NONE && shotIndex < CUBEMAPSHOT_COUNT, shotIndex );
	imgIndex = shotIndex - 1;
	int size = dx.cubemapShotRes * dx.cubemapShotRes * 4;
	cubeShotGlob.pixels[imgIndex] = (byte *)ri.Z_MallocInternal(size);


	sanity( cubeShotGlob.pixels[imgIndex] );
}



// Retail 10026920: release both buffers without clearing the saved face pointer.
static void R_CubemapShotWriteTargaFile(const char *filename, int shotIndex, float n0, float n1)
{
	byte *targa;
	int fileSize;

	assert( filename );
	assertInt( shotIndex > CUBEMAPSHOT_NONE && shotIndex < CUBEMAPSHOT_COUNT, shotIndex );
	fileSize = 4 * dx.cubemapShotRes * dx.cubemapShotRes + 18;
	targa = (byte *)ri.Z_MallocInternal(fileSize);


	sanity( targa );
	R_CubemapShotWriteTargaHeader(targa, dx.cubemapShotRes);
	R_CopyCubemapShot(cubeShotGlob.pixels[shotIndex - 1], targa);
	R_CubemapShotApplyFresnelToTarga(shotIndex, n0, n1, targa);
	ri.FS_WriteFile(filename, targa, fileSize);
	ri.Z_FreeInternal(targa);
	ri.Z_FreeInternal(cubeShotGlob.pixels[shotIndex - 1]);
}




// Retail 100269c0; descriptive name, historical helper name unconfirmed.
static void R_ClearForCubemapShot()
{
	RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
	R_DX_CALL( dx.device->Clear( 0, 0, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER | D3DCLEAR_STENCIL, D3DCOLOR_ARGB( 255, 255, 0, 255 ), 1, 0 ) );
}

// Name unconfirmed; Retail 10026a40/7: retail keeps a standalone copy of this restore.
static __forceinline void R_RestoreFrameBufferTarget()
{
	RB_SetRenderTarget(R_RENDERTARGET_FRAME_BUFFER);
}

// Retail 10026a50: API59 slot64 narrows both arguments to unsigned shorts.
void R_BeginCubemapShot(int pixelWidthHeight, int pixelBorder)
{
	assertInt( pixelWidthHeight > 0, pixelWidthHeight );
	assertInt( pixelWidthHeight < 65536, pixelWidthHeight );
	assertInt( pixelBorder >= 0, pixelBorder );
	assertInt( pixelBorder < pixelWidthHeight, pixelBorder );
	dx.cubemapShotRes = (unsigned short)pixelWidthHeight;
	dx.cubemapShotPixelBorder = (unsigned short)pixelBorder;
	R_ClearForCubemapShot();
}

// Retail 10026a70: API59 slot65 restores the framebuffer after capture.
void R_EndCubemapShot(int shotIndex)
{
	R_CaptureCubemapShot(shotIndex);
	R_RestoreFrameBufferTarget();
}

// Retail 10026a90: API59 slot66 adapts the public filename-first parameter order.
void R_SaveCubemapShot(const char *filename, int shotIndex, float n0, float n1)
{
	R_CubemapShotWriteTargaFile(filename, shotIndex, n0, n1);
}

// CoD4 name; Retail 10026ab0/121: retail keeps a standalone copy.
static __forceinline void R_GetDirForCubemapPixel(int faceIndex, float x, float y, float *dir)
{
	int shotIndex = faceIndex + 1;
	VectorMA(cubemapShotAxis[shotIndex][0], x, cubemapShotAxis[shotIndex][1], dir);
	VectorMA(dir, y, cubemapShotAxis[shotIndex][2], dir);
	Vec3Normalize(dir);
}

static void R_CubemapLightingForDir(float (**linearColors)[3], int width, int height, const float *dir, const float *baseColor, unsigned char *pixel)
{
	float color[3];
	float sourceDir[3];
	float facing;
	int sampleCount;
	int faceIndex;
	int x;
	int y;
	float xCoord;
	float yCoord;

	VectorClear(color);
	sampleCount = 0;
	for (faceIndex = 0; faceIndex < 6; ++faceIndex)
	{
		for (y = 0; y < height; ++y)
		{
			for (x = 0; x < width; ++x)
			{
				yCoord = ((y + 0.5f) + (y + 0.5f)) / height - 1.0f;
				xCoord = ((x + 0.5f) + (x + 0.5f)) / width - 1.0f;
				R_GetDirForCubemapPixel(faceIndex, xCoord, yCoord, sourceDir);
				facing = sourceDir[0] * dir[0] + (sourceDir[1] * dir[1] + sourceDir[2] * dir[2]);
				if (!(facing <= 0.0f))
				{
					VectorMA(color, facing, linearColors[faceIndex][y * width + x], color);
					++sampleCount;
				}
			}
		}
	}
	VectorScale(color, 1.0f / sampleCount, color);
	color[0] = pow(color[0], 1.0f / 2.2f);
	color[1] = pow(color[1], 1.0f / 2.2f);
	color[2] = pow(color[2], 1.0f / 2.2f);
	Vec3Mul(color, baseColor, color);
	pixel[2] = I_fround(I_fmin(1.0f, color[0]) * 255.0f);
	pixel[1] = I_fround(I_fmin(1.0f, color[1]) * 255.0f);
	pixel[0] = I_fround(I_fmin(1.0f, color[2]) * 255.0f);
	pixel[3] = 0xff;
}

static void R_CubemapLighting(float (**linearColors)[3], int width, int height, const float *baseColor, unsigned char **pixels)
{
	float dir[3];
	int faceIndex;
	int x;
	int y;
	float xCoord;
	float yCoord;

	for (faceIndex = 0; faceIndex < 6; ++faceIndex)
	{
		for (y = 0; y < height; ++y)
		{
			for (x = 0; x < width; ++x)
			{
				yCoord = ((y + 0.5f) + (y + 0.5f)) / height - 1.0f;
				xCoord = ((x + 0.5f) + (x + 0.5f)) / width - 1.0f;
				R_GetDirForCubemapPixel(faceIndex, xCoord, yCoord, dir);
				R_CubemapLightingForDir(linearColors, width, height, dir, baseColor, &pixels[faceIndex][4 * (y * width + x)]);
			}
		}
	}
}

static void R_CubemapShotExtractLinearLight(unsigned char **pixels, int width, int height, float (**linearColors)[3])
{
	int faceIndex;
	int pixelIndex;
	int x;
	int y;

	for (faceIndex = 0; faceIndex < 6; ++faceIndex)
	{
		pixelIndex = 0;
		for (y = 0; y < height; ++y)
		{
			for (x = 0; x < width; ++x)
			{
				linearColors[faceIndex][pixelIndex][0] = pow(pixels[faceIndex][4 * pixelIndex + 2] * (1.0f / 255.0f), 2.2f);
				linearColors[faceIndex][pixelIndex][1] = pow(pixels[faceIndex][4 * pixelIndex + 1] * (1.0f / 255.0f), 2.2f);
				linearColors[faceIndex][pixelIndex][2] = pow(pixels[faceIndex][4 * pixelIndex] * (1.0f / 255.0f), 2.2f);
				++pixelIndex;
			}
		}
	}
}

void R_LightingFromCubemapShots(const float *baseColor)
{
	int pixelsPerFace;
	float (*linearColors[6])[3];

	pixelsPerFace = dx.cubemapShotRes * dx.cubemapShotRes;
	linearColors[0] = (float (*)[3])ri.Z_MallocInternal(72 * pixelsPerFace);
	linearColors[1] = &linearColors[0][pixelsPerFace];
	linearColors[2] = &linearColors[1][pixelsPerFace];
	linearColors[3] = &linearColors[2][pixelsPerFace];
	linearColors[4] = &linearColors[3][pixelsPerFace];
	linearColors[5] = &linearColors[4][pixelsPerFace];
	R_CubemapShotExtractLinearLight(cubeShotGlob.pixels, dx.cubemapShotRes, dx.cubemapShotRes, linearColors);
	R_CubemapLighting(linearColors, dx.cubemapShotRes, dx.cubemapShotRes, baseColor, cubeShotGlob.pixels);
	ri.Z_FreeInternal(linearColors[0]);
}
