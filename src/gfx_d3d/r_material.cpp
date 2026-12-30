#include "r_local.h"
#include "universal/com_math.h"
#include <dxerr9.h>
#include <algorithm>
#include "r_material_shader.h"

int R_HashAssetName(const char *name);
int R_HashString(const char *string);
int stricmp(const char *s0, const char *s1);
extern "C" int Com_sprintf(char *dest, int size, const char *fmt, ...);

#include "gfx.h"
#include "r_material_globals.h"
#include "r_material.h"

#ifndef GFX_TOOLS
MaterialGlobals materialGlobals;
#else
MaterialGlobals materialGlobals = { 0 };
#endif

static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable);
void Load_BuildVertexDecl(MaterialVertexDeclaration **mvd);
const float *Material_RegisterLiteral(const float *literal);
const char *Material_RegisterString(const char *string);
MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routingData, int streamCount, Bool *existing);
static bool MaterialTechnique_FindHashLocation(const char *name, int *slot);
MaterialTechnique *Material_FindTechnique(const char *name);
void Material_SetTechnique(const char *name, MaterialTechnique *technique);
static bool MaterialTechniqueSet_FindHashLocation(const char *name, int *slot);
MaterialTechniqueSet *Material_FindTechniqueSet(const char *name);
void Material_SetTechniqueSet(const char *name, MaterialTechniqueSet *techniqueSet);
static bool Material_HashStateMap(const char *name, int *slot);
MaterialStateMap *Material_FindStateMap(const char *name);
void Material_SetStateMap(const char *name, MaterialStateMap *stateMap);
static bool Material_FindShaderSlot(const char *shaderName, int shaderType, int shaderVersion, int *foundHashIndex);
MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion);
void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader);

struct MaterialWaterDef;

bool R_IsMaterialRefractive(MaterialHandle handle);
const char *R_GetMaterialName(MaterialHandle handle);
int R_GetMaterialSubimageCount(MaterialHandle handle);

#include "r_permanent.h"
#include <stddef.h>

Bool Material_IsDefault(const Material *material);
TOOLS_STATIC void Material_ReleaseShaders();
TOOLS_STATIC void Material_ReloadShaders();
void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *exists);
static void Material_Add(Material *material, unsigned short hashIndex);
Material *Material_Duplicate(const Material *mtlCopy, const char *name);
Material *Material_Find(const char *name);
Material *Material_Load(const char *name, int imageTrack);
void Com_Printf(const char *format, ...);
void Image_Reload(GfxImage *image);
void Image_UpdatePicmip(GfxImage *image);
void Image_Release(GfxImage *image);
Bool Image_LoadRaw(GfxImage *image, const char *filename, int imageTrack);
Bool Image_LoadFromFile(GfxImage *image);
void Image_PicmipForSemantic(unsigned char semantic, Picmip *picmip);
void R_SetPicmip();
void RB_BindDefaultImages();

static const BuiltInMaterialTable s_builtInMaterials[] =
{
	{ "$default", &rgp.defaultMaterial },
	{ "stencil_plane", &rgp.stencilPlaneMaterial },
	{ "white", &rgp.whiteMaterial },
	{ "$additive", &rgp.additiveMaterial },
	{ "$glare_blind", &rgp.glareBlindMaterial },
	{ "$point", &rgp.pointMaterial },
	{ "$line", &rgp.lineMaterial },
	{ "clear_alpha_stencil", &rgp.clearAlphaStencilMaterial },
	{ "shadowclear", &rgp.shadowClearMaterial },
	{ "shadowcookieoverlay", &rgp.shadowCookieOverlayMaterial },
	{ "shadowcookieblur", &rgp.shadowCookieBlurMaterial },
	{ "shellshock", &rgp.shellShockMaterial },
	{ "color_channel_mixer", &rgp.colorChannelMixerMaterial },
	{ "frame_color_debug", &rgp.frameColorDebugMaterial },
	{ "frame_alpha_debug", &rgp.frameAlphaDebugMaterial },
	{ "feedbackblend", &rgp.feedbackBlendMaterial },
	{ "feedbackreplace", &rgp.feedbackReplaceMaterial },
	{ "glow_setup", &rgp.glowSetupMaterial },
	{ "glow_apply_bloom", &rgp.glowApplyBloomMaterial },
	{ "glow_apply_sky_bleed", &rgp.glowApplySkyBleedMaterial },
	{ "filter_symmetric_1", &rgp.symmetricFilterMaterial[0] },
	{ "filter_symmetric_2", &rgp.symmetricFilterMaterial[1] },
	{ "filter_symmetric_3", &rgp.symmetricFilterMaterial[2] },
	{ "filter_symmetric_4", &rgp.symmetricFilterMaterial[3] },
	{ "filter_symmetric_5", &rgp.symmetricFilterMaterial[4] },
	{ "filter_symmetric_6", &rgp.symmetricFilterMaterial[5] },
	{ "filter_symmetric_7", &rgp.symmetricFilterMaterial[6] },
	{ "filter_symmetric_8", &rgp.symmetricFilterMaterial[7] }
};

static const BuiltInMaterialTable s_fillTestMaterials[] =
{
	{ "filltest_normal", &rgp.normalFillMaterial },
	{ "filltest_alphablend", &rgp.alphaBlendFillMaterial },
	{ "filltest_alphatest_pass", &rgp.alphaTestPassFillMaterial },
	{ "filltest_alphatest_fail", &rgp.alphaTestFailFillMaterial },
	{ "filltest_additive", &rgp.additiveFillMaterial },
	{ "filltest_depthonly", &rgp.depthOnlyFillMaterial },
	{ "filltest_stencil_oneside_keep", &rgp.stencilOneSideKeepFillMaterial },
	{ "filltest_stencil_oneside_reject", &rgp.stencilOneSideRejectFillMaterial },
	{ "filltest_stencil_twoside_keep", &rgp.stencilTwoSideKeepFillMaterial },
	{ "filltest_stencil_twoside_reject", &rgp.stencilTwoSideRejectFillMaterial },
	{ "filltest_phong_bump", &rgp.phongBumpFillMaterial },
	{ "filltest_phong_bumpspec", &rgp.phongBumpSpecFillMaterial }
};

