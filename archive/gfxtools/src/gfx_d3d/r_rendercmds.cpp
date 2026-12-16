// Render command list: every R_AddCmd* writes one command, RB_ExecuteRenderCommands runs them.
#include "gfx.h"
#include "rb_tess.h"
#include "r_scene_commands.h"
#include "r_names.h"
#include "r_host.h"
#include "r_material.h"
#include <stddef.h>

// command list sizes; the macro names are ours, the texts are in the asserts
#define CMD_LIST_SIZE (24 * 1024 * 1024)
#define CMD_LIST_CRITICAL_SIZE (8 * 1024)
#define CMD_MAX_BYTES (((24 * 1024 * 1024) - (8 * 1024)) / 2)
#define NO_DELAYED_DRAWING (-1)

struct GfxCmdGoto { GfxCmdHeader header; const void *nextCmd; };
struct RcCmdBlendSavedScreen { GfxCmdHeader header; int fadeMsec; int unused; };
struct RcCmdId9 { GfxCmdHeader header; RcWords16 data; int extra; };
struct GfxCmdDrawEditorSurfs { GfxCmdHeader header; int firstSurf, surfCount; };

extern DxGlobals dx;
extern GfxScene scene;
extern const dvar_t *r_lightTweakAmbient;
extern const dvar_t *r_lightTweakDiffuseFraction;
extern const dvar_t *r_lightTweakSunLight;
extern const dvar_t *r_lightTweakAmbientColor;
extern const dvar_t *r_lightTweakSunColor;
extern const dvar_t *r_lightTweakSunDiffuseColor;
extern const dvar_t *r_lightTweakSunDirection;
extern const dvar_t *r_sun_from_dvars;
extern const dvar_t *r_gpuSync;
extern const dvar_t *r_multiGpu;
extern const dvar_t *r_skinCache;
extern const dvar_t *r_forceLod;
extern const dvar_t *r_highLodDist;
extern const dvar_t *r_mediumLodDist;
extern const dvar_t *r_lowLodDist;
extern const dvar_t *r_lowestLodDist;
extern const dvar_t *r_specularColorScale;

void FX_UpdateBolt();
void FX_UpdateNonBolt();
void R_UnlockSkinnedCache();
void R_LockSkinnedCache();
void RB_ExecuteRenderCommands(const void *data);
void RB_EndFrame();
void RB_CreateDynamicBuffers();
void R_InitDebugEntry(DebugGlobals *debugGlobalsEntry);
void R_TransferDebugGlobals(DebugGlobals *debugGlobalsEntry);
void R_ShutdownDebugEntry(DebugGlobals *entry);
void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);
void R_UpdateLightsFromDvars();
void R_SetSunFromDvars(sunflare_t *sun);
void R_UpdateGpuSyncType();
void R_EdBeginSurfs();
void Material_Sort();
void R_UpdateGfxEntityBounds(GfxEntity *ent);
void R_SkinGfxEntity(GfxEntity *ent);
void R_SkinRigidXModelCmd(SkinRigidXModelCmd *cmd);
void R_SkinXModelCmd(SkinXModelCmd *cmd, int context);
void R_ToggleSmpFrame();
float AngleNormalize360(float angle);

int unknownHeaderStatic1; GfxBackEndData *frontEndDataOut; // the first is unreferenced in retail, name unknown
__declspec(align(128)) SkinBuffers g_skinBuffers[1];
__declspec(align(128)) GfxDebugFrameGlob s_debugFrameGlob;
static GfxCmdArray *s_cmdList;
static int s_delayedDrawingMarker = NO_DELAYED_DRAWING;
static __declspec(align(128)) GfxBackEndData s_backEndData;

// Empty in retail; name unconfirmed.
void R_RenderCommandsStub()
{
}

void R_ShutdownBackendData()
{
	R_ShutdownDebugEntry(&s_backEndData.debugGlobals);
}


































































































void R_InitTempSkinBuf()
{
	GfxBackEndData *data = &s_backEndData;

	assert( !data->tempSkinPos );
	assert( !data->tempSkinBuf );
	data->tempSkinBuf = (byte *)ri.Z_VirtualReserveInternal(0x5000000);
}

void R_ShutdownTempSkinBuf()
{
	GfxBackEndData *data = &s_backEndData;

	if (data->tempSkinBuf)
	{
		ri.Z_VirtualFreeInternal(data->tempSkinBuf);
		data->tempSkinBuf = 0;
		data->tempSkinPos = 0;
	}
}























































































































static void R_ProcessFrontendCmdInternal(int type, void *data, int context)
{
	switch (type)
	{
	case 0:
		R_UpdateGfxEntityBounds(*(GfxEntity **)data);
		break;
	case 1:
		R_SkinGfxEntity(*(GfxEntity **)data);
		break;
	case 2:
		R_SkinRigidXModelCmd((SkinRigidXModelCmd *)data);
		break;
	case 5:
	case 6:
		R_SkinXModelCmd((SkinXModelCmd *)data, context);
		break;
	case 4:
		FX_UpdateBolt();
		break;
	case 3:
		FX_UpdateNonBolt();
		break;
	default:
		assertFail( "unhandled case" );
		break;
	}
}

