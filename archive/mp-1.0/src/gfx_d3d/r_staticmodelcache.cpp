// Static model vertex cache.
#include "gfx.h"

// Retail retail 0x10696d00 (32-byte aligned).
static __declspec(align(32)) static_model_cache_t s_cache;

typedef char cached_vertex_layout[
    (sizeof(XVertexInfo) == 64 && sizeof(GfxSModelCachedVertex) == 64
    && sizeof(GfxSModelCachedVertexDx7) == 24
    && sizeof(GfxStaticModelInstance) == 96
    && offsetof(GfxStaticModelInstance, baseLightingCoords) == 0x54
    && offsetof(SkinBuffers, verts) == 0x2000) ? 1 : -1];

extern DxGlobals dx;
extern int alwaysfails;
void R_ConvertAnimMatToSkelMat(const DObjAnimMat *in, DObjSkelMat *out);
void R_GetRigidTransform(const DObjSkelMat *bone, const float *origin,
    const vec3_t *axis, float scale, vec3_t *out);
int RB_DeriveEntityLights(vec4_t *colors, float sunVisibility,
    const Material *material, D3DLIGHT9 *lights, int maxLights);
void RB_LogPrint(const char *text);
extern "C" void Com_Memcpy(void *out, const void *in, int count);
extern "C" const char *__stdcall DXGetErrorDescription9A(HRESULT hr);

typedef HRESULT (__stdcall *CachedBufferLockFn)(void *, UINT, UINT, void **, DWORD);
typedef HRESULT (__stdcall *CachedBufferUnlockFn)(void *);
typedef ULONG (__stdcall *CachedBufferReleaseFn)(void *);

typedef char cachePublicationLayoutCheck[(sizeof(static_model_tree_t) == 392 &&
    sizeof(static_model_cache_t) == 0xc438 && sizeof(GfxStaticModelSurfaceCached) == 16 &&
    offsetof(static_model_tree_t, nodes) == 12 && offsetof(static_model_tree_t, leafs) == 136 &&
    offsetof(static_model_cache_t, freelist) == 0xc400 &&
    offsetof(static_model_cache_t, usedlist) == 0xc428 &&
    offsetof(static_model_cache_t, stats) == 0xc430 &&
    offsetof(XSurface, vertCount) == 2 && offsetof(XSurface, triCount) == 4 &&
    offsetof(XSurface, triIndices) == 8 && sizeof(SkinStaticModelCachedCmd) == 12) ? 1 : -1];

extern SkinBuffers g_skinBuffers[];

typedef HRESULT (__stdcall *CacheCreateVertexBufferFn)(void *, UINT, DWORD,
    DWORD, int, IDirect3DVertexBuffer9 **, void *);

typedef char smodelCacheIndicesCheck[offsetof(DxGlobals, smodelCacheIndices) == (GFX_VERSION >= 13 ? 0x2dd4 : 0x2dc8) ? 1 : -1];

static void R_LightCachedVertex(const float *normal, const byte *color,
    const D3DLIGHT9 *lights, int lightCount, byte *out);
// A macro: a forceinline helper leaves a stray out-of-line copy.
#if GFX_VERSION >= 13
// 1.3 guards the shared cache VB with critical section 0 (Retail 1002b3f5, 1002b4b3)
void R_EnterCriticalSection(int index);
void R_LeaveCriticalSection(int index);
#define R_CACHE_LOCK() R_EnterCriticalSection(0)
#define R_CACHE_UNLOCK() R_LeaveCriticalSection(0)
#else
#define R_CACHE_LOCK() ((void)0)
#define R_CACHE_UNLOCK() ((void)0)
#endif
#define R_UploadCachedVertices(baseVert, size, vertices, stride) \
    do \
    { \
        R_CACHE_LOCK(); \
        unsigned int lockSize = (size); \
        void *vb = (void *)dx.smodelCacheVb; \
        HRESULT hr = ((CachedBufferLockFn)(*(void ***)vb)[11])( \
            vb, (baseVert) * (stride), lockSize, &data, 0x1000); \
        if (hr < 0) \
        { \
            ri.Printf(0, "********** DirectX failed a call to lock a vertex buffer or an index buffer **********\n"); \
            ri.Printf(0, "********** error information:  %s\n", DXGetErrorDescription9A(hr)); \
            ri.Sys_DirectXFatalError(); \
        } \
        Com_Memcpy(data, (vertices), lockSize); \
        do \
        { \
            RB_LogPrint("dx.smodelCacheVb->Unlock()\n"); \
            vb = (void *)dx.smodelCacheVb; \
            ((CachedBufferUnlockFn)(*(void ***)vb)[12])(vb); \
        } while (alwaysfails != 0); \
        R_CACHE_UNLOCK(); \
    } while (0)