static const stream_source_info_t s_streamSourceInfo[][7] =
{
	{
		{ 0, 0, D3DDECLTYPE_FLOAT4 },
		{ 0, 16, D3DDECLTYPE_FLOAT3 },
		{ 0, 28, D3DDECLTYPE_D3DCOLOR },
		{ 0, 32, D3DDECLTYPE_FLOAT2 },
		{ 255, 0, 0 },
		{ 0, 40, D3DDECLTYPE_FLOAT3 },
		{ 0, 52, D3DDECLTYPE_FLOAT3 },
	},
	{
		{ 0, 0, D3DDECLTYPE_FLOAT3 },
		{ 0, 12, D3DDECLTYPE_FLOAT3 },
		{ 0, 24, D3DDECLTYPE_D3DCOLOR },
		{ 0, 28, D3DDECLTYPE_FLOAT2 },
		{ 0, 36, D3DDECLTYPE_FLOAT2 },
		{ 0, 44, D3DDECLTYPE_FLOAT3 },
		{ 0, 56, D3DDECLTYPE_FLOAT3 },
	},
	{
		{ 0, 0, D3DDECLTYPE_FLOAT3 },
		{ 255, 0, 0 },
		{ 255, 0, 0 },
		{ 0, 12, D3DDECLTYPE_FLOAT2 },
		{ 255, 0, 0 },
		{ 255, 0, 0 },
		{ 255, 0, 0 },
	},
#ifndef GFX_TOOLS
	{
		{ 0, 0, D3DDECLTYPE_FLOAT3 },
		{ 0, 12, D3DDECLTYPE_FLOAT3 },
		{ 0, 24, D3DDECLTYPE_D3DCOLOR },
		{ 0, 28, D3DDECLTYPE_FLOAT2 },
		{ 0, 36, D3DDECLTYPE_SHORT2 },
		{ 0, 40, D3DDECLTYPE_FLOAT3 },
		{ 0, 52, D3DDECLTYPE_FLOAT3 },
	},
#endif
};

static const stream_dest_info_t s_streamDestInfo[12] =
{
	{ D3DDECLUSAGE_POSITION, 0 },
	{ D3DDECLUSAGE_NORMAL, 0 },
	{ D3DDECLUSAGE_COLOR, 0 },
	{ D3DDECLUSAGE_COLOR, 1 },
	{ D3DDECLUSAGE_TEXCOORD, 0 },
	{ D3DDECLUSAGE_TEXCOORD, 1 },
	{ D3DDECLUSAGE_TEXCOORD, 2 },
	{ D3DDECLUSAGE_TEXCOORD, 3 },
	{ D3DDECLUSAGE_TEXCOORD, 4 },
	{ D3DDECLUSAGE_TEXCOORD, 5 },
	{ D3DDECLUSAGE_TEXCOORD, 6 },
	{ D3DDECLUSAGE_TEXCOORD, 7 },
};

#ifndef GFX_TOOLS
extern const byte g_useTechnique[34] =
{
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,0,0,1,0,1,1,1
};
#endif

extern "C" void Com_Error(errorParm_t code, const char *format, ...);
void Material_PreLoadAllShaderText();

extern const dvar_t *r_testFillEnable;

void RB_ReleaseVertexDecl();
void RB_SetFVF(DWORD fvf);
TOOLS_STATIC void Material_ReleaseVertexDecls();
void Material_Shutdown();
Material *Material_Register(const char *name, int imageTrack);
TOOLS_STATIC Material *Material_RegisterRawImage(const char *name, int imageTrack);
Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack);
Material *R_RegisterRawImage(const char *name, int baseImageFlags, int imageTrack);
void Material_ReloadTextures(Material *material);
void R_Cmd_ReloadMaterialTextures();
void Material_UpdatePicmipAll();
static void Material_LoadBuiltIn(const BuiltInMaterialTable *mtlTable, int mtlTableCount);
static void Material_RegisterRawMaterial();
void Material_Init();
static bool Material_Compare(const Material *mtl0, const Material *mtl1);
void Material_Sort();
int Material_LoadFile(const char *filename, int *file);

#ifndef GFX_TOOLS
// original name unknown
void Material_NoOp16290()
{
}
#else
// original name unknown
MaterialHandle Material_ToHandle(Material *material)
{
	return material;
}

void *Material_Alloc(int size)
{
	return ri.Z_MallocInternal(size);
}
#endif

// original name unknown

void Material_Free(void *ptr)
{
#ifdef GFX_TOOLS
	ri.Z_FreeInternal(ptr);
#endif
}
#ifndef GFX_TOOLS
void *Material_Alloc(int size)
{
    return ri.Hunk_AllocInternal(size);
}
void Material_CreateShaderPtr(const MaterialShader *mtlShader, MaterialShaderPtr *shader) // original name unknown
#else
void Material_CreateShaderPtr(MaterialShaderPtr *shader, const MaterialShader *mtlShader)
#endif
{
#line 238
	assert( dx.device );

	if (!mtlShader->shaderType)
		R_DX_CALL( dx.device->CreateVertexShader( mtlShader->program, &shader->vs ) );
	else
		R_DX_CALL( dx.device->CreatePixelShader( mtlShader->program, &shader->ps ) );
}


const float *Material_RegisterLiteral(const float *literal)
{
	int index;
	for (index = 0; index < materialGlobals.literalCount; ++index)
	{
		const float *entry = materialGlobals.literals[index];
#ifndef GFX_TOOLS
        if (Vec4Compare(literal, entry))
#else
		if (literal[0] == entry[0] && literal[1] == entry[1] && literal[2] == entry[2] && literal[3] == entry[3])
#endif
			return materialGlobals.literals[index];
	}
	if (index == 16)
		R_Error(ERR_DROP, "more than %i shader literals used", 16);
	float *entry = materialGlobals.literals[index];
	entry[0] = literal[0];
	entry[1] = literal[1];
	entry[2] = literal[2];
	entry[3] = literal[3];
	return materialGlobals.literals[index];
}

TOOLS_STATIC void Material_FreeAllLiterals()
{
	materialGlobals.literalCount = 0;
}