void R_AddFrontendCmd(int type, void *data)
{
	R_ProcessFrontendCmdInternal(type, data, 0);
}

void R_UpdateEffectsBolt()
{
	R_AddFrontendCmd(4, NULL);
}

void R_UpdateEffectsNonBolt()
{
	R_AddFrontendCmd(3, NULL);
}

void R_UpdateXModelBoundsDelayed(GfxEntity *ent)
{
	R_AddFrontendCmd(0, &ent);
}

void R_SkinGfxEntityDelayed(GfxEntity *ent)
{
	R_AddFrontendCmd(1, &ent);
}

void R_SyncRenderThread()
{
}

void R_ClearCmdList()
{
	GfxCmdArray *cmdList = &frontEndDataOut->commands;

	cmdList->usedTotal = 0;
	cmdList->usedCritical = 0;
	cmdList->lastCmd = 0;
}







































































































































































































































































































































// name unconfirmed
static void R_CheckCmdListEmpty()
{
	GfxCmdArray *cmdList = &frontEndDataOut->commands;

	assert( cmdList->usedTotal == 0 );
	assert( cmdList->usedCritical == 0 );
	assert( cmdList->lastCmd == NULL );
}

void R_FreeTempSkinBuffer()
{
	if (!frontEndDataOut->tempSkinPos)
		return;
	ri.Z_VirtualDecommitInternal(frontEndDataOut->tempSkinBuf, frontEndDataOut->tempSkinPos);
	frontEndDataOut->tempSkinPos = 0;
}

static GfxCmdHeader *R_GetCommandBuffer(int renderCmd, int bytes);
void R_AddCmdEndOfList();
































































































































































void R_IssueRenderCommands()
{
	assert( s_cmdList );
	assert( Sys_IsMainThread() || Sys_IsRenderThread() );
	R_AddCmdEndOfList();
	R_ClearCmdList();
	RB_ExecuteRenderCommands(frontEndDataOut);
	RB_EndFrame();
	R_ToggleSmpFrame();















































	assert( frontEndDataOut->commands.usedTotal == 0 );
	assert( frontEndDataOut->commands.usedCritical == 0 );
	R_EdBeginSurfs();
}








void R_AbortRenderCommands()
{
	assert( Sys_IsMainThread() );
	if (!rg.registered)
		return;
	R_UnlockSkinnedCache();
	R_ClearCmdList();
	rg.inFrame = 0;
}



























static GfxCmdHeader *R_GetCommandBuffer(int renderCmd, int bytes)
{
	GfxCmdHeader *header;
	int sizeLimit;

	assertInt( renderCmd >= 0 && renderCmd < RC_COUNT, renderCmd );
	assertInt( (bytes & 3) == 0, bytes );
	assertInt( bytes < CMD_MAX_BYTES, bytes );
	assertInt( bytes == static_cast< unsigned short >( bytes ), bytes );
	assert( s_cmdList );

	if (renderCmd < RC_FIRST_NONCRITICAL && s_cmdList->usedCritical < 0x1e00 && s_cmdList->usedCritical + bytes >= 0x1e00)
		ri.Printf(2, "RENDERCOMMAND_CRITICAL_WARN_SIZE (%i bytes) reached\n", 0x1e00);
	if (s_cmdList->usedTotal < 0x1200000 && s_cmdList->usedTotal + bytes >= 0x1200000)
		ri.Printf(2, "RENDERCOMMAND_WARN_SIZE (%.0f KB) reached\n", 18432.0);

	sizeLimit = CMD_LIST_SIZE - s_cmdList->usedTotal;
	if (renderCmd >= RC_FIRST_NONCRITICAL)
		sizeLimit -= CMD_LIST_CRITICAL_SIZE - s_cmdList->usedCritical;
	if (bytes > sizeLimit)
	{





		assertMsg( renderCmd >= RC_FIRST_NONCRITICAL, va( "rc %i used %i critical %i bytes %i", renderCmd, s_cmdList->usedTotal, s_cmdList->usedCritical, bytes ) );
		s_cmdList->lastCmd = 0;
		return 0;
	}

	header = (GfxCmdHeader *)&s_cmdList->cmds[s_cmdList->usedTotal];
	s_cmdList->usedTotal += bytes;
	s_cmdList->usedCritical += renderCmd < RC_FIRST_NONCRITICAL ? bytes : 0;
	s_cmdList->lastCmd = header;
	header->id = (unsigned short)renderCmd;
	header->byteCount = (unsigned short)bytes;
	return header;
}

static void *R_GrowCommandBuffer(int bytes)
{
	GfxCmdHeader *lastCmd;
	GfxCmdHeader *bufferStart;
	void *result;
	lastCmd = s_cmdList->lastCmd;
	result = &s_cmdList->cmds[s_cmdList->usedTotal];
	s_cmdList->usedTotal = (byte *)lastCmd - s_cmdList->cmds;
	bufferStart = R_GetCommandBuffer(lastCmd->id, lastCmd->byteCount + bytes);
	sanity( s_cmdList->lastCmd == bufferStart );
	return bufferStart ? result : 0;
}

void R_AddCmdEndOfList()
{
	R_GetCommandBuffer(0, sizeof(GfxCmdHeader));
}





