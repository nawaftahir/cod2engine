#include "materials.h"

extern "C" {



MatExpandRegion_t g_matExpandRegion;

/* Looks up a material name in the shader cache */
ShaderInfo_t *FindMaterialInCache(const char *materialName)
{
  int i;

  for ( i = 0; i < g_matExpandRegion.materialCount; i++ )
  {
    if ( !strcmp(materialName, g_matExpandRegion.materialCache[i].name) )
      return &g_matExpandRegion.materialCache[i];
  }
  return NULL;
}

int FUN_004182e0(void)
{
  return 0;
}

int FUN_004182f0(int *p)
{
  return *p;
}
#line 20


/* Byte-swaps material file data (header fields only) */
void Material_ByteSwap(char *info)
{
  MatFileHeader_t *mat;

#line 69
  radAssert(info, g_matExpandRegion.assertFlag_info);

  Swap_InitBigEndian();

  mat = (MatFileHeader_t *)info;

  mat->hashIndex    = LittleShort(mat->hashIndex);
  mat->sortedIndex  = LittleShort(mat->sortedIndex);
  mat->locale       = LittleLong(mat->locale);
  mat->toolFlags    = LittleShort(mat->toolFlags);
  *(float *)&mat->maxDeformMove = LittleFloatRead_Util(mat->maxDeformMove);
  mat->autoTexScaleW = LittleShort(mat->autoTexScaleW);
  mat->autoTexScaleH = LittleShort(mat->autoTexScaleH);
  {
    int t = *(int *)&mat->tessSize;
    mat->tessSize = LittleFloatRead_Util(t);
  }
  mat->surfaceFlags = LittleLong(mat->surfaceFlags);
  mat->contentFlags = LittleLong(mat->contentFlags);

  Swap_Init();
}

}

// r_rad_local.h layout (gfx_d3d/r_imagedecode.cpp fills it)
struct GfxRawImage
{
  char name[64];
  int blendMode;
  bool hasAlpha;
  int width;
  int height;
  unsigned char *pixels;
};

void Image_GetRawPixels(const char *imageName, GfxRawImage *image);

extern "C" {

/* 1-bit alpha mask of the material's reference image; NULL when the tool type has none */
static unsigned char *Material_BuildAlphaMask(MatFileHeader_t *mat, int *outWidth, int *outHeight)
{
  GfxRawImage image;
  int flip, threshold, size, i;
  unsigned char *mask;

  switch ( mat->toolFlags & TOOL_TYPE_MASK )
  {
  case 0x30:
    flip = 0;
    threshold = 1;
    break;
  case 0x40:
    flip = 0;
    threshold = 0x80;
    break;
  case 0x50:
    flip = 0xff;
    threshold = 0x80;
    break;
  default:
    return NULL;
  }

#ifdef _WIN64
  Image_GetRawPixels((const char *)mat + (unsigned)mat->refImageOfs, &image);
#else
  Image_GetRawPixels((const char *)mat->refImageOfs, &image);
#endif
  if ( !image.pixels )
    return NULL;

  if ( outWidth )
    *outWidth = image.width;
  if ( outHeight )
    *outHeight = image.height;

  size = (image.width * image.height + 7) >> 3;
  mask = (unsigned char *)operator new(size);
  if ( !mask )
    Error("Couldn't allocate %i bytes for an alpha mask\n", size);
  memset(mask, 0, size);

  for ( i = 0; i < image.width * image.height; i++ )
  {
    if ( (image.pixels[4 * i + 3] ^ flip) >= threshold )
      mask[i >> 3] |= 1 << (i & 7);
  }

  Z_Free(image.pixels);
  return mask;
}

/* Loads a material by name, caching and byte-swapping as needed */
ShaderInfo_t *LoadMaterial(const char *materialName)
{
  ShaderInfo_t *result, *matEntry;
  MatFileHeader_t *matData;
  void *fileData;
  int fileSize;
  float tessSize;
  char filePath[1024];

  result = FindMaterialInCache(materialName);
  if ( result )
    return result;

  matEntry = &g_matExpandRegion.materialCache[g_matExpandRegion.materialCount++];

#line 165
  radAssert(targetPlatform, g_matExpandRegion.assertFlag_platform);
#line 166
  radAssert(targetPlatform->materialDirectory, g_matExpandRegion.assertFlag_matDir0);
#line 167
  radAssert(targetPlatform->materialDirectory[0], g_matExpandRegion.assertFlag_matDir);

  sprintf(filePath, "%s/%s", targetPlatform->materialDirectory, materialName);

  fileSize = FS_ReadFile(filePath, &fileData);
  if ( fileSize < 0 )
  {
    if ( !strcmp(materialName, "$default") )
      Error("Cannot find material '$default'");
    return LoadMaterial("$default");
  }

  if ( !targetPlatform->bigEndian )
    Material_ByteSwap((char *)fileData);

#ifndef _WIN64
  ((MatFileHeader_t *)fileData)->nameOfs += (int)fileData;
  ((MatFileHeader_t *)fileData)->refImageOfs += (int)fileData;
#endif

  strcpy(matEntry->name, materialName);

  matData = (MatFileHeader_t *)fileData;

  matEntry->contentFlags = matData->surfaceFlags;
  matEntry->surfaceFlags = matData->contentFlags;
  matEntry->toolFlagsWord = matData->toolFlags;
  matEntry->unused76 = (matData->gameFlags >> 1) & 1;
  matEntry->unused80 = (unsigned char)matData->toolFlags & 1;

  tessSize = matData->tessSize;
  matEntry->subdivisions = tessSize;
  if ( tessSize == 0.0f )
    matEntry->subdivisions = g_matExpandRegion.defaultTessSize;

  matEntry->reserved92 = 0;
  matEntry->globalTexture = (matData->toolFlags >> 7) & 1;
  matEntry->surfFlags_bit7 = ((unsigned)matEntry->contentFlags >> 7) & 1;

  matEntry->unused100 = (matData->contentFlags & CONTENTS_NONCOLLIDING) || (((unsigned char)matData->toolFlags & TOOL_TYPE_MASK) == TOOL_TYPE_NONCOLLIDE);

  matEntry->autoTexScaleW = matData->autoTexScaleW;
  matEntry->autoTexScaleH = matData->autoTexScaleH;
  matEntry->mask = Material_BuildAlphaMask(matData, &matEntry->autoTexScaleW, &matEntry->autoTexScaleH);

  FS_FreeFile(fileData);
  return matEntry;
}

}