static void R_SkinCachedVertices(const vec3_t *axis, const vec3_t *normalAxis,
    int smodelIndex, int baseVert, int vertCount, const XVertexInfo *src,
    GfxSModelCachedVertex *out);
static void R_SkinCachedVerticesDx7(const vec3_t *axis, int smodelIndex, const vec3_t *normalAxis, int baseVert, int vertCount, const XVertexInfo *src, const Material *material, GfxSModelCachedVertexDx7 *out);
void R_SkinStaticModelCachedCmd(SkinStaticModelCachedCmd *skinCmd, SkinBuffers *skinBuffers);
static void SMC_FreeCachedSurface_r(static_model_cache_t *cache, static_model_tree_t *tree, int nodeIndex, int levelsToLeaf);
static Bool SMC_ForceFreeBlock(static_model_cache_t *cache);
Bool SMC_GetFreeBlockOfSize(static_model_cache_t *cache, int listIndex);
static GfxStaticModelSurfaceCached *SMC_Allocate(static_model_cache_t *cache, int sizeBits);
static void R_CacheStaticModelIndices(const GfxStaticModelSurfaceCached *cached);
GfxStaticModelSurfaceCached *R_CacheStaticModelSurface(GfxStaticSurface *surface,
    const XSurface *xsurf, int smodelIndex, const Material *material);
void R_UsedCachedStaticModelSurface(GfxStaticModelSurfaceCached *surface);
void R_CreateSmodelCacheVertexBuffer();
void SMC_ClearCache();
void R_FlushStaticModelCache();
void R_InitStaticModelCache();
void R_InitStaticModelIndexCache();
void R_ShutdownStaticModelCache();
void R_StaticModelCacheStats_f();
void R_StaticModelCacheFlush_f();
void SMC_UnlinkNode(static_model_node_list_t *node);
void SMC_UnlinkTree(static_model_tree_list_t *node);
void SMC_InsertNode(static_model_node_list_t *node, static_model_node_list_t *list);
void SMC_InsertTree(static_model_tree_list_t *node, static_model_tree_list_t *list);


static void SMC_FreeCachedSurface_r(static_model_cache_t *cache, static_model_tree_t *tree, int nodeIndex, int levelsToLeaf)
{
    static_model_leaf_t *leaf;
    GfxStaticSurface *surface;
    unsigned int lodLevel;

    if (!tree->nodes[nodeIndex].usedVerts)
    {
        leaf = &tree->leafs[((nodeIndex + 1) << levelsToLeaf) - 16];
        SMC_UnlinkNode(&leaf->freenode);
        return;
    }
    tree->nodes[nodeIndex].usedVerts = 0;
    if (!tree->nodes[nodeIndex].inuse)
    {
        SMC_FreeCachedSurface_r(cache, tree, 2 * nodeIndex + 1, levelsToLeaf - 1);
        SMC_FreeCachedSurface_r(cache, tree, 2 * nodeIndex + 2, levelsToLeaf - 1);
        return;
    }
    leaf = &tree->leafs[((nodeIndex + 1) << levelsToLeaf) - 16];
    surface = leaf->surf.surface;
    for (lodLevel = 0; lodLevel < 4; ++lodLevel)
    {
        if (surface->cachedLods[lodLevel] == &leaf->surf)
        {
            surface->cachedLods[lodLevel] = 0;
            break;
        }
    }
    cache->stats.allocatedVerts -= 1 << (levelsToLeaf + 5);
    cache->stats.usedVerts -= leaf->surf.xsurf->vertCount;
    tree->nodes[nodeIndex].inuse = 0;
}

static Bool SMC_ForceFreeBlock(static_model_cache_t *cache)
{
    static_model_tree_t *tree;
    static_model_node_list_t *freenode;
    static_model_node_list_t *freelist;

    tree = (static_model_tree_t *)cache->usedlist.prev;
    if (frontEndDataOut->frameCount - tree->frameCount < 3)
        return 0;
    SMC_FreeCachedSurface_r(cache, tree, 0, 4);
    SMC_UnlinkTree(&tree->usedlist);
    freenode = &tree->leafs[0].freenode;
    freelist = &cache->freelist[0];
    SMC_InsertNode(freenode, freelist);
    return 1;
}

