#include "r_local.h"
#include "com_math.h"
#include <dxerr9.h>
#include <algorithm>
#include "r_material_shader.h"
int R_HashAssetName(const char *name);
int R_HashString(const char *string);
int stricmp(const char *s0, const char *s1);
int Com_sprintf(char *dest, unsigned int size, const char *format, ...);
#include "gfx.h"
#include "r_material_globals.h"
#include "r_material.h"

MaterialGlobals materialGlobals = { 0 };
static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable);
void Material_BuildVertexDecls(MaterialVertexDeclaration **mvd);
const float *Material_RegisterLiteral(const float *literal);
const char *Material_RegisterString(const char *string);
MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routingData, int streamCount, Bool *existing);
static bool MaterialTechnique_FindHashLocation(const char *name, int *slot);
MaterialTechnique *Material_FindTechnique(const char *name);
void Material_SetTechnique(const char *name, MaterialTechnique *technique);
static bool MaterialTechniqueSet_FindHashLocation(const char *name, int *slot);
MaterialTechniqueSet *Material_FindTechniqueSet(const char *name);
void Material_SetTechniqueSet(const char *name, MaterialTechniqueSet *techniqueSet);
static bool Material_FindStateMapSlot(const char *name, int *slot);
MaterialStateMap *Material_FindStateMap(const char *name);
void Material_SetStateMap(const char *name, MaterialStateMap *stateMap);
static bool Material_FindShaderSlot(const char *shaderName, int shaderType, int shaderVersion, int *foundHashIndex);
MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion);
void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader);
struct MaterialWaterDef;
const float *Material_RegisterLiteral(const float *literal);
const char *Material_RegisterString(const char *string);
static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable);
void Material_BuildVertexDecls(MaterialVertexDeclaration **mvd);
MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routingData, int streamCount, Bool *existing);
static bool MaterialTechnique_FindHashLocation(const char *name, int *slot);
MaterialTechnique *Material_FindTechnique(const char *name);
void Material_SetTechnique(const char *name, MaterialTechnique *technique);
static bool MaterialTechniqueSet_FindHashLocation(const char *name, int *slot);
MaterialTechniqueSet *Material_FindTechniqueSet(const char *name);
void Material_SetTechniqueSet(const char *name, MaterialTechniqueSet *techniqueSet);
static bool Material_FindStateMapSlot(const char *name, int *slot);
MaterialStateMap *Material_FindStateMap(const char *name);
void Material_SetStateMap(const char *name, MaterialStateMap *stateMap);
static bool Material_FindShaderSlot(const char *shaderName, int shaderType, int shaderVersion, int *foundHashIndex);
MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion);
void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader);
bool R_IsMaterialRefractive(MaterialHandle handle);
const char *R_GetMaterialName(MaterialHandle handle);
int R_GetMaterialSubimageCount(MaterialHandle handle);
#include "r_permanent.h"
#include <stddef.h>
Bool Material_IsDefault(const Material *material);
static void Material_ReleaseShaders();
static void Material_ReloadShaders();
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
void RB_BindWhiteImages();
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
static const stream_source_info_t s_streamSourceInfo[3][7] =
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
void Com_Error(errorParm_t code, const char *format, ...);
void Material_PreLoadAllShaderText();
extern const dvar_t *r_testFillEnable;
void RB_ClearFVF();
static void Material_ReleaseVertexDecls();
void Material_Shutdown();
static void Material_ReleaseShaders();
static void Material_ReloadShaders();
Material *Material_Duplicate(const Material *mtlCopy, const char *name);
Bool Material_IsDefault(const Material *material);
void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *exists);
static void Material_Add(Material *material, unsigned short hashIndex);
Material *Material_Find(const char *name);
Material *Material_Register(const char *name, int imageTrack);
static Material *Material_RegisterRawImage(const char *name, int imageTrack);
Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack);
Material *R_RegisterRawImage(const char *name, int baseImageFlags, int imageTrack);
void Material_ReloadTextures(Material *material);
void R_Cmd_ReloadMaterialTextures();
void Material_UpdatePicmipAll();
static void Material_LoadBuiltIn(const BuiltInMaterialTable *mtlTable, int mtlTableCount);
static void Material_RegisterRawMaterial();
void Material_Init();
static void Material_ReleaseVertexDecls();
void Material_Shutdown();
static bool Material_Compare(const Material *mtl0, const Material *mtl1);
void Material_Sort();
int Material_LoadFile(const char *filename, int *file);
// Name unconfirmed.
MaterialHandle Material_ToHandle(Material *material)
{
	return material;
}

