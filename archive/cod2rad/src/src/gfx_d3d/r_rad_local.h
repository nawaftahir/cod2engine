// Types and prototypes used by the cod2rad image, light and surface loaders.
#pragma once
#include "../qcommon/qcommon.h"
#include "../universal/com_math.h"

typedef unsigned char Bool;
typedef void *(*Alloc_t)(int);

// engine functions the loaders call (kept local: the shared headers pull in unrelated code)
int FS_ReadFile(const char *qpath, void **buffer);
void FS_FreeFile(void *buffer);
extern "C" void *Z_MallocInternal(int size);

// level 1 assertions ("sanity"), same per-site ignore state as assert
#define sanity(expr) \
	{ \
		static bool s_assertDisable = false; \
		if ( !(expr) ) { if ( s_assertDisable ) {} else  \
		{ \
			switch ( MyAssertHandler( #expr, __FILE__, __LINE__, 1, 1 ) ) \
			{ \
			case 0: \
				DebugBreak(); \
				break; \
			case 2: \
				s_assertDisable = true; \
				break; \
			} \
		} } else {} \
	}
#define sanityFail(msg) assertFailMsg(1, msg)

struct GfxImage;
union GfxColor
{
	unsigned int packed;
	byte array[4];
};

struct GfxImageFileHeader
{
	char tag[3];
	byte version;
	byte format;
	byte flags;
	short dimensions[3];
	int fileSizeForPicmip[4];
};

struct WaveletHuffmanDecode
{
	short value;
	short bits;
};

struct WaveletDecode
{
	unsigned short value;
	unsigned short bit;
	const byte *data;
	int width;
	int height;
	int channels;
	int bpp;
	int mipLevel;
	Bool dataInitialized;
};

struct GfxLightImage
{
	GfxImage *image;
	byte samplerState;
};

struct GfxLightDef
{
	int type;
	GfxLightImage cookie;
	GfxLightImage attenuation;
	const char *name;
};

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

void Image_GetRawPixels(const char *imageName, GfxRawImage *image);

struct IDirect3DVertexBuffer9;
struct IDirect3DIndexBuffer9;
struct XVertexBuffer;
typedef unsigned short r_index_t;

struct XRigidSurface
{
	IDirect3DVertexBuffer9 *vb;
};

struct XSurface
{
	byte tileMode;
	short vertCount;
	short triCount;
	short boneOffset;
	int (*triIndices)[4];
	XVertexBuffer *verts;
	XRigidSurface surfRigid;
	IDirect3DIndexBuffer9 *indexBuffer;
};

struct XBlendInfo
{
	vec3_t offset;
	short boneOffset;
	unsigned short boneWeight;
};

struct XVertexInfo
{
	vec3_t normal;
	byte color[4];
	vec3_t binormal;
	float texCoordX;
	vec3_t tangent;
	float texCoordY;
	vec3_t offset;
	byte numWeights;
	byte boneWeight;
	short boneOffset;
};

struct GfxVertex
{
	vec4_t xyzw;
	vec3_t normal;
	GfxColor color;
	vec2_t texCoord;
	vec3_t binormal;
	vec3_t tangent;
};

struct GfxVertexDx7
{
	vec3_t xyz;
	vec3_t normal;
	GfxColor color;
	vec2_t texCoord;
};

int VecNCompareCustomEpsilon(const float *v0, const float *v1, float epsilon, int coordCount);
inline int Vec3CompareEpsilon(const vec3_t a, const vec3_t b)
{
	return VecNCompareCustomEpsilon(a, b, 0.001f, 3);
}

template<typename T>
T Buf_Read(const byte **pos);
