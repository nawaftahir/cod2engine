#include <string.h>
#include "../qcommon/qcommon.h"
#include "FxPrimitives.h"
#include "FxScheduler.h"
#include "FxArchive.h"

int marker_FxArchive;

Material *FX_RegisterMaterial( const char *material );
XModel *FX_ModelRegister( const char *name );
const char *XModelGetName( const XModel *model );

FxArchive::FxArchive()
{
	mMemFile = 0;
	mIsReading = false;
	mIsWriting = false;
	mUncompressedBytes = 0;
	mRunIdPos = 0;
	mNonZeroCount = 0;
	mZeroCount = 0;
}

void FxArchive::BeginReading( MemoryFile *memFile )
{
	mMemFile = memFile;
	mIsReading = true;
	mIsWriting = false;
	mUncompressedBytes = 0;
	mRunIdPos = mMemFile->bytesUsed;
	mNonZeroCount = 0;
	mZeroCount = 0;
}

void FxArchive::BeginWriting( MemoryFile *memFile )
{
	mMemFile = memFile;
	mIsReading = false;
	mIsWriting = true;
	mUncompressedBytes = 0;
	mRunIdPos = mMemFile->bytesUsed;
	mNonZeroCount = 0;
	mZeroCount = 0;
}

EffectTemplate *FxArchive::ReadEffect()
{
	unsigned char ubStrLen;
	char chEffectName[64];
	char filename[64];

	ubStrLen = ReadByte();
	if ( !ubStrLen || ubStrLen >= 64 )
		return 0;
	ReadData( chEffectName, ubStrLen );
	chEffectName[ubStrLen] = 0;
	Com_sprintf( filename, 64, "fx/%s", chEffectName );
	return FX_RegisterEffect( filename );
}

Material *FxArchive::ReadMaterial()
{
	unsigned char ubStrLen;
	char chMaterialName[64];

	ubStrLen = ReadByte();
	if ( !ubStrLen || ubStrLen >= 64 )
		return 0;
	ReadData( chMaterialName, ubStrLen );
	chMaterialName[ubStrLen] = 0;
	return FX_RegisterMaterial( chMaterialName );
}

XModel *FxArchive::ReadModel()
{
	unsigned char ubStrLen;
	char chModelName[64];

	ubStrLen = ReadByte();
	if ( !ubStrLen || ubStrLen >= 64 )
		return 0;
	ReadData( chModelName, ubStrLen );
	chModelName[ubStrLen] = 0;
	return FX_ModelRegister( chModelName );
}

void FxArchive::ReadChannelInstance( FxChannelInstance *channelInstance )
{
	channelInstance->curveIterator.currentKeyIndex = 0;
	channelInstance->scale = ReadFloat();
	channelInstance->curveIterator.master = 0;
}

void FxArchive::ReadData( void *p, int byteCount )
{
	unsigned char *data;
	unsigned char control;

	mUncompressedBytes += byteCount;
	data = (unsigned char *)p;
	for ( ;; )
	{
		while ( mNonZeroCount )
		{
			mNonZeroCount--;
			byteCount--;
			*data = MemFile_ReadByte( mMemFile );
			data++;
			if ( !byteCount )
				return;
		}
		while ( mZeroCount && byteCount )
		{
			mZeroCount--;
			byteCount--;
			*data = 0;
			data++;
			if ( !byteCount )
				return;
		}
		control = MemFile_ReadByte( mMemFile );
		switch ( control & 0xC0 )
		{
		case 0x00:
			mNonZeroCount = 1;
			mZeroCount = ( control & 0x3F ) + 1;
			break;
		case 0x40:
			mNonZeroCount = 2;
			mZeroCount = ( control & 0x3F ) + 1;
			break;
		case 0x80:
			mNonZeroCount = 4;
			mZeroCount = ( control & 0x3F ) + 1;
			break;
		default:
			mNonZeroCount = ( control & 0x3F ) + 1;
			mZeroCount = 0;
			break;
		}
	}
}

void FxArchive::WriteEffect( const EffectTemplate *fx )
{
	int byteCount;
	const char *effectName;

	if ( fx )
		effectName = fx->mEffectName;
	else
		effectName = "";
	byteCount = strlen( effectName );
	WriteByte( byteCount );
	if ( byteCount )
		WriteData( effectName, byteCount );
}

void FxArchive::WriteMaterial( Material *material )
{
	int byteCount;
	const char *materialName;

	if ( material )
		materialName = theFxHelper->GetMaterialName( material );
	else
		materialName = "";
	byteCount = strlen( materialName );
	WriteByte( byteCount );
	if ( byteCount )
		WriteData( materialName, byteCount );
}

