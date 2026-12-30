#include "r_local.h"
#include "r_image_registry.h"
#include <string.h>
#include <algorithm>
#ifdef GFX_TOOLS
#include "com_math.h"
#else
#include "universal/com_math.h"
#endif
#include "gfx.h"
#include "r_image.h"
#ifndef GFX_TOOLS
#include <dxerr9.h>
#define R_ErrorDescription DXGetErrorDescription9
#endif

#ifdef GFX_TOOLS
int marker_r_image;
#endif
struct ImageGlobals
{
	GfxImage *imageHashTable[2048];
	int picmip;
	int picmipBump;
	int picmipSpec;
	CardMemory totalMemory;
};
#ifdef GFX_TOOLS
GfxImage g_imageProgs[12] = { 0 };
ImageGlobals imageGlobals = { 0 };
#else
ImageGlobals imageGlobals;
GfxImage g_imageProgs[13];
#endif
#ifndef COD2SP
static
#endif
const char *g_imageProgNames[] =
{
	"$dynamic_shadows", "$shadow_cookie", "$shadow_cookie_blur",
#ifndef GFX_TOOLS
	"$floatz",
#endif
	"$blurred_screen", "$glow_0", "$glow_1", "$pingpong_0", "$pingpong_1",
	"$resolved_post_sun", "$resolved_scene", "$savedscreen", "$raw"
};

static const char *imageTypeName[10] =
{
	"misc  ", "debug ", "$tex+?", "ui    ", "lmap  ",
	"light ", "f/x   ", "hud   ", "model ", "world "
};

static const char *g_platform_name[2] = { "current", " min_pc" };

unsigned int R_AvailableTextureMemory();
#ifndef GFX_TOOLS
int R_GetMinSpecImageMemory();
void RB_SetSampler(int samplerIndex, unsigned char samplerState, GfxImage *image);
GfxImage *Image_LoadBuiltin(const char *name, byte semantic, int imageTrack);
void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize, int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize);
#endif

int Image_MipDimension(int size, int mipLevel) // original name unknown
{
	return I_max(1, size >> mipLevel);
}

static Bool Image_IsCodeTrack(int track) // original name unknown
{
	return track >= 0 && (track <= 1 || track == 4);
}

#ifndef GFX_TOOLS
static void R_AddImageToList(GfxImage *image, void *data)
#else
static void R_AddImageToList(XAssetHeader header, void *data)
#endif
{
	ImageList *imageList = (ImageList *)data;

#line 188
	assert( imageList->count < ARRAY_COUNT( imageList->image ) );
#ifndef GFX_TOOLS
	imageList->image[imageList->count] = image;
#else
	imageList->image[imageList->count] = header.image;
#endif
	++imageList->count;
}

void R_GetImageList(ImageList *imageList)
{
#line 196
	assert( imageList );
	imageList->count = 0;
#ifndef GFX_TOOLS
	Image_Iterate(R_AddImageToList, imageList);
#else
	DB_EnumXAssets(3, R_AddImageToList, imageList, 1);
#endif
}

void R_SumOfUsedImages(Image_MemUsage *usage)
{
	ImageList list;
	int memoryByTrack[10];
	int total;
	int index;
	GfxImage *image;
	int memory;
	int track;

#line 213
	assert( usage );
#ifndef GFX_TOOLS
	total = 0;
#endif
	R_GetImageList(&list);
	memset(memoryByTrack, 0, sizeof(memoryByTrack));
#ifdef GFX_TOOLS
	total = 0;
#endif
	for (index = 0; index < list.count; ++index)
	{
		image = list.image[index];

#line 225
		assert( image );
		memory = image->cardMemory.platform[PICMIP_PLATFORM_USED];
		track = image->track;
		memoryByTrack[track] += memory;
		if (!Image_IsCodeTrack(track))
			total += memory;
	}
	usage->total = total;
	usage->lightmap = memoryByTrack[4];

#line 246
	assertMsg( dx.deviceLost || usage->total == imageGlobals.totalMemory.platform[PICMIP_PLATFORM_USED], va( "%i != %i", usage->total, imageGlobals.totalMemory.platform[PICMIP_PLATFORM_USED] ) );
	usage->minspec = imageGlobals.totalMemory.platform[1];
}