const char *Material_RegisterString(const char *string)
{
	int hash = R_HashString(string) & 63;
	while (materialGlobals.stringIdentTable[hash])
	{
		if (!strcmp(materialGlobals.stringIdentTable[hash], string))
			return materialGlobals.stringIdentTable[hash];
		hash = (hash + 1) & 63;
	}
	++materialGlobals.stringIdentCount;
	if (materialGlobals.stringIdentCount == 64)
		R_Error(ERR_DROP, "More than %i string identifiers used by shaders", 63);
	int size = strlen(string) + 1;
#ifndef GFX_TOOLS
    char *copy = (char *)ri.Hunk_AllocInternal(size);
#else
	char *copy = (char *)ri.Z_MallocInternal(size);
#endif
	memcpy(copy, string, size);
	materialGlobals.stringIdentTable[hash] = copy;
	return copy;
}

TOOLS_STATIC void Material_FreeAllStrings()
{
	unsigned int index;
#ifndef GFX_TOOLS
    for (index = 0; index < 64; ++index)
#else
	for (index = 0; index < ARRAY_COUNT(materialGlobals.stringIdentTable); ++index)
#endif
	{
		if (materialGlobals.stringIdentTable[index])
#ifndef GFX_TOOLS
            materialGlobals.stringIdentTable[index] = 0;
#else
		{
			Material_Free((void *)materialGlobals.stringIdentTable[index]);
			materialGlobals.stringIdentTable[index] = NULL;
#endif
		}
	}
#ifdef GFX_TOOLS
}
#endif

TOOLS_STATIC int Material_HashName(const char *name)
{
	return R_HashAssetName(name) & (ARRAY_COUNT(rg.materialHashTable) - 1);
}


TOOLS_STATIC int Material_HashVertexDecl(const MaterialStreamRouting *routingData, int streamCount)
{
	int hash;
	int i;
	int dataSize;

	dataSize = streamCount * 2;
	hash = 0;
	for (i = 0; i < dataSize; ++i)
		hash += ((const byte *)routingData)[i] * (i + 0x77);
	return hash & 0x1f;
}
#ifdef GFX_TOOLS
static void AssertValidVertexDeclOffsets(const stream_source_info_t *streamTable)
{
	int lastIndex[2];
	int thisIndex;
	int stream;
	lastIndex[0] = -1;
	lastIndex[1] = -1;
	for (thisIndex = 0; thisIndex < 7; ++thisIndex)
	{
		stream = streamTable[thisIndex].Stream;
		if (stream != 255)
		{
#line 425
			assertInt( stream >= 0 && stream < ARRAY_COUNT( lastIndex ), stream );
			if (lastIndex[stream] >= 0)
				assert( streamTable[lastIndex[stream]].Offset <= streamTable[thisIndex].Offset );
			lastIndex[stream] = thisIndex;
		}
	}
}
#endif

static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable)
{
#ifndef GFX_TOOLS
    D3DVERTEXELEMENT9 declEnd;
#else
	IDirect3DVertexDeclaration9 *decl = NULL;
	D3DVERTEXELEMENT9 declEnd = D3DDECL_END();
#endif
	D3DVERTEXELEMENT9 elemTable[256];
#ifndef GFX_TOOLS
    IDirect3DVertexDeclaration9 *decl;
#endif
	const stream_source_info_t *sourceInfo;
	const stream_dest_info_t *destInfo;
	int elemIndex;
	int elemIndexInsert;
#ifndef GFX_TOOLS
    decl = 0;
    declEnd.Stream = 255;
    declEnd.Offset = 0;
    declEnd.Type = D3DDECLTYPE_UNUSED;
    declEnd.Method = 0;
    declEnd.Usage = 0;
    declEnd.UsageIndex = 0;
#endif

	elemIndex = 0;
#ifdef GFX_TOOLS
	AssertValidVertexDeclOffsets(sourceTable);
#endif
	while (streamCount)
	{
		sourceInfo = &sourceTable[routingData->source];
		if (sourceInfo->Stream == 255)
#ifndef GFX_TOOLS
            return 0;
#else
			return NULL;
#endif
		destInfo = &s_streamDestInfo[routingData->dest];
		for (elemIndexInsert = elemIndex; elemIndexInsert > 0 && elemTable[elemIndexInsert - 1].Stream > sourceInfo->Stream; --elemIndexInsert)
			elemTable[elemIndexInsert] = elemTable[elemIndexInsert - 1];
		elemTable[elemIndexInsert].Stream = sourceInfo->Stream;
		elemTable[elemIndexInsert].Offset = sourceInfo->Offset;
		elemTable[elemIndexInsert].Type = sourceInfo->Type;
		elemTable[elemIndexInsert].Method = 0;
		elemTable[elemIndexInsert].Usage = destInfo->Usage;
		elemTable[elemIndexInsert].UsageIndex = destInfo->UsageIndex;
		++elemIndex;
		++routingData;
		--streamCount;
	}
	elemTable[elemIndex] = declEnd;
#ifndef GFX_TOOLS
    do
    {
        RB_LogPrint("dx.device->CreateVertexDeclaration( elemTable, &decl )\n");
        dx.device->CreateVertexDeclaration(elemTable, &decl);
    } while (alwaysfails);
#else
#line 470
	R_DX_CALL( dx.device->CreateVertexDeclaration( elemTable, &decl ) );
#endif

#line 472
	assert( decl );
	return decl;
}


void Load_BuildVertexDecl(MaterialVertexDeclaration **mvd)
{
	int declType;

	for (declType = 0; declType < (int)ARRAY_COUNT(s_streamSourceInfo); ++declType)
		(*mvd)->decl[declType] = Material_BuildVertexDecl((*mvd)->data, (*mvd)->streamCount, s_streamSourceInfo[declType]);
}

MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routingData, int streamCount, Bool *existing)
{
	int hash;
#ifndef GFX_TOOLS
    int i;
#endif
	int dataSize;
	MaterialVertexDeclaration *vertexDecl;
	MaterialStreamRouting *copy;
#ifndef GFX_TOOLS
    dataSize = streamCount * 2;
#endif

	hash = Material_HashVertexDecl(routingData, streamCount);
	vertexDecl = &materialGlobals.vertexDecls[hash];
	while (vertexDecl->data)
	{
#ifndef GFX_TOOLS
        if (vertexDecl->streamCount == streamCount && !memcmp(vertexDecl->data, routingData, dataSize))
#else
		if (vertexDecl->streamCount == streamCount && !memcmp(vertexDecl->data, routingData, streamCount * 2))
#endif
		{
			*existing = 1;
			return vertexDecl;
		}
		hash = (hash + 1) & 0x1f;
		vertexDecl = &materialGlobals.vertexDecls[hash];
	}
	if (materialGlobals.vertexDeclCount == 31)
		R_Error(ERR_DROP, "More than %i vertex declarations in use", 31);
	++materialGlobals.vertexDeclCount;
#ifndef GFX_TOOLS
    copy = (MaterialStreamRouting *)ri.Hunk_AllocInternal(dataSize);
#else
	dataSize = streamCount * 2;
	copy = (MaterialStreamRouting *)Material_Alloc(dataSize);
#endif
	memcpy(copy, routingData, dataSize);
	memset(vertexDecl, 0, sizeof(*vertexDecl));
	vertexDecl->data = copy;
	vertexDecl->streamCount = streamCount;
	*existing = 0;
	return vertexDecl;
}


static bool Material_Compare(const Material *mtl0, const Material *mtl1)
{
#ifndef GFX_TOOLS
    int diff = (int)mtl0->info.sortKey - (int)mtl1->info.sortKey;
#else
	int diff;

#line 529
	assert( mtl0 );
	assert( mtl1 );
	diff = mtl0->info.sortKey - mtl1->info.sortKey;
#endif
	if (diff)
		return diff < 0;
	diff = (const MaterialTechniqueSet *)mtl0->techniqueSet - (const MaterialTechniqueSet *)mtl1->techniqueSet;
	if (diff)
		return diff < 0;
	return false;
}

static bool MaterialTechnique_FindHashLocation(const char *name, int *slot)
{
	int hash;

#ifndef GFX_TOOLS
    for (hash = Material_HashName(name); materialGlobals.techniqueTable[hash]; hash = (hash + 1) & 0x3ff)
#else
	for (hash = R_HashAssetName(name) & 0x3ff; materialGlobals.techniqueTable[hash]; hash = (hash + 1) & 0x3ff)
#endif
	{
		if (!stricmp(materialGlobals.techniqueTable[hash]->name, name))
		{
			*slot = hash;
			return true;
		}
	}
	*slot = hash;
	return false;
}

MaterialTechnique *Material_FindTechnique(const char *name)
{
	int slot;

#line 569
	assert( name );
	if (!MaterialTechnique_FindHashLocation(name, &slot))
		return 0;
	return materialGlobals.techniqueTable[slot];
}

void Material_SetTechnique(const char *name, MaterialTechnique *technique)
{
	int slot;

	if (materialGlobals.techniqueCount == 1023)
		R_Error(ERR_DROP, "More than %i techniques in use", 1023);
	MaterialTechnique_FindHashLocation(name, &slot);
	++materialGlobals.techniqueCount;
	materialGlobals.techniqueTable[slot] = technique;
}

TOOLS_STATIC void Material_FreeTechnique(MaterialTechnique *technique)
{
#ifdef GFX_TOOLS
	Material_Free(technique);
#endif
}

TOOLS_STATIC void Material_FreeAllTechniques()
{
	unsigned int index;

#ifndef GFX_TOOLS
    for (index = 0; index < 1024; ++index)
#else
	for (index = 0; index < ARRAY_COUNT(materialGlobals.techniqueTable); ++index)
#endif
	{
		if (materialGlobals.techniqueTable[index])
#ifndef GFX_TOOLS
            materialGlobals.techniqueTable[index] = 0;
#else
		{
			Material_FreeTechnique(materialGlobals.techniqueTable[index]);
			materialGlobals.techniqueTable[index] = NULL;
#endif
		}
	}
#ifdef GFX_TOOLS
}
#endif


static bool MaterialTechniqueSet_FindHashLocation(const char *name, int *slot)
{
	int hash;

#line 616
	assert( name );
#ifndef GFX_TOOLS
    for (hash = Material_HashName(name); materialGlobals.techSetTable[hash]; hash = (hash + 1) & 0x3ff)
#else
	for (hash = R_HashAssetName(name) & 0x3ff; materialGlobals.techSetTable[hash]; hash = (hash + 1) & 0x3ff)
#endif
	{
		if (!stricmp(materialGlobals.techSetTable[hash]->name, name))
		{
			*slot = hash;
			return true;
		}
	}
	*slot = hash;
	return false;
}

MaterialTechniqueSet *Material_FindTechniqueSet(const char *name)
{
	int slot;

#line 636
	assert( name );
	if (!MaterialTechniqueSet_FindHashLocation(name, &slot))
		return 0;
	return materialGlobals.techSetTable[slot];
}

void Material_SetTechniqueSet(const char *name, MaterialTechniqueSet *techniqueSet)
{
	int slot;


	assert( name );
	MaterialTechniqueSet_FindHashLocation(name, &slot);
	assert( techniqueSet->name );
	materialGlobals.techSetTable[slot] = techniqueSet;
}

TOOLS_STATIC void Material_FreeTechniqueSet(MaterialTechniqueSet *techniqueSet)
{
#ifdef GFX_TOOLS
	Material_Free(techniqueSet);
#endif
}

TOOLS_STATIC void Material_FreeAllTechniqueSets()
{
	unsigned int index;
#ifndef GFX_TOOLS
    for (index = 0; index < 1024; ++index)
#else
	for (index = 0; index < ARRAY_COUNT(materialGlobals.techSetTable); ++index)
#endif
	{
		if (materialGlobals.techSetTable[index])
#ifndef GFX_TOOLS
            materialGlobals.techSetTable[index] = 0;
#else
		{
			Material_FreeTechniqueSet(materialGlobals.techSetTable[index]);
			materialGlobals.techSetTable[index] = NULL;
#endif
		}
	}
#ifdef GFX_TOOLS
}
#endif


static bool Material_HashStateMap(const char *name, int *slot)
{
	int hash;

	for (hash = R_HashAssetName(name) & 0x1f; materialGlobals.stateMapTable[hash]; hash = (hash + 1) & 0x1f)
	{
		if (!strcmp(materialGlobals.stateMapTable[hash]->name, name))
		{
			*slot = hash;
			return true;
		}
	}
	*slot = hash;
	return false;
}

