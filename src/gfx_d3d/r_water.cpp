// some original names unknown
#include "r_local.h"
#include "gfx.h"
#include "rb_backend.h"
#include "r_names.h"

static __declspec(align(128)) WaterGlob waterGlob;

extern __declspec(align(128)) r_backEndGlobals_t backEnd;
extern GfxBackEndData *backEndData;
extern const dvar_t *r_drawWater;
extern "C" void FFT(complex_s *data, unsigned long log2_count, unsigned long stride,
    int *bitSwap, complex_s *trigTable);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face,
    unsigned int mipLevel, const byte *src);
void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize,
    int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize);

#ifdef GFX_TOOLS
static void WaterFrequenciesAtTime(complex_t *H, const water_t *water, float time);
static void WaterAmplitudesFromFrequencies(complex_t *H, const water_t *water);
static void R_WaterNormalMap(byte *pixels, complex_t *H, const water_t *water);
static void R_WaterHeightMap(byte *pixels, const complex_t *H, const water_t *water);
static void GenerateMipMaps(GfxImage *image, D3DFORMAT format, byte *pixels, const water_t *water);
#else
void WaterFrequenciesAtTime(complex_t *H, const water_t *water, float time);
void WaterAmplitudesFromFrequencies(complex_t *H, const water_t *water);
void R_WaterNormalMap(byte *pixels, complex_t *H, const water_t *water);
void R_WaterHeightMap(byte *pixels, const complex_t *H, const water_t *water);
void GenerateMipMaps(GfxImage *image, D3DFORMAT format, byte *pixels, const water_t *water);
#endif

void WaterFrequenciesAtTime(complex_t *H, const water_t *water, float time)
{
    int n;
    int m;
    int vecKIndex;
    int phase;

#line 125
    assert( H );
    assert( water );

    vecKIndex = 0;
    for (n = -((const volatile water_t *)water)->N / 2; n < water->N / 2; ++n)
    {
        for (m = -(water->M / 2); m < water->M / 2; ++m)
        {
#line 138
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

#line 153
                assert( !IS_NAN(H[vecKIndex].real) );
                assert( !IS_NAN(H[vecKIndex].imag) );
            }
            ++vecKIndex;
        }
    }
}

void WaterAmplitudesFromFrequencies(complex_t *H, const water_t *water)
{
    int log2N;
    int log2M;
    int row;
    int column;
    int fftIndex;

#line 171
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

#line 185
        assert( fftIndex >= 0 );
        assert( fftIndex < HCOUNT );
        FFT(&H[fftIndex], log2M, 1, rg.fftBitswap, rg.fftTrigTable);
    }
    for (fftIndex = 0; fftIndex < water->M; ++fftIndex)
    {
#line 194
        assert( fftIndex >= 0 );
        assert( fftIndex < HCOUNT );
        FFT(&H[fftIndex], log2N, water->M, rg.fftBitswap, rg.fftTrigTable);
    }
}
void R_WaterNormalMap(byte *pixels, complex_t *H, const water_t *water) // original name unknown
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
        H[i].real = (float)sqrt(H[i].real * H[i].real + H[i].imag * H[i].imag);
    ixy = 0;
    ixm1y = water->M - 1;
    ixym1 = dz - water->M;
    for (y = 0; y < water->N; ++y)
    {
#line 234
        assert( ixy >= 0 );
        assert( ixm1y >= 0 );
        assert( ixym1 >= 0 );

        assert( ixy < HCOUNT );
        assert( ixm1y < HCOUNT );
        assert( ixym1 < HCOUNT );
        for (x = 0; x < water->M; ++x)
        {
#line 244
            assert( ixy >= 0 );
            assert( ixm1y >= 0 );
            assert( ixym1 >= 0 );

            assert( ixy < HCOUNT );
            assert( ixm1y < HCOUNT );
            assert( ixym1 < HCOUNT );
            height = H[ixy].real;
            dx = height - H[ixm1y].real;
            dy = height - H[ixym1].real;
            scale = 127.5f / (float)sqrt(dx * dx + dy * dy + dz_sqrd);
            ROUND_TO_BYTE(pixels[2], dx * scale + 127.5f);
            ROUND_TO_BYTE(pixels[1], dy * scale + 127.5f);
            ROUND_TO_BYTE(pixels[0], dzFloat * scale + 127.5f);
            pixels[3] = 255;
            pixels += 4;
            ++ixym1;
            ixm1y = ixy;
            ++ixy;
        }
        ixym1 = (ixy - water->M + dz) & (dz - 1);
    }
}

void R_WaterHeightMap(byte *pixels, const complex_t *H, const water_t *water) // original name unknown
{
    float count;
    float scale;
    float height;
    int i;

#line 282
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

void GenerateMipMaps(GfxImage *image, D3DFORMAT format, byte *pixels, const water_t *water)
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

void RB_UploadWaterTexture(GfxImage *image, water_t *water)
{
#line 322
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

int marker_r_water;