int R_GetMinSpecImageMemory()
{
	return imageGlobals.totalMemory.platform[1];
}

TOOLS_STATIC int Image_HashBucket(const char *name) // original name unknown
{
	return R_HashAssetName(name) & 0x7ff;
}

void Image_Release(GfxImage *image)
{
#line 282
	assert( image );
	if (!Image_IsCodeTrack(image->track))
	{
		imageGlobals.totalMemory.platform[0] -= image->cardMemory.platform[0];
		imageGlobals.totalMemory.platform[1] -= image->cardMemory.platform[1];
	}
	if (image->texture.basemap)
	{
		image->texture.basemap->Release();
		image->texture.basemap = NULL;
		memset(&image->cardMemory, 0, sizeof(image->cardMemory));
	}
	else
	{

#line 308
		assert( !image->cardMemory.platform[PICMIP_PLATFORM_USED] );
	}
	image->mapType = 0;
}

TOOLS_STATIC void Image_GetMipmapResolution(int baseWidth, int baseHeight, int mipmap, unsigned short *mipWidth, unsigned short *mipHeight)
{
#line 318
	assertInt( baseWidth > 0, baseWidth );
	assertInt( baseHeight > 0, baseHeight );
	assertInt( mipmap >= 0, mipmap );
	assert( mipWidth );
	assert( mipHeight );
	*mipWidth = I_max(1, baseWidth >> mipmap);
	*mipHeight = I_max(1, baseHeight >> mipmap);

	sanityInt( *mipWidth > 0, *mipWidth );
	sanityInt( *mipHeight > 0, *mipHeight );
}

TOOLS_STATIC int Image_GetPlatformScreenWidth(int platform)
{
	switch (platform)
	{
	case 1:
		return 640;
	default:
#line 342
		assert( platform == PICMIP_PLATFORM_USED );
		return vidConfig.width;
	}
}

TOOLS_STATIC int Image_GetPlatformScreenHeight(int platform)
{
	switch (platform)
	{
	case 1:
		return 480;
	default:
#line 357
		assert( platform == PICMIP_PLATFORM_USED );
		return vidConfig.height;
	}
}

void Image_TrackFullscreenTexture(GfxImage *image, int picmip, D3DFORMAT format)
{
	int platform;
	int screenWidth;
	int screenHeight;
	unsigned short width;
	unsigned short height;
	int memory;

	for (platform = 0; platform < 2; ++platform)
	{
		screenWidth = Image_GetPlatformScreenWidth(platform);
		screenHeight = Image_GetPlatformScreenHeight(platform);
		Image_GetMipmapResolution(screenWidth, screenHeight, picmip, &width, &height);
		memory = Image_GetCardMemoryAmount(3, format, width, height, 1);
		image->cardMemory.platform[platform] += memory;
		if (!Image_IsCodeTrack(image->track))
			imageGlobals.totalMemory.platform[platform] += memory;
	}
}

void Image_TrackTexture(GfxImage *image, int imageFlags, D3DFORMAT format, int width, int height, int depth)
{
	int platform;
	int picmip;
	int mipWidth;
	int mipHeight;
	int mipDepth;
	int memory;

	for (platform = 0; platform < 2; ++platform)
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
#ifndef GFX_TOOLS
			mipWidth = I_sel(1 - (width >> picmip), 1, width >> picmip);
#else
			mipWidth = I_max(1, width >> picmip);
#endif
			mipHeight = I_max(1, height >> picmip);
			mipDepth = I_max(1, depth >> picmip);
		}
		memory = Image_GetCardMemoryAmount(imageFlags, format, mipWidth, mipHeight, mipDepth);
		image->cardMemory.platform[platform] = memory;
		if (!Image_IsCodeTrack(image->track))
			imageGlobals.totalMemory.platform[platform] += memory;
	}
}
#ifdef GFX_TOOLS
// original name unknown
void Image_UploadBaseLevel(GfxImage *image, const byte *pixels, D3DFORMAT format)
{
	Image_UploadData(image, format, Image_CubemapFace(0), 0, pixels);
}
#endif