void *Material_Alloc(int size)
{
	return ri.Z_MallocInternal(size);
}
/* Name unconfirmed; Retail 100162c0/198, uncalled in retail. The log strings
   name its parameters (mtlShader, shader->vs, shader->ps). */
void Material_Free(void *ptr)
{
	ri.Z_FreeInternal(ptr);
}





























void Material_CreateShaderPtr(MaterialShaderPtr *shader, const MaterialShader *mtlShader)
{
	assert( dx.device );

	if (!mtlShader->shaderType)
		R_DX_CALL( dx.device->CreateVertexShader( mtlShader->program, &shader->vs ) );
	else
		R_DX_CALL( dx.device->CreatePixelShader( mtlShader->program, &shader->ps ) );
}



// Retail 10016390: this routine copies a literal without incrementing the count.
const float *Material_RegisterLiteral(const float *literal)
{
	int index;
	for (index = 0; index < materialGlobals.literalCount; ++index)
	{
		const float *entry = materialGlobals.literals[index];
		if (literal[0] == entry[0] && literal[1] == entry[1] && literal[2] == entry[2] && literal[3] == entry[3])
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

static void Material_FreeAllLiterals()
{
	materialGlobals.literalCount = 0;
}

// Name unconfirmed; Retail 10016430/11: only Material_Shutdown calls it (inlined in retail).
// Retail 10016440: folded hash, case-sensitive identity and a 63-string limit.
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
	char *copy = (char *)ri.Z_MallocInternal(size);
	memcpy(copy, string, size);
	materialGlobals.stringIdentTable[hash] = copy;
	return copy;
}

static void Material_FreeAllStrings()
{
	unsigned int index;
	for (index = 0; index < ARRAY_COUNT(materialGlobals.stringIdentTable); ++index)
	{
		if (materialGlobals.stringIdentTable[index])
		{
			Material_Free((void *)materialGlobals.stringIdentTable[index]);
			materialGlobals.stringIdentTable[index] = NULL;
		}
	}
}
static int Material_HashName(const char *name)
{
	return R_HashAssetName(name) & 0xfff;
}

// Names unconfirmed: the four table clears also exist inlined in Material_Shutdown.
// Name unconfirmed; Retail 10016560/39, used by the technique, technique-set and material hash lookups (inlined in retail).
// CoD4 name; Retail 10016590/35, used by Material_AllocVertexDecl (inlined in retail).
static int Material_HashVertexDecl(const MaterialStreamRouting *routingData, int streamCount)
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
			assertInt( stream >= 0 && stream < ARRAY_COUNT( lastIndex ), stream );
			if (lastIndex[stream] >= 0)
				assert( streamTable[lastIndex[stream]].Offset <= streamTable[thisIndex].Offset );
			lastIndex[stream] = thisIndex;
		}
	}
}