MaterialStateMap *Material_FindStateMap(const char *name)
{
	int slot;

	if (!Material_HashStateMap(name, &slot))
		return 0;
	return materialGlobals.stateMapTable[slot];
}

void Material_SetStateMap(const char *name, MaterialStateMap *stateMap)
{
	int slot;
	Material_HashStateMap(name, &slot);
	materialGlobals.stateMapTable[slot] = stateMap;
}

TOOLS_STATIC void Material_FreeStateMap(MaterialStateMap *stateMap)
{
#ifdef GFX_TOOLS
	int index;
	for (index = 0; index < ARRAY_COUNT(stateMap->ruleSet); ++index)
		Material_Free((void *)stateMap->ruleSet[index]);
	Material_Free(stateMap);
#endif
}

TOOLS_STATIC void Material_FreeAllStateMaps()
{
	unsigned int index;
#ifndef GFX_TOOLS
    for (index = 0; index < 32; ++index)
#else
	for (index = 0; index < ARRAY_COUNT(materialGlobals.stateMapTable); ++index)
#endif
	{
		if (materialGlobals.stateMapTable[index])
#ifndef GFX_TOOLS
            materialGlobals.stateMapTable[index] = 0;
#else
		{
			Material_FreeStateMap(materialGlobals.stateMapTable[index]);
			materialGlobals.stateMapTable[index] = NULL;
#endif
		}
	}
#ifdef GFX_TOOLS
}
#endif
// original name unknown

TOOLS_STATIC int Material_HashShaderName(const char *name, int shaderType, int shaderVersion)
{
	return R_HashAssetName(name) + shaderType * 97 + shaderVersion;
}

static bool Material_FindShaderSlot(const char *shaderName, int shaderType, int shaderVersion, int *foundHashIndex) // original name unknown
{
	int hash;
#line 754
	assert( shaderName );
	assert( foundHashIndex );
	for (hash = Material_HashShaderName(shaderName, shaderType, shaderVersion) & 0xff; materialGlobals.shaderTable[hash]; hash = (hash + 1) & 0xff)
	{
		if (materialGlobals.shaderTable[hash]->shaderType == shaderType
			&& materialGlobals.shaderTable[hash]->shaderVersion == shaderVersion
			&& !strcmp(materialGlobals.shaderTable[hash]->name, shaderName))
		{
			*foundHashIndex = hash;
			return true;
		}
	}
	*foundHashIndex = hash;
	return false;
}

MaterialShader *Material_FindShader(const char *shaderName, int shaderType, int shaderVersion)
{
	int slot;

	if (!Material_FindShaderSlot(shaderName, shaderType, shaderVersion, &slot))
		return 0;
	return materialGlobals.shaderTable[slot];
}

void Material_SetShader(const char *shaderName, int shaderType, int shaderVersion, MaterialShader *mtlShader)
{
	int slot;

	++materialGlobals.shaderCount;
	if (materialGlobals.shaderCount == 256)
		R_Error(ERR_DROP, "More than %i unique pixel and vertex shaders", 255);
	Material_FindShaderSlot(shaderName, shaderType, shaderVersion, &slot);
	materialGlobals.shaderTable[slot] = mtlShader;
}
// original name unknown

TOOLS_STATIC void Material_ReleaseShader(MaterialShader *mtlShader)
{
#line 804
	assert( mtlShader );
	if (!mtlShader->shaderType)
		mtlShader->u.vs->Release();
	else
		mtlShader->u.ps->Release();
}
// original name unknown

TOOLS_STATIC void Material_ReloadShader(MaterialShader *mtlShader)
{
	HRESULT hr;


	assert( mtlShader );
	if (!mtlShader->shaderType)
		hr = dx.device->CreateVertexShader(mtlShader->program, &mtlShader->u.vs);
	else
		hr = dx.device->CreatePixelShader(mtlShader->program, &mtlShader->u.ps);
	if (hr < 0)
#ifndef GFX_TOOLS
        ri.Error(ERR_FATAL, "Couldn't reload shader '%s' when recovering from a lost device: %s (0x%08x)\n", mtlShader->name, DXGetErrorDescription9(hr), hr);
#else
		ri.Error(ERR_FATAL, "Couldn't reload shader '%s' when recovering from a lost device: %s (0x%08x)\n", mtlShader->name, R_ErrorDescription(hr), hr);
#endif
}
// original name unknown

TOOLS_STATIC void Material_ReleaseShaders()
{
	unsigned int shaderIndex;
	MaterialShader *shader;

	for (shaderIndex = 0; shaderIndex < 256; ++shaderIndex)
	{
		shader = materialGlobals.shaderTable[shaderIndex];
		if (shader)
			Material_ReleaseShader(shader);
	}
}
// original name unknown

TOOLS_STATIC void Material_ReloadShaders()
{
	unsigned int shaderIndex;
	MaterialShader *shader;

	for (shaderIndex = 0; shaderIndex < 256; ++shaderIndex)
	{
		shader = materialGlobals.shaderTable[shaderIndex];
		if (shader)
			Material_ReloadShader(shader);
	}
}
#ifdef GFX_TOOLS

void Material_Sort()
{
	std::sort(rgp.sortedMaterials, rgp.sortedMaterials + rgp.materialCount, Material_Compare);
	for (int index = 0; index < rgp.materialCount; ++index)
		rgp.sortedMaterials[index]->info.sortedIndex = (unsigned short)index;
}
#endif


TOOLS_STATIC void Material_FreeAllShaders()
{
#ifdef GFX_TOOLS
	unsigned int shaderIndex;
#endif

	Material_ReleaseShaders();
#ifndef GFX_TOOLS
    memset(materialGlobals.shaderTable, 0, sizeof(materialGlobals.shaderTable));
#else
	for (shaderIndex = 0; shaderIndex < ARRAY_COUNT(materialGlobals.shaderTable); ++shaderIndex)
	{
		Material_Free(materialGlobals.shaderTable[shaderIndex]);
		materialGlobals.shaderTable[shaderIndex] = NULL;
#endif
	}
#ifdef GFX_TOOLS
}
#endif
void R_SyncRenderThread();

