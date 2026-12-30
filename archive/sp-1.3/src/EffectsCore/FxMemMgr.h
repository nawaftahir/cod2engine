#pragma once

#include "fx_shared.h"
#include "../universal/assertive.h"
#include "../universal/com_math.h"

// Every primitive type is carved from 32 KB blocks of the shared effects arena.
struct FxMemBlock
{
	byte data[0x7FF0];
	int iTotalFree;
	void *pNextFree;
	FxMemBlock *pNextBlock;
	FxMemBlock *pPrevBlock;
};

FxMemBlock *FxMem_AllocBlock( FxMemBlock *head, int itemCount, int itemSize );
void FxMem_UnlinkBlock( FxMemBlock *block );
void FxMem_FreeBlock( FxMemBlock *block );
FxMemBlock *FxMem_FreeItem( void *item, unsigned int itemSize );

void Com_Memset( void *dest, int val, int count );

template <class Type>
class FxMemMgr
{
public:
	FxMemMgr()
	{
		mItemsPerBlock = sizeof( ( (FxMemBlock *)0 )->data ) / sizeof( Type );
		mHead = 0;
	}

	void *Alloc( unsigned int size )
	{
		void *ptr;
		FxMemBlock *pBlock;

#line 57
		assert( size == sizeof(Type) );
		for ( pBlock = mHead; pBlock; pBlock = pBlock->pNextBlock )
		{
#line 64
			assert( pBlock != pBlock->pNextBlock );
			if ( pBlock->pNextFree )
			{
				if ( pBlock != mHead )
					MoveToFront( pBlock );
				break;
			}
		}
		if ( !pBlock )
		{
			pBlock = FxMem_AllocBlock( mHead, mItemsPerBlock, size );
			if ( !pBlock )
				return 0;
			mHead = pBlock;
		}
#line 87
		assert( pBlock->pNextFree );
		ptr = pBlock->pNextFree;
#line 90
		assert( (int)((byte*)ptr - pBlock->data) >= 0 );
#line 91
		assert( (byte*)ptr - pBlock->data + size <= sizeof(pBlock->data) );
#line 92
		assert( ((byte*)ptr - pBlock->data) % size == 0 );
		pBlock->pNextFree = *(void **)pBlock->pNextFree;
		pBlock->iTotalFree--;
#line 95
		assert( pBlock->iTotalFree >= 0 );
#ifdef EFFECTSED
		memset( ptr, 0, sizeof( Type ) );
#else
		Com_Memset( ptr, 0, sizeof( Type ) );
#endif
		return ptr;
	}

	void Free( void *item )
	{
		FxMemBlock *block;

		block = FxMem_FreeItem( item, sizeof( Type ) );
		if ( !mHead->pNextFree )
		{
			MoveToFront( block );
			return;
		}
		if ( block->iTotalFree < mItemsPerBlock )
			return;
		if ( block == mHead )
		{
			if ( !block->pNextBlock || !block->pNextBlock->iTotalFree )
				return;
			mHead = block->pNextBlock;
		}
		FxMem_FreeBlock( block );
	}

private:
	void MoveToFront( FxMemBlock *block );

	int mItemsPerBlock;
	FxMemBlock *mHead;
};

template <class T>
void FxMemMgr<T>::MoveToFront( FxMemBlock *block )
{
	FxMem_UnlinkBlock( block );
	block->pPrevBlock = 0;
	block->pNextBlock = mHead;
	mHead->pPrevBlock = block;
	mHead = block;
}

void FxMem_Init();
