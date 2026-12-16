// Material and technique loading, shader compilation and device creation.
#define IncludeClass MacIncludeClass
#include "r_local.h"
#include <d3dx9shader.h>
#include <dxerr9.h>
#include <float.h>
#include <algorithm>
#define CodeSamplerSource MacCodeSamplerSource
#define CodeConstantSource MacCodeConstantSource
#define ShaderConstantRouting MacShaderConstantRouting
#include "gfx.h"
#undef CodeSamplerSource
#undef CodeConstantSource
#undef ShaderConstantRouting
#undef IncludeClass
#include "universal/parse_inline.h"

// PC code reads serialized SDK records at offsets8 and12, not COM objects.
void *Material_Alloc(int size);
int Material_LoadFile(const char *filename, int *file);

struct ShaderConstantRouting
{
    const char *name;
    byte firstElem;
    byte elemCount;
    const D3DXSHADER_CONSTANTINFO *constantInfo;
    const D3DXSHADER_TYPEINFO *typeInfo;
};

// Retail PC entries are20 bytes; each child points to the same table type.
struct CodeSamplerSource
{
    const char *name;
    MaterialTextureSource source;
    const CodeSamplerSource *subtable;
    int arrayCount;
    int arrayStride;
};
struct CodeConstantSource
{
    const char *name;
    MaterialConstantSource source;
    const CodeConstantSource *subtable;
    int arrayCount;
    int arrayStride;
};
static const byte g_useTechnique[34] =
{
	1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
	0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 1, 1, 1, 1, 0, 0, 0
};
#include "r_material_state_tables.h"
#include <stddef.h>
#include <stdio.h>


extern DxGlobals dx;
extern int Com_MatchToken(const char **text, const char *match, int warning);
extern float Com_ParseFloat(const char **text);
extern int Com_ParseInt(const char **text);
extern void Com_UngetToken();
extern void Com_ScriptWarning(const char *format, ...);
extern void Com_BeginParseSession(const char *name);
extern void Com_EndParseSession();
extern void Com_SetScriptWarningPrefix(const char *prefix);
extern void Com_SkipRestOfLine(const char **text);
extern void Com_SetSpaceDelimited(int value);
extern int Com_sprintf(char *dest, unsigned int size, const char *format, ...);
extern "C" void Com_Memcpy(void *dest, const void *src, int count);
extern const char *Material_RegisterString(const char *string);
extern const float *Material_RegisterLiteral(const float *literal);
extern MaterialShader *Material_FindShader(const char *name, int shaderType, int shaderVersion);
extern void Material_SetShader(const char *name, int shaderType, int shaderVersion, MaterialShader *shader);
static MaterialShader *Material_LoadShader(const char *name, int shaderType, int shaderVersion);
extern char *Com_ParseOnLine(const char **text);
extern MaterialVertexDeclaration *Material_AllocVertexDecl(MaterialStreamRouting *routing, int count, Bool *existing);
extern void Material_BuildVertexDecls(MaterialVertexDeclaration **declaration);
extern MaterialTechnique *Material_FindTechnique(const char *name);
extern void Material_SetTechnique(const char *name, MaterialTechnique *technique);
extern MaterialTechniqueSet *Material_FindTechniqueSet(const char *name);
extern void Material_SetTechniqueSet(const char *name, MaterialTechniqueSet *set);
extern void Com_SetKeepStringQuotes(qboolean enabled);
extern MaterialStateMap *Material_FindStateMap(const char *name);
extern void Material_SetStateMap(const char *name, MaterialStateMap *stateMap);
static Bool Material_ParseSamplerSource(const char **text, MaterialShaderArgument *argument);
static Bool Material_LoadPassStateMap(const char **text, MaterialStateMap **stateMap);
static Bool Material_MatchToken(const char **text, const char *match);



static bool Material_ParseEmptyFunctionCall(const char **text);
static void Material_SetPassOptionDx7(const PassOptionDx7 *option,
    MaterialPassDx7 *pass, Bool enabled);
static void Material_InitPassOptionsDx7(MaterialPassDx7 *pass);
static void Material_ParsePassOptionDx7(const char **text, MaterialPassDx7 *pass,
    Bool *finished, Bool *error);
static int Material_LoadPassOptionsDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_ParseIndex(const char **text, int expected);
static Bool Material_ParseNamedIndex(const char **text, const char *name, int expected);
static Bool Material_ParseTextureArgumentDx7(const char **text, int samplerIndex, int *argument);
static Bool Material_ParseTextureArgumentsDx7(const char **text, int samplerIndex,
    int argumentCount, int *stageBits);

// PINNED10190100: compact renderer operators, not D3DTEXTUREOP enum values.
static const MtlTextureFunctionDx7 s_textureFuncsDx7[] =
{
    { "select", 1, 1, MTL_TEXFUNC_VALID_BOTH },
    { "modulate", 3, 2, MTL_TEXFUNC_VALID_BOTH },
    { "modulate2x", 4, 2, MTL_TEXFUNC_VALID_BOTH },
    { "modulate4x", 5, 2, MTL_TEXFUNC_VALID_BOTH },
    { "add", 6, 2, MTL_TEXFUNC_VALID_BOTH },
    { "addSigned", 7, 2, MTL_TEXFUNC_VALID_BOTH },
    { "addSigned2x", 8, 2, MTL_TEXFUNC_VALID_BOTH },
    { "subtract", 9, 2, MTL_TEXFUNC_VALID_BOTH },
    { "addSmooth", 10, 2, MTL_TEXFUNC_VALID_BOTH },
    { "blendDiffuseAlpha", 11, 2, MTL_TEXFUNC_VALID_BOTH },
    { "blendTextureAlpha", 12, 2, MTL_TEXFUNC_VALID_BOTH },
    { "blendFactorAlpha", 13, 2, MTL_TEXFUNC_VALID_BOTH },
    { "blendTextureAlphaPm", 14, 2, MTL_TEXFUNC_VALID_BOTH },
    { "blendCurrentAlpha", 15, 2, MTL_TEXFUNC_VALID_BOTH },
    { "modulateAlphaAddColor", 16, 2, MTL_TEXFUNC_VALID_BOTH },
    { "modulateColorAddAlpha", 17, 2, MTL_TEXFUNC_VALID_BOTH },
    { "modulateInvAlphaAddColor", 18, 2, MTL_TEXFUNC_VALID_BOTH },
    { "modulateInvColorAddAlpha", 19, 2, MTL_TEXFUNC_VALID_BOTH },
    { "dotProduct3", 20, 2, MTL_TEXFUNC_VALID_BOTH },
    { "multiplyAdd", 21, 3, MTL_TEXFUNC_VALID_BOTH },
    { "lerp", 22, 3, MTL_TEXFUNC_VALID_BOTH }
};
// PINNED10190250: five named bytes in the PC DX7 pass.
static const PassOptionDx7 s_passOptionsDx7[] =
{
    { "gridLighting", offsetof(MaterialPassDx7, gridLighting) },
    { "projectToInfinity", offsetof(MaterialPassDx7, projectToInfinity) },
    { "ambientLighting", offsetof(MaterialPassDx7, ambientLighting) },
    { "objectiveGlow", offsetof(MaterialPassDx7, objectiveGlow) },
    { "fogToBlack", offsetof(MaterialPassDx7, fogToBlack) }
};
static Bool Material_ParseTextureFunctionDx7(const char **text, int samplerIndex,
    int validTest, int *stageBits);
static Bool Material_LoadPassTextureStateDx7(const char **text, int samplerIndex,
    const char *stateName, int validTest, int *stageBits);
static Bool Material_LoadPassSamplerDx7(const char **text, int samplerIndex,
    MaterialShaderArgument *argument);
static Bool Material_LoadPassTexCoordDx7(const char **text, int samplerIndex, byte *generator);
static Bool Material_LoadPassSamplersDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_LoadPassStagesDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_LoadPassDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_ParseArrayOffset(const char **text, int arrayCount, int stride, int *offset);
static Bool Material_CodeSamplerSource_r(const char **text, int offset,
    const CodeSamplerSource *sources, MaterialShaderArgument *argument);
static Bool Material_ParseSamplerSource(const char **text, MaterialShaderArgument *argument);
static Bool Material_DefaultSamplerSourceFromTable(const char *name, const CodeSamplerSource *sources,
    MaterialShaderArgument *argument);
static unsigned int Material_FindShaderConstant(const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, const D3DXSHADER_CONSTANTINFO *info, const char *name);
static Bool Material_ParseLiteral(const char **text, const char *type, float *literal);
static int Material_TechniqueTypeForName(const char *name);

struct MtlLoadGlob
{
    int cachedCount;
    GfxCachedShaderText *cached;
};

MtlLoadGlob mtlLoadGlob;

static void Material_PreLoadSingleShaderText(const char *name, const char *prefix, GfxCachedShaderText *cached);
static bool Material_CachedShaderTextLess(const GfxCachedShaderText &left, const GfxCachedShaderText &right);
void Material_PreLoadAllShaderText();
static const MtlStateMapBitName *Material_ParseValueForState(const char **text,
    const MtlStateMapBitName *bitNames);
static MtlParseSuccess Material_ParseRuleSetConditionTest(const char **text, const char *token,
    MaterialStateMapRule *rule);
static MtlParseSuccess Material_ParseRuleSetCondition(const char **text, const char *token, MaterialStateMapRule *rule);
static Bool Material_MatchToken(const char **text, const char *match);
static Bool Material_ParseRuleSetValue(const char **text, const char *token,
    const MtlStateMapBitGroup *stateSet, MaterialStateMapRule *rule);
static MaterialStateMapRuleSet *Material_AssembleRuleSet(int count,
    const MaterialStateMapRule *rules);
static Bool Material_ParseRuleSet(const char **text, const char *name,
    const MtlStateMapBitGroup *stateSet, const MaterialStateMapRuleSet **ruleSet);
static void Material_FixupRgbBlend(MaterialStateMapRuleSet *ruleSet);
static void Material_FixupAlphaBlend(MaterialStateMapRuleSet *ruleSet);
static Bool Material_ParseStateMap(const char **text, MaterialStateMap *stateMap);
static MaterialStateMap *Material_LoadStateMap(const char *name);
static MaterialStateMap *Material_RegisterStateMap(const char *name);
static Bool Material_LoadPassStateMap(const char **text, MaterialStateMap **stateMap);
static bool Material_FindCachedShaderText(const char *name, const char **text, int *textSize);
// Mac 1.3 keeps the vtable _ZTV12IncludeClass; Retail 101948ec = { 100182c0, 10018310 }.
class IncludeClass : public ID3DXInclude
{
public:
    STDMETHOD(Open)(D3DXINCLUDE_TYPE includeType, LPCSTR filename, LPCVOID parentData,
        LPCVOID *data, UINT *byteCount);
    STDMETHOD(Close)(LPCVOID data);
};
static bool Material_HasConstant(const Material *material, const char *name);
static bool Material_HasTexture(const Material *material, const char *name);
static bool Material_ValidateTechniqueSet(const Material *material, const MaterialTechniqueSet *set);
static bool Material_ValidatePassArguments(const Material *material, const char *techniqueSetName, const char *techniqueName, int argCount, const MaterialShaderArgument *args);
static bool Material_ValidateTechniqueDx7(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique);
static bool Material_ValidateTechnique(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique);
Bool Material_ParseConstantArrayOffset(const char **text, const ShaderConstantRouting *routing,
    const CodeConstantSource *source, int *offset);
static Bool Material_ParseCodeConstantSource_r(const char **text, const ShaderConstantRouting *routing,
    int offset, const CodeConstantSource *sources, MaterialShaderArgument *argument);