static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable)
{
	IDirect3DVertexDeclaration9 *decl = NULL;
	D3DVERTEXELEMENT9 declEnd = D3DDECL_END();
	D3DVERTEXELEMENT9 elemTable[256];
	const stream_source_info_t *sourceInfo;
	const stream_dest_info_t *destInfo;
	int elemIndex;
	int elemIndexInsert;

	elemIndex = 0;
	AssertValidVertexDeclOffsets(sourceTable);
	while (streamCount)
	{
		sourceInfo = &sourceTable[routingData->source];
		if (sourceInfo->Stream == 255)
			return NULL;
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
	R_DX_CALL( dx.device->CreateVertexDeclaration( elemTable, &decl ) );

	assert( decl );
	return decl;
}



// Retail 10016740: reload the declaration pointer after each device call.
void Material_BuildVertexDecls(MaterialVertexDeclaration **mvd)
{
	int declType;

	for (declType = 0; declType < 3; ++declType)
		(*mvd)->decl[declType] = Material_BuildVertexDecl((*mvd)->data, (*mvd)->streamCount, s_streamSourceInfo[declType]);
}



MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routingData, int streamCount, Bool *existing)
{
	int hash;
	int dataSize;
	MaterialVertexDeclaration *vertexDecl;
	MaterialStreamRouting *copy;

	hash = Material_HashVertexDecl(routingData, streamCount);
	vertexDecl = &materialGlobals.vertexDecls[hash];
	while (vertexDecl->data)
	{
		if (vertexDecl->streamCount == streamCount && !memcmp(vertexDecl->data, routingData, streamCount * 2))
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
	dataSize = streamCount * 2;
	copy = (MaterialStreamRouting *)Material_Alloc(dataSize);
	memcpy(copy, routingData, dataSize);
	memset(vertexDecl, 0, sizeof(*vertexDecl));
	vertexDecl->data = copy;
	vertexDecl->streamCount = streamCount;
	*existing = 0;
	return vertexDecl;
}




// Retail 10016890: technique-set subtraction is in140-byte elements.
static bool Material_Compare(const Material *mtl0, const Material *mtl1)
{
	int diff;

	assert( mtl0 );
	assert( mtl1 );
	diff = mtl0->info.sortKey - mtl1->info.sortKey;
	if (diff)
		return diff < 0;
	diff = (const MaterialTechniqueSet *)mtl0->techniqueSet - (const MaterialTechniqueSet *)mtl1->techniqueSet;
	if (diff)
		return diff < 0;
	return false;
}



// Slot helpers: retail passes the name in EDI and the slot out-pointer in EBX (LTCG).
static bool MaterialTechnique_FindHashLocation(const char *name, int *slot)
{
	int hash;

	for (hash = R_HashAssetName(name) & 0x3ff; materialGlobals.techniqueTable[hash]; hash = (hash + 1) & 0x3ff)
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

static void Material_FreeTechnique(MaterialTechnique *technique)
{
	Material_Free(technique);
}

static void Material_FreeAllTechniques()
{
	unsigned int index;

	for (index = 0; index < ARRAY_COUNT(materialGlobals.techniqueTable); ++index)
	{
		if (materialGlobals.techniqueTable[index])
		{
			Material_FreeTechnique(materialGlobals.techniqueTable[index]);
			materialGlobals.techniqueTable[index] = NULL;
		}
	}
}





// Name unconfirmed; Retail 100169b0/1: an empty function; retail has an uncalled copy.
static bool MaterialTechniqueSet_FindHashLocation(const char *name, int *slot)
{
	int hash;

	assert( name );
	for (hash = R_HashAssetName(name) & 0x3ff; materialGlobals.techSetTable[hash]; hash = (hash + 1) & 0x3ff)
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

static void Material_FreeTechniqueSet(MaterialTechniqueSet *techniqueSet)
{
	Material_Free(techniqueSet);
}

static void Material_FreeAllTechniqueSets()
{
	unsigned int index;
	for (index = 0; index < ARRAY_COUNT(materialGlobals.techSetTable); ++index)
	{
		if (materialGlobals.techSetTable[index])
		{
			Material_FreeTechniqueSet(materialGlobals.techSetTable[index]);
			materialGlobals.techSetTable[index] = NULL;
		}
	}
}

// Name unconfirmed; Retail 10016a80/1: an empty function; retail has an uncalled copy.
static bool Material_FindStateMapSlot(const char *name, int *slot)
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

	if (!Material_FindStateMapSlot(name, &slot))
		return 0;
	return materialGlobals.stateMapTable[slot];
}


void Material_SetStateMap(const char *name, MaterialStateMap *stateMap)
{
	int slot;
	Material_FindStateMapSlot(name, &slot);
	materialGlobals.stateMapTable[slot] = stateMap;
}

static void Material_FreeStateMap(MaterialStateMap *stateMap)
{
	int index;
	for (index = 0; index < ARRAY_COUNT(stateMap->ruleSet); ++index)
		Material_Free((void *)stateMap->ruleSet[index]);
	Material_Free(stateMap);
}
static void Material_FreeAllStateMaps()
{
	unsigned int index;
	for (index = 0; index < ARRAY_COUNT(materialGlobals.stateMapTable); ++index)
	{
		if (materialGlobals.stateMapTable[index])
		{
			Material_FreeStateMap(materialGlobals.stateMapTable[index]);
			materialGlobals.stateMapTable[index] = NULL;
		}
	}
}

// Name unconfirmed; Retail 10016ba0/1: an empty function; retail has an uncalled copy.
// Name unconfirmed; Retail 10016bd0/49, used by the shader table lookups (inlined in retail).
static int Material_HashShaderName(const char *name, int shaderType, int shaderVersion)
{
	return R_HashAssetName(name) + shaderType * 97 + shaderVersion;
}


















static bool Material_FindShaderSlot(const char *shaderName, int shaderType, int shaderVersion, int *foundHashIndex)
{
	int hash;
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



MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion)
{
	int slot;

	if (!Material_FindShaderSlot(name, shaderType, shaderVersion, &slot))
		return 0;
	return materialGlobals.shaderTable[slot];
}



void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader)
{
	int slot;

	++materialGlobals.shaderCount;
	if (materialGlobals.shaderCount == 256)
		R_Error(ERR_DROP, "More than %i unique pixel and vertex shaders", 255);
	Material_FindShaderSlot(name, shaderType, shaderVersion, &slot);
	materialGlobals.shaderTable[slot] = shader;
}








// Name unconfirmed; Retail 10016d40/23, loop body of Material_ReleaseShaders (inlined in retail).
static void Material_ReleaseShader(MaterialShader *mtlShader)
{
	assert( mtlShader );
	if (!mtlShader->shaderType)
		mtlShader->u.vs->Release();
	else
		mtlShader->u.ps->Release();
}


// Name unconfirmed; Retail 10016d60/69, loop body of Material_ReloadShaders (inlined in retail).
static void Material_ReloadShader(MaterialShader *mtlShader)
{
	HRESULT hr;

	assert( mtlShader );
	if (!mtlShader->shaderType)
		hr = dx.device->CreateVertexShader(mtlShader->program, &mtlShader->u.vs);
	else
		hr = dx.device->CreatePixelShader(mtlShader->program, &mtlShader->u.ps);
	if (hr < 0)
		ri.Error(ERR_FATAL, "Couldn't reload shader '%s' when recovering from a lost device: %s (0x%08x)\n", mtlShader->name, R_ErrorDescription(hr), hr);
}


// Name unconfirmed (Mac 1.3 inlines this into Material_ReleaseAll).
static void Material_ReleaseShaders()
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



// Name unconfirmed (Mac 1.3 inlines this into Material_ReloadAll).
static void Material_ReloadShaders()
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



// Name unconfirmed; Retail 10016e50/23, used by Material_Shutdown (inlined in retail).
// Retail 10016e70: sort the existing table, then publish every sorted index.
void Material_Sort()
{
	std::sort(rgp.sortedMaterials, rgp.sortedMaterials + rgp.materialCount, Material_Compare);
	for (int index = 0; index < rgp.materialCount; ++index)
		rgp.sortedMaterials[index]->info.sortedIndex = (unsigned short)index;
}



// Keep the accepted outlined body; CoD4 name (EAX material, CX slot).
static void Material_FreeAllShaders()
{
	unsigned int shaderIndex;

	Material_ReleaseShaders();
	for (shaderIndex = 0; shaderIndex < ARRAY_COUNT(materialGlobals.shaderTable); ++shaderIndex)
	{
		Material_Free(materialGlobals.shaderTable[shaderIndex]);
		materialGlobals.shaderTable[shaderIndex] = NULL;
	}
}

















static void Material_Add(Material *material, unsigned short hashIndex)
{
	assert( material );
	rgp.materialLoaded = 1;


	sanity( rg.materialHashTable[hashIndex] == NULL );
	material->info.hashIndex = hashIndex;
	material->info.sortedIndex = (unsigned short)rgp.materialCount;
	rgp.sortedMaterials[rgp.materialCount] = material;
	rg.materialHashTable[hashIndex] = material;
	if (++rgp.materialCount == ARRAY_COUNT(rgp.sortedMaterials))
		R_Error(ERR_FATAL, "Too many unique materials (%i or more)\n", ARRAY_COUNT(rgp.sortedMaterials));
}




Material *Material_Duplicate(const Material *mtlCopy, const char *name)
{
	unsigned short hashIndex;
	bool exists;
	Material *material;
	const char *oldName;
	int nameLen;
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
	material = (Material *)Material_Alloc(nameLen + sizeof(Material));
	memcpy(material, mtlCopy, sizeof(Material));
	material->info.name = (const char *)(material + 1);
	memcpy(material + 1, name, nameLen);
	Material_Add(material, hashIndex);
	return material;
}















// CoD4 name; Retail 10016fe0/51, failure path of Material_Register (inlined in retail).
static Material *Material_MakeDefault(const char *name)
{
	assert( name );
	if (!rgp.defaultMaterial)
	{

		assert( !strcmp( name, MATERIAL_DEFAULT_NAME ) );
		R_Error(ERR_FATAL, "couldn't load material '$default'");
	}
	Com_Printf("^3WARNING: Could not find material '%s'\n", name);
	return Material_Duplicate(rgp.defaultMaterial, name);
}





Bool Material_IsDefault(const Material *material)
{
	assert( material );
	assert( rgp.defaultMaterial );
	if (material->textures != rgp.defaultMaterial->textures)
		return false;
	else if (material->constants != rgp.defaultMaterial->constants)
		return false;
	else
		return material->techniqueSet == rgp.defaultMaterial->techniqueSet;
}





// Retail passes the name in EBX (LTCG).
void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *exists)
{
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
		*hashIndex = (*hashIndex + 1) & 0xfff;
	}
	*exists = false;
}




