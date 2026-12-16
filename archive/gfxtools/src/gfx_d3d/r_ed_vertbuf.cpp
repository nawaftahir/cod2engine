// Editor vertex buffers of the tools renderer: one free list of vertex runs per material.
// Shape and several names from KisakCOD radiant/r_ed_vertbuf.cpp; retail 1000f250-10010620. Function names unconfirmed.
#include "r_local.h"
#include "gfx.h"

#define ED_VERTBUF_VERTEX_COUNT 0x10000
#define ED_VERTBUF_POOL_GRANULARITY 256
#define ED_VERTBUF_MAX_VERTEX_BUFFERS 256

// a run of unused vertices, lastIndex included
struct EdVertBufSlot
{
    unsigned short firstIndex;
    unsigned short lastIndex;
    EdVertBufSlot *next;
};

// buffer is the index into editorGlobals.vb plus one
struct EdVertBufPool
{
    unsigned short buffer;
    EdVertBufSlot *slots;
    EdVertBufPool *next;
};

struct EdMaterialVertBuf
{
    Material *material;
    EdVertBufPool *pools;
    EdMaterialVertBuf *next;
};

struct EditorGlobals
{
    EdMaterialVertBuf *matVertBufs;
    EdMaterialVertBuf unusedVertBuf;
    unsigned short vbCount;
    IDirect3DVertexBuffer9 *vb[ED_VERTBUF_MAX_VERTEX_BUFFERS];
};

union EdVertHandle
{
    struct
    {
        unsigned short firstIndex;
        unsigned short buffer;
    } s;
    unsigned int handle;
};

static EditorGlobals editorGlobals = { 0 };

void R_Error(errorParm_t code, const char *fmt, ...);
const char *R_ErrorDescription(HRESULT hr);
























static EdVertBufSlot *R_EdAllocSlot(unsigned short firstIndex, int vertCount)
{
    assert( vertCount > 0 );
    assert( vertCount <= ED_VERTBUF_VERTEX_COUNT );
    EdVertBufSlot *slot = new EdVertBufSlot;

    sanity( slot );
    slot->firstIndex = firstIndex;
    slot->lastIndex = firstIndex + vertCount - 1;
    assert( slot->lastIndex >= slot->firstIndex );
    return slot;
}

static void R_EdFreeSlot(EdVertBufSlot *slot)
{
    delete slot;
}





static EdVertBufPool *R_EdAllocPool(unsigned short buffer)
{
    assert( buffer );
    EdVertBufPool *pool = new EdVertBufPool;

    sanity( pool );
    pool->buffer = buffer;
    pool->slots = NULL;
    return pool;
}

static void R_EdFreePool(EdVertBufPool *pool)
{
    delete pool;
}

static void R_EdFreePoolList(EdVertBufPool *pool)
{
    while (pool)
    {
        EdVertBufPool *nextPool = pool->next;
        EdVertBufSlot *slot = pool->slots;
        while (slot)
        {
            EdVertBufSlot *nextSlot = slot->next;
            R_EdFreeSlot(slot);
            slot = nextSlot;
        }
        R_EdFreePool(pool);
        pool = nextPool;
    }
}

static EdMaterialVertBuf *R_EdAllocMaterialVertBuf(Material *material)
{
    EdMaterialVertBuf *matVertBuf = new EdMaterialVertBuf;
    matVertBuf->material = material;
    matVertBuf->pools = NULL;
    matVertBuf->next = editorGlobals.matVertBufs;
    editorGlobals.matVertBufs = matVertBuf;
    return matVertBuf;
}

static void R_EdFreeMaterialVertBuf(EdMaterialVertBuf *matVertBuf)
{
    delete matVertBuf;
}

static EdMaterialVertBuf *R_EdGetMaterialVertBuf(Material *material)
{
    for (EdMaterialVertBuf *matVertBuf = editorGlobals.matVertBufs; matVertBuf; matVertBuf = matVertBuf->next)
    {
        if (matVertBuf->material == material)
            return matVertBuf;
    }
    return R_EdAllocMaterialVertBuf(material);
}

static unsigned int R_EdMakeHandle(unsigned short buffer, unsigned short firstIndex)
{
    EdVertHandle ev;













    assertMsg( buffer > 0 && buffer <= editorGlobals.vbCount, va("%i %i", buffer, editorGlobals.vbCount) );
    ev.s.buffer = buffer;
    ev.s.firstIndex = firstIndex;
    return ev.handle;
}

