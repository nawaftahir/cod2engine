// Editor scene of the tools renderer: model instances and the mesh and model surfaces the editor queues each frame.
// Shape and several names from KisakCOD radiant/r_ed_scene.cpp; retail 1000dbb0-1000f1c0. Function names unconfirmed.
#include "r_local.h"
#include <stdlib.h>
#include "com_math.h"
#define RB_BACKEND_HELPERS_LATER
#include "gfx.h"
#undef RB_BACKEND_HELPERS_LATER
#include "r_material.h"
#include "rb_tess.h"
#include "rb_backend.h"
#include "rb_drawargs.h"
#include "rb_state.h"

#define ED_MAX_MODEL_INST 0x4000
#define ED_MAX_SCENE_MESHES 0x40000
#define ED_MAX_SCENE_MODELS 0x4000
#define ED_MAX_FACE_INDICES 186

enum EdSurfType
{
    ED_SURF_MODEL = 1,
    ED_SURF_MESH = 2
};

struct EdModelInst
{
    GfxSceneEntity sceneEnt;
    GfxEntity ent;
    bool inuse;
};

struct EdMapGlobals
{
    int modelInstMax;
    EdModelInst modelInst[ED_MAX_MODEL_INST];
};
// the first two fields are shared with EdModelSurf (sort order)
struct EdMesh
{
    const Material *material;
    int techType;
    unsigned int vertHandle;
    unsigned short vertCount;
    unsigned short indexCount;
    const unsigned short *indices;
};
struct EdModelSurf
{
    const Material *material;
    int techType;
    const surfaceType_t *surf;
    EdModelInst *modelInst;
};
struct EdSurf
{
    EdSurfType type;
    union
    {
        EdMesh *mesh;
        EdModelSurf *modelSurf;
    } u;
};
struct EdSceneGlobals
{
    int sceneMeshCount;
    EdMesh sceneMeshes[ED_MAX_SCENE_MESHES];
    int sceneModelCount;
    EdModelSurf sceneModels[ED_MAX_SCENE_MODELS];
    unsigned int sceneSurfCount;
    EdSurf sceneSurfs[ED_MAX_SCENE_MESHES + ED_MAX_SCENE_MODELS];
    int firstSurf;
    int frameCount;
};
// triangle fans over one face
static const unsigned short edFaceIndices[ED_MAX_FACE_INDICES] =
{
    1, 2, 0, 2, 3, 0, 3, 4, 0, 4, 5, 0, 5, 6, 0, 6, 7, 0,
    7, 8, 0, 8, 9, 0, 9, 10, 0, 10, 11, 0, 11, 12, 0, 12, 13, 0,
    13, 14, 0, 14, 15, 0, 15, 16, 0, 16, 17, 0, 17, 18, 0, 18, 19, 0,
    19, 20, 0, 20, 21, 0, 21, 22, 0, 22, 23, 0, 23, 24, 0, 24, 25, 0,
    25, 26, 0, 26, 27, 0, 27, 28, 0, 28, 29, 0, 29, 30, 0, 30, 31, 0,
    31, 32, 0, 32, 33, 0, 33, 34, 0, 34, 35, 0, 35, 36, 0, 36, 37, 0,
    37, 38, 0, 38, 39, 0, 39, 40, 0, 40, 41, 0, 41, 42, 0, 42, 43, 0,
    43, 44, 0, 44, 45, 0, 45, 46, 0, 46, 47, 0, 47, 48, 0, 48, 49, 0,
    49, 50, 0, 50, 51, 0, 51, 52, 0, 52, 53, 0, 53, 54, 0, 54, 55, 0,
    55, 56, 0, 56, 57, 0, 57, 58, 0, 58, 59, 0, 59, 60, 0, 60, 61, 0,
    61, 62, 0, 62, 63, 0,
};
static const unsigned short edBackFaceIndices[ED_MAX_FACE_INDICES] =
{
    2, 1, 0, 3, 2, 0, 4, 3, 0, 5, 4, 0, 6, 5, 0, 7, 6, 0,
    8, 7, 0, 9, 8, 0, 10, 9, 0, 11, 10, 0, 12, 11, 0, 13, 12, 0,
    14, 13, 0, 15, 14, 0, 16, 15, 0, 17, 16, 0, 18, 17, 0, 19, 18, 0,
    20, 19, 0, 21, 20, 0, 22, 21, 0, 23, 22, 0, 24, 23, 0, 25, 24, 0,
    26, 25, 0, 27, 26, 0, 28, 27, 0, 29, 28, 0, 30, 29, 0, 31, 30, 0,
    32, 31, 0, 33, 32, 0, 34, 33, 0, 35, 34, 0, 36, 35, 0, 37, 36, 0,
    38, 37, 0, 39, 38, 0, 40, 39, 0, 41, 40, 0, 42, 41, 0, 43, 42, 0,
    44, 43, 0, 45, 44, 0, 46, 45, 0, 47, 46, 0, 48, 47, 0, 49, 48, 0,
    50, 49, 0, 51, 50, 0, 52, 51, 0, 53, 52, 0, 54, 53, 0, 55, 54, 0,
    56, 55, 0, 57, 56, 0, 58, 57, 0, 59, 58, 0, 60, 59, 0, 61, 60, 0,
    62, 61, 0, 63, 62, 0,
};
static EdMapGlobals edMapGlobals = { 0 };
static EdSceneGlobals edSceneGlobals = { 0 };
void R_Error(errorParm_t code, const char *fmt, ...);
void Com_Memset(void *dest, int val, int count);
void R_ClearScene();
void R_ClearSceneEntityRecord(GfxSceneEntity *sceneEnt);
void R_UpdateXModelBounds(GfxSceneEntity *sceneEnt, const GfxEntity *ent);
void R_SkinSceneEnt(GfxSceneEntity *sceneEnt, GfxEntity *ent);
void R_AddCmdDrawEditorSurfs(int firstSurf, int surfCount);
void R_EdGetVertexBuffer(unsigned int handle, IDirect3DVertexBuffer9 **vb, unsigned short *firstIndex);
void AxisCopy(const vec3_t in[3], vec3_t out[3]);
void MatrixIdentity44(float out[4][4]);
int XSurfaceGetNumVerts(const XSurface_s *surface);
int XSurfaceGetNumTris(const XSurface_s *surface);
void XSurfaceGetVerts(const XSurface_s *surf, DObjSkelMat_s *boneMatrix, float *pVert, float *pTexCoord, float *pNormal);
void XSurfaceGetTris(const XSurface_s *surface, unsigned short *indices, short firstVert);
int RB_SetIndexData(const unsigned short *indices, int indexCount);
void RB_DrawTechnique(int vertDeclType, const GfxDrawPrimArgs *args);
void RB_BeginSurface(const Material *material, int techType, int lmapIndex);
void RB_EndSurface();
void RB_SetWorldMatrixForEntity(const GfxEntity *entity);
void RB_ChangedWorldMatrix(float worldScale);
GfxCodeMatrix *RB_GetActiveWorldMatrix();
void RB_TessXModelSkinned(const surfaceType_t *surf);
void RB_TessXModelRigid(const surfaceType_t *surf);
void R_EdBeginSurfs()
{
    if (edSceneGlobals.frameCount != frontEndDataOut->frameCount)
    {
        R_ClearScene();
        edSceneGlobals.frameCount = frontEndDataOut->frameCount;
        edSceneGlobals.sceneMeshCount = 0;
        edSceneGlobals.sceneModelCount = 0;
        edSceneGlobals.sceneSurfCount = 0;
        for (int i = 0; i < edMapGlobals.modelInstMax; ++i)
        {
            edMapGlobals.modelInst[i].sceneEnt.cullState = 0;
            edMapGlobals.modelInst[i].sceneEnt.surfCount = 0;
        }
    }
    edSceneGlobals.firstSurf = edSceneGlobals.sceneSurfCount;
}
static int R_EdCompareSurfs(const void *a, const void *b)
{
    const EdSurf *surf0 = (const EdSurf *)a;
    const EdSurf *surf1 = (const EdSurf *)b;
    int diff = surf0->u.mesh->material->info.sortedIndex - surf1->u.mesh->material->info.sortedIndex;
    if (diff)
        return diff;
    diff = surf0->u.mesh->techType - surf1->u.mesh->techType;
    if (diff)
        return diff;
    return (surf0->type == ED_SURF_MESH ? surf0->u.mesh->vertHandle : 0) - (surf1->type == ED_SURF_MESH ? surf1->u.mesh->vertHandle : 0);
}
void R_EdEndSurfs()
{
    int surfCount = edSceneGlobals.sceneSurfCount - edSceneGlobals.firstSurf;
    if (surfCount)
    {
        qsort(&edSceneGlobals.sceneSurfs[edSceneGlobals.firstSurf], surfCount, sizeof(edSceneGlobals.sceneSurfs[0]), R_EdCompareSurfs);
        R_AddCmdDrawEditorSurfs(edSceneGlobals.firstSurf, surfCount);
    }
}
void R_EdAddMesh(MaterialHandle handle, int techType, int vertCount, unsigned int vertHandle, int indexCount, const unsigned short *indices);