int R_BeginDelayedDrawing()
{
	int marker;
	GfxCmdGoto *cmd;

	assertInt( s_delayedDrawingMarker == NO_DELAYED_DRAWING, s_delayedDrawingMarker );
	marker = s_cmdList->usedTotal;
	cmd = (GfxCmdGoto *)R_GetCommandBuffer(RC_GOTO, sizeof(*cmd));


	assert( cmd );
	assert( static_cast< void * >( cmd ) == static_cast< void * >( &s_cmdList->cmds[marker] ) );
	cmd->nextCmd = NULL;
	s_delayedDrawingMarker = marker;
	return marker;
}






void R_EndDelayedDrawing(int marker)
{
	GfxCmdGoto *cmdGoto;
	GfxCmdHeader *cmdReturn;

	assertInt( s_delayedDrawingMarker == marker, va( "%i != %i", s_delayedDrawingMarker, marker ) );
	assertMsg( marker >= 0 && marker < s_cmdList->usedTotal, va( "%i %i", marker, s_cmdList->usedTotal ) );

	cmdReturn = R_GetCommandBuffer(3, sizeof(*cmdReturn));

	assert( cmdReturn );
	cmdGoto = (GfxCmdGoto *)&s_cmdList->cmds[marker];

	assertInt( cmdGoto->header.id == RC_GOTO, cmdGoto->header.id );
	assertInt( cmdGoto->header.byteCount == sizeof( *cmdGoto ), cmdGoto->header.byteCount );
	assert( cmdGoto->nextCmd == NULL );
	cmdGoto->nextCmd = &s_cmdList->cmds[s_cmdList->usedTotal];
	s_delayedDrawingMarker = NO_DELAYED_DRAWING;
}





void R_IssueDelayedDrawing(int marker)
{
	GfxCmdGoto *cmdGoto;
	GfxCmdCall *cmdCall;

	assertMsg( marker >= 0 && marker < s_cmdList->usedTotal, va( "%i %i", marker, s_cmdList->usedTotal ) );
	assertInt( marker != s_delayedDrawingMarker, marker );

	cmdCall = (GfxCmdCall *)R_GetCommandBuffer(2, sizeof(*cmdCall));

	assert( cmdCall );
	cmdGoto = (GfxCmdGoto *)&s_cmdList->cmds[marker];

	assertInt( cmdGoto->header.id == RC_GOTO, cmdGoto->header.id );
	assertInt( cmdGoto->header.byteCount == sizeof( *cmdGoto ), cmdGoto->header.byteCount );
	assert( cmdGoto->nextCmd != NULL );
	cmdCall->subCmd = cmdGoto + 1;
}













void R_ToggleSmpFrame()
{
	DebugGlobals *debugGlobals;

	frontEndDataOut = &s_backEndData;
	R_FreeTempSkinBuffer();
	++rg.frameCountInternal;
	assert( rg.frameCountInternal > 0 );

	assert( frontEndDataOut );
	frontEndDataOut->frameCount = rg.frameCountInternal;
	R_UnlockSkinnedCache();
	dx.dynamicBufferFrame = (dx.dynamicBufferFrame + 1) % 1;
	frontEndDataOut->skinnedCacheVb = &dx.skinnedCacheVbPool[dx.dynamicBufferFrame];
	frontEndDataOut->skinnedCacheVb->used = 0;
	s_cmdList = &frontEndDataOut->commands;
	R_CheckCmdListEmpty();






















	assertInt( frontEndDataOut->drawSurfCount >= 0 && frontEndDataOut->drawSurfCount <= ARRAY_COUNT(frontEndDataOut->drawSurfs), frontEndDataOut->drawSurfCount );
	assertInt( frontEndDataOut->surfPos >= 0 && frontEndDataOut->surfPos <= ARRAY_COUNT(frontEndDataOut->surfsBuffer), frontEndDataOut->surfPos );
	assertInt( frontEndDataOut->entityCount >= 0 && frontEndDataOut->entityCount <= ARRAY_COUNT(frontEndDataOut->entities), frontEndDataOut->entityCount );
	assertInt( frontEndDataOut->polyCount >= 0 && frontEndDataOut->polyCount <= ARRAY_COUNT(frontEndDataOut->polys), frontEndDataOut->polyCount );
	assertInt( frontEndDataOut->polyVertCount >= 0 && frontEndDataOut->polyVertCount <= ARRAY_COUNT(frontEndDataOut->polyVerts), frontEndDataOut->polyVertCount );
	memset(frontEndDataOut->drawSurfs, 0xb0, frontEndDataOut->drawSurfCount * sizeof(frontEndDataOut->drawSurfs[0]));
	memset(frontEndDataOut->surfsBuffer, 0xb0, frontEndDataOut->surfPos * sizeof(frontEndDataOut->surfsBuffer[0]));
	memset(frontEndDataOut->entities, 0xb0, frontEndDataOut->entityCount * sizeof(frontEndDataOut->entities[0]));
	memset(frontEndDataOut->polys, 0xb0, frontEndDataOut->polyCount * sizeof(frontEndDataOut->polys[0]));
	memset(frontEndDataOut->polyVerts, 0xb0, frontEndDataOut->polyVertCount * sizeof(frontEndDataOut->polyVerts[0]));
	memset(&frontEndDataOut->fogSettings, 0xb0, sizeof(frontEndDataOut->fogSettings));

	frontEndDataOut->drawSurfCount = 0;
	frontEndDataOut->surfPos = 0;
	frontEndDataOut->entityCount = 0;
	frontEndDataOut->polyCount = 0;
	frontEndDataOut->polyVertCount = 0;
	frontEndDataOut->viewParmCount = 0;
	debugGlobals = &frontEndDataOut->debugGlobals;
	debugGlobals->lineCount = 0;
	debugGlobals->stringCount = 0;
	debugGlobals->vertCount = 0;
}
