static int Image_GetAvailableHashLocation(const char *name)
{
	int hashIndex;

	for (hashIndex = Image_HashBucket(name); imageGlobals.imageHashTable[hashIndex]; hashIndex = (hashIndex + 1) & 0x7ff)
		;
	return hashIndex;
}

TOOLS_STATIC void Image_Construct(const char *name, int nameSize, unsigned char category, unsigned char semantic, unsigned char imageTrack, GfxImage *image)
{
#line 448
	assert( name );
	assertInt( nameSize > 0, nameSize );
	assert( image );
	memcpy((char *)image->name, name, nameSize);

#line 456
	assert( category != IMG_CATEGORY_UNKNOWN );
	image->category = category;
	image->semantic = semantic;
	image->track = imageTrack;
}
#ifndef GFX_TOOLS
#pragma inline_depth(0)
#endif

GfxImage *Image_AllocProg(int imageProgType, unsigned char category)
{
	GfxImage *image;
	const char *name;
	image = &g_imageProgs[imageProgType];
#line 483
	sanity( image );
	name = g_imageProgNames[imageProgType];
	image->name = name;

#line 488
	assert( category != IMG_CATEGORY_UNKNOWN );
	image->category = category;
	image->semantic = TS_2D;
	image->track = 0;
	imageGlobals.imageHashTable[Image_GetAvailableHashLocation(name)] = image;
	return image;
}
#ifndef GFX_TOOLS
#pragma inline_depth()
#endif

GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack)
{
	GfxImage *image;
	int nameSize;

#line 523
	assert( name );
	nameSize = strlen(name) + 1;
#ifndef GFX_TOOLS
	image = (GfxImage *)ri.Hunk_AllocInternal(sizeof(GfxImage) + nameSize);
#else
	image = (GfxImage *)ri.Z_MallocInternal(sizeof(*image) + nameSize);
#endif

#line 532
	sanity( image );
	image->name = (char *)(image + 1);
	Image_Construct(name, nameSize, category, semantic, imageTrack, image);
	imageGlobals.imageHashTable[Image_GetAvailableHashLocation(name)] = image;
	return image;
}

TOOLS_STATIC inline bool Image_IsCodeImage(const GfxImage *image)
{
	return image >= g_imageProgs && image < g_imageProgs + ARRAY_COUNT(g_imageProgs);
}

TOOLS_STATIC void Image_Free(GfxImage *image)
{
	Image_Release(image);
#ifdef GFX_TOOLS
	if (!Image_IsCodeImage(image))
		ri.Z_FreeInternal(image);
#endif
}

GfxImage *Image_AllocTemp() // original name unknown
{
	GfxImage *image = NULL;

	image = (GfxImage *)ri.Z_MallocInternal((int)image->name + sizeof(R_TEMP_IMAGE_NAME));
	Image_Construct(R_TEMP_IMAGE_NAME, sizeof(R_TEMP_IMAGE_NAME), 7, TS_2D, 0, image);
	return image;
}
#ifndef GFX_TOOLS
// original name unknown
void Image_FreeZ(GfxImage *image)
{
	Image_Release(image);
	ri.Z_FreeInternal(image);
}
#else
void Image_FreeTemp(GfxImage *image)
{
#line 582
	assert( image );
	assert( !stricmp( image->name, R_TEMP_IMAGE_NAME ) );
	Image_Release(image);
	ri.Z_FreeInternal(image);
}
#endif