Bool SMC_GetFreeBlockOfSize(static_model_cache_t *cache, int listIndex)
{
    static_model_node_list_t *block;
    static_model_node_list_t *buddy;
    static_model_node_list_t *freelist;
    static_model_tree_t *tree;

    if (!listIndex)
        return SMC_ForceFreeBlock(cache);
    if (cache->freelist[listIndex - 1].next == (intptr_t)&cache->freelist[listIndex - 1]
        && !SMC_GetFreeBlockOfSize(cache, listIndex - 1))
    {
        return 0;
    }
    block = (static_model_node_list_t *)cache->freelist[listIndex - 1].next;
    SMC_UnlinkNode(block);
    tree = &cache->trees[((char *)block - (char *)cache) / (int)sizeof(static_model_tree_t)];
    if (listIndex == 1)
    {
        static_model_tree_list_t *usedlist = &cache->usedlist;
        SMC_InsertTree(&tree->usedlist, usedlist);
    }
    freelist = &cache->freelist[listIndex];
    SMC_InsertNode(block, freelist);
    buddy = &tree->leafs[(1 << (4 - listIndex)) + ((static_model_leaf_t *)block - tree->leafs)].freenode;
    SMC_InsertNode(buddy, freelist);
    return 1;
}

// Retail 1002acd0/215; allocation helper CoD4 name.
static GfxStaticModelSurfaceCached *SMC_Allocate(static_model_cache_t *cache, int sizeBits)
{
    int listIndex = 9 - sizeBits;
    if (cache->freelist[listIndex].next == (intptr_t)&cache->freelist[listIndex]
        && !SMC_GetFreeBlockOfSize(cache, listIndex))
        return 0;
    static_model_node_list_t *block = (static_model_node_list_t *)cache->freelist[listIndex].next;
    SMC_UnlinkNode(block);
    int treeIndex = ((byte *)block - (byte *)cache) / (int)sizeof(static_model_tree_t);
    static_model_tree_t *tree = &cache->trees[treeIndex];
    if (!listIndex)
    {
        static_model_tree_list_t *used = &cache->usedlist;
        SMC_InsertTree(&tree->usedlist, used);
    }
    int leafIndex = (static_model_leaf_t *)block - tree->leafs;
    int nodeIndex = ((leafIndex + 16) >> (4 - listIndex)) - 1;
    tree->nodes[nodeIndex].inuse = 1;
    for (; nodeIndex >= 0; nodeIndex = (nodeIndex - 1) >> 1)
        tree->nodes[nodeIndex].usedVerts += 1 << sizeBits;
    GfxStaticModelSurfaceCached *surface = &tree->leafs[leafIndex].surf;
    surface->baseVertIndex = (treeIndex * 16 + leafIndex) * 32;
    return surface;
}

// Retail 1002adb0: DX9 cached vertices have a 64-byte stride.
static void R_SkinCachedVertices(const vec3_t *axis, const vec3_t *normalAxis,
    int smodelIndex, int baseVert, int vertCount, const XVertexInfo *src,
    GfxSModelCachedVertex *out)
{
    void *data;
    const float *coords = rgp.world->smodelInsts[smodelIndex].baseLightingCoords;
    int count = vertCount;
    unsigned short baseLighting[2];
    baseLighting[0] = (unsigned short)I_fround(coords[0] * 32768.0f);
    baseLighting[1] = (unsigned short)I_fround((coords[1] * 32768.0f));
    for (int vertexIndex = 0; vertexIndex < vertCount; ++vertexIndex)
    {
        const XVertexInfo *in = &src[vertexIndex];
        GfxSModelCachedVertex *vertex = &out[vertexIndex];
        float *xyz = vertex->xyz;
        const float *offset = in->offset;
        const float (*a)[3] = (const float (*)[3])axis;
        xyz[0] = ((offset[2] * a[2][0]) + offset[0] * a[0][0]) + offset[1] * a[1][0] + axis[3][0];
        xyz[1] = ((offset[2] * axis[2][1]) + offset[0] * axis[0][1]) + offset[1] * axis[1][1] + axis[3][1];
        xyz[2] = (((offset[2] * axis[2][2]) + offset[0] * axis[0][2]) + offset[1] * axis[1][2] + axis[3][2]);
        {
            float xn = 0.0f;
            float zn = in->normal[2];
            float yn = in->normal[1];
            xn = in->normal[0];
            float *n = vertex->normal;
            n[0] = (yn * normalAxis[1][0] + zn * normalAxis[2][0]) + xn * normalAxis[0][0];
            n[1] = (((yn * normalAxis[1][1])) + zn * normalAxis[2][1]) + xn * normalAxis[0][1];
            n[2] = (((yn) * normalAxis[1][2]) + (zn * normalAxis[2][2])) + xn * normalAxis[0][2];
        }
        vertex->color = *(const GfxColor *)in->color;
        vertex->texCoord[0] = in->texCoordX;
        vertex->texCoord[1] = in->texCoordY;
        vertex->baseLightingCoords[0] = baseLighting[0];
        vertex->baseLightingCoords[1] = baseLighting[1];
        AxisTransformVector(normalAxis, in->binormal[0], in->binormal[1], in->binormal[2], vertex->binormal);
        AxisTransformVector(normalAxis, in->tangent[0], in->tangent[1], in->tangent[2], vertex->tangent);
    }
    // stand-in: the zero term folds late; it and the paren layers above set the retail x87 order
    R_UploadCachedVertices(baseVert + ((count - vertCount) << 1), vertCount * sizeof(*out), out, sizeof(*out));
}