static Bool Material_ParseConstantSource(const char **text, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_DefaultConstantSourceFromTable(const char *name, const ShaderConstantRouting *routing,
    const CodeConstantSource *sources, MaterialShaderArgument *argument);
static Bool Material_DefaultConstantSource(const char *name, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_ParseShaderArgumentArray(const char **text, ShaderConstantRouting *routing);
static Bool Material_ParseArgumentSource(const char **text, ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_DefaultArgumentSource(const char *name, ShaderConstantRouting *routing, MaterialShaderArgument *argument);
static Bool Material_ParseShaderArguments(const char **text, const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, unsigned short *techFlags, MaterialShaderArgument *arguments);
static MaterialShader *Material_LoadShader(const char *name, int shaderType, int shaderVersion);
static MaterialShader *Material_LoadPassShader(const char **text, int shaderType);
static Bool Material_SetPassShaderArguments(const char **text, const MaterialShader *mtlShader,
    unsigned short *techFlags, unsigned short *argumentCount, MaterialShaderArgument **arguments);
static Bool Material_ParseStreamIndex(const char **text, int count, int *index);
static Bool Material_StreamDestForName(const char **text, const char *name, byte *destination);
static Bool Material_StreamSourceForName(const char **text, const char *name, byte *source);
static Bool Material_LoadPassVertexDecl(const char **text, MaterialPassDx9 *pass);
static Bool Material_LoadPassVertexShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static Bool Material_LoadPassPixelShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static Bool Material_LoadPassDx9(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static MaterialTechnique *Material_LoadTechniqueDx9(const char *name);
static MaterialTechnique *Material_LoadTechniqueDx7(const char *name);
static MaterialTechnique *Material_RegisterTechnique(const char *name);
static MaterialTechniqueSet *Material_LoadTechniqueSet(const char *name);
static MaterialTechniqueSet *Material_RegisterTechniqueSet(const char *name);

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
water_t *R_LoadWaterSetup(const water_t *water);


static Bool Material_ParseVector(const char **text, int elemCount, float *vector);
static bool Material_ParseEmptyFunctionCall(const char **text);
static void Material_SetPassOptionDx7(const PassOptionDx7 *option,
    MaterialPassDx7 *pass, Bool enabled);
static void Material_InitPassOptionsDx7(MaterialPassDx7 *pass);
static Bool Material_ParseIndex(const char **text, int expected);
static Bool Material_ParseNamedIndex(const char **text, const char *name, int expected);
static void Material_ParsePassOptionDx7(const char **text, MaterialPassDx7 *pass,
    Bool *finished, Bool *error);
static int Material_LoadPassOptionsDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_ParseTextureArgumentDx7(const char **text, int samplerIndex, int *argument);
static Bool Material_ParseTextureArgumentsDx7(const char **text, int samplerIndex,
    int argumentCount, int *stageBits);
static unsigned int Material_FindShaderConstant(const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, const D3DXSHADER_CONSTANTINFO *info, const char *name);
static Bool Material_DefaultSamplerSourceFromTable(const char *name, const CodeSamplerSource *sources,
    MaterialShaderArgument *argument);
static Bool Material_ParseLiteral(const char **text, const char *type, float *literal);
static Bool Material_ParseTextureFunctionDx7(const char **text, int samplerIndex,
    int validTest, int *stageBits);
static Bool Material_LoadPassTextureStateDx7(const char **text, int samplerIndex,
    const char *stateName, int validTest, int *stageBits);
static Bool Material_LoadPassSamplerDx7(const char **text, int samplerIndex,
    MaterialShaderArgument *argument);
static Bool Material_LoadPassTexCoordDx7(const char **text, int samplerIndex, byte *generator);
static Bool Material_LoadPassSamplersDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_LoadPassStagesDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_LoadPassDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_ParseArrayOffset(const char **text, int arrayCount, int stride, int *offset);
static Bool Material_CodeSamplerSource_r(const char **text, int offset,
    const CodeSamplerSource *sources, MaterialShaderArgument *argument);
static Bool Material_ParseSamplerSource(const char **text, MaterialShaderArgument *argument);
static int Material_TechniqueTypeForName(const char *name);
static void Material_PreLoadSingleShaderText(const char *name, const char *prefix, GfxCachedShaderText *cached);
static bool Material_FindCachedShaderText(const char *name, const char **text, int *textSize);
static Bool Material_MatchToken(const char **text, const char *match);
static const MtlStateMapBitName *Material_ParseValueForState(const char **text,
    const MtlStateMapBitName *bitNames);
static MtlParseSuccess Material_ParseRuleSetConditionTest(const char **text, const char *token,
    MaterialStateMapRule *rule);
static MtlParseSuccess Material_ParseRuleSetCondition(const char **text, const char *token, MaterialStateMapRule *rule);
static Bool Material_ParseRuleSetValue(const char **text, const char *token,
    const MtlStateMapBitGroup *stateSet, MaterialStateMapRule *rule);
static MaterialStateMapRuleSet *Material_AssembleRuleSet(int count,
    const MaterialStateMapRule *rules);
static Bool Material_ParseRuleSet(const char **text, const char *name,
    const MtlStateMapBitGroup *stateSet, const MaterialStateMapRuleSet **ruleSet);
static void Material_FixupRgbBlend(MaterialStateMapRuleSet *ruleSet);
static void Material_FixupAlphaBlend(MaterialStateMapRuleSet *ruleSet);
static Bool Material_ParseStateMap(const char **text, MaterialStateMap *stateMap);
static MaterialStateMap *Material_LoadStateMap(const char *name);
static MaterialStateMap *Material_RegisterStateMap(const char *name);
static Bool Material_LoadPassStateMap(const char **text, MaterialStateMap **stateMap);
static bool Material_CachedShaderTextLess(const GfxCachedShaderText &left, const GfxCachedShaderText &right);
void Material_PreLoadAllShaderText();
static bool Material_ValidatePassArguments(const Material *material, const char *techniqueSetName, const char *techniqueName, int argCount, const MaterialShaderArgument *args);
static bool Material_ValidateTechniqueDx7(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique);
static bool Material_ValidateTechnique(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique);
Bool Material_ParseConstantArrayOffset(const char **text, const ShaderConstantRouting *routing,
    const CodeConstantSource *source, int *offset);
static Bool Material_ParseCodeConstantSource_r(const char **text, const ShaderConstantRouting *routing,
    int offset, const CodeConstantSource *sources, MaterialShaderArgument *argument);
static Bool Material_ParseConstantSource(const char **text, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_ParseStreamIndex(const char **text, int count, int *index);
static Bool Material_StreamDestForName(const char **text, const char *name, byte *destination);
static Bool Material_StreamSourceForName(const char **text, const char *name, byte *source);
static Bool Material_LoadPassVertexDecl(const char **text, MaterialPassDx9 *pass);
static Bool Material_LoadPassVertexShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static Bool Material_LoadPassPixelShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static Bool Material_LoadPassDx9(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static MaterialTechnique *Material_LoadTechniqueDx9(const char *name);
static MaterialTechnique *Material_LoadTechniqueDx7(const char *name);
static MaterialTechnique *Material_RegisterTechnique(const char *name);
static MaterialTechniqueSet *Material_LoadTechniqueSet(const char *name);
static MaterialTechniqueSet *Material_RegisterTechniqueSet(const char *name);
static Bool Material_DefaultConstantSourceFromTable(const char *name, const ShaderConstantRouting *routing,
    const CodeConstantSource *sources, MaterialShaderArgument *argument);
static Bool Material_DefaultConstantSource(const char *name, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_ParseShaderArgumentArray(const char **text, ShaderConstantRouting *routing);
static Bool Material_ParseArgumentSource(const char **text, ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_DefaultArgumentSource(const char *name, ShaderConstantRouting *routing, MaterialShaderArgument *argument);
static Bool Material_ParseShaderArguments(const char **text, const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, unsigned short *techFlags, MaterialShaderArgument *arguments);
static MaterialShader *Material_LoadShader(const char *name, int shaderType, int shaderVersion);
static MaterialShader *Material_LoadPassShader(const char **text, int shaderType);
static Bool Material_SetPassShaderArguments(const char **text, const MaterialShader *mtlShader,
    unsigned short *techFlags, unsigned short *argumentCount, MaterialShaderArgument **arguments);
bool Material_FinishLoadingInstance(Material *material, int imageTrack);
Material *Material_Load(const char *name, int imageTrack);
static bool Material_FindCachedShaderText(const char *name, const char **text, int *textSize);
static Bool Material_MatchToken(const char **text, const char *match);
static Bool Material_ParseIndex(const char **text, int expected);
static Bool Material_ParseNamedIndex(const char **text, const char *name, int expected);
static const MtlStateMapBitName *Material_ParseValueForState(const char **text,
    const MtlStateMapBitName *bitNames);
static MtlParseSuccess Material_ParseRuleSetConditionTest(const char **text, const char *token,
    MaterialStateMapRule *rule);
static MtlParseSuccess Material_ParseRuleSetCondition(const char **text, const char *token, MaterialStateMapRule *rule);
static Bool Material_ParseRuleSetValue(const char **text, const char *token,
    const MtlStateMapBitGroup *stateSet, MaterialStateMapRule *rule);
static MaterialStateMapRuleSet *Material_AssembleRuleSet(int count,
    const MaterialStateMapRule *rules);
static Bool Material_ParseRuleSet(const char **text, const char *name,
    const MtlStateMapBitGroup *stateSet, const MaterialStateMapRuleSet **ruleSet);
static void Material_FixupRgbBlend(MaterialStateMapRuleSet *ruleSet);
static void Material_FixupAlphaBlend(MaterialStateMapRuleSet *ruleSet);
static Bool Material_ParseStateMap(const char **text, MaterialStateMap *stateMap);
static MaterialStateMap *Material_LoadStateMap(const char *name);
static MaterialStateMap *Material_RegisterStateMap(const char *name);
static Bool Material_LoadPassStateMap(const char **text, MaterialStateMap **stateMap);
static Bool Material_ParseStreamIndex(const char **text, int count, int *index);
static Bool Material_StreamDestForName(const char **text, const char *name, byte *destination);
static Bool Material_StreamSourceForName(const char **text, const char *name, byte *source);
static Bool Material_LoadPassVertexDecl(const char **text, MaterialPassDx9 *pass);
static Bool Material_LoadPassVertexShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static Bool Material_LoadPassPixelShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static unsigned int Material_FindShaderConstant(const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, const D3DXSHADER_CONSTANTINFO *info, const char *name);
static Bool Material_ParseSamplerSource(const char **text, MaterialShaderArgument *argument);
static Bool Material_DefaultSamplerSourceFromTable(const char *name, const CodeSamplerSource *sources,
    MaterialShaderArgument *argument);
static Bool Material_ParseVector(const char **text, int elemCount, float *vector);
static bool Material_ParseEmptyFunctionCall(const char **text);
static void Material_SetPassOptionDx7(const PassOptionDx7 *option,
    MaterialPassDx7 *pass, Bool enabled);
static void Material_InitPassOptionsDx7(MaterialPassDx7 *pass);
static Bool Material_ParseLiteral(const char **text, const char *type, float *literal);
static Bool Material_DefaultConstantSourceFromTable(const char *name, const ShaderConstantRouting *routing,
    const CodeConstantSource *sources, MaterialShaderArgument *argument);
static Bool Material_DefaultConstantSource(const char *name, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_ParseShaderArgumentArray(const char **text, ShaderConstantRouting *routing);
static Bool Material_ParseArgumentSource(const char **text, ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);
static Bool Material_DefaultArgumentSource(const char *name, ShaderConstantRouting *routing, MaterialShaderArgument *argument);
static Bool Material_ParseShaderArguments(const char **text, const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, unsigned short *techFlags, MaterialShaderArgument *arguments);
static MaterialShader *Material_LoadShader(const char *name, int shaderType, int shaderVersion);
static MaterialShader *Material_LoadPassShader(const char **text, int shaderType);
static Bool Material_SetPassShaderArguments(const char **text, const MaterialShader *mtlShader,
    unsigned short *techFlags, unsigned short *argumentCount, MaterialShaderArgument **arguments);
static Bool Material_LoadPassDx9(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags);
static void Material_ParsePassOptionDx7(const char **text, MaterialPassDx7 *pass,
    Bool *finished, Bool *error);
static int Material_LoadPassOptionsDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_ParseTextureArgumentDx7(const char **text, int samplerIndex, int *argument);
static Bool Material_ParseTextureArgumentsDx7(const char **text, int samplerIndex,
    int argumentCount, int *stageBits);
static Bool Material_ParseTextureFunctionDx7(const char **text, int samplerIndex,
    int validTest, int *stageBits);
static Bool Material_LoadPassTextureStateDx7(const char **text, int samplerIndex,
    const char *stateName, int validTest, int *stageBits);
static Bool Material_LoadPassSamplerDx7(const char **text, int samplerIndex,
    MaterialShaderArgument *argument);
static Bool Material_LoadPassTexCoordDx7(const char **text, int samplerIndex, byte *generator);
static Bool Material_LoadPassSamplersDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_LoadPassStagesDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_LoadPassDx7(const char **text, MaterialPassDx7 *pass);
static Bool Material_ParseArrayOffset(const char **text, int arrayCount, int stride, int *offset);
static Bool Material_CodeSamplerSource_r(const char **text, int offset,
    const CodeSamplerSource *sources, MaterialShaderArgument *argument);
static MaterialTechnique *Material_LoadTechniqueDx9(const char *name);
static MaterialTechnique *Material_LoadTechniqueDx7(const char *name);
static MaterialTechnique *Material_RegisterTechnique(const char *name);
static int Material_TechniqueTypeForName(const char *name);
static MaterialTechniqueSet *Material_LoadTechniqueSet(const char *name);
static MaterialTechniqueSet *Material_RegisterTechniqueSet(const char *name);
bool Material_FinishLoadingInstance(Material *material, int imageTrack);
Material *Material_Load(const char *name, int imageTrack);
static void Material_PreLoadSingleShaderText(const char *name, const char *prefix, GfxCachedShaderText *cached);
static bool Material_CachedShaderTextLess(const GfxCachedShaderText &left, const GfxCachedShaderText &right);
void Material_PreLoadAllShaderText();
static bool Material_ValidatePassArguments(const Material *material, const char *techniqueSetName, const char *techniqueName, int argCount, const MaterialShaderArgument *args);
static bool Material_ValidateTechniqueDx7(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique);
static bool Material_ValidateTechnique(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique);
Bool Material_ParseConstantArrayOffset(const char **text, const ShaderConstantRouting *routing,
    const CodeConstantSource *source, int *offset);
static Bool Material_ParseCodeConstantSource_r(const char **text, const ShaderConstantRouting *routing,
    int offset, const CodeConstantSource *sources, MaterialShaderArgument *argument);
static Bool Material_ParseConstantSource(const char **text, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument);

static bool Material_FindCachedShaderText(const char *name, const char **text, int *textSize)
{
    int top;
    int bot;
    int mid;
    int cmp;

    bot = 0;
    top = mtlLoadGlob.cachedCount - 1;
    while (bot <= top)
    {
        mid = (bot + top) >> 1;
        cmp = stricmp(name, mtlLoadGlob.cached[mid].name);
        if (!cmp)
        {
            const GfxCachedShaderText *cached = &mtlLoadGlob.cached[mid];
            *textSize = cached->textSize;
            *text = cached->text;
            return 1;
        }
        if (cmp < 0)
            top = mid - 1;
        else
            bot = mid + 1;
    }
    return 0;
}

HRESULT IncludeClass::Open(D3DXINCLUDE_TYPE includeType, LPCSTR filename, LPCVOID parentData,
    LPCVOID *data, UINT *byteCount)
{
    if (Material_FindCachedShaderText(filename, (const char **)data, (int *)byteCount))
        return 0;
    return !Material_FindCachedShaderText(va("lib/%s", filename),
        (const char **)data, (int *)byteCount);
}

// Retail 10018310: cached include text is borrowed, so Close does not free it.
HRESULT IncludeClass::Close(LPCVOID data)
{
    return 0;
}

// 10018320: uncalled empty stub, name unconfirmed.
void Material_Stub10018320()
{
}

// 10018330: static helper emitted with register args (add eax, ecx; ret), inlined at call sites.
static const void *Material_Stub10018330(const void *base, unsigned int offset)
{
    return (const byte *)base + offset;
}































































































































































































































































































































































































































































// Retail 10018340 (7 B); name from KisakCOD.
static Bool Material_UsingTechnique(int techType)
{
    assert( techType >= 0 && techType < TECHNIQUE_COUNT );
    return g_useTechnique[techType];
}

static Bool Material_MatchToken(const char **text, const char *match)
{
    if (Com_MatchToken(text, match, 1))
        return 1;
    return 0;
}

// PINNED10018370: exact bracketed index, not a range or an optional suffix.
static Bool Material_ParseIndex(const char **text, int expected)
{
    if (!Com_MatchToken(text, "[", 1))
        return 0;
    int index = Com_ParseInt(text);
    if (index != expected)
    {
        Com_ScriptWarning("expected %i, found %i instead\n", expected, index);
        return 0;
    }
    return Com_MatchToken(text, "]", 1) != 0;
}

// PINNED100183c0: the name and bracketed index are both mandatory.
static Bool Material_ParseNamedIndex(const char **text, const char *name, int expected)
{
    if (!Com_MatchToken(text, name, 1))
        return 0;
    return Material_ParseIndex(text, expected);
}

// Names of the split helpers are unconfirmed; PC 1.0 addresses are pinned.
static const MtlStateMapBitName *Material_ParseValueForState(const char **text,
    const MtlStateMapBitName *bitNames)
{
    const char *token = Com_Parse(text);
    int index;
    for (index = 0; bitNames[index].name; ++index)
    {
        if (!strcmp(token, bitNames[index].name))
            return &bitNames[index];
    }
    Com_ScriptWarning("%s is not a valid state value\n", token);
    return 0;
}




















// Bool conversion is pinned at 100185d4; the helper name is supported by KisakCOD.
static MtlParseSuccess Material_ParseRuleSetConditionTest(const char **text, const char *token,
    MaterialStateMapRule *rule)
{
    int sourceIndex;
    int stateBitsIndex;
    const MtlStateMapBitName *value;

    for (sourceIndex = 0; s_stateMapSrcBitGroup[sourceIndex].name; ++sourceIndex)
    {
        if (!strcmp(token, s_stateMapSrcBitGroup[sourceIndex].name))
        {
            if (!Com_MatchToken(text, "==", 1))
                return MTL_PARSE_ERROR;
            value = Material_ParseValueForState(text, s_stateMapSrcBitGroup[sourceIndex].bitNames);
            if (!value)
                return MTL_PARSE_ERROR;
            for (stateBitsIndex = 0; !s_stateMapSrcBitGroup[sourceIndex].stateBitsMask[stateBitsIndex]; )
            {
                ++stateBitsIndex;
                assertMsg( stateBitsIndex < DXS_ARRAY_SIZE, s_stateMapSrcBitGroup[sourceIndex].name );
            }
            rule->stateBitsMask[stateBitsIndex] |= s_stateMapSrcBitGroup[sourceIndex].stateBitsMask[stateBitsIndex];
            rule->stateBitsValue[stateBitsIndex] |= value->bits;
            return MTL_PARSE_SUCCESS;
        }
    }
    return MTL_PARSE_NO_MATCH;
}
static MtlParseSuccess Material_ParseRuleSetCondition(const char **text, const char *token, MaterialStateMapRule *rule)
{
    MtlParseSuccess result;
    sanityInt( rule->stateBitsMask[0] == 0, rule->stateBitsMask[0] );
    sanityInt( rule->stateBitsMask[1] == 0, rule->stateBitsMask[1] );
    sanityInt( rule->stateBitsValue[0] == 0, rule->stateBitsValue[0] );
    sanityInt( rule->stateBitsValue[1] == 0, rule->stateBitsValue[1] );
    if (!strcmp(token, "default"))
        return Material_MatchToken(text, ":") ? MTL_PARSE_SUCCESS : MTL_PARSE_ERROR;
    result = Material_ParseRuleSetConditionTest(text, token, rule);
    if (result == MTL_PARSE_SUCCESS)
        do
        {
            token = Com_Parse(text);
            if (!strcmp(token, ":"))
                return MTL_PARSE_SUCCESS;
            if (!strcmp(token, "&&"))
            {
                token = Com_Parse(text);
                result = Material_ParseRuleSetConditionTest(text, token, rule);
                if (result != MTL_PARSE_SUCCESS)
                {
                    if (result == MTL_PARSE_NO_MATCH)
                        Com_ScriptWarning("failed parsing conditional after '&&'\n");
                    return MTL_PARSE_ERROR;
                }
            }
            else
            {
                Com_ScriptWarning("expected ':' or '&&', found '%s'\n", token);
                return MTL_PARSE_ERROR;
            }
        } while (result == MTL_PARSE_SUCCESS);
    return result;
}

static Bool Material_ParseRuleSetValue(const char **text, const char *token,
    const MtlStateMapBitGroup *stateSet, MaterialStateMapRule *rule)
{
    const MtlStateMapBitName *value;
    int groupIndex;
    int stateBitsIndex;
    sanityInt( rule->stateBitsClear[0] == 0, rule->stateBitsClear[0] );
    sanityInt( rule->stateBitsClear[1] == 0, rule->stateBitsClear[1] );
    sanityInt( rule->stateBitsSet[0] == 0, rule->stateBitsSet[0] );
    sanityInt( rule->stateBitsSet[1] == 0, rule->stateBitsSet[1] );
    if (!strcmp(token, "passthrough"))
        return Material_MatchToken(text, ";");
    Com_UngetToken();
    groupIndex = 0;
    for (;;)
    {
        value = Material_ParseValueForState(text, stateSet[groupIndex].bitNames);
        if (!value)
            return 0;
        for (stateBitsIndex = 0; !stateSet[groupIndex].stateBitsMask[stateBitsIndex]; )
        {
            ++stateBitsIndex;










            assertMsg( stateBitsIndex < DXS_ARRAY_SIZE, stateSet[groupIndex].name );
        }
        rule->stateBitsSet[stateBitsIndex] |= value->bits;
        rule->stateBitsClear[stateBitsIndex] |= stateSet[groupIndex].stateBitsMask[stateBitsIndex];
        ++groupIndex;
        if (!stateSet[groupIndex].name)
            return Material_MatchToken(text, ";");
        if (!Com_MatchToken(text, ",", 1))
            return 0;
    }
}

static MaterialStateMapRuleSet *Material_AssembleRuleSet(int count,
    const MaterialStateMapRule *rules)
{
    MaterialStateMapRuleSet *ruleSet;
    int index;
    ruleSet = (MaterialStateMapRuleSet *)Material_Alloc(4 + count * sizeof(MaterialStateMapRule));
    ruleSet->ruleCount = count;
    Com_Memcpy(ruleSet->rules, rules, count * sizeof(MaterialStateMapRule));
    for (index = 0; index < count; ++index)
    {
        ruleSet->rules[index].stateBitsClear[0] = ~ruleSet->rules[index].stateBitsClear[0];
        ruleSet->rules[index].stateBitsClear[1] = ~ruleSet->rules[index].stateBitsClear[1];
    }
    return ruleSet;
}

static Bool Material_ParseRuleSet(const char **text, const char *name,
    const MtlStateMapBitGroup *stateSet, const MaterialStateMapRuleSet **ruleSet)
{
    MaterialStateMapRule rules[257];
    int firstRule;
    int ruleCount;
    MtlParseSuccess result;
    int index;
    const char *token;

    if (!Com_MatchToken(text, name, 1))
        return 0;
    if (!Com_MatchToken(text, "{", 1))
        return 0;
    memset(rules, 0, sizeof(rules));
    firstRule = 0;
    ruleCount = 0;
    while (ruleCount <= 256)
    {
        token = Com_Parse(text);
        if (*token == '}')
        {
            if (!ruleCount)
            {
                Com_ScriptWarning("no entries for state %s: you may want to do 'default: passthrough;'\n", name);
                return 0;
            }
            if (firstRule != ruleCount)
            {
                Com_ScriptWarning("missing value for state %s\n", name);
                return 0;
            }
            *ruleSet = Material_AssembleRuleSet(ruleCount, rules);
            return 1;
        }
        result = Material_ParseRuleSetCondition(text, token, &rules[ruleCount]);
        if (!result)
        {
            ++ruleCount;
        }
        else
        {
            if (result == MTL_PARSE_ERROR)
                return 0;
            if (firstRule == ruleCount)
            {
                Com_ScriptWarning("missing rule condition for state %s\n", name);
                return 0;
            }
            if (!Material_ParseRuleSetValue(text, token, stateSet, &rules[firstRule]))
                return 0;
            for (index = firstRule + 1; index < ruleCount; ++index)
            {
                memcpy(rules[index].stateBitsSet, rules[firstRule].stateBitsSet,
                    sizeof(rules[index].stateBitsSet));
                memcpy(rules[index].stateBitsClear, rules[firstRule].stateBitsClear,
                    sizeof(rules[index].stateBitsClear));
            }
            firstRule = ruleCount;
        }
    }
    Com_ScriptWarning("state %s has more than %i rules\n", name, 256);
    return 0;
}



static void Material_FixupRgbBlend(MaterialStateMapRuleSet *ruleSet)
{
    int index;
    MaterialStateMapRule *rule;
    int blendOp;
    if (dx.hasBlendOp)
        return;
    rule = ruleSet->rules;
    for (index = 0; index < ruleSet->ruleCount; ++index, ++rule)
    {
        if (rule->stateBitsClear[0] & 0x700)
        {
            blendOp = (rule->stateBitsSet[0] >> 8) & 7;
            if (blendOp != 1 && blendOp != 0)
            {
                rule->stateBitsClear[0] |= 0x7ff;
                rule->stateBitsSet[0] = (rule->stateBitsSet[0] & 0xfffff911) | 0x111;
            }
        }
    }
}

static void Material_FixupAlphaBlend(MaterialStateMapRuleSet *ruleSet)
{
    int index;
    MaterialStateMapRule *rule;
    int blendOp;
    if (!dx.hasSeparateAlphaBlend)
    {
        unsigned int clearBits = ruleSet->rules[0].stateBitsClear[0] | 0x7ff0000;
        unsigned int setBits = (ruleSet->rules[0].stateBitsSet[0] & 0xf812ffff) | 0x120000;
        ruleSet->rules[0].stateBitsClear[0] = clearBits;
        ruleSet->rules[0].stateBitsMask[0] = 0;
        ruleSet->rules[0].stateBitsMask[1] = 0;
        ruleSet->rules[0].stateBitsValue[0] = 0;
        ruleSet->rules[0].stateBitsValue[1] = 0;
        ruleSet->ruleCount = 1;
        ruleSet->rules[0].stateBitsSet[0] = setBits;
    }
    else
    {
        if (dx.hasBlendOp)
            return;
        rule = ruleSet->rules;
        for (index = 0; index < ruleSet->ruleCount; ++index, ++rule)
        {
            if (rule->stateBitsClear[0] & 0x7000000)
            {
                blendOp = (rule->stateBitsSet[0] >> 24) & 7;
                if (blendOp != 1 && blendOp != 0)
                {
                    rule->stateBitsClear[0] |= 0x7ff0000;
                    rule->stateBitsSet[0] = (rule->stateBitsSet[0] & 0xf911ffff) | 0x1110000;
                }
            }
        }
    }
}

static Bool Material_ParseStateMap(const char **text, MaterialStateMap *stateMap)
{
    if (!Material_ParseRuleSet(text, "alphaTest", s_stateMapDstAlphaTestBitGroup, &stateMap->ruleSet[0]))
        return 0;
    if (!Material_ParseRuleSet(text, "blendFunc", s_stateMapDstBlendFuncRgbBitGroup, &stateMap->ruleSet[1]))
        return 0;
    Material_FixupRgbBlend((MaterialStateMapRuleSet *)stateMap->ruleSet[1]);
    if (!Material_ParseRuleSet(text, "separateAlphaBlendFunc", s_stateMapDstBlendFuncAlphaBitGroup, &stateMap->ruleSet[2]))
        return 0;
    Material_FixupAlphaBlend((MaterialStateMapRuleSet *)stateMap->ruleSet[2]);
    if (!Material_ParseRuleSet(text, "cullFace", s_stateMapDstCullFaceBitGroup, &stateMap->ruleSet[3]))
        return 0;
    if (!Material_ParseRuleSet(text, "depthTest", s_stateMapDstDepthTestBitGroup, &stateMap->ruleSet[4]))
        return 0;
    if (!Material_ParseRuleSet(text, "depthWrite", s_stateMapDstDepthWriteBitGroup, &stateMap->ruleSet[5]))
        return 0;
    if (!Material_ParseRuleSet(text, "colorWrite", s_stateMapDstColorWriteBitGroup, &stateMap->ruleSet[6]))
        return 0;
    if (!Material_ParseRuleSet(text, "fog", s_stateMapDstFogBitGroup, &stateMap->ruleSet[7]))
        return 0;
    if (!Material_ParseRuleSet(text, "polygonOffset", s_stateMapDstPolygonOffsetBitGroup, &stateMap->ruleSet[8]))
        return 0;
    if (!Material_ParseRuleSet(text, "stencil", s_stateMapDstStencilBitGroup, &stateMap->ruleSet[9]))
        return 0;
    return Material_ParseRuleSet(text, "wireframe", s_stateMapDstWireframeBitGroup, &stateMap->ruleSet[10]) != 0;
}

static MaterialStateMap *Material_LoadStateMap(const char *name)
{
    char path[64];
    void *fileData;
    const char *text;
    MaterialStateMap *stateMap;
    int nameSize;
    Com_sprintf(path, sizeof(path), "materials/statemaps/%s.sm", name);
    if (FS_ReadFile(path, &fileData) < 0)
    {
        Com_ScriptWarning("Couldn't open statemap '%s'\n", path);
        return 0;
    }
    text = (const char *)fileData;
    Com_BeginParseSession(path);
    Com_SetScriptWarningPrefix("^1ERROR: ");
    Com_SetSpaceDelimited(0);
    nameSize = strlen(name) + 1;
    stateMap = (MaterialStateMap *)Material_Alloc(sizeof(MaterialStateMap) + nameSize);
    stateMap->name = (const char *)(stateMap + 1);
    memcpy(stateMap + 1, name, nameSize);
    if (!Material_ParseStateMap(&text, stateMap))
        stateMap = 0;
    Com_EndParseSession();
    FS_FreeFile(fileData);
    return stateMap;
}

// Descriptive name; PINNED10018e80 loads only cache misses and never caches failures.
static MaterialStateMap *Material_RegisterStateMap(const char *name)
{
    MaterialStateMap *stateMap = Material_FindStateMap(name);
    if (stateMap)
        return stateMap;
    stateMap = Material_LoadStateMap(name);
    if (!stateMap)
        return 0;
    Material_SetStateMap(name, stateMap);
    return stateMap;
}

// PINNED10018ee0: malformed names leave the output untouched; failed loads clear it.
static Bool Material_LoadPassStateMap(const char **text, MaterialStateMap **stateMap)
{
    if (!Com_MatchToken(text, "stateMap", 1))
        return 0;
    const char *name = Com_Parse(text);
    if (!name[0] || name[0] == ';')
    {
        Com_ScriptWarning("missing stateMap filename\n");
        return 0;
    }
    *stateMap = Material_RegisterStateMap(name);
    if (!*stateMap)
        return 0;
    return Com_MatchToken(text, ";", 1) != 0;
}

// Retail 10018f90: out-of-range indices warn but still parse the closing bracket.
static Bool Material_ParseStreamIndex(const char **text, int count, int *index)
{
    if (!Com_MatchToken(text, "[", 1))
        return 0;
    *index = Com_ParseInt(text);
    if (*index < 0 || *index >= count)
        Com_ScriptWarning("index '%i' is not in the range [0, %i]\n", *index, count - 1);
    return Com_MatchToken(text, "]", 1) != 0;
}

// Retail 10018ff0: destination indices narrow to bytes after warning-only bounds.
static Bool Material_StreamDestForName(const char **text, const char *name, byte *destination)
{
    if (!strcmp(name, "position"))
        *destination = 0;
    else if (!strcmp(name, "normal"))
        *destination = 1;
    else if (!strcmp(name, "color"))
    {
        int index;
        if (!Material_ParseStreamIndex(text, 2, &index))
            return 0;
        *destination = (byte)index + 2;
    }
    else if (!strcmp(name, "texcoord"))
    {
        int index;
        if (!Material_ParseStreamIndex(text, 8, &index))
            return 0;
        *destination = (byte)index + 4;
    }
    else
    {
        Com_ScriptWarning("unknown stream destination '%s'\n", name);
        return 0;
    }
    return 1;
}

// Retail 100190c0: tangent/binormal source codes are6/5; texcoord starts at3.
static Bool Material_StreamSourceForName(const char **text, const char *name, byte *source)
{
    if (!strcmp(name, "position"))
        *source = 0;
    else if (!strcmp(name, "normal"))
        *source = 1;
    else if (!strcmp(name, "tangent"))
        *source = 6;
    else if (!strcmp(name, "binormal"))
        *source = 5;
    else if (!strcmp(name, "color"))
        *source = 2;
    else if (!strcmp(name, "texcoord"))
    {
        int index;
        if (!Material_ParseStreamIndex(text, 2, &index))
            return 0;
        *source = (byte)index + 3;
    }
    else
    {
        Com_ScriptWarning("unknown stream source '%s'\n", name);
        return 0;
    }
    return 1;
}

// Retail 100191a0: sorted two-byte routes; the sixteenth mapping is rejected.
static Bool Material_LoadPassVertexDecl(const char **text, MaterialPassDx9 *pass)
{
    MaterialStreamRouting routing[16];
    unsigned int count;
    Bool existing;
    byte destination;
    byte source;
    for (count = 0; count < 16; )
    {
        const char *token = Com_Parse(text);
        if (strcmp(token, "vertex"))
        {
            Com_UngetToken();
            pass->vertexDecl = Material_AllocVertexDecl(routing, count, &existing);
            if (!existing)
                Material_BuildVertexDecls(&pass->vertexDecl);
            return 1;
        }
        if (!Com_MatchToken(text, ".", 1)
            || !Material_StreamDestForName(text, Com_Parse(text), &destination)
            || !Com_MatchToken(text, "=", 1) || !Com_MatchToken(text, "code", 1)
            || !Com_MatchToken(text, ".", 1)
            || !Material_StreamSourceForName(text, Com_Parse(text), &source)
            || !Com_MatchToken(text, ";", 1))
            return 0;
        int index;
        for (index = count;
            index > 0
            && routing[index - 1].source >= source
            && (routing[index - 1].source != source || routing[index - 1].dest >= destination);
            --index)
        {
            routing[index] = routing[index - 1];
        }
        routing[index].source = source;
        routing[index].dest = destination;
        if (++count >= 16)
        {
            Com_ScriptWarning("More than %i vertex mappings\n", count);
            return 0;
        }
    }
    return 0;
}

// Retail 100193f0 (3 B); name from KisakCOD.
static const char *BufferOffset(const char *buffer, int offset)
{
    return buffer + offset;
}

// Retail 10019400: constant names are offsets relative to the serialized table.
static unsigned int Material_FindShaderConstant(const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *table, const D3DXSHADER_CONSTANTINFO *info, const char *name)
{
    for (unsigned int index = 0; index < table->Constants; ++index)
        if (!strcmp(BufferOffset((const char *)table, info[index].Name), name))
            return index;
    printf("*WARNING*: constant '%s' is not used by shader '%s'\n", name, shaderName);
    return ~0u;
}

// Retail 10019480: leave the offset untouched on every parse/range failure.
static Bool Material_ParseArrayOffset(const char **text, int arrayCount, int stride, int *offset)
{
    if (!Com_MatchToken(text, "[", 1))
        return 0;
    int index = Com_ParseInt(text);
    if (index < 0 || index >= arrayCount)
    {
        Com_ScriptWarning("array index must be in range [0, %i]\n", arrayCount - 1);
        return 0;
    }
    if (!Com_MatchToken(text, "]", 1))
        return 0;
    *offset = index * stride;
    return 1;
}















































































static Bool Material_CodeSamplerSource_r(const char **text, int offset,
    const CodeSamplerSource *sourceTable, MaterialShaderArgument *arg)
{
    const char *token;
    int sourceIndex;
    int arrayOffset;
    assert( text );
    assert( sourceTable );
    if (!Com_MatchToken(text, ".", 1))
        return 0;
    token = Com_Parse(text);
    for (sourceIndex = 0; sourceTable[sourceIndex].name; ++sourceIndex)
    {
    if (strcmp(token, sourceTable[sourceIndex].name))
        continue;
    if (sourceTable[sourceIndex].arrayCount)
    {
        if (!Material_ParseArrayOffset(text, sourceTable[sourceIndex].arrayCount, sourceTable[sourceIndex].arrayStride, &arrayOffset))
            return 0;
        offset += arrayOffset;
    }
    if (sourceTable[sourceIndex].subtable)
        return Material_CodeSamplerSource_r(text, offset, sourceTable[sourceIndex].subtable, arg);
    arg->u.codeSampler = sourceTable[sourceIndex].source + offset;
    return 1;
    }
    Com_ScriptWarning("unknown sampler source '%s'\n", token);
    return 0;
}

// Retail 10019620: material names are interned; code samplers traverse typed tables.
static Bool Material_ParseSamplerSource(const char **text, MaterialShaderArgument *argument)
{
    const char *token = Com_Parse(text);
    if (!strcmp(token, "sampler"))
    {
        argument->type = 3;
        return Material_CodeSamplerSource_r(text, 0, s_codeSamplers, argument);
    }
    if (!strcmp(token, "material"))
    {
        if (!Com_MatchToken(text, ".", 1))
            return 0;
        const char *name = Com_Parse(text);
        argument->type = 4;
        argument->u.name = Material_RegisterString(name);
        return argument->u.name ? 1 : 0;
    }
    Com_ScriptWarning("expected 'sampler' or 'material', found '%s' instead\n", token);
    return 0;
}










// Retail 10019700: array and subtable entries are not scalar sampler sources.
Bool Material_DefaultSamplerSourceFromTable(const char *constantName, const CodeSamplerSource *sourceTable,
    MaterialShaderArgument *arg)
{
    int sourceIndex;
    assert( constantName );
    assert( sourceTable );
    assert( arg );
    for (sourceIndex = 0; sourceTable[sourceIndex].name; ++sourceIndex)
    {
        if (sourceTable[sourceIndex].subtable || sourceTable[sourceIndex].arrayCount)
            continue;
        if (!strcmp(constantName, sourceTable[sourceIndex].name))
        {
            arg->u.codeSampler = sourceTable[sourceIndex].source;
            return 1;
        }
    }
    return 0;
}

// Retail 10019780 (30 B); name from KisakCOD.
static Bool Material_DefaultSamplerSource(const char *name, MaterialShaderArgument *argument)
{
    argument->type = 3;
    return Material_DefaultSamplerSourceFromTable(name, s_defaultCodeSamplers, argument) != 0;
}

static Bool Material_ParseVector(const char **text, int elemCount, float *vector)
{
    int index;
    const char *token;

    if (!Com_MatchToken(text, "(", 1))
        return 0;
    index = 0;
    for (;;)
    {
        vector[index] = Com_ParseFloat(text);
        if (++index == elemCount)
            return Com_MatchToken(text, ")", 1) != 0;
        if (!Com_MatchToken(text, ",", 1))
            return 0;
    }
}









// Retail 100198c0: recognized types return success even when value parsing fails.
static Bool Material_ParseLiteral(const char **text, const char *token, float *literal)
{
    assert( text );
    assert( token );
    assert( literal );
    literal[0] = 0.0f; literal[1] = 0.0f; literal[2] = 0.0f; literal[3] = 1.0f;
    if (!strcmp(token, "float1"))
    {
        Material_ParseVector(text, 1, literal);
        return 1;
    }
    if (!strcmp(token, "float2"))
    {
        Material_ParseVector(text, 2, literal);
        return 1;
    }
    if (!strcmp(token, "float3"))
    {
        Material_ParseVector(text, 3, literal);
        return 1;
    }
    if (!strcmp(token, "float4"))
    {
        Material_ParseVector(text, 4, literal);
        return 1;
    }
    return 0;
}
static Bool Material_ParseConstantArrayOffset(const char **text, const ShaderConstantRouting *routing, const CodeConstantSource *sourceTableEntry, int *offset)
{
    const char *token;
    int index;
    int endingIndex, expectedEnd;
    token = Com_Parse(text);
    if (token[0] != '[')
    {
        Com_UngetToken();
        if (routing->elemCount > sourceTableEntry->arrayCount)
        {
            Com_ScriptWarning("code constant '%s' has only %i members, but %i were requested\n", sourceTableEntry->name, sourceTableEntry->arrayCount, routing->elemCount);
            return 0;
        }
        *offset = 0;
        return 1;
    }
    index = Com_ParseInt(text);
    if (index < 0 || index >= sourceTableEntry->arrayCount)
    {
        Com_ScriptWarning("index %i is not in the range [0, %i]\n", index, sourceTableEntry->arrayCount - 1);
        return 0;
    }
    sanityInt( sourceTableEntry->arrayStride == 1, sourceTableEntry->arrayStride );
    *offset = index;
    if (routing->elemCount > 1)
    {
        if (!Com_MatchToken(text, ",", 1)) return 0;
        endingIndex = Com_ParseInt(text);
        expectedEnd = index + routing->elemCount - 1;
        if (endingIndex != expectedEnd)
        {
            Com_ScriptWarning("ending index %i should be %i instead\n", endingIndex, expectedEnd); return 0;
        }
    }
    return Material_MatchToken(text, "]");
}





static Bool Material_ParseCodeConstantSource_r(const char **text, const ShaderConstantRouting *routing, int offset, const CodeConstantSource *sourceTable, MaterialShaderArgument *arg)
{
    const char *token;
    int sourceIndex;
    int arrayOffset;
    int source;
    int row;
    assert( text );
    assert( routing );
    assert( sourceTable );
    if (!Com_MatchToken(text, ".", 1))
        return 0;
    token = Com_Parse(text);
    for (sourceIndex = 0; sourceTable[sourceIndex].name; ++sourceIndex)
    {
    if (strcmp(token, sourceTable[sourceIndex].name)) continue;
    if (sourceTable[sourceIndex].arrayCount)
    {




        assertMsg( sourceTable[sourceIndex].subtable || (sourceTable[sourceIndex].source < CONST_SRC_FIRST_MATRIX && sourceTable[sourceIndex].arrayStride == 1), sourceTable[sourceIndex].name );
        if (!sourceTable[sourceIndex].subtable && routing->elemCount > 1)
        {
            if (!Material_ParseConstantArrayOffset(text, routing, &sourceTable[sourceIndex], &arrayOffset))
                return 0;
        }
        else
        {
            if (!Material_ParseArrayOffset(text, sourceTable[sourceIndex].arrayCount, sourceTable[sourceIndex].arrayStride, &arrayOffset))
                return 0;
        }
        offset += arrayOffset;
    }
    if (sourceTable[sourceIndex].subtable)
        return Material_ParseCodeConstantSource_r(text, routing, offset, sourceTable[sourceIndex].subtable, arg);
    source = sourceTable[sourceIndex].source + offset;
    if (source < CONST_SRC_FIRST_MATRIX)
    {
        arg->u.codeConst.index = (unsigned short)source;
        arg->u.codeConst.firstRow = 0;
        arg->u.codeConst.rowCount = routing->elemCount;
        return 1;
    }
    if (routing->typeInfo->Class == D3DXPC_MATRIX_COLUMNS)
        source ^= 2;
    token = Com_Parse(text);
    if (token[0] == ';')
    {
        Com_UngetToken();
        arg->u.codeConst.index = (unsigned short)source;
        arg->u.codeConst.firstRow = 0;
        arg->u.codeConst.rowCount = (byte)routing->constantInfo->RegisterCount;




        assertInt( arg->u.codeConst.rowCount >= 1 && arg->u.codeConst.rowCount <= 4, arg->u.codeConst.rowCount );
        return 1;
    }
    if (token[0] == '[')
    {
        arg->u.codeConst.index = (unsigned short)source;
        row = Com_ParseInt(text);
        if (row < 0 || row > 3)
        {
            Com_ScriptWarning("row index %i should be in the range [0, 3]\n", row);
            return 0;
        }
        arg->u.codeConst.firstRow = (byte)row;
        arg->u.codeConst.rowCount = 1;
        return Material_MatchToken(text, "]");
    }
    Com_ScriptWarning("expected ';' or '[', found '%s' instead\n", token);
    return 0;
    }
    Com_ScriptWarning("unknown constant source '%s'\n", token);
    return 0;
}

// Retail 10019ca0: retain the original misleading diagnostic on unknown tokens.
static Bool Material_ParseConstantSource(const char **text, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument)
{
    float literal[4];
    const char *token = Com_Parse(text);
    if (Material_ParseLiteral(text, token, literal))
    {
        if (routing->elemCount > 1)
        {
            Com_ScriptWarning("Each element of the array must be set to a float individually.\n");
            return 0;
        }
        argument->type = 0;
        argument->u.literalConst = Material_RegisterLiteral(literal);
        return argument->u.literalConst ? 1 : 0;
    }
    if (!strcmp(token, "constant"))
    {
        argument->type = 1;
        return Material_ParseCodeConstantSource_r(text, routing, 0, s_codeConsts, argument);
    }
    if (!strcmp(token, "material"))
    {
        if (routing->elemCount > 1)
        {
            Com_ScriptWarning("Each element of the array must be set to a material constant individually.\n");
            return 0;
        }
        if (!Com_MatchToken(text, ".", 1))
            return 0;
        const char *name = Com_Parse(text);
        argument->type = 2;
        argument->u.name = Material_RegisterString(name);
        return argument->u.name ? 1 : 0;
    }
    Com_ScriptWarning("expected 'sampler' or 'material', found '%s' instead\n", token);
    return 0;
}











// Retail 10019e10: array entries are allowed; only subtables are excluded.
Bool Material_DefaultConstantSourceFromTable(const char *constantName, const ShaderConstantRouting *routing,
    const CodeConstantSource *sourceTable, MaterialShaderArgument *arg)
{
    int sourceIndex;
    int source;

    for (sourceIndex = 0; sourceTable[sourceIndex].name; ++sourceIndex)
    {
        if (sourceTable[sourceIndex].subtable)
            continue;
        if (!strcmp(constantName, sourceTable[sourceIndex].name))
        {
            source = sourceTable[sourceIndex].source;
            if (source < CONST_SRC_FIRST_MATRIX)
            {
                arg->u.codeConst.index = (unsigned short)source;
                arg->u.codeConst.firstRow = 0;
                arg->u.codeConst.rowCount = routing->elemCount;
                return 1;
            }
            if (routing->typeInfo->Class == D3DXPC_MATRIX_COLUMNS)
                source ^= 2;
            arg->u.codeConst.index = (unsigned short)source;
            arg->u.codeConst.firstRow = 0;
            arg->u.codeConst.rowCount = (byte)routing->constantInfo->RegisterCount;
            assertInt( arg->u.codeConst.rowCount >= 1 && arg->u.codeConst.rowCount <= 4, arg->u.codeConst.rowCount );
            return 1;
        }
    }
    return 0;
}

// Retail 10019ed0: a failed lookup still sets the argument type.
static Bool Material_DefaultConstantSource(const char *name, const ShaderConstantRouting *routing,
    MaterialShaderArgument *argument)
{
    argument->type = 1;
    if (Material_DefaultConstantSourceFromTable(name, routing, s_codeConsts, argument))
        return true;
    return Material_DefaultConstantSourceFromTable(name, routing, s_defaultCodeConsts, argument) != 0;
}





// Retail 10019f10: the first index is narrowed before its range test.
static Bool Material_ParseShaderArgumentArray(const char **text, ShaderConstantRouting *routing)
{
    assertInt( routing->typeInfo->Class == D3DXPC_VECTOR, routing->typeInfo->Class );
    const char *token = Com_Parse(text);
    if (token[0] != '[')
    {
        Com_UngetToken();
        routing->firstElem = 0;
        routing->elemCount = (byte)((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Elements;
        return true;
    }
    routing->firstElem = (byte)Com_ParseInt(text);
    if (routing->firstElem < ((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Elements)
        goto parseRows;
    Com_ScriptWarning("row index '%i' is not in the range [0, %i]\n", routing->firstElem,
        ((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Elements - 1);
    return false;
parseRows:
    {
        token = Com_Parse(text);
        if (token[0] == ']')
        {
            routing->elemCount = 1;
            return true;
        }
        if (token[0] != ',')
        {
            Com_ScriptWarning("expected ',' or ']', found '%s' instead\n", token);
            return false;
        }
        int endingIndex = Com_ParseInt(text);
        if (endingIndex < routing->firstElem
            || endingIndex >= ((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Elements)
        {
            Com_ScriptWarning("end row index '%i' is not in the range [%i, %i]\n",
                endingIndex, routing->firstElem,
                ((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Elements - 1);
            return false;
        }
        routing->elemCount = (byte)(endingIndex - routing->firstElem + 1);
        return Com_MatchToken(text, "]", 1) != 0;
    }
}

// Retail 1001a030: sampler1D is not one of this build's supported types.
static Bool Material_ParseArgumentSource(const char **text, ShaderConstantRouting *routing,
    MaterialShaderArgument *argument)
{
    assert( routing );
    if (((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Class == 1)
    {
        if (!Material_ParseShaderArgumentArray(text, routing))
            return 0;
    }
    else
    {
        routing->firstElem = 0;
        routing->elemCount = 1;
    }
    if (!Com_MatchToken(text, "=", 1))
        return 0;
    switch (((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Type)
    {
    case 3:
        return Material_ParseConstantSource(text, routing, argument);
    case 10:
    case 12:
    case 13:
    case 14:
        return Material_ParseSamplerSource(text, argument);
    default:
        Com_ScriptWarning("unknown constant type '%i'\n", ((const D3DXSHADER_TYPEINFO *)routing->typeInfo)->Type);
        return 0;
    }
}






// Retail 1001a0e0: default sampler names use the separate alias table.
static Bool Material_DefaultArgumentSource(const char *constantName, ShaderConstantRouting *routing, MaterialShaderArgument *arg)
{
    Bool result;
    assert( routing );
    assert( arg );
    routing->firstElem = 0;
    if (routing->typeInfo->Class == D3DXPC_VECTOR)
        routing->elemCount = (byte)routing->typeInfo->Elements;
    else
        routing->elemCount = 1;
    switch (routing->typeInfo->Type)
    {
    case D3DXPT_FLOAT:
        result = Material_DefaultConstantSource(constantName, routing, arg);
        break;
    case D3DXPT_SAMPLER:
    case D3DXPT_SAMPLER2D:
    case D3DXPT_SAMPLER3D:
    case D3DXPT_SAMPLERCUBE:
        result = Material_DefaultSamplerSource(constantName, arg);
        break;
    default:
        return 0;
    }
    return result;
}

extern "C" void _ReadWriteBarrier();
#pragma intrinsic(_ReadWriteBarrier)
static Bool Material_ParseShaderArguments(const char **text, const char *shaderName,
    const D3DXSHADER_CONSTANTTABLE *constantTable, unsigned short *techFlags, MaterialShaderArgument *args)
{
    const D3DXSHADER_CONSTANTINFO *constantInfo;
    byte usedConstant[256];
    unsigned int usedCount;
    unsigned int index;
    const char *token;
    ShaderConstantRouting routing;

    assert( techFlags );
    assert( constantTable );
    constantInfo = (const D3DXSHADER_CONSTANTINFO *)Material_Stub10018330(constantTable, constantTable->ConstantInfo);
    memset(usedConstant, 0, constantTable->Constants);
    usedCount = 0;
    if (!Com_MatchToken(text, "{", 1))
        return 0;
    for (;;)
    {
        token = Com_Parse(text);
        if (!token[0])
        {
            Com_ScriptWarning("unexpected end-of-file\n");
            return 0;
        }
        if (token[0] == '}')
            break;
        index = Material_FindShaderConstant(shaderName, constantTable, constantInfo, token);
        if (index == ~0u)
        {
            Com_SetScriptWarningPrefix("^3WARNING: ");
            Com_ScriptWarning("'%s' is not defined by %s\n", token, shaderName);
            Com_SetScriptWarningPrefix("^1ERROR: ");
            if (!Com_MatchToken(text, "=", 1))
                return 0;
            Com_SkipRestOfLine(text);
            continue;
        }
        if (usedConstant[index])
        {
            Com_ScriptWarning("shader constant '%s' defined more than once for shader '%s'\n", token, shaderName);
            return 0;
        }
        usedConstant[index] = 1;
        routing.constantInfo = &constantInfo[index];
        routing.typeInfo = (const D3DXSHADER_TYPEINFO *)((const byte *)constantTable + constantInfo[index].TypeInfo);
        args[usedCount].dest = constantInfo[index].RegisterIndex;
        if (!Material_ParseArgumentSource(text, &routing, &args[usedCount]))
            return 0;
        if (!Com_MatchToken(text, ";", 1))
            return 0;
        if (args[usedCount].type == 3)
        {
            if (args[usedCount].u.codeSampler == 14)
                *techFlags |= 1;
            else if (args[usedCount].u.codeSampler == 15)
                *techFlags |= 2;
        }
        ++usedCount;
    }
    if (usedCount == constantTable->Constants)
        return 1;
    for (index = 0; index < constantTable->Constants; ++index)
    {
        if (!usedConstant[index])
        {
            routing.constantInfo = &constantInfo[index];
            routing.typeInfo = (const D3DXSHADER_TYPEINFO *)((const byte *)constantTable + constantInfo[index].TypeInfo);
            args[usedCount].dest = constantInfo[index].RegisterIndex;
            const char *name = (const char *)constantTable + constantInfo[index].Name;
            if (Material_DefaultArgumentSource(name, &routing, &args[usedCount]))
            {
                usedConstant[index] = 1;
                ++usedCount;
            }
        }
    }

    if (usedCount == constantTable->Constants)
        return 1;
    Com_ScriptWarning("Undefined shader constant(s) in %s\n", shaderName);
    for (index = 0; index < constantTable->Constants; ++index)
    {
        if (!usedConstant[index])
            Com_Printf("  %s\n", (const char *)constantTable + constantInfo[index].Name);
    }
    Com_Printf("%i constant(s) were undefined\n", constantTable->Constants - usedCount);
    return 0;
}
































static MaterialShader *Material_LoadShader(const char *name, int shaderType, int shaderVersion)
{
    IncludeClass include;
    D3DXMACRO defines[] = { { "PC", "" }, { 0, 0 } };
    char profile[16];
    char path[64];
    const char *entry;
    if (shaderType == MTL_VERTEX_SHADER)
    {
        Com_sprintf(profile, sizeof(profile), "vs_%i_%i", shaderVersion / 10, shaderVersion % 10);
        entry = "vs_main";
    }
    else
    {
        sanityInt( shaderType == MTL_PIXEL_SHADER, shaderType );
        Com_sprintf(profile, sizeof(profile), "ps_%i_%i", shaderVersion / 10, shaderVersion % 10);
        entry = "ps_main";
    }
    Com_sprintf(path, sizeof(path), "materials/shaders/%s", name);
    const char *text;
    int textSize;
    if (!Material_FindCachedShaderText(name, &text, &textSize))
    {
        Com_ScriptWarning("Shader '%s' wasn't preloaded\n", path);
        return 0;
    }
    ID3DXBuffer *code;
    ID3DXBuffer *messages;
    ID3DXConstantTable *constants;
    HRESULT result = D3DXCompileShader(text, textSize, defines, &include,
        entry, profile, 0, &code, &messages, &constants);
    __asm fnclex // retail clears FP exceptions inline here
    _controlfp(_PC_24, _MCW_PC);
    _controlfp(_MCW_EM, _MCW_EM);
    if (messages)
    {
        Com_Printf("compiler message(s) for %s:\n%s\n", path, messages->GetBufferPointer());
        messages->Release();
    }
    if (result < 0)
    {
        Com_ScriptWarning("%s compilation failed - %s\n", path, R_ErrorDescription(result));
        return 0;
    }
    if (!code)
    {
        if (constants)
            constants->Release();
        Com_ScriptWarning("%s compilation failed - NULL shader\n", path);
        return 0;
    }
    if (!constants)
    {
        code->Release();
        Com_ScriptWarning("%s compilation failed - NULL constants\n", path);
        return 0;
    }
    unsigned int outputSize = code->GetBufferSize();
    unsigned int nameSize = strlen(name) + 1;
    MaterialShader *mtlShader = (MaterialShader *)Material_Alloc(sizeof(MaterialShader) + outputSize + nameSize);
    mtlShader->program = (const DWORD *)(mtlShader + 1);
    mtlShader->name = (char *)(mtlShader + 1) + outputSize;
    memcpy((void *)mtlShader->name, name, nameSize);
    memcpy((void *)mtlShader->program, code->GetBufferPointer(), outputSize);
    mtlShader->programLen = (unsigned short)outputSize >> 2;

    assertInt( mtlShader->programLen == outputSize / sizeof( mtlShader->program[0] ), outputSize );
    mtlShader->shaderType = (byte)shaderType;
    mtlShader->shaderVersion = (byte)shaderVersion;
    if (!mtlShader->shaderType)
        result = dx.device->CreateVertexShader(mtlShader->program, &mtlShader->u.vs);
    else
    {




        sanityInt( shaderType == MTL_PIXEL_SHADER, shaderType );
        result = dx.device->CreatePixelShader(mtlShader->program, &mtlShader->u.ps);
    }
    if (result < 0)
    {
        Com_ScriptWarning("shader creation failed for %s %s %s: %s\n",
            path, profile, entry, R_ErrorDescription(result));
        return 0;
    }
    code->Release();
    constants->Release();
    return mtlShader;
}

// Name unconfirmed (KisakCOD splits it into Register{Vertex,Pixel}Shader). Retail 1001a7b0, 84 B.
static MaterialShader *Material_RegisterShader(const char *name, int shaderType, int shaderVersion)
{
    MaterialShader *shader = Material_FindShader(name, shaderType, shaderVersion);
    if (shader)
        return shader;
    shader = Material_LoadShader(name, shaderType, shaderVersion);
    if (!shader)
        return 0;
    Material_SetShader(name, shaderType, shaderVersion, shader);
    return shader;
}

// Retail 1001a810: PC does not clamp the requested shader version.
static MaterialShader *Material_LoadPassShader(const char **text, int shaderType)
{
    int version = I_fround(Com_ParseFloat(text) * 10.0f);
    const char *name = Com_Parse(text);
    return Material_RegisterShader(name, shaderType, version);
}












// Retail 1001a920: narrow Constants before allocation and release on both paths.
static Bool Material_SetPassShaderArguments(const char **text, const MaterialShader *shader,
    unsigned short *techFlags, unsigned short *argumentCount, MaterialShaderArgument **arguments)
{
    ID3DXConstantTable *constants;
    const D3DXSHADER_CONSTANTTABLE *constantTable;
    HRESULT hr;
    Bool success;
    hr = D3DXGetShaderConstantTable(shader->program, &constants);
    if (hr < 0)
    {
        Com_ScriptWarning("Couldn't get the constant table: %s (%08x)\n", R_ErrorDescription(hr), hr);
        return 0;
    }
    assert( constants );
    constantTable = (const D3DXSHADER_CONSTANTTABLE *)constants->GetBufferPointer();
    *argumentCount = (byte)constantTable->Constants;
    if (!*argumentCount)
    {
        *arguments = 0;
        success = Com_MatchToken(text, "{", 1) && Com_MatchToken(text, "}", 1);
    }
    else
    {
        *arguments = (MaterialShaderArgument *)Material_Alloc(*argumentCount * sizeof(MaterialShaderArgument));
        success = Material_ParseShaderArguments(text, shader->name, constantTable, techFlags, *arguments);
    }
    constants->Release();
    return success;
}

// Retail 1001aa00: publish the shader before parsing its arguments.
static Bool Material_LoadPassVertexShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags)
{
    if (!Com_MatchToken(text, "vertexShader", 1))
        return 0;
    MaterialShader *shader = Material_LoadPassShader(text, 0);
    if (!shader)
        return 0;
    pass->vertexShader = shader;
    return Material_SetPassShaderArguments(text, shader, techFlags, &pass->vertexArgCount, &pass->vertexArgs);
}

// Retail 1001aa50: pixel arguments have their own count and pointer fields.
static Bool Material_LoadPassPixelShader(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags)
{
    if (!Com_MatchToken(text, "pixelShader", 1))
        return 0;
    MaterialShader *shader = Material_LoadPassShader(text, 1);
    if (!shader)
        return 0;
    pass->pixelShader = shader;
    return Material_SetPassShaderArguments(text, shader, techFlags, &pass->pixelArgCount, &pass->pixelArgs);
}

// Retail 1001aaa0: state, declaration, vertex shader, then pixel shader.
static Bool Material_LoadPassDx9(const char **text, MaterialPassDx9 *pass, unsigned short *techFlags)
{
    if (!Material_LoadPassStateMap(text, &pass->stateMap))
        return 0;
    if (!Material_LoadPassVertexDecl(text, pass))
        return 0;
    if (!Material_LoadPassVertexShader(text, pass, techFlags))
        return 0;
    if (!Material_LoadPassPixelShader(text, pass, techFlags))
        return 0;
    return 1;
}






// These helper names describe the pinned1001aaf0--1001ad10 bodies.
static bool Material_ParseEmptyFunctionCall(const char **text)
{
    assert( text );
    if (!Com_MatchToken(text, "(", 1))
        return false;
    if (!Com_MatchToken(text, ")", 1))
        return false;
    if (!Com_MatchToken(text, ";", 1))
        return false;
    return true;
}




static void Material_SetPassOptionDx7(const PassOptionDx7 *option, MaterialPassDx7 *pass, Bool enabled)
{
    assert( option );
    assert( pass );
    *((byte *)pass + option->valueOffset) = enabled;
}



static void Material_InitPassOptionsDx7(MaterialPassDx7 *pass)
{
    int optionIndex;

    assert( pass );
    const PassOptionDx7 *option = s_passOptionsDx7;
    for (optionIndex = 0; optionIndex != 5; ++optionIndex, ++option)
        Material_SetPassOptionDx7(option, pass, 0);
}


static void Material_ParsePassOptionDx7(const char **text, MaterialPassDx7 *pass,
    Bool *outDone, Bool *outError)
{
    const char *token;
    int optionIndex;
    assert( text );
    assert( pass );
    assert( outDone );
    assert( !*outDone );
    assert( outError );
    assert( !*outError );
    token = Com_Parse(text);
    for (optionIndex = 0; optionIndex != 5; ++optionIndex)
    {
        if (!strcmp(s_passOptionsDx7[optionIndex].name, token))
        {
            if (!Material_ParseEmptyFunctionCall(text))
                *outError = 1;
            else
                Material_SetPassOptionDx7(&s_passOptionsDx7[optionIndex], pass, 1);



            sanity( !*outDone );
            return;
        }
    }
    *outDone = 1;

    sanity( !*outError );
    Com_UngetToken();
}


static int Material_LoadPassOptionsDx7(const char **text, MaterialPassDx7 *pass)
{
    Bool done;
    Bool error;

    assert( text );
    assert( pass );
    Material_InitPassOptionsDx7(pass);
    done = 0;
    error = 0;
    do
    {
        if (error)
            break;
        Material_ParsePassOptionDx7(text, pass, &done, &error);
    } while (!done);
    return !error;
}

// PINNED1001ad20: bind one named sampler without changing its destination field.
static Bool Material_LoadPassSamplerDx7(const char **text, int samplerIndex,
    MaterialShaderArgument *argument)
{
    Bool ok = Material_ParseNamedIndex(text, "texture", samplerIndex)
        && Com_MatchToken(text, "=", 1)
        && Material_ParseSamplerSource(text, argument);
    if (!ok)
        return 0;
    // stand-in: the repeated ok test keeps the ';' match out of line in the caller
    if (ok && !Com_MatchToken(text, ";", 1))
        return 0;
    return 1;
}

// PINNED1001ad80: modifiers survive subsequent syntax/source failures.
static Bool Material_ParseTextureArgumentDx7(const char **text, int samplerIndex, int *argument)
{
    *argument = 0;
    for (;;)
    {
        const char *token = Com_Parse(text);
        if (!strcmp(token, "complement"))
            *argument |= 8;
        else if (!strcmp(token, "alphaReplicate"))
            *argument |= 16;
        else if (!strcmp(token, "vertex"))
        {
            if (!Com_MatchToken(text, ".", 1) || !Com_MatchToken(text, "color", 1))
                return 0;
            *argument |= 2;
            return 1;
        }
        else if (!strcmp(token, "texture"))
        {
            if (!Material_ParseIndex(text, samplerIndex))
                return 0;
            *argument |= 5;
            return 1;
        }
        else if (!strcmp(token, "stage"))
        {
            if (!samplerIndex)
            {
                Com_ScriptWarning("'stage' is not valid for the first texture.  Use 'vertex.color' instead.\n");
                return 0;
            }
            if (!Material_ParseIndex(text, samplerIndex - 1))
                return 0;
            *argument |= 1;
            return 1;
        }
        else if (!strcmp(token, "constant"))
        {
            *argument |= 6;
            return 1;
        }
        else
        {
            Com_ScriptWarning("unknown texture function argument '%s'\n", token);
            return 0;
        }
    }
}

// PINNED1001af10: packed five-bit arguments start at bit10; prior bits survive.
static Bool Material_ParseTextureArgumentsDx7(const char **text, int samplerIndex,
    int argumentCount, int *stageBits)
{
    if (!Com_MatchToken(text, "(", 1))
        return 0;
    for (int index = 0; index < argumentCount; ++index)
    {
        int shift = 10 + 5 * index;
        if (shift != 10 && !Com_MatchToken(text, ",", 1))
            return 0;
        int argument;
        if (!Material_ParseTextureArgumentDx7(text, samplerIndex, &argument))
            return 0;
        *stageBits |= argument << shift;
    }
    return Com_MatchToken(text, ")", 1) != 0;
}

// PINNED1001afc0: recognized operators publish their bits before parsing arguments.
static Bool Material_ParseTextureFunctionDx7(const char **text, int samplerIndex,
    int validTest, int *stageBits)
{
    const char *token = Com_Parse(text);
    for (unsigned int index = 0; index < 21; ++index)
    {
        if (!strcmp(token, s_textureFuncsDx7[index].name))
        {
            if (!(validTest & s_textureFuncsDx7[index].valid))
            {
                Com_ScriptWarning("%s is only valid for %s", token, validTest == 1 ? "alpha" : "color");
                return 0;
            }
            *stageBits = s_textureFuncsDx7[index].enumerant;
            return Material_ParseTextureArgumentsDx7(text, samplerIndex,
                s_textureFuncsDx7[index].argCount, stageBits) != 0;
        }
    }
    Com_ScriptWarning("expected a texture function, found '%s' instead.\n", token);
    Com_Printf("Valid texture functions:.\n", token);
    unsigned int listIndex = 0;
    do
    {
        Com_Printf("  %s\n", s_textureFuncsDx7[listIndex].name);
        ++listIndex;
    } while (listIndex < 21);
    return 0;
}

// PINNED1001b100: the optional declaration recognizes only these two generators.
static Bool Material_LoadPassTexCoordDx7(const char **text, int samplerIndex, byte *generator)
{
    const char *token;

    *generator = 0;
    token = Com_Parse(text);
    if (strcmp(token, "texcoord"))
    {
        Com_UngetToken();
        return 1;
    }
    if (!Material_ParseIndex(text, samplerIndex))
        return 0;
    if (!Com_MatchToken(text, "=", 1))
        return 0;
    token = Com_Parse(text);
    if (!strcmp(token, "genEyeDirCoords"))
        *generator = 1;
    else if (!strcmp(token, "texScroll"))
        *generator = 2;
    else
    {
        Com_ScriptWarning("expected 'genEyeDirCoords', 'genEyeFacingDotCoords', or 'texScroll', found '%s' instead.\n", token);
        return 0;
    }
    if (!Com_MatchToken(text, "(", 1) || !Com_MatchToken(text, ")", 1))
        return 0;
    return Material_MatchToken(text, ";");
}

// PINNED1001b270: stage[index].name = function(...); is required in full.
static Bool Material_LoadPassTextureStateDx7(const char **text, int samplerIndex,
    const char *stateName, int validTest, int *stageBits)
{
    if (!Material_ParseNamedIndex(text, "stage", samplerIndex))
        return 0;
    if (!Com_MatchToken(text, ".", 1))
        return 0;
    if (!Com_MatchToken(text, stateName, 1))
        return 0;
    if (!Com_MatchToken(text, "=", 1))
        return 0;
    if (!Material_ParseTextureFunctionDx7(text, samplerIndex, validTest, stageBits))
        return 0;
    return Material_MatchToken(text, ";");
}

// Name unconfirmed. Retail 1001b300 (63 B), inlined into Material_LoadPassStagesDx7.
static Bool Material_LoadPassStageDx7(const char **text, int stageIndex, int *colorBits, int *alphaBits)
{
    *colorBits = 0;
    if (!Material_LoadPassTextureStateDx7(text, stageIndex, "rgb", 1, colorBits))
        return false;
    *alphaBits = 0;
    if (!Material_LoadPassTextureStateDx7(text, stageIndex, "a", 2, alphaBits))
        return false;
    return true;
}

// Name unconfirmed.
static bool Material_LoadPassStageSamplerDx7(const char **text, int samplerIndex, MaterialShaderArgument *argument)
{
    return Material_LoadPassSamplerDx7(text, samplerIndex, argument);
}

// PINNED1001b360: require one sampler, allow two, default unused slots to white.
static Bool Material_LoadPassSamplersDx7(const char **text, MaterialPassDx7 *pass)
{
    unsigned short samplerIndex = 0;
    const char *token;
    do
    {
        if (!Material_LoadPassStageSamplerDx7(text, samplerIndex, &pass->samplers[samplerIndex]))
            return 0;
        if (!Material_LoadPassTexCoordDx7(text, samplerIndex, &pass->genTexCoords[samplerIndex]))
            return 0;
        ++samplerIndex;
        if (samplerIndex == 2)
            break;
        token = Com_Parse(text);
        Bool another = strcmp(token, "texture") == 0;
        Com_UngetToken();
        if (!another)
            break;
    } while (1);
    for (; samplerIndex < 2; ++samplerIndex)
    {
        pass->samplers[samplerIndex].dest = samplerIndex;
        pass->samplers[samplerIndex].type = 3;
        pass->samplers[samplerIndex].u.codeSampler = 1;
        pass->genTexCoords[samplerIndex] = 0;
    }
    return 1;
}

// PINNED1001b670: one through eight RGB/alpha stage pairs, then zero-fill.
static Bool Material_LoadPassStagesDx7(const char **text, MaterialPassDx7 *pass)
{
    unsigned short stageIndex = 0;
    do
    {
        if (!Material_LoadPassStageDx7(text, stageIndex, &pass->colorStageBits[stageIndex],
                &pass->alphaStageBits[stageIndex]))
            return 0;
        ++stageIndex;
        if (stageIndex == 8)
            break;
        Bool another = Com_Parse(text)[0] != '}';
        Com_UngetToken();
        if (!another)
            break;
    } while (1);
    for (; stageIndex < 8; ++stageIndex)
    {
        pass->colorStageBits[stageIndex] = 0;
        pass->alphaStageBits[stageIndex] = 0;
    }
    return 1;
}

// PINNED1001b7c0: the surrounding technique owns the pass braces.
static Bool Material_LoadPassDx7(const char **text, MaterialPassDx7 *pass)
{
    if (!Material_LoadPassStateMap(text, &pass->stateMap))
        return 0;
    if (!(Bool)Material_LoadPassOptionsDx7(text, pass))
        return 0;
    if (!Material_LoadPassSamplersDx7(text, pass))
        return 0;
    if (!Material_LoadPassStagesDx7(text, pass))
        return 0;
    return 1;
}

// Retail 1001b810..1001ba62: four passes maximum; do not consume a fifth.
static MaterialTechnique *Material_LoadTechniqueDx9(const char *name)
{
    char path[64];
    void *fileData;
    Com_sprintf(path, sizeof(path), "materials/techniques/%s.tech", name);
    if (FS_ReadFile(path, &fileData) < 0)
    {
        Com_ScriptWarning("Couldn't open technique '%s'\n", path);
        return 0;
    }
    const char *text = (const char *)fileData;
    Com_BeginParseSession(path);
    Com_SetScriptWarningPrefix("^1ERROR: ");
    Com_SetSpaceDelimited(0);
    Bool error = 0;
    unsigned short flags = 0;
    unsigned short count;
    MaterialPassDx9 passes[4];
    for (count = 0; count < 4; ++count)
    {
        const char *token = Com_Parse(&text);
        if (!token[0])
            break;
        if (token[0] != '{')
        {
            Com_ScriptWarning("expected '{' but found '%s'\n", token);
            error = 1;
            break;
        }
        if (!Material_LoadPassDx9(&text, &passes[count], &flags))
        {
            error = 1;
            break;
        }
        if (!Material_MatchToken(&text, "}"))
        {
            error = 1;
            break;
        }
    }
    Com_EndParseSession();
    FS_FreeFile(fileData);
    if (error)
        return 0;
    if (!count)
    {
        Com_ScriptWarning("Technique '%s' has no passes.  The technique should be left blank in the techniqueset instead.\n", name);
        return 0;
    }
    int nameSize = strlen(name) + 1;
    int passSize = count * sizeof(MaterialPassDx9);
    MaterialTechnique *technique = (MaterialTechnique *)Material_Alloc(8 + passSize + nameSize);
    technique->name = (char *)&technique->passArray.dx9[count];
    memcpy((void *)technique->name, name, nameSize);
    technique->flags = flags;
    technique->passCount = count;
    memcpy(&technique->passArray, passes, passSize);
    return technique;
}

// Retail 1001ba70..1001bcb3: DX7 does not write technique->flags.
static MaterialTechnique *Material_LoadTechniqueDx7(const char *name)
{
    char path[64];
    void *fileData;
    Com_sprintf(path, sizeof(path), "materials_dx7/techniques/%s.tech", name);
    if (FS_ReadFile(path, &fileData) < 0)
    {
        Com_ScriptWarning("Couldn't open technique '%s'\n", path);
        return 0;
    }
    const char *text = (const char *)fileData;
    Com_BeginParseSession(path);
    Com_SetScriptWarningPrefix("^1ERROR: ");
    Com_SetSpaceDelimited(0);
    unsigned short count;
    MaterialPassDx7 passes[4];
    Bool error = 0;
    for (count = 0; count < 4; ++count)
    {
        const char *token = Com_Parse(&text);
        if (!token[0])
            break;
        if (token[0] != '{')
        {
            Com_ScriptWarning("expected '{' but found '%s'\n", token);
            error = 1;
            break;
        }
        if (!Material_LoadPassDx7(&text, &passes[count]))
        {
            error = 1;
            break;
        }
        if (!Material_MatchToken(&text, "}"))
        {
            error = 1;
            break;
        }
    }
    Com_EndParseSession();
    FS_FreeFile(fileData);
    if (error)
        return 0;
    if (!count)
    {
        Com_ScriptWarning("Technique '%s' has no passes.  The technique should be left blank in the techniqueset instead.\n", name);
        return 0;
    }
    int nameSize = strlen(name) + 1;
    int passSize = count * sizeof(MaterialPassDx7);
    MaterialTechnique *technique = (MaterialTechnique *)Material_Alloc(8 + passSize + nameSize);
    technique->name = (char *)&technique->passArray.dx7[count];
    memcpy((void *)technique->name, name, nameSize);
    technique->passCount = count;
    memcpy(&technique->passArray, passes, passSize);
    return technique;
}
















































































// Retail 1001bcc0 (97 B); KisakCOD (CoD4) name, inlined into Material_FinishLoadingInstance.
static bool Material_RegisterWaterImage(Material *material, MaterialWaterDef *water)
{
    water_t setup;

    assert( material );
    assert( water );
    setup.M = (unsigned short)water->textureWidth;
    setup.N = (unsigned short)water->textureWidth;
    setup.Lx = water->horizontalWorldLength;
    setup.Lz = water->verticalWorldLength;
    setup.gravity = 800.0f;
    setup.windvel = water->windSpeed;
    setup.winddir[0] = water->windDirection[0];
    setup.winddir[1] = water->windDirection[1];
    setup.amplitude = water->amplitude;
    setup.image = 0;
    water->map = R_LoadWaterSetup(&setup);
    return water->map != 0;
}















// Name unconfirmed. Retail 1001bd30 (64 B), uncalled in retail.
static bool Material_RegisterTextureImage(Material *material, byte semantic, GfxImage **image, int imageTrack)
{
    assert( image );
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7 && (semantic == 3 || semantic == 4))
    {
        *image = 0;
        return true;
    }
    const char *name = (const char *)material + (uintptr_t)*image;
    *image = Image_Register(name, semantic, imageTrack);
    return *image != 0;
}








// CoD4 name. Retail 1001bd70 (107 B), uncalled in retail.
static bool Material_FinishLoadingTexdef(Material *material, MaterialTextureDef *texdef, int imageTrack)
{
    assert( texdef );
    texdef->samplerState &= 0x8f;
    texdef->name = Material_RegisterString((const char *)material + (uintptr_t)texdef->name);
    if (texdef->semantic == 5)
    {
        texdef->u.water = (MaterialWaterDef *)((byte *)material + (uintptr_t)texdef->u.water);
        return Material_RegisterWaterImage(material, texdef->u.water);
    }
    return Material_RegisterTextureImage(material, texdef->semantic, &texdef->u.image, imageTrack);
}









// Retail 1001bde0: cached techniques bypass renderer selection and file loading.
static MaterialTechnique *Material_RegisterTechnique(const char *name)
{
    MaterialTechnique *technique;

    technique = Material_FindTechnique(name);
    if (technique)
        return technique;
    sanityInt( r_rendererInUse->current.integer == GFX_RENDERER_DX7 || r_rendererInUse->current.integer == GFX_RENDERER_DX9, r_rendererInUse->current.integer );
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
    {
        technique = Material_LoadTechniqueDx7(name);
        if (!technique)
            return 0;
    }
    else
    {
        technique = Material_LoadTechniqueDx9(name);
        if (!technique)
            return 0;
    }
    Material_SetTechnique(name, technique);
    return technique;
}

static int Material_TechniqueTypeForName(const char *name)
{
    const char *techniqueNames[34];
    unsigned int techniqueIndex;

    techniqueNames[0] = "\"depth prepass\"";
    techniqueNames[1] = "\"sky\"";
    techniqueNames[2] = "\"build floatz\"";
    techniqueNames[3] = "\"unlit no fog\"";
    techniqueNames[4] = "\"unlit linear fog\"";
    techniqueNames[5] = "\"unlit exp fog\"";
    techniqueNames[6] = "\"lightmap no fog\"";
    techniqueNames[7] = "\"lightmap linear fog\"";
    techniqueNames[8] = "\"lightmap exp fog\"";
    techniqueNames[9] = "\"lightprobe no fog\"";
    techniqueNames[10] = "\"lightprobe linear fog\"";
    techniqueNames[11] = "\"lightprobe exp fog\"";
    techniqueNames[12] = "\"lightprobe smodel no fog\"";
    techniqueNames[13] = "\"lightprobe smodel linear fog\"";
    techniqueNames[14] = "\"lightprobe smodel exp fog\"";
    techniqueNames[15] = "\"lightprobe smodel cached no fog\"";
    techniqueNames[16] = "\"lightprobe smodel cached linear fog\"";
    techniqueNames[17] = "\"lightprobe smodel cached exp fog\"";
    techniqueNames[18] = "\"pointlight no fog\"";
    techniqueNames[19] = "\"pointlight linear fog\"";
    techniqueNames[20] = "\"pointlight exp fog\"";
    techniqueNames[21] = "\"emissive no fog\"";
    techniqueNames[22] = "\"emissive linear fog\"";
    techniqueNames[23] = "\"emissive exp fog\"";
    techniqueNames[24] = "\"emissive feathered no fog\"";
    techniqueNames[25] = "\"emissive feathered linear fog\"";
    techniqueNames[26] = "\"emissive feathered exp fog\"";
    techniqueNames[27] = "\"fakelight normal\"";
    techniqueNames[28] = "\"fakelight view\"";
    techniqueNames[29] = "\"solid wireframe\"";
    techniqueNames[30] = "\"shaded wireframe\"";
    techniqueNames[31] = "\"shadowcookie caster\"";
    techniqueNames[32] = "\"shadowcookie receiver\"";
    techniqueNames[33] = "\"debug bumpmap\"";
    for (techniqueIndex = 0; techniqueIndex < 34; ++techniqueIndex)
    {
        if (!strcmp(name, techniqueNames[techniqueIndex]))
            return techniqueIndex;
    }
    return 34;
}

// Name unconfirmed. Retail 1001bff0 (22 B), inlined into Material_LoadTechniqueSet.
static const char *Material_TechniqueSetPathFormat()
{
    return r_rendererInUse->current.integer == 2
        ? "materials_dx7/techniquesets/%s.techset" : "materials/techniquesets/%s.techset";
}

// Retail 1001c010..1001c23b: grouped labels share one technique; inactive groups skip loading.
static MaterialTechniqueSet *Material_LoadTechniqueSet(const char *name)
{
    char path[64];
    void *fileData;
    Com_sprintf(path, sizeof(path), Material_TechniqueSetPathFormat(), name);
    if (FS_ReadFile(path, &fileData) < 0)
    {
        Com_Printf("^1ERROR: Couldn't open techniqueSet '%s'\n", path);
        return 0;
    }
    int nameSize = strlen(name) + 1;
    MaterialTechniqueSet *set = (MaterialTechniqueSet *)Material_Alloc(sizeof(MaterialTechniqueSet) + nameSize);
    set->name = (const char *)(set + 1);
    memcpy((void *)set->name, name, nameSize);
    const char *text = (const char *)fileData;
    Com_BeginParseSession(path);
    Com_SetScriptWarningPrefix("^1ERROR: ");
    Com_SetSpaceDelimited(0);
    Com_SetKeepStringQuotes(1);
    int labelCount = 0;
    int labels[34];
    Bool used = 0;
    while (1)
    {
        const char *token = Com_Parse(&text);
        if (!*token)
            break;
        if (*token == '"')
        {
            if (labelCount == 34)
            {
                Com_ScriptWarning("Too many labels in technique set\n");
                set = 0;
                break;
            }
            labels[labelCount] = Material_TechniqueTypeForName(token);
            if (labels[labelCount] == 34)
            {
unknown_type:
                Com_ScriptWarning("Unknown technique type '%s'\n", token);
                set = 0;
                break;
            }
            if (Material_UsingTechnique(labels[labelCount]))
                used = 1;
            ++labelCount;
            if (!Com_MatchToken(&text, ":", 1))
            {
                set = 0;
                break;
            }
        }
        else
        {
            if (!labelCount)
                goto unknown_type;
            if (used)
            {
                MaterialTechnique *technique = Material_RegisterTechnique(token);
                if (!technique)
                {
                    set = 0;
                    break;
                }
                for (int index = 0; index < labelCount; ++index)
                    set->techniques[labels[index]] = technique;
            }
            labelCount = 0;
            used = 0;
            if (!Com_MatchToken(&text, ";", 1))
            {
                set = 0;
                break;
            }
        }
    }
    Com_EndParseSession();
    FS_FreeFile(fileData);
    return set;
}

// Retail 1001c240..1001c28e: failed loads are never inserted into the cache.
static MaterialTechniqueSet *Material_RegisterTechniqueSet(const char *name)
{
    MaterialTechniqueSet *set = Material_FindTechniqueSet(name);
    if (set)
        return set;
    set = Material_LoadTechniqueSet(name);
    if (!set)
        return 0;
    Material_SetTechniqueSet(name, set);
    return set;
}

// Retail 1001c290: name supported by KisakCOD (it compares hashes there).
static bool Material_HasConstant(const Material *material, const char *name)
{
    for (int index = 0; index < material->constantCount; ++index)
    {
        if (material->constants[index].name == name)
            return true;
    }
    return false;
}

// Retail 1001c2c0: CoD4 name.
static bool Material_HasTexture(const Material *material, const char *name)
{
    for (int index = 0; index < material->textureCount; ++index)
    {
        if (material->textures[index].name == name)
            return true;
    }
    return false;
}

// Retail passes the material in EDI (LTCG).
static bool Material_ValidatePassArguments(const Material *material, const char *techniqueSetName, const char *techniqueName, int argCount, const MaterialShaderArgument *args)
{
    int argIndex;

    for (argIndex = 0; argIndex < argCount; ++argIndex)
    {
        if (args[argIndex].type == 2)
        {
            if (!Material_HasConstant(material, args[argIndex].u.name))
            {
                Com_Printf("material '%s' using technique '%s' from techniqueSet '%s' doesn't expose a '%s' constant\n",
                    material->info.name, techniqueName, techniqueSetName, args[argIndex].u.name);
                return false;
            }
        }
        else if (args[argIndex].type == 4)
        {
            if (!Material_HasTexture(material, args[argIndex].u.name))
            {
                Com_Printf("material '%s' using technique '%s' from techniqueSet '%s' doesn't expose a '%s' texture\n",
                    material->info.name, techniqueName, techniqueSetName, args[argIndex].u.name);
                return false;
            }
        }
    }
    return true;
}

static bool Material_ValidateTechniqueDx7(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique)
{
    int passIndex;

    for (passIndex = 0; passIndex < technique->passCount; ++passIndex)
    {
        if (!Material_ValidatePassArguments(material, techniqueSetName, technique->name, 2, technique->passArray.dx7[passIndex].samplers))
            return false;
    }
    return true;
}

// CoD4 name.
static bool Material_ValidateTechnique(const Material *material, const char *techniqueSetName, const MaterialTechnique *technique)
{
    int passIndex;
    const MaterialPassDx9 *pass;

    if (r_rendererInUse->current.integer == 2)
        return Material_ValidateTechniqueDx7(material, techniqueSetName, technique);
    for (passIndex = 0; passIndex < technique->passCount; ++passIndex)
    {
        pass = &technique->passArray.dx9[passIndex];
        if (!Material_ValidatePassArguments(material, techniqueSetName, technique->name, pass->pixelArgCount, pass->pixelArgs))
            return false;
        if (!Material_ValidatePassArguments(material, techniqueSetName, technique->name, pass->vertexArgCount, pass->vertexArgs))
            return false;
    }
    return true;
}

// Retail 1001c4a0: name unconfirmed.
static bool Material_ValidateTechniqueSet(const Material *material, const MaterialTechniqueSet *set)
{
    for (int index = 0; index < 34; ++index)
    {
        if (set->techniques[index] && !Material_ValidateTechnique(material, set->name, set->techniques[index]))
            return false;
    }
    return true;
}
























































// Retail 1001c4e0/603: serialized pointers are offsets from the material base, including zero.
static bool Material_FinishLoadingInstance(Material *material, int imageTrack)
{
    MaterialTextureDef *texdef;
    MaterialConstantDef *constant;
    int index;
    assert( material );
    material->info.name = (const char *)material + (uintptr_t)material->info.name;
    material->info.refImageName = (const char *)material + (uintptr_t)material->info.refImageName;
    texdef = (MaterialTextureDef *)((byte *)material + (uintptr_t)material->textures);
    material->textures = texdef;
    for (index = 0; index < material->textureCount; ++index)
    {
        if (!Material_FinishLoadingTexdef(material, &texdef[index], imageTrack))
            return false;
    }
    constant = (MaterialConstantDef *)((byte *)material + (uintptr_t)material->constants);
    material->constants = constant;
    for (index = 0; index < material->constantCount; ++index)
    {
        constant[index].name = Material_RegisterString((const char *)material + (uintptr_t)constant[index].name);
        if (!constant[index].name)
            return false;
    }
    material->techniqueSet = Material_RegisterTechniqueSet((const char *)material + (uintptr_t)material->techniqueSet);
    if (!material->techniqueSet)
        return false;
    return Material_ValidateTechniqueSet(material, material->techniqueSet);
}


































// Retail 1001c740/171: close zero-length files, retain permanent allocations on fixup failure.
Material *Material_Load(const char *name, int imageTrack)
{
    fileHandle_t file;
    int fileSize;
    Material *material;

    assert( name );
    assert( name[0] );
    fileSize = Material_LoadFile(name, &file);
    if (fileSize < 0)
    {
        if (name[0] != '$')
            Com_Printf("^1ERROR: Couldn't find material '%s'\n", name);
        return 0;
    }
    if (!fileSize)
    {
        FS_FCloseFile(file);
        Com_Printf("^1ERROR: material '%s' has zero length\n", name);
        return 0;
    }
    material = (Material *)Material_Alloc(fileSize);
    FS_Read(material, fileSize, file);
    FS_FCloseFile(file);
    return Material_FinishLoadingInstance(material, imageTrack) ? material : 0;
}


















































// Retail 1001c7f0/173: name and text share one allocation; read results are not checked here.
static void Material_PreLoadSingleShaderText(const char *name, const char *prefix, GfxCachedShaderText *cached)
{
    char path[64];
    fileHandle_t file;
    int fileSize;
    char *text;

    Com_sprintf(path, sizeof(path), "materials/shaders/%s%s", prefix, name);
    fileSize = FS_FOpenFileRead(path, &file, 1);
    assert( fileSize >= 0 );
    text = (char *)Hunk_AllocAlignInternal(strlen(prefix) + strlen(name) + fileSize + 2, 1);
    cached->name = text;
    text += sprintf(text, "%s%s", prefix, name) + 1;
    cached->text = text;
    FS_Read(text, fileSize, file);
    FS_FCloseFile(file);
    text[fileSize] = 0;
    cached->textSize = fileSize;
}

// CoD4 name. Retail 1001c8a0 (45 B), inlined twice into Material_PreLoadAllShaderText.
static void Material_PreLoadShaderTextList(char **names, int count, const char *prefix, GfxCachedShaderText *cached)
{
    for (int index = 0; index < count; ++index)
        Material_PreLoadSingleShaderText(names[index], prefix, &cached[index]);
}

// Retail 1001c8d0/83: sort is case-sensitive although cache lookup uses _stricmp.
static bool Material_CachedShaderTextLess(const GfxCachedShaderText &left, const GfxCachedShaderText &right)
{
    return strcmp(left.name, right.name) < 0;
}

// Retail 1001c930/288: publish the existing cache, sort with the original compiler library.
void Material_PreLoadAllShaderText()
{
    int shaderCount, libraryCount;
    char **shaders = FS_ListFiles("materials/shaders/", "hlsl", 0, &shaderCount, 20);
    char **libraries = FS_ListFiles("materials/shaders/lib/", "hlsl", 0, &libraryCount, 20);
    mtlLoadGlob.cachedCount = shaderCount + libraryCount;
    
    mtlLoadGlob.cached = (GfxCachedShaderText *)Hunk_AllocInternal(mtlLoadGlob.cachedCount * sizeof(GfxCachedShaderText));
    Material_PreLoadShaderTextList(shaders, shaderCount, "", mtlLoadGlob.cached);
    Material_PreLoadShaderTextList(libraries, libraryCount, "lib/", mtlLoadGlob.cached + shaderCount);
    std::sort(mtlLoadGlob.cached, mtlLoadGlob.cached + mtlLoadGlob.cachedCount,
        Material_CachedShaderTextLess);
    FS_FreeFileList(libraries, 20);
    FS_FreeFileList(shaders, 20);
}