void R_EdGetVertexBuffer(unsigned int handle, IDirect3DVertexBuffer9 **vb, unsigned short *firstIndex);





static void R_EdWriteVertices(unsigned int handle, int vertCount, const vec3_t *xyz, const vec3_t *tangent, const vec3_t *binormal, const vec3_t *normal, const vec2_t *texCoord, const GfxColor *color)
{
    IDirect3DVertexBuffer9 *vb;
    void *lockedBuf;
    unsigned short firstIndex;
    assert( handle );
    assert( vertCount > 0 );
    assert( xyz );
    assert( tangent );
    assert( binormal );
    assert( normal );
    assert( texCoord );
    assert( color );
    R_EdGetVertexBuffer(handle, &vb, &firstIndex);

    assert( vb );
    int offset = firstIndex * sizeof(GfxVertex);

    R_DX_CALL(vb->Lock( offset, vertCount * sizeof( GfxVertex ), &lockedBuf, D3DLOCK_NOOVERWRITE ));
    GfxVertex *verts = (GfxVertex *)lockedBuf;
    for (int i = 0; i < vertCount; ++i)
    {
        VectorCopy(xyz[i], verts[i].xyzw);
        verts[i].xyzw[3] = 1.0f;
        VectorCopy(normal[i], verts[i].normal);
        verts[i].color = color[i];
        Vector2Copy(texCoord[i], verts[i].texCoord);
        VectorCopy(binormal[i], verts[i].binormal);
        VectorCopy(tangent[i], verts[i].tangent);
    }
    R_DX_CALL(vb->Unlock());
}






// Takes a free run of exactly vertCount vertices.
static unsigned int R_EdAllocExactSlot(EdMaterialVertBuf *matVertBuf, int vertCount)
{
    assert( matVertBuf );
    for (EdVertBufPool *pool = matVertBuf->pools; pool; pool = pool->next)
    {
        EdVertBufSlot *slot;
        for (EdVertBufSlot **prev = &pool->slots; (slot = *prev) != NULL; prev = &slot->next)
        {
            if (slot->lastIndex - slot->firstIndex == vertCount - 1)
            {
                unsigned int handle = R_EdMakeHandle(pool->buffer, slot->firstIndex);
                *prev = slot->next;
                R_EdFreeSlot(slot);
                return handle;
            }
        }
    }
    return 0;
}











// Cuts vertCount vertices from the free run that wastes the least.
static unsigned int R_EdAllocBestSlot(EdMaterialVertBuf *matVertBuf, int vertCount, int wasteMin)
{
    assert( matVertBuf );
    EdVertBufPool *poolBest = NULL;
    EdVertBufSlot *slotBest = NULL;
    int wasteBest = INT_MAX;
    unsigned int handle;
    for (EdVertBufPool *pool = matVertBuf->pools; pool; pool = pool->next)
    {
        for (EdVertBufSlot *slot = pool->slots; slot; slot = slot->next)
        {
            int waste = slot->lastIndex - slot->firstIndex + 1 - vertCount;
            if (waste == 0)
            {
                assert( (vertCount % ED_VERTBUF_POOL_GRANULARITY) == 0 );
                handle = R_EdAllocExactSlot(matVertBuf, vertCount);
                assert( handle );
                return handle;
            }
            if (waste >= wasteMin && waste < wasteBest)
            {
                slotBest = slot;
                poolBest = pool;
                wasteBest = waste;
            }
        }
    }
    if (!poolBest)
        return 0;

    sanity( slotBest );
    sanity( wasteBest < ED_VERTBUF_VERTEX_COUNT );
    sanity( slotBest->lastIndex - slotBest->firstIndex + 1 > vertCount );
    handle = R_EdMakeHandle(poolBest->buffer, slotBest->firstIndex);
    slotBest->firstIndex += vertCount;

    sanity( slotBest->firstIndex >= vertCount );
    return handle;
}






