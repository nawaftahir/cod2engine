#pragma once

#include "../universal/memfile.h"
#include "FxChannel.h"

struct EffectTemplate;
struct Material;
struct XModel;

// Run-length coded stream: a control byte gives a literal count and a
// following run of zero bytes.
class FxArchive
{
public:
	FxArchive();
	void BeginReading( MemoryFile *memFile );
	void BeginWriting( MemoryFile *memFile );

	void ArchiveData( void *p, int byteCount );
	void ArchiveEffect( const EffectTemplate **fx );
	void ArchiveMaterial( Material **ph );
	void ArchiveModel( XModel **model );
	void ArchiveChannelInstance( FxChannelInstance *channelInstance );

	bool IsReading()
	{
		return mIsReading;
	}

	unsigned char ReadByte()
	{
		unsigned char ch;

		ReadData( &ch, 1 );
		return ch;
	}

	int ReadInt()
	{
		int i;

		ReadData( &i, 4 );
		return i;
	}

	float ReadFloat()
	{
		float f;

		ReadData( &f, 4 );
		return f;
	}

	void WriteByte( unsigned char b )
	{
		WriteData( &b, 1 );
	}

	void WriteInt( int i )
	{
		WriteData( &i, 4 );
	}

	void WriteFloat( float f )
	{
		WriteData( &f, 4 );
	}

	void ArchiveByte( unsigned char *b )
	{
		ArchiveData( b, 1 );
	}

	void ArchiveInt( int *i )
	{
		ArchiveData( i, 4 );
	}

	void ArchiveFloat( float *f )
	{
		ArchiveData( f, 4 );
	}

	void ArchiveVec3( vec3_t v )
	{
		ArchiveData( v, 12 );
	}

	int UsedBytes()
	{
		return mMemFile->bytesUsed;
	}

private:
	EffectTemplate *ReadEffect();
	Material *ReadMaterial();
	XModel *ReadModel();
	void ReadChannelInstance( FxChannelInstance *channelInstance );
	void ReadData( void *p, int byteCount );
	void WriteEffect( const EffectTemplate *fx );
	void WriteMaterial( Material *material );
	void WriteModel( XModel *model );
	void WriteChannelInstance( const FxChannelInstance *channelInstance );
	void WriteData( const void *p, int byteCount );

	MemoryFile *mMemFile;
	bool mIsReading;
	bool mIsWriting;
	int mUncompressedBytes;
	int mNonZeroCount;
	int mZeroCount;
	int mRunIdPos;
};