GfxViewParms *R_AllocViewParms()
{
	assert( frontEndDataOut );
	assertInt( frontEndDataOut->viewParmCount >= 0 && frontEndDataOut->viewParmCount < ARRAY_COUNT(frontEndDataOut->viewParms), frontEndDataOut->viewParmCount );
	return &frontEndDataOut->viewParms[frontEndDataOut->viewParmCount++];
}

void R_AddCmdDrawStretchPic(float x, float y, float w, float h, float s0, float t0, float s1, float t1, const vec_t *color, MaterialHandle material)
{
	GfxCmdStretchPic *cmd;

	cmd = (GfxCmdStretchPic *)R_GetCommandBuffer(0xf, sizeof(GfxCmdStretchPic));
	if (!cmd)
		return;
	cmd->material = Material_FromHandle(material);
	cmd->x = x;
	cmd->y = y;
	cmd->w = w;
	cmd->h = h;
	cmd->s0 = s0;
	cmd->t0 = t0;
	cmd->s1 = s1;
	cmd->t1 = t1;
	R_ConvertColorToBytes(color, cmd->color.array);
}

void R_AddCmdDrawStretchPicRotate(float x, float y, float w, float h, float s0, float t0, float s1, float t1, float angle, const vec_t *color, MaterialHandle material)
{
	GfxCmdStretchPicRotate *cmd;

	cmd = (GfxCmdStretchPicRotate *)R_GetCommandBuffer(0x10, sizeof(GfxCmdStretchPicRotate));
	if (!cmd)
		return;
	cmd->material = Material_FromHandle(material);
	cmd->x = x;
	cmd->y = y;
	cmd->w = w;
	cmd->h = h;
	cmd->s0 = s0;
	cmd->t0 = t0;
	cmd->s1 = s1;
	cmd->t1 = t1;
	R_ConvertColorToBytes(color, cmd->color.array);
	cmd->rotation = AngleNormalize360(angle);
}

void R_AddCmdDrawStretchRaw(int x, int y, int w, int h, int cols, int rows, const byte *data, int client, qboolean dirty)
{
	GfxCmdStretchRaw *cmd;

	cmd = (GfxCmdStretchRaw *)R_GetCommandBuffer(0x11, sizeof(GfxCmdStretchRaw));
	if (!cmd)
		return;
	cmd->x = x;
	cmd->y = y;
	cmd->w = w;
	cmd->h = h;
	cmd->cols = cols;
	cmd->rows = rows;
	cmd->data = data;
	cmd->client = client;
	cmd->dirty = dirty;
}















void R_AddCmdDrawTextWithCursor(const char *text, int maxChars, FontHandle font, float x, float y, float xScale, float yScale, const vec_t *color, int style, int cursorPos, char cursor)
{
	int len;
	GfxCmdDrawText *cmd;

	assert( maxChars > 0 );
	assert( text );

	if (!*text && cursorPos < 0)
		return;
	len = strlen(text);
	cmd = (GfxCmdDrawText *)R_GetCommandBuffer(0x15, (offsetof(GfxCmdDrawText, text) + len + 4) & ~3);
	if (!cmd)
		return;
	cmd->x = x;
	cmd->y = y;
	cmd->font = font;
	cmd->xScale = xScale;
	cmd->yScale = yScale;
	R_ConvertColorToBytes(color, cmd->color.array);
	cmd->style = style;
	cmd->cursorPos = cursorPos;
	cmd->cursor = cursor;
	cmd->maxChars = maxChars;
	memcpy(cmd->text, text, len);
	cmd->text[len] = 0;
}












void R_AddCmdDrawTextInSpace(const char *text, FontHandle font, const vec_t *org, const vec_t *xPixelStep, const vec_t *yPixelStep, const vec_t *color)
{
	int len;
	GfxCmdDrawTextInSpace *cmd;

	assert( text );

	if (!*text)
		return;
	len = strlen(text);
	cmd = (GfxCmdDrawTextInSpace *)R_GetCommandBuffer(0x16, (offsetof(GfxCmdDrawTextInSpace, text) + len + 4) & ~3);
	if (!cmd)
		return;
	VectorCopy(org, cmd->org);
	cmd->font = font;
	cmd->xPixelStep[0] = xPixelStep[0];
	cmd->xPixelStep[1] = xPixelStep[1];
	cmd->xPixelStep[2] = xPixelStep[2];
	cmd->yPixelStep[0] = yPixelStep[0];
	cmd->yPixelStep[1] = yPixelStep[1];
	cmd->yPixelStep[2] = yPixelStep[2];
	R_ConvertColorToBytes(color, cmd->color.array);
	memcpy(cmd->text, text, len);
	cmd->text[len] = 0;
}

