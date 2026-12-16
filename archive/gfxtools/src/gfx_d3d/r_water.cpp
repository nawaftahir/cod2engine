// PC 1.0 water simulation; helper names are descriptive, not debug provenance.
#include "r_local.h"
#include "gfx.h"
#include "rb_backend.h"
#include "r_names.h"


static __declspec(align(128)) WaterGlob waterGlob;


extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern GfxBackEndData *backEndData;
extern const dvar_t *r_drawWater;
void FFT(complex_s *data, unsigned long log2_count, unsigned long stride,
	int *bitSwap, complex_s *trigTable);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face,
	unsigned int mipLevel, const byte *src);
void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize,
	int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize);

































































































// Retail 1002c470: the cosine lookup is phase +255, not +256.
static void WaterFrequenciesAtTime(complex_t *H, const water_t *water, float time)
{
	int n;
	int m;
	int vecKIndex;
	int phase;

	assert( H );
	assert( water );

	vecKIndex = 0;
	for (n = -((const volatile water_t *)water)->N / 2; n < water->N / 2; ++n)
	{
		for (m = -(water->M / 2); m < water->M / 2; ++m)
		{





			assert( vecKIndex >= 0 );
			assert( vecKIndex < HCOUNT );
			if (water->wTerm[vecKIndex] == 0.0f)
			{
				H[vecKIndex].real = 0.0f;
				H[vecKIndex].imag = 0.0f;
			}
			else
			{
				phase = I_fround(water->wTerm[vecKIndex] * time * 162.97466f) & 1023;
				H[vecKIndex].real = water->H0[vecKIndex].real * rg.sinTable[(phase + 255) & 1023];
				H[vecKIndex].imag = water->H0[vecKIndex].imag * rg.sinTable[phase];



				assert( !IS_NAN(H[vecKIndex].real) );
				assert( !IS_NAN(H[vecKIndex].imag) );
			}
			++vecKIndex;
		}
	}
}


// Retail 1002c570: rows first, then strided columns.
static void WaterAmplitudesFromFrequencies(complex_t *H, const water_t *water)
{
	int log2N;
	int log2M;
	int row;
	int column;
	int fftIndex;

	assert( H );
	assert( water );

	log2N = 0;
	while (water->N != (1 << log2N))
		++log2N;
	log2M = 0;
	while (water->M != (1 << log2M))
		++log2M;
	for (row = 0; row < water->N; ++row)
	{
		fftIndex = row * water->M;


		assert( fftIndex >= 0 );
		assert( fftIndex < HCOUNT );
		FFT(&H[fftIndex], log2M, 1, rg.fftBitswap, rg.fftTrigTable);
	}
	for (fftIndex = 0; fftIndex < water->M; ++fftIndex)
	{



		assert( fftIndex >= 0 );
		assert( fftIndex < HCOUNT );
		FFT(&H[fftIndex], log2N, water->M, rg.fftBitswap, rg.fftTrigTable);
	}
}
static void R_WaterNormalMap(byte *pixels, complex_t *H, const water_t *water)
{
	int dz;
	float dzFloat;
	float dz_sqrd;
	float height;
	float dx = 0.0f;
	float dy = 0.0f;
	float scale = 0.0f;
	int i;
	int x;
	int y;
	int ixy;
	int ixm1y;
	int ixym1;
	dz = water->M * water->N;
	assert( pixels );
	assert( H );
	assert( water->M == water->N );
	assertInt( dz < 65535, dz );
	dzFloat = (float)dz;
	dz_sqrd = (float)dz * (float)dz;

	sanityFloat( dz_sqrd > 0.0, dz_sqrd );
	for (i = 0; i < dz; ++i)
		H[i].real = I_sqrt(H[i].real * H[i].real + H[i].imag * H[i].imag);
	ixy = 0;
	ixm1y = water->M - 1;
	ixym1 = dz - water->M;
	for (y = 0; y < water->N; ++y)
	{




		assert( ixy >= 0 );
		assert( ixm1y >= 0 );
		assert( ixym1 >= 0 );

		assert( ixy < HCOUNT );
		assert( ixm1y < HCOUNT );
		assert( ixym1 < HCOUNT );
		for (x = 0; x < water->M; ++x)
		{

			assert( ixy >= 0 );
			assert( ixm1y >= 0 );
			assert( ixym1 >= 0 );

			assert( ixy < HCOUNT );
			assert( ixm1y < HCOUNT );
			assert( ixym1 < HCOUNT );
			height = H[ixy].real;
			dx = height - H[ixm1y].real;
			dy = height - H[ixym1].real;
			scale = 127.5f / I_sqrt(dx * dx + dy * dy + dz_sqrd);
			pixels[2] = (byte)I_fround(dx * scale + 127.5f);
			pixels[1] = (byte)I_fround(dy * scale + 127.5f);
			pixels[0] = (byte)I_fround(dzFloat * scale + 127.5f);
			pixels[3] = 255;
			pixels += 4;
			++ixym1;
			ixm1y = ixy;
			++ixy;
		}
		ixym1 = (ixy - water->M + dz) & (dz - 1);
	}
}







// Retail 1002c7b0: clamp by value -1, preserving unordered comparison behavior.
static void R_WaterHeightMap(byte *pixels, const complex_t *H, const water_t *water)
{
	float count;
	float scale;
	float height;
	int i;

	assert( pixels );
	assert( H );
	assert( water->M == water->N );
	count = (float)(water->M * water->N);
	for (i = 0; i < water->M * water->N; ++i)
	{
		height = I_sqrt(H[i].real * H[i].real + H[i].imag * H[i].imag) / count;
		if (height - 1.0f >= 0.0f)
			height = 1.0f;
		*pixels = (byte)I_fround(height * 255.0f);
		++pixels;
	}
}

// Retail 1002c850: in-place luminance mips, including rectangular tails.
static void GenerateMipMaps(GfxImage *image, D3DFORMAT format, byte *pixels, const water_t *water)
{
	int width;
	int height;
	unsigned int mipLevel;
	assert( image );
	assert( pixels );
	assert( water );
	width = water->M;
	height = water->N;
	mipLevel = 1;
	while (width > 1 || height > 1)
	{
		R_DownsampleMipMapBilinear(pixels, 16384, width, height, 1, pixels, 16384);
		Image_UploadData(image, format, D3DCUBEMAP_FACE_POSITIVE_X, mipLevel, pixels);
		width = I_max(1, width >> 1);
		height = I_max(1, height >> 1);
		++mipLevel;
	}
}


// Retail 1002c910: stamp even disabled water; only the DX9 path builds mips.
void RB_UploadWaterTexture(GfxImage *image, water_t *water)
{
	assert( image );
	assert( water );
	if (water->writable.frameCount == backEndData->frameCount)
		return;
	water->writable.frameCount = backEndData->frameCount;
	if (!r_drawWater->current.enabled)
		return;
	WaterFrequenciesAtTime(waterGlob.H, water, backEnd.sceneDef.floatTime);
	WaterAmplitudesFromFrequencies(waterGlob.H, water);
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		R_WaterNormalMap(waterGlob.pixels, waterGlob.H, water);
		Image_UploadData(image, D3DFMT_A8R8G8B8, D3DCUBEMAP_FACE_POSITIVE_X, 0, waterGlob.pixels);
	}
	else
	{
		R_WaterHeightMap(waterGlob.pixels, waterGlob.H, water);
		Image_UploadData(image, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, waterGlob.pixels);
		GenerateMipMaps(image, D3DFMT_L8, waterGlob.pixels, water);
	}
}
