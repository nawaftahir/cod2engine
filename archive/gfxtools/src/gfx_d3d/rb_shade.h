// Surface drawing (tools build). The inline helper sits on its retail lines.
#pragma once
#include "r_local.h"
#include "r_names.h"
#include "rb_texturedef.h"
#include "rb_backend.h"
#include "rb_drawargs.h"
#include "rb_tess.h"












void R_CheckVertexDataOverflow(int dataSize)
{
	// callers then append dataSize bytes
	assert( dx.dynamicVertexBuffer );
	assertInt( dataSize > 0 && dataSize <= dx.dynamicVertexBuffer->total, dataSize );
	if (dx.dynamicVertexBuffer->used + dataSize > dx.dynamicVertexBuffer->total)
		dx.dynamicVertexBuffer->used = 0;
}

#include "rb_state.h"
enum { MTL_VERTEX_SHADER = 0, MTL_PIXEL_SHADER = 1, VERTDECL_GENERIC = 0, VERTDECL_WORLD = 1, OPT_VERTS_NONE = 0 };

// These read-only views leave unreconstructed fields opaque, not invented.
struct GfxWorld
{
    byte beforeSky[0x20];
    GfxImage *skyImage;
    byte skySamplerState;
    byte beforeVertexBuffer[0xb];
    IDirect3DVertexBuffer9 *vertexBuffer;
    byte beforeLightmaps[0xd4];
    GfxImage *(*lightmaps)[4];
    GfxImage *smodelLightingImage;
    // Retail 1003a340.
    float smodelLightingLookupScale[3];
    byte beforeOutdoorLookup[0xa4];
    float outdoorLookupMatrix[4][4];
    GfxImage *outdoorImage;
};
struct r_global_permanent_t
{
    byte beforeImages[0x4008];
    union
    {
        struct
        {
            GfxImage *whiteImage, *blackImage, *identityNormalMapImage, *specularityImage;
            GfxImage *lightmapWeightsImage, *lightGridWeightsImage[2], *outdoorImage;
        };
        GfxImage *codeImages[8];
    };
    // Retail 101d1b9c minus rgp 101d0b00.
    byte beforeWorld[0x74];
    GfxWorld *world;
    GfxImage *sunHalfAngleImage, *waterColorImage;
};
extern __declspec(align(128)) r_global_permanent_t rgp;
extern const dvar_t *r_outdoorAwayBias;
extern const dvar_t *r_outdoorDownBias;
extern const dvar_t *r_lightMap;
extern const dvar_t *sc_enable;

#include "r_light.h"
#include "r_entity.h"
void R_Error(errorParm_t code, const char *fmt, ...);
void Com_Error(errorParm_t code, const char *fmt, ...);

struct MaterialArgumentCodeConst
{
    unsigned short index;
    byte firstRow, rowCount;
};
union MaterialArgumentDef
{
    const float *literalConst;
    MaterialArgumentCodeConst codeConst;
    int codeSampler;
    const char *name;
};
struct MaterialShaderArgument
{
    unsigned short type, dest;
    MaterialArgumentDef u;
};
struct MaterialConstantDefObj
{
    const char *name;
    float literal[4];
};
struct MaterialTechniqueSet;
struct Material
{
    const char *name;
    byte pad4[4];
    unsigned short hashIndex, sortedIndex;
    byte padc[0x20];
    int stateBits[2];
    unsigned short textureCount, constantCount;
    const MaterialTechniqueSet *techniqueSet;
    const MaterialTextureDef *textures;
    const MaterialConstantDefObj *constants;
};

// Dynamic index and vertex uploads.
extern "C" void Com_Memcpy(void *dest, const void *src, int count);
void RB_ChangeIndices(IDirect3DIndexBuffer9 *buffer);
void RB_ChangeStreamSource(int streamIndex, IDirect3DVertexBuffer9 *buffer, int offset, int stride);

void R_FatalLockError(HRESULT result);

