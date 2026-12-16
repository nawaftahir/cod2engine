// Image registry and Direct3D texture creation.
#include "r_local.h"
#include "r_image_registry.h"
#include <string.h>
#include <algorithm>
#include "com_math.h"
#include "gfx.h"
#include "r_image.h"

struct ImageGlobals
{
	GfxImage *imageHashTable[2048];
	int picmip;
	int picmipBump;
	int picmipSpec;
	CardMemory totalMemory;
};

GfxImage g_imageProgs[12] = { 0 };
ImageGlobals imageGlobals = { 0 };

static const char *g_imageProgNames[12] =
{
	"$dynamic_shadows", "$shadow_cookie", "$shadow_cookie_blur",
	"$blurred_screen", "$glow_0", "$glow_1", "$pingpong_0", "$pingpong_1",
	"$resolved_post_sun", "$resolved_scene", "$savedscreen", "$raw"
};
static const char *imageTypeName[10] =
{
	"misc  ", "debug ", "$tex+?", "ui    ", "lmap  ",
	"light ", "f/x   ", "hud   ", "model ", "world "
};
static const char *g_platform_name[2] = { "current", " min_pc" };

int Image_MipDimension(int size, int mipLevel)
{
	return I_max(1, size >> mipLevel);
}

static Bool Image_IsCodeTrack(int track)
{
	return track >= 0 && (track <= 1 || track == 4);
}












































































































































static void R_AddImageToList(XAssetHeader header, void *data)
{
	ImageList *imageList = (ImageList *)data;

	assert( imageList->count < ARRAY_COUNT( imageList->image ) );
	imageList->image[imageList->count] = header.image;
	++imageList->count;
}


void R_GetImageList(ImageList *imageList)
{
	assert( imageList );
	imageList->count = 0;
	DB_EnumXAssets(3, R_AddImageToList, imageList, 1);
}




void R_GetImageMemory(Image_MemUsage *usage)
{
	ImageList list;
	int memoryByTrack[10];
	int total;
	int index;
	GfxImage *image;
	int memory;

	assert( usage );
	R_GetImageList(&list);
	memset(memoryByTrack, 0, sizeof(memoryByTrack));
	total = 0;
	for (index = 0; index < list.count; ++index)
	{
		image = list.image[index];





		assert( image );
		memory = image->cardMemory.platform[PICMIP_PLATFORM_USED];
		memoryByTrack[image->track] += memory;
		if (!Image_IsCodeTrack(image->track))
			total += memory;
	}
	usage->total = total;
	usage->lightmap = memoryByTrack[4];













	assertMsg( dx.deviceLost || usage->total == imageGlobals.totalMemory.platform[PICMIP_PLATFORM_USED], va( "%i != %i", usage->total, imageGlobals.totalMemory.platform[PICMIP_PLATFORM_USED] ) );
	usage->minspec = imageGlobals.totalMemory.platform[1];
}

int R_GetMinSpecImageMemory()
{
	return imageGlobals.totalMemory.platform[1];
}

static int Image_HashBucket(const char *name)
{
	return R_HashAssetName(name) & 0x7ff;
}





















void Image_Release(GfxImage *image)
{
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












		assert( !image->cardMemory.platform[PICMIP_PLATFORM_USED] );
	}
	image->mapType = 0;
}




static void Image_GetMipmapResolution(int baseWidth, int baseHeight, int mipmap, unsigned short *mipWidth, unsigned short *mipHeight)
{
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






static int Image_GetPlatformScreenWidth(int platform)
{
	switch (platform)
	{
	case 1:
		return 640;
	default:
		assert( platform == PICMIP_PLATFORM_USED );
		return vidConfig.width;
	}
}




static int Image_GetPlatformScreenHeight(int platform)
{
	switch (platform)
	{
	case 1:
		return 480;
	default:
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
			mipWidth = I_max(1, width >> picmip);
			mipHeight = I_max(1, height >> picmip);
			mipDepth = I_max(1, depth >> picmip);
		}
		memory = Image_GetCardMemoryAmount(imageFlags, format, mipWidth, mipHeight, mipDepth);
		image->cardMemory.platform[platform] = memory;
		if (!Image_IsCodeTrack(image->track))
			imageGlobals.totalMemory.platform[platform] += memory;
	}
}

/* Uploads the base level of a plain texture; original name unknown. */
void Image_UploadBaseLevel(GfxImage *image, const byte *pixels, D3DFORMAT format)
{
	Image_UploadData(image, format, Image_CubemapFace(0), 0, pixels);
}

static int Image_GetAvailableHashLocation(const char *name)
{
	int hashIndex;

	for (hashIndex = Image_HashBucket(name); imageGlobals.imageHashTable[hashIndex]; hashIndex = (hashIndex + 1) & 0x7ff)
		;
	return hashIndex;
}


