// Retail 10017100/144: failed loads duplicate the default under the requested name.
Material *Material_Register(const char *name, int imageTrack)
{
	unsigned short hashIndex;
	bool exists;
	Material *material;
	assert( name );
	assert( name[0] );
	Material_GetHashIndex(name, &hashIndex, &exists);
	if (exists)
		return rg.materialHashTable[hashIndex];
	material = Material_Load(name, imageTrack);
	if (!material)
		return Material_MakeDefault(name);
	Material_Add(material, hashIndex);
	return material;
}



// Retail 10017190/88; helper name unconfirmed.
static void Material_RegisterRawMaterial()
{
	rgp.rawMaterial = Material_Register("$raw", 0);
	if (!Material_IsDefault(rgp.rawMaterial) && rgp.rawMaterial->textureCount != 1)
	{
		ri.Printf(3, "material '$raw' doesn't use just one image");
		rgp.rawMaterial = rgp.defaultMaterial;
	}
}



























// Retail 100171f0/81: a default raw material never releases or loads an image.
static Material *Material_RegisterRawImage(const char *name, int imageTrack)
{
	assert( rgp.rawMaterial );
	if (Material_IsDefault(rgp.rawMaterial))
		return rgp.rawMaterial;
	Image_Release(rgp.rawImage);
	if (!Image_LoadRaw(rgp.rawImage, name, imageTrack))
		return rgp.defaultMaterial;
	return rgp.rawMaterial;
}














