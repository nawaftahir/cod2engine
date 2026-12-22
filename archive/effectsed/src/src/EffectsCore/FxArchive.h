#pragma once

struct MemoryFile;
struct EffectTemplate;

class FxArchive
{
public:
	FxArchive();
	void BeginReading( MemoryFile *memFile );
	void BeginWriting( MemoryFile *memFile );

	bool IsReading()
	{
		return mIsReading;
	}

	int UsedBytes();

	unsigned char ReadByte()
	{
		unsigned char value;

		ReadData( &value, 1 );
		return value;
	}

	int ReadInt()
	{
		int value;

		ReadData( &value, 4 );
		return value;
	}

	void WriteByte( unsigned char value )
	{
		WriteData( &value, 1 );
	}

	void WriteInt( int value )
	{
		WriteData( &value, 4 );
	}

private:
	void ReadData( void *p, int byteCount );
	void WriteData( const void *p, int byteCount );

	MemoryFile *mMemFile;
	bool mIsReading;
	bool mIsWriting;
	int mUncompressedBytes;
	int mNonZeroCount;
	int mZeroCount;
	int mRunIdPos;
};
