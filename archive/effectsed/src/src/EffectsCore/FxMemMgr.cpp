#include "FxMemMgr.h"

// Every effects pool draws 32 KB blocks from one fixed arena. A block's free
// items form a list threaded through their first word; freeCount < 0 marks
// the block itself as unused.
#define SIZEOF( x ) sizeof( x )
int fxMemMgr_unreferenced; // unreferenced; its name is not known
ALIGNED(128) static FxMemBlock FxMemPool[64];
static int fx_memHighWater = 0;

void FxMem_Init()
{
	unsigned int iOfs;

	for ( iOfs = 0; iOfs < SIZEOF( FxMemPool ); iOfs += sizeof( FxMemBlock ) )
		( (FxMemBlock *)( (char *)FxMemPool + iOfs ) )->iTotalFree = -1;
}

// Block management names are unknown; these describe what each does.
FxMemBlock *FxMem_AllocBlock( FxMemBlock *head, int iTotalElems, int sizePerElem )
{
	FxMemBlock *pBlock;
	unsigned int iOfs;
	int i;

#line 59
	assert( iTotalElems <= 0x7FFF );

	pBlock = FxMemPool;
	for ( iOfs = 0; iOfs < SIZEOF( FxMemPool ); iOfs += sizeof( FxMemBlock ), pBlock++ )
	{
		if ( ( (FxMemBlock *)( (char *)FxMemPool + iOfs ) )->iTotalFree < 0 )
		{
			if ( fx_memHighWater < (int)( iOfs + sizeof( FxMemBlock ) ) )
				fx_memHighWater = iOfs + sizeof( FxMemBlock );
			pBlock->iTotalFree = iTotalElems;
			for ( i = 0; i < iTotalElems - 1; i++ )
				*(byte **)( pBlock->data + i * sizePerElem ) = pBlock->data + ( i + 1 ) * sizePerElem;
			*(byte **)( pBlock->data + i * sizePerElem ) = 0;
			pBlock->pNextFree = pBlock;
			if ( head )
				head->pPrevBlock = pBlock;
			pBlock->pNextBlock = head;
			pBlock->pPrevBlock = 0;
			return pBlock;
		}
	}
	return 0;
}

void FxMem_UnlinkBlock( FxMemBlock *block )
{
	if ( block->pPrevBlock )
		block->pPrevBlock->pNextBlock = block->pNextBlock;
	if ( block->pNextBlock )
		block->pNextBlock->pPrevBlock = block->pPrevBlock;
	block->pPrevBlock = 0;
	block->pNextBlock = 0;
}

void FxMem_FreeBlock( FxMemBlock *block )
{
	FxMem_UnlinkBlock( block );
	block->iTotalFree = -1;
}

// Returns an item to the block that holds it.
FxMemBlock *FxMem_FreeItem( void *ptr, unsigned int sizePerElem )
{
	int iOfs;
	FxMemBlock *pBlock;
	unsigned int i;

	iOfs = (char *)ptr - (char *)FxMemPool;
#line 168
	assert( iOfs >= 0 && iOfs < SIZEOF( FxMemPool ) );
	pBlock = (FxMemBlock *)( (char *)FxMemPool + ( iOfs & ~0x7FFF ) );
	i = iOfs & 0x7FFF;
#line 176
	assert( i % sizePerElem == 0 );
#line 177
	assert( pBlock->data + i == ptr );
	*(void **)ptr = pBlock->pNextFree;
	pBlock->iTotalFree++;
	pBlock->pNextFree = ptr;
	return pBlock;
}