// CoD4 name.
Material *Material_Find(const char *name)
{
	unsigned short hashIndex;
	bool exists;
	Material *material;

	Material_GetHashIndex(name, &hashIndex, &exists);
	if (!exists)
		return NULL;
	material = rg.materialHashTable[hashIndex];
	sanity( material );
	return material;
}





// Retail 10017290/29: API59 retains its unused middle argument.
Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack)
{
	assert( name );
	assert( rgp.defaultMaterial );
	if (!name[0])
		return rgp.defaultMaterial;
	return Material_Register(name, imageTrack);
}






// Retail 100172b0/30: empty names return the live default material.
Material *R_RegisterRawImage(const char *name, int baseImageFlags, int imageTrack)
{
	assert( name );
	assert( rgp.defaultMaterial );
	if (!name[0])
		return rgp.defaultMaterial;
	return Material_RegisterRawImage(name, imageTrack);
}



// Name unconfirmed; Retail 100172d0/33, retail has an uncalled copy.
void Material_ForEachRegistered(void (*callback)(Material *, int), int arg)
{
	unsigned int hashIndex;

	for (hashIndex = 0; hashIndex < ARRAY_COUNT(rg.materialHashTable); ++hashIndex)
	{
		if (rg.materialHashTable[hashIndex])
			callback(rg.materialHashTable[hashIndex], arg);
	}
}







































































