#ifndef GFX_TOOLS
void Material_Sort()
{
    R_SyncRenderThread();
    std::sort(rgp.sortedMaterials, rgp.sortedMaterials + rgp.materialCount, Material_Compare);
    for (int index = 0; index < rgp.materialCount; ++index)
        rgp.sortedMaterials[index]->info.sortedIndex = (unsigned short)index;
}
static void Material_Add(Material *material, unsigned short hashIndex)
#else
static void Material_Add(Material *material, unsigned short hashIndex)
#endif
{
#ifndef GFX_TOOLS
    Material **slot = &rg.materialHashTable[hashIndex];
#endif
#line 901
	assert( material );
	rgp.materialLoaded = 1;


	sanity( rg.materialHashTable[hashIndex] == NULL );
	material->info.hashIndex = hashIndex;
	material->info.sortedIndex = (unsigned short)rgp.materialCount;
	rgp.sortedMaterials[rgp.materialCount] = material;
#ifndef GFX_TOOLS
    *slot = material;
    if (++rgp.materialCount == 1024)
        R_Error(ERR_FATAL, "Too many unique materials (%i or more)\n", 1024);
#else
	rg.materialHashTable[hashIndex] = material;
	if (++rgp.materialCount == ARRAY_COUNT(rgp.sortedMaterials))
		R_Error(ERR_FATAL, "Too many unique materials (%i or more)\n", ARRAY_COUNT(rgp.sortedMaterials));
#endif
}

Material *Material_Duplicate(const Material *mtlCopy, const char *name)
{
	unsigned short hashIndex;
	bool exists;
	Material *material;
	const char *oldName;
	int nameLen;
#line 924
	assert( mtlCopy );
	assert( name );
	Material_GetHashIndex(name, &hashIndex, &exists);
	if (exists)
	{
		material = rg.materialHashTable[hashIndex];
		oldName = material->info.name;
		memcpy(material, mtlCopy, sizeof(Material));
		material->info.name = oldName;
		rgp.materialLoaded = 1;
		return material;
	}
	nameLen = strlen(name) + 1;
#ifndef GFX_TOOLS
    material = (Material *)ri.Hunk_AllocInternal(nameLen + sizeof(Material));
#else
	material = (Material *)Material_Alloc(nameLen + sizeof(Material));
#endif
	memcpy(material, mtlCopy, sizeof(Material));
	material->info.name = (const char *)(material + 1);
	memcpy(material + 1, name, nameLen);
	Material_Add(material, hashIndex);
	return material;
}

TOOLS_STATIC Material *Material_MakeDefault(const char *name)
{
#line 962
	assert( name );
	if (!rgp.defaultMaterial)
	{
#line 966
		assert( !strcmp( name, MATERIAL_DEFAULT_NAME ) );
		R_Error(ERR_FATAL, "couldn't load material '$default'");
	}
	Com_Printf("^3WARNING: Could not find material '%s'\n", name);
	return Material_Duplicate(rgp.defaultMaterial, name);
}

Bool Material_IsDefault(const Material *material)
{


#line 979
	assert( material );
	assert( rgp.defaultMaterial );
	if (material->textures != rgp.defaultMaterial->textures)
#ifndef GFX_TOOLS
        return 0;
    if (material->constants != rgp.defaultMaterial->constants)
        return 0;
    if (material->techniqueSet != rgp.defaultMaterial->techniqueSet)
        return 0;
    return 1;
#else
		return false;
	else if (material->constants != rgp.defaultMaterial->constants)
		return false;
	else
		return material->techniqueSet == rgp.defaultMaterial->techniqueSet;
#endif
}

void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *exists)
{
#line 996
	assert( name );
	assert( hashIndex );
	assert( exists );
	*hashIndex = Material_HashName(name);
	while (rg.materialHashTable[*hashIndex])
	{
		if (!strcmp(rg.materialHashTable[*hashIndex]->info.name, name))
		{
			*exists = true;
			return;
		}
		*hashIndex = (*hashIndex + 1) & (ARRAY_COUNT(rg.materialHashTable) - 1);
	}
	*exists = false;
}

Material *Material_Register(const char *name, int imageTrack)
{
	unsigned short hashIndex;
	bool exists;
#ifdef GFX_TOOLS
	Material *material;
#endif

#line 1021
	assert( name );
	assert( name[0] );
	Material_GetHashIndex(name, &hashIndex, &exists);
	if (exists)
		return rg.materialHashTable[hashIndex];
#ifndef GFX_TOOLS
    Material *material = Material_Load(name, imageTrack);
#else
	material = Material_Load(name, imageTrack);
#endif
	if (!material)
		return Material_MakeDefault(name);
	Material_Add(material, hashIndex);
	return material;
}
// original name unknown

static void Material_RegisterRawMaterial()
{
	rgp.rawMaterial = Material_Register("$raw", 0);
	if (!Material_IsDefault(rgp.rawMaterial) && rgp.rawMaterial->textureCount != 1)
	{
		ri.Printf(3, "material '$raw' doesn't use just one image");
		rgp.rawMaterial = rgp.defaultMaterial;
	}
}

TOOLS_STATIC Material *Material_RegisterRawImage(const char *name, int imageTrack)
{
#line 1075
	assert( rgp.rawMaterial );
	if (Material_IsDefault(rgp.rawMaterial))
		return rgp.rawMaterial;
	Image_Release(rgp.rawImage);
	if (!Image_LoadRaw(rgp.rawImage, name, imageTrack))
		return rgp.defaultMaterial;
	return rgp.rawMaterial;
}

Material *Material_Find(const char *name)
{
	unsigned short hashIndex;
	bool exists;
#ifdef GFX_TOOLS
	Material *material;
#endif

	Material_GetHashIndex(name, &hashIndex, &exists);
	if (!exists)
#ifndef GFX_TOOLS
        return 0;
    return rg.materialHashTable[hashIndex];
#else
		return NULL;
	material = rg.materialHashTable[hashIndex];
#endif
#line 1108
	sanity( material );
#ifdef GFX_TOOLS
	return material;
#endif
}

Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack)
{
#line 1119
	assert( name );
	assert( rgp.defaultMaterial );
#ifndef GFX_TOOLS
    if (!*name)
#else
	if (!name[0])
#endif
		return rgp.defaultMaterial;
	return Material_Register(name, imageTrack);
}