void R_AddCmdDrawQuadPic(vec2_t *verts, const vec_t *color, MaterialHandle material)
{
	GfxCmdDrawQuadPic *cmd;

	cmd = (GfxCmdDrawQuadPic *)R_GetCommandBuffer(0x12, sizeof(GfxCmdDrawQuadPic));
	if (!cmd)
		return;
	cmd->material = Material_FromHandle(material);
	cmd->verts[0][0] = verts[0][0];
	cmd->verts[0][1] = verts[0][1];
	cmd->verts[1][0] = verts[1][0];
	cmd->verts[1][1] = verts[1][1];
	cmd->verts[2][0] = verts[2][0];
	cmd->verts[2][1] = verts[2][1];
	cmd->verts[3][0] = verts[3][0];
	cmd->verts[3][1] = verts[3][1];
	R_ConvertColorToBytes(color, cmd->color.array);
}

void R_AddCmdDrawSprite(MaterialHandle material, const byte *rgbaColor, const vec_t *pos, float radius, float minScreenRadius, int renderFxFlags)
{
	GfxCmdDrawSprite *cmd;

	cmd = (GfxCmdDrawSprite *)R_GetCommandBuffer(0x13, sizeof(GfxCmdDrawSprite));
	if (!cmd)
		return;
	cmd->material = material;
	cmd->rgbaColor.packed = *(const unsigned int *)rgbaColor;
	cmd->pos[0] = pos[0];
	cmd->pos[1] = pos[1];
	cmd->pos[2] = pos[2];
	cmd->radius = radius;
	cmd->minScreenRadius = minScreenRadius;
	cmd->renderFxFlags = renderFxFlags;
}

void R_AddCmdDrawFullScreenColoredQuad(float s0, float t0, float s1, float t1, const vec_t *color, MaterialHandle material)
{
	GfxCmdDrawFullScreenColoredQuad *cmd;

	cmd = (GfxCmdDrawFullScreenColoredQuad *)R_GetCommandBuffer(0x14, sizeof(GfxCmdDrawFullScreenColoredQuad));
	if (!cmd)
		return;
	cmd->material = Material_FromHandle(material);
	cmd->s0 = s0;
	cmd->t0 = t0;
	cmd->s1 = s1;
	cmd->t1 = t1;
	R_ConvertColorToBytes(color, cmd->color.array);
}










void R_AddCmdSetMaterialColor(const vec_t *color)
{
	GfxCmdSetMaterialColor *cmd;

	cmd = (GfxCmdSetMaterialColor *)R_GetCommandBuffer(4, sizeof(*cmd));
	assert( cmd );
	if (color)
		VectorCopy4(color, cmd->color);
	else
		Vector4Clear(cmd->color);
}



void R_AddCmdLightProperties(int lightIndex, const GfxLight *light)
{
	GfxCmdSetLightProperties *cmd;
	float scale;
	assert( light );
	assertInt( lightIndex >= 0 && lightIndex <= 2, lightIndex );
	cmd = (GfxCmdSetLightProperties *)R_GetCommandBuffer(5, sizeof(*cmd));


	assert( cmd );
	cmd->lightIndex = lightIndex;
	VectorCopy4(light->position, cmd->position);
	Vector4Set(cmd->color, light->color[0], light->color[1], light->color[2], 1.0f);
	Vector4Set(cmd->ambient, light->u.dir.ambientColor[0], light->u.dir.ambientColor[1], light->u.dir.ambientColor[2], 1.0f);
	scale = r_specularColorScale->current.value;
	cmd->specular[0] = scale * cmd->color[0];
	cmd->specular[1] = scale * cmd->color[1];
	cmd->specular[2] = scale * cmd->color[2];
	cmd->specular[3] = scale * cmd->color[3];
	cmd->lightDef = light->def;
}

































































void R_AddCmdSetRenderTarget(GfxRenderTargetId renderTargetId)
{
	GfxCmdSetRenderTarget *cmd;

	cmd = (GfxCmdSetRenderTarget *)R_GetCommandBuffer(0xe, sizeof(*cmd));
	assert( cmd );
	cmd->renderTargetId = renderTargetId;
}

void R_AddCmdDrawSurfs(GfxDrawSurf *drawSurfs, int drawSurfCount,
	MaterialTechniqueType techType, GfxDrawSurfOrder order)
{
	GfxCmdDrawSurfs *cmd;

	cmd = (GfxCmdDrawSurfs *)R_GetCommandBuffer(0x17, sizeof(GfxCmdDrawSurfs));
	if (!cmd)
		return;
	cmd->order = order;
	cmd->drawSurfs = drawSurfs;
	cmd->drawSurfCount = drawSurfCount;
	cmd->techType = techType;
}

void R_AddCmdDrawSurfsOrder0(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType techType)
{
	R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, techType, (GfxDrawSurfOrder)0);
}

void R_AddCmdDrawSurfsOrder1(GfxDrawSurf *drawSurfs, int drawSurfCount, MaterialTechniqueType techType)
{
	R_AddCmdDrawSurfs(drawSurfs, drawSurfCount, techType, (GfxDrawSurfOrder)1);
}

































