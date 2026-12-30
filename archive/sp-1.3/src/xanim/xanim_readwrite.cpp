#ifdef COD2SP
#include "../qcommon/qcommon.h"
#include "../script/script_public.h"
#include "../universal/memfile.h"
#include "../game/g_save.h"
#else // !COD2SP
// Save game code of the singleplayer game; empty in multiplayer.
#endif // COD2SP

#ifdef COD2SP
#define MAX_ANIM_TREE_SIZE 0x10000

unsigned short Scr_ReadOptionalString( MemoryFile *memFile );

/*
==============
MemFile_ArchiveShort

Original names of this function and the next one unknown.
==============
*/
void MemFile_ArchiveShort( MemoryFile *memFile, short *value )
{
	memFile->archiveProc( memFile, 2, value );
}

/*
==============
MemFile_ArchiveFloat
==============
*/
void MemFile_ArchiveFloat( MemoryFile *memFile, float *value )
{
	memFile->archiveProc( memFile, 4, value );
}

/*
==============
XAnimArchiveAnimState
==============
*/
void XAnimArchiveAnimState( XAnimState *state, MemoryFile *memFile )
{
	MemFile_ArchiveFloat( memFile, &state->time );
	MemFile_ArchiveFloat( memFile, &state->oldTime );
	MemFile_ArchiveShort( memFile, &state->cycleCount );
	MemFile_ArchiveShort( memFile, &state->oldCycleCount );
	MemFile_ArchiveFloat( memFile, &state->goalWeight );
	MemFile_ArchiveFloat( memFile, &state->rate );
	MemFile_ArchiveFloat( memFile, &state->goalTime );
	MemFile_ArchiveFloat( memFile, &state->weight );
}

/*
==============
XAnimLoadAnimInfo
==============
*/
void XAnimLoadAnimInfo( XAnimInfo *info, MemoryFile *memFile )
{
	info->notifyIndex = MemFile_ReadShort( memFile );
	info->notifyChild = MemFile_ReadShort( memFile );
	info->notifyType = MemFile_ReadShort( memFile );
	info->notifyName = Scr_ReadOptionalString( memFile );

	XAnimArchiveAnimState( &info->state, memFile );
}

/*
==============
XAnimSaveAnimInfo
==============
*/
void XAnimSaveAnimInfo( XAnimInfo *info, MemoryFile *memFile )
{
	MemFile_WriteShort( memFile, info->notifyIndex );
	MemFile_WriteShort( memFile, info->notifyChild );
	MemFile_WriteShort( memFile, info->notifyType );

	if ( info->notifyName )
	{
		MemFile_WriteByte( memFile, 1 );
		MemFile_WriteCString( memFile, SL_ConvertToString( info->notifyName ) );
	}
	else
	{
		MemFile_WriteByte( memFile, 0 );
	}

	XAnimArchiveAnimState( &info->state, memFile );
}

/*
==============
XAnimLoadAnimTree
==============
*/
void XAnimLoadAnimTree( XAnimTree_s *tree, MemoryFile *memFile )
{
	int i;
	XAnimInfo *info;
	char infoBits[MAX_ANIM_TREE_SIZE / 8];

	if ( tree->anims->size > MAX_ANIM_TREE_SIZE )
	{
		Com_Error( ERR_DROP, "MAX_ANIM_TREE_SIZE exceeded" );
	}

	MemFile_ReadData( memFile, ( ( tree->anims->size - 1 ) >> 3 ) + 1, infoBits );

	for ( i = 0; i < tree->anims->size; i++ )
	{
		if ( infoBits[i >> 3] & ( 1 << ( i & 7 ) ) )
		{
			info = XAnimAllocInfo( tree, i );
			XAnimLoadAnimInfo( info, memFile );
		}
	}
}

/*
==============
XAnimSaveAnimTree
==============
*/
void XAnimSaveAnimTree( const XAnimTree_s *tree, MemoryFile *memFile )
{
	int i;
	int infoBitsSize;
	char infoBits[MAX_ANIM_TREE_SIZE / 8];

	if ( tree->anims->size > MAX_ANIM_TREE_SIZE )
	{
		Com_Error( ERR_DROP, "MAX_ANIM_TREE_SIZE exceeded" );
	}

	infoBitsSize = ( ( tree->anims->size - 1 ) >> 3 ) + 1;
	memset( infoBits, 0, infoBitsSize );

	for ( i = 0; i < tree->anims->size; i++ )
	{
		if ( tree->infoArray[i] )
		{
			infoBits[i >> 3] |= 1 << ( i & 7 );
		}
	}

	MemFile_WriteData( memFile, infoBitsSize, infoBits );

	for ( i = 0; i < tree->anims->size; i++ )
	{
		if ( tree->infoArray[i] )
		{
			XAnimSaveAnimInfo( &g_xAnimInfo[tree->infoArray[i]], memFile );
		}
	}
}

#endif // COD2SP