void R_EdAddFace(MaterialHandle handle, int techType, int vertCount, unsigned int vertHandle)
{
    assertInt( vertCount >= 3 && (vertCount - 2) * 3 <= ARRAY_COUNT( edFaceIndices ), vertCount );
    R_EdAddMesh(handle, techType, vertCount, vertHandle, (vertCount - 2) * 3, edFaceIndices);
}


void R_EdAddBackFace(MaterialHandle handle, int techType, int vertCount, unsigned int vertHandle)
{
    assertInt( vertCount >= 3 && (vertCount - 2) * 3 <= ARRAY_COUNT( edBackFaceIndices ), vertCount );
    R_EdAddMesh(handle, techType, vertCount, vertHandle, (vertCount - 2) * 3, edBackFaceIndices);
}







void R_EdAddMesh(MaterialHandle handle, int techType, int vertCount, unsigned int vertHandle, int indexCount, const unsigned short *indices)
{
    assert( techType >= 0 );
    const Material *material = Material_FromHandle(handle);

    sanity( material );
    if (techType < 34 && !material->techniqueSet->techniques[techType])
        return;
    if (edSceneGlobals.sceneMeshCount == ED_MAX_SCENE_MESHES)
        return;
    EdMesh *mesh = &edSceneGlobals.sceneMeshes[edSceneGlobals.sceneMeshCount++];
    mesh->material = material;
    mesh->techType = techType;
    mesh->vertHandle = vertHandle;
    mesh->vertCount = vertCount;



    assert( mesh->vertCount == vertCount );
    mesh->indexCount = indexCount;
    assert( mesh->indexCount == indexCount );
    mesh->indices = indices;

    sanity( edSceneGlobals.sceneSurfCount < ARRAY_COUNT( edSceneGlobals.sceneSurfs ) );
    EdSurf *edSurf = &edSceneGlobals.sceneSurfs[edSceneGlobals.sceneSurfCount++];
    edSurf->type = ED_SURF_MESH;
    edSurf->u.mesh = mesh;
}