const char *R_GetMaterialName(MaterialHandle handle)
{
	assert( handle );
	return Material_FromHandle(handle)->info.name;
}



int R_GetMaterialSubimageCount(MaterialHandle handle)
{
	const Material *mtl;
	assert( handle );
	mtl = Material_FromHandle(handle);
	return mtl->info.textureAtlasColumnCount * mtl->info.textureAtlasRowCount;
}



bool R_IsMaterialRefractive(MaterialHandle handle)
{
	const Material *mtl;
	const MaterialTechnique *technique;
	assert( handle );
	mtl = Material_FromHandle(handle);

	assert( mtl );
	assert( mtl->techniqueSet );
	if (r_rendererInUse->current.integer != GFX_RENDERER_DX7)
	{
		technique = mtl->techniqueSet->techniques[21];
		if (technique && (technique->flags & 1))
			return true;
	}
	return false;
}








// Retail 10017350/71; helper CoD4 name.
void Material_GetInfo(MaterialHandle handle, MaterialInfo *matInfo)
{
	assert( handle );
	assert( matInfo );
	*matInfo = Material_FromHandle(handle)->info;
}





static void Material_LoadBuiltIn(const BuiltInMaterialTable *mtlTable, int mtlTableCount)
{
	int builtInMtlIndex;

	for (builtInMtlIndex = 0; builtInMtlIndex < mtlTableCount; ++builtInMtlIndex)
	{
		assert( !*mtlTable[builtInMtlIndex].material );
		*mtlTable[builtInMtlIndex].material = Material_Register(mtlTable[builtInMtlIndex].name, 0);
		if (!*mtlTable[builtInMtlIndex].material)
			Com_Error(ERR_FATAL, "Could not find material '%s'", mtlTable[builtInMtlIndex].name);
	}
}

// Name unconfirmed; Retail 100173a0/59, tail of Material_Init (inlined in retail; retail also has an uncalled copy).
// Retail 100173e0/124: share the raw image binding without overwriting its sampler.
static void Material_InitRawMaterial()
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
	Material_LoadBuiltIn(s_builtInMaterials, ARRAY_COUNT(s_builtInMaterials));
	if (r_testFillEnable->current.enabled)
		Material_LoadBuiltIn(s_fillTestMaterials, ARRAY_COUNT(s_fillTestMaterials));
	Material_InitRawMaterial();
	Material_Register("statmon_warning_tris", 1);
}


// Mac name; Retail 10017460/1: an empty function; retail has an uncalled copy.
void Material_FinishLoading()
{
}


















// Name unconfirmed.
static void Material_ReleaseVertexDecls()
{
	MaterialVertexDeclaration *mvd;
	int declIndex;
	int declType;

	RB_ClearFVF();
	for (declIndex = 0; declIndex < ARRAY_COUNT(materialGlobals.vertexDecls); ++declIndex)
	{
		mvd = &materialGlobals.vertexDecls[declIndex];
		for (declType = 0; declType < ARRAY_COUNT(mvd->decl); ++declType)
		{
			if (mvd->decl[declType])
				R_RELEASE( IDirect3DVertexDeclaration9, mvd->decl[declType] );
		}
	}
}



