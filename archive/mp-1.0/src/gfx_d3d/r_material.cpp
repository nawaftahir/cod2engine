// Material globals and vertex declarations.
#include "r_local.h"
#include "universal/com_math.h"
#include <dxerr9.h>
#include <algorithm>
#include "r_material_shader.h"

int R_HashAssetName(const char *name);
int R_HashString(const char *string);
int stricmp(const char *s0, const char *s1);
int Com_sprintf(char *dest, unsigned int size, const char *format, ...);

#include "gfx.h"
#include "r_material_globals.h"

// Unreferenced 16 bytes before materialGlobals in retail; name unknown.
int r_materialUnknown[4];
MaterialGlobals materialGlobals;

static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable);
void Material_BuildVertexDecls(MaterialVertexDeclaration **declaration);
void Material_ReloadAll();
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
static bool Material_FindShaderSlot(const char *name, int shaderType, int shaderVersion, int *slot);
MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion);
void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader);

// Partial layouts: only the fields read here (offsets Retail on the 1.0 binary).
struct RefractTechnique
{
    unsigned char pad0[4];
    unsigned char flags;
};

struct RefractTechniqueSet
{
    unsigned char pad0[4];
    RefractTechnique *techniques[32];
};

struct RefractMaterial
{
    unsigned char pad0[0x38];
    RefractTechniqueSet *techniqueSet;
};

// Partial layouts (Mac 1.3 Material; offsets Retail on PC 1.0).
struct MaterialInfoView
{
    const char *name;
    unsigned char pad4[0xa];
    unsigned char textureAtlasRowCount;
    unsigned char textureAtlasColumnCount;
};

struct MaterialWaterDef;
const float *Material_RegisterLiteral(const float *literal);
const char *Material_RegisterString(const char *string);
static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable);
void Material_BuildVertexDecls(MaterialVertexDeclaration **declaration);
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
static bool Material_FindShaderSlot(const char *name, int shaderType, int shaderVersion, int *slot);
MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion);
void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader);
void Material_ReloadAll();
bool R_IsMaterialRefractive(const RefractMaterial *material);
const char *R_GetMaterialName(const MaterialInfoView *handle);
int R_GetMaterialSubimageCount(const MaterialInfoView *handle);
#include "r_permanent.h"


#include <stddef.h>
typedef char materialStartupLayoutCheck[(sizeof(MaterialGlobals) == 0x299c &&
    sizeof(Material) == 68 && sizeof(MaterialTextureDef) == 12 &&
    offsetof(Material, textures) == 0x3c &&
    offsetof(r_global_permanent_t, defaultMaterial) == 0x102c &&
    offsetof(r_global_permanent_t, rawMaterial) == 0x1030 &&
    offsetof(r_global_permanent_t, normalFillMaterial) == 0x105c &&
    offsetof(r_global_permanent_t, symmetricFilterMaterial) == 0x10b0 &&
    offsetof(r_global_permanent_t, rawTexdef) == 0x10e4) ? 1 : -1];

Bool Material_IsDefault(const Material *material);
void Material_ReleaseShaders();
void Material_ReloadShaders();
static void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *found);
__declspec(noinline) static void Material_Add(Material *material, unsigned short hashIndex);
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


// Retail 1018e988: actual pointer destinations, not offsets into a second state block.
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

// Retail 1018ea68, enabled by r_testFillEnable at101ce79c.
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

