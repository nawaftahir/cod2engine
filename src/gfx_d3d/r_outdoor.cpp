#include "r_local.h"
#include "gfx.h"
#include "r_names.h"
void Image_Generate2D(GfxImage *image, const byte *pixels, int width, int height, D3DFORMAT format);
#include <stddef.h>
extern "C" void MatrixIdentity44(float matrix[4][4]);
extern "C" void ExpandBounds(const vec3_t addedMins, const vec3_t addedMaxs, vec3_t mins, vec3_t maxs);
void Image_Setup(GfxImage *image, int width, int height, int depth, int flags, DWORD usage, D3DFORMAT format);
void Image_UploadData(GfxImage *image, D3DFORMAT format, D3DCUBEMAP_FACES face, unsigned int mip, const byte *pixels);

// original names unknown
static OutdoorGlob outdoorGlob;
static const int outdoorMapSize[3] = { 512, 512, 256 };
// original name unknown
#ifdef GFX_TOOLS
extern const float r_outdoorUnknownOne;
#else
extern const float r_outdoorUnknownOne = 1.0f;
#endif

// Never called
TOOLS_STATIC void Outdoor_TempHunkAllocatePic() // original name unknown
{
    outdoorGlob.pic = (byte *)RI_Hunk_AllocateTempMemory(262144);
}

// Never called
TOOLS_STATIC void Outdoor_TempHunkFreePic()
{
#line 51
    assert( outdoorGlob.pic );
    RI_Hunk_FreeTempMemory(outdoorGlob.pic);
}

TOOLS_STATIC float Outdoor_TraceHeightInWorld(float x, float y)
{
    float startZ = outdoorGlob.bbox[1][2] + r_outdoorUnknownOne;
    float endZ = outdoorGlob.bbox[0][2] - r_outdoorUnknownOne;
    vec3_t start = { x, y, startZ };
    vec3_t end = { x, y, endZ };
    trace_t trace;
    memset(&trace, 0, sizeof(trace));
    trace.fraction = 1.0f;
    CM_BoxTrace(&trace, start, end, vec3_origin, vec3_origin, 0, 0x2001);
    return (endZ - startZ) * trace.fraction + startZ;
}

TOOLS_STATIC void R_ComputeOutdoorBounds(const GfxWorld *world) // original name unknown
{
    const GfxSurface *surface;
    const srfTriangles_t *tris;
    int surfIter;
    int dimIter;

    ClearBounds(outdoorGlob.bbox[INFIMUM], outdoorGlob.bbox[SUPREMUM]);
    for (surfIter = 0; surfIter != world->surfaceCount; ++surfIter)
    {
        surface = &world->surfaces[surfIter];
#line 91
        assertInt( *surface->data == SF_TRIANGLES, *surface->data );
        if (surface->material->info.gameFlags & 8)
            continue;
        tris = surface->tris;
        ExpandBounds(tris->bounds[0], tris->bounds[1], outdoorGlob.bbox[INFIMUM], outdoorGlob.bbox[SUPREMUM]);
    }
    for (dimIter = 0; dimIter != 3; ++dimIter)
    {
        if (outdoorGlob.bbox[INFIMUM][dimIter] == MAX_WORLD_COORD)
        {
#line 104
            sanity( outdoorGlob.bbox[SUPREMUM][dimIter] == MIN_WORLD_COORD );
            outdoorGlob.bbox[INFIMUM][dimIter] = 0.0f;
            outdoorGlob.bbox[SUPREMUM][dimIter] = 0.0f;
        }
        sanity( outdoorGlob.bbox[SUPREMUM][dimIter] >= outdoorGlob.bbox[INFIMUM][dimIter] );
        if (outdoorGlob.bbox[SUPREMUM][dimIter] - outdoorGlob.bbox[INFIMUM][dimIter] < r_outdoorUnknownOne)
        {
            outdoorGlob.bbox[INFIMUM][dimIter] -= 0.5f;
            outdoorGlob.bbox[SUPREMUM][dimIter] += 0.5f;
        }
        sanity( outdoorGlob.bbox[SUPREMUM][dimIter] > outdoorGlob.bbox[INFIMUM][dimIter] );
    }
}