static void R_EdCreateVertexBuffer()
{
    sanity( editorGlobals.vbCount <= ED_VERTBUF_MAX_VERTEX_BUFFERS );
    if (editorGlobals.vbCount == ED_VERTBUF_MAX_VERTEX_BUFFERS)
        R_Error(ERR_FATAL, "ED_VERTBUF_MAX_VERTEX_BUFFERS (%i) exceeded");
    if (editorGlobals.vbCount >= ED_VERTBUF_MAX_VERTEX_BUFFERS - 2)
        MessageBoxA(NULL, "Save your work NOW!\nThe geometry buffer is almost full.  If it becomes full, the program will exit and your work will be lost.\nRe-optimizing geometry will probably make this problem go away for a while.", "WARNING", MB_ICONWARNING);
    HRESULT hr = dx.device->CreateVertexBuffer(ED_VERTBUF_VERTEX_COUNT * sizeof(GfxVertex), D3DUSAGE_DYNAMIC | D3DUSAGE_WRITEONLY, 0, D3DPOOL_DEFAULT, &editorGlobals.vb[editorGlobals.vbCount], NULL);
    if (FAILED(hr))
        R_Error(ERR_FATAL, "Couldn't create another editor vertex buffer: %s", R_ErrorDescription(hr));
    ++editorGlobals.vbCount;
    EdVertBufPool *pool = R_EdAllocPool(editorGlobals.vbCount);
    pool->slots = R_EdAllocSlot(0, ED_VERTBUF_VERTEX_COUNT);
    pool->slots->next = NULL;
    pool->next = editorGlobals.unusedVertBuf.pools;
    editorGlobals.unusedVertBuf.pools = pool;
}














// Gives the material a new pool of at least minVertCount vertices.
static void R_EdGrowMaterialVertBuf(EdMaterialVertBuf *matVertBuf, int minVertCount)
{
    EdVertHandle ev;

    assert( matVertBuf );
    assert( minVertCount > 0 );
    int snappedVertCount = (minVertCount + ED_VERTBUF_POOL_GRANULARITY - 1) & ~(ED_VERTBUF_POOL_GRANULARITY - 1);


    sanity( snappedVertCount > 0 && snappedVertCount <= ED_VERTBUF_VERTEX_COUNT );
    sanity( (snappedVertCount % ED_VERTBUF_POOL_GRANULARITY) == 0 );

    sanity( editorGlobals.unusedVertBuf.material == NULL );
    sanity( editorGlobals.unusedVertBuf.next == NULL );
    ev.handle = R_EdAllocBestSlot(&editorGlobals.unusedVertBuf, snappedVertCount, 0);
    if (!ev.handle)
    {
        R_EdCreateVertexBuffer();
        ev.handle = R_EdAllocBestSlot(&editorGlobals.unusedVertBuf, snappedVertCount, 0);
        sanity( ev.handle );
    }
    EdVertBufPool *pool = R_EdAllocPool(ev.s.buffer);
    pool->slots = R_EdAllocSlot(ev.s.firstIndex, snappedVertCount);
    pool->slots->next = NULL;
    pool->next = matVertBuf->pools;
    matVertBuf->pools = pool;
}





void R_EdReserveVertices(Material *material, int vertCount)
{
    EdMaterialVertBuf *matVertBuf = R_EdGetMaterialVertBuf(material);
    sanity( matVertBuf );
    while (vertCount > ED_VERTBUF_VERTEX_COUNT)
    {
        R_EdGrowMaterialVertBuf(matVertBuf, ED_VERTBUF_VERTEX_COUNT);
        vertCount -= ED_VERTBUF_VERTEX_COUNT;
    }
    R_EdGrowMaterialVertBuf(matVertBuf, vertCount);
}






unsigned int R_EdAllocVertices(Material *material, int vertCount, const vec3_t *xyz, const vec3_t *tangent, const vec3_t *binormal, const vec3_t *normal, const vec2_t *texCoord, const GfxColor *color)
{
    assert( material );
    assert( vertCount > 0 );
    assert( vertCount <= ED_VERTBUF_VERTEX_COUNT );
    EdMaterialVertBuf *matVertBuf = R_EdGetMaterialVertBuf(material);

    sanity( matVertBuf );
    unsigned int handle = R_EdAllocExactSlot(matVertBuf, vertCount);
    if (handle)
    {
        R_EdWriteVertices(handle, vertCount, xyz, tangent, binormal, normal, texCoord, color);
        return handle;
    }
    handle = R_EdAllocBestSlot(matVertBuf, vertCount, 1);
    if (handle)
    {
        R_EdWriteVertices(handle, vertCount, xyz, tangent, binormal, normal, texCoord, color);
        return handle;
    }
    R_EdGrowMaterialVertBuf(matVertBuf, vertCount);



    sanity( matVertBuf );
    sanity( matVertBuf->pools );
    sanity( matVertBuf->pools->slots );
    sanityMsg( matVertBuf->pools->slots->lastIndex - matVertBuf->pools->slots->firstIndex + 1 >= vertCount, va("%i %i %i", matVertBuf->pools->slots->lastIndex, matVertBuf->pools->slots->firstIndex, vertCount) );
    handle = R_EdAllocBestSlot(matVertBuf, vertCount, 1);

    sanityInt( handle, vertCount );
    R_EdWriteVertices(handle, vertCount, xyz, tangent, binormal, normal, texCoord, color);
    return handle;







}