void R_AddCmdDrawSun(int viewIndex)
{
	GfxCmdDrawSunPostEffects *cmd;

	assertInt( viewIndex >= 0 && viewIndex < 1, viewIndex );
	cmd = (GfxCmdDrawSunPostEffects *)R_GetCommandBuffer(0x18, sizeof(*cmd));
	cmd->viewIndex = viewIndex;
}






void R_AddCmdSetStencilRefValue(int refValue)
{
	GfxCmdSetStencilRefValue *cmd;

	cmd = (GfxCmdSetStencilRefValue *)R_GetCommandBuffer(6, sizeof(*cmd));
	assert( cmd );
	cmd->refValue = refValue;
}



void R_AddCmdStencilPlanes(float nearDist, int planeCount, const float *planeDists)
{
	GfxCmdStencilPlanes *cmd;

	assertInt( planeCount > 0, planeCount );
	cmd = (GfxCmdStencilPlanes *)R_GetCommandBuffer(7, offsetof(GfxCmdStencilPlanes, planeDists) + planeCount * 4);


	assert( cmd );
	cmd->nearDist = nearDist;
	cmd->planeCount = planeCount;
	memcpy(cmd->planeDists, planeDists, planeCount * 4);
}



void R_AddCmdSetClipPlanes(int clipPlaneCount, const float (*clipPlanes)[4])
{
	GfxCmdSetClipPlanes *cmd;

	assertInt( clipPlaneCount >= 0 && clipPlaneCount <= dx.maxClipPlanes, clipPlaneCount );
	assert( clipPlanes || clipPlaneCount == 0 );
	if (!dx.maxClipPlanes)
		return;
	cmd = (GfxCmdSetClipPlanes *)R_GetCommandBuffer(8, offsetof(GfxCmdSetClipPlanes, clipPlanes) + clipPlaneCount * 16);




	assert( cmd );
	cmd->clipPlaneCount = clipPlaneCount;
	memcpy(cmd->clipPlanes, clipPlanes, clipPlaneCount * 16);
}



void R_AddCmdShadowCookie(const RcWords16 *lookupMatrix, int extra)
{
	RcCmdId9 *cmd;

	assert( lookupMatrix );
	cmd = (RcCmdId9 *)R_GetCommandBuffer(9, sizeof(*cmd));


	assert( cmd );
	cmd->data = *lookupMatrix;
	cmd->extra = extra;
}




void R_AddCmdBeginView(int viewCount, const GfxSceneDef *sceneDef, const GfxViewParms *viewParms, const GfxLodParms *lodParms)
{
	GfxCmdBeginView *cmd;

	cmd = (GfxCmdBeginView *)R_GetCommandBuffer(0xc, sizeof(*cmd));
	assert( cmd );

	assert( viewParms >= frontEndDataOut->viewParms && viewParms < &frontEndDataOut->viewParms[frontEndDataOut->viewParmCount] );
	cmd->viewCount = viewCount;
	cmd->sceneDef = *sceneDef;
	cmd->viewParms = viewParms;
	cmd->lodParms = *lodParms;
}


void R_AddCmdSetViewport(int x, int y, int width, int height)
{
	GfxCmdSetViewport *cmd;

	assertInt( width > 0, width );
	assertInt( height > 0, height );
	cmd = (GfxCmdSetViewport *)R_GetCommandBuffer(0xd, sizeof(*cmd));


	assert( cmd );
	cmd->viewport.x = x;
	cmd->viewport.y = y;
	cmd->viewport.width = width;
	cmd->viewport.height = height;
}

static bool R_ClearModifiedDvar(const dvar_t *dvar)
{
	if (!dvar->modified)
		return false;
	ri.Dvar_ClearModified(dvar);
	return true;
}






bool R_LightTweaksModified()
{
	bool changed;

	if (!rgp.world)
		return false;
	assert( r_lightTweakAmbient );
	assert( r_lightTweakDiffuseFraction );
	assert( r_lightTweakSunLight );
	assert( r_lightTweakAmbientColor );
	assert( r_lightTweakSunColor );
	assert( r_lightTweakSunDiffuseColor );
	assert( r_lightTweakSunDirection );
	changed = false;
	changed |= R_ClearModifiedDvar(r_lightTweakAmbient);
	changed |= R_ClearModifiedDvar(r_lightTweakDiffuseFraction);
	changed |= R_ClearModifiedDvar(r_lightTweakSunLight);
	changed |= R_ClearModifiedDvar(r_lightTweakAmbientColor);
	changed |= R_ClearModifiedDvar(r_lightTweakSunColor);
	changed |= R_ClearModifiedDvar(r_lightTweakSunDiffuseColor);
	changed |= R_ClearModifiedDvar(r_lightTweakSunDirection);
	return changed;
}





bool R_GpuSyncModified()
{
	bool changed;
	assert( r_gpuSync );
	assert( r_multiGpu );
	changed = R_ClearModifiedDvar(r_gpuSync);
	changed |= R_ClearModifiedDvar(r_multiGpu);
	return changed;
}

