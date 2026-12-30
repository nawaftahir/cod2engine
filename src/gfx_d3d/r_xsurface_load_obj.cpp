#ifdef COD2RAD
#include "r_rad_local.h"
#include "../xanim/xanim_public.h"
#include "../universal/q_header_static.h"
#define EQUAL_EPSILON 0.001f
#else
#include "r_local.h"
#include "gfx.h"
#include "r_names.h"
#include <universal/com_math.h>
#endif
#include "buf_read.h"

static void XModelReadBlendInfo(const byte **pos, XBlendInfo *blend, int *partBits) // original name unknown
{
    int boneIndex;
    int boneOffset;
    boneIndex = Buf_Read<short>(pos);
    partBits[boneIndex >> 5] |= 1 << (boneIndex & 31);
    boneOffset = boneIndex << 6;
    blend->boneOffset = (short)boneOffset;
    assert( boneOffset == blend->boneOffset );
    blend->offset[0] = Buf_Read<float>(pos);
    blend->offset[1] = Buf_Read<float>(pos);
    blend->offset[2] = Buf_Read<float>(pos);
    blend->boneWeight = Buf_Read<unsigned short>(pos);
}

XSurface *XModelReadSurface(XModel *model, int *partBits, const byte **pos, Alloc_t Alloc)
{
    XSurface *surface;
    union
    {
        XVertexInfo *verts;
        XBlendInfo *blend;
    };
    int boneIndex;
    int blendBoneIndex;
    int blendBoneOffset;
    int blendCount;
    int size;
    int vertIndex;
    int weightIndex;
    int triIndex;
    int allocCount;
    byte numWeights;
    surface = (XSurface *)Alloc(sizeof(XSurface));
    model->memUsage += sizeof(XSurface);
    surface->tileMode = **pos;
    ++*pos;
    surface->vertCount = Buf_Read<short>(pos);
    surface->triCount = Buf_Read<short>(pos);
    boneIndex = Buf_Read<short>(pos);
    if (boneIndex == -1)
    {
        blendCount = Buf_Read<short>(pos);
        surface->boneOffset = -1;
        size = surface->vertCount * sizeof(XVertexInfo) + blendCount * sizeof(XBlendInfo);
        byte *vertPtr = (byte *)Alloc(size);
        model->memUsage += size;
        surface->verts = (XVertexBuffer *)vertPtr;
        verts = (XVertexInfo *)vertPtr;
    }
    else
    {
#line 81
        assert( sizeof( DObjSkelMat ) * boneIndex == static_cast< short >( sizeof( DObjSkelMat ) * boneIndex ) );
        surface->boneOffset = (short)(sizeof(DObjSkelMat) * boneIndex);
        partBits[boneIndex >> 5] |= 1 << (boneIndex & 31);
        size = surface->vertCount * sizeof(XVertexInfo);
        byte *vertPtr = (byte *)Alloc(size);
        model->memUsage += size;
        surface->verts = (XVertexBuffer *)vertPtr;
        verts = (XVertexInfo *)vertPtr;
    }
    for (vertIndex = 0; vertIndex < surface->vertCount; ++vertIndex)
    {
        verts->normal[0] = Buf_Read<float>(pos);
        verts->normal[1] = Buf_Read<float>(pos);
        verts->normal[2] = Buf_Read<float>(pos);
        verts->color[0] = (*pos)[0];
        verts->color[1] = (*pos)[1];
        verts->color[2] = (*pos)[2];
        verts->color[3] = (*pos)[3];
        *pos += 4;
        verts->texCoordX = Buf_Read<float>(pos);
        verts->texCoordY = Buf_Read<float>(pos);
        verts->binormal[0] = Buf_Read<float>(pos);
        verts->binormal[1] = Buf_Read<float>(pos);
        verts->binormal[2] = Buf_Read<float>(pos);
        verts->tangent[0] = Buf_Read<float>(pos);
        verts->tangent[1] = Buf_Read<float>(pos);
        verts->tangent[2] = Buf_Read<float>(pos);
        vec3_t check;
        check[0] = DotProduct(verts->normal, verts->tangent);
        check[1] = DotProduct(verts->tangent, verts->binormal);
        check[2] = DotProduct(verts->binormal, verts->normal);

#line 130
        assert( Vec3CompareEpsilon( check, vec3_origin ) );
        if (boneIndex == -1)
        {
            numWeights = **pos;
            ++*pos;
            verts->numWeights = numWeights;
            blendBoneIndex = Buf_Read<short>(pos);
            partBits[blendBoneIndex >> 5] |= 1 << (blendBoneIndex & 31);
            blendBoneOffset = blendBoneIndex << 6;
            verts->boneOffset = (short)blendBoneOffset;

#line 143
            assert( blendBoneOffset == verts->boneOffset );
            verts->offset[0] = Buf_Read<float>(pos);
            verts->offset[1] = Buf_Read<float>(pos);
            verts->offset[2] = Buf_Read<float>(pos);
            if (numWeights)
            {
                verts->boneWeight = **pos;
                ++*pos;
                ++verts;
                for (weightIndex = 0; weightIndex < numWeights; ++weightIndex)
                {
                    XModelReadBlendInfo(pos, blend, partBits);
                    ++blend;
                }
            }
            else
            {
                ++verts;
            }
        }
        else
        {
            verts->offset[0] = Buf_Read<float>(pos);
            verts->offset[1] = Buf_Read<float>(pos);
            verts->offset[2] = Buf_Read<float>(pos);
            ++verts;
        }
    }

    allocCount = (surface->triCount + 1) & ~1;
    size = (surface->triCount * 3 + 3) * sizeof(unsigned short);
    surface->triIndices = (int (*)[4])Alloc(size);

#line 188
    assert( surface->triIndices );
    for (triIndex = 0; triIndex < surface->triCount * 3; ++triIndex)
        ((unsigned short *)surface->triIndices)[triIndex] = Buf_Read<unsigned short>(pos);
    if (allocCount != surface->triCount)
    {
#line 199
        sanity( allocCount == surface->triCount + 1 );
        ((unsigned short *)surface->triIndices)[triIndex] = ((unsigned short *)surface->triIndices)[triIndex - 1];
        ((unsigned short *)surface->triIndices)[triIndex + 1] = ((unsigned short *)surface->triIndices)[triIndex - 1];
        ((unsigned short *)surface->triIndices)[triIndex + 2] = ((unsigned short *)surface->triIndices)[triIndex - 1];
        ++surface->triCount;
    }
    return surface;
}

#ifndef COD2RAD
int marker_r_xsurface_load_obj;
#endif