void R_ShutdownImages()
{
	GfxImage *keep[2048];
	GfxImage *image;
	int keepCount;
	int keepIndex;

#ifdef GFX_TOOLS
	RB_UnbindAllImages();
#else
	if (!dx.deviceLost)
		for (int sampler = 0; sampler < vidConfig.maxTextureMaps; ++sampler)
			RB_SetSampler(sampler, 0, 0);
#endif
	keepCount = 0;
	for (unsigned int hashIndex = 0; hashIndex < 2048; ++hashIndex)
	{
		image = imageGlobals.imageHashTable[hashIndex];
		if (!image)
			continue;
		if (Image_IsCodeImage(image))
			keep[keepCount++] = image;
		else
			Image_Free(image);
	}
	memset(imageGlobals.imageHashTable, 0, sizeof(imageGlobals.imageHashTable));
	for (keepIndex = 0; keepIndex < keepCount; ++keepIndex)
	{
#ifdef GFX_TOOLS
		image = keep[keepIndex];
		imageGlobals.imageHashTable[Image_GetAvailableHashLocation(image->name)] = image;
#else
		GfxImage *image = keep[keepIndex];
		int hash = 0;
		int mult = 119;
		char c;
		for (const char *name = image->name; (c = *name) != 0; ++name)
			hash += c * mult++;
		int hashIndex;
		for (hashIndex = hash & 0x7ff; imageGlobals.imageHashTable[hashIndex]; hashIndex = (hashIndex + 1) & 0x7ff)
			;
		imageGlobals.imageHashTable[hashIndex] = image;
#endif
	}
}

void R_ResetImageAllocations()
{
}

void R_FreeImageAllocations()
{
}

void Image_Create2DTexture(GfxImage *image, unsigned short width, unsigned short height, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
	HRESULT hr;

#line 648
	assert( image );
	assert( !image->texture.basemap );
#ifdef GFX_TOOLS
	image->width = width;
	image->height = height;
#else
	image->height = height;
	image->width = width;
#endif
	image->depth = 1;
	image->mapType = 3;
	hr = dx.device->CreateTexture(width, height, mipmapCount, usage, imageFormat, memPool, &image->texture.map, NULL);
	if (hr < 0)
		R_Error(ERR_DROP, "Create2DTexture( %s, %i, %i, %i, %i ) failed: %08x = %s", image->name, image->width, image->height, 0, imageFormat, hr, R_ErrorDescription(hr));
}

void Image_Create3DTexture(GfxImage *image, unsigned short width, unsigned short height, unsigned short depth, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
	HRESULT hr;

#line 669
	assert( image );
	assert( !image->texture.basemap );
	image->width = width;
	image->height = height;
	image->depth = depth;
	image->mapType = 4;
	hr = dx.device->CreateVolumeTexture((unsigned short)width, (unsigned short)height, (unsigned short)depth, mipmapCount, usage, imageFormat, memPool, &image->texture.volmap, NULL);
	if (hr < 0)
		R_Error(ERR_DROP, "Create3DTexture( %s, %i, %i, %i, %i, %i ) failed: %08x = %s", image->name, image->width, image->height, image->depth, 0, imageFormat, hr, R_ErrorDescription(hr));
}

void Image_CreateCubeTexture(GfxImage *image, unsigned short edgeLen, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
	HRESULT hr;

#line 690
	assert( image );
	assert( !image->texture.basemap );
	image->width = edgeLen;
	image->height = edgeLen;
	image->depth = 1;
	image->mapType = 5;
	if (!dx.canMipCubemaps)
		mipmapCount = 1;
	hr = dx.device->CreateCubeTexture((unsigned short)edgeLen, mipmapCount, 0, imageFormat, memPool, &image->texture.cubemap, NULL);
	if (hr < 0)
		R_Error(ERR_DROP, "CreateCubeTexture ( %s, %i, %i, %i ) failed: %08x = %s", image->name, image->width, mipmapCount, imageFormat, hr, R_ErrorDescription(hr));
}

void Image_SetupRenderTarget(GfxImage *image, RenderTargetSize width, RenderTargetSize height, D3DFORMAT imageFormat)
{
#line 713
	assert( image );
	assert( image->semantic == TS_2D );
	Image_Create2DTexture(image, width, height, 1, D3DUSAGE_RENDERTARGET, imageFormat, D3DPOOL_DEFAULT);
	Image_TrackTexture(image, 3, imageFormat, (unsigned short)width, (unsigned short)height, 1);
}