static void R_SetTestLods()
{
	if (r_forceLod->current.integer != r_forceLod->reset.integer)
	{
		for (int index = 0; index < 4; ++index)
			ri.XModelSetTestLods(index, index == r_forceLod->current.integer ? 0.0f : 0.001f);
	}
	else
	{
		ri.XModelSetTestLods(0, r_highLodDist->current.value);
		ri.XModelSetTestLods(1, r_mediumLodDist->current.value);
		ri.XModelSetTestLods(2, r_lowLodDist->current.value);
		ri.XModelSetTestLods(3, r_lowestLodDist->current.value);
	}
}

static void R_UpdateFrontEndDvarOptions()
{
	if (R_LightTweaksModified())
		R_UpdateLightsFromDvars();
	if (r_sun_from_dvars->current.enabled && rgp.world)
		R_SetSunFromDvars(&rgp.world->sun);
	if (R_GpuSyncModified())
		R_UpdateGpuSyncType();
	R_SetTestLods();
}































void R_BeginFrame()
{
	if (!rg.registered)
		return;
	if (rgp.materialLoaded)
	{
		rgp.materialLoaded = 0;
		Material_Sort();
	}
	assert( !rg.inFrame );
	rg.inFrame = 1;
	rg.lodParmsValid = 0;
	rg.viewCountStart = scene.viewCount + 1;
	R_UpdateFrontEndDvarOptions();
	ri.CL_FlushDebugData(0);
	if (r_skinCache->current.enabled)
		R_LockSkinnedCache();
}
























void R_EndFrame()
{
	if (!rg.registered)
		return;
	R_UnlockSkinnedCache();
	ri.CL_UpdateDebugData();
	R_TransferDebugGlobals(&frontEndDataOut->debugGlobals);
	R_IssueRenderCommands();
	assert( rg.inFrame );
	rg.inFrame = 0;
}




void R_BeginDebugFrame()
{
	assert( s_debugFrameGlob.restoreCmdList == NULL );
	assert( s_debugFrameGlob.restoreFrontEndDataOut == NULL );
	if (!rg.registered)
		return;
	s_debugFrameGlob.restoreCmdList = s_cmdList;
	s_debugFrameGlob.restoreFrontEndDataOut = frontEndDataOut;
	if (dx.skinnedCacheLockAddr)
	{






		assert( !s_debugFrameGlob.restoreSkinnedCache );
		s_debugFrameGlob.restoreSkinnedCache = 1;
		R_UnlockSkinnedCache();
	}
	s_cmdList = &s_debugFrameGlob.frontEndDataOut.commands;
	frontEndDataOut = &s_debugFrameGlob.frontEndDataOut;
	R_CheckCmdListEmpty();
}

void R_EndDebugFrame()
{
	if (!rg.registered)
		return;
	R_AddCmdEndOfList();
	R_ClearCmdList();
	RB_ExecuteRenderCommands(frontEndDataOut);
	RB_EndFrame();
	s_cmdList = s_debugFrameGlob.restoreCmdList;
	frontEndDataOut = s_debugFrameGlob.restoreFrontEndDataOut;
	if (s_debugFrameGlob.restoreSkinnedCache)
	{
		s_debugFrameGlob.restoreSkinnedCache = 0;
		R_LockSkinnedCache();
	}
	s_debugFrameGlob.restoreCmdList = 0;
	s_debugFrameGlob.restoreFrontEndDataOut = 0;
}

void R_AddCmdApplyEarlyPostEffects()
{
	R_GetCommandBuffer(0x19, sizeof(GfxCmdHeader));
}

void R_AddCmdApplyLatePostEffects(float blurRadius)
{
	GfxCmdApplyLatePostEffects *cmd;

	cmd = (GfxCmdApplyLatePostEffects *)R_GetCommandBuffer(0x1a, sizeof(GfxCmdApplyLatePostEffects));
	if (!cmd)
		return;
	cmd->blurRadius = blurRadius;
}
























void R_AddCmdDrawSunPostEffects(int viewIndex)
{
	GfxCmdDrawSunPostEffects *cmd;

	assertInt( viewIndex >= 0 && viewIndex < 1, viewIndex );

	cmd = (GfxCmdDrawSunPostEffects *)R_GetCommandBuffer(0x1b, sizeof(GfxCmdDrawSunPostEffects));
	if (!cmd)
		return;
	cmd->viewIndex = viewIndex;
}

void R_AddCmdHeaderOnly1C()
{
	R_GetCommandBuffer(0x1c, sizeof(GfxCmdHeader));
}








void R_AddCmdClearScreen(int whichToClear, const float *color, float depth, int stencil)
{
	GfxCmdClearScreen *cmd;

	assert( whichToClear );
	assertInt( (whichToClear & ~((1 << 0) | (1 << 1) | (1 << 2))) == 0, whichToClear );
	assert( color );
	assertFloat( depth >= 0.0f && depth <= 1.0f, depth );
	cmd = (GfxCmdClearScreen *)R_GetCommandBuffer(0xb, sizeof(*cmd));


	assert( cmd );
	cmd->whichToClear = (byte)whichToClear;

	sanity( cmd->whichToClear == whichToClear );
	cmd->stencil = (byte)stencil;
	cmd->depth = depth;
	cmd->color[0] = color[0];
	cmd->color[1] = color[1];
	cmd->color[2] = color[2];
	cmd->color[3] = color[3];
}