// Returns the instance number, counted from one.
int R_EdAddModelInst(XModel *model, const orientation_t *orient, float scale)
{
    int instanceIndex;

    assert( model );
    if (ri.XModelBad(model))
        return 0;
    for (instanceIndex = 0; instanceIndex < edMapGlobals.modelInstMax; ++instanceIndex)
    {
        if (!edMapGlobals.modelInst[instanceIndex].inuse)
            break;
    }
    if (instanceIndex == edMapGlobals.modelInstMax)
    {
        if (edMapGlobals.modelInstMax == ED_MAX_MODEL_INST)
            R_Error(ERR_FATAL, "too many models in map");
        if (edMapGlobals.modelInstMax == ED_MAX_MODEL_INST - 16)
            MessageBoxA(NULL, "This map is dangerously close to the model limit.\nAdding any more models may cause the editor to exit without saving.\n", "WARNING", MB_ICONWARNING);
        ++edMapGlobals.modelInstMax;
    }
    edMapGlobals.modelInst[instanceIndex].inuse = true;
    GfxSceneEntity *sceneEnt = &edMapGlobals.modelInst[instanceIndex].sceneEnt;
    GfxEntity *ent = &edMapGlobals.modelInst[instanceIndex].ent;
    ent->reType = RT_XMODEL;
    ent->renderFxFlags = 0;
    Byte4Set(ent->materialRGBA, 255, 255, 255, 255);
    VectorCopy(orient->origin, ent->origin);
    AxisCopy(orient->axis, ent->axis);
    ent->scale = scale;
    R_ClearSceneEntityRecord(sceneEnt);
    sceneEnt->u.model = model;
    return instanceIndex + 1;
}















void R_EdRemoveModelInst(int instanceHandle)
{
    assert( instanceHandle > 0 && instanceHandle <= edMapGlobals.modelInstMax );
    assert( edMapGlobals.modelInst[instanceHandle - 1].inuse );
    edMapGlobals.modelInst[instanceHandle - 1].inuse = false;
    edMapGlobals.modelInst[instanceHandle - 1].sceneEnt.u.model = NULL;
    while (edMapGlobals.modelInstMax > 0 && !edMapGlobals.modelInst[edMapGlobals.modelInstMax - 1].inuse)
        --edMapGlobals.modelInstMax;
}