// Retail 1002b0c0--1002b3bb: ambient plus positive directional light.
static void R_LightCachedVertex(const float *normal, const byte *color,
    const D3DLIGHT9 *lights, int lightCount, byte *out)
{
    vec3_t lighting = {0.0f, 0.0f, 0.0f};
    vec4_t result;
    for (int lightIndex = 0; lightIndex < lightCount; ++lightIndex)
    {
        lighting[0] += lights[lightIndex].Ambient.r;
        lighting[1] += lights[lightIndex].Ambient.g;
        lighting[2] += lights[lightIndex].Ambient.b;
        float xz = lights[lightIndex].Direction.x * normal[0] + lights[lightIndex].Direction.z * normal[2];
        float diffuse = -(xz + lights[lightIndex].Direction.y * normal[1]);
        if (diffuse > 0.0f)
        {
            lighting[0] += diffuse * lights[lightIndex].Diffuse.r;
            lighting[1] += diffuse * lights[lightIndex].Diffuse.g;
            lighting[2] += diffuse * lights[lightIndex].Diffuse.b;
        }
    }
    result[0] = (float)color[2] * lighting[0] * (1.0f / 255.0f);
    result[1] = (float)color[1] * lighting[1] * (1.0f / 255.0f);
    result[2] = (float)color[0] * lighting[2] * (1.0f / 255.0f);
    result[3] = (float)color[3] * (1.0f / 255.0f);
    R_QuantizeCachedColor(result, out);
}

// Retail 1002b3c0: DX7 cached vertices have a 24-byte stride.
static void R_SkinCachedVerticesDx7(const vec3_t *axis, int smodelIndex, const vec3_t *normalAxis, int baseVert, int vertCount, const XVertexInfo *src, const Material *material, GfxSModelCachedVertexDx7 *out)
{
    void *data;
    D3DLIGHT9 lights[8];
    int lightCount = RB_DeriveEntityLights(
        rgp.world->smodelLightingColorTable[smodelIndex],
        rgp.world->smodelLightingSunVisTable[smodelIndex], material, lights, 8);
    for (int vertexIndex = 0; vertexIndex < vertCount; ++vertexIndex)
    {
        vec3_t normal;
        const XVertexInfo *in = &src[vertexIndex];
        GfxSModelCachedVertexDx7 *vertex = &out[vertexIndex];
        float *xyz = vertex->xyz;
        MatrixTransformVector43(in->offset, (const float (*)[3])axis, xyz);
        vertex->texCoord[0] = in->texCoordX;
        vertex->texCoord[1] = in->texCoordY;
        { float yn = 0.0f; float zn = in->normal[2]; yn = in->normal[1]; float xn = in->normal[0]; AxisTransformVector(normalAxis, xn, yn, zn, normal); }
        R_LightCachedVertex(normal, in->color, lights, lightCount, vertex->color.array);
    }
    R_UploadCachedVertices(baseVert, vertCount * sizeof(*out), out, sizeof(*out));
}

/* Name unconfirmed. Retail 1002b630/82: renderer dispatch, kept out of line
   (no callers) and inlined into R_SkinStaticModelCachedCmd. */