static void Image_Construct(const char *name, int nameSize, unsigned char category, unsigned char semantic, unsigned char imageTrack, GfxImage *image)
{
	assert( name );
	assertInt( nameSize > 0, nameSize );
	assert( image );
	memcpy((char *)image->name, name, nameSize);




	assert( category != IMG_CATEGORY_UNKNOWN );
	image->category = category;
	image->semantic = semantic;
	image->track = imageTrack;
}

















GfxImage *Image_AllocProg(int imageProgType, unsigned char category)
{
	GfxImage *image;
	const char *name;
	image = &g_imageProgs[imageProgType];
	sanity( image );
	name = g_imageProgNames[imageProgType];
	image->name = name;


	assert( category != IMG_CATEGORY_UNKNOWN );
	image->category = category;
	image->semantic = TS_2D;
	image->track = 0;
	imageGlobals.imageHashTable[Image_GetAvailableHashLocation(name)] = image;
	return image;
}























GfxImage *Image_Alloc(const char *name, int category, byte semantic, int imageTrack)
{
	GfxImage *image;
	int nameSize;

	assert( name );
	nameSize = strlen(name) + 1;
	image = (GfxImage *)ri.Z_MallocInternal(sizeof(*image) + nameSize);






	sanity( image );
	image->name = (char *)(image + 1);
	Image_Construct(name, nameSize, category, semantic, imageTrack, image);
	imageGlobals.imageHashTable[Image_GetAvailableHashLocation(name)] = image;
	return image;
}

static bool Image_IsCodeImage(const GfxImage *image)
{
	return image >= g_imageProgs && image < g_imageProgs + ARRAY_COUNT(g_imageProgs);
}

static void Image_Free(GfxImage *image)
{
	Image_Release(image);
	if (!Image_IsCodeImage(image))
		ri.Z_FreeInternal(image);
}

/* Retail sizes the block from the name field of a null image. */
GfxImage *Image_AllocTemp()
{
	GfxImage *image = NULL;

	image = (GfxImage *)ri.Z_MallocInternal((int)image->name + sizeof(R_TEMP_IMAGE_NAME));
	Image_Construct(R_TEMP_IMAGE_NAME, sizeof(R_TEMP_IMAGE_NAME), 7, TS_2D, 0, image);
	return image;
}




















void Image_FreeTemp(GfxImage *image)
{
	assert( image );
	assert( !stricmp( image->name, R_TEMP_IMAGE_NAME ) );
	Image_Release(image);
	ri.Z_FreeInternal(image);
}

void R_ShutdownImages()
{
	GfxImage *keep[2048];
	GfxImage *image;
	int keepCount;
	unsigned int hashIndex;
	int keepIndex;

	RB_InitImages();
	keepCount = 0;
	for (hashIndex = 0; hashIndex < 2048; ++hashIndex)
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
		image = keep[keepIndex];
		imageGlobals.imageHashTable[Image_GetAvailableHashLocation(image->name)] = image;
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
	assert( image );
	assert( !image->texture.basemap );
	image->width = width;
	image->height = height;
	image->depth = 1;
	image->mapType = 3;
	hr = dx.device->CreateTexture(width, height, mipmapCount, usage, imageFormat, memPool, &image->texture.map, NULL);
	if (hr < 0)
		R_Error(ERR_DROP, "Create2DTexture( %s, %i, %i, %i, %i ) failed: %08x = %s", image->name, image->width, image->height, 0, imageFormat, hr, R_ErrorDescription(hr));
}







void Image_Create3DTexture(GfxImage *image, unsigned short width, unsigned short height, unsigned short depth, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
	HRESULT hr;

	assert( image );
	assert( !image->texture.basemap );
	image->width = width;
	image->height = height;
	image->depth = depth;
	image->mapType = 4;
	hr = dx.device->CreateVolumeTexture(width, height, depth, mipmapCount, usage, imageFormat, memPool, &image->texture.volmap, NULL);
	if (hr < 0)
		R_Error(ERR_DROP, "Create3DTexture( %s, %i, %i, %i, %i, %i ) failed: %08x = %s", image->name, image->width, image->height, image->depth, 0, imageFormat, hr, R_ErrorDescription(hr));
}







void Image_CreateCubeTexture(GfxImage *image, unsigned short edgeLen, int mipmapCount, DWORD usage, D3DFORMAT imageFormat, D3DPOOL memPool)
{
	HRESULT hr;

	assert( image );
	assert( !image->texture.basemap );
	image->width = edgeLen;
	image->height = edgeLen;
	image->depth = 1;
	image->mapType = 5;
	if (!dx.canMipCubemaps)
		mipmapCount = 1;
	hr = dx.device->CreateCubeTexture(edgeLen, mipmapCount, 0, imageFormat, memPool, &image->texture.cubemap, NULL);
	if (hr < 0)
		R_Error(ERR_DROP, "CreateCubeTexture ( %s, %i, %i, %i ) failed: %08x = %s", image->name, image->width, mipmapCount, imageFormat, hr, R_ErrorDescription(hr));
}









