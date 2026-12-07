// Outdoor lookup state and world-to-texture mapping.
#include "gfx.h"
#include <stddef.h>
void MatrixIdentity44(float matrix[4][4]);
void ExpandBounds(const vec3_t addedMins, const vec3_t addedMaxs, vec3_t mins, vec3_t maxs);
void Image_Setup(GfxImage *image, int width, int height, int depth, int flags, DWORD usage, D3DFORMAT format);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face, unsigned int mip, const byte *pixels);

// Retail 101da980..101da9bf; names are descriptive, not PC debug provenance.
static OutdoorGlob outdoorGlob;
// Unreferenced 8 bytes after outdoorGlob in retail; name unknown.
int r_outdoorUnknown3[2];
static const int outdoorMapSize[3] = { 512, 512, 256 };
// Unreferenced 1.0f after outdoorMapSize in retail (101903a4); name unknown.
extern const float r_outdoorUnknownOne = 1.0f;
typedef char OutdoorLayout[
    sizeof(OutdoorGlob) == 64 && sizeof(trace_t) == 36 &&
    offsetof(OutdoorGlob, scale) == 24 && offsetof(OutdoorGlob, invScale) == 36 &&
    offsetof(OutdoorGlob, add) == 48 && offsetof(OutdoorGlob, pic) == 60 &&
    offsetof(GfxWorld, surfaceCount) == 0x10 && offsetof(GfxWorld, surfaces) == 0x14 &&
    offsetof(GfxWorld, outdoorLookupMatrix) == 0x1c0 ? 1 : -1];

// Retail 10020560/20, uncalled copy; name from KisakCOD r_outdoor.cpp.
void Outdoor_TempHunkAllocatePic()
{
    outdoorGlob.pic = (byte *)ri.Hunk_AllocateTempMemoryInternal(262144);
}

// Retail 10020580/14, uncalled copy; name from KisakCOD r_outdoor.cpp.
void Outdoor_TempHunkFreePic()
{
    ri.Hunk_FreeTempMemory(outdoorGlob.pic);
}

// Retail 10020590/175: trace from above the world to below it.
float Outdoor_TraceHeightInWorld(float x, float y)
{
    float startZ = outdoorGlob.bbox[1][2] + 1.0f;
    float endZ = outdoorGlob.bbox[0][2] - 1.0f;
    vec3_t start = { x, y, startZ };
    vec3_t end = { x, y, endZ };
    trace_t trace;
    memset(&trace, 0, sizeof(trace));
    trace.fraction = 1.0f;
    ri.CM_BoxTrace(&trace, start, end, vec3_origin, vec3_origin, 0, 0x2001);
    return (endZ - startZ) * trace.fraction + startZ;
}

struct OutdoorSurfaceBounds
{
    surfaceType_t type;
    vec3_t mins;
    vec3_t maxs;
};

// Retail 10020640/329: material flag8 excludes a surface from outdoor bounds.
void R_ComputeOutdoorBounds(const GfxWorld *world)
{
    ClearBounds(outdoorGlob.bbox[0], outdoorGlob.bbox[1]);
    for (unsigned int index = 0; index != (unsigned int)world->surfaceCount; ++index)
    {
        const GfxSurface *surface = &world->surfaces[index];
        if (surface->material->info.gameFlags & 8)
            continue;
        const OutdoorSurfaceBounds *bounds = (const OutdoorSurfaceBounds *)surface->data;
        ExpandBounds(bounds->mins, bounds->maxs, outdoorGlob.bbox[0], outdoorGlob.bbox[1]);
    }
    for (int axis = 0; axis != 3; ++axis)
    {
        if (outdoorGlob.bbox[0][axis] == 131072.0f)
        {
            outdoorGlob.bbox[0][axis] = 0.0f;
            outdoorGlob.bbox[1][axis] = 0.0f;
        }
        if (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis] < 1.0f)
        {
            outdoorGlob.bbox[0][axis] -= 0.5f;
            outdoorGlob.bbox[1][axis] += 0.5f;
        }
    }
}

// Retail 10020790/82: the depth map has256 levels, not512.
void Outdoor_UpdateTransforms()
{
    for (int axis = 0; axis != 3; ++axis)
    {
        outdoorGlob.scale[axis] = (float)(outdoorMapSize[axis] - 1)
            / (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis]);
        outdoorGlob.invScale[axis] = 1.0f / outdoorGlob.scale[axis];
        outdoorGlob.add[axis] = -(outdoorGlob.scale[axis] * outdoorGlob.bbox[0][axis]);
    }
}