static void Material_ReloadVertexDecls()
{
	MaterialVertexDeclaration *mvd;
	int declIndex;

	mvd = materialGlobals.vertexDecls;
	for (declIndex = 0; declIndex < ARRAY_COUNT(materialGlobals.vertexDecls); ++declIndex)
	{
		if (mvd->data)
			Material_BuildVertexDecls(&mvd);
		++mvd;
	}
}

static void Material_FreeAllVertexDecls()
{
	Material_ReleaseVertexDecls();
	memset(materialGlobals.vertexDecls, 0, sizeof(materialGlobals.vertexDecls));
	materialGlobals.vertexDeclCount = 0;
}

static void Material_FreeAll()
{
	Material_FreeAllVertexDecls();
	Material_FreeAllShaders();
	Material_FreeAllLiterals();
	Material_FreeAllStrings();
	Material_FreeAllStateMaps();
	Material_FreeAllTechniques();
	Material_FreeAllTechniqueSets();
}

void Material_Shutdown()
{
	unsigned int index;

	Material_FreeAll();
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
	memset(&materialGlobals, 0, sizeof(materialGlobals));
	memset(rg.materialHashTable, 0, sizeof(rg.materialHashTable));
	rgp.materialCount = 0;
}



// Name unconfirmed; Retail 100175f0/39, shutdown tail used by R_Shutdown (inlined in retail; retail also has an uncalled copy).
// Name unconfirmed; Retail 10017620/10, used by R_RecoverLostDevice (inlined in retail).
// Name unconfirmed; Retail 10017630/10, used by R_RecoverLostDevice (inlined in retail).
// Retail 10017640/195: visit each non-water image once, in descending address order.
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
	unsigned int count;
	GfxImage *previous;

	assert( material );
	count = material->textureCount;
	previous = NULL;
	for (;;)
	{
		GfxImage *best = NULL;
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






// CoD4 name; Retail 10017710/19 (tail call to Image_UpdatePicmip), retail has an uncalled copy.
static void Material_UpdatePicmipForTexdef(MaterialTextureDef *texdef)
{
	assert( texdef );
	if (texdef->semantic != 5 && texdef->u.image)
		Image_UpdatePicmip(texdef->u.image);
}


// Retail 10017730/357: a platform-zero change alone triggers release and reload.
void Material_UpdatePicmipAll()
{
	Material *material;
	unsigned int hashIndex;
	int texIndex;

	R_SetPicmip();
	for (hashIndex = 0; hashIndex < ARRAY_COUNT(rg.materialHashTable); ++hashIndex)
	{
		material = rg.materialHashTable[hashIndex];
		if (material)
		{
			for (texIndex = 0; texIndex < material->textureCount; ++texIndex)
				Material_UpdatePicmipForTexdef(&material->textures[texIndex]);
		}
	}
}










// Retail 100178b0/137: use the loaded material; never load a new one for this command.
void R_Cmd_ReloadMaterialTextures()
{
	if (ri.Cmd_Argc() != 2)
	{
		ri.Printf(0, "Usage: reloadmaterialtextures <materialname>\n");
		return;
	}
	const char *name = ri.Cmd_Argv(1);
	assert( name );
	Material *material = Material_Find(name);
	if (!material)
	{
		ri.Printf(0, va("ReloadMaterialTextures: Material '%s' is not currently loaded.\n", name));
		return;
	}
	RB_BindWhiteImages();
	Material_ReloadTextures(material);
}



// Retail 10017940/50: helper to open material file.
int Material_LoadFile(const char *filename, int *file)
{
	char fullFilename[64];
	Com_sprintf(fullFilename, sizeof(fullFilename), "materials/%s", filename);
	return ri.FS_FOpenFileRead(fullFilename, file, 1);
}
