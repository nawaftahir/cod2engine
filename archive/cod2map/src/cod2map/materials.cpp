/*
materials.c - Material loading and parsing

Reconstructed from cod2map.exe by Rose.
*/

#include "cod2map.h"

extern "C" {

extern "C" float LittleFloatRead_Util(int l);

MatExpandRegion_t g_matExpandRegion;

/* Looks up a material name in the shader cache */
shaderInfo_t *FindMaterialInCache(const char *materialName)
{
  int i;

  for ( i = 0; i < g_matExpandRegion.materialCount; i++ )
  {
    if ( !strcmp(materialName, g_matExpandRegion.materialCache[i].name) )
      return &g_matExpandRegion.materialCache[i];
  }
  return NULL;
}

/* never called; its original name is unknown */
int Materials_Unused0(void)
{
  return 0;
}

int Materials_Unused1(int *p)
{
  return *p;
}

/* Byte-swaps material file data (header fields only) */
void Material_ByteSwap(char *info)
{
  MatFileHeader_t *mat;

#line 69
  Assert( info );

  Swap_InitBigEndian();

  mat = (MatFileHeader_t *)info;

  mat->hashIndex    = LittleShort(mat->hashIndex);
  mat->sortedIndex  = LittleShort(mat->sortedIndex);
  mat->locale       = LittleLong(mat->locale);
  mat->toolFlags    = LittleShort(mat->toolFlags);
  *(float *)&mat->maxDeformMove = (float)LittleFloatRead_Util(mat->maxDeformMove);
  mat->autoTexScaleW = LittleShort(mat->autoTexScaleW);
  mat->autoTexScaleH = LittleShort(mat->autoTexScaleH);
  {
    int t = *(int *)&mat->tessSize;
    mat->tessSize = (float)LittleFloatRead_Util(t);
  }
  mat->surfaceFlags = LittleLong(mat->surfaceFlags);
  mat->contentFlags = LittleLong(mat->contentFlags);

  Swap_Init();
}

/* Loads a material by name, caching and byte-swapping as needed */
shaderInfo_t *LoadMaterial(const char *materialName)
{
  shaderInfo_t *result, *matEntry;
  MatFileHeader_t *matData;
  void *fileData;
  int fileSize;
  float tessSize;
  char filePath[MAX_OS_PATH];

  result = FindMaterialInCache(materialName);
  if ( result )
    return result;

  matEntry = &g_matExpandRegion.materialCache[g_matExpandRegion.materialCount++];

#line 165
  Assert( targetPlatform );
#line 166
  Assert( targetPlatform->materialDirectory );
#line 167
  Assert( targetPlatform->materialDirectory[0] );

  sprintf(filePath, "%s/%s", targetPlatform->materialDirectory, materialName);

  fileSize = FS_ReadFile(filePath, &fileData);
  if ( fileSize < 0 && fileSize != 0 )
  {
    if ( !strcmp(materialName, "$default") )
      Error("Cannot find material '$default'");
    return LoadMaterial("$default");
  }

  if ( !targetPlatform->bigEndian )
    Material_ByteSwap((char *)fileData);

  ((MatFileHeader_t *)fileData)->nameOfs += (int)fileData;
  ((MatFileHeader_t *)fileData)->refImageOfs += (int)fileData;

  strcpy(matEntry->name, materialName);

  matData = (MatFileHeader_t *)fileData;

  matEntry->surfaceFlags = matData->surfaceFlags;
  matEntry->contentFlags = matData->contentFlags;
  matEntry->toolFlagsWord = matData->toolFlags;
  matEntry->unused76 = (matData->gameFlags >> 1) & 1;
  matEntry->unused80 = (unsigned char)matData->toolFlags & 1;

  tessSize = matData->tessSize;
  matEntry->subdivisions = tessSize;
  if ( tessSize == 0.0f )
    matEntry->subdivisions = g_matExpandRegion.defaultTessSize;

  matEntry->reserved92 = 0;
  matEntry->globalTexture = (matData->toolFlags >> 7) & 1;
  matEntry->surfFlags_bit7 = ((unsigned)matEntry->surfaceFlags >> 7) & 1;

  matEntry->unused100 = (matData->contentFlags & CONTENTS_NONCOLLIDING) || (((unsigned char)matData->toolFlags & TOOL_TYPE_MASK) == TOOL_TYPE_NONCOLLIDE);

  matEntry->autoTexScaleW = matData->autoTexScaleW;
  matEntry->autoTexScaleH = matData->autoTexScaleH;
  matEntry->reserved120 = 0;

  FS_FreeFile(matData);
  return matEntry;
}

} // extern "C"