// Retail 100207f0/150: renderer matrix storage is row-major.
void Outdoor_SetRendererOutdoorLookupMatrix(GfxWorld *world)
{
    vec3_t scale;
    vec3_t translate;
    for (int axis = 0; axis != 3; ++axis)
    {
        float inverseRange = 1.0f / (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis]);
        scale[axis] = inverseRange;
        translate[axis] = -(inverseRange * outdoorGlob.bbox[0][axis]);
    }
    MatrixIdentity44(world->outdoorLookupMatrix);
    world->outdoorLookupMatrix[0][0] = scale[0];
    world->outdoorLookupMatrix[1][1] = scale[1];
    world->outdoorLookupMatrix[2][2] = scale[2];
    world->outdoorLookupMatrix[3][0] = translate[0];
    world->outdoorLookupMatrix[3][1] = translate[1];
    world->outdoorLookupMatrix[3][2] = translate[2];
}

// Retail 10020890/25: coordinates refer to texel centers.
float R_OutdoorTexelToWorld(int axis, int texel)
{
    return ((float)texel + 0.5f - outdoorGlob.add[axis]) * outdoorGlob.invScale[axis];
}

// CoD4 name; Retail 100208b0/77, no retail callers.
int Outdoor_TransformToTextureClamped(int axis, float world)
{
    return I_clamp(I_ffloor(world * outdoorGlob.scale[axis] + outdoorGlob.add[axis]),
        0, outdoorMapSize[axis] - 1);
}

// Name unconfirmed; Retail 10020900/78.
inline void R_OutdoorEncodeHeight(float height, byte *out)
{
    int value = I_ffloor(outdoorGlob.scale[2] * height + outdoorGlob.add[2]);
    if (value < 0)
        value = 0;
    else if (value > 255)
        value = 255;
    *out = (byte)value;
}

// Retail 10020950/201: map traces to clamped depth bytes; instruction tuning remains deferred.
void Outdoor_ComputeTexels()
{
    byte *pixel = outdoorGlob.pic;
    for (int row = 0; row != 512; ++row)
    {
        float y = R_OutdoorTexelToWorld(1, row);
        for (int column = 0; column != 512; ++column)
        {
            float x = R_OutdoorTexelToWorld(0, column);
            float height = Outdoor_TraceHeightInWorld(x, y);
            R_OutdoorEncodeHeight(height, pixel);
            ++pixel;
        }
    }
}

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);

// Retail 10020a20: DX7 has no outdoor image.
#pragma inline_depth(0)
void R_RegisterOutdoorImage(GfxWorld *world)
{
    if (r_rendererInUse->current.integer == 2)
    {
        world->outdoorImage = NULL;
        return;
    }
    R_ComputeOutdoorBounds(world);
    Outdoor_UpdateTransforms();
    Outdoor_SetRendererOutdoorLookupMatrix(world);
    world->outdoorImage = Image_Register("$outdoor", 1, 0);
}
#pragma inline_depth()

// Retail 10020a70/136: the saved upload pointer and the pointer freed later differ in ownership.
void R_GenerateOutdoorImage(GfxImage *image)
{
    outdoorGlob.pic = (byte *)ri.Hunk_AllocateTempMemoryInternal(262144);
    Outdoor_ComputeTexels();
    byte *pixels = outdoorGlob.pic;
    Image_Setup(image, 512, 512, 1, 3, 0, D3DFMT_L8);
    Image_UploadData(image, D3DFMT_L8, D3DCUBEMAP_FACE_POSITIVE_X, 0, pixels);
    ri.Hunk_FreeTempMemory(outdoorGlob.pic);
}

// Name unconfirmed; Retail 10020b00/14, no retail callers or pointers.
void R_OutdoorClear16(unsigned int *out)
{
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
}

extern const dvar_t *r_zFeather;
extern DxGlobals dx;

// Name unconfirmed; Retail 10020b10/14, no retail callers.
bool R_HasFloatZTarget()
{
    return dx.renderTargets[6].colorSurface != 0;
}

// Name unconfirmed; Retail 10020b20/24, no retail callers.
Bool R_IsZFeatherActive()
{
    if (r_rendererInUse->current.integer == 2)
        return false;
    return r_zFeather->current.enabled;
}

// Name unconfirmed; Retail 10020b40 empty body, no retail callers or pointers.
void R_OutdoorNop()
{
}