extern const dvar_t *r_colorMap, *r_normalMap, *r_specularMap;
void RB_UploadWaterTexture(GfxImage *image, water_t *water);
void RB_SetSampler(int samplerIndex, byte samplerState, GfxImage *image);

void MatrixMultiply44(const float a[4][4], const float b[4][4], float out[4][4]);
void MatrixTranspose44(const float in[4][4], float out[4][4]);
void MatrixInverse44(const float *in, float *out);
void MatrixTransformVector44(const float in[4], const float matrix[4][4], float out[4]);



// Layout agrees with q_types.h; rule offsets pinned at 10039610.
struct MaterialStateMapRule
{
    int stateBitsMask[2], stateBitsValue[2], stateBitsSet[2], stateBitsClear[2];
};
struct MaterialStateMapRuleSet
{
    int ruleCount;
    MaterialStateMapRule rules[1];
};
struct MaterialStateMap
{
    const char *name;
    const MaterialStateMapRuleSet *ruleSet[11];
};

struct GfxStateOverride
{
    int stateBitsMaskClear[2], stateBitsMaskSet[2];
};
struct MaterialPassDx7
{
    const MaterialStateMap *stateMap;
    Bool gridLighting, projectToInfinity, ambientLighting, objectiveGlow, fogToBlack;
    byte genTexCoords[2];
    MaterialShaderArgument samplers[2];
    int colorStageBits[8], alphaStageBits[8];
};
enum FogColorSrcEnum
{
    FOG_COLOR_SRC_UNSPECIFIED, FOG_COLOR_SRC_STANDARD, FOG_COLOR_SRC_BLACK
};
extern const dvar_t *r_objectiveColorDx7Min, *r_objectiveColorDx7Max;
void RB_ChangeState_0(int stateBits);
void RB_ChangeState_1(int stateBits);
void RB_UpdateFogColor(FogColorSrcEnum source);
void RB_SetSamplerConstantDx7(unsigned int color);
void RB_ChangeGenTexCoords(int samplerIndex, byte genTexCoords);
void RB_ChangeColorStageState(int stageIndex, int bits);
void RB_ChangeAlphaStageState(int stageIndex, int bits);
char *va(const char *format, ...);

struct MaterialVertexDeclaration
{
    const void *data;
    int streamCount;
    IDirect3DVertexDeclaration9 *decl[3];
};
struct MaterialShader
{
    const char *name;
    const void *program;
    unsigned short programLen;
    byte shaderType, shaderVersion;
    union { IDirect3DVertexShader9 *vs; IDirect3DPixelShader9 *ps; } u;
};
struct MaterialPassDx9
{
    const MaterialStateMap *stateMap;
    const MaterialVertexDeclaration *vertexDecl;
    const MaterialShader *vertexShader, *pixelShader;
    unsigned short vertexArgCount, pixelArgCount;
    const MaterialShaderArgument *vertexArgs, *pixelArgs;
};

struct MaterialTechnique
{
    const char *name;
    unsigned short flags, passCount;
    union { MaterialPassDx7 dx7[1]; MaterialPassDx9 dx9[1]; } passArray;
};
struct MaterialTechniqueSet
{
    const char *name;
    const MaterialTechnique *techniques[34];
};
extern const dvar_t *r_debugShader;
void RB_SetViewMatrixForWDx7(float w);

// Mac name; Retail PC body 1003a1a0/402 and D3D9 light slots.
int RB_DeriveEntityLights(vec4_t *colorForDir, float sunVisibility,
    const Material *material, D3DLIGHT9 *lights, int maxLights);

void RB_SetupEntityLighting(const GfxEntity *entity, GfxEntityLighting *lighting);
void RB_UpdateViewport();
void RB_SetIteratorFog();

void RB_BeginSurface(const Material *material, int techType, int lmapIndex);
const float *RB_GetCodeMatrix(unsigned int code, int firstRow, int rowCount);
void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);