void Image_SetupSystem(GfxImage *image, RenderTargetSize width, RenderTargetSize height, D3DFORMAT imageFormat)
{
#line 731
	assert( image );
	assert( image->semantic == TS_2D );
	Image_Create2DTexture(image, width, height, 1, D3DUSAGE_DYNAMIC, imageFormat, D3DPOOL_SYSTEMMEM);
#ifdef GFX_TOOLS
	Image_TrackTexture(image, 3, imageFormat, width, height, 1);
#else
	Image_TrackTexture(image, 3, imageFormat, (unsigned short)width, (unsigned short)height, 1);
#endif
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
	default:
#line 755
		sanityFail( va( "unhandled case: %d", semantic ) );
#ifndef GFX_TOOLS
		*(unsigned short *)picmip = 0;
		return;
#endif
	case 0:
	case 1:
		*(unsigned short *)picmip = 0;
		return;
	}
	picmip->platform[1] = 2;
	if (picmipUsed < 0)
		picmipUsed = 0;
	else if (picmipUsed > 3)
		picmipUsed = 3;
	picmip->platform[0] = picmipUsed;
}

TOOLS_STATIC void R_RebuildLostImage(GfxImage *image)
{
#line 833
	assert( image );
	assert( image->category != IMG_CATEGORY_UNKNOWN );

#line 837
	assert( image->category >= IMG_CATEGORY_FIRST_UNMANAGED );

	assert( !image->texture.basemap );
	switch (image->category)
	{
	case 5:
		Image_BuildWaterMap(image);
		break;
	case 6:

#line 848
		sanityFail( "non-prog image cannot be a render target" );
		break;
	default:

		sanityFail( va( "unhandled case %i", image->category ) );
		break;
	}
}

GfxImage *Image_FindExisting(const char *name)
{
	unsigned int index = Image_HashBucket(name);
	GfxImage *image = imageGlobals.imageHashTable[index];
	while (image && strcmp(name, image->name))
	{
		index = (index + 1) & 0x7ff;
		image = imageGlobals.imageHashTable[index];
	}
	return Image_IsCodeImage(image) ? 0 : image;
}

GfxImage *Image_Register(const char *imageName, byte semantic, int imageTrack)
{
	GfxImage *image;

	image = Image_FindExisting(imageName);
	if (image)
		return image;
#ifdef GFX_TOOLS
	image = Image_Load(imageName, semantic, imageTrack);
#else
	if (imageName[0] == '$')
		image = Image_LoadBuiltin(imageName, semantic, imageTrack);
	else
	{
		GfxImage *newImage = Image_Alloc(imageName, 3, semantic, imageTrack);
		if (Image_LoadFromFile(newImage))
			image = newImage;
		else
			image = 0;
	}
#endif
	if (!image)
		R_Error(ERR_DROP, "failed to load image '%s'", imageName);
	return image;
}

void R_ReleaseLostImages()
{
	unsigned int hashIndex;
	GfxImage *image;

	for (hashIndex = 0; hashIndex < 2048; ++hashIndex)
	{
		image = imageGlobals.imageHashTable[hashIndex];
		if (!image)
			continue;
#line 922
		assert( image->category != IMG_CATEGORY_UNKNOWN );
		if (image->category >= IMG_CATEGORY_FIRST_UNMANAGED)
			Image_Release(image);
	}
}

void R_ReloadLostImages()
{
	unsigned int hashIndex;
	GfxImage *image;

	for (hashIndex = 0; hashIndex < 2048; ++hashIndex)
	{
		image = imageGlobals.imageHashTable[hashIndex];
		if (image && image->category >= IMG_CATEGORY_FIRST_UNMANAGED && !image->texture.basemap && !Image_IsCodeImage(image))
			R_RebuildLostImage(image);
	}
}
#ifdef GFX_TOOLS
void R_ReloadImages()
{
	unsigned int hashIndex;
	GfxImage *image;

	for (hashIndex = 0; hashIndex < 2048; ++hashIndex)
	{
		image = imageGlobals.imageHashTable[hashIndex];
		if (image && image->category == IMG_CATEGORY_LOAD_FROM_FILE)
			Image_Reload(image);
	}
}
#endif