void R_SkinCachedVerticesForRenderer(const vec3_t *axis, const vec3_t *normalAxis,
    int baseVert, int vertCount, const XVertexInfo *src, int smodelIndex,
    const Material *material, SkinBuffers *skinBuffers)
{
    if (r_rendererInUse->current.integer == 2)
        R_SkinCachedVerticesDx7(axis, smodelIndex, normalAxis, baseVert, vertCount, src, material, skinBuffers->verts.dx7);
    else
        R_SkinCachedVertices(axis, normalAxis, smodelIndex,
            baseVert, vertCount, src, skinBuffers->verts.dx9);
}

void R_SkinStaticModelCachedCmd(SkinStaticModelCachedCmd *skinCmd, SkinBuffers *skinBuffers)
{
    GfxStaticModelSurfaceCached *cached = skinCmd->cached;
    const XSurface *surface = cached->xsurf;
    const GfxStaticModelInstance *model = &rgp.world->smodelInsts[skinCmd->smodelIndex];
    __declspec(align(16)) DObjSkelMat bone;
    vec3_t axis[4];
    vec3_t normalAxis[3];
    const DObjAnimMat *pose = ri.XModelGetBasePoseBone(model->model, surface->boneOffset);
    R_ConvertAnimMatToSkelMat(pose, &bone);
    R_GetRigidTransform(&bone, model->origin, model->axis, model->scale, axis);
    Vec3NormalizeTo(axis[0], normalAxis[0]);
    Vec3NormalizeTo(axis[1], normalAxis[1]);
    Vec3NormalizeTo(axis[2], normalAxis[2]);
    R_SkinCachedVerticesForRenderer(axis, normalAxis, cached->baseVertIndex,
        surface->vertCount, (const XVertexInfo *)surface->verts, skinCmd->smodelIndex,
        skinCmd->material, skinBuffers);
}

// Retail 1002b790/82: each iteration copies two packed triangles.
static void R_CacheStaticModelIndices(const GfxStaticModelSurfaceCached *cached)
{
    const unsigned int *src = (const unsigned int *)cached->xsurf->triIndices;
    unsigned int base = cached->baseVertIndex;
    unsigned int add = (base << 16) | base;
    unsigned int *dst = (unsigned int *)((byte *)dx.smodelCacheIndices + base * 12);
    int pairs = cached->xsurf->triCount / 2;
    do
    {
        *dst++ = *src++ + add;
        *dst++ = *src++ + add;
        *dst++ = *src++ + add;
    } while (--pairs);
}

// Retail 1002b7f0/193: allocate vertices, upload them, then publish the indices.
GfxStaticModelSurfaceCached *R_CacheStaticModelSurface(GfxStaticSurface *surface,
    const XSurface *xsurf, int smodelIndex, const Material *material)
{
    if (dx.deviceLost)
        return 0;
    if (xsurf->vertCount > 512)
        return 0;
    int sizeBits = 5;
    while (xsurf->vertCount > (1 << sizeBits))
        ++sizeBits;
    GfxStaticModelSurfaceCached *cached = SMC_Allocate(&s_cache, sizeBits);
    if (!cached)
        return 0;
    s_cache.stats.allocatedVerts += 1 << sizeBits;
    s_cache.stats.usedVerts += xsurf->vertCount;
    cached->surface = surface;
    cached->xsurf = xsurf;
    cached->smodelIndex = smodelIndex;
    SkinStaticModelCachedCmd command;
    command.cached = cached;
    command.smodelIndex = smodelIndex;
    command.material = material;
    R_SkinStaticModelCachedCmd(&command, &g_skinBuffers[0]);
    R_CacheStaticModelIndices(cached);
    return cached;
}

// Retail 1002b8c0/87: move the containing tree to the front of the used list.
void R_UsedCachedStaticModelSurface(GfxStaticModelSurfaceCached *surface)
{
    int treeIndex = ((byte *)surface - (byte *)&s_cache) / (int)sizeof(static_model_tree_t);
    static_model_tree_t *tree = &s_cache.trees[treeIndex];
    tree->frameCount = frontEndDataOut->frameCount;
    SMC_UnlinkTree(&tree->usedlist);
    SMC_InsertTree(&tree->usedlist, &s_cache.usedlist);
}

// Retail 1002b920/128: size is captured before the original logging/retry loop.
void R_CreateSmodelCacheVertexBuffer()
{
    int size;

    size = (r_rendererInUse->current.integer == 2 ? 0x24 : 0x40) * 0x10000;
    do
    {
        RB_LogPrint("dx.device->CreateVertexBuffer( size, (0x00000200L) | (0x00000008L), 0, D3DPOOL_DEFAULT, &dx.smodelCacheVb, 0 )\n");
        ((CacheCreateVertexBufferFn)(*(void ***)dx.device)[0x68 / 4])(
            (void *)dx.device, size, 0x208, 0, 0, &dx.smodelCacheVb, 0);
    } while (alwaysfails);
}

