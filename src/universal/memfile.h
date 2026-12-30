#pragma once
#include "assertive.h"

struct MemoryFile
{
	unsigned char *buffer;
	int bufferSize;
	int bytesUsed;
	bool errorOnOverflow;
	bool memoryOverflow;
	void (*archiveProc)( MemoryFile *memFile, int bytes, void *data );
};

#ifdef NDEBUG
void MemFile_CommonInit( MemoryFile *memFile, int size, void *buffer, bool errorOnOverflow );
void MemFile_InitForWriting( MemoryFile *memFile, int size, void *buffer, bool errorOnOverflow );
void MemFile_InitForReading( MemoryFile *memFile, int size, void *buffer );
void MemFile_Shutdown( MemoryFile *memFile );
bool MemFile_IsReading( MemoryFile *memFile );
bool MemFile_IsWriting( MemoryFile *memFile );
void MemFile_WriteCString( MemoryFile *memFile, const char *string );
void MemFile_SkipData( MemoryFile *memFile, int bytes );
const char *MemFile_ReadCString( MemoryFile *memFile );
#endif

void MemFile_WriteData( MemoryFile *memFile, int bytes, const void *data );
void MemFile_ReadData( MemoryFile *memFile, int bytes, void *data );

inline void MemFile_WriteByte( MemoryFile *memFile, unsigned char value )
{
	MemFile_WriteData( memFile, 1, &value );
}

#if defined(COD2SP) || defined(W32_CLIENT)
inline void MemFile_WriteShort( MemoryFile *memFile, short value )
{
	MemFile_WriteData( memFile, 2, &value );
}

inline void MemFile_WriteInt( MemoryFile *memFile, int value )
{
	MemFile_WriteData( memFile, 4, &value );
}

inline void MemFile_WriteFloat( MemoryFile *memFile, float value )
{
	MemFile_WriteData( memFile, 4, &value );
}

inline void MemFile_WriteVec3( MemoryFile *memFile, const float *value )
{
	MemFile_WriteData( memFile, 12, value );
}
#endif

inline unsigned char MemFile_ReadByte( MemoryFile *memFile )
{
	unsigned char value;

	MemFile_ReadData( memFile, 1, &value );
	return value;
}

#if defined(COD2SP) || defined(W32_CLIENT)
inline short MemFile_ReadShort( MemoryFile *memFile )
{
	short value;

	MemFile_ReadData( memFile, 2, &value );
	return value;
}

inline int MemFile_ReadInt( MemoryFile *memFile )
{
	int value;

	MemFile_ReadData( memFile, 4, &value );
	return value;
}

inline float MemFile_ReadFloat( MemoryFile *memFile )
{
	float value;

	MemFile_ReadData( memFile, 4, &value );
	return value;
}

#if defined(COD2SP) || !defined(MEMFILE_CPP)
inline void MemFile_ReadVec3( MemoryFile *memFile, float *value )
{
	value[0] = MemFile_ReadFloat( memFile );
	value[1] = MemFile_ReadFloat( memFile );
	value[2] = MemFile_ReadFloat( memFile );
}
#endif
#endif

inline void MemFile_ArchiveData( MemoryFile *memFile, int bytes, void *data )
{
#line 123
	assert( memFile );
	assert( memFile->archiveProc );
	memFile->archiveProc( memFile, bytes, data );
}

#if defined(COD2SP) || defined(W32_CLIENT)
inline void MemFile_ArchiveByte( MemoryFile *memFile, unsigned char *value )
{
	memFile->archiveProc( memFile, 1, value );
}

inline void MemFile_ArchiveInt( MemoryFile *memFile, int *value )
{
	memFile->archiveProc( memFile, 4, value );
}
#endif