void R_EdMoveModelInst(int instanceHandle, const orientation_t *orient, float scale)
{
    assert( instanceHandle > 0 && instanceHandle <= edMapGlobals.modelInstMax );
    assert( edMapGlobals.modelInst[instanceHandle - 1].inuse );
    EdModelInst *modelInst = &edMapGlobals.modelInst[instanceHandle - 1];
    VectorCopy(orient->origin, modelInst->ent.origin);
    AxisCopy(orient->axis, modelInst->ent.axis);
    modelInst->ent.scale = scale;
}








// Bounds relative to the origin, with the model scale applied on top.
void R_EdGetModelInstBounds(int instanceHandle, float *mins, float *maxs)
{
    assert( instanceHandle > 0 && instanceHandle <= edMapGlobals.modelInstMax );
    assert( edMapGlobals.modelInst[instanceHandle - 1].inuse );
    GfxEntity *ent = &edMapGlobals.modelInst[instanceHandle - 1].ent;
    GfxSceneEntity *sceneEnt = &edMapGlobals.modelInst[instanceHandle - 1].sceneEnt;
    int mark = ri.Hunk_HideTempMemory();
    R_UpdateXModelBounds(sceneEnt, ent);
    R_SkinSceneEnt(sceneEnt, ent);
    if (!sceneEnt->surfCount)
    {
        VectorCopy(ent->origin, mins);
        VectorCopy(ent->origin, maxs);
    }
    else
    {
        vec3_t delta;

        VectorSubtract(sceneEnt->curMins, ent->origin, delta);
        VectorMA(ent->origin, ent->scale, delta, mins);
        VectorSubtract(sceneEnt->curMaxs, ent->origin, delta);
        VectorMA(ent->origin, ent->scale, delta, maxs);
    }
    sceneEnt->cullState = 0;
    sceneEnt->surfCount = 0;
    ri.Hunk_ClearTempMemory();
    ri.Hunk_ShowTempMemory(mark);
}







static void R_EdAddModelSurf(const surfaceType_t *surf, const Material *material, EdModelInst *modelInst, int techType)
{
    assert( surf );
    assertInt( *surf == SF_XMODEL_SKINNED || *surf == SF_XMODEL_RIGID, *surf );

    assert( material );
    if (techType < 34 && !material->techniqueSet->techniques[techType])
        return;
    if (edSceneGlobals.sceneModelCount == ED_MAX_SCENE_MODELS)
        return;
    EdModelSurf *modelSurf = &edSceneGlobals.sceneModels[edSceneGlobals.sceneModelCount++];
    modelSurf->material = material;
    modelSurf->techType = techType;
    modelSurf->surf = surf;
    modelSurf->modelInst = modelInst;




    sanity( edSceneGlobals.sceneSurfCount < ARRAY_COUNT( edSceneGlobals.sceneSurfs ) );
    EdSurf *edSurf = &edSceneGlobals.sceneSurfs[edSceneGlobals.sceneSurfCount++];
    edSurf->type = ED_SURF_MODEL;
    edSurf->u.modelSurf = modelSurf;
}















void R_EdAddModel(int instanceHandle, MaterialHandle handle, int techType, const unsigned int *color)
{
    assert( instanceHandle > 0 && instanceHandle <= edMapGlobals.modelInstMax );
    assert( edMapGlobals.modelInst[instanceHandle - 1].inuse );
    EdModelInst *modelInst = &edMapGlobals.modelInst[instanceHandle - 1];
    GfxEntity *ent = &modelInst->ent;
    R_UpdateXModelBounds(&modelInst->sceneEnt, ent);
    R_SkinSceneEnt(&modelInst->sceneEnt, ent);
    surfaceType_t *surf = modelInst->sceneEnt.surfs;
    for (int surfIndex = 0; surfIndex < modelInst->sceneEnt.surfCount; ++surfIndex)
    {
        const Material *material = modelInst->sceneEnt.materials[surfIndex];
        if (color)
        {
            *(unsigned int *)ent->materialRGBA = *color;
            if (*surf == SF_XMODEL_SKINNED)
            {
                int vertCount = XSurfaceGetNumVerts(((GfxModelSkinnedSurface *)surf)->surf.xsurf);
                GfxModelSkinnedSurface *skinSurf = (GfxModelSkinnedSurface *)surf;
                for (int vertIndex = 0; vertIndex < vertCount; ++vertIndex)
                    *(unsigned int *)&skinSurf->skinnedVert.dx9[vertIndex].color = *color;
            }
        }
        else
        {
            Byte4Set(ent->materialRGBA, 255, 255, 255, 255);
        }
        if (handle)
            material = Material_FromHandle(handle);
        R_EdAddModelSurf(surf, material, modelInst, techType);
        if (*surf == SF_XMODEL_SKINNED)
        {
            surf = (surfaceType_t *)((GfxModelSkinnedSurface *)surf + 1);
        }
        else
        {









            assertInt( *surf == SF_XMODEL_RIGID, *surf );
            surf = (surfaceType_t *)((GfxModelRigidSurface *)surf + 1);
        }
    }
}

