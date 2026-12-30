#include "r_local.h"
#define LargeLocal LargeLocal_placeholder
#include "gfx.h"
#undef LargeLocal
#include "r_image.h"
#include <string.h>
#include <math.h>
#ifdef GFX_TOOLS
struct GfxRawImage;
void Image_GetRawPixels(const char *imageName, GfxRawImage *image);
#else
class LargeLocal
{
public:
    LargeLocal( int size );
    ~LargeLocal();
    void *GetBuf();
private:
    int pos;
    int reserved[3];
};
#endif
#define PATH_SEP '\\'
extern "C" const vec3_t vec3_origin;
extern infoParm_t infoParms[];
int R_HashString(const char *string);
mnode_t *R_PointInLeaf(const vec_t *point);
int R_CullPointAndRadius(const vec_t *origin, float radius,
    const DpvsPlane *planes, int planeCount);
void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes);
int R_PickMaterial(const vec_t *org, const vec_t *dir, char *name, char *surfaceFlags, char *contents, size_t charLimit);
bool R_ValidXModelName(const char *name);
float FresnelTerm(float n0, float n1, float cosIncidentAngle);
#ifndef GFX_TOOLS
bool R_CullBoxLeaf(const float *bounds, DpvsPlane *planes,
    int planeCount, int stackLevel);
#endif

int R_HashAssetName(const char *name)
{
    int hash;
#ifndef GFX_TOOLS
    int pos;
    int mult;

    hash = 0;
    mult = 119;
    for (pos = 0; name[pos]; pos++)
    {
        hash += name[pos] * mult;
        mult++;
    }
#else
    const char *pos;

    hash = 0;
    for (pos = name; *pos; ++pos)
    {
#line 37
        assertMsg( *pos < 'A' || *pos > 'Z', name );
        assertMsg( *pos != PATH_SEP || *pos == '/', name );
        hash += *pos * (pos - name + 119);
    }
#endif
    return hash;
}


int R_HashString(const char *string)
{
    int hash = 0;
    int multiplier = 119;
    for (int index = 0; string[index]; ++index)
    {
        hash += (string[index] | 0x20) * multiplier;
        ++multiplier;
    }
    return hash;
}

mnode_t *R_PointInLeaf(const vec_t *point)
{
    mnode_t *node;
    const cplane_t *plane;
    int side;

#line 75
    assert( point );
    assert( rgp.world );
    node = rgp.world->nodes;
    while (node->contents == -1)
    {
        plane = node->u.node.plane;
        if (DotProduct(plane->normal, point) <= plane->dist)
            side = 1;
        else
            side = 0;
        node = node->u.node.children[side];
    }
    return node;
}

int R_CullPointAndRadius(const vec_t *pt, float radius,
    const DpvsPlane *clipPlanes, int clipPlaneCount)
{
    for (int i = 0; i < clipPlaneCount; ++i)
    {
        float distance = DotProduct(pt, clipPlanes[i].coeffs) + clipPlanes[i].coeffs[3];
        if (distance < -radius)
            return 2;
    }
    return 0;
}

void R_ConvertColorToBytes(const vec_t *colorFloat, byte *colorBytes)
{
    if (!colorFloat)
    {
        *(int *)colorBytes = -1;
        return;
    }
    colorBytes[0] = (byte)(colorFloat[2] * 255.0f);
    colorBytes[1] = (byte)(colorFloat[1] * 255.0f);
    colorBytes[2] = (byte)(colorFloat[0] * 255.0f);
    colorBytes[3] = (byte)(colorFloat[3] * 255.0f);
}

#ifdef GFX_TOOLS
void R_UploadLightmap(int lmapIndex, const byte *pixels)
{
#line 132
    assert( rgp.world );
    assert( lmapIndex >= 0 && lmapIndex < rgp.world->lightmapCount );
    Image_UploadBaseLevel(rgp.world->lightmaps[lmapIndex][0], pixels, D3DFMT_A8R8G8B8);
}

void R_GetImagePixels(const char *imageName, GfxRawImage *image)
{
    Image_GetRawPixels(imageName, image);
}
#endif