static const stream_source_info_t s_streamSourceInfo[4][7] =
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
    {
        { 0, 0, D3DDECLTYPE_FLOAT3 },
        { 0, 12, D3DDECLTYPE_FLOAT3 },
        { 0, 24, D3DDECLTYPE_D3DCOLOR },
        { 0, 28, D3DDECLTYPE_FLOAT2 },
        { 0, 36, D3DDECLTYPE_SHORT2 },
        { 0, 40, D3DDECLTYPE_FLOAT3 },
        { 0, 52, D3DDECLTYPE_FLOAT3 },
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

// Retail 1018eb34: retained technique types; three debug-only routes are unused.
extern const byte g_useTechnique[34] =
{
    1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,
    1,1,1,1,1,1,1,1,1,1,0,0,1,0,1,1,1
};

void Com_Error(errorParm_t code, const char *format, ...);
void Material_PreLoadAllShaderText();
extern const dvar_t *r_testFillEnable;

void RB_SetFVF(DWORD fvf);
void Material_ReleaseVertexDecls();
void Material_ReleaseAll();
void Material_ClearStringTable();
void Material_ClearTechniqueTable();
void Material_ClearTechniqueSetTable();
void Material_ClearStateMapTable();
void Material_Shutdown();

typedef char materialSortLayoutCheck[(sizeof(MaterialTechniqueSet) == 140
    && offsetof(Material, info.sortKey) == 13
    && offsetof(Material, techniqueSet) == 0x38) ? 1 : -1];

void Material_ReleaseShaders();
void Material_ReloadShaders();
Material *Material_Duplicate(const Material *mtlCopy, const char *name);
Bool Material_IsDefault(const Material *material);
static void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *found);
__declspec(noinline) static void Material_Add(Material *material, unsigned short hashIndex);
Material *Material_Find(const char *name);
Material *Material_Register(const char *name, int imageTrack);
Material *Material_RegisterRawImage(const char *name, int imageTrack);
Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack);
Material *R_RegisterRawImage(const char *name, int baseImageFlags, int imageTrack);
void Material_ReloadTextures(Material *material);
void R_Cmd_ReloadMaterialTextures();
void Material_UpdatePicmipAll();
static void Material_LoadBuiltIn(const BuiltInMaterialTable *table, int count);
static void Material_RegisterRawMaterial();
void Material_Init();
void Material_ClearStringTable();
void Material_ClearTechniqueTable();
void Material_ClearTechniqueSetTable();
void Material_ClearStateMapTable();
void Material_ReleaseVertexDecls();
void Material_ReleaseAll();
void Material_Shutdown();
static bool Material_Compare(const Material *left, const Material *right);
void Material_Sort();
int Material_LoadFile(const char *filename, int *file);

// Name unconfirmed; Retail 10016290/1: an empty function; retail has an uncalled copy.
void Material_NoOp16290()
{
}

// Name unconfirmed; Retail 100162a0/1: an empty function; retail has an uncalled copy.
void Material_NoOp162a0()
{
}

// Retail 100162b0/11 (Mac 1.3 name); retail has an uncalled copy.
void *Material_Alloc(int size)
{
    return ri.Hunk_AllocInternal(size);
}



/* Name unconfirmed; Retail 100162c0/198, uncalled in retail. The log strings
   name its parameters (mtlShader, shader->vs, shader->ps). */
void Material_CreateShaderPtr(const MaterialShader *mtlShader, MaterialShaderPtr *shader)
{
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
        if (Vector4Compare(literal, entry))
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



// Name unconfirmed; Retail 10016430/11: only Material_Shutdown calls it (inlined in retail).
void Material_ClearLiteralTable()
{
    materialGlobals.literalCount = 0;
}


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
    char *copy = (char *)ri.Hunk_AllocInternal(size);
    memcpy(copy, string, size);
    materialGlobals.stringIdentTable[hash] = copy;
    return copy;
}



// Names unconfirmed: the four table clears also exist inlined in Material_Shutdown.
void Material_ClearStringTable()
{
    unsigned int index;

    for (index = 0; index < 64; ++index)
    {
        if (materialGlobals.stringIdentTable[index])
            materialGlobals.stringIdentTable[index] = 0;
    }
}



// Name unconfirmed; Retail 10016560/39, used by the technique, technique-set and material hash lookups (inlined in retail).
int Material_HashName1024(const char *name)
{
    return R_HashAssetName(name) & 0x3ff;
}


// CoD4 name; Retail 10016590/35, used by Material_AllocVertexDecl (inlined in retail).
int Material_HashVertexDecl(const MaterialStreamRouting *routingData, int streamCount)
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