// Draws the collected indices from the bound editor vertex buffer.
static void RB_DrawEditorIndices(unsigned short minVert, unsigned short maxVert)
{
    GfxDrawPrimArgs args;

    tess.finishedFilling = true;
    args.u.buf.baseIndex = RB_SetIndexData(tess.indices, tess.indexCount);
    args.firstVertexFromBase = minVert;
    args.vertexCount = maxVert - minVert + 1;
    args.u.buf.baseVertex = 0;
    args.primCount = tess.indexCount / 3;
    RB_DrawTechnique(0, &args);
    tess.indexCount = 0;
    tess.finishedFilling = false;
}

























void RB_DrawEditorSurfs(int firstSurf, int surfCount)
{
    unsigned short minVert = 0xffff;
    unsigned short maxVert = 0;
    IDirect3DVertexBuffer9 *vb = NULL;
    IDirect3DVertexBuffer9 *prevVb = NULL;
    const EdSurf *edSurf = &edSceneGlobals.sceneSurfs[firstSurf];
    for (int surfIndex = 0; surfIndex < surfCount; ++surfIndex, ++edSurf)
    {
        const EdMesh *mesh;
        const EdModelSurf *modelSurf;
        const surfaceType_t *surf;
        const Material *material;
        int techType;
        int indexCount;
        unsigned short firstIndex;

        if (edSurf->type == ED_SURF_MESH)
        {
            mesh = edSurf->u.mesh;
            modelSurf = NULL;
            R_EdGetVertexBuffer(mesh->vertHandle, &vb, &firstIndex);
            material = mesh->material;
            techType = mesh->techType;
            indexCount = mesh->indexCount;
            surf = NULL;
        }
        else
        {
            assertInt( edSurf->type == ED_SURF_MODEL, edSurf->type );
            modelSurf = edSurf->u.modelSurf;
            mesh = NULL;
            vb = NULL;
            firstIndex = 0;
            material = modelSurf->material;
            techType = modelSurf->techType;
            surf = modelSurf->surf;
            if (*surf == SF_XMODEL_SKINNED)
            {
                indexCount = XSurfaceGetNumTris(((const GfxModelSkinnedSurface *)surf)->surf.xsurf) * 3;
            }
            else
            {


                assertInt( *surf == SF_XMODEL_RIGID, *surf );
                indexCount = XSurfaceGetNumTris(((const GfxModelRigidSurface *)surf)->surf.xsurf) * 3;
            }
        }
        if (vb != prevVb || material != tess.material || techType != tess.techType || indexCount + tess.indexCount > 0xFF80 / 2)
        {
            if (prevVb)
            {
                RB_DrawEditorIndices(minVert, maxVert);
                minVert = 0xffff;
                maxVert = 0;
            }
            else
            {
                if (tess.indexCount || tess.optimizedIndexCount)
                    RB_EndSurface();
                MatrixIdentity44((float (*)[4])RB_GetActiveWorldMatrix());
                RB_ChangedWorldMatrix(1.0f);
            }
            RB_BeginSurface(material, techType, 0);
            if (vb)
                RB_SetStreamSource(0, vb, 0, sizeof(GfxVertex));
            prevVb = vb;
        }
        if (mesh)
        {





            sanity( !modelSurf );
            if (minVert > firstIndex)
                minVert = firstIndex;
            if (maxVert < firstIndex + mesh->vertCount - 1)
                maxVert = firstIndex + mesh->vertCount - 1;
            for (int index = 0; index < mesh->indexCount; ++index)
                tess.indices[tess.indexCount + index] = mesh->indices[index] + firstIndex;
            tess.indexCount += mesh->indexCount;
        }
        else
        {

            sanity( modelSurf );
            sanity( modelSurf->surf );
            sanityInt( *surf == SF_XMODEL_SKINNED || *surf == SF_XMODEL_RIGID, *surf );
            sanity( tess.indexCount == 0 );
            sanity( tess.optimizedIndexCount == 0 );
            sanity( tess.vertexCount == 0 );
            if (*surf == SF_XMODEL_SKINNED)
            {
                RB_SetWorldMatrixForEntity(&modelSurf->modelInst->ent);
                RB_TessXModelSkinned(surf);
                RB_TessOverflow();
            }
            else
            {
                backEnd.currentEntity = &modelSurf->modelInst->ent;
                if (*(int *)modelSurf->modelInst->ent.materialRGBA == -1)
                {
                    RB_TessXModelRigid(surf);
                }
                else
                {
                    vec4_t color;
                    vec4_t savedColor;

                    color[0] = modelSurf->modelInst->ent.materialRGBA[0] * (1.0f / 255.0f);
                    color[1] = modelSurf->modelInst->ent.materialRGBA[1] * (1.0f / 255.0f);
                    color[2] = modelSurf->modelInst->ent.materialRGBA[2] * (1.0f / 255.0f);
                    color[3] = modelSurf->modelInst->ent.materialRGBA[3] * (1.0f / 255.0f);
                    const float *current = RB_GetCodeConstant(155);
                    savedColor[0] = current[0];
                    savedColor[1] = current[1];
                    savedColor[2] = current[2];
                    savedColor[3] = current[3];
                    RB_SetCodeConstantVec4(155, color);
                    RB_TessXModelRigid(surf);
                    RB_SetCodeConstantVec4(155, savedColor);
                }
                backEnd.currentEntity = NULL;
            }
        }
    }
    if (vb)
        RB_DrawEditorIndices(minVert, maxVert);
    else if (tess.indexCount || tess.optimizedIndexCount)
        RB_EndSurface();
    MatrixIdentity44((float (*)[4])RB_GetActiveWorldMatrix());
    RB_ChangedWorldMatrix(1.0f);
}