void R_AddCmdSaveScreen()
{
	GfxCmdHeader *cmd;
	cmd = R_GetCommandBuffer(0xa, sizeof(*cmd));
	assert( cmd );
}

void R_AddCmdBlendSavedScreen(int fadeMsec)
{
	RcCmdBlendSavedScreen *cmd;

	if (fadeMsec > 0)
	{
		cmd = (RcCmdBlendSavedScreen *)R_GetCommandBuffer(0x1d, sizeof(RcCmdBlendSavedScreen));
		if (!cmd)
			return;
		cmd->fadeMsec = fadeMsec;
	}
}






void R_AddCmdDrawPoints(short pointCount, short size, const GfxPointVertex *verts)
{
	GfxCmdDrawPoints *cmd;

	assert( pointCount > 0 );
	assert( size > 0 );
	cmd = (GfxCmdDrawPoints *)s_cmdList->lastCmd;
	if (cmd && cmd->header.id == 0x1e
		&& cmd->header.byteCount + 16 * pointCount <= 0xffffu
		&& cmd->size == size
		&& cmd->pointCount + pointCount <= 0x7fff)
	{
		void *dest = R_GrowCommandBuffer(16 * pointCount);
		if (dest)
		{
			memcpy(dest, verts, 16 * pointCount);
			cmd->pointCount += pointCount;
		}
		return;
	}
	int vertBytes = 16 * pointCount;
	cmd = (GfxCmdDrawPoints *)R_GetCommandBuffer(0x1e, vertBytes + 8);
	if (cmd)
	{
		cmd->pointCount = pointCount;
		cmd->size = size;
		memcpy(cmd->verts, verts, vertBytes);
	}
}

void R_AddCmdDrawLines(short lineCount, short width, const GfxPointVertex *verts)
{
	GfxCmdDrawLines *cmd = (GfxCmdDrawLines *)s_cmdList->lastCmd;
	if (cmd && cmd->header.id == 0x1f
		&& cmd->header.byteCount + 32 * lineCount <= 0xffffu
		&& cmd->width == width
		&& cmd->lineCount + lineCount <= 0x7fff)
	{
		void *dest = R_GrowCommandBuffer(32 * lineCount);
		if (dest)
		{
			memcpy(dest, verts, 32 * lineCount);
			cmd->lineCount += lineCount;
		}
		return;
	}
	int vertBytes = 32 * lineCount;
	cmd = (GfxCmdDrawLines *)R_GetCommandBuffer(0x1f, vertBytes + 8);
	if (cmd)
	{
		cmd->lineCount = lineCount;
		cmd->width = width;
		memcpy(cmd->verts, verts, vertBytes);
	}
}
































void R_AddCmdDrawTriangles(MaterialHandle handle, MaterialTechniqueType techType,
	short indexCount, const unsigned short *indices, short vertexCount,
	const float (*xyzw)[4], const float (*normal)[3], const byte (*color)[4], const float (*st)[2])
{
	const Material *material = Material_FromHandle(handle);

	assert( material );
	if (!material->techniqueSet->techniques[techType])
		return;
	int xyzwBytes = 16 * vertexCount;
	int normalBytes = 12 * vertexCount;
	int colorBytes = 4 * vertexCount;
	int colorOffset = 16 + normalBytes + xyzwBytes;
	int stBytes = 8 * vertexCount;
	int stOffset = colorOffset + colorBytes;
	int indexOffset = stOffset + stBytes;
	int indexBytes = 2 * ((indexCount + 1) & ~1);
	GfxCmdDrawTriangles *cmd = (GfxCmdDrawTriangles *)R_GetCommandBuffer(0x20, indexOffset + indexBytes);
	if (!cmd)
		return;
	cmd->material = material;
	cmd->techType = techType;
	cmd->indexCount = indexCount;
	cmd->vertexCount = vertexCount;
	memcpy((byte *)cmd + 16, xyzw, xyzwBytes);
	memcpy((byte *)cmd + 16 + xyzwBytes, normal, normalBytes);
	memcpy((byte *)cmd + colorOffset, color, colorBytes);
	memcpy((byte *)cmd + stOffset, st, stBytes);
	memcpy((byte *)cmd + indexOffset, indices, indexBytes);
}

void R_AddCmdTouchAllImages()
{
	R_GetCommandBuffer(0x21, sizeof(GfxCmdHeader));
}

void R_AddCmdDrawEditorSurfs(int firstSurf, int surfCount)
{
	GfxCmdDrawEditorSurfs *cmd;

	cmd = (GfxCmdDrawEditorSurfs *)R_GetCommandBuffer(0x22, sizeof(*cmd));
	if (!cmd)
		return;
	cmd->firstSurf = firstSurf;
	cmd->surfCount = surfCount;
}

void R_InitRenderCmds()
{
	R_InitDebugEntry(&s_backEndData.debugGlobals);
	RB_CreateDynamicBuffers();
	if (!frontEndDataOut)
		R_ToggleSmpFrame();
	else
		R_ClearCmdList();
}