// Joins a freed run with the free runs next to it; false when there are none.
static bool R_EdMergeFreedSlot(EdVertBufPool *pool, int vertCount, EdVertHandle ev)
{
    if (!pool)
        return false;
    int lastFreedIndex = ev.s.firstIndex + vertCount;
    sanity( lastFreedIndex > 0 && lastFreedIndex <= ED_VERTBUF_VERTEX_COUNT );
    EdVertBufSlot *mergedSlot = NULL;
    for (EdVertBufSlot **prev = &pool->slots; *prev; prev = &(*prev)->next)
    {
        EdVertBufSlot *slot = *prev;
        if (slot->firstIndex == lastFreedIndex)
        {
            if (mergedSlot)
            {
                sanity( mergedSlot->lastIndex == lastFreedIndex - 1 );
                mergedSlot->lastIndex = slot->lastIndex;
                *prev = slot->next;
                R_EdFreeSlot(slot);
                return true;
            }
            slot->firstIndex = ev.s.firstIndex;
            mergedSlot = slot;
        }
        else if (slot->lastIndex == ev.s.firstIndex - 1)
        {
            if (mergedSlot)
            {

                sanity( mergedSlot->firstIndex == ev.s.firstIndex );
                mergedSlot->lastIndex = slot->lastIndex + vertCount;
                *prev = slot->next;
                R_EdFreeSlot(slot);
                return true;
            }
            slot->lastIndex += vertCount;
            mergedSlot = slot;
        }
    }
    if (mergedSlot)
        return true;
    return false;
}







static void R_EdFreeMaterialVertices(EdMaterialVertBuf *matVertBuf, int vertCount, unsigned int handle)
{
    EdVertHandle ev;
    ev.handle = handle;
    assert( matVertBuf );
    EdVertBufPool *pool;
    for (pool = matVertBuf->pools; pool; pool = pool->next)
    {
        if (pool->buffer == ev.s.buffer)
            break;
    }
    if (!R_EdMergeFreedSlot(pool, vertCount, ev))
    {
        if (!pool)
        {
            pool = R_EdAllocPool(ev.s.buffer);
            pool->next = matVertBuf->pools;
            matVertBuf->pools = pool;
        }
        EdVertBufSlot *slot = R_EdAllocSlot(ev.s.firstIndex, vertCount);
        slot->next = pool->slots;
        pool->slots = slot;
    }
}





void R_EdFreeVertices(Material *material, int vertCount, unsigned int handle)
{
    assert( vertCount > 0 );
    assert( vertCount <= ED_VERTBUF_VERTEX_COUNT );
    EdMaterialVertBuf *matVertBuf = R_EdGetMaterialVertBuf(material);

    sanity( matVertBuf );
    R_EdFreeMaterialVertices(matVertBuf, vertCount, handle);
}





void R_EdShutdownVertexBuffers()
{
    EdMaterialVertBuf *matVertBuf = editorGlobals.matVertBufs;
    while (matVertBuf)
    {
        EdMaterialVertBuf *next = matVertBuf->next;
        R_EdFreePoolList(matVertBuf->pools);
        R_EdFreeMaterialVertBuf(matVertBuf);
        matVertBuf = next;
    }
    editorGlobals.matVertBufs = NULL;
    sanity( editorGlobals.unusedVertBuf.next == NULL );
    R_EdFreePoolList(editorGlobals.unusedVertBuf.pools);
    editorGlobals.unusedVertBuf.pools = NULL;
    while (editorGlobals.vbCount)
    {
        --editorGlobals.vbCount;

        sanity( editorGlobals.vb[editorGlobals.vbCount] );
        editorGlobals.vb[editorGlobals.vbCount]->Release();
    }
}


void R_EdGetVertexBuffer(unsigned int handle, IDirect3DVertexBuffer9 **vb, unsigned short *firstIndex)
{
    EdVertHandle ev;
    ev.handle = handle;
    assert( vb );
    assert( firstIndex );
    *vb = editorGlobals.vb[ev.s.buffer - 1];
    *firstIndex = ev.s.firstIndex;
}