int R_PickMaterial(const vec_t *org, const vec_t *dir, char *name, char *surfaceFlags, char *contents, size_t charLimit)
{
    trace_t trace;
    vec3_t end;
    int index;
    int surfaceFlagsLen;
    int contentsLen;
    int i;

#ifdef GFX_TOOLS
    end[0] = dir[0] * 262144.0f + org[0];
    end[1] = dir[1] * 262144.0f + org[1];
    end[2] = dir[2] * 262144.0f + org[2];
#else
    VectorMA(org, 262144.0f, dir, end);
#endif
    ri.CM_BoxTrace(&trace, org, end, vec3_origin, vec3_origin, 0, 0xf83fff7);
    if (trace.startsolid || trace.allsolid || trace.fraction == 1.0f || !trace.material)
        return 0;
    strcpy(name, trace.material);
    surfaceFlags[0] = 0;
    surfaceFlags[charLimit - 1] = 0;
    contents[0] = 0;
    contents[charLimit - 1] = 0;
    index = (trace.surfaceFlags >> 20) & 0x1f;
    if (index > 0 && index < 23)
        strncpy(surfaceFlags, infoParms[index - 1].name, charLimit);
    else
        strncpy(surfaceFlags, "^1default^7", charLimit);
    if (surfaceFlags[charLimit - 1])
        return 0;
    surfaceFlagsLen = strlen(surfaceFlags);
    if (trace.contents & 1)
        strncpy(contents, "solid", charLimit);
    else
        strncpy(contents, "^3nonsolid^7", charLimit);
    if (contents[charLimit - 1])
        return 0;
    contentsLen = strlen(contents);
    for (i = 22; infoParms[i].name; ++i)
    {
        if (infoParms[i].surfaceFlags & trace.surfaceFlags)
        {
            surfaceFlags[surfaceFlagsLen++] = ' ';
            strncpy(&surfaceFlags[surfaceFlagsLen], infoParms[i].name, charLimit - surfaceFlagsLen);
            if (surfaceFlags[charLimit - 1])
                return 0;
            surfaceFlagsLen += strlen(&surfaceFlags[surfaceFlagsLen]);
        }
        if (infoParms[i].contents & trace.contents)
        {
            contents[contentsLen++] = ' ';
            strncpy(&contents[contentsLen], infoParms[i].name, charLimit - contentsLen);
            if (contents[charLimit - 1])
                return 0;
            contentsLen += strlen(&contents[contentsLen]);
        }
    }
    return 1;
}

bool R_ValidXModelName(const char *name)
{
    if (strlen(name) >= 0x40)
        return false;
    return !strnicmp(name, "xmodel", 6) && (name[6] == '/' || name[6] == '\\');
}

#pragma intrinsic(fabs, sin, tan)

float FresnelTerm(float n0, float n1, float cosIncidentAngle)
{
    double incidentAngle;
    double refractedAngle;
    double sinRefracted;
    double angleDiff;
    double angleSum;
    double sinSum;
    double tanSum;
    double rs;
    double rp;
    float reflectance;

#line 237
    sanityFloat( cosIncidentAngle >= -1, cosIncidentAngle );
    sanityFloat( cosIncidentAngle <= 1, cosIncidentAngle );
#ifdef GFX_TOOLS
    cosIncidentAngle = (float)fabs(cosIncidentAngle);
#else
    cosIncidentAngle = I_fabs(cosIncidentAngle);
#endif
    incidentAngle = acos(cosIncidentAngle);
    sinRefracted = sin(incidentAngle) * (n0 / n1);
    if (sinRefracted > 1.0)
        sinRefracted = 1.0;
    else if (sinRefracted < -1.0)
        sinRefracted = -1.0;
    refractedAngle = asin(sinRefracted);
    angleSum = incidentAngle + refractedAngle;
    sinSum = sin(angleSum);

#line 251
    sanityFloat( sinSum != 0, sinSum );
    angleDiff = incidentAngle - refractedAngle;
    rs = sin(angleDiff) / sinSum;
    tanSum = tan(angleSum);

#line 257
    sanityFloat( tanSum != 0, tanSum );
    rp = tan(angleDiff) / tanSum;
    reflectance = (rs * rs + rp * rp) * 0.5;
    if (reflectance < 0.0f)
        reflectance = 0.0f;
    if (reflectance > 1.0f)
        reflectance = 1.0f;
    return reflectance;
}

int marker_r_utils;

#ifndef GFX_TOOLS
LargeLocal::LargeLocal(int size)
{
    pos = ri.HiAlloc(size);
}

LargeLocal::~LargeLocal()
{
    ri.HiSetOffset(pos);
}

void *LargeLocal::GetBuf()
{
    return ri.HiOffToPtr(pos);
}
#endif
