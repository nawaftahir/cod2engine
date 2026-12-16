// World queries.
#include "r_local.h"
#include "gfx.h"
#include "r_names.h"

void R_InitStaticModelDynamicData(int smodelIndex);
extern const dvar_t *r_lightTweakAmbient;
extern const dvar_t *r_lightTweakDiffuseFraction;
extern const dvar_t *r_lightTweakSunLight;
extern const dvar_t *r_lightTweakAmbientColor;
extern const dvar_t *r_lightTweakSunColor;
extern const dvar_t *r_lightTweakSunDiffuseColor;
extern const dvar_t *r_lightTweakSunDirection;
// Mac debug info name; Retail unreferenced at 101825c8.
extern const vec3_t vec3_colorintensity = { 0.299f, 0.587f, 0.114f };
void *R_AllocStaticVertexBuffer(IDirect3DVertexBuffer9 **vb, int sizeInBytes);
void R_FinishStaticVertexBuffer(IDirect3DVertexBuffer9 *vb);
void R_FreeStaticVertexBuffer(IDirect3DVertexBuffer9 *vb);
extern "C" void Com_Memcpy(void *dest, const void *src, int count);
// Name unconfirmed; Retail out-of-line copy at 10001030 (DX7 32 B, DX9 68 B vertices).
inline int R_WorldVertexSize()
{
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		return sizeof(GfxWorldVertexDx7);
	return sizeof(GfxWorldVertex); /* stand-in: dead statements set c2 state for the next fn */ (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse; (void)r_rendererInUse;
}
IDirect3DVertexBuffer9 *R_CreateWorldVertexBuffer(GfxWorldVertex *vertices, int vertexCount)
{
	IDirect3DVertexBuffer9 *worldVb;
	byte *dataPtr;
	int sizeVerts;
	int vertIndex;

	assert(vertexCount > 0);
	assert(vertices);

	sizeVerts = R_WorldVertexSize() * vertexCount;
	dataPtr = (byte *)R_AllocStaticVertexBuffer(&worldVb, sizeVerts);
	if (r_rendererInUse->current.integer == 2)
	{
		// DX7 path: GfxWorldVertex (0x44) -> GfxWorldVertexDx7 (0x20)
		for (vertIndex = 0; vertIndex < vertexCount; vertIndex++)
		{
			GfxWorldVertexDx7 *dst = (GfxWorldVertexDx7 *)dataPtr;

			VectorCopy(vertices[vertIndex].xyz, dst[vertIndex].xyz);
			dst[vertIndex].color = vertices[vertIndex].color;
			Vector2Copy(vertices[vertIndex].texCoord, dst[vertIndex].texCoord);
			Vector2Copy(vertices[vertIndex].lmapCoord, dst[vertIndex].lmapCoord);
		}
	}
	else
	{
		Com_Memcpy(dataPtr, vertices, sizeVerts);
	}
	R_FinishStaticVertexBuffer(worldVb);
	return worldVb;
}









































































































void R_GetWorldBounds(vec_t *mins, vec_t *maxs)
{
	assert( rgp.world );
	VectorCopy(rgp.world->mins, mins);
	VectorCopy(rgp.world->maxs, maxs);
}

void R_UpdateLightsFromDvars();

void R_InterpretSunLightParseParamsIntoLights(SunLightParseParams *sunParse, GfxLight *sunLight);

// CoD4 name: reads the r_lightTweak dvars into a parse block
// Likely name: KisakCOD r_bsp.cpp; Retail 10001290.
static void R_GetNormalizedColorFromDvar(const dvar_t *dvar, float *outVec)
{
	int channelIter = 0;
	do
	{
		outVec[channelIter] = (float)dvar->current.color[channelIter];
		channelIter++;
	} while (channelIter != 3);
	Vec3ScaleToUnitMax(outVec, outVec);
}









































static void R_CopyParseParamsFromDvars(SunLightParseParams *sunParse)
{
	sunParse->ambientScale = r_lightTweakAmbient->current.value;
	sunParse->diffuseFraction = r_lightTweakDiffuseFraction->current.value;
	sunParse->sunLight = r_lightTweakSunLight->current.value;
	R_GetNormalizedColorFromDvar(r_lightTweakAmbientColor, sunParse->ambientColor);
	R_GetNormalizedColorFromDvar(r_lightTweakSunColor, sunParse->sunColor);
	R_GetNormalizedColorFromDvar(r_lightTweakSunDiffuseColor, sunParse->diffuseColor);
	sunParse->diffuseColorHasBeenSet = 1;
	assert( r_lightTweakSunDirection->current.vector );
	VectorCopy(r_lightTweakSunDirection->current.vector, sunParse->angles);
}


void R_InterpretSunLightParseParams(SunLightParseParams *sunParse)
{
	assert( rgp.world );
	R_InterpretSunLightParseParamsIntoLights(sunParse, &rgp.world->sunLight);
	VectorCopy(rgp.world->sunLight.color, rgp.world->sunColorFromBsp);
}

void R_UpdateLightsFromDvars()
{
	SunLightParseParams sunParse;

	R_CopyParseParamsFromDvars(&sunParse);
	R_InterpretSunLightParseParams(&sunParse);
}



void R_SetSunLightOverride(const vec_t *sunColor)
{
	assert( sunColor );
	assert( rgp.world );
	if (r_rendererInUse->current.integer != GFX_RENDERER_DX7)
		VectorCopy(sunColor, rgp.world->sunLight.color);
}





void R_ResetSunLightOverride()
{
	assert( rgp.world );
	VectorCopy(rgp.world->sunColorFromBsp, rgp.world->sunLight.color);
}
int R_GetMaxModelSurfaceCount(const XModel *model);
static void R_CopyParseParamsToDvars(const SunLightParseParams *sunParse)
{
	ri.Dvar_SetFloat(r_lightTweakAmbient, sunParse->ambientScale);
	ri.Dvar_SetFloat(r_lightTweakDiffuseFraction, sunParse->diffuseFraction);
	ri.Dvar_SetFloat(r_lightTweakSunLight, sunParse->sunLight);
	ri.Dvar_SetColor(r_lightTweakAmbientColor, sunParse->ambientColor[0], sunParse->ambientColor[1], sunParse->ambientColor[2], 1.0f);
	ri.Dvar_SetColor(r_lightTweakSunColor, sunParse->sunColor[0], sunParse->sunColor[1], sunParse->sunColor[2], 1.0f);
	ri.Dvar_SetColor(r_lightTweakSunDiffuseColor, sunParse->diffuseColor[0], sunParse->diffuseColor[1], sunParse->diffuseColor[2], 1.0f);
	ri.Dvar_SetVec3(r_lightTweakSunDirection, sunParse->angles[0], sunParse->angles[1], sunParse->angles[2]);
	ri.Dvar_ChangeResetValue(r_lightTweakAmbient, r_lightTweakAmbient->current);
	ri.Dvar_ChangeResetValue(r_lightTweakDiffuseFraction, r_lightTweakDiffuseFraction->current);
	ri.Dvar_ChangeResetValue(r_lightTweakSunLight, r_lightTweakSunLight->current);
	ri.Dvar_ChangeResetValue(r_lightTweakAmbientColor, r_lightTweakAmbientColor->current);
	ri.Dvar_ChangeResetValue(r_lightTweakSunColor, r_lightTweakSunColor->current);
	ri.Dvar_ChangeResetValue(r_lightTweakSunDiffuseColor, r_lightTweakSunDiffuseColor->current);
	ri.Dvar_ChangeResetValue(r_lightTweakSunDirection, r_lightTweakSunDirection->current);
}
static void R_InitWorldDynamicData()
{
	int smodelIndex;

	rg.smodelDyncs = (GfxStaticModelDynamic *)Hunk_AllocInternal(rgp.world->smodelCount * sizeof(GfxStaticModelDynamic));
	rg.surfaces = (GfxSurfaceDynamic *)Hunk_AllocInternal(rgp.world->surfaceCount * sizeof(GfxSurfaceDynamic));
	rg.cullGroups = (GfxCullGroupDynamic *)Hunk_AllocInternal(rgp.world->cullGroupCount * sizeof(GfxCullGroupDynamic));
	for (smodelIndex = 0; smodelIndex < rgp.world->smodelCount; ++smodelIndex)
		R_InitStaticModelDynamicData(smodelIndex);
}
void RB_InitLightVisHistory(const char *bspName);
GfxWorld *R_LoadWorldInternal(const char *name);
void R_FlushSun();
void R_ResetShadowCookies();
void R_InitStaticModelIndexCache();
GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);