void FxArchive::WriteModel( XModel *model )
{
	int byteCount;
	const char *pszModelName;

	pszModelName = model ? XModelGetName( model ) : "";
	byteCount = strlen( pszModelName );
	WriteByte( byteCount );
	if ( byteCount )
		WriteData( pszModelName, byteCount );
}

void FxArchive::WriteChannelInstance( const FxChannelInstance *channelInstance )
{
	WriteFloat( channelInstance->scale );
}

void FxArchive::WriteData( const void *p, int byteCount )
{
	const unsigned char *data;
	int i;

	mUncompressedBytes += byteCount;
	data = (const unsigned char *)p;
	if ( mRunIdPos == mMemFile->bytesUsed )
	{
		MemFile_WriteByte( mMemFile, 0xC0 );
		MemFile_WriteByte( mMemFile, *data );
		data++;
		byteCount--;
	}
	i = 0;
	while ( i < byteCount )
	{
		switch ( mMemFile->buffer[mRunIdPos] & 0xC0 )
		{
		case 0x40:
		case 0x00:
		case 0x80:
			while ( 1 )
			{
				if ( i >= byteCount )
					break;
				if ( data[i] || ( mMemFile->buffer[mRunIdPos] & 0x3F ) == 0x3F )
				{
					mRunIdPos = mMemFile->bytesUsed;
					MemFile_WriteByte( mMemFile, 0xC0 );
					MemFile_WriteByte( mMemFile, data[i] );
					i++;
					break;
				}
				mMemFile->buffer[mRunIdPos]++;
				i++;
			}
			break;
		default:
			while ( 1 )
			{
				if ( i >= byteCount )
					break;
				if ( ( mMemFile->buffer[mRunIdPos] & 0x3F ) == 0 )
				{
					if ( !data[i] )
					{
						mMemFile->buffer[mRunIdPos] = 0x00;
						i++;
						break;
					}
				}
				else if ( ( mMemFile->buffer[mRunIdPos] & 0x3F ) == 1 )
				{
					if ( !data[i] )
					{
						mMemFile->buffer[mRunIdPos] = 0x40;
						i++;
						break;
					}
				}
				else if ( ( mMemFile->buffer[mRunIdPos] & 0x3F ) == 3 )
				{
					if ( !data[i] )
					{
						mMemFile->buffer[mRunIdPos] = 0x80;
						i++;
						break;
					}
				}
				else if ( ( mMemFile->buffer[mRunIdPos] & 0x3F ) == 0x3F )
				{
					mRunIdPos = mMemFile->bytesUsed;
					MemFile_WriteByte( mMemFile, 0xC0 );
					MemFile_WriteByte( mMemFile, data[i] );
					i++;
					continue;
				}
				else if ( ( mMemFile->buffer[mRunIdPos] & 0x3F ) > 5 && !data[i]
					&& !mMemFile->buffer[mMemFile->bytesUsed - 2] && !mMemFile->buffer[mMemFile->bytesUsed - 1] )
				{
					// Split a long literal run so its last two zero bytes become a zero run.
					mMemFile->buffer[mRunIdPos] -= 3;
					mMemFile->buffer[mMemFile->bytesUsed - 2] = mMemFile->buffer[mMemFile->bytesUsed - 3];
					mMemFile->buffer[mMemFile->bytesUsed - 3] = 0x02;
					mRunIdPos = mMemFile->bytesUsed - 3;
					mMemFile->bytesUsed--;
					i++;
					break;
				}
				mMemFile->buffer[mRunIdPos]++;
				MemFile_WriteByte( mMemFile, data[i] );
				i++;
			}
			break;
		}
	}
}

void FxArchive::ArchiveData( void *p, int byteCount )
{
	if ( mIsReading )
		ReadData( p, byteCount );
	else
		WriteData( p, byteCount );
}

void FxArchive::ArchiveEffect( const EffectTemplate **fx )
{
	if ( mIsReading )
		*fx = ReadEffect();
	else
		WriteEffect( *fx );
}

void FxArchive::ArchiveMaterial( Material **ph )
{
	if ( mIsReading )
		*ph = ReadMaterial();
	else
		WriteMaterial( *ph );
}

void FxArchive::ArchiveModel( XModel **model )
{
	if ( mIsReading )
		*model = ReadModel();
	else
		WriteModel( *model );
}

void FxArchive::ArchiveChannelInstance( FxChannelInstance *channelInstance )
{
	if ( mIsReading )
		ReadChannelInstance( channelInstance );
	else
		WriteChannelInstance( channelInstance );
}