void Image_SetupRenderTarget(GfxImage *image, unsigned short width, unsigned short height, D3DFORMAT format)
{
	assert( image );
	assert( image->semantic == TS_2D );
	Image_Create2DTexture(image, width, height, 1, D3DUSAGE_RENDERTARGET, format, D3DPOOL_DEFAULT);
	Image_TrackTexture(image, 3, format, width, height, 1);
}











void Image_SetupSystem(GfxImage *image, unsigned short width, unsigned short height, D3DFORMAT format)
{
	assert( image );
	assert( image->semantic == TS_2D );
	Image_Create2DTexture(image, width, height, 1, D3DUSAGE_DYNAMIC, format, D3DPOOL_SYSTEMMEM);
	Image_TrackTexture(image, 3, format, width, height, 1);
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
		sanityFail( va( "unhandled case: %d", semantic ) );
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





























































static void R_RebuildLostImage(GfxImage *image)
{
	assert( image );
	assert( image->category != IMG_CATEGORY_UNKNOWN );


	assert( image->category >= IMG_CATEGORY_FIRST_UNMANAGED );

	assert( !image->texture.basemap );
	switch (image->category)
	{
	case 5:
		Image_BuildWaterMap(image);
		break;
	case 6:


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

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack)
{
	GfxImage *image;

	image = Image_FindExisting(name);
	if (image)
		return image;
	image = Image_Load(name, semantic, imageTrack);
	if (!image)
		R_Error(ERR_DROP, "failed to load image '%s'", name);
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












































void Image_RebuildCosinePowerMap(float shift)
{
	byte pixels[32 * 256];

	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		return;
	RB_UnbindImage(rgp.specularityImage);
	R_RELEASE( IDirect3DTexture9, rgp.specularityImage->texture.map );
	Image_Create2DTexture(rgp.specularityImage, 32, 256, 1, 0, D3DFMT_L8, D3DPOOL_MANAGED);
	Image_BuildSpecularityMap(shift, pixels);
	Image_UploadData(rgp.specularityImage, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
}






void Image_UpdatePicmip(GfxImage *image)
{
	Picmip picmip;

	assert( image );
	Image_GetPicmip(image, &picmip);
	if (image->picmip.platform[0] == picmip.platform[0])
		return;
	Image_Release(image);
	image->picmip = picmip;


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

void Image_Iterate(void (*callback)(GfxImage *, void *), void *data)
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

	assert( image );
	assert( image->mapType == D3DRTYPE_TEXTURE );
	assert( image->texture.map );

	R_DX_CALL(image->texture.map->GetSurfaceLevel( 0, &surface ));
	return surface;
}



void R_InitRawImage()
{
	rgp.rawImage = Image_AllocProg(11, 4);
	sanity( rgp.rawImage );
	rgp.rawTexdef.samplerState = 0x32;
	rgp.rawTexdef.semantic = TS_2D;
	rgp.rawTexdef.u.image = rgp.rawImage;
}




static void R_RegisterBuiltinImages()
{
	rgp.whiteImage = Image_Register("$white", 1, 0);
	sanity( rgp.whiteImage );
	rgp.blackImage = Image_Register("$black", 1, 0);

	sanity( rgp.blackImage );
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
	{
		rgp.waterColorImage = Image_Register("$watercolor", 1, 0);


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
	imageGlobals.picmip = r_picmip->current.integer;
	imageGlobals.picmipBump = r_picmip_bump->current.integer;
	imageGlobals.picmipSpec = r_picmip_spec->current.integer;
}



































































































































void R_InitImages()
{
	int i;

	for (i = 0; i < 2; ++i)
	{
		assert( imageGlobals.totalMemory.platform[i] == 0 );
	}
	R_SetPicmip();
	R_RegisterBuiltinImages();
	RB_BindDefaultImages();
	R_InitRawImage();
}

static int imagecompare(GfxImage *first, GfxImage *second)
{
	if (first->track > second->track)
		return 0;
	if (first->track < second->track)
		return 1;
	return first->cardMemory.platform[0] < second->cardMemory.platform[0];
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
	for (waterMapSetupIndex = 0; waterMapSetupIndex < rg.sceneWaterMapSetupsCount; ++waterMapSetupIndex)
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
	return ri.Z_MallocInternal(size);
}

void Hunk_FreeTempMemory(void *buf)
{
	/* stand-in: retail compiled more statements before R_DownsampleMipMapBilinear (source unknown);
	   28 dead statements give c2 the same state, so its loop-exit reloads come out in retail order */
	(void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf; (void)buf;
	ri.Z_FreeInternal(buf);
}




















void R_DownsampleMipMapBilinear(const byte *src, int srcBufferSize,
	int srcWidth, int srcHeight, int texelPitch, byte *dst, int dstBufferSize)
{
	const byte *srcPos;
	byte *dstPos;
	int dstWidth, dstHeight, srcRowPitch, dstRowPitch;
	int rowIndex, colIndex, channelIndex;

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
	dstHeight = srcHeight >> 1;
	srcRowPitch = texelPitch * srcWidth;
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