void R_LoadWorld(const char *name, int *checksum)
{
	assert( !rgp.world );
	RB_InitLightVisHistory(name);
	rgp.world = R_LoadWorldInternal(name);



	assert( rgp.world );
	if (checksum)
		*checksum = rgp.world->checksum;
	R_CopyParseParamsToDvars(&rgp.world->sunParse);
	R_UpdateLightsFromDvars();
	R_FlushSun();
	R_ResetShadowCookies();
	R_InitWorldDynamicData();
	if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
		rgp.sunHalfAngleImage = Image_Register("$sunhalfangle", 1, 0);
}






























void R_ReleaseWorld()
{
	assert( rgp.world );
	assert( rgp.world->vertexCount );
	assert( rgp.world->vd.vertices );
	if (rgp.world->vd.worldVb)
	{
		R_FreeStaticVertexBuffer(rgp.world->vd.worldVb);
		rgp.world->vd.worldVb = NULL;
	}
}




void R_ReloadWorld()
{
	assert( rgp.world );
	assert( rgp.world->vertexCount );
	assert( rgp.world->vd.vertices );
	rgp.world->vd.worldVb = R_CreateWorldVertexBuffer(rgp.world->vd.vertices, rgp.world->vertexCount);
}

// Retail 10001280: API59 slot28 tail-calls the existing dvar update.
void R_ResetSunLightParseParams()
{
	SunLightParseParams sunParse;

	R_CopyParseParamsFromDvars(&sunParse);
	R_InterpretSunLightParseParams(&sunParse);
}

void R_ShutdownWorld()
{
	if (rgp.world)
	{
		R_ReleaseWorld();
		rgp.world = NULL;
	}
}
