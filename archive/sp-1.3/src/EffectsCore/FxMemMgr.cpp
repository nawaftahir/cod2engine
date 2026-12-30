#include "FxMemMgr.h"

void Com_DPrintf( const char *fmt, ... );

#define SIZEOF( x ) sizeof( x )

// Every effects pool draws 32 KB blocks from one fixed arena. A block's free
// items form a list threaded through their first word; iTotalFree < 0 marks
// the block itself as unused.
ALIGNED(128) static FxMemBlock FxMemPool[64];
static int fx_memHighWater = 0;

void FxMem_Init()
{
	FxMemBlock *pBlock;
	int iOfs;

	for ( pBlock = FxMemPool, iOfs = 0; iOfs < SIZEOF( FxMemPool ); pBlock++, iOfs += sizeof( FxMemBlock ) )
		pBlock->iTotalFree = -1;
}

// Block management names are unknown; these describe what each does.
FxMemBlock *FxMem_AllocBlock( FxMemBlock *head, int iTotalElems, int sizePerElem )
{
	FxMemBlock *pBlock;
	int iOfs;

#line 59
	assert( iTotalElems <= 0x7FFF );

	for ( pBlock = FxMemPool, iOfs = 0; iOfs < SIZEOF( FxMemPool ); pBlock++, iOfs += sizeof( FxMemBlock ) )
	{
		if ( pBlock->iTotalFree < 0 )
		{
			if ( fx_memHighWater < iOfs + (int)sizeof( FxMemBlock ) )
				fx_memHighWater = iOfs + sizeof( FxMemBlock );
			pBlock->iTotalFree = iTotalElems;
			for ( iOfs = 0; iOfs < iTotalElems - 1; iOfs++ )
				*(byte **)( pBlock->data + iOfs * sizePerElem ) = pBlock->data + ( iOfs + 1 ) * sizePerElem;
			*(byte **)( pBlock->data + iOfs * sizePerElem ) = 0;
			pBlock->pNextFree = pBlock;
			if ( head )
				head->pPrevBlock = pBlock;
			pBlock->pNextBlock = head;
			pBlock->pPrevBlock = 0;
			return pBlock;
		}
	}
#ifndef EFFECTSED
	Com_DPrintf( "^1Out of effects memory!\n" );
#endif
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
	int i;
	FxMemBlock *pBlock;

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
	pBlock->pNextFree = ptr;
	pBlock->iTotalFree++;
	return pBlock;
}

int marker_FxMemMgr;