TOOLS_STATIC void Outdoor_UpdateTransforms()
{
    for (int axis = 0; axis != 3; ++axis)
    {
        outdoorGlob.scale[axis] = (float)(outdoorMapSize[axis] - 1)
            / (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis]);
        outdoorGlob.invScale[axis] = r_outdoorUnknownOne / outdoorGlob.scale[axis];
        outdoorGlob.add[axis] = -(outdoorGlob.scale[axis] * outdoorGlob.bbox[0][axis]);
    }
}

TOOLS_STATIC void Outdoor_SetRendererOutdoorLookupMatrix(GfxWorld *world)
{
    vec3_t scale;
    vec3_t translate;
    for (int axis = 0; axis != 3; ++axis)
    {
        float inverseRange = r_outdoorUnknownOne / (outdoorGlob.bbox[1][axis] - outdoorGlob.bbox[0][axis]);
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

TOOLS_STATIC float R_OutdoorTexelToWorld(int axis, int texel) // original name unknown
{
    return ((float)texel + 0.5f - outdoorGlob.add[axis]) * outdoorGlob.invScale[axis];
}

// never called
TOOLS_STATIC int Outdoor_TransformToTextureClamped(int axis, float world)
{
    return I_clamp(I_ffloor(world * outdoorGlob.scale[axis] + outdoorGlob.add[axis]), 0, outdoorMapSize[axis] - 1);
}

// original name unknown
#ifndef GFX_TOOLS
inline
#endif
void R_OutdoorEncodeHeight(float height, byte *outByte) // original name unknown
{
    int zTexture;

    zTexture = Outdoor_TransformToTextureClamped(2, height);
    *outByte = (byte)zTexture;
#line 177
    assert( zTexture == *outByte );
}
TOOLS_STATIC void Outdoor_ComputeTexels()
{
    byte *pixel;
    float x;
    float y;
    float height;
    int row;
    int column;
    assert( outdoorGlob.pic );
    pixel = outdoorGlob.pic;
    for (row = 0; row != 512; ++row)
    {
        y = R_OutdoorTexelToWorld(1, row);
        for (column = 0; column != 512; ++column)
        {
            x = R_OutdoorTexelToWorld(0, column);
            height = Outdoor_TraceHeightInWorld(x, y);
            R_OutdoorEncodeHeight(height, pixel);
            ++pixel;
        }
    }
}

GfxImage *Image_Register(const char *name, byte semantic, int imageTrack);
#pragma inline_depth(0)
void R_RegisterOutdoorImage(GfxWorld *world)
{
    assert( world );
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
    {
        world->outdoorImage = NULL;
        return;
    }
    R_ComputeOutdoorBounds(world);
    Outdoor_UpdateTransforms();
    Outdoor_SetRendererOutdoorLookupMatrix(world);
    world->outdoorImage = Image_Register("$outdoor", 1, 0);

#line 221
    assert( world->outdoorImage );
}
#pragma inline_depth()

void R_GenerateOutdoorImage(GfxImage *outdoorImage)
{
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
#line 231
        sanityFail( "unreachable" );
    Outdoor_TempHunkAllocatePic();
    Outdoor_ComputeTexels();
    Image_Generate2D(outdoorImage, outdoorGlob.pic, 512, 512, D3DFMT_L8);
    Outdoor_TempHunkFreePic();
}

#ifdef GFX_TOOLS
extern const float r_outdoorUnknownOne = 1.0f;
#else
// original names unknown
void R_OutdoorClear16(unsigned int *out)
{
    out[0] = 0;
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
}

extern const dvar_t *r_zFeather;

bool R_HasFloatZTarget() // original name unknown
{
    return dx.renderTargets[R_RENDERTARGET_FLOAT_Z].colorSurface != 0;
}

Bool R_IsZFeatherActive() // original name unknown
{
    if (r_rendererInUse->current.integer == GFX_RENDERER_DX7)
        return false;
    return r_zFeather->current.enabled;
}

void R_OutdoorNop() // original name unknown
{
}
#endif

int marker_r_outdoor;