// Copies the triangles of the model in its base pose; returns the index count, 0 when they do not fit.
int R_EdGetModelTris(XModel *model, vec3_t *verts, int vertLimit, unsigned short *indices, int indexLimit)
{
    DObjModel_s dobjModel;
    __declspec(align(16)) DObjSkelMat_s boneMatrix[128];
    int partBits[4];
    XSurface_s **surfaces;
    int *surfPartBits;

    assert( model );
    assert( verts );
    assert( indices );
    assert( vertLimit > 0 );
    assert( vertLimit <= USHRT_MAX + 1 );
    assert( indexLimit > 0 );
    if (ri.XModelBad(model))
        return 0;
    DObj *obj = (DObj *)ri.Z_MallocInternal(100);
    dobjModel.model = model;
    dobjModel.boneName = NULL;
    dobjModel.ignoreCollision = 0;
    ri.DObjCreate(&dobjModel, 1, NULL, (char *)obj, 0);
    char *skel = (char *)ri.Z_MallocInternal(ri.DObjGetAllocSkelSize(obj));
    ri.DObjCreateSkel(obj, skel, 0);
    Com_Memset(partBits, 255, sizeof(partBits));
    ri.slot128(obj, partBits);
    ri.slot129(obj, partBits);
    ri.slot136(obj, partBits, boneMatrix);
    int vertCount = 0;
    int indexCount = 0;
    int surfCount = ri.XModelGetSurfaces(model, &surfaces, 0, &surfPartBits);
    for (int surfIndex = 0; surfIndex < surfCount; ++surfIndex)
    {
        int surfVertCount = XSurfaceGetNumVerts(surfaces[surfIndex]);
        int surfIndexCount = XSurfaceGetNumTris(surfaces[surfIndex]) * 3;
        if (vertCount + surfVertCount > vertLimit || indexCount + surfIndexCount > indexLimit)
        {
            ri.Z_FreeInternal(skel);
            ri.Z_FreeInternal(obj);
            return 0;
        }
        XSurfaceGetVerts(surfaces[surfIndex], boneMatrix, verts[vertCount], NULL, NULL);
        XSurfaceGetTris(surfaces[surfIndex], &indices[indexCount], vertCount);
        vertCount += surfVertCount;
        indexCount += surfIndexCount;
    }
    ri.Z_FreeInternal(skel);
    ri.Z_FreeInternal(obj);
    return indexCount;
}