Material *R_RegisterRawImage(const char *name, int baseImageFlags, int imageTrack)
{

#line 1134
	assert( name );
	assert( rgp.defaultMaterial );
#ifndef GFX_TOOLS
    if (!*name)
#else
	if (!name[0])
#endif
		return rgp.defaultMaterial;
	return Material_RegisterRawImage(name, imageTrack);
}
// original name unknown

void Material_ForEachRegistered(void (*callback)(Material *, int), int arg)
{
#ifndef GFX_TOOLS
    for (unsigned int hashIndex = 0; hashIndex < 1024; ++hashIndex)
#else
	unsigned int hashIndex;

	for (hashIndex = 0; hashIndex < ARRAY_COUNT(rg.materialHashTable); ++hashIndex)
#endif
	{
#ifndef GFX_TOOLS
        Material *material = rg.materialHashTable[hashIndex];
        if (material)
            callback(material, arg);
#else
		if (rg.materialHashTable[hashIndex])
			callback(rg.materialHashTable[hashIndex], arg);
#endif
	}
}

const char *R_GetMaterialName(MaterialHandle handle)
{
#line 1259
	assert( handle );
#ifndef GFX_TOOLS
    return handle->info.name;
#else
	return Material_FromHandle(handle)->info.name;
#endif
}

#ifndef GFX_TOOLS
int R_GetMaterialSubimageCount(MaterialHandle mtl)
#else
int R_GetMaterialSubimageCount(MaterialHandle handle)
#endif
{
#ifdef GFX_TOOLS
	const Material *mtl;
#line 1268
	assert( handle );
	mtl = Material_FromHandle(handle);
#endif
	return mtl->info.textureAtlasColumnCount * mtl->info.textureAtlasRowCount;
}

#ifndef GFX_TOOLS
bool R_IsMaterialRefractive(MaterialHandle mtl)
#else
bool R_IsMaterialRefractive(MaterialHandle handle)
#endif
{
#ifdef GFX_TOOLS
	const Material *mtl;
#endif
	const MaterialTechnique *technique;
#line 1279
	assert( handle );
#ifdef GFX_TOOLS
	mtl = Material_FromHandle(handle);
#endif

#line 1282
	assert( mtl );
	assert( mtl->techniqueSet );
#ifndef GFX_TOOLS
    if (r_rendererInUse->current.integer != 2)
#else
	if (r_rendererInUse->current.integer != GFX_RENDERER_DX7)
#endif
	{
		technique = mtl->techniqueSet->techniques[21];
		if (technique && (technique->flags & 1))
			return true;
	}
	return false;
}
#ifdef GFX_TOOLS
void Material_GetInfo(MaterialHandle handle, MaterialInfo *matInfo)
{
#line 1303
	assert( handle );
	assert( matInfo );
	*matInfo = Material_FromHandle(handle)->info;
}
#endif

static void Material_LoadBuiltIn(const BuiltInMaterialTable *mtlTable, int mtlTableCount)
{
#ifndef GFX_TOOLS
    for (int builtInMtlIndex = 0; builtInMtlIndex < mtlTableCount; ++builtInMtlIndex)
#else
	int builtInMtlIndex;
	for (builtInMtlIndex = 0; builtInMtlIndex < mtlTableCount; ++builtInMtlIndex)
#endif
	{
		assert( !*mtlTable[builtInMtlIndex].material );
		*mtlTable[builtInMtlIndex].material = Material_Register(mtlTable[builtInMtlIndex].name, 0);
		if (!*mtlTable[builtInMtlIndex].material)
			Com_Error(ERR_FATAL, "Could not find material '%s'", mtlTable[builtInMtlIndex].name);
	}
}
// original name unknown


TOOLS_STATIC void Material_InitRawMaterial()
{
	Material_RegisterRawMaterial();
	assert( rgp.rawMaterial );
	if (!Material_IsDefault(rgp.rawMaterial))
	{
		rgp.rawTexdef.name = rgp.rawMaterial->textures[0].name;
		rgp.rawMaterial->textures = &rgp.rawTexdef;
	}
}

void Material_Init()
{
	memset(&materialGlobals, 0, sizeof(materialGlobals));
	Material_PreLoadAllShaderText();
#ifndef GFX_TOOLS
    Material_LoadBuiltIn(s_builtInMaterials, sizeof(s_builtInMaterials) / sizeof(s_builtInMaterials[0]));
#else
	Material_LoadBuiltIn(s_builtInMaterials, ARRAY_COUNT(s_builtInMaterials));
#endif
	if (r_testFillEnable->current.enabled)
#ifndef GFX_TOOLS
        Material_LoadBuiltIn(s_fillTestMaterials, sizeof(s_fillTestMaterials) / sizeof(s_fillTestMaterials[0]));
#else
		Material_LoadBuiltIn(s_fillTestMaterials, ARRAY_COUNT(s_fillTestMaterials));
#endif
	Material_InitRawMaterial();
#ifdef GFX_TOOLS
	Material_Register("statmon_warning_tris", 1);
#endif
}

void Material_FinishLoading()
{
}
// original name unknown

TOOLS_STATIC void Material_ReleaseVertexDecls()
{
#ifdef GFX_TOOLS
	MaterialVertexDeclaration *mvd;
#endif
	int declIndex;
	int declType;

#ifndef GFX_TOOLS
    MaterialVertexDeclaration *vertexDecl;
    IDirect3DVertexDeclaration9 **mvd;

    RB_SetFVF(0);
    vertexDecl = materialGlobals.vertexDecls;
    for (declIndex = 32; declIndex; --declIndex)
#else
	RB_ReleaseVertexDecl();
	for (declIndex = 0; declIndex < ARRAY_COUNT(materialGlobals.vertexDecls); ++declIndex)
#endif
	{
#ifndef GFX_TOOLS
        mvd = vertexDecl->decl;
        for (declType = 4; declType; --declType)
#else
		mvd = &materialGlobals.vertexDecls[declIndex];
		for (declType = 0; declType < ARRAY_COUNT(mvd->decl); ++declType)
#endif
		{
#ifndef GFX_TOOLS
            if (*mvd)
            {
                do
                {
                    (*mvd)->Release();
                    *mvd = 0;
                } while (alwaysfails);
#else
			if (mvd->decl[declType])
#line 1386
				R_RELEASE( IDirect3DVertexDeclaration9, mvd->decl[declType] );
#endif
		}
#ifndef GFX_TOOLS
            ++mvd;
        }
        ++vertexDecl;
#endif
	}
}

