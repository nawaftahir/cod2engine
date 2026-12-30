// PC backend command records; include r_local.h and rb_backend.h first.
#pragma once
#include <stddef.h>
#include "r_scene_records.h"
struct Material;

union GfxColor
{
    unsigned int packed;
    byte array[4];
};

struct GfxCmdHeader
{
	unsigned short id, byteCount;
};

struct GfxCmdClearScreen
{
	GfxCmdHeader header;
	byte whichToClear, stencil;
	float depth;
	float color[4];
};

struct GfxRenderCommandExecState
{
	const void *cmd;
	int stackPos;
	const void *retCmd[2];
};

struct GfxCmdJump
{
    GfxCmdHeader header;
    const void *nextCmd;
};

struct GfxCmdSetMaterialColor
{
    GfxCmdHeader header;
    float color[4];
};

struct GfxCmdSetViewport
{
    GfxCmdHeader header;
    GfxViewport viewport;
};

struct GfxCmdSetRenderTarget
{
    GfxCmdHeader header;
    GfxRenderTargetId renderTargetId;
};

struct GfxCmdStretchPic
{
    GfxCmdHeader header;
    const Material *material;
    float x, y, w, h, s0, t0, s1, t1;
    GfxColor color;
};

struct GfxCmdStretchPicRotate
{
    GfxCmdHeader header;
    const Material *material;
    float x, y, w, h, s0, t0, s1, t1;
    GfxColor color;
    float rotation;
};

struct GfxCmdDrawQuadPic
{
    GfxCmdHeader header;
    const Material *material;
    float verts[4][2];
    GfxColor color;
};

struct GfxCmdDrawFullScreenColoredQuad
{
    GfxCmdHeader header;
    const Material *material;
    float s0, t0, s1, t1;
    GfxColor color;
};

struct GfxLightDef;
struct GfxCmdSetLightProperties
{
    GfxCmdHeader header;
    int lightIndex;
    float position[4], ambient[4], color[4], specular[4];
    GfxLightDef *lightDef;
};

struct GfxCmdSetStencilRefValue
{
    GfxCmdHeader header;
    int refValue;
};

struct GfxCmdSetShadowCookie
{
    GfxCmdHeader header;
    float shadowLookupMatrix[4][4];
    float fade;
};

struct GfxCmdSetClipPlanes
{
    GfxCmdHeader header;
    int clipPlaneCount;
    float clipPlanes[1][4];
};

struct GfxViewParms;
struct GfxCmdBeginView
{
    GfxCmdHeader header;
    GfxSceneDef sceneDef;
    const GfxViewParms *viewParms;
    GfxLodParms lodParms;
    int viewCount;
};

struct GfxCmdStretchRaw
{
    GfxCmdHeader header;
    int x, y, w, h;
    int cols, rows;
    const byte *data;
    int client;
    int dirty;
};

struct GfxCmdBlendSavedScreen
{
    GfxCmdHeader header;
    int fadeMsec;
    int unused;
};

struct GfxCmdStencilPlanes
{
    GfxCmdHeader header;
    float nearDist;
    int planeCount;
    float planeDists[1];
};

struct GfxCmdDrawTriangles
{
    GfxCmdHeader header;
    const Material *material;
    int techType;
    short indexCount, vertexCount;
};

struct GfxPointVertex
{
    float xyz[3];
    byte color[4];
};

struct GfxCmdDrawPoints
{
    GfxCmdHeader header;
    short pointCount, size;
    GfxPointVertex verts[1];
};

struct GfxCmdDrawLines
{
    GfxCmdHeader header;
    short lineCount, width;
    GfxPointVertex verts[2];
};

struct GfxCmdDrawSprite
{
    GfxCmdHeader header;
    Material *material;
    unsigned int rgbaColor;
    float pos[3];
    float radius;
    float minScreenRadius;
    int renderFxFlags;
};

struct GfxDrawSurf;
struct GfxCmdDrawSurfs
{
    GfxCmdHeader header;
    int order;
    GfxDrawSurf *drawSurfs;
    int drawSurfCount;
    int techType;
};