static IDirect3DVertexDeclaration9 *Material_BuildVertexDecl(const MaterialStreamRouting *routingData, int streamCount, const stream_source_info_t *sourceTable)
{
    D3DVERTEXELEMENT9 declEnd;
    D3DVERTEXELEMENT9 elemTable[256];
    IDirect3DVertexDeclaration9 *decl;
    const stream_source_info_t *sourceInfo;
    const stream_dest_info_t *destInfo;
    int elemIndex;
    int elemIndexInsert;

    decl = 0;
    declEnd.Stream = 255;
    declEnd.Offset = 0;
    declEnd.Type = D3DDECLTYPE_UNUSED;
    declEnd.Method = 0;
    declEnd.Usage = 0;
    declEnd.UsageIndex = 0;
    elemIndex = 0;
    while (streamCount)
    {
        sourceInfo = &sourceTable[routingData->source];
        if (sourceInfo->Stream == 255)
            return 0;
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
    do
    {
        RB_LogPrint("dx.device->CreateVertexDeclaration( elemTable, &decl )\n");
        dx.device->CreateVertexDeclaration(elemTable, &decl);
    } while (alwaysfails);
    return decl;
}



// Retail 10016740: reload the declaration pointer after each device call.
__declspec(noinline) void Material_BuildVertexDecls(MaterialVertexDeclaration **declaration)
{
    for (int type = 0; type < 4; ++type)
    {
        IDirect3DVertexDeclaration9 *created = Material_BuildVertexDecl(
            (*declaration)->data, (*declaration)->streamCount, s_streamSourceInfo[type]);
        (*declaration)->decl[type] = created;
    }
}



MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routingData, int streamCount, Bool *existing)
{
    int hash;
    int i;
    int dataSize;
    MaterialVertexDeclaration *vertexDecl;
    MaterialStreamRouting *copy;

    dataSize = streamCount * 2;
    hash = Material_HashVertexDecl(routingData, streamCount);
    vertexDecl = &materialGlobals.vertexDecls[hash];
    while (vertexDecl->data)
    {
        if (vertexDecl->streamCount == streamCount && !memcmp(vertexDecl->data, routingData, dataSize))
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
    copy = (MaterialStreamRouting *)ri.Hunk_AllocInternal(dataSize);
    memcpy(copy, routingData, dataSize);
    memset(vertexDecl, 0, sizeof(*vertexDecl));
    vertexDecl->data = copy;
    vertexDecl->streamCount = streamCount;
    *existing = 0;
    return vertexDecl;
}



// Retail 10016890: technique-set subtraction is in140-byte elements.
static bool Material_Compare(const Material *left, const Material *right)
{
    int diff = (int)left->info.sortKey - (int)right->info.sortKey;
    if (diff)
        return diff < 0;
    diff = (const MaterialTechniqueSet *)left->techniqueSet
        - (const MaterialTechniqueSet *)right->techniqueSet;
    if (diff)
        return diff < 0;
    return false;
}



// Slot helpers: retail passes the name in EDI and the slot out-pointer in EBX (LTCG).
static bool MaterialTechnique_FindHashLocation(const char *name, int *slot)
{
    int hash;

    for (hash = Material_HashName1024(name); materialGlobals.techniqueTable[hash]; hash = (hash + 1) & 0x3ff)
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



// Name unconfirmed; Retail 100169b0/1: an empty function; retail has an uncalled copy.
void Material_ReleaseTechniqueTable()
{
}


void Material_ClearTechniqueTable()
{
    unsigned int index;

    for (index = 0; index < 1024; ++index)
    {
        if (materialGlobals.techniqueTable[index])
            materialGlobals.techniqueTable[index] = 0;
    }
}



static bool MaterialTechniqueSet_FindHashLocation(const char *name, int *slot)
{
    int hash;

    for (hash = Material_HashName1024(name); materialGlobals.techSetTable[hash]; hash = (hash + 1) & 0x3ff)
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

    if (!MaterialTechniqueSet_FindHashLocation(name, &slot))
        return 0;
    return materialGlobals.techSetTable[slot];
}



void Material_SetTechniqueSet(const char *name, MaterialTechniqueSet *techniqueSet)
{
    int slot;

    MaterialTechniqueSet_FindHashLocation(name, &slot);
    materialGlobals.techSetTable[slot] = techniqueSet;
}



// Name unconfirmed; Retail 10016a80/1: an empty function; retail has an uncalled copy.
void Material_ReleaseTechniqueSetTable()
{
}


void Material_ClearTechniqueSetTable()
{
    unsigned int index;

    for (index = 0; index < 1024; ++index)
    {
        if (materialGlobals.techSetTable[index])
            materialGlobals.techSetTable[index] = 0;
    }
}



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



// Name unconfirmed; Retail 10016ba0/1: an empty function; retail has an uncalled copy.
void Material_ReleaseStateMapTable()
{
}


void Material_ClearStateMapTable()
{
    unsigned int index;

    for (index = 0; index < 32; ++index)
    {
        if (materialGlobals.stateMapTable[index])
            materialGlobals.stateMapTable[index] = 0;
    }
}



// Name unconfirmed; Retail 10016bd0/49, used by the shader table lookups (inlined in retail).
int Material_HashShaderName(const char *name, int shaderType, int shaderVersion)
{
    return R_HashAssetName(name) + shaderType * 97 + shaderVersion;
}


static bool Material_FindShaderSlot(const char *name, int shaderType, int shaderVersion, int *slot)
{
    int hash;

    for (hash = Material_HashShaderName(name, shaderType, shaderVersion) & 0xff; materialGlobals.shaderTable[hash]; hash = (hash + 1) & 0xff)
    {
        if (materialGlobals.shaderTable[hash]->shaderType == shaderType
            && materialGlobals.shaderTable[hash]->shaderVersion == shaderVersion
            && !strcmp(materialGlobals.shaderTable[hash]->name, name))
        {
            *slot = hash;
            return true;
        }
    }
    *slot = hash;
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
void Material_ReleaseShader(MaterialShader *shader)
{
    if (!shader->shaderType)
        shader->u.vs->Release();
    else
        shader->u.ps->Release();
}


// Name unconfirmed; Retail 10016d60/69, loop body of Material_ReloadShaders (inlined in retail).
void Material_ReloadShader(MaterialShader *shader)
{
    HRESULT hr;

    if (!shader->shaderType)
        hr = dx.device->CreateVertexShader(shader->program, &shader->u.vs);
    else
        hr = dx.device->CreatePixelShader(shader->program, &shader->u.ps);
    if (hr < 0)
        ri.Error(ERR_FATAL, "Couldn't reload shader '%s' when recovering from a lost device: %s (0x%08x)\n", shader->name, DXGetErrorDescription9(hr), hr);
}


// Name unconfirmed (Mac 1.3 inlines this into Material_ReleaseAll).
void Material_ReleaseShaders()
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
void Material_ReloadShaders()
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
void Material_ClearShaderTable()
{
    Material_ReleaseShaders();
    memset(materialGlobals.shaderTable, 0, sizeof(materialGlobals.shaderTable));
}


// Retail 10016e70: sort the existing table, then publish every sorted index.
#if GFX_VERSION >= 13
void R_SyncRenderThread();
#endif
void Material_Sort()
{
#if GFX_VERSION >= 13
    R_SyncRenderThread();
#endif
    std::sort(rgp.sortedMaterials, rgp.sortedMaterials + rgp.materialCount, Material_Compare);
    for (int index = 0; index < rgp.materialCount; ++index)
        rgp.sortedMaterials[index]->info.sortedIndex = (unsigned short)index;
}



// Keep the accepted outlined body; CoD4 name (EAX material, CX slot).
__declspec(noinline) static void Material_Add(Material *material, unsigned short hashIndex)
{
    Material **slot = &rg.materialHashTable[hashIndex];

    rgp.materialLoaded = 1;
    material->info.hashIndex = hashIndex;
    material->info.sortedIndex = (unsigned short)rgp.materialCount;
    rgp.sortedMaterials[rgp.materialCount] = material;
    *slot = material;
    if (++rgp.materialCount == 1024)
        R_Error(ERR_FATAL, "Too many unique materials (%i or more)\n", 1024);
}



Material *Material_Duplicate(const Material *mtlCopy, const char *name)
{
    unsigned short hashIndex;
    bool found;
    Material *material;
    const char *oldName;
    int nameLen;

    Material_GetHashIndex(name, &hashIndex, &found);
    if (found)
    {
        material = rg.materialHashTable[hashIndex];
        oldName = material->info.name;
        memcpy(material, mtlCopy, sizeof(Material));
        material->info.name = oldName;
        rgp.materialLoaded = 1;
        return material;
    }
    nameLen = strlen(name) + 1;
    material = (Material *)ri.Hunk_AllocInternal(nameLen + sizeof(Material));
    memcpy(material, mtlCopy, sizeof(Material));
    material->info.name = (const char *)(material + 1);
    memcpy(material + 1, name, nameLen);
    Material_Add(material, hashIndex);
    return material;
}




// CoD4 name; Retail 10016fe0/51, failure path of Material_Register (inlined in retail).
Material *Material_MakeDefault(const char *name)
{
    if (!rgp.defaultMaterial)
        R_Error(ERR_FATAL, "couldn't load material '$default'");
    Com_Printf("^3WARNING: Could not find material '%s'\n", name);
    return Material_Duplicate(rgp.defaultMaterial, name);
}


Bool Material_IsDefault(const Material *material)
{
    if (material->textures != rgp.defaultMaterial->textures)
        return 0;
    if (material->constants != rgp.defaultMaterial->constants)
        return 0;
    if (material->techniqueSet != rgp.defaultMaterial->techniqueSet)
        return 0;
    return 1;
}




// Retail passes the name in EBX (LTCG).
static void Material_GetHashIndex(const char *name, unsigned short *hashIndex, bool *found)
{
    Material **hashTable = rg.materialHashTable;

    *hashIndex = Material_HashName1024(name);
    while (hashTable[*hashIndex])
    {
        if (!strcmp(hashTable[*hashIndex]->info.name, name))
        {
            *found = true;
            return;
        }
        *hashIndex = (*hashIndex + 1) & 0x3ff;
    }
    *found = false;
}



// Retail 10017100/144: failed loads duplicate the default under the requested name.
Material *Material_Register(const char *name, int imageTrack)
{
    unsigned short hashIndex;
    bool found;
    Material_GetHashIndex(name, &hashIndex, &found);
    if (found)
        return rg.materialHashTable[hashIndex];
    Material *material = Material_Load(name, imageTrack);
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
Material *Material_RegisterRawImage(const char *name, int imageTrack)
{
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
    bool found;

    Material_GetHashIndex(name, &hashIndex, &found);
    if (!found)
        return 0;
    return rg.materialHashTable[hashIndex];
}



// Retail 10017290/29: API59 retains its unused middle argument.
Material *Material_RegisterHandle(const char *name, int baseImageFlags, int imageTrack)
{
    if (!*name)
        return rgp.defaultMaterial;
    return Material_Register(name, imageTrack);
}



// Retail 100172b0/30: empty names return the live default material.
Material *R_RegisterRawImage(const char *name, int baseImageFlags, int imageTrack)
{
    if (!*name)
        return rgp.defaultMaterial;
    return Material_RegisterRawImage(name, imageTrack);
}



// Name unconfirmed; Retail 100172d0/33, retail has an uncalled copy.
void Material_ForEachRegistered(void (*callback)(Material *, int), int arg)
{
    for (unsigned int slot = 0; slot < 1024; ++slot)
    {
        Material *material = rg.materialHashTable[slot];
        if (material)
            callback(material, arg);
    }
}


const char *R_GetMaterialName(const MaterialInfoView *handle)
{
    return handle->name;
}



int R_GetMaterialSubimageCount(const MaterialInfoView *handle)
{
    return handle->textureAtlasColumnCount * handle->textureAtlasRowCount;
}



bool R_IsMaterialRefractive(const RefractMaterial *material)
{
    RefractTechnique *technique;

    if (r_rendererInUse->current.integer != 2)
    {
        technique = material->techniqueSet->techniques[21];
        if (technique && (technique->flags & 1))
            return true;
    }
    return false;
}



// Retail 10017350/71; helper CoD4 name.
static void Material_LoadBuiltIn(const BuiltInMaterialTable *table, int count)
{
    for (int index = 0; index < count; ++index)
    {
        *table[index].material = Material_Register(table[index].name, 0);
        if (!*table[index].material)
            Com_Error(ERR_FATAL, "Could not find material '%s'", table[index].name);
    }
}



// Name unconfirmed; Retail 100173a0/59, tail of Material_Init (inlined in retail; retail also has an uncalled copy).
void Material_InitRawMaterial()
{
    Material_RegisterRawMaterial();
    if (!Material_IsDefault(rgp.rawMaterial))
    {
        rgp.rawTexdef.name = rgp.rawMaterial->textures[0].name;
        rgp.rawMaterial->textures = &rgp.rawTexdef;
    }
}


// Retail 100173e0/124: share the raw image binding without overwriting its sampler.
void Material_Init()
{
    memset(&materialGlobals, 0, sizeof(materialGlobals));
    Material_PreLoadAllShaderText();
    Material_LoadBuiltIn(s_builtInMaterials, sizeof(s_builtInMaterials) / sizeof(s_builtInMaterials[0]));
    if (r_testFillEnable->current.enabled)
        Material_LoadBuiltIn(s_fillTestMaterials, sizeof(s_fillTestMaterials) / sizeof(s_fillTestMaterials[0]));
    Material_InitRawMaterial();
}


// Mac name; Retail 10017460/1: an empty function; retail has an uncalled copy.
void Material_FinishLoading()
{
}



// Name unconfirmed.
void Material_ReleaseVertexDecls()
{
    int declIndex;
    int declType;
    MaterialVertexDeclaration *vertexDecl;
    IDirect3DVertexDeclaration9 **decl;

    RB_SetFVF(0);
    vertexDecl = materialGlobals.vertexDecls;
    for (declIndex = 32; declIndex; --declIndex)
    {
        decl = vertexDecl->decl;
        for (declType = 4; declType; --declType)
        {
            if (*decl)
            {
                do
                {
                    (*decl)->Release();
                    *decl = 0;
                } while (alwaysfails);
            }
            ++decl;
        }
        ++vertexDecl;
    }
}



void Material_ReloadAll()
{
    int vertDeclIndex;
    int vertDeclType;
    MaterialVertexDeclaration *vertexDecl;

    vertexDecl = materialGlobals.vertexDecls;
    for (vertDeclIndex = 0; vertDeclIndex < 32; ++vertDeclIndex)
    {
        if (vertexDecl->data)
        {
            for (vertDeclType = 0; vertDeclType < 4; ++vertDeclType)
                vertexDecl->decl[vertDeclType] = Material_BuildVertexDecl(vertexDecl->data, vertexDecl->streamCount, s_streamSourceInfo[vertDeclType]);
        }
        ++vertexDecl;
    }
}



void Material_ReleaseAll()
{
    Material_ReleaseVertexDecls();
    memset(materialGlobals.vertexDecls, 0, sizeof(materialGlobals.vertexDecls));
    materialGlobals.vertexDeclCount = 0;
}



void Material_Shutdown()
{
    Material_ReleaseVertexDecls();
    memset(materialGlobals.vertexDecls, 0, sizeof(materialGlobals.vertexDecls));
    materialGlobals.vertexDeclCount = 0;
    Material_ClearShaderTable();
    Material_ClearLiteralTable();
    Material_ClearStringTable();
    Material_ClearStateMapTable();
    Material_ClearTechniqueTable();
    Material_ClearTechniqueSetTable();
}



// Name unconfirmed; Retail 100175f0/39, shutdown tail used by R_Shutdown (inlined in retail; retail also has an uncalled copy).
void Material_ClearAll()
{
    Material_Shutdown();
    memset(&materialGlobals, 0, sizeof(materialGlobals));
    memset(rg.materialHashTable, 0, 1024 * sizeof(Material *));
    rgp.materialCount = 0;
}


// Name unconfirmed; Retail 10017620/10, used by R_RecoverLostDevice (inlined in retail).
void Material_ReleaseDeviceObjects()
{
    Material_ReleaseVertexDecls();
    Material_ReleaseShaders();
}


// Name unconfirmed; Retail 10017630/10, used by R_RecoverLostDevice (inlined in retail).
void Material_ReloadDeviceObjects()
{
    Material_ReloadAll();
    Material_ReloadShaders();
}


// Retail 10017640/195: visit each non-water image once, in descending address order.
void Material_ReloadTextures(Material *material)
{
    unsigned int count = material->textureCount;
    GfxImage *previous = 0;
    for (;;)
    {
        GfxImage *best = 0;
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
void Material_UpdatePicmipForTexdef(MaterialTextureDef *texture)
{
    if (texture->semantic != 5 && texture->u.image)
        Image_UpdatePicmip(texture->u.image);
}


// Retail 10017730/357: a platform-zero change alone triggers release and reload.
void Material_UpdatePicmipAll()
{
    R_SetPicmip();
    for (unsigned int slot = 0; slot < 1024; ++slot)
    {
        Material *material = rg.materialHashTable[slot];
        if (!material)
            continue;
        for (int index = 0; index < material->textureCount; ++index)
        {
            MaterialTextureDef *texture = &material->textures[index];
            if (texture->semantic == 5 || !texture->u.image)
                continue;
            Image_UpdatePicmip(texture->u.image);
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