TOOLS_STATIC void Material_ReloadVertexDecls()
{
#ifndef GFX_TOOLS
    int declIndex;
    int vertDeclType;
#endif
	MaterialVertexDeclaration *mvd;
#ifdef GFX_TOOLS
	int declIndex;
#endif

	mvd = materialGlobals.vertexDecls;
#ifndef GFX_TOOLS
    for (declIndex = 0; declIndex < 32; ++declIndex)
#else
	for (declIndex = 0; declIndex < ARRAY_COUNT(materialGlobals.vertexDecls); ++declIndex)
#endif
	{
		if (mvd->data)
#ifndef GFX_TOOLS
        {
            for (vertDeclType = 0; vertDeclType < 4; ++vertDeclType)
                mvd->decl[vertDeclType] = Material_BuildVertexDecl(mvd->data, mvd->streamCount, s_streamSourceInfo[vertDeclType]);
        }
#else
			Load_BuildVertexDecl(&mvd);
#endif
		++mvd;
	}
}

TOOLS_STATIC void Material_FreeAllVertexDecls()
{
	Material_ReleaseVertexDecls();
	memset(materialGlobals.vertexDecls, 0, sizeof(materialGlobals.vertexDecls));
	materialGlobals.vertexDeclCount = 0;
}

TOOLS_STATIC void Material_FreeAll()
{
#ifndef GFX_TOOLS
    Material_ReleaseVertexDecls();
    memset(materialGlobals.vertexDecls, 0, sizeof(materialGlobals.vertexDecls));
    materialGlobals.vertexDeclCount = 0;
#else
	Material_FreeAllVertexDecls();
#endif
	Material_FreeAllShaders();
	Material_FreeAllLiterals();
	Material_FreeAllStrings();
	Material_FreeAllStateMaps();
	Material_FreeAllTechniques();
	Material_FreeAllTechniqueSets();
}

void Material_Shutdown()
{
#ifdef GFX_TOOLS
	unsigned int index;
#endif

	Material_FreeAll();
#ifdef GFX_TOOLS
	for (index = 0; index < ARRAY_COUNT(rg.materialHashTable); ++index)
	{
		if (rg.materialHashTable[index])
			Material_Free(rg.materialHashTable[index]);
	}
	for (index = 0; index < ARRAY_COUNT(materialGlobals.techniqueTable); ++index)
	{
		if (materialGlobals.techniqueTable[index])
			Material_Free(materialGlobals.techniqueTable[index]);
	}
#endif
	memset(&materialGlobals, 0, sizeof(materialGlobals));
#ifndef GFX_TOOLS
    memset(rg.materialHashTable, 0, 1024 * sizeof(Material *));
#else
	memset(rg.materialHashTable, 0, sizeof(rg.materialHashTable));
#endif
	rgp.materialCount = 0;
}



void Material_ReleaseAll()
{
	Material_ReleaseVertexDecls();
	Material_ReleaseShaders();
}

void Material_ReloadAll()
{
	Material_ReloadVertexDecls();
	Material_ReloadShaders();
}

void Material_ReloadTextures(Material *material)
{
#ifndef GFX_TOOLS
    unsigned int count = material->textureCount;
    GfxImage *previous = 0;
#else
	unsigned int count;
	GfxImage *previous;

#line 1494
	assert( material );
	count = material->textureCount;
	previous = NULL;
#endif
	for (;;)
	{
#ifndef GFX_TOOLS
        GfxImage *best = 0;
#else
		GfxImage *best = NULL;
#endif
		for (unsigned int index = 0; index != count; ++index)
		{
			MaterialTextureDef *texture = &material->textures[index];
			if (texture->semantic == 5)
				continue;
			GfxImage *image = texture->u.image;
			if ((unsigned int)image > (unsigned int)best &&
				(!previous || (unsigned int)image < (unsigned int)previous))
				best = image;
		}
		previous = best;
		if (!best)
			return;
		Image_Reload(best);
	}
}

TOOLS_STATIC void Material_UpdatePicmipForTexdef(MaterialTextureDef *texdef)
{

	assert( texdef );
	if (texdef->semantic != 5 && texdef->u.image)
		Image_UpdatePicmip(texdef->u.image);
}

void Material_UpdatePicmipAll()
{
#ifdef GFX_TOOLS
	Material *material;
	unsigned int hashIndex;
	int texIndex;
#endif

	R_SetPicmip();
#ifndef GFX_TOOLS
    for (unsigned int hashIndex = 0; hashIndex < 1024; ++hashIndex)
#else
	for (hashIndex = 0; hashIndex < ARRAY_COUNT(rg.materialHashTable); ++hashIndex)
#endif
	{
#ifndef GFX_TOOLS
        Material *material = rg.materialHashTable[hashIndex];
        if (!material)
            continue;
        for (int texIndex = 0; texIndex < material->textureCount; ++texIndex)
        {
            MaterialTextureDef *texture = &material->textures[texIndex];
            if (texture->semantic == 5 || !texture->u.image)
                continue;
            Image_UpdatePicmip(texture->u.image);
#else
		material = rg.materialHashTable[hashIndex];
		if (material)
		{
			for (texIndex = 0; texIndex < material->textureCount; ++texIndex)
				Material_UpdatePicmipForTexdef(&material->textures[texIndex]);
#endif
		}
	}
}

void R_Cmd_ReloadMaterialTextures()
{
	if (ri.Cmd_Argc() != 2)
	{
		ri.Printf(0, "Usage: reloadmaterialtextures <materialname>\n");
		return;
	}
	const char *name = ri.Cmd_Argv(1);
#line 1568
	assert( name );
	Material *material = Material_Find(name);
	if (!material)
	{
		ri.Printf(0, va("ReloadMaterialTextures: Material '%s' is not currently loaded.\n", name));
		return;
	}
	RB_BindDefaultImages();
	Material_ReloadTextures(material);
}

int Material_LoadFile(const char *filename, int *file)
{
	char fullFilename[64];
	Com_sprintf(fullFilename, sizeof(fullFilename), "materials/%s", filename);
	return ri.FS_FOpenFileRead(fullFilename, file, 1);
}

int marker_r_material;