void SMC_ClearCache()
{
    static_model_node_list_t *freenode;
    unsigned int listIter;
    unsigned int treeIter;

    memset(&s_cache, 0, sizeof(s_cache));
    s_cache.usedlist.prev = (intptr_t)&s_cache.usedlist;
    s_cache.usedlist.next = (intptr_t)&s_cache.usedlist;
    for (listIter = 0; listIter < 5; ++listIter)
    {
        s_cache.freelist[listIter].prev = (intptr_t)&s_cache.freelist[listIter];
        s_cache.freelist[listIter].next = (intptr_t)&s_cache.freelist[listIter];
    }
    for (treeIter = 0; treeIter < 128; ++treeIter)
    {
        freenode = &s_cache.trees[treeIter].leafs[0].freenode;
        SMC_InsertNode(freenode, &s_cache.freelist[0]);
    }
}

// Retail 100016fd: inlined into R_LoadWorld.
// Retail 1002bac0/10 (Mac debug info name); r_init inlines it.
void R_InitStaticModelCache()
{
    R_CreateSmodelCacheVertexBuffer();
    SMC_ClearCache();
}

void R_InitStaticModelIndexCache()
{
    dx.smodelCacheIndices = (r_index_t *)ri.Hunk_AllocInternal(0xc0000);
}

void R_FlushStaticModelCache()
{
    static_model_tree_t *tree;
    static_model_tree_list_t *next;
    static_model_node_list_t *freenode;

    if (!s_cache.usedlist.next)
        return;
    while (s_cache.usedlist.next != (intptr_t)&s_cache.usedlist)
    {
        tree = (static_model_tree_t *)s_cache.usedlist.next;
        SMC_FreeCachedSurface_r(&s_cache, tree, 0, 4);
        next = (static_model_tree_list_t *)s_cache.usedlist.next;
        SMC_UnlinkTree(next);
        freenode = &tree->leafs[0].freenode;
        SMC_InsertNode(freenode, &s_cache.freelist[0]);
    }
    SMC_ClearCache();
}

// Retail 1002bb60/40 (Mac debug info name); r_init inlines it.
void R_ShutdownStaticModelCache()
{
    R_FlushStaticModelCache();
    if (dx.smodelCacheVb)
        do
        {
            void *vb = (void *)dx.smodelCacheVb;
            ((CachedBufferReleaseFn)(*(void ***)vb)[2])(vb);
            dx.smodelCacheVb = 0;
        } while (alwaysfails);
}

// Retail 1002bb90/84: the denominator is the fixed65536-vertex cache capacity.
void R_StaticModelCacheStats_f()
{
    ri.Printf(0, "%.2f%% of cache is currently allocated.\n",
        s_cache.stats.allocatedVerts * (100.0f / 65536.0f));
    if (s_cache.stats.allocatedVerts)
        ri.Printf(0, "%.2f%% allocated cache vertices are used.\n",
            s_cache.stats.usedVerts * 100.0f / s_cache.stats.allocatedVerts);
}

// Retail 1002bbf0/5: the console callback jumps to the existing real flush.
void R_StaticModelCacheFlush_f()
{
    R_FlushStaticModelCache();
}

/* Names unconfirmed. Retail 1002bc00, 1002bc10 (unlink) and 1002bc20, 1002bc40
   (insert after list head): kept out of line, inlined at every use. */
void SMC_UnlinkNode(static_model_node_list_t *node)
{
    ((static_model_node_list_t *)node->next)->prev = node->prev;
    ((static_model_node_list_t *)node->prev)->next = node->next;
}

void SMC_UnlinkTree(static_model_tree_list_t *node)
{
    ((static_model_tree_list_t *)node->next)->prev = node->prev;
    ((static_model_tree_list_t *)node->prev)->next = node->next;
}

void SMC_InsertNode(static_model_node_list_t *node, static_model_node_list_t *list)
{
    node->prev = (intptr_t)list;
    node->next = list->next;
    list->next = (intptr_t)node;
    ((static_model_node_list_t *)node->next)->prev = (intptr_t)node;
}

void SMC_InsertTree(static_model_tree_list_t *node, static_model_tree_list_t *list)
{
    node->prev = (intptr_t)list;
    node->next = list->next;
    list->next = (intptr_t)node;
    ((static_model_tree_list_t *)node->next)->prev = (intptr_t)node;
}