void Image_RebuildCosinePowerMap(float shift)
{
	byte pixels[32 * 256];

	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		return;
	RB_UnbindImage(rgp.specularityImage);
#line 1004
	R_RELEASE( IDirect3DTexture9, rgp.specularityImage->texture.map );
	Image_Create2DTexture(rgp.specularityImage, 32, 256, 1, 0, D3DFMT_L8, D3DPOOL_MANAGED);
	Image_BuildSpecularityMap(shift, pixels);
	Image_UploadData(rgp.specularityImage, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
}

void Image_UpdatePicmip(GfxImage *image)
{
	Picmip picmip;

#line 1019
	assert( image );
	Image_GetPicmip(image, &picmip);
	if (image->picmip.platform[0] == picmip.platform[0])
		return;
	Image_Release(image);
	image->picmip = picmip;

#line 1027
	assert( image != dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN].image );
	if (!Image_LoadFromFile(image))
		R_Error(ERR_DROP, "failed to load image '%s'", image->name);
}

void Image_Reload(GfxImage *image)
{

	assert( image );
	Image_Release(image);

	assert( image != dx.renderTargets[R_RENDERTARGET_SAVED_SCREEN].image );
	if (!Image_LoadFromFile(image))
		R_Error(ERR_DROP, "failed to load image '%s'", image->name);
}

void Image_Iterate(void (*callback)(GfxImage *, void *), void *data) // original name unknown
{
	for (unsigned int index = 0; index < 2048; ++index)
	{
		GfxImage *image = imageGlobals.imageHashTable[index];
		if (image && (image < g_imageProgs || image >= g_imageProgs + ARRAY_COUNT(g_imageProgs)))
			callback(image, data);
	}
}

IDirect3DSurface9 *Image_GetSurface(GfxImage *image)
{
	IDirect3DSurface9 *surface;

#line 1068
	assert( image );
	assert( image->mapType == D3DRTYPE_TEXTURE );
	assert( image->texture.map );

	R_DX_CALL(image->texture.map->GetSurfaceLevel( 0, &surface ));
	return surface;
}

void R_InitRawImage()
{
#ifndef GFX_TOOLS
	rgp.rawImage = Image_AllocProg(12, 4);
#else
	rgp.rawImage = Image_AllocProg(11, 4);
#endif
#line 1081
	sanity( rgp.rawImage );
	rgp.rawTexdef.samplerState = 0x32;
	rgp.rawTexdef.semantic = TS_2D;
	rgp.rawTexdef.u.image = rgp.rawImage;
}

TOOLS_STATIC void R_InitCodeImages()
{
	rgp.whiteImage = Image_Register("$white", 1, 0);
#line 1093
	sanity( rgp.whiteImage );
	rgp.blackImage = Image_Register("$black", 1, 0);

	sanity( rgp.blackImage );
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		rgp.waterColorImage = Image_Register("$watercolor", 1, 0);

#line 1102
		sanity( rgp.waterColorImage );
	}
	else
	{
		rgp.identityNormalMapImage = Image_Register("$identitynormalmap", 1, 0);

		sanity( rgp.identityNormalMapImage );
		rgp.specularityImage = Image_Register("$specularity", 1, 0);

		sanity( rgp.specularityImage );
		rgp.lightGridWeightsImage[0] = Image_Register("$lightgridweights0", 1, 0);

		sanity( rgp.lightGridWeightsImage[0] );
		rgp.lightGridWeightsImage[1] = Image_Register("$lightgridweights1", 1, 0);
		sanity( rgp.lightGridWeightsImage[1] );
		rgp.lightmapWeightsImage = Image_Register("$lightmapweights", 1, 0);

		sanity( rgp.lightmapWeightsImage );
	}
}

void R_SetPicmip()
{
#ifndef GFX_TOOLS
	unsigned int texMemInMegs;
	unsigned int sysMemInMegs;
	int minPicmip;
	bool changed;

	texMemInMegs = R_AvailableTextureMemory();
	sysMemInMegs = ri.Dvar_GetInt("sys_sysMB");
	if (r_picmip_manual->current.enabled)
	{
		ri.Printf(0, "Picmip is set manually.\n");
#endif
	imageGlobals.picmip = r_picmip->current.integer;
	imageGlobals.picmipBump = r_picmip_bump->current.integer;
	imageGlobals.picmipSpec = r_picmip_spec->current.integer;
}
#ifndef GFX_TOOLS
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
#endif

void R_InitImages()
{
	int i;

	for (i = 0; i < 2; ++i)
	{
#line 1266
		assert( imageGlobals.totalMemory.platform[i] == 0 );
	}
	R_SetPicmip();
	R_InitCodeImages();
#ifndef GFX_TOOLS
	for (int sampler = 0; sampler < 16; ++sampler)
		RB_SetSampler(sampler, dxState.samplerState[sampler], rgp.whiteImage);
#else
	RB_InitImages();
#endif
	R_InitRawImage();
}

static int imagecompare(GfxImage *image1, GfxImage *image2)
{
	if (image1->track > image2->track)
		return 0;
	if (image1->track < image2->track)
		return 1;
	return image1->cardMemory.platform[0] < image2->cardMemory.platform[0];
}

void R_ImageList_f()
{
	ImageList list;
	int imageTrack[10][2];
	int total[2];
	bool listAllImages;
	int index;
	int platform;
	GfxImage *image;
	D3DVOLUME_DESC volumeDesc;
	D3DSURFACE_DESC surfaceDesc;
	D3DFORMAT format;
	float sizeKB;
	int memory;

#ifndef GFX_TOOLS
	if (0) R_SumOfUsedImages(0);
#endif
	listAllImages = false;
	if (ri.Cmd_Argc() == 2 && !I_stricmp(ri.Cmd_Argv(1), "all"))
		listAllImages = true;
	memset(total, 0, sizeof(total));
	memset(imageTrack, 0, sizeof(imageTrack));
	R_GetImageList(&list);
	if (listAllImages)
	{
		for (index = 0; index < (int)ARRAY_COUNT(g_imageProgs); ++index)
		{
			if (list.count >= ARRAY_COUNT(list.image))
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
		image = list.image[index];
		switch (image->mapType)
		{
		case 3:
#line 1364
			assert( image->texture.map );
			image->texture.map->GetLevelDesc(0, &surfaceDesc);
			format = surfaceDesc.Format;
			break;
		case 5:

			assert( image->texture.cubemap );
			image->texture.cubemap->GetLevelDesc(0, &surfaceDesc);
			format = surfaceDesc.Format;
			break;
		case 4:

			assert( image->texture.volmap );
			image->texture.volmap->GetLevelDesc(0, &volumeDesc);
			format = volumeDesc.Format;
			break;
		default:

			sanityFail( va( "unhandled case %i for %s", image->mapType, image->name ) );
			return;
		}
		switch (format)
		{
		case D3DFMT_X8R8G8B8:
			ri.Printf(0, "RGB32 ");
			break;
		case D3DFMT_A8R8G8B8:
			ri.Printf(0, "RGBA32");
			break;
		case D3DFMT_A8L8:
			ri.Printf(0, "AL16  ");
			break;
		case D3DFMT_A8:
			ri.Printf(0, "A8    ");
			break;
		case D3DFMT_L8:
			ri.Printf(0, "L8    ");
			break;
		case D3DFMT_DXT1:
			ri.Printf(0, "DXT1  ");
			break;
		case D3DFMT_DXT3:
			ri.Printf(0, "DXT3  ");
			break;
		case D3DFMT_DXT5:
			ri.Printf(0, "DXT5  ");
			break;
		case D3DFMT_R5G6B5:
			ri.Printf(0, "RGB16 ");
			break;
		case D3DFMT_R32F:
			ri.Printf(0, "R32F  ");
			break;
		default:

#line 1435
			sanityFail( va( "unhandled case: %d", format ) );
			break;
		}
		ri.Printf(0, "  %s", imageTypeName[image->track]);
		for (platform = 0; platform < 2; ++platform)
		{
			sizeKB = image->cardMemory.platform[platform] * (1.0f / 1024.0f);
			ri.Printf(0, sizeKB < 10.0f ? "%7.1f" : "%7.0f", sizeKB);
			memory = image->cardMemory.platform[platform];
			imageTrack[image->track][platform] += memory;
			if (listAllImages || !Image_IsCodeTrack(image->track))
				total[platform] += memory;
		}
		ri.Printf(0, "  %s\n", image->name);
	}
	ri.Printf(0, " ---------\n");
	ri.Printf(0, " %i total images\n", list.count);
	for (platform = 0; platform < 2; ++platform)
		ri.Printf(0, " %5.1f MB %s total image size\n", total[platform] * (1.0f / (1024 * 1024)), g_platform_name[platform]);
	ri.Printf(0, "\n");
	ri.Printf(0, "       ");
	for (platform = 0; platform < 2; ++platform)
		ri.Printf(0, "%s", g_platform_name[platform]);
	ri.Printf(0, "\n");
	for (index = 0; index < 10; ++index)
	{
		ri.Printf(0, "%s:", imageTypeName[index]);
		for (platform = 0; platform < 2; ++platform)
			ri.Printf(0, "  %5.1f", imageTrack[index][platform] * (1.0f / (1024 * 1024)));
		ri.Printf(0, "  MB\n");
	}
	ri.Printf(0, "Related commands: meminfo, imagelist, gfx_world, gfx_model, cg_drawfps, com_statmon, tempmeminfo\n");
}

water_t *R_LoadWaterSetup(const water_t *water)
{
	int waterMapSetupIndex;
#ifndef GFX_TOOLS
	int waterCount = rg.sceneWaterMapSetupsCount;
#endif

#line 1499
	assert( (water->N & (water->N - 1)) == 0 );
	assert( (water->M & (water->M - 1)) == 0 );
	assert( water->M >= MIN_WATER_SIZE );
	assert( water->N >= MIN_WATER_SIZE );
	assert( water->M <= MAX_WATER_SIZE );
	assert( water->N <= MAX_WATER_SIZE );
	assert( water->Lx > 0 );
	assert( water->Lz > 0 );
	assert( water->gravity > 0 );
	assert( water->windvel > 0 );
	assert( water->winddir[0] || water->winddir[1] );
	assert( water->amplitude > 0 );
#ifdef GFX_TOOLS
	for (waterMapSetupIndex = 0; waterMapSetupIndex < rg.sceneWaterMapSetupsCount; ++waterMapSetupIndex)
#else
	for (waterMapSetupIndex = 0; waterMapSetupIndex < waterCount; ++waterMapSetupIndex)
#endif
	{
		if (R_WatersEquivalent(&rg.sceneWaterMapSetups[waterMapSetupIndex], water))
			return &rg.sceneWaterMapSetups[waterMapSetupIndex];
	}
	if (waterMapSetupIndex == 16)
	{
		Com_Printf("^1ERROR: map uses more than %i waterMap textures\n", 16);
		return NULL;
	}
	R_CreateWaterSetup(water, waterMapSetupIndex, &rg.sceneWaterMapSetups[waterMapSetupIndex]);
	++rg.sceneWaterMapSetupsCount;
	return &rg.sceneWaterMapSetups[waterMapSetupIndex];
}

void *Hunk_AllocateTempMemoryInternal(int size)
{
#ifndef GFX_TOOLS
	return ri.Hunk_AllocateTempMemoryInternal(size);
#else
	return ri.Z_MallocInternal(size);
#endif
}

void Hunk_FreeTempMemory(void *buf)
{
#ifndef GFX_TOOLS
	ri.Hunk_FreeTempMemory(buf);
#else
	ri.Z_FreeInternal(buf);
#endif
}

void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize,
	int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize)
{
	const byte *srcPos;
	byte *dstPos;
	int dstWidth, dstHeight, srcRowPitch, dstRowPitch;
	int rowIndex, colIndex, channelIndex;

#line 1566
	assert( src );
	assertInt( srcBufferSize > 0, srcBufferSize );
	assertInt( srcWidth > 0, srcWidth );
	assertInt( srcHeight > 0, srcHeight );
	assertInt( texelPitch > 0, texelPitch );

	assert( dst );
	assertInt( dstBufferSize > 0, dstBufferSize );
	if (srcWidth == 1 && srcHeight == 1)
		return;
	srcPos = src;
	dstPos = dst;
	dstWidth = srcWidth >> 1;
#ifndef GFX_TOOLS
	srcRowPitch = texelPitch * srcWidth;
#endif
	dstHeight = srcHeight >> 1;
#ifdef GFX_TOOLS
	srcRowPitch = texelPitch * srcWidth;
#endif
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

#ifndef GFX_TOOLS
int marker_r_image;
#endif
